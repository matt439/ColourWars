#include "game/pch.h"
#include "game/objects/level/level.h"
#include "game/objects/terrain/backdrop_splats.h"
#include "game/objects/terrain/collider.h"
#include "game/objects/projectiles/projectile_ball.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

using namespace labrador;

void Level::handle_launch_burst(const LaunchBurstEvent& event)
{
	if (event.is_grenade && event.has_burst)
	{
		if (const auto& sound = this->tuning_->sub(SubType::grenade).burst_sound)
		{
			this->grenade_burst_audio_.play(event.owner, sound->volume);
		}
	}
	if (this->backdrop_splats_ != nullptr && event.team != PlayerTeam::none)
	{
		const Colour colour = this->team_colours_.team_colour(event.team);
		if (event.is_grenade && event.has_burst)
		{
			this->backdrop_splats_->stamp(event.center, colour,
				62.0f, ++this->backdrop_splat_seq_);
		}
		else if (!event.is_grenade && event.type == ProjectileType::ball && event.width >= 70.0f)
		{
			this->backdrop_splats_->stamp(event.center, colour,
				46.0f, ++this->backdrop_splat_seq_);
		}
	}
}

void Level::strike_breakables()
{
	for (Projectile* target : this->projectiles_)
	{
		if (!target->takes_hits()) { continue; }
		const RectangleF bounds = target->bounds();
		for (Projectile* shot : this->projectiles_)
		{
			if (!target->takes_hits()) { break; }
			// Only enemy rollers; a swept shot met it in its sweep, along its
			// path (REV#3), so its travel's bounding box never counts. A shot
			// spends itself on the hit.
			if (shot == target || shot->for_deletion() || shot->takes_hits() ||
				is_swept(shot->projectile_type()) ||
				shot->team() == target->team() || !shot->travel_bounds().intersects(bounds)) { continue; }
			shot->set_for_deletion(true);
			target->take_hit(shot->player_damage());
		}
	}
}

void Level::burst_projectiles()
{
	std::vector<std::unique_ptr<Projectile>> drops;
	for (Projectile* projectile : this->projectiles_)
	{
		if (projectile == nullptr) { continue; }
		std::vector<std::unique_ptr<Projectile>> burst = projectile->take_burst();
		const ProjectileType kind = projectile->projectile_type();
		const bool grenade_burst = projectile->is_grenade() && !burst.empty();
		if (grenade_burst)
		{
			if (const auto& sound = this->tuning_->sub(SubType::grenade).burst_sound)
			{
				this->grenade_burst_audio_.play(projectile->player_num(), sound->volume);
			}
		}
		if (this->backdrop_splats_ != nullptr)
		{
			const PlayerTeam team = projectile->team();
			if (team != PlayerTeam::none)
			{
				const Colour colour = this->team_colours_.team_colour(team);
				if (grenade_burst)
				{
					// Heavy Grenade explosion stamps a bold non-scoring splatter on the backdrop.
					this->backdrop_splats_->stamp(projectile->bounds().center(), colour,
						62.0f, ++this->backdrop_splat_seq_);
				}
				else if (projectile->for_deletion() && !projectile->is_grenade() &&
					kind == ProjectileType::ball && projectile->bounds().width >= 70.0f)
				{
					// Heavy Bucket splash stamps a chunky backdrop splatter where it lands.
					this->backdrop_splats_->stamp(projectile->bounds().center(), colour,
						46.0f, ++this->backdrop_splat_seq_);
				}
			}
		}
		for (auto& drop : burst)
		{
			drops.push_back(std::move(drop));
		}
	}
	for (auto& drop : drops)
	{
		// A drop starts inside whatever stopped the grenade only by overlap:
		// it has not travelled, so its launch is its own position.
		drop->resolve_launch_obstruction(drop->bounds().center(),
			this->structures_.projectile_targets(), this->structures_.target_flags(),
			this->canopy_holders_, this->breakables_);
		drop->flush_paint_audio(*this->paint_audio_);
		if (const auto contact = drop->take_blocked_contact())
		{
			this->blocked_shot_feedback_->emit(*contact);
		}
		if (drop->for_deletion())
		{
			this->drop_launch_retirements_.count(*drop, false);
		}
		else
		{
			// Pending, like a tool's shot, until end_tick() admits it.
			this->pending_projectiles_.push_back(this->scene_->add(std::move(drop)));
		}
	}
}

void Level::dispatch_combat_events()
{
	// Route hit and kill confirmations back to the attacking player (matched by
	// primary weapon paint-owner index, covering both human seats and bots).
	for (Player* victim : this->players_)
	{
		for (const ShooterHitEvent& hit : victim->take_shooter_hit_events())
		{
			for (Player* candidate : this->players_)
			{
				if (candidate->primary_weapon().player_num() == hit.attacker_owner)
				{
					candidate->on_enemy_hit(hit.fatal);
					break;
				}
			}
		}
		const std::optional<EliminationBurst> burst = victim->take_elimination_burst();
		if (!burst.has_value())
		{
			continue;
		}
		const SubTuning& grenade_sub = this->tuning_->sub(SubType::grenade);
		this->elimination_burst_tuning_ = grenade_sub.burst;
		this->elimination_burst_tuning_.details.player_damage = 0.0f;
		this->elimination_burst_tuning_.details.delete_timer = 0.45f;
		this->elimination_burst_tuning_.details.size = { 42.0f, 42.0f };
		this->elimination_burst_tuning_.details.col_rect_size = { 42.0f, 42.0f };
		constexpr int burst_count = 12;
		const float base_speed = grenade_sub.burst_speed;
		const std::uint32_t seq = ++this->elimination_burst_seq_;
		if (this->backdrop_splats_ != nullptr)
		{
			this->backdrop_splats_->stamp(burst->origin, burst->colour,
				74.0f, ++this->backdrop_splat_seq_ ^ (seq * 2654435761u));
		}
		const Vector2F size = this->elimination_burst_tuning_.details.col_rect_size;
		for (int spoke = 0; spoke < burst_count; ++spoke)
		{
			const int angle_step = static_cast<int>((seq * 7u +
				static_cast<std::uint32_t>(spoke) * 13u) % 11u) - 5;
			const float angle = -pi / 2.0f +
				2.0f * pi * static_cast<float>(spoke) / static_cast<float>(burst_count) +
				static_cast<float>(angle_step) * 0.025f;
			const int speed_step = static_cast<int>((seq * 11u +
				static_cast<std::uint32_t>(spoke) * 5u) % 7u) - 3;
			const float speed = base_speed * (1.0f + static_cast<float>(speed_step) * 0.05f);
			const Vector2F velocity = Vector2F::unit_vec_from_angle(angle) * speed;
			auto drop = std::make_unique<ProjectileBall>(
				RectangleF(burst->origin, size), velocity,
				burst->team, burst->owner, burst->colour,
				this->render_resources_, this->elimination_burst_strip_,
				&this->elimination_burst_tuning_);
			drop->resolve_launch_obstruction(drop->bounds().center(),
				this->structures_.projectile_targets(), this->structures_.target_flags(),
				this->canopy_holders_, this->breakables_);
			drop->flush_paint_audio(*this->paint_audio_);
			if (!drop->for_deletion())
			{
				this->pending_projectiles_.push_back(this->scene_->add(std::move(drop)));
			}
		}
	}
}

void Level::resolve_projectile_movement()
{
	// Resolve the first hit along each projectile's travel before endpoint contacts
	// can consume it in scene order or miss a thin paintable face.
	// What the targets answer about movers and slabs was asked at admission.
	const ProjectileTargetFlags flags = this->structures_.target_flags();
	// The planted subs standing as this tick's travel begins, in scene order.
	// One planted during the walk takes hits from the next tick, whatever its
	// place in the scene; one broken during it stops nothing more (the sweep
	// asks takes_hits again).
	this->canopy_holders_.clear();
	for (Player* player : this->players_)
	{
		if (player->canopy()) { this->canopy_holders_.push_back(player); }
	}
	this->breakables_.clear();
	for (Projectile* projectile : this->projectiles_)
	{
		if (projectile->takes_hits()) { this->breakables_.push_back(projectile); }
	}
	for (Projectile* projectile : this->projectiles_)
	{
		projectile->resolve_movement_contacts(this->structures_.projectile_targets(), flags,
			this->breakables_, this->canopy_holders_);
	}
	// breakables_ stays populated through update_players, burst_projectiles and
	// dispatch_combat_events so launch obstructions stop on planted subs, then
	// clears before end_scene_tick() can free any shot.
}

Projectile* Level::admit_projectile(std::unique_ptr<Projectile> projectile)
{
	if (projectile == nullptr)
	{
		throw std::invalid_argument("Level::admit_projectile: no projectile");
	}
	Projectile* admitted = this->scene_->add(std::move(projectile));
	this->pending_projectiles_.push_back(admitted);
	this->end_scene_tick();
	return admitted;
}

void Level::retire_projectiles()
{
	// What the coming end_tick() retires among the admitted collision objects:
	// its bounds sweep flags an object outside the scene, and every Projectile
	// records the flag, so both readings are this one predicate. A shot added
	// this tick is still pending, and end_tick() admits it whatever its flags;
	// the next end_tick() sweeps it.
	std::erase_if(this->projectiles_,
		[this](const Projectile* projectile)
		{
			const bool retired = projectile->for_deletion();
			const bool outside = !retired && !this->scene_->in_bounds(*projectile);
			if (retired || outside) { this->flight_retirements_.count(*projectile, outside); }
			return retired || outside;
		});
	// Admitted after the survivors, in the order they were added, as end_tick()
	// appends its pending list, so this list keeps the scene's order.
	this->projectiles_.insert(this->projectiles_.end(),
		this->pending_projectiles_.begin(), this->pending_projectiles_.end());
	this->pending_projectiles_.clear();
}

ShotRetirements Level::launch_retirements() const
{
	ShotRetirements total = this->drop_launch_retirements_;
	for (const Player* player : this->players_)
	{
		total += player->launch_retirements();
	}
	return total;
}

void Level::check_projectiles() const
{
#ifdef _DEBUG
	// The list must be the scene's projectiles, in scene order; a disagreement
	// would make the walks above skip, repeat or reorder a shot.
	// The perf overlay counted projectile tags, so the count must agree too.
	// The projectile targets are checked the same way once they are admitted
	// (the opening frame ends a scene tick before admission, with none): they
	// must be the scene's other collision objects in scene order, and their
	// cached mover and slab answers must be what the list answers now (REV#6).
	const std::span<CollisionObject* const> targets = this->structures_.projectile_targets();
	size_t target_index = 0;
	size_t index = 0;
	size_t tagged = 0;
	for (const CollisionObject* object : this->scene_->collision_objects())
	{
		if (is_projectile(to_collision_type(object->tag())))
		{
			++tagged;
		}
		if (const Projectile* projectile = Collider::of(*object).projectile())
		{
			if (index >= this->projectiles_.size() || this->projectiles_[index] != projectile)
			{
				throw std::logic_error("Level: the projectile list disagrees with the scene");
			}
			++index;
		}
		else if (!targets.empty())
		{
			if (target_index >= targets.size() || targets[target_index] != object)
			{
				throw std::logic_error("Level: the projectile targets disagree with the scene");
			}
			++target_index;
		}
	}
	if (!targets.empty() && (target_index != targets.size() ||
		!(this->structures_.target_flags() == ProjectileTargetFlags::scan(targets))))
	{
		throw std::logic_error("Level: the projectile targets disagree with the scene");
	}
	if (index != this->projectiles_.size() || tagged != index ||
		!this->pending_projectiles_.empty())
	{
		throw std::logic_error("Level: the projectile list disagrees with the scene");
	}
#endif
}
