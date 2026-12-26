#include "game/pch.h"
#include "game/config/tuning.h"
#include "game/config/content_value.h"
#include "game/contracts/simulation.h"

#include "engine/assets/json.h"

#include <optional>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <vector>

using namespace labrador;
using namespace content_value;

namespace
{
	// Every object this file reads names its keys beside its reads, through
	// require_known_keys (content_value.h): a misspelt key, optional or not,
	// is refused at load. Vectors and sounds are objects too, so they are
	// read through the helpers below rather than content_value's own, which
	// presentation.json and the level files share and which do not check
	// keys yet.
	JsonValue known_object(const JsonValue& parent, const char* key,
		const std::vector<std::string_view>& known)
	{
		const JsonValue object = parent.object(key);
		require_known_keys(object, known);
		return object;
	}

	Vector2F read_xy(const JsonValue& parent, const char* key)
	{
		known_object(parent, key, { "x", "y" });
		return read_vector(parent, key);
	}

	Vector2F read_positive_xy(const JsonValue& parent, const char* key)
	{
		known_object(parent, key, { "x", "y" });
		return read_positive_vector(parent, key);
	}

	// An object keyed by projectile name, one member per kind.
	std::vector<std::string_view> projectile_keys()
	{
		return { projectile_names.begin(), projectile_names.end() };
	}

	// Enum parsers use JsonValue's source context for unknown names.

	ProjectileType read_projectile_type(const JsonValue& parent,
		const char* key)
	{
		const std::string name = parent.string(key);
		if (const std::optional<ProjectileType> type = projectile_from_name(name))
		{
			return *type;
		}

		std::string expected;
		for (const char* known : projectile_names)
		{
			expected += std::string(expected.empty() ? "" : ", ") + known;
		}
		throw std::runtime_error(parent.where() + ": '" + name +
			"' is not a projectile. Expected one of " + expected + ".");
	}

	AddPlayerVelocity read_add_player_velocity(const JsonValue& parent,
		const char* key)
	{
		const std::string name = parent.string(key);

		if (name == "none") { return AddPlayerVelocity::none; }
		if (name == "x_only") { return AddPlayerVelocity::x_only; }
		if (name == "y_only") { return AddPlayerVelocity::y_only; }
		if (name == "x_and_y") { return AddPlayerVelocity::x_and_y; }

		throw std::runtime_error(parent.where() + ": '" + name +
			"' is not a velocity mode. Expected one of none, x_only, y_only, "
			"x_and_y.");
	}

	DiffusionType read_diffusion_type(const JsonValue& parent, const char* key)
	{
		const std::string name = parent.string(key);

		if (name == "no_diffusion") { return DiffusionType::no_diffusion; }
		if (name == "linear_size") { return DiffusionType::linear_size; }
		if (name == "linear_size_and_col_rect")
		{
			return DiffusionType::linear_size_and_col_rect;
		}

		throw std::runtime_error(parent.where() + ": '" + name +
			"' is not a diffusion. Expected one of no_diffusion, linear_size, "
			"linear_size_and_col_rect.");
	}

	SoundTuning read_sound(const JsonValue& sound)
	{
		require_known_keys(sound, { "name", "volume" });
		SoundTuning tuning;
		tuning.name = sound.string("name");

		// Reject authored volumes outside [0, 1] before SoundBank clamps them.
		tuning.volume = read_unit(sound, "volume");
		return tuning;
	}

	SoundTuning read_sound(const JsonValue& parent, const char* key)
	{
		return read_sound(parent.object(key));
	}

	// Clips share the sheet and uniform texture declared on their parent.
	PlayerAnimationTuning read_animation(const JsonValue& parent,
		const char* key, const std::string& sheet, const std::string& uniform)
	{
		const JsonValue clip = known_object(parent, key, { "strip", "paint_strip", "frame_time" });

		PlayerAnimationTuning tuning;
		tuning.sheet = sheet;
		tuning.uniform_texture = uniform;
		tuning.strip = clip.string("strip");
		tuning.paint_strip = clip.identifier("paint_strip");
		tuning.frame_time = clip.has("frame_time")
			? std::optional<float>(read_positive(clip, "frame_time"))
			: std::nullopt;
		return tuning;
	}

	InputTuning read_input(const JsonValue& root)
	{
		const JsonValue json = known_object(root, "input", { "trigger_shoot_threshold",
			"trigger_jump_threshold", "movement_deadzone", "menu_engage_threshold",
			"menu_release_threshold" });
		InputTuning input;
		input.trigger_shoot_threshold = read_unit(json, "trigger_shoot_threshold");
		input.trigger_jump_threshold = read_unit(json, "trigger_jump_threshold");
		input.movement_deadzone = read_unit(json, "movement_deadzone");
		input.menu_engage_threshold = read_unit(json, "menu_engage_threshold");
		input.menu_release_threshold = read_unit(json, "menu_release_threshold");
		if (input.movement_deadzone >= 1.0f || input.menu_release_threshold <= 0.0f ||
			input.menu_release_threshold >= input.menu_engage_threshold)
		{
			throw std::runtime_error(json.where() +
				": movement_deadzone must be below 1; menu thresholds must satisfy 0 < release < engage <= 1.");
		}
		return input;
	}

	BotTuning read_bots(const JsonValue& root)
	{
		const JsonValue json = known_object(root, "bots", { "sight_distance", "reserve_low",
			"reserve_resume", "stuck_jump_steps", "stuck_turn_steps", "recovery_steps",
			"progress_window_steps", "progress_distance", "finish_dwell_steps",
			"deliberate_shot_interval", "refill_retreat_margin", "mover_hold_steps",
			"refill_off_enemy_paint", "sub_throw_miss", "sub_reserve", "easy", "normal", "hard" });
		BotTuning bots;
		bots.sight_distance = read_positive(json, "sight_distance");
		bots.reserve_low = read_unit(json, "reserve_low");
		bots.reserve_resume = read_unit(json, "reserve_resume");
		if (bots.reserve_resume <= bots.reserve_low)
		{
			throw std::runtime_error(json.where() + ": reserve_resume must exceed reserve_low.");
		}
		const auto steps = [](const JsonValue& value, const char* key)
		{
			const int count = value.integer(key);
			if (count < 1 || count > 3600)
			{
				throw std::runtime_error(value.where() + ": " + key + " must be between 1 and 3600 steps.");
			}
			return count;
		};
		bots.stuck_jump_steps = steps(json, "stuck_jump_steps");
		bots.stuck_turn_steps = steps(json, "stuck_turn_steps");
		bots.recovery_steps = steps(json, "recovery_steps");
		bots.progress_window_steps = steps(json, "progress_window_steps");
		bots.progress_distance = read_positive(json, "progress_distance");
		bots.finish_dwell_steps = steps(json, "finish_dwell_steps");
		bots.deliberate_shot_interval = read_positive(json, "deliberate_shot_interval");
		bots.refill_retreat_margin = read_positive(json, "refill_retreat_margin");
		bots.mover_hold_steps = steps(json, "mover_hold_steps");
		bots.refill_off_enemy_paint = json.boolean("refill_off_enemy_paint");
		bots.sub_throw_miss = read_positive(json, "sub_throw_miss");
		bots.sub_reserve = read_unit(json, "sub_reserve");
		if (bots.sub_reserve <= bots.reserve_low)
		{
			throw std::runtime_error(json.where() + ": sub_reserve must exceed reserve_low.");
		}
		if (bots.stuck_turn_steps <= bots.stuck_jump_steps)
		{
			throw std::runtime_error(json.where() + ": stuck_turn_steps must exceed stuck_jump_steps.");
		}
		static_assert(std::tuple_size_v<decltype(bots.difficulties)> == bot_difficulties.size());
		for (size_t index = 0; index < bots.difficulties.size(); ++index)
		{
			const JsonValue entry = known_object(json, bot_difficulty_key(bot_difficulties[index]), { "reaction_steps",
				"replan_steps", "territory_candidates", "aim_error_radians" });
			BotDifficultyTuning& difficulty = bots.difficulties[index];
			difficulty.reaction_steps = steps(entry, "reaction_steps");
			difficulty.replan_steps = steps(entry, "replan_steps");
			difficulty.territory_candidates = entry.integer("territory_candidates");
			if (difficulty.territory_candidates < 1 || difficulty.territory_candidates > 256)
			{
				throw std::runtime_error(entry.where() + ": territory_candidates must be between 1 and 256.");
			}
			difficulty.aim_error_radians = read_number_in(entry, "aim_error_radians", 0.0f, pi);
		}
		return bots;
	}

	std::array<HandicapTuning, handicaps::count> read_handicaps(const JsonValue& root)
	{
		const JsonValue json = known_object(root, "handicaps", { "none", "plus_one", "plus_two" });
		std::array<HandicapTuning, handicaps::count> result{};
		const char* names[]{ "none", "plus_one", "plus_two" };
		static_assert(std::size(names) == handicaps::count);
		for (size_t index = 0; index < result.size(); ++index)
		{
			const JsonValue entry = known_object(json, names[index],
				{ "damage_taken", "paint_refill" });
			HandicapTuning& level = result[index];
			level.damage_taken = read_unit(entry, "damage_taken");
			if (!(level.damage_taken > 0.0f))
			{
				throw std::runtime_error(entry.where() + ": 'damage_taken' must be greater than zero.");
			}
			level.paint_refill = read_finite(entry, "paint_refill");
			if (!(level.paint_refill >= 1.0f))
			{
				throw std::runtime_error(entry.where() + ": 'paint_refill' must be at least 1.");
			}
			// A boost is help, so each level gives at least the one below it.
			if (index > 0 && (level.damage_taken > result[index - 1].damage_taken ||
				level.paint_refill < result[index - 1].paint_refill))
			{
				throw std::runtime_error(entry.where() + ": a handicap level must not boost less than the level below it.");
			}
		}
		if (result[0].damage_taken != 1.0f || result[0].paint_refill != 1.0f)
		{
			throw std::runtime_error(json.where() + ": 'none' must leave damage_taken and paint_refill at 1.");
		}
		return result;
	}

	RumbleProfile read_rumble(const JsonValue& root)
	{
		constexpr const char* names[]{ "hit", "elimination", "hard_landing", "dry_fire",
			"hit_confirm", "kill_confirm", "fire_heavy" };
		static_assert(std::size(names) == rumble_event_count);
		const JsonValue json = known_object(root, "rumble", { std::begin(names), std::end(names) });
		RumbleProfile profile;
		for (size_t index = 0; index < profile.size(); ++index)
		{
			const JsonValue pulse = known_object(json, names[index],
				{ "low_frequency", "high_frequency", "duration" });
			profile[index] = { { read_unit(pulse, "low_frequency"), read_unit(pulse, "high_frequency") },
				read_number_in(pulse, "duration", 0.0f, maximum_rumble_pulse_seconds) };
		}
		return profile;
	}

	MatchTuning read_match(const JsonValue& root)
	{
		const JsonValue json = known_object(root, "match", { "duration", "duration_choices",
			"countdown", "zoom_out", "overview", "replay", "sounds",
			"opening", "reveal" });

		MatchTuning match;

		// Require a playable duration and a positive divisor for the zoom-out ratio.
		match.duration = read_positive(json, "duration");
		const JsonValue choices = json.array("duration_choices");
		for (size_t index = 0; index < choices.size(); ++index)
		{
			require_known_keys(choices.at(index), { "seconds" });
			match.duration_choices.push_back(read_positive(choices.at(index), "seconds"));
		}
		if (match.duration_choices.empty())
		{
			throw std::runtime_error(choices.where() + ": must contain a match duration.");
		}
		match.zoom_out = read_positive(json, "zoom_out");

		// Zero skips the overview; the countdown holds the opening push, so is
		// checked against it below. Both are timers that run before or after
		// the match, so neither is compared with its duration.
		match.countdown = read_non_negative(json, "countdown");
		match.overview = read_non_negative(json, "overview");
		match.replay = read_positive(json, "replay");

		const JsonValue sounds = known_object(json, "sounds", { "countdown", "go", "time_up",
			"last_ten", "hurry_up", "zoom_out", "room_tone", "hover", "click", "sigh", "chair",
			"glass_in", "close", "celebrate", "slump", "colour_in", "skip", "undo" });
		match.countdown_sound = read_sound(sounds, "countdown");
		match.go_sound = read_sound(sounds, "go");
		match.time_up_sound = read_sound(sounds, "time_up");
		match.last_ten_sound = read_sound(sounds, "last_ten");
		match.hurry_up_sound = read_sound(sounds, "hurry_up");
		match.zoom_out_sound = read_sound(sounds, "zoom_out");
		match.room_tone_sound = read_sound(sounds, "room_tone");
		match.hover_sound = read_sound(sounds, "hover");
		match.click_sound = read_sound(sounds, "click");
		match.sigh_sound = read_sound(sounds, "sigh");
		match.chair_sound = read_sound(sounds, "chair");
		match.glass_in_sound = read_sound(sounds, "glass_in");
		match.close_sound = read_sound(sounds, "close");
		match.celebrate_sound = read_sound(sounds, "celebrate");
		match.slump_sound = read_sound(sounds, "slump");
		match.colour_in_sound = read_sound(sounds, "colour_in");
		match.skip_sound = read_sound(sounds, "skip");
		match.undo_sound = read_sound(sounds, "undo");

		const JsonValue opening = known_object(json, "opening",
			{ "settle", "preview", "undo", "leave", "push" });
		match.opening.settle = read_non_negative(opening, "settle");
		match.opening.preview = read_positive(opening, "preview");
		match.opening.undo = read_non_negative(opening, "undo");
		match.opening.leave = read_positive(opening, "leave");
		match.opening.push = read_positive(opening, "push");
		const JsonValue reveal = known_object(json, "reveal",
			{ "walk_in", "hover", "decide", "show", "leave", "react" });
		match.reveal.walk_in = read_positive(reveal, "walk_in");
		match.reveal.hover = read_positive(reveal, "hover");
		match.reveal.decide = read_positive(reveal, "decide");
		match.reveal.show = read_positive(reveal, "show");
		match.reveal.leave = read_positive(reveal, "leave");
		match.reveal.react = read_positive(reveal, "react");
		if (match.opening.push > match.countdown)
		{
			throw std::runtime_error(opening.where() +
				": 'push' happens inside the countdown, so it cannot be longer.");
		}

		return match;
	}

	PaintTuning read_paint(const JsonValue& root)
	{
		const JsonValue json = known_object(root, "paint", { "size", "thickness", "sheet",
			"frame", "splash", "visual", "gate", "fill", "sound_bank", "splash_sounds",
			"capture_sound", "dud_sound", "impact_sounds", "min_impact_interval",
			"min_capture_interval" });

		PaintTuning paint;

		// Positive tile lengths are required to derive finite strip counts.
		paint.size = read_positive_xy(json, "size");

		paint.thickness = read_positive(json, "thickness");
		paint.sheet = json.string("sheet");
		paint.frame = json.string("frame");

		const JsonValue splash = known_object(json, "splash", { "sheet", "animations" });
		paint.splash_sheet = splash.string("sheet");
		const JsonValue animations = known_object(splash, "animations", projectile_keys());
		const auto splash_animation = [&](ProjectileType type, const char* key)
		{
			paint.splash_animations[static_cast<size_t>(type)] = animations.string(key);
		};
		for_each_projectile(splash_animation);

		const JsonValue visual = known_object(json, "visual", { "edge_width", "wet_duration",
			"wet_highlight", "settle_depth", "splash_scale", "runoff" });
		paint.edge_width = read_positive(visual, "edge_width");
		paint.wet_duration = read_positive(visual, "wet_duration");
		paint.wet_highlight = read_unit(visual, "wet_highlight");
		paint.settle_depth = read_positive(visual, "settle_depth");
		paint.splash_scale = read_positive(visual, "splash_scale");
		if (!(paint.edge_width < paint.thickness))
		{
			throw std::runtime_error(visual.where() +
				": 'edge_width' must leave visible team paint inside the tile thickness.");
		}
		const JsonValue runoff = known_object(visual, "runoff", { "delay", "duration",
			"distance", "width", "bead_height", "trail_length", "trail_width",
			"keyline_width", "face_inset", "shade", "highlight" });
		paint.runoff.delay = read_unit(runoff, "delay");
		const auto positive_runoff = [&](const char* key, float high)
		{
			const float value = read_number_in(runoff, key, 0.0f, high);
			if (!(value > 0.0f))
			{
				throw std::runtime_error(runoff.where() + ": '" + key +
					"' must be greater than zero.");
			}
			return value;
		};
		paint.runoff.duration = positive_runoff("duration", 2.0f);
		paint.runoff.distance = positive_runoff("distance", 64.0f);
		paint.runoff.width = positive_runoff("width", 16.0f);
		paint.runoff.bead_height = positive_runoff("bead_height", 32.0f);
		paint.runoff.trail_length = positive_runoff("trail_length", 64.0f);
		paint.runoff.trail_width = positive_runoff("trail_width", 16.0f);
		paint.runoff.keyline_width = positive_runoff("keyline_width", 8.0f);
		paint.runoff.face_inset = read_number_in(runoff, "face_inset", 0.0f, 16.0f);
		paint.runoff.shade = read_unit(runoff, "shade");
		paint.runoff.highlight = read_unit(runoff, "highlight");
		if (!(paint.runoff.width + paint.runoff.face_inset <=
			paint.thickness - paint.edge_width))
		{
			throw std::runtime_error(runoff.where() +
				": 'width' and 'face_inset' must fit inside thickness minus edge_width.");
		}
		if (!(paint.runoff.trail_width <= paint.runoff.width))
		{
			throw std::runtime_error(runoff.where() +
				": 'trail_width' must not exceed width.");
		}
		if (!(paint.runoff.keyline_width * 2.0f < paint.runoff.width &&
			paint.runoff.keyline_width * 2.0f < paint.runoff.bead_height))
		{
			throw std::runtime_error(runoff.where() +
				": 'keyline_width' must leave visible paint inside width and bead_height.");
		}

		paint.gate_open_share = read_unit(known_object(json, "gate", { "open_share" }), "open_share");
		const JsonValue fill = known_object(json, "fill", { "open_share", "cooldown", "burst_sound" });
		paint.fill.open_share = read_unit(fill, "open_share");
		paint.fill.cooldown = read_positive(fill, "cooldown");
		paint.fill.burst_sound = read_sound(fill, "burst_sound");

		paint.sound_bank = json.string("sound_bank");
		const JsonValue choices = json.array("splash_sounds");
		if (choices.size() == 0)
		{
			throw std::runtime_error(choices.where() +
				": at least one splash sound is required.");
		}
		paint.splash_sounds.reserve(choices.size());
		for (size_t i = 0; i < choices.size(); ++i)
		{
			paint.splash_sounds.push_back(read_sound(choices.at(i)));
		}
		paint.capture_sound = read_sound(json, "capture_sound");
		paint.dud_sound = read_sound(json, "dud_sound");
		const JsonValue impacts = known_object(json, "impact_sounds", projectile_keys());
		const auto impact = [&](ProjectileType type, const char* key)
		{
			paint.impact_sounds[static_cast<size_t>(type)] = read_sound(impacts, key);
		};
		for_each_projectile(impact);
		paint.min_impact_interval = read_positive(json, "min_impact_interval");
		paint.min_capture_interval = read_positive(json, "min_capture_interval");
		return paint;
	}

	PlayerMovementSounds read_movement_sounds(const JsonValue& player)
	{
		const JsonValue json = known_object(player, "movement_sounds", { "land", "step",
			"step_painted", "step_enemy", "skid", "landing_full_speed", "landing_min_gain",
			"stride_distance", "min_step_interval", "skid_min_speed", "skid_repeat_delay" });
		PlayerMovementSounds sounds;
		const auto read_choices = [&json](const char* key)
		{
			const JsonValue choices = json.array(key);
			if (choices.size() == 0)
			{
				throw std::runtime_error(choices.where() +
					": at least one movement sound is required.");
			}
			std::vector<SoundTuning> result;
			result.reserve(choices.size());
			for (size_t i = 0; i < choices.size(); ++i)
			{
				result.push_back(read_sound(choices.at(i)));
			}
			return result;
		};
		sounds.land = read_choices("land");
		sounds.step = read_choices("step");
		sounds.step_painted = read_choices("step_painted");
		sounds.step_enemy = read_sound(json, "step_enemy");
		sounds.skid = read_sound(json, "skid");
		sounds.landing_full_speed = read_positive(json, "landing_full_speed");
		sounds.landing_min_gain = read_unit(json, "landing_min_gain");
		sounds.stride_distance = read_positive(json, "stride_distance");
		sounds.min_step_interval = read_positive(json, "min_step_interval");
		sounds.skid_min_speed = read_positive(json, "skid_min_speed");
		sounds.skid_repeat_delay = read_positive(json, "skid_repeat_delay");
		return sounds;
	}

	PaintUnderfootTuning read_paint_underfoot(const JsonValue& player)
	{
		PaintUnderfootTuning result;
		if (!player.has("paint_underfoot")) { return result; }
		const JsonValue json = known_object(player, "paint_underfoot", { "enabled",
			"own_speed_multiplier", "own_ammo_regen_multiplier", "enemy_speed_multiplier",
			"enemy_ammo_regen_multiplier", "enemy_blocks_health_regen" });
		result.enabled = json.boolean("enabled");
		const auto at_least_one = [&](const char* key)
		{
			const float value = read_finite(json, key);
			if (!(value >= 1.0f))
			{ throw std::runtime_error(json.where() + ": '" + key + "' must be at least 1."); }
			return value;
		};
		result.own_speed_multiplier = at_least_one("own_speed_multiplier");
		result.own_ammo_regen_multiplier = at_least_one("own_ammo_regen_multiplier");
		result.enemy_speed_multiplier = read_unit(json, "enemy_speed_multiplier");
		if (!(result.enemy_speed_multiplier > 0.0f))
		{ throw std::runtime_error(json.where() + ": 'enemy_speed_multiplier' must be greater than zero."); }
		result.enemy_ammo_regen_multiplier = read_unit(json, "enemy_ammo_regen_multiplier");
		result.enemy_blocks_health_regen = json.has("enemy_blocks_health_regen") &&
			json.boolean("enemy_blocks_health_regen");
		return result;
	}

	// Every rule that holds paint underfoot against another block, run once
	// those are read: its speed multipliers against the player's horizontal
	// rates, its refill multipliers against weapons.ammo_regen_rate, and the
	// fastest boosted refill against each handicap. read_paint_underfoot
	// checks the block on its own.
	void validate_paint_underfoot(const JsonValue& root, const PlayerTuning& player,
		float ammo_regen_rate, const std::array<HandicapTuning, handicaps::count>& levels)
	{
		const PaintUnderfootTuning& underfoot = player.paint_underfoot;
		const JsonValue player_json = root.object("player");
		if (!std::isfinite(player.x_deacceleration + player.x_acceleration))
		{
			throw std::runtime_error(player_json.where() +
				": 'x_deacceleration' plus 'x_acceleration' produces non-finite horizontal braking.");
		}
		if (player_json.has("paint_underfoot"))
		{
			const JsonValue effect = player_json.object("paint_underfoot");
			const auto speed = [&](float multiplier, const char* multiplier_key)
			{
				const auto rate = [&](float base, const char* key, bool may_be_zero)
				{
					const float derived = base * multiplier;
					if (!std::isfinite(derived) || !(may_be_zero ? derived >= 0.0f : derived > 0.0f))
					{ throw std::runtime_error(effect.where() + ": '" + multiplier_key +
						"' times player." + key + " must be finite and retain a usable magnitude."); }
				};
				rate(player.x_initial_velocity, "x_initial_velocity", false);
				rate(player.x_acceleration, "x_acceleration", true);
				rate(player.x_deacceleration, "x_deacceleration", false);
				rate(player.max_velocity.x, "max_velocity.x", false);
				if (!std::isfinite(player.x_deacceleration * multiplier + player.x_acceleration * multiplier))
				{ throw std::runtime_error(effect.where() + ": '" + multiplier_key + "' produces non-finite horizontal braking."); }
			};
			speed(underfoot.own_speed_multiplier, "own_speed_multiplier");
			speed(underfoot.enemy_speed_multiplier, "enemy_speed_multiplier");
			const auto recovery = [&](float multiplier, const char* key)
			{
				if (!std::isfinite(ammo_regen_rate * multiplier))
				{ throw std::runtime_error(effect.where() + ": '" + key + "' times weapons.ammo_regen_rate must be finite."); }
			};
			recovery(underfoot.own_ammo_regen_multiplier, "own_ammo_regen_multiplier");
			recovery(underfoot.enemy_ammo_regen_multiplier, "enemy_ammo_regen_multiplier");
		}
		// The fastest refill a boosted player can reach on their own paint.
		const float own = underfoot.enabled ? underfoot.own_ammo_regen_multiplier : 1.0f;
		for (const HandicapTuning& level : levels)
		{
			if (!std::isfinite(ammo_regen_rate * own * level.paint_refill))
			{
				throw std::runtime_error(root.object("handicaps").where() +
					": 'paint_refill' times weapons.ammo_regen_rate and paint underfoot must be finite.");
			}
		}
	}

	PlayerTuning read_player(const JsonValue& root)
	{
		const JsonValue json = known_object(root, "player", { "size", "max_velocity",
			"x_initial_velocity", "x_acceleration", "x_deacceleration", "paint_underfoot",
			"ramp_gravity_multiplier", "gravity", "jump_launch_velocity", "jump_acceleration",
			"jump_max_time", "jump_buffer_time", "ledge_grace_time", "drop_down_velocity",
			"drop_down_analog_threshold", "starting_health", "health_regen_delay",
			"health_regen_rate", "respawn_delay", "damage_sound_delay", "sound_bank",
			"sounds", "redraw_sounds", "movement_sounds", "animations" });

		PlayerTuning player;
		// A zero, negative or non-finite extent or speed cap would leave the
		// per-stage anti-tunnelling bound (game/config/tunnelling_limits.h) meaning
		// nothing, so the tuning half of that check is refusing one at load.
		player.size = read_positive_xy(json, "size");
		player.max_velocity = read_positive_xy(json, "max_velocity");
		// The three horizontal rates are magnitudes: Player::update takes their
		// direction from the stick. A zero first step could never leave rest,
		// and braking divides by x_deacceleration (plus x_acceleration, which
		// may be zero for a constant run) and is what stops a released stick.
		player.x_initial_velocity = read_positive(json, "x_initial_velocity");
		player.x_acceleration = read_non_negative(json, "x_acceleration");
		player.x_deacceleration = read_positive(json, "x_deacceleration");
		player.paint_underfoot = read_paint_underfoot(json);
		// A multiplier on gravity; a negative one would turn it round on a ramp.
		player.ramp_gravity_multiplier = read_non_negative(json, "ramp_gravity_multiplier");
		// The vertical rates carry a direction in their sign (y is down), so
		// only finiteness is required of them.
		player.gravity = read_finite(json, "gravity");
		if (!std::isfinite(player.gravity * player.ramp_gravity_multiplier))
		{
			throw std::runtime_error(json.where() +
				": 'gravity' times 'ramp_gravity_multiplier' must be finite.");
		}
		player.jump_launch_velocity = read_finite(json, "jump_launch_velocity");
		player.jump_acceleration = read_finite(json, "jump_acceleration");
		// Zero leaves a jump with its launch velocity and no held boost.
		player.jump_max_time = read_non_negative(json, "jump_max_time");
		player.jump_buffer_time = read_number_in(json, "jump_buffer_time", 0.0f, 1.0f);
		player.ledge_grace_time = read_number_in(json, "ledge_grace_time", 0.0f, 1.0f);
		player.drop_down_velocity = read_finite(json, "drop_down_velocity");
		// Compared with a stick axis, which is -1..1.
		player.drop_down_analog_threshold = read_unit(json, "drop_down_analog_threshold");
		player.starting_health = read_positive(json, "starting_health");
		player.health_regen_delay = read_non_negative(json, "health_regen_delay");
		player.health_regen_rate = read_non_negative(json, "health_regen_rate");
		player.respawn_delay = read_non_negative(json, "respawn_delay");
		player.damage_sound_delay = read_non_negative(json, "damage_sound_delay");

		player.sound_bank = json.string("sound_bank");

		const JsonValue sounds = known_object(json, "sounds",
			{ "damage", "death", "jump", "respawn", "hit_confirm" });
		player.damage_sound = read_sound(sounds, "damage");
		player.death_sound = read_sound(sounds, "death");
		player.jump_sound = read_sound(sounds, "jump");
		player.respawn_sound = read_sound(sounds, "respawn");
		player.hit_confirm_sound = read_sound(sounds, "hit_confirm");
		const JsonValue redraw = json.array("redraw_sounds");
		if (redraw.size() != player.redraw_sounds.size())
		{
			throw std::runtime_error(redraw.where() +
				": a separate redraw sound is required for each of the four players.");
		}
		for (size_t i = 0; i < player.redraw_sounds.size(); ++i)
		{
			player.redraw_sounds[i] = read_sound(redraw.at(i));
			for (size_t previous = 0; previous < i; ++previous)
			{
				if (player.redraw_sounds[i].name == player.redraw_sounds[previous].name)
				{
					throw std::runtime_error(redraw.at(i).where() +
						": each redraw sound must name a separate effect instance.");
				}
			}
		}
		player.movement_sounds = read_movement_sounds(json);

		const JsonValue animations = known_object(json, "animations", { "sheet", "uniform",
			"run_speed", "idle", "walk", "running", "jumping", "falling", "takeoff", "land", "fire",
			"hurt", "elimination" });
		// Above this ground speed the running clip plays instead of walk.
		player.run_speed = read_positive(animations, "run_speed");
		const std::string sheet = animations.string("sheet");
		const std::string uniform = animations.string("uniform");
		player.idle = read_animation(animations, "idle", sheet, uniform);
		player.walk = read_animation(animations, "walk", sheet, uniform);
		player.running = read_animation(animations, "running", sheet, uniform);
		player.jumping = read_animation(animations, "jumping", sheet, uniform);
		player.falling = read_animation(animations, "falling", sheet, uniform);
		player.takeoff = read_animation(animations, "takeoff", sheet, uniform);
		player.land = read_animation(animations, "land", sheet, uniform);
		player.fire = read_animation(animations, "fire", sheet, uniform);
		player.hurt = read_animation(animations, "hurt", sheet, uniform);
		player.elimination = read_animation(animations, "elimination", sheet, uniform);

		return player;
	}

	WeaponLoopSounds read_loop_sounds(const JsonValue& json)
	{
		WeaponLoopSounds sounds;
		if (!json.has("loop_sounds"))
		{
			return sounds;
		}

		const JsonValue block = known_object(json, "loop_sounds", { "team_a", "team_b" });

		const auto read_team = [&block](const char* key,
			std::array<std::string, 4>& into)
		{
			const JsonValue names = block.array(key);
			if (names.size() != into.size())
			{
				throw std::runtime_error(names.where() +
					": a loop sound is needed for each of the four players, "
					"and this names " + std::to_string(names.size()) + ".");
			}
			for (size_t i = 0; i < into.size(); i++)
			{
				into[i] = names.at(i).as_string();
			}
		};

		read_team("team_a", sounds.team_a);
		read_team("team_b", sounds.team_b);
		sounds.present = true;
		return sounds;
	}

	// Each weapon's own keys, so a field its class does
	// not act on is a mistake in that weapon's block. The held-fire tools
	// (sprayer, roller, mister) loop, so they take loop_sounds and a stop cue;
	// the one-shot tools (sniper, bucket) override the firing sound and wait
	// out a cooldown, so they take a ready cue; RelativeVelocityWeapon's
	// (sprayer, mister, bucket) add the player's velocity; the roller alone
	// tilts, lifts and settles.
	struct WeaponKeys
	{
		std::vector<std::string_view> weapon;
		std::vector<std::string_view> feedback;
	};

	WeaponKeys weapon_keys(WeaponType type)
	{
		WeaponKeys keys{
			{ "offset", "size", "nozzle_offset", "shoot_interval", "starting_vel_length",
				"ammo_usage", "sheet", "frame", "projectile", "sound_bank", "shoot_sound",
				"feedback_sounds" },
			{ "empty", "recovered", "empty_repeat_delay", "low" } };
		const auto add = [](std::vector<std::string_view>& into,
			std::initializer_list<std::string_view> more)
		{
			into.insert(into.end(), more.begin(), more.end());
		};
		switch (type)
		{
		case WeaponType::sprayer:
		case WeaponType::mister:
			add(keys.weapon, { "add_player_velocity", "player_velocity_amount", "loop_sounds" });
			add(keys.feedback, { "stop" });
			break;
		case WeaponType::sniper:
			add(keys.feedback, { "ready" });
			break;
		case WeaponType::roller:
			add(keys.weapon, { "aim_tilt", "loop_sounds" });
			add(keys.feedback, { "stop", "lift", "settle" });
			break;
		case WeaponType::bucket:
			add(keys.weapon, { "add_player_velocity", "player_velocity_amount" });
			add(keys.feedback, { "ready" });
			break;
		case WeaponType::umbrella:
			add(keys.weapon, { "add_player_velocity", "player_velocity_amount", "pellets", "spread", "canopy" });
			break;
		default:
			throw std::logic_error("weapon " + std::to_string(static_cast<int>(type)) +
				" has no key list in tuning.cpp");
		}
		return keys;
	}

	WeaponTuning read_weapon(const JsonValue& weapons, const char* key, WeaponType type)
	{
		const WeaponKeys keys = weapon_keys(type);
		const JsonValue json = known_object(weapons, key, keys.weapon);

		WeaponTuning weapon;
		WeaponDetails& details = weapon.details;
		details.offset = read_xy(json, "offset");
		details.size = read_positive_xy(json, "size");
		details.nozzle_offset = read_xy(json, "nozzle_offset");
		// Zero fires every update; the sprayer and roller are authored so.
		details.shoot_interval = read_non_negative(json, "shoot_interval");
		details.starting_vel_length = read_non_negative(json, "starting_vel_length");
		// Not compared with weapons.starting_ammo: a tank too small for one
		// shot is a tool that reads as empty, which is a state, not a crash.
		details.ammo_usage = read_non_negative(json, "ammo_usage");
		details.sheet_name = json.string("sheet");
		details.frame_name = json.string("frame");
		details.proj_type = read_projectile_type(json, "projectile");
		details.sound_bank_name = json.string("sound_bank");
		if (type == WeaponType::umbrella)
		{
			if (details.proj_type != ProjectileType::pellet)
				throw std::runtime_error(json.where() + ": umbrella 'projectile' must be 'pellet'.");
			weapon.pellets = json.integer("pellets");
			if (weapon.pellets < 1 || weapon.pellets > 32)
				throw std::runtime_error(json.where() + ": 'pellets' must be from 1 to 32.");
			weapon.spread = read_number_in(json, "spread", 0.0f, pi);
			const JsonValue canopy = known_object(json, "canopy",
				{ "size", "reach", "hits", "recover", "sheet", "open_frame", "cracked_frame", "shut_frame",
					"open_sound", "block_sound", "break_sound" });
			weapon.canopy.size = read_positive_xy(canopy, "size");
			weapon.canopy.sheet = canopy.string("sheet");
			weapon.canopy.open_frame = canopy.string("open_frame");
			weapon.canopy.cracked_frame = canopy.string("cracked_frame");
			weapon.canopy.shut_frame = canopy.string("shut_frame");
			weapon.canopy.reach = read_positive(canopy, "reach");
			weapon.canopy.hits = canopy.integer("hits");
			if (weapon.canopy.hits < 1 || weapon.canopy.hits > CanopyTuning::max_hits)
				throw std::runtime_error(canopy.where() + ": 'hits' must be from 1 to " +
					std::to_string(CanopyTuning::max_hits) + ".");
			weapon.canopy.recover = read_positive(canopy, "recover");
			weapon.canopy.open_sound = read_sound(canopy, "open_sound");
			weapon.canopy.block_sound = read_sound(canopy, "block_sound");
			weapon.canopy.break_sound = read_sound(canopy, "break_sound");
		}
		if (type == WeaponType::roller)
		{
			weapon.aim_tilt = read_number_in(json, "aim_tilt", 0.0f, pi_over_2);
			if (!(weapon.aim_tilt < pi_over_2))
			{
				throw std::runtime_error(json.where() +
					": 'aim_tilt' must be less than pi/2 radians to keep left and right facing distinct.");
			}
		}

		// Use the shared volume validation even though WeaponDetails stores separate fields.
		const SoundTuning shoot_sound = read_sound(json, "shoot_sound");
		details.shoot_sound_name = shoot_sound.name;
		details.shoot_sound_volume = shoot_sound.volume;

		if (json.has("add_player_velocity"))
		{
			weapon.relative.add_vel =
				read_add_player_velocity(json, "add_player_velocity");
			weapon.relative.player_vel_amount =
				read_finite(json, "player_velocity_amount");
		}
		else if (json.has("player_velocity_amount"))
		{
			throw std::runtime_error(json.where() +
				": 'player_velocity_amount' requires 'add_player_velocity'.");
		}

		weapon.loop_sounds = read_loop_sounds(json);
		const JsonValue feedback = known_object(json, "feedback_sounds", keys.feedback);
		weapon.feedback_sounds.empty = read_sound(feedback, "empty");
		weapon.feedback_sounds.recovered = read_sound(feedback, "recovered");
		weapon.feedback_sounds.empty_repeat_delay = read_positive(feedback, "empty_repeat_delay");
		const auto optional_sound = [&feedback](const char* name) -> std::optional<SoundTuning>
		{
			return feedback.has(name) ? std::optional<SoundTuning>(read_sound(feedback, name)) : std::nullopt;
		};
		weapon.feedback_sounds.stop = optional_sound("stop");
		weapon.feedback_sounds.ready = optional_sound("ready");
		weapon.feedback_sounds.lift = optional_sound("lift");
		weapon.feedback_sounds.settle = optional_sound("settle");
		weapon.feedback_sounds.low = optional_sound("low");
		return weapon;
	}

	ProjectileTuning read_projectile(const JsonValue& projectiles,
		const char* key, ProjectileType type, float wind_stop_factor,
		bool accepts_backdrop_splat = false)
	{
		// The mist alone fans its shots, and spray and mist are the two
		// DiffusingProjectiles, the only kinds that act on a diffusion block.
		std::vector<std::string_view> known{ "gravity", "wind_resistance",
			"delete_timer", "player_damage", "size", "collision_size", "sheet", "animation" };
		if (type == ProjectileType::mist)
		{
			known.push_back("spread_step");
		}
		if (type == ProjectileType::spray || type == ProjectileType::mist)
		{
			known.push_back("diffusion");
		}
		if (accepts_backdrop_splat)
		{
			known.push_back("backdrop_splat_radius");
		}
		const JsonValue json = known_object(projectiles, key, known);

		ProjectileTuning projectile;
		ProjectileDetails& details = projectile.details;
		details.gravity = read_finite(json, "gravity");
		details.wind_resistance = read_non_negative(json, "wind_resistance");
		projectile.wind_stop_factor = wind_stop_factor;
		if (!std::isfinite(details.wind_resistance * wind_stop_factor))
		{
			throw std::runtime_error(json.where() +
				": 'wind_resistance' times 'projectiles.wind_stop_factor' must produce a finite horizontal stop speed.");
		}
		if (type == ProjectileType::mist)
		{
			// The two outer pellets stay within a half-turn forward fan.
			projectile.spread_step = read_number_in(json, "spread_step", 0.0f, pi / 4.0f);
		}
		if (json.has("backdrop_splat_radius"))
		{
			projectile.backdrop_splat_radius = read_non_negative(json, "backdrop_splat_radius");
		}
		// A shot that is deleted the update it is made never exists.
		details.delete_timer = read_positive(json, "delete_timer");
		details.player_damage = read_non_negative(json, "player_damage");
		details.size = read_positive_xy(json, "size");
		details.col_rect_size = read_positive_xy(json, "collision_size");
		details.sheet_name = json.string("sheet");
		details.animation_strip_name = json.string("animation");

		if (json.has("diffusion"))
		{
			const JsonValue diffusion = known_object(json, "diffusion",
				{ "type", "start_time", "end_time", "end_scale" });
			projectile.diffusion.type = read_diffusion_type(diffusion, "type");
			projectile.diffusion.start_time = read_non_negative(diffusion, "start_time");
			projectile.diffusion.end_time = read_non_negative(diffusion, "end_time");
			projectile.diffusion.end_scale = read_positive_xy(diffusion, "end_scale");
			// Equal times are a step to end_scale; a reversed pair would skip
			// the growth the block describes.
			if (!(projectile.diffusion.start_time <= projectile.diffusion.end_time))
			{
				throw std::runtime_error(diffusion.where() + ": 'start_time' is " +
					number_text(projectile.diffusion.start_time) + ", after 'end_time' (" +
					number_text(projectile.diffusion.end_time) + ").");
			}
		}

		return projectile;
	}

	SubTuning read_sub(const JsonValue& subs, SubType type, const char* key,
		const Vector2F& max_velocity, float wind_stop_factor)
	{
		std::vector<std::string_view> members{ "cost", "cooldown",
			"throw_speed", "burst_count", "burst_speed", "body", "burst",
			"sound_bank", "throw_sound", "empty_sound" };
		const bool planted = type == SubType::sprinkler || type == SubType::wall;
		if (type == SubType::grenade) { members.push_back("burst_sound"); }
		if (planted) { members.insert(members.end(), { "interval", "lifetime", "hits" }); }
		if (type == SubType::wall) { members.push_back("reach"); }
		const JsonValue json = known_object(subs, key, members);
		SubTuning sub;
		// A sub that costs nothing is a second free tool. Like a shot's
		// ammo_usage, not compared with weapons.starting_ammo: a tank too small
		// for the cost is a sub that reads as empty, which is a state, not a
		// crash (fixtures shrink the tank and keep the shipped subs).
		sub.cost = read_positive(json, "cost");
		sub.cooldown = read_non_negative(json, "cooldown");
		sub.throw_speed = read_positive(json, "throw_speed");
		sub.burst_count = json.integer("burst_count");
		// Enough drops to make a ring, and few enough that one burst stays a
		// handful of projectiles beside four players' tools.
		if (sub.burst_count < 1 || sub.burst_count > 32)
		{
			throw std::runtime_error(json.where() + ": 'burst_count' is " +
				std::to_string(sub.burst_count) + "; it must be from 1 to 32.");
		}
		sub.burst_speed = read_positive(json, "burst_speed");
		// Both are paint balls: the bucket's kind, swept like it.
		sub.body = read_projectile(json, "body", ProjectileType::ball, wind_stop_factor);
		sub.body.max_velocity = max_velocity;
		sub.burst = read_projectile(json, "burst", ProjectileType::ball, wind_stop_factor);
		sub.burst.max_velocity = max_velocity;
		sub.sound_bank = json.string("sound_bank");
		sub.throw_sound = read_sound(json, "throw_sound");
		if (type == SubType::grenade) { sub.burst_sound = read_sound(json, "burst_sound"); }
		sub.empty_sound = read_sound(json, "empty_sound");
		if (planted)
		{
			// A spray every step at most, and a sprinkler that outlasts one.
			sub.interval = read_positive(json, "interval");
			if (sub.interval < simulation::seconds_per_step)
			{
				throw std::runtime_error(json.where() + ": 'interval' is " + number_text(sub.interval) +
					", shorter than one step; it must be at least " +
					number_text(simulation::seconds_per_step) + ".");
			}
			sub.lifetime = read_positive(json, "lifetime");
			if (sub.lifetime < sub.interval)
			{
				throw std::runtime_error(json.where() + ": 'lifetime' is " + number_text(sub.lifetime) +
					", shorter than one 'interval', so it would never spray.");
			}
			sub.hits = json.integer("hits");
			if (sub.hits < 1 || sub.hits > 100)
			{
				throw std::runtime_error(json.where() + ": 'hits' is " + std::to_string(sub.hits) +
					"; it must be from 1 to 100.");
			}
		}
		if (type == SubType::wall) { sub.reach = read_positive(json, "reach"); }
		return sub;
	}

	EliminationBurstTuning read_elimination_burst(const JsonValue& root,
		const Vector2F& max_velocity, float wind_stop_factor)
	{
		const JsonValue json = known_object(root, "elimination_burst",
			{ "burst_count", "burst_speed", "backdrop_splat_radius", "drop" });
		EliminationBurstTuning burst;
		burst.burst_count = json.integer("burst_count");
		if (burst.burst_count < 1 || burst.burst_count > 32)
		{
			throw std::runtime_error(json.where() + ": 'burst_count' is " +
				std::to_string(burst.burst_count) + "; it must be from 1 to 32.");
		}
		burst.burst_speed = read_positive(json, "burst_speed");
		burst.backdrop_splat_radius = read_non_negative(json, "backdrop_splat_radius");
		burst.drop = read_projectile(json, "drop", ProjectileType::ball, wind_stop_factor);
		burst.drop.max_velocity = max_velocity;
		return burst;
	}
}

GameTuning::GameTuning(const char* path) :
	GameTuning(read_json_file(path))
{
}

GameTuning::GameTuning(const JsonDocument& document)
{
	this->source_path_ = document.source_path();
	const JsonValue root = document.root();
	require_known_keys(root, { "input", "match", "paint", "player", "rumble", "bots",
		"handicaps", "weapons", "projectiles", "subs", "elimination_burst" });

	this->input_ = read_input(root);
	this->match_ = read_match(root);
	this->paint_ = read_paint(root);
	this->player_ = read_player(root);
	this->rumble_ = read_rumble(root);
	this->bots_ = read_bots(root);
	this->handicaps_ = read_handicaps(root);

	std::vector<std::string_view> weapon_members{ "ammo_regen_delay", "ammo_regen_rate",
		"starting_ammo", "low_paint" };
	for_each_tuned_weapon([&weapon_members](WeaponType, const char* name)
	{
		weapon_members.push_back(name);
	});
	const JsonValue weapons = known_object(root, "weapons", weapon_members);
	this->ammo_regen_delay_ = read_non_negative(weapons, "ammo_regen_delay");
	this->ammo_regen_rate_ = read_non_negative(weapons, "ammo_regen_rate");
	this->starting_ammo_ = read_positive(weapons, "starting_ammo");
	{
		const JsonValue low = known_object(weapons, "low_paint",
			{ "supply_fraction", "shots", "rearm_fraction" });
		this->low_paint_.supply_fraction = read_unit(low, "supply_fraction");
		this->low_paint_.shots = read_finite(low, "shots");
		// Two shots' paint guarantees the shot that crosses the line leaves one.
		if (!(this->low_paint_.shots >= 2.0f))
		{
			throw std::runtime_error(low.where() + ": 'shots' must be at least 2, so a warned tool can still fire.");
		}
		this->low_paint_.rearm_fraction = read_number_in(low, "rearm_fraction", 0.0f, 1.0f);
	}
	validate_paint_underfoot(root, this->player_, this->ammo_regen_rate_, this->handicaps_);

	const auto add_weapon = [this, &weapons](WeaponType type, const char* key)
	{
		const size_t index = static_cast<size_t>(type);
		this->weapons_[index] = read_weapon(weapons, key, type);
	};

	for_each_tuned_weapon(add_weapon);

	std::vector<std::string_view> projectile_members = projectile_keys();
	projectile_members.insert(projectile_members.begin(), { "max_velocity", "wind_stop_factor" });
	const JsonValue projectiles = known_object(root, "projectiles", projectile_members);
	// A per-axis speed cap: a zero or negative one has no meaning.
	const Vector2F max_velocity = read_positive_xy(projectiles, "max_velocity");
	const float wind_stop_factor = read_non_negative(projectiles, "wind_stop_factor");

	const auto add_projectile = [this, &projectiles, &max_velocity, wind_stop_factor](
		ProjectileType type, const char* key)
	{
		const size_t index = static_cast<size_t>(type);
		this->projectiles_[index] = read_projectile(projectiles, key, type, wind_stop_factor,
			type == ProjectileType::ball);
		this->projectiles_[index].max_velocity = max_velocity;
	};

	for_each_projectile(add_projectile);

	std::vector<std::string_view> sub_members{ sub_names.begin(), sub_names.end() };
	const JsonValue subs = known_object(root, "subs", sub_members);
	for_each_sub([&](SubType type, const char* key)
	{
		this->subs_[static_cast<size_t>(type)] = read_sub(subs, type, key,
			max_velocity, wind_stop_factor);
	});
	this->elimination_burst_ = read_elimination_burst(root, max_velocity, wind_stop_factor);
}

const MatchTuning& GameTuning::match() const
{
	return this->match_;
}

const PaintTuning& GameTuning::paint() const
{
	return this->paint_;
}

const InputTuning& GameTuning::input() const
{
	return this->input_;
}

const PlayerTuning& GameTuning::player() const
{
	return this->player_;
}

const RumbleProfile& GameTuning::rumble() const
{
	return this->rumble_;
}

const BotTuning& GameTuning::bots() const
{
	return this->bots_;
}

const HandicapTuning& GameTuning::handicap(int level) const
{
	if (!handicaps::valid(level))
	{
		throw std::out_of_range("Unknown handicap level");
	}
	return this->handicaps_[static_cast<size_t>(level)];
}

const BotDifficultyTuning& GameTuning::bot(BotDifficulty difficulty) const
{
	if (!valid_bot_difficulty(difficulty))
	{
		throw std::out_of_range("Unknown bot difficulty");
	}
	return this->bots_.difficulties[static_cast<size_t>(difficulty)];
}

float GameTuning::ammo_regen_delay() const
{
	return this->ammo_regen_delay_;
}
float GameTuning::ammo_regen_rate() const
{
	return this->ammo_regen_rate_;
}
float GameTuning::starting_ammo() const
{
	return this->starting_ammo_;
}

const LowPaintTuning& GameTuning::low_paint() const
{
	return this->low_paint_;
}

const WeaponTuning& GameTuning::weapon(WeaponType type) const
{
	const size_t index = static_cast<size_t>(type);
	if (index >= weapon_count_)
	{
		throw std::out_of_range("weapon " + std::to_string(index) +
			" has no tuning: " + this->source_path_ + " describes the " +
			std::to_string(tuned_weapon_count) + " weapons a player can pick, "
			"and this is not one of them.");
	}
	return this->weapons_[index];
}

const ProjectileTuning& GameTuning::projectile(ProjectileType type) const
{
	const size_t index = static_cast<size_t>(type);
	if (index >= projectile_count_)
	{
		throw std::out_of_range("projectile " + std::to_string(index) +
			" has no tuning in " + this->source_path_ + ".");
	}
	return this->projectiles_[index];
}

const SubTuning& GameTuning::sub(SubType type) const
{
	const size_t index = static_cast<size_t>(type);
	if (index >= sub_count)
	{
		throw std::out_of_range("sub " + std::to_string(index) +
			" has no tuning in " + this->source_path_ + ".");
	}
	return this->subs_[index];
}

const EliminationBurstTuning& GameTuning::elimination_burst() const
{
	return this->elimination_burst_;
}
