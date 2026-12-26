#pragma once

#include "game/objects/projectiles/projectile.h"
#include "engine/render/colour.h"

class ProjectileRolling final : public Projectile
{
public:
	ProjectileRolling() = delete;
	// Prefer the centre overload for standard shots. This overload offsets
	// rectangle.top_left() by -col_rect_size * 0.5f, assuming top_left() is
	// the spawn centre.
	ProjectileRolling(const labrador::RectangleF& rectangle,
		const labrador::Vector2F& velocity,
		PlayerTeam team,
		int player_num,
		const labrador::Colour& team_colour,
		labrador::RenderResources* render_resources,
		labrador::RenderResources::SheetStrip strip,
		const ProjectileTuning* tuning,
		float rotation = 0.0f,
		const labrador::Vector2F& origin = labrador::Vector2F::zero,
		labrador::SpriteFlip flip = labrador::SpriteFlip::none,
		float layer_depth = 0.0f);
	ProjectileRolling(const labrador::Vector2F& centre,
		const labrador::Vector2F& velocity,
		PlayerTeam team,
		int player_num,
		const labrador::Colour& team_colour,
		labrador::RenderResources* render_resources,
		labrador::RenderResources::SheetStrip strip,
		const ProjectileTuning* tuning,
		float rotation = 0.0f,
		const labrador::Vector2F& origin = labrador::Vector2F::zero,
		labrador::SpriteFlip flip = labrador::SpriteFlip::none,
		float layer_depth = 0.0f);

	void update(float dt) override;
	// A rolling volume paints and damages everything it touches in its one
	// collision sweep. The floor must not consume it before a nearby player.
	// Its short lifetime retires it on the following update.
	void on_structure_contact(const Structure& other,
		const labrador::Vector2F& normal, float penetration) override;
	void on_player_contact(const Player& other,
		const labrador::Vector2F& normal, float penetration) override;
	void draw(labrador::DrawList& draw_list) const override;
	labrador::RectangleF bounds() const override;

	const labrador::Shape* shape() const override;
protected:
	// It never moves, so only moving surfaces passing through it are resolved;
	// planted subs strike its volume after contacts, not here.
	void resolve_travel(std::span<labrador::CollisionObject* const> objects,
		std::optional<ProjectileTargetFlags> known,
		ProjectileBreakables breakables) override;
	// Enemies between owner and muzzle belong to its ordinary contacts.
	bool launch_hits_players() const override { return false; }
	// Touching bare geometry leaves it active to reach exposed paint.
	bool duds_on_bare_cover() const override { return false; }
private:
	void set_rectangle(const labrador::RectangleF& rectangle) override;
	labrador::RectangleF rectangle_ = labrador::RectangleF::zero;
};
