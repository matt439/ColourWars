#include "game/pch.h"
#include "game/ai/match_bot.h"
#include "game/ai/match_bot_ballistics.h"
#include "game/ai/match_bot_territory.h"
#include "game/contracts/simulation.h"
#include <cmath>
#include <limits>

using namespace labrador;

namespace
{
	constexpr int visited_expiry_steps = 14 * simulation::simulation_hz;

	float top_up_threshold(BotDifficulty difficulty) noexcept
	{
		return difficulty == BotDifficulty::hard ? 0.88f : 0.76f;
	}

	// The driver qualified a shot onto this support's own unpainted top.
	bool ride_target(const MatchBotObservation& view, const MatchBotSupport& support)
	{
		return view.support_open && view.support_paint && view.support_bounds == support.bounds;
	}

	bool contains_point(const std::vector<Vector2F>& points, Vector2F target)
	{
		for (const Vector2F& point : points)
		{
			if (point == target) { return true; }
		}
		return false;
	}

	const MatchBotObservation::Enemy* nearest_canopy_threat(const MatchBotObservation& view)
	{
		if (view.weapon != WeaponType::umbrella || view.canopy_broken) { return nullptr; }
		const MatchBotObservation::Enemy* threat = nullptr;
		float nearest = std::numeric_limits<float>::max();
		for (const auto& enemy : view.enemies)
		{
			const float distance = Vector2F::distance_squared(enemy.center, view.center);
			if (distance < nearest && distance <= enemy.engage_distance * enemy.engage_distance)
			{ nearest = distance; threat = &enemy; }
		}
		return threat;
	}

	const GameTuning& required(const GameTuning* tuning)
	{
		if (tuning == nullptr) { throw std::invalid_argument("A match bot requires tuning"); }
		return *tuning;
	}
}

MatchBot::MatchBot(const GameTuning* tuning, BotDifficulty difficulty, std::uint64_t seed) :
	tuning_(tuning), locomotion_(required(tuning)), difficulty_(difficulty), random_(seed)
{
	std::ignore = tuning->bot(difficulty); // Throws for a difficulty with no record.
	this->heading_ = this->random_unit() < 0.5f ? -1.0f : 1.0f;
}

std::uint64_t MatchBot::random()
{
	// No global random state or other participant's sequence.
	return this->random_.next();
}

float MatchBot::random_unit()
{
	return this->random_.unit();
}

bool MatchBot::needs_territory() const
{
	return this->replan_in_ <= 0 && this->recovery_left_ == 0;
}

void MatchBot::replan_traversal()
{
	this->react_in_ = this->replan_in_ = this->blocked_steps_ = this->jump_left_ = 0;
	this->recovery_left_ = this->progress_steps_ = 0;
	this->has_goal_ = this->has_paint_goal_ = this->has_route_goal_ = this->has_territory_goal_ = false;
	this->topping_up_ = false;
	this->ascending_ = this->ascent_airborne_ = this->continue_ascent_ = false;
	this->climbing_ramp_ = false;
	this->seeking_after_descent_ = this->descent_airborne_ = false;
	this->descent_turns_ = 0;
	this->finish_pending_ = false;
	this->finish_left_ = 0;
	this->has_off_enemy_ = false;
	this->visited_supports_.clear();
	this->strafe_steps_left_ = 0;
	this->combat_jump_cooldown_ = 0;
	this->easy_pace_ = 0;
	this->decision_ = {};
}

void MatchBot::mark_visited(const MatchBotSupport& support)
{
	for (VisitedSupport& entry : this->visited_supports_)
	{
		if (same_support(entry.support, support))
		{
			entry.support = support;
			entry.expires_in = visited_expiry_steps;
			return;
		}
	}
	this->visited_supports_.push_back({ support, visited_expiry_steps });
}

bool MatchBot::is_visited(const MatchBotSupport& support) const
{
	for (const VisitedSupport& entry : this->visited_supports_)
	{
		if (same_support(entry.support, support)) { return true; }
	}
	return false;
}

bool MatchBot::is_visited_bounds(const RectangleF& bounds) const
{
	for (const VisitedSupport& entry : this->visited_supports_)
	{
		if (entry.support.bounds == bounds) { return true; }
	}
	return false;
}

bool MatchBot::deliberate(WeaponType weapon) const
{
	const float gate = this->tuning_->bots().deliberate_shot_interval;
	return gate > 0.0f && this->tuning_->weapon(weapon).details.shoot_interval >= gate;
}

bool MatchBot::finishing() const
{
	return this->finish_pending_ || this->finish_left_ > 0;
}

BotDifficulty MatchBot::difficulty() const
{
	return this->difficulty_;
}

bool MatchBot::riding() const
{
	return this->riding_;
}

bool MatchBot::refilling() const
{
	return this->refilling_;
}

const MatchBotSupport* MatchBot::moving_support(const MatchBotObservation& view) const
{
	if (!view.grounded) { return nullptr; }
	const float feet = view.center.y + view.size.y * 0.5f;
	for (const MatchBotSupport& support : view.supports)
	{
		if (support.moving && support.paintable && std::fabs(feet - support.bounds.top()) < 0.1f &&
			view.center.x >= support.bounds.left() && view.center.x <= support.bounds.right()) { return &support; }
	}
	return nullptr;
}

void MatchBot::open_finish(const MatchBotObservation& view, const MatchBotSupport& support)
{
	// Long enough to recover the ordinary reserve hysteresis and then pass one
	// cooldown. Firing rules are unchanged; the bot only stays to use them.
	const BotTuning& policy = this->tuning_->bots();
	double refill = 0.0;
	if (this->refilling_)
	{
		// At the base rate with the seat's handicap: own paint underfoot only
		// shortens the real refill, and the bot paints over any enemy paint on
		// the top it holds, so the window stays a sufficient minimum.
		const double per_step = static_cast<double>(this->tuning_->ammo_regen_rate()) *
			view.paint_refill / this->tuning_->starting_ammo() / simulation::simulation_hz;
		refill = std::ceil(static_cast<double>(this->tuning_->ammo_regen_delay()) * simulation::simulation_hz) + (per_step > 0.0 ?
			std::ceil(std::max(0.0, static_cast<double>(policy.reserve_resume - view.ammo)) / per_step) : 0.0);
	}
	const double budget = refill + std::ceil(static_cast<double>(
		this->tuning_->weapon(view.weapon).details.shoot_interval) * simulation::simulation_hz) + policy.finish_dwell_steps;
	this->finish_support_ = support;
	this->finish_left_ = static_cast<int>(std::min(budget, 60.0 * simulation::simulation_hz));
	// A ride's hold is bounded, even while unpainted top remains in sight.
	if (support.moving && same_support(support, this->ride_support_))
	{ this->finish_left_ = std::min(this->finish_left_, this->ride_hold_left_); }
}

void MatchBot::choose_territory(const MatchBotObservation& view)
{
	const bool had_prior_goal = this->has_goal_ && this->has_territory_goal_;
	const Vector2F prior_goal = this->goal_;
	const bool prior_route = this->has_route_goal_;
	const bool keep_momentum = had_prior_goal && this->difficulty_ != BotDifficulty::easy &&
		std::fabs(prior_goal.x - view.center.x) > view.size.x * 1.5f &&
		this->clear_route(view, prior_goal);
	const float enemy_weight = this->difficulty_ == BotDifficulty::hard ? 0.25f :
		(this->difficulty_ == BotDifficulty::normal ? 0.78f : 1.0f);
	const float direction_bonus = this->difficulty_ == BotDifficulty::hard ? 0.50f :
		(this->difficulty_ == BotDifficulty::normal ? 0.85f : 1.0f);

	float best = std::numeric_limits<float>::max();
	float best_aim = std::numeric_limits<float>::max();
	this->has_goal_ = false;
	this->has_paint_goal_ = false;
	this->has_route_goal_ = false;
	this->has_territory_goal_ = false;
	// Prevent fast replanning from ping-ponging between random samples on
	// opposite sides when the current lane sweep is still open and ahead.
	if (keep_momentum)
	{
		const Vector2F prior_gap = prior_goal - view.center;
		if (prior_gap.x * this->heading_ > 0.0f)
		{
			const float keep_factor = this->difficulty_ == BotDifficulty::hard ? 0.45f : 0.82f;
			best = (std::fabs(prior_gap.x) + std::fabs(prior_gap.y) * 2.0f) * keep_factor;
			this->goal_ = prior_goal;
			this->has_goal_ = true;
			this->has_route_goal_ = prior_route;
			this->has_territory_goal_ = true;
		}
	}
	const auto consider_route = [&](const Vector2F& candidate, bool enemy_owned, bool through_gate)
	{
		Vector2F standing;
		if (!this->standing_goal(view, candidate, standing)) { return; }
		const Vector2F gap = standing - view.center;
		// Favour nearby paint, with a cost for changing floor. Ignore the tile
		// already directly under our feet so a single target cannot pin us there.
		if (std::fabs(gap.x) < view.size.x && std::fabs(gap.y) < view.size.y) { return; }
		float cost = std::fabs(gap.x) + std::fabs(gap.y) * 2.0f;
		if (enemy_owned) { cost *= enemy_weight; }
		if (through_gate) { cost *= 0.65f; }
		if (keep_momentum && gap.x * this->heading_ > 0.0f) { cost *= direction_bonus; }
		if (cost < best)
		{
			best = cost; this->goal_ = standing; this->has_goal_ = true;
			this->has_route_goal_ = through_gate;
			this->has_territory_goal_ = true;
		}
	};
	for (const Vector2F& candidate : view.territory)
	{
		const bool enemy_owned = !view.enemy_territory.empty() &&
			contains_point(view.enemy_territory, candidate);
		const Vector2F aim_gap = candidate - view.center;
		float aim_cost = std::fabs(aim_gap.x) + std::fabs(aim_gap.y) * 2.0f;
		if (enemy_owned) { aim_cost *= enemy_weight; }
		if (aim_cost < best_aim && aim_gap.length() <= view.engage_distance)
		{
			best_aim = aim_cost; this->paint_goal_ = candidate; this->has_paint_goal_ = true;
		}
		consider_route(candidate, enemy_owned, false);
	}
	for (const Vector2F& candidate : view.route_territory)
	{
		const bool enemy_owned = !view.enemy_territory.empty() &&
			contains_point(view.enemy_territory, candidate);
		consider_route(candidate, enemy_owned, true);
	}
	if (view.support_paint)
	{
		const Vector2F gap = *view.support_paint - view.center;
		// Prefer the checked local launch over a random nearer tile that can
		// lie behind this tool's muzzle. This remains an aim-only choice.
		if (gap.length() <= view.engage_distance)
		{ this->paint_goal_ = *view.support_paint; this->has_paint_goal_ = true; }
	}
	// Occluded scoring faces must not leave a bot retrying a spawn baffle.
	// A one-way support can offer an ordinary downward route to new sight lines.
	if (!this->has_goal_ && view.on_platform) { this->choose_descent(view); }
	if (!this->has_goal_ && this->random_unit() < 0.25f) { this->heading_ = -this->heading_; }
	this->replan_in_ = this->tuning_->bot(this->difficulty_).replan_steps;
}

bool MatchBot::obstacle_ahead(const MatchBotObservation& view) const
{
	return this->obstacle_in_direction(view, this->heading_);
}

bool MatchBot::obstacle_in_direction(const MatchBotObservation& view, float direction) const
{
	const float front = view.center.x + direction * view.size.x;
	const float head = view.center.y - view.size.y * 0.4f;
	const float feet = view.center.y + view.size.y * 0.4f;
	for (const RectangleF& obstacle : view.obstacles)
	{
		if (is_one_way_obstacle(view.supports, obstacle)) { continue; }
		if (front >= obstacle.left() && front <= obstacle.right() &&
			obstacle.top() < feet && obstacle.bottom() > head) { return true; }
	}
	return false;
}

bool MatchBot::ledge_ahead(const MatchBotObservation& view) const
{
	return this->ledge_in_direction(view, this->heading_);
}

bool MatchBot::ledge_in_direction(const MatchBotObservation& view, float direction) const
{
	const float ahead = view.center.x + direction * view.size.x * 1.5f;
	const float feet = view.center.y + view.size.y * 0.5f;
	for (const RectangleF& obstacle : view.obstacles)
	{
		if (ahead >= obstacle.left() && ahead <= obstacle.right() &&
			obstacle.top() >= feet - view.size.y * 0.25f &&
			obstacle.top() <= feet + view.size.y) { return false; }
	}
	return true;
}

bool MatchBot::unscored_floor(const MatchBotObservation& view) const
{
	if (!view.grounded) { return false; }
	const float feet = view.center.y + view.size.y * 0.5f;
	bool standing = false;
	for (const MatchBotSupport& support : view.supports)
	{
		if (std::fabs(feet - support.bounds.top()) >= 0.1f ||
			view.center.x < support.bounds.left() || view.center.x > support.bounds.right()) { continue; }
		if (support.paintable) { return false; }
		standing = true;
	}
	return standing;
}

std::optional<float> MatchBot::sub_use(const MatchBotObservation& view,
	const MatchBotObservation::Enemy* enemy, bool engaging, float movement) const
{
	if (!view.sub || !view.sub_ready) { return std::nullopt; }
	const SubTuning& sub = this->tuning_->sub(*view.sub);
	// The sub must leave the bot able to keep fighting: one that would start
	// a refill at once is held. A grenade thrown at an enemy beyond the tool's
	// reach must also leave bots.sub_reserve: a tank spent lower runs out
	// before the bot reaches that enemy, and the refill backs it into its home
	// ground (ROAD#11). Endless paint spends nothing.
	if (view.refill_enabled)
	{
		const BotTuning& policy = this->tuning_->bots();
		const float left = view.ammo - sub.cost / this->tuning_->starting_ammo();
		if (left <= policy.reserve_low ||
			(*view.sub == SubType::grenade && !engaging && left < policy.sub_reserve)) { return std::nullopt; }
	}
	const bool right = movement > 0.0f || (movement == 0.0f && view.facing_right);
	switch (*view.sub)
	{
	case SubType::wall:
	{
		// A wall goes down between the bot and a visible enemy whose tool
		// reaches it and whose shots the wall would stand in: no higher than
		// its top, no lower than the bot's floor. Set down reach to that
		// side, it has to land short of the enemy, so one closer is fought.
		if (enemy == nullptr || !view.grounded) { return std::nullopt; }
		const Vector2F gap = enemy->center - view.center;
		const Vector2F wall = sub.body.details.col_rect_size;
		const float clear = sub.reach + wall.x * 0.5f + view.size.x * 0.5f;
		if (gap.y > view.size.y * 0.5f || gap.y < view.size.y * 0.5f - wall.y || std::fabs(gap.x) <= clear ||
			gap.length_squared() > enemy->engage_distance * enemy->engage_distance) { return std::nullopt; }
		// The roller sets it down on the side it faces, so it waits to face the enemy.
		if (this->roller_throw(view, right) && right != (gap.x > 0.0f)) { return std::nullopt; }
		return gap.x > 0.0f ? 0.0f : pi;
	}
	case SubType::sprinkler:
	{
		// A sprinkler is planted on scoring floor its team has not painted,
		// a few strides ahead where the bot is heading, while no enemy is
		// engaged: a fight is the grenade's business.
		if (engaging || this->finishing() || !view.grounded || view.footing == MatchBotFooting::own ||
			this->unscored_floor(view)) { return std::nullopt; }
		const Vector2F ahead((right ? 1.0f : -1.0f) * view.size.x * 3.0f, view.size.y * 0.5f);
		return match_bot_ballistics::throw_angle(sub, view.velocity, ahead, {},
			this->roller_throw(view, right), this->tuning_->bots().sub_throw_miss);
	}
	case SubType::grenade:
	case SubType::count:
		break;
	}
	// The grenade is thrown at any visible enemy a flight from this pose reaches.
	if (enemy == nullptr) { return std::nullopt; }
	return match_bot_ballistics::throw_angle(sub, view.velocity, enemy->center - view.center,
		enemy->velocity, this->roller_throw(view, right), this->tuning_->bots().sub_throw_miss);
}

std::optional<float> MatchBot::roller_throw(const MatchBotObservation& view, bool right) const
{
	// The roller throws along its tilt, on the side the bot faces this step.
	if (view.weapon != WeaponType::roller) { return std::nullopt; }
	const float tilt = this->tuning_->weapon(WeaponType::roller).aim_tilt;
	return right ? -tilt : pi + tilt;
}

void MatchBot::decide(const MatchBotObservation& view, const MatchBotObservation::Enemy* canopy_threat)
{
	this->decision_ = {};
	this->decision_.connected = true;
	const MatchBotObservation::Enemy* enemy = nullptr;
	float nearest = std::numeric_limits<float>::max();
	float best_score = std::numeric_limits<float>::max();
	bool best_in_range = false;
	const float engage_sq = view.engage_distance * view.engage_distance;
	for (const MatchBotObservation::Enemy& candidate : view.enemies)
	{
		const float distance = Vector2F::distance_squared(candidate.center, view.center);
		const bool in_range = distance <= engage_sq;
		// Prefer enemies inside firing range before out-of-range wounded foes;
		// Normal/Hard focus wounded opponents in 2v2 to secure elimination paint bursts.
		const float score = this->difficulty_ == BotDifficulty::easy ? distance :
			distance * (0.55f + 0.45f * std::clamp(candidate.health, 0.0f, 1.0f));
		if ((in_range && !best_in_range) || (in_range == best_in_range && score < best_score))
		{ best_in_range = in_range; best_score = score; nearest = distance; enemy = &candidate; }
	}
	// Landing can happen between territory replans. Check the newly available
	// one-way escape before a fallback obstacle jump sends us back into a loop.
	const bool was_finishing = this->finish_left_ > 0;
	if (!was_finishing && !this->has_goal_ && view.on_platform && this->recovery_left_ == 0)
	{ this->choose_descent(view); }
	Vector2F goal = this->has_goal_ ? this->goal_ :
		view.center + Vector2F(this->heading_ * view.size.x * 4.0f, 0.0f);
	const bool engaging = enemy != nullptr && nearest <= view.engage_distance * view.engage_distance;
	const bool wounded = this->difficulty_ != BotDifficulty::easy &&
		view.health < (this->difficulty_ == BotDifficulty::hard ? 0.34f : 0.30f);
	const bool enemy_wounded = enemy != nullptr && enemy->health < 0.45f;
	const bool enemy_critical = enemy != nullptr && enemy->health < 0.28f;
	const bool losing_trade = enemy != nullptr && enemy->health > view.health + 0.20f;
	const bool enemy_can_hit = enemy != nullptr &&
		nearest <= (enemy->engage_distance + 150.0f) * (enemy->engage_distance + 150.0f);
	const bool wounded_disengaging = wounded && losing_trade && !this->refilling_ && enemy_can_hit && !enemy_critical;
	const bool seek_fill = view.fill_beacon.has_value() && this->difficulty_ != BotDifficulty::easy &&
		!this->refilling_ && !wounded_disengaging &&
		(this->difficulty_ == BotDifficulty::hard ?
			(!engaging || nearest > (view.engage_distance * 0.45f) * (view.engage_distance * 0.45f)) :
			!engaging);
	// The nearest visible enemy sprinkler this tool reaches, shot at while no
	// enemy is engaged. It changes only the aim: the bot neither walks to one
	// out of reach nor holds for it (REV#21).
	const Vector2F* sprinkler = nullptr;
	float nearest_sprinkler = view.engage_distance * view.engage_distance;
	for (const Vector2F& candidate : view.enemy_sprinklers)
	{
		const float distance = Vector2F::distance_squared(candidate, view.center);
		if (distance <= nearest_sprinkler) { nearest_sprinkler = distance; sprinkler = &candidate; }
	}
	// A visible opponent outside this tool's range still needs an approach.
	// Using the firing radius as the pursuit gate stranded short-range tools
	// on unrelated paint goals before they could ever enter combat.
	if (seek_fill)
	{
		Vector2F standing;
		goal = this->standing_goal(view, *view.fill_beacon, standing) ? standing : *view.fill_beacon;
	}
	else if (enemy != nullptr && !this->refilling_)
	{
		goal = enemy->center;
	}
	// Back away only from an enemy that could reach us soon. Retreating from
	// one far outside its own range walked a refill back into home ground.
	const BotTuning& policy = this->tuning_->bots();
	const float threat = enemy == nullptr ? 0.0f : enemy->engage_distance + policy.refill_retreat_margin;
	const bool retreating = (this->refilling_ && enemy != nullptr && nearest <= threat * threat) ||
		wounded_disengaging;
	if (retreating)
	{
		goal = view.center + Vector2F(enemy->center.x > view.center.x ? -view.size.x * 5.0f :
			view.size.x * 5.0f, 0.0f);
	}
	// Enemy paint underfoot stops the refill, so walking on to the next paint
	// goal, or backing away from an enemy, across it could leave the bot empty.
	// Off enemy paint the bot keeps that goal, refilling as it walks, and holds
	// only where the ground ahead toward it is enemy paint. On enemy paint it
	// makes for the nearest ground along this floor that isn't, or else back
	// to the last ground it stood on that wasn't.
	if (this->refilling_ && policy.refill_off_enemy_paint && view.underfoot)
	{
		const float toward = goal.x - view.center.x;
		const MatchBotFooting ahead = toward < 0.0f ? view.ahead_left : view.ahead_right;
		if (view.footing != MatchBotFooting::enemy)
		{
			if (std::fabs(toward) > view.size.x * 0.4f && ahead == MatchBotFooting::enemy) { goal = view.center; }
		}
		else if (view.refuge_left >= 0.0f || view.refuge_right >= 0.0f)
		{
			const bool left = view.refuge_right < 0.0f ||
				(view.refuge_left >= 0.0f && view.refuge_left < view.refuge_right);
			const float reach = (left ? view.refuge_left : view.refuge_right) + view.size.x * 0.5f;
			goal = view.center + Vector2F(left ? -reach : reach, 0.0f);
		}
		else if (this->has_off_enemy_ && std::fabs(this->off_enemy_center_.x - view.center.x) > view.size.x)
		{ goal = this->off_enemy_center_; }
	}
	if (this->recovery_left_ == 0 && this->blocked_steps_ >= policy.stuck_turn_steps)
	{
		this->heading_ = -this->heading_;
		// A completed descent onto non-scoring ground keeps the latch while
		// the bot can walk on. A second stuck turn there, blocked both ways,
		// means the floor's only exit may be a climb, so ascents become
		// eligible once recovery ends. One dead end still walks out.
		if (this->seeking_after_descent_ && this->descent_airborne_ && ++this->descent_turns_ >= 2)
		{ this->seeking_after_descent_ = this->descent_airborne_ = false; }
		this->recovery_left_ = policy.recovery_steps;
		this->blocked_steps_ = this->progress_steps_ = 0;
		this->progress_origin_ = view.center;
		this->has_goal_ = false;
		this->has_paint_goal_ = false;
		this->has_route_goal_ = false;
		this->has_territory_goal_ = false;
		this->replan_in_ = 0;
	}
	// Commit to leaving the failed goal before asking the sampler for another.
	// Otherwise a fast replan can turn back into the same obstruction at once.
	const bool recovering = this->recovery_left_ > 0;
	if (recovering || enemy != nullptr)
	{
		this->ascending_ = this->continue_ascent_ = false;
		this->climbing_ramp_ = false;
	}
	else if (!was_finishing && !this->ascending_ && !this->climbing_ramp_ && !this->seeking_after_descent_ &&
		!this->has_route_goal_ && view.grounded && (!view.on_platform || this->continue_ascent_))
	{
		this->choose_ramp(view);
		if (!this->climbing_ramp_) { this->choose_ascent(view); }
	}
	// Only a chain that ends on this landing opens the window; a landing with
	// a further ascent or ramp has already chosen it above.
	if (this->finish_pending_)
	{
		this->finish_pending_ = false;
		if (!recovering && enemy == nullptr && !this->ascending_ && !this->climbing_ramp_ &&
			view.grounded && view.support_open) { this->open_finish(view, this->ascent_support_); }
	}
	// A bot riding a moving paintable support stays and paints its visible
	// unpainted top, however it got there, for a bounded hold per ride.
	// Only a qualified shot onto that top holds it: a sliver that no shot
	// reaches does not.
	if (this->finish_left_ == 0 && !recovering && enemy == nullptr && !this->ascending_ &&
		!this->climbing_ramp_ && this->ride_hold_left_ > 0)
	{
		const MatchBotSupport* mover = this->moving_support(view);
		if (mover != nullptr && ride_target(view, *mover)) { this->open_finish(view, *mover); }
	}
	const bool finishing = this->finish_left_ > 0;
	if (finishing)
	{
		// Stay on the fully supported span, keeping a local goal when it lies
		// on this support; otherwise explore along it, turned inward.
		for (const MatchBotSupport& support : view.supports)
		{ if (same_support(this->finish_support_, support)) { this->finish_support_ = support; } }
		const RectangleF& span = this->finish_support_.bounds;
		this->finish_anchor_ = span.left();
		const float half = view.size.x * 0.5f, inset = std::min(2.0f, half);
		const float low = span.left() + half + inset;
		const float high = span.right() - half - inset;
		if (view.center.x < low) { this->heading_ = 1.0f; }
		else if (view.center.x > high) { this->heading_ = -1.0f; }
		const bool local_goal = this->has_goal_ && std::fabs(this->goal_.y - view.center.y) < 0.1f;
		const float wanted = local_goal ? this->goal_.x : view.center.x + this->heading_ * view.size.x * 4.0f;
		this->finish_x_ = low <= high ? std::clamp(wanted, low, high) : span.center().x;
		goal = Vector2F(this->finish_x_, view.center.y);
	}
	if (recovering) { goal = view.center + Vector2F(this->heading_ * view.size.x * 4.0f, 0.0f); }
	const float dx = goal.x - view.center.x;
	float movement = std::fabs(dx) > view.size.x * 0.4f ? (dx > 0.0f ? 1.0f : -1.0f) : 0.0f;
	// Active weapon-specific combat spacing & strafe-weave: never freeze into
	// a stationary turret inside combat range.
	if (engaging && !this->refilling_ && !recovering && !finishing && !wounded_disengaging && !seek_fill)
	{
		const float enemy_dx = enemy->center.x - view.center.x;
		const float abs_dx = std::fabs(enemy_dx);
		const float to_enemy = enemy_dx >= 0.0f ? 1.0f : -1.0f;
		float min_range = view.engage_distance * 0.22f;
		float max_range = view.engage_distance * (this->difficulty_ == BotDifficulty::hard ? 0.45f : 0.65f);
		switch (view.weapon)
		{
		case WeaponType::roller:
			min_range = 0.0f;
			max_range = view.engage_distance * 0.35f;
			break;
		case WeaponType::sniper:
		{
			const float effective = std::min(view.engage_distance, this->tuning_->bots().sight_distance);
			min_range = effective * 0.42f;
			max_range = effective * 0.70f;
			break;
		}
		case WeaponType::umbrella:
			min_range = view.canopy_broken ? view.engage_distance * 0.55f : view.engage_distance * 0.24f;
			max_range = view.engage_distance * (this->difficulty_ == BotDifficulty::hard ? 0.50f : 0.66f);
			if (view.canopy_broken)
			{
				max_range = std::max(max_range, min_range + view.engage_distance * 0.16f);
			}
			break;
		default:
			break;
		}
		// Healthy Normal/Hard bots press wounded foes to secure elimination bursts.
		const bool press_foe = !wounded && view.weapon != WeaponType::sniper &&
			((enemy_wounded && this->difficulty_ != BotDifficulty::easy) ||
			 (this->difficulty_ == BotDifficulty::hard && enemy->health < 0.65f && view.health >= 0.55f));
		if (press_foe)
		{
			min_range *= 0.55f;
			max_range *= 0.75f;
		}
		if (abs_dx > max_range)
		{
			movement = to_enemy;
		}
		else if (abs_dx < min_range)
		{
			const float away = -to_enemy;
			movement = (this->obstacle_in_direction(view, away) || this->ledge_in_direction(view, away)) ?
				to_enemy : away;
		}
		else if (view.weapon == WeaponType::roller && abs_dx >= view.size.x * 0.8f)
		{
			movement = to_enemy;
		}
		else
		{
			if (this->strafe_steps_left_ <= 0)
			{
				this->strafe_dir_ = this->random_unit() < 0.5f ? -1.0f : 1.0f;
				const int base = this->difficulty_ == BotDifficulty::hard ? 22 : 28;
				const float span = this->difficulty_ == BotDifficulty::hard ? 18.0f : 24.0f;
				this->strafe_steps_left_ = base + static_cast<int>(this->random_unit() * span);
			}
			if (this->obstacle_in_direction(view, this->strafe_dir_) ||
				this->ledge_in_direction(view, this->strafe_dir_))
			{
				this->strafe_dir_ = -this->strafe_dir_;
			}
			movement = this->strafe_dir_;
		}
	}
	const bool above = goal.y < view.center.y - view.size.y * 0.5f;
	const bool dropping = view.on_platform && goal.y > view.center.y + view.size.y * 0.5f;
	// Easy bots take relaxed pauses (holding movement and fire together) while
	// roaming out of combat so they do not sprint-recharge and out-paint Normal/Hard.
	const bool easy_roam = this->difficulty_ == BotDifficulty::easy &&
		this->easy_pace_ > 1 && !engaging && enemy == nullptr && sprinkler == nullptr &&
		!finishing && !this->deliberate(view.weapon) && view.fill_triggers.empty() &&
		!this->ascending_ && !this->continue_ascent_ && !this->climbing_ramp_ && !recovering && !dropping &&
		!this->unscored_floor(view) && !this->seeking_after_descent_;
	const bool easy_idle_beat = easy_roam && (this->easy_pace_ % 5 >= 3);
	if (easy_idle_beat)
	{
		movement = 0.0f;
	}
	if (movement != 0.0f) { this->heading_ = movement; }
	this->decision_.x_movement = movement;
	this->decision_.left_analog_stick = Vector2F(movement, 0.0f);
	if (dropping && !this->ascending_ && !this->climbing_ramp_) { this->remember_descent(view, goal); }
	if (dropping) { this->jump_left_ = 0; }
	bool combat_jump = false;
	if (!finishing && !this->ascending_ && !this->climbing_ramp_ && !dropping &&
		view.grounded && movement != 0.0f && this->combat_jump_cooldown_ <= 0 &&
		this->difficulty_ != BotDifficulty::easy)
	{
		if (wounded_disengaging)
		{
			combat_jump = this->random_unit() < 0.40f;
			if (combat_jump) { this->combat_jump_cooldown_ = simulation::simulation_hz; }
		}
		else if (engaging && !retreating && !this->deliberate(view.weapon))
		{
			float chance = this->difficulty_ == BotDifficulty::hard ? 0.24f : 0.14f;
			if (view.weapon == WeaponType::roller) { chance *= 0.80f; }
			combat_jump = this->random_unit() < chance;
			if (combat_jump)
			{
				this->combat_jump_cooldown_ = this->difficulty_ == BotDifficulty::hard ?
					simulation::simulation_hz * 5 / 4 : simulation::simulation_hz * 19 / 12;
			}
		}
	}
	const bool jump = !finishing && !this->ascending_ && !this->climbing_ramp_ && !dropping && view.grounded && movement != 0.0f &&
		(above || combat_jump || this->blocked_steps_ >= policy.stuck_jump_steps ||
			this->obstacle_ahead(view) || (this->ledge_ahead(view) && goal.y <= view.center.y));
	if (jump && !this->jump_was_held_) { this->jump_left_ = this->locomotion_.held_jump_steps(); }
	this->decision_.drop_through = dropping;
	const float sweep = 0.5f - 0.5f * std::cos(static_cast<float>(this->sweep_phase_) * 0.14f);
	Vector2F aim(this->heading_, this->difficulty_ == BotDifficulty::easy ? 0.7f : (0.36f + 0.44f * sweep));
	bool targeted = true;
	if (engaging)
	{
		const WeaponTuning& tool = this->tuning_->weapon(view.weapon);
		aim = match_bot_ballistics::aim_direction(tool, this->tuning_->projectile(tool.details.proj_type),
			view.velocity, enemy->center - view.center, enemy->velocity);
	}
	else if (canopy_threat != nullptr)
	{
		// The pellets fall short, but the canopy can still face incoming fire.
		aim = canopy_threat->center - view.center;
	}
	else if (sprinkler != nullptr)
	{
		const WeaponTuning& tool = this->tuning_->weapon(view.weapon);
		aim = match_bot_ballistics::aim_direction(tool, this->tuning_->projectile(tool.details.proj_type),
			view.velocity, *sprinkler - view.center, {});
	}
	else if (view.support_paint && (finishing || this->deliberate(view.weapon)))
	{
		// A finishing or slow tool requalifies its support target from the
		// current pose rather than walking into a point fixed at the last replan.
		this->paint_goal_ = *view.support_paint; this->has_paint_goal_ = true;
		aim = this->paint_goal_ - view.center;
	}
	else if (this->has_paint_goal_)
	{
		aim = this->paint_goal_ - view.center;
	}
	else { targeted = false; }
	if (aim.length_squared() > 0.0f)
	{
		const float error = this->tuning_->bot(this->difficulty_).aim_error_radians;
		this->aim_error_ = (this->random_unit() * 2.0f - 1.0f) * error;
		const float angle = aim.angle() + this->aim_error_;
		this->decision_.shoot_angle = angle;
		this->decision_.shoot_direction = Vector2F(std::cos(angle), std::sin(angle));
		this->decision_.shoot_direction_requested = true;
		this->decision_.right_analog_stick = this->decision_.shoot_direction;
	}
	// Hard/Normal bots proactively latch a brief sprint-top-up on already-owned
	// turf (clearing ammo_regen_delay once at 2x regen) so they enter fights
	// loaded instead of hitting forced refill retreats.
	const bool paint_close = this->has_paint_goal_ &&
		Vector2F::distance_squared(this->paint_goal_, view.center) <=
		(view.engage_distance * 0.55f) * (view.engage_distance * 0.55f);
	const bool own_roam = view.refill_enabled && !engaging && enemy == nullptr && sprinkler == nullptr &&
		!finishing && !seek_fill && view.underfoot && view.footing == MatchBotFooting::own &&
		!view.support_open && !this->obstacle_ahead(view);
	const float top_up_goal = top_up_threshold(this->difficulty_);
	if (!own_roam || view.ammo >= top_up_goal)
	{
		this->topping_up_ = false;
	}
	else if (this->difficulty_ == BotDifficulty::hard &&
		((!paint_close && view.ammo < 0.72f) || view.ammo < 0.32f))
	{
		this->topping_up_ = true;
	}
	else if (this->difficulty_ == BotDifficulty::normal && !paint_close && view.ammo < 0.50f)
	{
		this->topping_up_ = true;
	}
	const bool save_on_own_paint = this->topping_up_;
	// Easy bots pause on their idle roaming beats and take brief burst gaps
	// in extended combat so beginners (and Normal/Hard bots) have clear openings.
	const bool easy_combat_gap = this->difficulty_ == BotDifficulty::easy &&
		this->easy_pace_ > 1 && engaging && !this->deliberate(view.weapon) &&
		(this->easy_pace_ % 3 == 2);
	const bool easy_breather = easy_idle_beat || easy_combat_gap;
	++this->easy_pace_;
	// Untargeted fire paints the floor ahead. On a known non-scoring floor it
	// only drains the reserve the bot needs on reaching scoring ground.
	this->decision_.primary_shoot = !this->refilling_ && (!view.refill_enabled || !view.shot_empty) &&
		!save_on_own_paint && !easy_breather && (targeted || !this->unscored_floor(view));
	// A sub is used on a reaction, each to its own rule (sub_use), mid-climb
	// never. The throw takes the aim for this step, with the decision's drawn
	// error, and the tool holds its shot so the tank pays for the throw.
	if (!this->refilling_ && !this->ascending_ && !this->climbing_ramp_ && !recovering &&
		(engaging || canopy_threat == nullptr))
	{
		if (const std::optional<float> throw_angle = this->sub_use(view, enemy, engaging, this->decision_.x_movement))
		{
			const float angle = *throw_angle + this->aim_error_;
			this->decision_.shoot_angle = angle;
			this->decision_.shoot_direction = Vector2F(std::cos(angle), std::sin(angle));
			this->decision_.shoot_direction_requested = true;
			this->decision_.right_analog_stick = this->decision_.shoot_direction;
			this->decision_.sub_pressed = true;
			this->decision_.primary_shoot = false;
		}
	}
	// The window steers each step; a held decision would count as blocked.
	if (finishing) { this->decision_.x_movement = 0.0f; this->decision_.left_analog_stick = {}; }
	this->react_in_ = this->tuning_->bot(this->difficulty_).reaction_steps;
}

PlayerInputData MatchBot::think(const MatchBotObservation& view)
{
	PlayerInputData neutral;
	neutral.connected = true;
	if (!view.alive)
	{
		// Death drops everything a replan does, and the jump hold, reserve,
		// ride and aim error with it.
		this->replan_traversal();
		this->had_alive_step_ = false;
		this->jump_was_held_ = this->refilling_ = false;
		this->riding_ = false;
		this->ride_hold_left_ = 0;
		this->decision_ = neutral;
		this->aim_error_ = 0.0f;
		return neutral;
	}
	if (!this->had_alive_step_)
	{
		this->had_alive_step_ = true;
		this->react_in_ = this->tuning_->bot(this->difficulty_).reaction_steps;
		this->progress_origin_ = view.center;
	}
	const BotTuning& policy = this->tuning_->bots();
	// Expire visited platform memory after ~14s of non-climbing play so
	// surviving bots reclaim stolen turf without expiring the base of a
	// multi-step climb while still completing it.
	if (!this->ascending_ && !this->climbing_ramp_)
	{
		for (VisitedSupport& entry : this->visited_supports_) { --entry.expires_in; }
		std::erase_if(this->visited_supports_, [](const VisitedSupport& entry) { return entry.expires_in <= 0; });
	}
	if (this->strafe_steps_left_ > 0) { --this->strafe_steps_left_; }
	if (this->combat_jump_cooldown_ > 0) { --this->combat_jump_cooldown_; }
	++this->sweep_phase_;
	const bool final_stretch = view.match_time_remaining >= 0.0f && view.match_time_remaining <= 30.0f;
	const float resume_threshold = (final_stretch && this->difficulty_ != BotDifficulty::easy) ?
		std::min(policy.reserve_resume, 0.32f) : policy.reserve_resume;
	const float top_up_release = top_up_threshold(this->difficulty_);
	if (this->topping_up_ && (!view.refill_enabled || !view.enemies.empty() || !view.underfoot ||
		view.footing != MatchBotFooting::own || view.ammo >= top_up_release))
	{
		this->topping_up_ = false;
		this->react_in_ = std::min(this->react_in_, 1);
	}
	if (!view.refill_enabled)
	{
		// Disabling refill also releases an existing reserve hold and its
		// retreat immediately, without waiting for ammunition to recover.
		if (this->refilling_) { this->ride_stalled_ = 0; this->react_in_ = 1; }
		this->refilling_ = false;
	}
	else if (view.shot_empty || view.ammo <= policy.reserve_low) { this->refilling_ = true; }
	else if (this->refilling_ && view.ammo >= resume_threshold) { this->refilling_ = false; this->ride_stalled_ = 0; }
	if (view.grounded && view.footing != MatchBotFooting::enemy)
	{ this->has_off_enemy_ = true; this->off_enemy_center_ = view.center; }
	if (this->seeking_after_descent_ && !view.grounded) { this->descent_airborne_ = true; }
	if (this->seeking_after_descent_ && view.grounded)
	{
		for (const MatchBotSupport& support : view.supports)
		{
			if (support.paintable && std::fabs(view.center.y + view.size.y * 0.5f - support.bounds.top()) < 0.1f &&
				view.center.x >= support.bounds.left() && view.center.x <= support.bounds.right())
			{ this->seeking_after_descent_ = this->descent_airborne_ = false; }
		}
	}
	if (!this->ascending_ && !this->climbing_ramp_ && this->decision_.x_movement != 0.0f && std::fabs(view.velocity.x) < 1.0f)
	{
		++this->blocked_steps_;
	}
	else { this->blocked_steps_ = 0; }
	if (!this->ascending_ && !this->climbing_ramp_ && this->decision_.x_movement != 0.0f && this->recovery_left_ == 0)
	{
		if (Vector2F::distance_squared(view.center, this->progress_origin_) >=
			policy.progress_distance * policy.progress_distance)
		{
			this->progress_origin_ = view.center;
			this->progress_steps_ = 0;
		}
		else if (++this->progress_steps_ >= policy.progress_window_steps)
		{
			// Velocity alone misses pacing or a moving support carrying us back
			// and forth without making progress toward any new territory.
			this->blocked_steps_ = std::max(this->blocked_steps_, policy.stuck_turn_steps);
		}
	}
	else
	{
		this->progress_origin_ = view.center;
		this->progress_steps_ = 0;
	}
	// A visible enemy ends the window and keeps the ordinary reaction delay.
	if (this->finish_left_ > 0 && !view.enemies.empty()) { this->finish_left_ = 0; }
	else if (this->finish_left_ > 0 && (!view.grounded || this->recovery_left_ > 0))
	{ this->finish_left_ = 0; this->react_in_ = 1; }
	// A new ride starts a fresh hold; the hold counts down while riding.
	const MatchBotSupport* mover = this->moving_support(view);
	if (mover == nullptr) { this->ride_hold_left_ = 0; }
	else if (!this->riding_ || !same_support(*mover, this->ride_support_))
	{
		this->ride_support_ = *mover; this->ride_hold_left_ = policy.mover_hold_steps;
		this->ride_unpainted_ = view.support_unpainted; this->ride_stalled_ = 0;
	}
	else if (this->ride_hold_left_ > 0) { --this->ride_hold_left_; }
	this->riding_ = mover != nullptr;
	// The hold is there to paint the top. Once the unpainted count stops
	// falling for a progress window (or two of this tool's shots, if longer)
	// of steps the bot could fire, counted afresh when its reserve resumes,
	// the ride ends as if its hold had.
	if (mover != nullptr && this->ride_hold_left_ > 0 && view.support_unpainted >= 0)
	{
		if (this->ride_unpainted_ < 0 || view.support_unpainted < this->ride_unpainted_)
		{ this->ride_unpainted_ = view.support_unpainted; this->ride_stalled_ = 0; }
		else if (!this->refilling_ && (!view.refill_enabled || !view.shot_empty))
		{
			const int shots = static_cast<int>(std::ceil(2.0 * static_cast<double>(
				this->tuning_->weapon(view.weapon).details.shoot_interval) * simulation::simulation_hz));
			if (++this->ride_stalled_ >= std::max(policy.progress_window_steps, shots))
			{
				this->ride_hold_left_ = 0;
				if (this->finish_left_ > 0 && same_support(this->finish_support_, *mover))
				{ this->finish_left_ = 0; this->react_in_ = 1; }
			}
		}
	}
	// Decide now rather than inheriting a drop through the support.
	if (mover != nullptr && this->finish_left_ == 0 && this->ride_hold_left_ > 0 && ride_target(view, *mover) &&
		view.enemies.empty() && this->recovery_left_ == 0 && !this->ascending_ && !this->climbing_ramp_)
	{ this->react_in_ = std::min(this->react_in_, 1); }
	// Once a Normal/Hard bot reaches its territory goal, release it so it keeps
	// cruising forward until the next replan instead of overshooting and turning
	// back to an already-visited spot.
	if (this->has_territory_goal_ && this->difficulty_ != BotDifficulty::easy &&
		this->finish_left_ == 0 && !this->ascending_ && !this->climbing_ramp_ &&
		std::fabs(this->goal_.x - view.center.x) <= view.size.x * 0.5f &&
		std::fabs(this->goal_.y - view.center.y) <= view.size.y)
	{
		this->has_goal_ = false;
		this->has_route_goal_ = false;
		this->has_territory_goal_ = false;
	}
	if (this->recovery_left_ == 0 && this->replan_in_-- <= 0) { this->choose_territory(view); }
	const auto* canopy_threat = nearest_canopy_threat(view);
	if (--this->react_in_ <= 0) { this->decide(view, canopy_threat); }
	PlayerInputData input = this->decision_;
	// A throw is one press. Its aim lasts only this step: the next reacts
	// afresh, so the tool does not fire along the throw's arc.
	if (this->decision_.sub_pressed) { this->decision_.sub_pressed = false; this->react_in_ = 1; }
	if (this->ascending_) { this->steer_ascent(view, input); }
	if (this->climbing_ramp_) { this->steer_ramp(view, input); }
	if (this->finish_left_ > 0)
	{
		this->steer_finish(view, input);
		this->jump_left_ = 0;
		if (--this->finish_left_ == 0) { this->react_in_ = 1; }
	}
	// One deliberate shot outlasts its decision. With a checked top target and
	// no visible opponent, re-aim each step with the decision's drawn error and
	// spend it only on an angle that lands. A climb's pose changes faster than
	// that shot recovers, so mid-chain it is spent on nothing else.
	// Before this life's first decision there is no drawn error to reuse.
	const bool slow = view.enemies.empty() && view.enemy_sprinklers.empty() && !input.sub_pressed &&
		this->deliberate(view.weapon) && this->decision_.shoot_direction_requested;
	if (slow && view.support_paint)
	{
		const float angle = (*view.support_paint - view.center).angle() + this->aim_error_;
		input.shoot_angle = angle;
		input.shoot_direction = Vector2F(std::cos(angle), std::sin(angle));
		input.shoot_direction_requested = true;
		input.right_analog_stick = input.shoot_direction;
		input.primary_shoot = match_bot_territory::top_launch_lands(view, view.support_bounds, angle, *this->tuning_);
	}
	else if (slow && (this->ascending_ || this->climbing_ramp_ || this->continue_ascent_)) { input.primary_shoot = false; }
	// A fill is a shot of opportunity, independent of the movement plan.
	// Recheck its reach from this pose before spending a ready shot.
	if (!view.fill_triggers.empty() && input.shoot_direction_requested && !input.sub_pressed && !this->refilling_)
	{
		const WeaponTuning& tool = this->tuning_->weapon(view.weapon);
		const ProjectileTuning& projectile = this->tuning_->projectile(tool.details.proj_type);
		// Each ballistic search integrates 32 trajectories. Try every tile on
		// short strips, or four evenly spaced ranks including both ends.
		const size_t count = view.fill_triggers.size();
		constexpr size_t max_attempts = 4;
		const size_t attempts = std::min(count, max_attempts);
		for (size_t attempt = 0; attempt < attempts; ++attempt)
		{
			const size_t index = count <= max_attempts ? attempt : attempt * (count - 1) / (max_attempts - 1);
			const Vector2F point = view.fill_triggers[index];
			const auto angle = match_bot_ballistics::paint_angle(tool, projectile, view.velocity, point - view.center);
			if (!angle) { continue; }
			input.shoot_angle = *angle + this->aim_error_;
			input.shoot_direction = Vector2F(std::cos(input.shoot_angle), std::sin(input.shoot_angle));
			input.right_analog_stick = input.shoot_direction;
			input.primary_shoot = true;
			break;
		}
	}
	input.connected = true;
	// Preserve the refill retreat. A healthy canopy can still block on an
	// empty tank; while a visible opponent can hit us, defending takes
	// priority over saving the paint for the next affordable volley.
	if (this->refilling_ || (view.refill_enabled && view.shot_empty))
	{
		input.primary_shoot = canopy_threat != nullptr && input.shoot_direction_requested && !input.sub_pressed;
		if (input.primary_shoot)
		{
			input.shoot_angle = (canopy_threat->center - view.center).angle() + this->aim_error_;
			input.shoot_direction = Vector2F(std::cos(input.shoot_angle), std::sin(input.shoot_angle));
			input.right_analog_stick = input.shoot_direction;
		}
	}
	if (view.weapon == WeaponType::umbrella && view.canopy_broken) { input.primary_shoot = false; }
	input.jump_held = this->jump_left_ > 0;
	input.jump_pressed = input.jump_held && !this->jump_was_held_;
	this->jump_was_held_ = input.jump_held;
	if (this->jump_left_ > 0) { --this->jump_left_; }
	if (this->recovery_left_ > 0) { --this->recovery_left_; }
	return input;
}
