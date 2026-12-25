#include "game/pch.h"
#include "scripts/acceptance/umbrella/fixtures.h"
#include "game/objects/player/player_builder.h"
#include "game/objects/projectiles/projectile_rolling.h"

namespace umbrella_acceptance
{
    void check_sweeps(World& world)
    {
        auto& assets = world.assets;
        const auto settings = roster();
        world.viewports.set_layout(settings.screen_layout());
        PlayerBuilder builder(&assets.tuning, &assets.presentation);
        auto players = builder.build_players(settings, world.levels.get("crossfeed"), TeamColour{},
            &assets.render, &assets.audio, &assets.preferences, &world.viewports);
        Player& player = *players.front();
        player.place_at({ 400, 480 });
        player.set_player_input(hold());
        player.prepare_canopy(dt);
        require(player.canopy().has_value(), "An equipped living player did not offer a canopy");
        const auto face = player.canopy()->bounds;
        const std::array<Player*, 1> holders{ &player };
        const auto hits = [&] { return player.primary_weapon().canopy_state().hits_left; };
        auto cover = assets.surface(face, { true, true, true, true });
        const auto& sub = assets.tuning.sub(SubType::wall);
        const auto size = sub.body.details.col_rect_size;
        const Vector2F wall_centre(face.right() - size.x * 0.5f, face.center().y);
        ProjectileWall wall(RectangleF(wall_centre, size), {}, PlayerTeam::a, 0, Colour::white, &assets.render,
            resolve_projectile_strip(sub.body, assets.render), resolve_projectile_strip(sub.burst, assets.render), &sub);
        wall.on_structure_contact(*cover, { 0.0f, 1.0f }, 0);
        require(wall.planted() && wall.bounds().right() == face.right(), "Planted wall and canopy lack the same entry face");
        const int jet_cost = Projectile::breakable_hit_cost(
            assets.tuning.projectile(ProjectileType::jet).details.player_damage);
        const std::array<CollisionObject*, 1> covers{ cover.get() }, bodies{ &player };
        const Vector2F start(face.right() + 16, face.center().y), approach(-4800, 0);
        for (const ProjectileTargetFlags flags : { ProjectileTargetFlags{ false, false },
            ProjectileTargetFlags{ false, true }, ProjectileTargetFlags{ true, false } })
        {
            player.force_respawn();
            player.place_at({ 400, 480 });
            player.set_player_input(hold());
            player.prepare_canopy(dt);
            ProjectileWall fresh_wall(RectangleF(wall_centre, size), {}, PlayerTeam::a, 0, Colour::white, &assets.render,
                resolve_projectile_strip(sub.body, assets.render), resolve_projectile_strip(sub.burst, assets.render), &sub);
            fresh_wall.on_structure_contact(*cover, { 0.0f, 1.0f }, 0);
            const std::array<Projectile*, 1> fresh_planted{ &fresh_wall };
            const auto sweep = [&](std::span<CollisionObject* const> targets,
                std::span<Projectile* const> subs, PlayerTeam team)
            {
                auto shot = straight_shot(world, start, approach, team);
                shot->update(dt);
                shot->resolve_movement_contacts(targets, flags, subs, holders);
                return shot;
            };
            const int before = hits(), wall_hits = fresh_wall.hits_left();
            require(sweep(covers, fresh_planted, PlayerTeam::b)->retire_cause() == ShotRetireCause::cover &&
                hits() == before && fresh_wall.hits_left() == wall_hits, "Cover lost a tied entry to a wall or canopy");
            require(sweep(bodies, fresh_planted, PlayerTeam::b)->retire_cause() == ShotRetireCause::breakable &&
                fresh_wall.hits_left() == std::max(0, wall_hits - jet_cost) && hits() == before,
                "An exact tie must spend planted-wall durability before the canopy");
            const float health = player.health();
            require(sweep(bodies, {}, PlayerTeam::b)->retire_cause() == ShotRetireCause::breakable &&
                player.health() == health && hits() == std::max(0, before - jet_cost),
                "A swept shot hit the player behind the canopy");
            require(!sweep(bodies, fresh_planted, PlayerTeam::a)->for_deletion() &&
                hits() == std::max(0, before - jet_cost) &&
                fresh_wall.hits_left() == std::max(0, wall_hits - jet_cost),
                "Friendly fire spent a shot or cost a block");
        }
        const int before = hits();
        auto beyond = straight_shot(world, player.center(), {}, PlayerTeam::b);
        beyond->resolve_launch_obstruction(start, bodies, std::nullopt, holders);
        require(beyond->retire_cause() == ShotRetireCause::breakable && hits() == std::max(0, before - jet_cost),
            "An enemy muzzle reaching past the canopy bypassed its face");
        const auto& rolling = assets.tuning.projectile(ProjectileType::rolling);
        ProjectileRolling roller(RectangleF(face.center(), rolling.details.col_rect_size), {}, PlayerTeam::b, 1,
            Colour::white, &assets.render, resolve_projectile_strip(rolling, assets.render), &rolling);
        roller.resolve_launch_obstruction(start, {}, std::nullopt, holders);
        roller.update(dt);
        roller.resolve_movement_contacts({}, std::nullopt, {}, holders);
        require(!roller.for_deletion() && hits() == std::max(0, before - jet_cost),
            "An unswept roller was consumed by the canopy");
        // Wave 5 (#10): 0-damage drops cost 0 durability and do not damage the canopy.
        require(Projectile::breakable_hit_cost(0.0f) == 0,
            "C10: breakable_hit_cost(0.0f) must be 0");
        const int before_zero = hits();
        player.take_canopy_hit(0.0f);
        require(hits() == before_zero && player.canopy().has_value(),
            "C10: 0-damage hit spent umbrella canopy durability");
        // Wave 5 (#11): canopy clipped against intervening solid cover does not
        // block an enemy shot on the far side of that wall.
        {
            player.force_respawn();
            player.place_at({ 400, 480 });
            player.set_player_input(hold());
            player.prepare_canopy(dt);
            const RectangleF full_canopy = player.canopy()->bounds;
            const float wall_x = player.center().x + 4.0f;
            const RectangleF blocker_rect(wall_x, full_canopy.top() - 20.0f, 8.0f, full_canopy.height + 40.0f);
            auto blocker = std::make_unique<Structure>("sprite_sheet_1", "square_white_4",
                blocker_rect, std::make_unique<RectangleF>(blocker_rect),
                &assets.render, CollisionObjectType::structure);
            const std::array<CollisionObject*, 1> wall_targets{ blocker.get() };
            const Vector2F far_start(full_canopy.right() + 12.0f, full_canopy.center().y);
            auto blocked_shot = straight_shot(world, far_start, { -4800.0f, 0.0f }, PlayerTeam::b);
            blocked_shot->update(dt);
            const int before_clip = hits();
            blocked_shot->resolve_movement_contacts(wall_targets, ProjectileTargetFlags{ false, false }, {}, holders);
            require(blocked_shot->retire_cause() == ShotRetireCause::cover && hits() == before_clip,
                "C11: Canopy poking through solid cover absorbed a shot on the far side");
        }
    }
}
