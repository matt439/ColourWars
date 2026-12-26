#include "game/pch.h"
#include "game/objects/projectiles/projectile_rolling.h"

using namespace labrador;

ProjectileRolling::ProjectileRolling(const RectangleF& rectangle,
	const Vector2F& velocity,
	PlayerTeam team,
	int player_num,
	const Colour& team_colour,
	RenderResources* render_resources,
	RenderResources::SheetStrip strip,
	const ProjectileTuning* tuning,
	float rotation,
	const Vector2F& origin,
	SpriteFlip flip,
	float layer_depth) :
	Projectile(velocity, team, player_num, team_colour,
		ProjectileType::rolling, render_resources, strip,
		tuning,
		team_colour, rotation, origin, flip, layer_depth),
	rectangle_(rectangle)
{
	Vector2F col_size = this->details().col_rect_size;

	this->rectangle_.offset(-col_size.x / 2.0f, -col_size.y / 2.0f);
}

ProjectileRolling::ProjectileRolling(const Vector2F& centre,
	const Vector2F& velocity,
	PlayerTeam team,
	int player_num,
	const Colour& team_colour,
	RenderResources* render_resources,
	RenderResources::SheetStrip strip,
	const ProjectileTuning* tuning,
	float rotation,
	const Vector2F& origin,
	SpriteFlip flip,
	float layer_depth) :
	Projectile(velocity, team, player_num, team_colour,
		ProjectileType::rolling, render_resources, strip,
		tuning,
		team_colour, rotation, origin, flip, layer_depth),
	rectangle_(centre - this->details().col_rect_size * 0.5f,
		this->details().col_rect_size)
{
}
void ProjectileRolling::update(float dt)
{
	const ProjectileDetails& details = this->details();

	// Advance lifetime without moving this one-step volume from its spawn position.
	std::ignore = Projectile::update_movement(details.gravity,
		details.wind_resistance, dt);
}
void ProjectileRolling::on_structure_contact(const Structure& /*other*/,
	const Vector2F& /*normal*/, float /*penetration*/)
{
}
void ProjectileRolling::on_player_contact(const Player& /*other*/,
	const Vector2F& /*normal*/, float /*penetration*/)
{
}
void ProjectileRolling::resolve_travel(std::span<CollisionObject* const> objects,
	std::optional<ProjectileTargetFlags> known, ProjectileBreakables /*breakables*/)
{
	// Its volume is not swept: Level::strike_breakables tests it after contacts.
	if (this->moving_contact_ready() && (!known || known->movers))
	{
		this->resolve_rolling_translating_contacts(objects);
	}
}
void ProjectileRolling::draw(DrawList& /*draw_list*/) const
{
}
RectangleF ProjectileRolling::bounds() const
{
	return this->rectangle_;
}
const Shape* ProjectileRolling::shape() const
{
	return &this->rectangle_;
}
void ProjectileRolling::set_rectangle(const RectangleF& rectangle)
{
	this->rectangle_ = rectangle;
}
