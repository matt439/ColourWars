#include "game/pch.h"
#include "game/ai/match_bot.h"
#include "game/ai/match_bot_driver.h"
#include "game/ai/match_bot_ballistics.h"
#include "game/contracts/simulation.h"
#include "scripts/acceptance/bot_driver/ascent_checks.h"
#include "scripts/acceptance/bot_driver/ascent_approach_checks.h"
#include "scripts/acceptance/bot_driver/ramp_checks.h"
#include "scripts/acceptance/bot_driver/refill_checks.h"
#include "scripts/acceptance/bot_driver/fill_checks.h"
#include "engine/assets/json.h"
#include "scripts/acceptance/support/probe.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

using namespace labrador;

namespace
{
	using acceptance::require;

	bool same(const PlayerInputData& left, const PlayerInputData& right)
	{
		return left.x_movement == right.x_movement && left.jump_pressed == right.jump_pressed &&
			left.jump_held == right.jump_held && left.shoot_angle == right.shoot_angle &&
			left.shoot_direction == right.shoot_direction &&
			left.shoot_direction_requested == right.shoot_direction_requested &&
			left.primary_shoot == right.primary_shoot && left.drop_through == right.drop_through &&
			left.connected == right.connected && left.left_analog_stick == right.left_analog_stick &&
			left.right_analog_stick == right.right_analog_stick;
	}

	void ordinary(const PlayerInputData& input)
	{
		require(input.connected && !input.toggle_debug, "A shipping bot emitted a menu/debug action or disconnected");
		require(std::isfinite(input.x_movement) && input.x_movement >= -1.0f && input.x_movement <= 1.0f &&
			std::isfinite(input.shoot_angle) && std::isfinite(input.shoot_direction.x) &&
			std::isfinite(input.shoot_direction.y), "A shipping bot emitted invalid ordinary input");
	}

	MatchBotObservation fixture(const GameTuning& tuning, WeaponType type = WeaponType::sprayer)
	{
		MatchBotObservation view;
		view.alive = view.grounded = true;
		view.size = tuning.player().size;
		view.ammo = 1.0f;
		view.engage_distance = 800.0f;
		view.weapon = type;
		view.obstacles.emplace_back(-2000.0f, view.size.y * 0.5f, 4000.0f, 100.0f);
		view.supports.push_back({ view.obstacles.back(), false });
		view.territory.push_back({ 300.0f, 50.0f });
		return view;
	}

	void check_reactions_and_reserves(const GameTuning& tuning)
	{
		for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
		{
			for (const WeaponType tool : { WeaponType::sprayer, WeaponType::sniper, WeaponType::roller,
				WeaponType::mister, WeaponType::bucket, WeaponType::umbrella })
			{
				MatchBot bot(&tuning, difficulty, 23);
				MatchBotObservation view = fixture(tuning, tool);
				view.enemies.push_back({ { 100.0f, 0.0f }, {} });
				const int reaction = tuning.bot(difficulty).reaction_steps;
				for (int step = 0; step < reaction - 1; ++step)
				{
					const PlayerInputData input = bot.think(view); ordinary(input);
					require(!input.primary_shoot && !input.shoot_direction_requested && input.x_movement == 0.0f,
						"An initial reaction delay was bypassed");
				}
				PlayerInputData input = bot.think(view); ordinary(input);
				require(input.primary_shoot && input.shoot_direction_requested,
					"A living visible opponent did not receive an ordinary fire/aim decision after reaction");
				require(input.shoot_direction.x > 0.0f,
					"A nearby visible enemy received aim in the opposite horizontal direction");
				const WeaponTuning& record = tuning.weapon(tool);
				const Vector2F nominal = match_bot_ballistics::aim_direction(record,
					tuning.projectile(record.details.proj_type), view.velocity, { 100.0f, 0.0f }, {});
				require(std::acos(std::clamp(nominal.dot(input.shoot_direction), -1.0f, 1.0f)) <=
					tuning.bot(difficulty).aim_error_radians + 0.001f,
					"Combat prediction bypassed the selected difficulty's authored aim-error envelope");
				view.ammo = 0.0f;
				require(!bot.think(view).primary_shoot, "A bot kept firing between reactions after depletion");
				view.ammo = (tuning.bots().reserve_low + tuning.bots().reserve_resume) * 0.5f;
				for (int step = 0; step < reaction * 2; ++step)
				{
					require(!bot.think(view).primary_shoot, "A bot resumed firing before its reserve recovered");
				}
				view.ammo = 1.0f;
				view.shot_empty = true;
				require(!bot.think(view).primary_shoot, "A positive tank bypassed full-shot affordability");
				view.shot_empty = false;
				bool resumed = false;
				for (int step = 0; step <= reaction; ++step) { const bool firing = bot.think(view).primary_shoot; resumed = resumed || firing; }
				require(resumed, "A recovered bot never resumed firing");
				view.alive = false;
				input = bot.think(view); ordinary(input);
				require(!input.primary_shoot && !input.jump_held && !input.jump_pressed &&
					input.x_movement == 0.0f && !input.drop_through, "A dead bot kept a gameplay decision");
				view.alive = true;
				for (int step = 0; step < reaction - 1; ++step)
				{
					require(!bot.think(view).primary_shoot, "Respawn kept a pre-death reaction decision");
				}
				require(bot.think(view).primary_shoot, "Respawn failed to rebuild living decisions");
			}
		}
	}

	void check_recovery_and_territory(const GameTuning& tuning)
	{
		MatchBot bot(&tuning, BotDifficulty::normal, 19);
		MatchBotObservation view = fixture(tuning);
		bool jumped = false;
		bool turned = false;
		bool previous_hold = false;
		for (int step = 0; step < tuning.bots().stuck_turn_steps + 90; ++step)
		{
			const PlayerInputData input = bot.think(view); ordinary(input);
			require(input.jump_pressed == (input.jump_held && !previous_hold),
				"A held bot jump repeated its press edge");
			previous_hold = input.jump_held;
			jumped = jumped || input.jump_pressed;
			turned = turned || input.x_movement < 0.0f;
		}
		require(jumped && turned, "A blocked bot failed its jump then turn recovery");
		MatchBot drop(&tuning, BotDifficulty::hard, 32);
		view = fixture(tuning);
		view.on_platform = true;
		view.territory = { { 300.0f, view.size.y * 3.0f } };
		view.obstacles.clear(); view.supports.clear();
		view.obstacles.emplace_back(-2000.0f, view.size.y * 3.5f, 4000.0f, 100.0f);
		view.supports.push_back({ view.obstacles.back(), false });
		bool dropped = false;
		for (int step = 0; step < 12; ++step) { const bool dropping = drop.think(view).drop_through; dropped = dropped || dropping; }
		require(dropped, "A lower territory goal never requested an ordinary platform drop");
		MatchBot territory(&tuning, BotDifficulty::hard, 7);
		view = fixture(tuning);
		view.territory = { { 400.0f, 100.0f }, { -300.0f, 0.0f } };
		PlayerInputData decision;
		for (int step = 0; step < tuning.bot(BotDifficulty::hard).reaction_steps; ++step)
		{
			decision = territory.think(view);
		}
		require(decision.x_movement < 0.0f, "Territory choice ignored the cheaper visible same-floor goal");
	}

	void check_private_sequences(const GameTuning& tuning)
	{
		for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
		{
			MatchBot left(&tuning, difficulty, 901), right(&tuning, difficulty, 901),
				other(&tuning, difficulty, 902), interleaved(&tuning, BotDifficulty::hard, 77);
			MatchBotObservation view = fixture(tuning);
			view.enemies.push_back({ { 200.0f, -50.0f }, { 25.0f, 0.0f } });
			bool differs = false;
			std::srand(281);
			const int expected_random = std::rand();
			std::srand(281);
			for (int step = 0; step < 600; ++step)
			{
				view.velocity.x = step % 19 == 0 ? 0.0f : 50.0f;
				view.ammo = step % 100 < 20 ? 0.1f : 1.0f;
				const PlayerInputData first = left.think(view);
				(void)interleaved.think(view);
				const PlayerInputData second = right.think(view);
				ordinary(first); ordinary(second);
				require(same(first, second), "Equal private seeds diverged when another bot was interleaved");
				const PlayerInputData different_seed = other.think(view);
				differs = differs || !same(first, different_seed);
			}
			require(differs, "Different bot seeds never changed a decision sequence");
			require(std::rand() == expected_random, "Bot decisions consumed the game's global random stream");
		}
		MatchSetup settings;
		settings.set_player_count(4); settings.begin_input_claims(0);
		settings.set_player_bot(1, BotDifficulty::hard); settings.set_player_bot(3, BotDifficulty::easy);
		MatchBotDriver driver(&tuning, settings, 12);
		require(driver.drives(1) && driver.drives(3) && !driver.drives(0) && !driver.drives(2) &&
			!driver.drives(-1) && !driver.drives(4), "Driver confused an unclaimed human with an explicit bot");
	}

	void check_visible_approach(const GameTuning& tuning)
	{
		for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
		{
			MatchBot bot(&tuning, difficulty, 7);
			MatchBotObservation view = fixture(tuning);
			view.engage_distance = 200.0f;
			view.territory = { { -300.0f, 0.0f } };
			view.enemies.push_back({ { 600.0f, 0.0f }, {} });
			PlayerInputData input;
			for (int step = 0; step < tuning.bot(difficulty).reaction_steps; ++step) { input = bot.think(view); }
			require(input.x_movement > 0.0f,
				"A visible opponent outside firing range never received an ordinary approach");
			view.enemies.clear();
			view.velocity.x = 120.0f;
			for (int step = 0; step < tuning.bot(difficulty).reaction_steps; ++step) { input = bot.think(view); }
			require(input.x_movement < 0.0f, "An unseen opponent retained a pursuit goal after reaction");
		}
	}

	PlayerInputData react(MatchBot& bot, const MatchBotObservation& view,
		const GameTuning& tuning, BotDifficulty difficulty)
	{
		PlayerInputData input;
		for (int step = 0; step < tuning.bot(difficulty).reaction_steps; ++step)
		{ input = bot.think(view); ordinary(input); }
		return input;
	}

	MatchBotObservation platform_fixture(const GameTuning& tuning, bool lower_support)
	{
		MatchBotObservation view = fixture(tuning);
		view.on_platform = true;
		view.territory.clear(); view.obstacles.clear(); view.supports.clear();
		view.obstacles.emplace_back(-1000.0f, view.size.y * 0.5f, 2000.0f, 10.0f);
		view.supports.push_back({ view.obstacles.back(), true });
		if (lower_support)
		{
			view.obstacles.emplace_back(-1000.0f, view.size.y * 3.5f, 2000.0f, 100.0f);
			view.supports.push_back({ view.obstacles.back(), false });
		}
		return view;
	}

	// A bot riding a moving paintable support holds there while unpainted top
	// remains in sight, for at most the authored hold per ride, then resumes
	// its ordinary descent. A static platform with the same paint drops at once.
	void check_mover_hold(const GameTuning& tuning)
	{
		const int hold = tuning.bots().mover_hold_steps;
		for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
		{
			for (const bool moving : { true, false })
			{
				MatchBot bot(&tuning, difficulty, 7);
				MatchBotObservation view = platform_fixture(tuning, true);
				view.supports.front().paintable = true;
				view.supports.front().id = 1;
				view.supports.front().moving = moving;
				view.supports.back().id = 2;
				view.support_open = true;
				view.support_paint = Vector2F(200.0f, view.size.y * 0.5f - 4.0f);
				view.support_bounds = view.supports.front().bounds;
				const int reaction = tuning.bot(difficulty).reaction_steps;
				int first_drop = -1;
				for (int step = 0; step < hold + reaction * 4 && first_drop < 0; ++step)
				{
					const PlayerInputData input = bot.think(view); ordinary(input);
					if (input.drop_through) { first_drop = step; }
					require(!input.jump_pressed, "A bot holding on a support jumped off it");
				}
				if (moving)
				{
					require(first_drop >= 0, "A bot held on a moving support past its bounded hold");
					require(first_drop >= hold, "A bot left a moving support with unpainted top before its hold ended");
				}
				else
				{
					require(first_drop >= 0 && first_drop < hold,
						"A static platform's top paint held a bot like a moving support");
				}
			}
		}
	}

	// A refilling bot backs away only from an enemy within that enemy's own
	// reach plus the authored margin. A farther one leaves its goal in place.
	void check_refill_retreat(const GameTuning& tuning)
	{
		const float reach = 400.0f;
		const float threat = reach + tuning.bots().refill_retreat_margin;
		for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
		{
			for (const bool close : { true, false })
			{
				MatchBot bot(&tuning, difficulty, 7);
				MatchBotObservation view = fixture(tuning);
				view.ammo = tuning.bots().reserve_low * 0.5f;
				view.engage_distance = 200.0f;
				const float x = close ? threat - 50.0f : threat + 400.0f;
				view.enemies.push_back({ { x, 0.0f }, {}, reach });
				const PlayerInputData input = react(bot, view, tuning, difficulty);
				require(!input.primary_shoot, "A refilling bot fired before reaching its resume reserve");
				require(close ? input.x_movement < 0.0f : input.x_movement > 0.0f, close ?
					"A refilling bot did not back away from an enemy within that enemy's reach" :
					"A refilling bot retreated from an enemy well outside that enemy's reach");
			}
		}
	}

	// With paint underfoot on, a refill on enemy paint never finishes. Off it
	// the bot keeps walking and refilling, and holds only before enemy paint.
	void check_refill_off_enemy_paint(const GameTuning& tuning, const GameTuning& unaware)
	{
		require(tuning.bots().refill_off_enemy_paint && !unaware.bots().refill_off_enemy_paint,
			"The refill-off-enemy-paint fixtures do not differ in their toggle");
		for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
		{
			MatchBotObservation view = fixture(tuning);
			view.ammo = tuning.bots().reserve_low * 0.5f;
			view.underfoot = true;
			MatchBot bot(&tuning, difficulty, 7), plain(&unaware, difficulty, 7), off(&tuning, difficulty, 7);
			MatchBot open(&tuning, difficulty, 7);
			const float walked = react(plain, view, unaware, difficulty).x_movement;
			require(walked != 0.0f, "The fixture's refilling bot did not walk with the toggle off");
			require(react(open, view, tuning, difficulty).x_movement == walked,
				"A refilling bot off enemy paint stopped with no enemy paint ahead");
			MatchBotObservation blocked = view;
			blocked.ahead_left = blocked.ahead_right = MatchBotFooting::enemy;
			require(react(bot, blocked, tuning, difficulty).x_movement == 0.0f,
				"A refilling bot off enemy paint walked on toward enemy paint ahead");
			MatchBotObservation trial_off = blocked;
			trial_off.underfoot = false;
			require(react(off, trial_off, tuning, difficulty).x_movement == walked,
				"The refill toggle changed a bot while paint underfoot was off");
			// Last off enemy paint on the left; now standing on enemy paint.
			view.center = { -400.0f, 0.0f };
			react(bot, view, tuning, difficulty);
			view.center = {};
			view.footing = MatchBotFooting::enemy;
			require(react(bot, view, tuning, difficulty).x_movement < 0.0f,
				"A refilling bot on enemy paint did not walk back to the last ground off it");
			MatchBot fresh(&tuning, difficulty, 7);
			require(react(fresh, view, tuning, difficulty).x_movement != 0.0f,
				"A refilling bot on enemy paint with nowhere known to go stood still");
			// Ground off enemy paint along this floor wins, nearer side first,
			// even against the remembered way back.
			for (const float side : { -1.0f, 1.0f })
			{
				MatchBot remembered(&tuning, difficulty, 7);
				MatchBotObservation back = view;
				back.footing = MatchBotFooting::none;
				back.center = { side * 400.0f, 0.0f };
				react(remembered, back, tuning, difficulty);
				MatchBotObservation over = view;
				over.refuge_left = side < 0.0f ? 900.0f : 300.0f;
				over.refuge_right = side < 0.0f ? 300.0f : -1.0f;
				require(react(remembered, over, tuning, difficulty).x_movement == -side,
					"A refilling bot on enemy paint did not make for the nearest ground off it");
			}
		}
	}

	void check_umbrella_defence(const GameTuning& tuning)
	{
		for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
		{
			for (const bool refill : { false, true })
			{
				for (const float side : { -1.0f, 1.0f })
				{
					MatchBot bot(&tuning, difficulty, 23);
					auto view = fixture(tuning, WeaponType::umbrella);
					view.refill_enabled = refill;
					view.engage_distance = 180.0f;
					// Both are outside pellet reach. Only the farther opponent can hit us.
					view.enemies.push_back({ { -side * 300.0f, 0.0f }, {}, 80.0f });
					view.enemies.push_back({ { side * 500.0f, 0.0f }, {}, 600.0f });
					const auto covered = react(bot, view, tuning, difficulty);
					require(covered.primary_shoot && covered.shoot_direction.x * side > 0.9f,
						"An umbrella did not face and hold against a visible outranging opponent");
					view.ammo = 0.0f;
					view.shot_empty = true;
					const auto dry = bot.think(view);
					require(dry.primary_shoot && dry.shoot_direction.x * side > 0.9f && bot.refilling() == refill,
						"A dry umbrella failed to defend against a credible ranged threat");
					view.ammo = tuning.bots().reserve_low;
					view.shot_empty = false;
					require(bot.think(view).primary_shoot, "Low reserves dropped a healthy canopy under fire");
					view.canopy_broken = true;
					require(!bot.think(view).primary_shoot, "An umbrella held Shoot in the step its canopy broke");
					require(!react(bot, view, tuning, difficulty).primary_shoot,
						"An umbrella kept consuming paint during canopy recovery");
					view.canopy_broken = false;
					require(react(bot, view, tuning, difficulty).primary_shoot,
						"A recovered umbrella failed to hold against the surviving threat");
					view.enemies.pop_back();
					if (refill)
					{
						require(!bot.think(view).primary_shoot && bot.refilling(),
							"The reserve guard did not resume when the ranged threat disappeared");
						view.ammo = tuning.bots().reserve_resume;
						react(bot, view, tuning, difficulty);
						require(!bot.refilling(), "The umbrella refill latch survived ordinary reserve recovery");
					}
				}
			}
		}
	}

	void check_disabled_refill(const GameTuning& tuning)
	{
		for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
		{
			for (const WeaponType tool : { WeaponType::sprayer, WeaponType::sniper, WeaponType::roller,
				WeaponType::mister, WeaponType::bucket, WeaponType::umbrella })
			{
				for (const bool empty : { false, true })
				{
					for (const MatchBotFooting footing : { MatchBotFooting::none, MatchBotFooting::enemy })
					{
						MatchBot ordinary_bot(&tuning, difficulty, 23), endless(&tuning, difficulty, 23);
						MatchBotObservation supplied = fixture(tuning, tool);
						supplied.enemies.push_back({ { 600.0f, 0.0f }, {}, 800.0f });
						supplied.underfoot = true;
						supplied.footing = footing;
						supplied.ahead_left = supplied.ahead_right = MatchBotFooting::enemy;
						supplied.refuge_left = 100.0f;
						MatchBotObservation unlimited = supplied;
						unlimited.refill_enabled = false;
						unlimited.ammo = empty ? 0.0f : tuning.bots().reserve_low * 0.5f;
						unlimited.shot_empty = empty;
						PlayerInputData input;
						for (int step = 0; step < tuning.bot(difficulty).reaction_steps * 2; ++step)
						{
							const PlayerInputData expected = ordinary_bot.think(supplied);
							input = endless.think(unlimited); ordinary(input);
							require(same(expected, input) && !endless.refilling(),
								"Disabled refill changed firing, aiming, movement or reaction against a full-reserve control");
						}
						require(input.primary_shoot && input.x_movement > 0.0f,
							"An endless-paint bot stopped firing or approached refuge instead of its visible opponent");
					}
				}
				// The switch releases a previously latched refill and retreat on
				// this observation, without waiting for the tank or reaction timer.
				MatchBot held(&tuning, difficulty, 23);
				MatchBotObservation view = fixture(tuning, tool);
				view.ammo = 0.0f; view.shot_empty = true;
				view.enemies.push_back({ { 600.0f, 0.0f }, {}, 800.0f });
				view.underfoot = true; view.footing = MatchBotFooting::enemy;
				view.refuge_left = 100.0f;
				const PlayerInputData retreat = react(held, view, tuning, difficulty);
				require(held.refilling() && retreat.primary_shoot == (tool == WeaponType::umbrella) && retreat.x_movement < 0.0f,
					"The disabled-refill fixture never latched an ordinary refill retreat");
				view.refill_enabled = false;
				const PlayerInputData released = held.think(view); ordinary(released);
				require(!held.refilling() && released.primary_shoot && released.x_movement > 0.0f,
					"Disabling refill retained an old hold, empty-shot guard or retreat");
			}
			// An empty observation must not suspend the moving-support stall
			// budget: endless paint can fire on every ordinary ready step.
			MatchBot moving(&tuning, difficulty, 7), unlimited_moving(&tuning, difficulty, 7);
			MatchBotObservation supplied = platform_fixture(tuning, true);
			supplied.supports.front().paintable = supplied.supports.front().moving = true;
			supplied.supports.front().id = 1; supplied.supports.back().id = 2;
			supplied.support_open = true; supplied.support_unpainted = 10;
			supplied.support_paint = Vector2F(200.0f, supplied.size.y * 0.5f - 4.0f);
			supplied.support_bounds = supplied.supports.front().bounds;
			MatchBotObservation unlimited = supplied;
			unlimited.refill_enabled = false; unlimited.ammo = 0.0f; unlimited.shot_empty = true;
			const int shots = static_cast<int>(std::ceil(2.0 * static_cast<double>(
				tuning.weapon(supplied.weapon).details.shoot_interval) * simulation::simulation_hz));
			const int window = std::max(tuning.bots().progress_window_steps, shots) +
				tuning.bot(difficulty).reaction_steps * 4;
			bool dropped = false;
			for (int step = 0; step < window; ++step)
			{
				const PlayerInputData expected = moving.think(supplied);
				const PlayerInputData actual = unlimited_moving.think(unlimited);
				require(same(expected, actual), "An endless-paint bot extended a stalled moving-support hold");
				dropped = dropped || actual.drop_through;
			}
			require(dropped, "The endless-paint moving-support control never exhausted its stalled hold");
		}
	}

	void check_standing_and_descent(const GameTuning& tuning)
	{
		for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
		{
			for (const float face_y : { -tuning.player().size.y, tuning.player().size.y })
			{
				MatchBot bot(&tuning, difficulty, 7);
				MatchBotObservation view = fixture(tuning);
				const Vector2F face(300.0f, face_y);
				view.territory = { face };
				const PlayerInputData input = react(bot, view, tuning, difficulty);
				require(input.x_movement > 0.0f && !input.jump_pressed && !input.jump_held && !input.drop_through,
					"A high/low paint aim point changed a clear same-floor standing route into a jump/drop");
				require(input.shoot_direction_requested &&
					std::fabs(input.shoot_angle - face.angle()) <= tuning.bot(difficulty).aim_error_radians + 0.001f,
					"Territory aim followed the standing center instead of the sampled paint face");
			}

			MatchBot distant(&tuning, difficulty, 7);
			MatchBotObservation distant_view = fixture(tuning);
			distant_view.engage_distance = 200.0f;
			const Vector2F distant_face(600.0f, -distant_view.size.y * 2.0f);
			distant_view.territory = { distant_face };
			const PlayerInputData distant_input = react(distant, distant_view, tuning, difficulty);
			require(distant_input.x_movement > 0.0f && !distant_input.jump_pressed && !distant_input.jump_held &&
				!distant_input.drop_through, "An out-of-range paint face stopped a valid ordinary movement candidate");
			require(distant_input.shoot_direction_requested &&
				std::fabs(distant_input.shoot_angle - distant_face.angle()) >
					tuning.bot(difficulty).aim_error_radians + 0.001f,
				"An out-of-range high paint face took aim away from local fallback painting");

			MatchBot unknown(&tuning, difficulty, 7);
			MatchBotObservation view = platform_fixture(tuning, false);
			const int window = tuning.bot(difficulty).replan_steps + tuning.bot(difficulty).reaction_steps;
			for (int step = 0; step < window; ++step)
			{
				const PlayerInputData input = unknown.think(view); ordinary(input);
				require(!input.drop_through, "A platform bot requested an exploration drop without a known lower support");
			}

			MatchBot safe(&tuning, difficulty, 7);
			view = platform_fixture(tuning, true);
			PlayerInputData input = react(safe, view, tuning, difficulty);
			require(input.drop_through && !input.jump_pressed && !input.jump_held,
				"A known clear lower support did not produce a deliberate drop without a simultaneous jump");

			// These seeds propose opposite headings at the middle of the same
			// platform. Moving that fixture to its outward edge must reverse the
			// descent instead of clamping its destination against the boundary.
			for (const bool left_edge : { true, false })
			{
				const std::uint64_t seed = left_edge ? 7 : 32;
				const float inward = left_edge ? 1.0f : -1.0f;
				MatchBot middle(&tuning, difficulty, seed);
				view = platform_fixture(tuning, true);
				input = react(middle, view, tuning, difficulty);
				require(input.drop_through && input.x_movement * inward < 0.0f,
					"Edge-descent control did not first propose the seeded outward heading");
				MatchBot edge(&tuning, difficulty, seed);
				const RectangleF& lower = view.supports.back().bounds;
				view.center.x = left_edge ? lower.left() + view.size.x : lower.right() - view.size.x;
				input = react(edge, view, tuning, difficulty);
				require(input.drop_through && input.x_movement * inward > 0.0f &&
					!input.jump_pressed && !input.jump_held,
					"A seeded outward descent near the landing-support edge did not turn inward");
			}

			// Warm up a held jump against a local obstruction, then reveal a clear
			// lower route. Positional progress prevents this from testing recovery.
			MatchBot interrupted(&tuning, difficulty, 7);
			view = platform_fixture(tuning, false);
			view.obstacles.emplace_back(-65.0f, -10.0f, 25.0f, 20.0f);
			view.obstacles.emplace_back(40.0f, -10.0f, 25.0f, 20.0f);
			input = react(interrupted, view, tuning, difficulty);
			require(input.jump_pressed && input.jump_held, "Descent interruption fixture did not first hold a jump");
			view = platform_fixture(tuning, true);
			bool dropped = false;
			for (int step = 0; step < window; ++step)
			{
				view.center.x += 4.0f; view.velocity.x = 240.0f;
				input = interrupted.think(view); ordinary(input);
				if (input.drop_through)
				{
					require(!input.jump_pressed && !input.jump_held,
						"A deliberate descent inherited a held or newly pressed jump");
					dropped = true; break;
				}
			}
			require(dropped, "A bot never replanned from its earlier jump to a known clear lower route");

			MatchBot blocked(&tuning, difficulty, 7);
			view = platform_fixture(tuning, true);
			// A ramp or rotated slab keeps an obstacle AABB without advertising
			// a flat top support. Its body-expanded bound still blocks descent.
			view.obstacles.emplace_back(-1000.0f, view.size.y * 1.5f, 2000.0f, 20.0f);
			input = react(blocked, view, tuning, difficulty);
			require(!input.drop_through, "A lower endpoint behind a solid non-support obstacle was treated as a clear drop");

			MatchBot covered(&tuning, difficulty, 7);
			view = platform_fixture(tuning, true);
			view.obstacles.emplace_back(-1000.0f, view.size.y * 3.0f, 2000.0f, view.size.y);
			input = react(covered, view, tuning, difficulty);
			require(!input.drop_through, "A lower landing without body clearance was accepted as a standing endpoint");
		}
	}

	void check_tuning(const std::filesystem::path& content)
	{
		std::ifstream input(content / "tuning.json", std::ios::binary);
		const std::string source{ std::istreambuf_iterator<char>(input), {} };
		const auto rejects = [&](const char* expected, const auto& edit)
		{
			rapidjson::Document document; document.Parse(source.c_str());
			require(!document.HasParseError(), "Cannot parse bot tuning source fixture");
			edit(document);
			rapidjson::StringBuffer buffer;
			rapidjson::Writer<rapidjson::StringBuffer> writer(buffer); document.Accept(writer);
			bool rejected = false;
			try { const GameTuning invalid(labrador::parse_json(buffer.GetString(), "bot-policy-invalid")); }
			catch (const std::runtime_error& error)
			{
				const std::string message = error.what();
				rejected = message.find("bot-policy-invalid") != std::string::npos &&
					message.find(expected) != std::string::npos;
			}
			require(rejected, "Bot tuning accepted malformed data or lost source/field context");
		};
		rejects("bots", [](auto& d) { d.RemoveMember("bots"); });
		rejects("sight_distance", [](auto& d) { d["bots"]["sight_distance"].SetInt(0); });
		rejects("reserve_resume", [](auto& d) { d["bots"]["reserve_resume"].SetDouble(0.01); });
		rejects("stuck_turn_steps", [](auto& d) { d["bots"]["stuck_turn_steps"].SetInt(1); });
		rejects("refill_off_enemy_paint", [](auto& d) { d["bots"].RemoveMember("refill_off_enemy_paint"); });
		rejects("refill_off_enemy_paint", [](auto& d) { d["bots"]["refill_off_enemy_paint"].SetInt(1); });
		for (const char* field : { "recovery_steps", "progress_window_steps", "progress_distance",
			"finish_dwell_steps", "deliberate_shot_interval", "refill_retreat_margin", "mover_hold_steps", "sub_throw_miss",
			"sub_reserve" })
		{
			rejects(field, [&](auto& d) { d["bots"].RemoveMember(field); });
			rejects(field, [&](auto& d) { d["bots"][field].SetInt(0); });
		}
		for (const char* difficulty : { "easy", "normal", "hard" })
		{
			rejects(difficulty, [&](auto& d) { d["bots"].RemoveMember(difficulty); });
			for (const char* field : { "reaction_steps", "replan_steps", "territory_candidates" })
			{
				rejects(field, [&](auto& d) { d["bots"][difficulty][field].SetInt(0); });
				rejects(field, [&](auto& d) { d["bots"][difficulty][field].SetDouble(1.5); });
			}
			rejects("territory_candidates", [&](auto& d) { d["bots"][difficulty]["territory_candidates"].SetInt(257); });
			rejects("aim_error_radians", [&](auto& d) { d["bots"][difficulty]["aim_error_radians"].SetDouble(-0.1); });
		}
	}
}

int wmain(int argc, wchar_t** argv)
{
	return acceptance::run_probe("bot driver", [&]
	{
		require(argc == 2, "Usage: bot_driver <staged-content-directory>");
		const std::filesystem::path content(argv[1]);
		const GameTuning tuning((content / "tuning.json").string().c_str());
		check_tuning(content);
		check_reactions_and_reserves(tuning);
		check_recovery_and_territory(tuning);
		check_private_sequences(tuning);
		check_visible_approach(tuning);
		check_refill_retreat(tuning);
		check_disabled_refill(tuning);
		check_umbrella_defence(tuning);
		bot_refill_acceptance::check_driver(tuning);
		bot_fill_acceptance::check_driver(tuning);
		{
			std::ifstream stream(content / "tuning.json", std::ios::binary);
			const std::string source{ std::istreambuf_iterator<char>(stream), {} };
			rapidjson::Document document; document.Parse(source.c_str());
			require(!document.HasParseError(), "Cannot parse bot tuning source fixture");
			document["bots"]["refill_off_enemy_paint"].SetBool(false);
			rapidjson::StringBuffer buffer;
			rapidjson::Writer<rapidjson::StringBuffer> writer(buffer); document.Accept(writer);
			check_refill_off_enemy_paint(tuning, GameTuning(labrador::parse_json(buffer.GetString(), "bot-unaware")));
		}
		check_mover_hold(tuning);
		check_standing_and_descent(tuning);
		bot_ascent_acceptance::check(tuning);
		bot_ascent_approach_acceptance::check(tuning);
		bot_ramp_acceptance::check(tuning);
		// Wide int spans (> INT_MAX) must not overflow signed int (F098).
		{
			BotRandom rng(123456789ull);
			bool saw_high = false;
			for (int i = 0; i < 64; ++i)
			{
				const int value = rng.between(-2000000000, 2000000000);
				require(value >= -2000000000 && value <= 2000000000,
					"BotRandom::between overflowed wide signed int range");
				if (value > 147483647) { saw_high = true; }
			}
			require(saw_high, "BotRandom::between wide-span test did not exercise offset > INT_MAX");
		}
		// Negative participant_count() must clamp to zero without calling body() (F100).
		{
			struct NegativeWorld final : BotWorld
			{
				int participant_count() const override { return -1; }
				BotBody body(int) const override { throw std::runtime_error("body() called on negative count"); }
				std::vector<PlayerTeam> gate_permissions() const override { return {}; }
				std::vector<PaintSurfaceSample> paint_surfaces() const override { return {}; }
				std::vector<RectangleF> obstacles(PlayerTeam) const override { return {}; }
				std::vector<MatchBotSupport> supports(PlayerTeam) const override { return {}; }
				std::vector<MatchBotRamp> ramps() const override { return {}; }
				std::optional<PlayerTeam> top_paint_team(Vector2F, PlayerTeam) const override { return std::nullopt; }
				std::vector<BotPlantedSub> planted_subs() const override { return {}; }
				bool line_of_sight(Vector2F, Vector2F) const override { return false; }
				bool traversal_line_of_sight(Vector2F, Vector2F, PlayerTeam) const override { return false; }
			} negative_world;
			MatchBotDriver driver(&tuning, { BotDifficulty::normal }, 77);
			std::vector<PlayerInputData> seats(1);
			driver.drive(seats, negative_world);
		}
		std::cout << "PASS shipping bot policy: all difficulties/six tools reaction, accuracy, ordinary inputs, reserve hysteresis/full-shot gate, endless paint bypasses refill holds/retreats/ground scans, refill retreat only within an enemy's reach, refill off enemy paint with paint underfoot (walking on, holding only before enemy paint ahead), bounded moving-support paint hold, death/respawn, jump/turn/drop and territory decisions, separate paint aim/standing targets, safe known-support descent, private seeded streams and contextual tuning rejection\n";
		return 0;
	});
}
