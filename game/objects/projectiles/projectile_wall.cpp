#include "game/pch.h"
#include "game/objects/projectiles/projectile_wall.h"
#include "game/objects/terrain/structure.h"
#include <algorithm>
#include <cmath>

using namespace labrador;

Vector2F ProjectileWall::launch_origin(const Vector2F& owner_centre) const
{
	return { owner_centre.x, this->bounds().center().y };
}

CollisionMask ProjectileWall::mask() const
{
	// Never collide with enemy players (a 0-damage barrier must not delete
	// itself when deployed beside an opponent); keep ramps pass-through.
	return this->planted() ? CollisionMask{ 0 } : collision_layers::structure;
}

bool ProjectileWall::ignores_structure(const Structure& structure,
	const RectangleF& start, const RectangleF& /*finish*/, bool launch) const
{
	return structure.jump_through() &&
		(launch || start.bottom() > structure.shape()->bounding_box().top() + 0.5f);
}

void ProjectileWall::on_structure_contact(const Structure& other,
	const Vector2F& normal, float penetration)
{
	if (this->planted() || this->for_deletion()) { return; }
	// Plant only once falling onto an upward-supporting face (flat floor,
	// platform top, or 2:1 fixed slab); horizontal launch hits and side/ceiling
	// grazes push the wall clear so it drops onto support beneath it.
	if (!this->resolving_launch() && normal.y > std::abs(normal.x))
	{
		ProjectilePlanted::on_structure_contact(other, normal, penetration);
		return;
	}
	// Never push a wall downward below its supporting floor on a ceiling
	// graze during launch; let gravity drop it cleanly onto support.
	if (this->resolving_launch() && normal.y < -std::abs(normal.x))
	{
		return;
	}
	const float length_sq = normal.length_squared();
	if (length_sq > 1e-6f)
	{
		const Vector2F unit = normal / std::sqrt(length_sq);
		this->offset_rectangle(-unit * (std::max(penetration, 0.0f) + 0.05f));
	}
}

void ProjectileWall::on_player_contact(const Player& /*other*/,
	const Vector2F& /*normal*/, float /*penetration*/)
{
}

std::vector<std::unique_ptr<Projectile>> ProjectileWall::spray(int /*release*/) const
{
	const SubTuning& sub = this->sub();
	const RectangleF wall = this->bounds();
	const int count = sub.burst_count;
	// Their centres sit just above its foot, so their own size reaches the floor.
	const float y = wall.bottom() - sub.burst.details.col_rect_size.y / 2.0f;
	std::vector<std::unique_ptr<Projectile>> drops;
	drops.reserve(static_cast<size_t>(count));
	for (int index = 0; index < count; ++index)
	{
		const float share = (static_cast<float>(index) + 0.5f) / static_cast<float>(count);
		drops.push_back(this->drop(Vector2F(wall.left() + wall.width * share, y),
			Vector2F(0.0f, sub.burst_speed)));
	}
	return drops;
}
