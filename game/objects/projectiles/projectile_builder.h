#pragma once

#include "game/objects/projectiles/projectile.h"
#include "game/objects/projectiles/projectile_spray.h"
#include "game/objects/projectiles/projectile_jet.h"
#include "game/objects/projectiles/projectile_ball.h"
#include "game/objects/projectiles/projectile_mist.h"
#include "game/objects/projectiles/projectile_rolling.h"
#include "game/config/tuning.h"
#include "engine/render/colour.h"

class ProjectileBuilder
{
public:
	// Borrowed tuning must outlive the projectiles. Resolve the type record once
	// per shot; each type's sheet and strip are resolved here, once, against
	// render_resources, which every build_projectiles call must also be given.
	ProjectileBuilder(const GameTuning* tuning,
		const labrador::RenderResources* render_resources);

	// Transfers non-null projectiles to the weapon, then Player checks launch
	// obstruction before Level transfers ownership to Scene.
	std::vector<std::unique_ptr<Projectile>> build_projectiles(
		const labrador::Vector2F& position,
		const labrador::Vector2F& velocity,
		PlayerTeam team,
		int player_num,
		const labrador::Colour& team_colour,
		ProjectileType type,
		labrador::RenderResources* render_resources) const;

	// One fan member, on its own heading and the pellet's cached strip.
	std::unique_ptr<Projectile> build_pellet(const labrador::Vector2F& centre,
		const labrador::Vector2F& velocity, PlayerTeam team, int owner,
		const labrador::Colour& colour, labrador::RenderResources* resources) const;
private:
	const GameTuning* tuning_ = nullptr;
	std::array<labrador::RenderResources::SheetStrip,
		static_cast<size_t>(ProjectileType::count)> strips_;

	// Fan five mist projectiles using the same tuning record.
	static std::vector<std::unique_ptr<Projectile>>
		build_mist_projectiles(
			const labrador::Vector2F& position,
			const labrador::Vector2F& velocity,
			PlayerTeam team,
			int player_num,
			const labrador::Colour& team_colour,
			const ProjectileTuning* mist,
			labrador::RenderResources* render_resources,
			labrador::RenderResources::SheetStrip strip);
};
