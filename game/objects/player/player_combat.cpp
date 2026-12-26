#include "game/pch.h"
#include "game/objects/player/player.h"
#include "game/objects/pitch_variation.h"
#include "game/objects/projectiles/projectile.h"
#include <algorithm>
#include <cmath>

using namespace labrador;

namespace
{
	constexpr float knockback_min_damage = 0.05f;
	constexpr float knockback_lift_min_damage = 0.15f;
	constexpr float knockback_damage_scale = 900.0f;
	constexpr float knockback_min_strength = 70.0f;
	constexpr float knockback_max_strength = 480.0f;
	constexpr float knockback_vertical_scale = 0.45f;
	constexpr float knockback_lift_scale = 0.32f;
	constexpr float knockback_max_lift = 160.0f;
	constexpr float hit_confirm_volume_pitch_cap = 0.25f;
	constexpr float hit_confirm_combo_window = 0.45f;
	constexpr int hit_confirm_combo_max = 8;
	constexpr float hit_confirm_combo_step = 0.035f;
	constexpr float hit_confirm_cooldown_time = 0.065f;
}

void Player::set_blocked_shot_feedback(BlockedShotFeedback* feedback)
{
	this->blocked_shot_feedback_ = feedback;
}

void Player::on_projectile_contact(Projectile& source,
	const Vector2F& /*normal*/, float /*penetration*/)
{
	// The projectile side is unchanged: paint still lands.
	if (this->damage_immune_)
	{
		return;
	}

	// Damage belongs to the projectile's own tuning record: its kind's for a
	// tool's shot, the sub's for a grenade and its drops (ROAD#11).
	const float damage = source.player_damage() *
		this->tuning_->handicap(this->handicap_).damage_taken;
	if (!(damage > 0.0f))
	{
		return;
	}
	const bool vulnerable = this->can_act();
	const CollisionLayer enemy_layer = this->team_ == PlayerTeam::a ?
		collision_layers::projectile_team_b : this->team_ == PlayerTeam::b ?
		collision_layers::projectile_team_a : CollisionLayer{ 0 };
	const bool from_enemy = enemy_layer != 0 && source.layer() == enemy_layer;
	this->health_ -= damage;
	if (this->health_ <= 0.0f)
	{
		this->underfoot_support_team_ = this->underfoot_step_team_ = PlayerTeam::none;
		this->air_own_paint_momentum_ = false;
		this->clear_carrier();
	}
	const auto record_shooter_hit = [&](int owner, bool fatal)
	{
		for (ShooterHitEvent& existing : this->pending_shooter_hits_)
		{
			if (existing.attacker_owner == owner)
			{
				existing.fatal = existing.fatal || fatal;
				return;
			}
		}
		this->pending_shooter_hits_.push_back({ owner, fatal });
	};
	if (vulnerable && this->health_ <= 0.0f)
	{
		this->primary_->reset_canopy();
		// Capture the fatal contact now: the dead state arrives next update.
		// Later hits cannot replace credit. This metadata changes no damage,
		// contact, feedback, timer, or random-number decision.
		const int owner = source.player_num();
		if (from_enemy && owner >= 0 && owner < paint_owners::count)
		{
			++this->lethal_projectiles_.enemy_by_owner[static_cast<size_t>(owner)];
			record_shooter_hit(owner, true);
		}
		else { ++this->lethal_projectiles_.uncredited; }
		if (from_enemy && source.team() != PlayerTeam::none)
		{
			this->fatal_attacker_ = EliminationBurst{
				this->rectangle_.center(), source.team(), owner, source.team_colour() };
		}
	}

	if (damage > 0.0f && this->can_act())
	{
		const int owner = source.player_num();
		if (from_enemy && owner >= 0 && owner < paint_owners::count)
		{
			record_shooter_hit(owner, false);
		}
		// Directional knockback for impactful hits (Sniper, Bucket, Umbrella pellets,
		// Roller, Grenade), clamped to player max_velocity so tunnelling bounds hold.
		if (damage >= knockback_min_damage)
		{
			const Vector2F shot_vel = source.shot_velocity();
			const float speed_sq = shot_vel.x * shot_vel.x + shot_vel.y * shot_vel.y;
			Vector2F dir = Vector2F::zero;
			if (speed_sq > 1.0f)
			{
				dir = shot_vel / std::sqrt(speed_sq);
			}
			else if (source.projectile_type() == ProjectileType::rolling)
			{
				dir = { this->center().x >= source.bounds().center().x ? 1.0f : -1.0f, 0.0f };
			}
			if (dir.x != 0.0f || dir.y != 0.0f)
			{
				const float strength = std::clamp(damage * knockback_damage_scale,
					knockback_min_strength, knockback_max_strength);
				const Vector2F max_vel = this->player_tuning().max_velocity;
				const float new_vx = std::clamp(
					colourwars::MovingObject::velocity_x() + dir.x * strength,
					-max_vel.x, max_vel.x);
				const float lift = damage >= knockback_lift_min_damage ?
					-std::min(knockback_max_lift, strength * knockback_lift_scale) : 0.0f;
				const float new_vy = std::clamp(
					colourwars::MovingObject::velocity_y() + dir.y * strength * knockback_vertical_scale + lift,
					-max_vel.y, max_vel.y);
				colourwars::MovingObject::set_velocity_x(new_vx);
				colourwars::MovingObject::set_velocity_y(new_vy);
				const bool lifted = lift < 0.0f && new_vy < 0.0f;
				if (lifted) { this->knockback_lifted_this_tick_ = true; }
				if (lifted && this->grounded())
				{
					this->supported_this_tick_ = false;
					this->projected_ramp_support_ = false;
					this->projected_fixed_slab_support_ = false;
					this->clear_carrier();
					this->ramp_support_.reset();
					this->fixed_slab_support_.reset();
					this->set_move_state(PlayerMoveState::in_air);
				}
			}
		}
		this->pending_rumble_.hit = true;
		this->start_action(PlayerAnimationState::hurt);
		this->combat_feedback_.hurt();
		if (this->preferences_->view_shake_enabled(this->player_num_)) { this->view_shake_.hurt(); }
		if (this->damage_sound_timer_ >= this->player_tuning().damage_sound_delay)
		{
			const float pitch = colourwars::deterministic_pitch_offset(
				this->pitch_counter_, this->player_num_, 0.06f);
			this->play_wave(this->damage_sound_, this->player_tuning().damage_sound.volume, pitch);
			this->damage_sound_timer_ = 0.0f;
		}
	}

	this->health_regen_timer_ = 0.0f;
}

void Player::prepare_canopy(float dt)
{
	if (this->can_act())
	{ this->primary_->prepare_canopy(this->input(), this->center(), this->facing_right(), dt); }
}

std::optional<WeaponCanopy> Player::canopy() const
{
	return this->can_act() ? this->primary_->canopy() : std::nullopt;
}

void Player::take_canopy_hit(float damage)
{
	if (this->can_act()) { this->primary_->take_canopy_hit(damage); }
}

RumbleEvents Player::take_rumble_events() noexcept
{
	RumbleEvents result = this->pending_rumble_;
	result.merge(this->primary_->take_rumble_events());
	this->pending_rumble_ = {};
	return result;
}

void Player::clear_rumble_events() noexcept
{
	this->pending_rumble_ = {};
	this->primary_->clear_rumble_events();
}

void Player::on_enemy_hit(bool fatal)
{
	const auto advance_combo = [this]()
	{
		this->hit_confirm_combo_timer_ = hit_confirm_combo_window;
		this->hit_confirm_combo_count_ = std::min(this->hit_confirm_combo_count_ + 1,
			hit_confirm_combo_max);
		this->hit_confirm_cooldown_ = hit_confirm_cooldown_time;
	};
	const bool human = this->player_num_ >= 0;
	if (fatal)
	{
		if (human)
		{
			this->play_wave(this->hit_confirm_sound_,
				this->player_tuning().hit_confirm_sound.volume, hit_confirm_volume_pitch_cap);
		}
		this->pending_rumble_.kill_confirm = true;
		if (this->preferences_->view_shake_enabled(this->player_num_))
		{
			this->view_shake_.kill_confirm();
		}
		advance_combo();
		return;
	}
	this->pending_rumble_.hit_confirm = true;
	if (this->hit_confirm_cooldown_ <= 0.0f)
	{
		if (human)
		{
			const float pitch = std::min(hit_confirm_volume_pitch_cap,
				static_cast<float>(this->hit_confirm_combo_count_) * hit_confirm_combo_step);
			this->play_wave(this->hit_confirm_sound_,
				this->player_tuning().hit_confirm_sound.volume, pitch);
		}
		advance_combo();
	}
}

std::vector<ShooterHitEvent> Player::take_shooter_hit_events()
{
	std::vector<ShooterHitEvent> events;
	events.swap(this->pending_shooter_hits_);
	return events;
}

std::vector<LaunchBurstEvent> Player::take_launch_burst_events()
{
	std::vector<LaunchBurstEvent> events;
	events.swap(this->pending_launch_bursts_);
	return events;
}

std::optional<EliminationBurst> Player::take_elimination_burst() noexcept
{
	const std::optional<EliminationBurst> burst = this->pending_elimination_burst_;
	this->pending_elimination_burst_.reset();
	return burst;
}

void Player::force_respawn()
{
	this->respawn();
}

void Player::kill()
{
	this->primary_->reset_canopy();
	this->clear_carrier();
	this->fixed_slab_support_.reset();
	this->projected_fixed_slab_support_ = false;
	this->knockback_lifted_this_tick_ = false;
	this->health_ = 0.0f;
	this->health_regen_timer_ = 0.0f;
	this->underfoot_support_team_ = this->underfoot_step_team_ = PlayerTeam::none;
	this->air_own_paint_momentum_ = false;
	this->fatal_attacker_.reset();
	this->pending_elimination_burst_.reset();
	this->quiet_character_.reset();
	this->primary_->reset_motion();
}

void Player::settle_death()
{
	if (this->state_ != PlayerState::alive || this->health_ > 0.0f) { return; }
	this->state_ = PlayerState::dead;
	this->respawn_timer_ = this->player_tuning().respawn_delay;
	this->flight_time_ = 0.0f;
	this->primary_->reset_motion();
	this->movement_audio_.reset();
	this->movement_feedback_.clear();
	this->had_ground_support_ = false;
	this->landing_feedback_ready_ = false;
	this->ramp_support_.reset();
	this->fixed_slab_support_.reset();
	this->reset_jump_input();
	this->set_move_state(PlayerMoveState::in_air);
	this->start_action(PlayerAnimationState::elimination);
	this->air_own_paint_momentum_ = false;
	this->hit_confirm_combo_timer_ = 0.0f;
	this->hit_confirm_combo_count_ = 0;
	this->hit_confirm_cooldown_ = 0.0f;
}

const PlayerLethalProjectiles& Player::lethal_projectiles() const
{
	return this->lethal_projectiles_;
}
