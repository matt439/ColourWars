#include "game/pch.h"
#include "game/ai/match_bot_driver.h"
#include "game/ai/match_bot_ballistics.h"
#include "game/ai/match_bot_territory.h"
#include "engine/math/intersects.h"
#include "engine/math/segment.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>

using namespace labrador;

namespace
{
	MatchBotFooting footing_of(PlayerTeam paint, const BotBody& body)
	{
		if (!body.underfoot_enabled || paint == PlayerTeam::none) { return MatchBotFooting::none; }
		return paint == body.team ? MatchBotFooting::own : MatchBotFooting::enemy;
	}

	// A ready deliberate tool requalifies its top shot every step, airborne too.
	bool support_shot(const MatchBot& bot, const BotBody& body)
	{
		return bot.finishing() || bot.riding() || (bot.deliberate(body.weapon) && body.tool_ready);
	}

	Vector2F paint_point(const PaintSurfaceSample& surface, float clearance)
	{
		Vector2F center;
		for (const Vector2F& corner : surface.corners) { center += corner; }
		center *= 0.25f;
		switch (surface.face)
		{
		case PaintSurfaceFace::top: center.y -= clearance; break;
		case PaintSurfaceFace::bottom: center.y += clearance; break;
		case PaintSurfaceFace::left: center.x -= clearance; break;
		case PaintSurfaceFace::right: center.x += clearance; break;
		}
		return center;
	}

	std::vector<std::optional<BotDifficulty>> roster_bots(const MatchSetup& settings)
	{
		std::vector<std::optional<BotDifficulty>> seats;
		for (const SeatSetup& player : settings.player_settings())
		{
			seats.push_back(player.controller == PlayerController::bot ?
				std::optional<BotDifficulty>(player.difficulty) : std::nullopt);
		}
		return seats;
	}
}

MatchBotDriver::MatchBotDriver(const GameTuning* tuning, const MatchSetup& settings,
	std::uint64_t seed) : MatchBotDriver(tuning, roster_bots(settings), seed, settings.variant())
{
}

MatchBotDriver::MatchBotDriver(const GameTuning* tuning,
	const std::vector<std::optional<BotDifficulty>>& seats, std::uint64_t seed, MatchVariant variant) :
	tuning_(tuning), refill_enabled_(variant != MatchVariant::endless_paint)
{
	if (tuning == nullptr) { throw std::invalid_argument("A match bot driver requires tuning"); }
	this->bots_.resize(seats.size());
	for (size_t seat = 0; seat < seats.size(); ++seat)
	{
		if (seats[seat])
		{
			this->bots_[seat] = std::make_unique<MatchBot>(tuning, *seats[seat],
				BotRandom::seat_seed(seed, static_cast<int>(seat)));
		}
	}
}

bool MatchBotDriver::drives(int participant) const
{
	return participant >= 0 && participant < static_cast<int>(this->bots_.size()) &&
		this->bots_[static_cast<size_t>(participant)] != nullptr;
}

const MatchBot* MatchBotDriver::bot(int participant) const
{
	return this->drives(participant) ? this->bots_[static_cast<size_t>(participant)].get() : nullptr;
}

float MatchBotDriver::engagement_distance(const BotBody& body, const GameTuning& tuning)
{
	const WeaponTuning& tool = tuning.weapon(body.weapon);
	const ProjectileTuning& projectile = tuning.projectile(tool.details.proj_type);
	return match_bot_ballistics::horizontal_reach(tool, projectile) +
		body.muzzle_reach +
		projectile.details.col_rect_size.x * 0.5f + tuning.player().size.x * 0.5f;
}

bool MatchBotDriver::clear_sight(const BotWorld& world, const std::vector<BotPlantedSub>& planted,
	PlayerTeam viewer, Vector2F from, Vector2F to)
{
	if (!world.line_of_sight(from, to)) { return false; }
	const Segment line(from, to);
	for (const BotPlantedSub& sub : planted)
	{
		if (sub.type == SubType::wall && sub.team != viewer && sub.team != PlayerTeam::none &&
			rectangle_segment_intersect(sub.bounds, line)) { return false; }
	}
	return true;
}

MatchBotObservation MatchBotDriver::build_observation(const BotWorld& world, MatchBot& bot, size_t seat,
	const BotBody& player, const std::vector<PlayerTeam>& gates,
	const std::vector<RectangleF>& shared_obstacles,
	const std::vector<MatchBotSupport>& shared_supports,
	const std::vector<MatchBotRamp>& ramps,
	const std::vector<BotPlantedSub>& planted) const
{
	MatchBotObservation view;
	view.center = player.center;
	view.velocity = player.velocity;
	view.size = this->tuning_->player().size;
	view.alive = player.alive && player.health > 0.0f;
	if (!view.alive) { return view; }
	view.grounded = player.grounded;
	view.on_platform = player.on_platform;
	view.facing_right = player.facing_right;
	view.health = std::clamp(player.health / this->tuning_->player().starting_health, 0.0f, 1.0f);
	view.ammo = player.ammo / this->tuning_->starting_ammo();
	view.match_time_remaining = world.match_time_remaining();
	view.fill_beacon = world.active_fill_beacon(player.team);
	view.refill_enabled = this->refill_enabled_;
	view.paint_refill = this->tuning_->handicap(player.handicap).paint_refill;
	view.underfoot = player.underfoot_enabled;
	view.footing = footing_of(player.underfoot_team, player);
	// Only the refill rule reads the ground ahead; skip the queries otherwise.
	const bool low = bot.refilling() || player.tool_empty ||
		view.ammo <= this->tuning_->bots().reserve_low;
	if (this->refill_enabled_ && player.underfoot_enabled && this->tuning_->bots().refill_off_enemy_paint && low &&
		view.alive && player.grounded)
	{
		const float feet = view.center.y + view.size.y * 0.5f;
		const auto footing_at = [&](float x)
		{
			const std::optional<PlayerTeam> paint = world.top_paint_team(Vector2F(x, feet), player.team);
			return paint ? std::optional<MatchBotFooting>(footing_of(*paint, player)) : std::nullopt;
		};
		// The leading foot one step to either side, and one braking
		// distance from top speed beyond it, on the line of these feet.
		const MatchBotLocomotion locomotion(*this->tuning_);
		const float lead = view.size.x * 0.5f + 1.0f;
		const float beyond = lead + locomotion.stopping_distance(locomotion.ground(MatchBotFooting::own).top,
			true, MatchBotFooting::enemy);
		const auto ahead = [&](float direction)
		{
			MatchBotFooting found = MatchBotFooting::none;
			for (const float offset : { lead, beyond })
			{
				found = footing_at(view.center.x + direction * offset).value_or(MatchBotFooting::none);
				if (found == MatchBotFooting::enemy) { break; }
			}
			return found;
		};
		view.ahead_left = ahead(-1.0f);
		view.ahead_right = ahead(1.0f);
		if (view.footing == MatchBotFooting::enemy)
		{
			// Walk the floor out in half-body strides until it ends.
			const auto refuge = [&](float direction)
			{
				for (float offset = lead; offset <= this->tuning_->bots().sight_distance; offset += view.size.x * 0.5f)
				{
					const std::optional<MatchBotFooting> found = footing_at(view.center.x + direction * offset);
					if (!found) { break; }
					if (*found != MatchBotFooting::enemy) { return offset; }
				}
				return -1.0f;
			};
			view.refuge_left = refuge(-1.0f);
			view.refuge_right = refuge(1.0f);
		}
	}
	view.shot_empty = player.tool_empty;
	view.engage_distance = engagement_distance(player, *this->tuning_);
	view.weapon = player.weapon;
	view.canopy_broken = player.canopy_broken;
	view.sub = player.sub;
	view.sub_ready = player.sub_ready;
	view.obstacles = gates.empty() ? shared_obstacles : world.obstacles(player.team);
	view.supports = gates.empty() ? shared_supports : world.supports(player.team);
	view.ramps = ramps;

	const float sight = this->tuning_->bots().sight_distance;
	const auto sees = [&](Vector2F from, Vector2F to)
	{ return clear_sight(world, planted, player.team, from, to); };
	for (int other = 0; other < world.participant_count(); ++other)
	{
		const BotBody candidate = world.body(other);
		if (other == static_cast<int>(seat) || candidate.team == player.team ||
			!candidate.alive || candidate.health <= 0.0f ||
			Vector2F::distance_squared(candidate.center, view.center) > sight * sight ||
			!sees(view.center, candidate.center)) { continue; }
		view.enemies.push_back({ candidate.center, candidate.velocity,
			engagement_distance(candidate, *this->tuning_),
			std::clamp(candidate.health / this->tuning_->player().starting_health, 0.0f, 1.0f) });
	}
	// An enemy sprinkler in sight is a target too (REV#21).
	for (const BotPlantedSub& sub : planted)
	{
		const Vector2F centre = sub.bounds.center();
		if (sub.type != SubType::sprinkler || sub.team == player.team || sub.team == PlayerTeam::none ||
			Vector2F::distance_squared(centre, view.center) > sight * sight ||
			!sees(view.center, centre)) { continue; }
		view.enemy_sprinklers.push_back(centre);
	}
	if (player.tool_ready &&
		((view.enemies.empty() && view.enemy_sprinklers.empty()) || view.fill_beacon.has_value()))
	{
		const auto fill = world.visible_fill(player.team, [&](Vector2F point)
		{
			return Vector2F::distance_squared(view.center, point) <= sight * sight &&
				sees(view.center, point);
		});
		// A lead built during cooldown can still fire on expiry. Our own
		// existing lead needs no more trigger paint once tapped after unlock.
		// When an arena-wide fill_beacon is active, upward-facing target tops
		// may be occluded from below even when a vertical trigger face is visible.
		const bool has_unowned_target = fill && (
			(view.fill_beacon.has_value() && fill->has_unowned_targets) ||
			std::any_of(fill->target_tiles.begin(), fill->target_tiles.end(),
				[&](const BotFillTile& tile) { return tile.team != player.team; }));
		if (fill && fill->last_team != player.team &&
			(fill->leader != player.team || fill->needs_trigger_tap) &&
			has_unowned_target)
		{
			const float reach_squared = view.engage_distance * view.engage_distance;
			for (const BotFillTile& tile : fill->trigger_tiles)
			{
				if ((tile.team != player.team ||
					(fill->leader == player.team && fill->needs_trigger_tap)) &&
					Vector2F::distance_squared(view.center, tile.point) <= reach_squared)
				{ view.fill_triggers.push_back(tile.point); }
			}
			std::stable_sort(view.fill_triggers.begin(), view.fill_triggers.end(), [&](Vector2F lhs, Vector2F rhs)
			{
				return Vector2F::distance_squared(view.center, lhs) < Vector2F::distance_squared(view.center, rhs);
			});
		}
	}
	return view;
}

void MatchBotDriver::populate_paint_observation(const BotWorld& world, MatchBot& bot,
	const BotBody& player, const std::vector<PlayerTeam>& gates,
	const std::vector<PaintSurfaceSample>& surfaces,
	const std::vector<BotPlantedSub>& planted,
	MatchBotObservation& view) const
{
	if (surfaces.empty()) { return; }
	const bool replan = bot.needs_territory();
	const bool need_support = bot.riding() ||
		(support_shot(bot, player) && view.enemies.empty() && view.enemy_sprinklers.empty());
	if (!replan && !need_support) { return; }
	const float sight = this->tuning_->bots().sight_distance;
	const auto sees = [&](Vector2F from, Vector2F to)
	{ return clear_sight(world, planted, player.team, from, to); };
	view.support_scanned = true;
	const bool deliberate = bot.deliberate(view.weapon);
	const float thickness = this->tuning_->paint().thickness;
	const float lip_reject_radius = view.engage_distance + thickness + view.size.x * 0.1f;
	const float lip_reject_sq = lip_reject_radius * lip_reject_radius;
	// Guarantee a local scoring face can be considered even when a
	// small deck is missed by all of Easy's global random samples.
	// Keep this separate from movement candidates and their RNG draws.
	float best_support_cost = (std::numeric_limits<float>::max)();
	float best_other_cost = (std::numeric_limits<float>::max)();
	std::optional<match_bot_territory::SupportTop> other;
	view.support_unpainted = 0;
	for (const PaintSurfaceSample& surface : surfaces)
	{
		if (surface.team == player.team) { continue; }
		const std::optional<match_bot_territory::SupportTop> top = match_bot_territory::support_top_point(
			view, surface, thickness);
		if (top) { ++view.support_unpainted; }
		if (!top)
		{
			// Off this support, only a slow straight shot that lands qualifies.
			if (!deliberate || surface.face != PaintSurfaceFace::top) { continue; }
			float min_x = surface.corners[0].x, max_x = min_x;
			float min_y = surface.corners[0].y, max_y = min_y;
			for (size_t c = 1; c < 4; ++c)
			{
				min_x = std::min(min_x, surface.corners[c].x);
				max_x = std::max(max_x, surface.corners[c].x);
				min_y = std::min(min_y, surface.corners[c].y);
				max_y = std::max(max_y, surface.corners[c].y);
			}
			const float clamp_dx = view.center.x < min_x ? (min_x - view.center.x) :
				(view.center.x > max_x ? (view.center.x - max_x) : 0.0f);
			const float clamp_dy = view.center.y < min_y ? (min_y - view.center.y) :
				(view.center.y > max_y ? (view.center.y - max_y) : 0.0f);
			if (clamp_dx * clamp_dx + clamp_dy * clamp_dy > lip_reject_sq) { continue; }
			const std::optional<match_bot_territory::SupportTop> lip = match_bot_territory::scoring_top_point(
				view, surface, thickness);
			if (!lip) { continue; }
			const Vector2F gap = lip->point - view.center;
			const float cost = std::fabs(gap.x) + std::fabs(gap.y) * 2.0f;
			if (cost < best_other_cost && gap.length() <= view.engage_distance &&
				match_bot_territory::top_launch_lands(view, lip->bounds, gap.angle(), *this->tuning_) &&
				sees(view.center, lip->point)) { best_other_cost = cost; other = lip; }
			continue;
		}
		const Vector2F gap = top->point - view.center;
		const float cost = std::fabs(gap.x) + std::fabs(gap.y) * 2.0f;
		if (gap.length() > view.engage_distance) { continue; }
		// A deliberate tool also needs this nominal angle to land.
		const bool aimable = cost < best_support_cost &&
			match_bot_territory::top_launch_clear(view, top->point, *this->tuning_, bot.difficulty()) &&
			(!deliberate || match_bot_territory::top_launch_lands(view, top->bounds, gap.angle(), *this->tuning_));
		if ((!aimable && view.support_open) || !sees(view.center, top->point)) { continue; }
		view.support_open = true;
		if (aimable) { view.support_paint = top->point; view.support_bounds = top->bounds; best_support_cost = cost; }
	}
	// The support underfoot keeps priority over a lower or farther lip.
	if (!view.support_paint && other) { view.support_paint = other->point; view.support_bounds = other->bounds; }
	// Random territory sampling stays replan-only: the same draws.
	if (replan)
	{
		const int count = this->tuning_->bot(bot.difficulty()).territory_candidates;
		for (int index = 0; index < count; ++index)
		{
			const PaintSurfaceSample& surface = surfaces[static_cast<size_t>(bot.random() % surfaces.size())];
			if (surface.team == player.team) { continue; }
			const Vector2F point = paint_point(surface, thickness + view.size.x * 0.05f);
			if (Vector2F::distance_squared(point, view.center) > sight * sight) { continue; }
			if (sees(view.center, point))
			{
				view.territory.push_back(point);
				if (surface.team != PlayerTeam::none)
				{
					view.enemy_territory.push_back(point);
				}
			}
			else if (!gates.empty() && world.traversal_line_of_sight(view.center, point, player.team))
			{
				view.route_territory.push_back(point);
				if (surface.team != PlayerTeam::none)
				{
					view.enemy_territory.push_back(point);
				}
			}
		}
	}
}

void MatchBotDriver::drive(std::vector<PlayerInputData>& seats, const BotWorld& world)
{
	// Input is observed before this step settles gates. React to the permission
	// actually published by the last settlement, including occupied holds.
	const std::vector<PlayerTeam> gates = world.gate_permissions();
	this->gate_permissions_.resize(gates.size(), PlayerTeam::none);
	std::array<bool, 2> changed{};
	for (size_t index = 0; index < gates.size(); ++index)
	{
		const PlayerTeam before = this->gate_permissions_[index];
		const PlayerTeam after = gates[index];
		if (before == after) { continue; }
		if (before != PlayerTeam::none) { changed[static_cast<size_t>(before)] = true; }
		if (after != PlayerTeam::none) { changed[static_cast<size_t>(after)] = true; }
		this->gate_permissions_[index] = after;
	}
	const int participant_count = world.participant_count();
	const size_t limit = std::min({ this->bots_.size(), seats.size(),
		participant_count > 0 ? static_cast<size_t>(participant_count) : size_t{ 0 } });
	std::vector<std::optional<BotBody>> bodies(limit);
	bool any_alive = false;
	for (size_t seat = 0; seat < limit; ++seat)
	{
		MatchBot* bot = this->bots_[seat].get();
		if (bot == nullptr) { continue; }
		const BotBody player = world.body(static_cast<int>(seat));
		bodies[seat] = player;
		if (player.team != PlayerTeam::none && changed[static_cast<size_t>(player.team)])
		{ bot->replan_traversal(); }
		const bool alive = player.alive && player.health > 0.0f;
		any_alive = any_alive || alive;
	}
	const bool need_shared_geometry = any_alive && gates.empty();
	const std::vector<RectangleF> obstacles = need_shared_geometry ?
		world.obstacles(PlayerTeam::none) : std::vector<RectangleF>{};
	const std::vector<MatchBotSupport> supports = need_shared_geometry ?
		world.supports(PlayerTeam::none) : std::vector<MatchBotSupport>{};
	const std::vector<MatchBotRamp> ramps = any_alive ? world.ramps() : std::vector<MatchBotRamp>{};
	const std::vector<BotPlantedSub> planted = any_alive ? world.planted_subs() : std::vector<BotPlantedSub>{};
	std::vector<MatchBotObservation> views(limit);
	bool wants_surfaces = false;
	for (size_t seat = 0; seat < limit; ++seat)
	{
		if (!bodies[seat]) { continue; }
		MatchBot* bot = this->bots_[seat].get();
		views[seat] = this->build_observation(
			world, *bot, seat, *bodies[seat], gates, obstacles, supports, ramps, planted);
		if (views[seat].alive && (bot->needs_territory() || bot->riding() ||
			(support_shot(*bot, *bodies[seat]) && views[seat].enemies.empty() &&
				views[seat].enemy_sprinklers.empty())))
		{
			wants_surfaces = true;
		}
	}
	if (wants_surfaces)
	{
		world.fill_paint_surfaces(this->paint_surfaces_scratch_);
	}
	else
	{
		this->paint_surfaces_scratch_.clear();
	}
	for (size_t seat = 0; seat < limit; ++seat)
	{
		if (!bodies[seat]) { continue; }
		MatchBot* bot = this->bots_[seat].get();
		if (views[seat].alive)
		{
			this->populate_paint_observation(world, *bot, *bodies[seat], gates,
				this->paint_surfaces_scratch_, planted, views[seat]);
		}
		seats[seat] = bot->think(views[seat]);
	}
}
