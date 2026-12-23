#include "game/pch.h"
#include "game/ai/match_bot.h"
#include "game/ai/match_bot_ballistics.h"
#include "game/contracts/simulation.h"
#include <algorithm>
#include <cmath>
#include <limits>

using namespace labrador;

namespace
{
	float top_up_threshold(BotDifficulty difficulty) noexcept
	{
		return difficulty == BotDifficulty::hard ? 0.88f : 0.76f;
	}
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
	return right ? -tilt : tilt - pi;
}

const MatchBotObservation::Enemy* MatchBot::select_enemy(const MatchBotObservation& view,
	float& nearest_sq) const
{
	const MatchBotObservation::Enemy* enemy = nullptr;
	nearest_sq = std::numeric_limits<float>::max();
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
		{ best_in_range = in_range; best_score = score; nearest_sq = distance; enemy = &candidate; }
	}
	return enemy;
}

float MatchBot::combat_movement(const MatchBotObservation& view,
	const MatchBotObservation::Enemy& enemy, bool wounded, bool enemy_wounded)
{
	const float enemy_dx = enemy.center.x - view.center.x;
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
		 (this->difficulty_ == BotDifficulty::hard && enemy.health < 0.65f && view.health >= 0.55f));
	if (press_foe)
	{
		min_range *= 0.55f;
		max_range *= 0.75f;
	}
	if (abs_dx > max_range)
	{
		return to_enemy;
	}
	if (abs_dx < min_range)
	{
		const float away = -to_enemy;
		return (this->obstacle_in_direction(view, away) || this->ledge_in_direction(view, away)) ?
			to_enemy : away;
	}
	if (view.weapon == WeaponType::roller && abs_dx >= view.size.x * 0.8f)
	{
		return to_enemy;
	}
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
	return this->strafe_dir_;
}

bool MatchBot::choose_combat_jump(const MatchBotObservation& view, bool engaging,
	bool retreating, bool wounded_disengaging)
{
	if (this->combat_jump_cooldown_ > 0 || this->difficulty_ == BotDifficulty::easy)
	{
		return false;
	}
	if (wounded_disengaging)
	{
		const bool combat_jump = this->random_unit() < 0.40f;
		if (combat_jump) { this->combat_jump_cooldown_ = simulation::simulation_hz; }
		return combat_jump;
	}
	if (engaging && !retreating && !this->deliberate(view.weapon))
	{
		float chance = this->difficulty_ == BotDifficulty::hard ? 0.24f : 0.14f;
		if (view.weapon == WeaponType::roller) { chance *= 0.80f; }
		const bool combat_jump = this->random_unit() < chance;
		if (combat_jump)
		{
			this->combat_jump_cooldown_ = this->difficulty_ == BotDifficulty::hard ?
				simulation::simulation_hz * 5 / 4 : simulation::simulation_hz * 19 / 12;
		}
		return combat_jump;
	}
	return false;
}

bool MatchBot::update_top_up(const MatchBotObservation& view, bool engaging, bool has_enemy,
	bool has_sprinkler, bool finishing, bool seek_fill)
{
	// Hard/Normal bots proactively latch a brief sprint-top-up on already-owned
	// turf (clearing ammo_regen_delay once at 2x regen) so they enter fights
	// loaded instead of hitting forced refill retreats.
	const bool paint_close = this->has_paint_goal_ &&
		Vector2F::distance_squared(this->paint_goal_, view.center) <=
		(view.engage_distance * 0.55f) * (view.engage_distance * 0.55f);
	const bool own_roam = view.refill_enabled && !engaging && !has_enemy && !has_sprinkler &&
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
	return this->topping_up_;
}

void MatchBot::apply_sub_decision(const MatchBotObservation& view,
	const MatchBotObservation::Enemy* enemy, bool engaging,
	const MatchBotObservation::Enemy* canopy_threat, bool recovering)
{
	// A sub is used on a reaction, each to its own rule (sub_use), mid-climb
	// never. The throw takes the aim for this step, with the decision's drawn
	// error, and the tool holds its shot so the tank pays for the throw.
	if (this->refilling_ || this->ascending_ || this->climbing_ramp_ || recovering ||
		(!engaging && canopy_threat != nullptr))
	{
		return;
	}
	if (const std::optional<float> throw_angle = this->sub_use(view, enemy, engaging, this->decision_.x_movement))
	{
		const float angle = match_bot_math::wrap_shoot_angle(*throw_angle + this->aim_error_);
		this->decision_.shoot_angle = angle;
		this->decision_.shoot_direction = Vector2F(std::cos(angle), std::sin(angle));
		this->decision_.shoot_direction_requested = true;
		this->decision_.right_analog_stick = this->decision_.shoot_direction;
		this->decision_.sub_pressed = true;
		this->decision_.primary_shoot = false;
	}
}
