#include "game/pch.h"
#include "scripts/acceptance/sub_weapons/fixtures.h"

namespace sub_weapons_acceptance
{
    // The sprinkler in a real round: dropped at the idle host's feet, it
    // sticks to the floor, touches nothing, sprays on its schedule for its
    // lifetime and retires; enemy shots break it, its own team's do not.
    void check_sprinkler(World& world)
    {
        const SubTuning& tuning = world.assets.tuning.sub(SubType::sprinkler);
        MatchSetup settings = setup(MatchVariant::standard, false);
        settings.set_player_sub(0, SubType::sprinkler);
        settings.set_duration(120.0f);
        require(settings.player_sub(0) == SubType::sprinkler && settings.player_sub(1) == SubType::grenade &&
            [&] { try { settings.set_player_sub(1, SubType::count); } catch (const std::invalid_argument&) { return true; }
                return false; }(),
            "A seat's sub is not its own choice, or took a sub that is not one");
        auto players = world.players(settings);
        require(players[0]->sub_weapon()->type() == SubType::sprinkler &&
            players[1]->sub_weapon()->type() == SubType::grenade, "A seat did not carry the sub it was given");

        auto level = world.level(settings);
        level->start_without_countdown();
        const std::vector<PlayerInputData> idle(input_slots::count);
        const Vector2F feet = level->player(0).center();
        const auto strip = [&](const ProjectileTuning& record)
        { return resolve_projectile_strip(record, world.assets.render); };
        const auto drop_sprinkler = [&](Vector2F at, PlayerTeam team)
        {
            return dynamic_cast<ProjectileSprinkler*>(level->admit_projectile(std::make_unique<ProjectileSprinkler>(
                RectangleF(at, tuning.body.details.col_rect_size), Vector2F(0.0f, 300.0f),
                team, 1, Colour::white, &world.assets.render, strip(tuning.body), strip(tuning.burst), &tuning)));
        };
        const auto step = [&] { level->update(idle, dt); };

        ProjectileSprinkler* sprinkler = drop_sprinkler(feet, PlayerTeam::a);
        require(bots_list(*level, nullptr, PlayerTeam::a, SubType::sprinkler),
            "The bots' world listed a sprinkler still in flight");
        // Just after the drop it is still pending; once admitted, it must stay
        // off the list while it falls, until it plants.
        int steps = 0, admitted_in_flight = 0;
        while (!sprinkler->planted() && steps < 120)
        {
            step(); ++steps;
            if (sprinkler->planted()) { break; }
            ++admitted_in_flight;
            require(bots_list(*level, nullptr, PlayerTeam::a, SubType::sprinkler),
                "The bots' world listed a sprinkler still in flight");
        }
        require(admitted_in_flight > 0, "The sprinkler planted before its in-flight listing was checked");
        require(sprinkler->planted() && sprinkler->mask() == 0 && sprinkler->player_damage() == 0.0f &&
            sprinkler->takes_hits(), "A dropped sprinkler did not stick to the floor, or still touches players");
        require(bots_list(*level, sprinkler, PlayerTeam::a, SubType::sprinkler),
            "The bots' world did not list a planted sprinkler as it stands");
        const Vector2F planted_at = sprinkler->bounds().center();
        const float before = level->level_end_info().team_a_area;
        // Live until just before its lifetime ends, staying put and spraying
        // once at once and then once each interval.
        const int life = static_cast<int>(std::floor(tuning.lifetime / dt)) - 2;
        for (int index = 0; index < life; ++index) { step(); }
        const int expected = static_cast<int>(std::floor(static_cast<float>(life + 1) * dt / tuning.interval)) + 1;
        require(sprinkler->bounds().center() == planted_at && std::abs(sprinkler->sprays() - expected) <= 1,
            "A planted sprinkler moved or did not spray on its schedule");
        require(level->level_end_info().team_a_area > before, "A spraying sprinkler painted nothing more");
        // Past its lifetime and its last drops' flight, nothing is left.
        for (int index = 0; index < static_cast<int>((tuning.interval + tuning.burst.details.delete_timer) / dt) + 10; ++index)
        { step(); }
        require(level->projectile_count() == 0, "A sprinkler outlived its lifetime");
        require(bots_list(*level, nullptr, PlayerTeam::a, SubType::sprinkler),
            "The bots' world listed a sprinkler past its lifetime");

        // Shots reaching it: its own team's leave it be, each enemy one is
        // spent on it, and the last of its hits breaks it.
        // Beside the host, clear of both players, on the same floor.
        sprinkler = drop_sprinkler(feet + Vector2F(160.0f, 0.0f), PlayerTeam::a);
        for (steps = 0; !sprinkler->planted() && steps < 120; ++steps) { step(); }
        require(sprinkler->planted() && std::fabs(sprinkler->bounds().center().y - planted_at.y) < 1.0f,
            "A sprinkler dropped beside the host did not stick to its floor");
        // A small ball (the spray drop's record), so it can sit on the
        // sprinkler's top without reaching the floor under it.
        const ProjectileTuning& shot = tuning.burst;
        const int shot_cost = Projectile::breakable_hit_cost(shot.details.player_damage);
        const auto shoot_at = [&](PlayerTeam team)
        {
            // Overlapping its top, clear of the floor under it.
            const RectangleF target = sprinkler->bounds();
            level->admit_projectile(std::make_unique<ProjectileBall>(
                RectangleF(Vector2F(target.center().x, target.top() - 4.0f), shot.details.col_rect_size),
                Vector2F::zero, team, 1, Colour::white, &world.assets.render, strip(shot), &shot));
            step();
        };
        shoot_at(PlayerTeam::a);
        require(sprinkler->hits_left() == tuning.hits, "Its own team's shot broke a sprinkler");
        int remaining = tuning.hits;
        while (remaining > shot_cost)
        {
            shoot_at(PlayerTeam::b);
            remaining -= shot_cost;
            require(sprinkler->hits_left() == remaining && sprinkler->takes_hits(),
                "An enemy shot that reached a sprinkler did not spend its damage-based durability");
        }
        const int sprays = sprinkler->sprays();
        shoot_at(PlayerTeam::b);
        require(bots_list(*level, nullptr, PlayerTeam::a, SubType::sprinkler),
            "The bots' world listed a broken sprinkler");
        // The last hit retires it this tick; the scene drops it at the next.
        for (int index = 0; index < static_cast<int>(tuning.burst.details.delete_timer / dt) + 10; ++index) { step(); }
        require(level->projectile_count() == 0 && sprays < static_cast<int>(tuning.lifetime / tuning.interval),
            "Its last hit did not break the sprinkler");
        // High-damage Sniper jet breaks a planted sprinkler in one decisive hit.
        sprinkler = drop_sprinkler(feet + Vector2F(160.0f, 0.0f), PlayerTeam::a);
        for (steps = 0; !sprinkler->planted() && steps < 120; ++steps) { step(); }
        const ProjectileTuning& sniper_jet = world.assets.tuning.projectile(ProjectileType::jet);
        const RectangleF sprinkler_box = sprinkler->bounds();
        level->admit_projectile(std::make_unique<ProjectileBall>(
            RectangleF(Vector2F(sprinkler_box.left() - 20.0f, sprinkler_box.center().y), sniper_jet.details.col_rect_size),
            Vector2F(2000.0f, 0.0f), PlayerTeam::b, 1, Colour::white, &world.assets.render, strip(sniper_jet), &sniper_jet));
        step();
        require(bots_list(*level, nullptr, PlayerTeam::a, SubType::sprinkler),
            "A single Sniper jet did not break a planted sprinkler");
        for (int index = 0; index < static_cast<int>(tuning.burst.details.delete_timer / dt) + 10; ++index) { step(); }
        require(level->projectile_count() == 0, "A sniper-broken sprinkler remained in the scene");
        std::cout << "PASS sprinkler: a seat carries it; it sticks, sprays " << expected <<
            " times over its life and retires; damage-based durability breaks it (1 Sniper jet), its own team's do not; "
            "the bots' world lists it only while it stands\n";
    }

    // The paint wall: a player sets it down beside them, foot level with
    // theirs; in a real round it stands on the floor, spends each enemy shot
    // that reaches it and none of its own team's, drips paint beneath
    // itself, and goes on its last hit or at the end of its lifetime.
    void check_wall(World& world)
    {
        const GameTuning& game = world.assets.tuning;
        const SubTuning& tuning = game.sub(SubType::wall);
        MatchSetup settings = setup(MatchVariant::standard, false);
        settings.set_player_sub(0, SubType::wall);
        settings.set_duration(120.0f);
        auto players = world.players(settings);
        Player& builder = *players[0];
        require(builder.sub_weapon()->type() == SubType::wall, "A seat did not carry the wall it was given");
        const float full = game.starting_ammo();
        for (const float side : { 1.0f, -1.0f })
        {
            builder.force_respawn();
            builder.set_player_input(throwing(Vector2F(side, -0.2f).normalized()));
            auto placed = builder.update_weapon_and_get_projectiles(dt, {});
            require(placed.size() == 1 && dynamic_cast<ProjectileWall*>(placed.front().get()) != nullptr,
                "A Sub press with the wall did not set one down");
            const RectangleF wall = placed.front()->bounds();
            const float feet = builder.center().y + game.player().size.y / 2.0f;
            require(close_to(wall.center().x, builder.center().x + side * tuning.reach, 0.5f) &&
                close_to(wall.bottom(), feet, 2.0f) && flown(*placed.front()).x == 0.0f,
                "A wall was not set down beside the player, foot level with theirs, dropping straight");
            require(close_to(builder.weapon_ammo(), full - tuning.cost), "A wall did not take its cost");
        }

        auto level = world.level(settings);
        level->start_without_countdown();
        const std::vector<PlayerInputData> idle(input_slots::count);
        const auto step = [&] { level->update(idle, dt); };
        const auto strip = [&](const ProjectileTuning& record)
        { return resolve_projectile_strip(record, world.assets.render); };
        const Vector2F host = level->player(0).center();
        const float floor = host.y + game.player().size.y / 2.0f;
        const auto stand_wall = [&]
        {
            // Beside team A's idle host, clear of both players.
            const Vector2F size = tuning.body.details.col_rect_size;
            auto* wall = dynamic_cast<ProjectileWall*>(level->admit_projectile(std::make_unique<ProjectileWall>(
                RectangleF(Vector2F(host.x + 160.0f, floor - size.y / 2.0f - 1.0f), size),
                Vector2F(0.0f, tuning.throw_speed), PlayerTeam::a, 0, Colour::white, &world.assets.render,
                strip(tuning.body), strip(tuning.burst), &tuning)));
            for (int count = 0; !wall->planted() && count < 60; ++count) { step(); }
            require(wall->planted() && close_to(wall->bounds().bottom(), floor, 2.0f) && wall->mask() == 0,
                "A wall did not stand on the floor it was set down above");
            return wall;
        };
        const float before = level->level_end_info().team_a_area;
        ProjectileWall* wall = stand_wall();
        require(bots_list(*level, wall, PlayerTeam::a, SubType::wall),
            "The bots' world did not list a standing wall as it stands");
        // A damaging sprayer shot stops on the wall and costs 1 durability,
        // while a 0-damage burst drop stops on it without spending durability (#10).
        const ProjectileTuning& zero_drop = tuning.burst;
        const ProjectileTuning& shot = game.projectile(ProjectileType::spray);
        const auto shoot_with = [&](const ProjectileTuning& proj, PlayerTeam team)
        {
            const RectangleF target = wall->bounds();
            level->admit_projectile(std::make_unique<ProjectileBall>(
                RectangleF(Vector2F(target.left() - 40.0f, target.center().y), proj.details.col_rect_size),
                Vector2F(1500.0f, 0.0f), team, 1, Colour::white, &world.assets.render, strip(proj), &proj));
            for (int count = 0; count < 4; ++count) { step(); }
        };
        const auto shoot = [&](PlayerTeam team) { shoot_with(shot, team); };
        shoot(PlayerTeam::a);
        require(wall->hits_left() == tuning.hits, "Its own team's shot was stopped by a wall");
        shoot_with(zero_drop, PlayerTeam::b);
        require(wall->hits_left() == tuning.hits, "C10: A 0-damage burst drop spent wall durability");
        shoot(PlayerTeam::b);
        require(wall->hits_left() == tuning.hits - 1, "An enemy shot passed a standing wall");
        for (int count = 0; count < static_cast<int>(tuning.interval / dt) * 2; ++count) { step(); }
        require(wall->sprays() >= 2 && level->level_end_info().team_a_area > before,
            "A standing wall did not paint beneath itself");
        // It goes at the end of its lifetime, with its last drips.
        for (int count = 0; count < static_cast<int>((tuning.lifetime + shot.details.delete_timer) / dt) + 10; ++count)
        { step(); }
        require(level->projectile_count() == 0, "A wall outlived its lifetime");
        require(bots_list(*level, nullptr, PlayerTeam::a, SubType::wall),
            "The bots' world listed a wall past its lifetime");

        // Its last hit breaks it well before then.
        wall = stand_wall();
        for (int hit = 0; hit < tuning.hits; ++hit)
        {
            require(wall->takes_hits(), "A wall broke before its last hit");
            shoot(PlayerTeam::b);
        }
        require(bots_list(*level, nullptr, PlayerTeam::a, SubType::wall), "The bots' world listed a broken wall");
        for (int count = 0; count < static_cast<int>(shot.details.delete_timer / dt) + 10; ++count) { step(); }
        require(level->projectile_count() == 0, "Its last hit did not break the wall");

        // REV#3: a shot meets the wall along its path, not by the box its
        // tick's travel spans, and before a player its path reaches later.
        // The Sniper's jet flies straight at an unchanging speed (no gravity
        // or drag), so one step moves it exactly `reach` on each axis.
        const ProjectileTuning& jet = game.projectile(ProjectileType::jet);
        const int jet_cost = Projectile::breakable_hit_cost(jet.details.player_damage);
        require(jet.details.gravity == 0.0f && jet.details.wind_resistance == 0.0f &&
            jet.details.player_damage > 0.0f, "The jet record no longer flies straight or hurts");
        const float speed = 1800.0f;
        const float reach = speed * dt;
        const Vector2F size = jet.details.col_rect_size;
        const auto fire = [&](float right, float bottom, Vector2F velocity)
        {
            level->admit_projectile(std::make_unique<ProjectileBall>(
                RectangleF(Vector2F(right - size.x / 2.0f, bottom - size.y / 2.0f), size),
                velocity, PlayerTeam::b, 1, Colour::white, &world.assets.render, strip(jet), &jet));
        };
        // Rising past its top corner: the shot's foot clears the top a
        // quarter of the way through the step, before its front reaches the
        // face at six tenths. Its travel's box overlaps the corner; its path
        // does not, so the wall keeps its hits and the shot flies on.
        wall = stand_wall();
        RectangleF face = wall->bounds();
        // (The scene frees a spent shot as the step ends, so only the wall
        // and the host are read back.)
        fire(face.left() - 0.6f * reach, face.top() + 0.25f * reach, Vector2F(speed, -speed));
        step();
        require(wall->hits_left() == tuning.hits,
            "A shot whose path passed a wall's corner was spent on the box its travel spans");
        // The same corner the other way round reaches the face while the
        // foot is still below the top: one jet hit's damage cost.
        fire(face.left() - 0.25f * reach, face.top() + 0.6f * reach, Vector2F(speed, -speed));
        step();
        require(wall->hits_left() == std::max(0, tuning.hits - jet_cost),
            "A shot whose path entered a wall's corner passed it");
        // Let that wall and the shot that passed it go, so the next stands alone.
        for (int count = 0; level->projectile_count() != 0 && count < static_cast<int>(10.0f / dt); ++count)
        { step(); }
        require(level->projectile_count() == 0, "A wall or a shot outlived its lifetime");

        // A player standing half inside the wall, behind its face: the shot
        // enters the face first, so the wall takes it and the player does not.
        wall = stand_wall();
        face = wall->bounds();
        const Vector2F player_size = game.player().size;
        require(level->place_player(0, Vector2F(face.left() + 10.0f, floor - player_size.y)),
            "Cannot place the host inside the wall");
        const float middle = level->player(0).center().y;
        const float health = level->player(0).health();
        fire(face.left() - 5.0f, middle + size.y / 2.0f, Vector2F(speed, 0.0f));
        step();
        require(wall->hits_left() == std::max(0, tuning.hits - jet_cost) && level->player(0).health() == health,
            "A player inside a wall was hit before the wall that stands in front of them");
        // Just in front of the face, the player is reached first and takes
        // it, though the same step's travel would reach the wall too.
        require(level->place_player(0, Vector2F(face.left() - player_size.x - 2.0f, floor - player_size.y)),
            "Cannot place the host in front of the wall");
        fire(face.left() - player_size.x - 7.0f, middle + size.y / 2.0f,
            Vector2F((player_size.x + 20.0f) / dt, 0.0f));
        step();
        require(wall->hits_left() == std::max(0, tuning.hits - jet_cost) && level->player(0).health() < health,
            "A player in front of a wall was not hit before it");

        // The same corner pair through each of the sweep's three forms: the
        // plain rectangle sweep, the fixed-slab selection and the moving-
        // structure frame, chosen by the target flags Level would pass. The
        // shots stand outside the scene, so they are read back here.
        for (const ProjectileTargetFlags flags : { ProjectileTargetFlags{ false, false },
            ProjectileTargetFlags{ false, true }, ProjectileTargetFlags{ true, false } })
        {
            wall = stand_wall();
            face = wall->bounds();
            const std::array<Projectile*, 1> breakables{ wall };
            const auto sweep = [&](float x, float y)
            {
                auto flying = std::make_unique<ProjectileBall>(
                    RectangleF(Vector2F(x - size.x / 2.0f, y - size.y / 2.0f), size),
                    Vector2F(speed, -speed), PlayerTeam::b, 1, Colour::white, &world.assets.render,
                    strip(jet), &jet);
                flying->update(dt);
                flying->resolve_movement_contacts(std::span<CollisionObject* const>{}, flags, breakables);
                return flying;
            };
            const auto passed = sweep(face.left() - 0.6f * reach, face.top() + 0.25f * reach);
            require(!passed->for_deletion() && wall->hits_left() == tuning.hits,
                "A sweep form spent a shot on the box its travel spans past a wall's corner");
            const auto struck = sweep(face.left() - 0.25f * reach, face.top() + 0.6f * reach);
            const RectangleF stopped = struck->bounds();
            require(struck->for_deletion() && wall->hits_left() == std::max(0, tuning.hits - jet_cost),
                "A sweep form let a shot whose path entered a wall's corner pass it");
            require(stopped.right() > face.left() && stopped.right() < face.left() + 1.0f,
                "A sweep form did not stop a shot just inside the wall face it entered");
        }
        // Standing flush against an enemy wall must hit the wall, not shoot through it.
        for (const WeaponType tool : { WeaponType::sprayer, WeaponType::sniper })
        {
            MatchSetup duel = setup(MatchVariant::standard, false);
            duel.set_player_weapon(0, tool);
            duel.set_player_sub(0, SubType::wall);
            duel.set_duration(120.0f);
            auto duel_level = world.level(duel);
            duel_level->start_without_countdown();
            std::vector<PlayerInputData> duel_inputs(input_slots::count);
            duel_inputs[0].connected = true;
            duel_level->update(duel_inputs, dt);
            const Vector2F p0 = duel_level->player(0).center();
            const float floor_y = p0.y + game.player().size.y / 2.0f;
            const Vector2F wsize = tuning.body.details.col_rect_size;
            auto* enemy_wall = dynamic_cast<ProjectileWall*>(duel_level->admit_projectile(std::make_unique<ProjectileWall>(
                RectangleF(Vector2F(p0.x + game.player().size.x / 2.0f + wsize.x / 2.0f + 1.0f, floor_y - wsize.y / 2.0f - 1.0f), wsize),
                Vector2F(0.0f, tuning.throw_speed), PlayerTeam::b, 1, Colour::white, &world.assets.render,
                strip(tuning.body), strip(tuning.burst), &tuning)));
            for (int count = 0; !enemy_wall->planted() && count < 60; ++count) { duel_level->update(duel_inputs, dt); }
            require(enemy_wall->planted(), "Enemy wall did not plant for launch-obstruction check");
            const int before_hits = enemy_wall->hits_left();
            const float before_ammo = duel_level->player(0).weapon_ammo();
            duel_inputs[0].primary_shoot = true;
            duel_inputs[0].shoot_direction_requested = true;
            duel_inputs[0].shoot_direction = Vector2F(1.0f, 0.0f);
            duel_inputs[0].shoot_angle = 0.0f;
            for (int count = 0; count < 90 && enemy_wall->hits_left() == before_hits; ++count)
            {
                duel_level->update(duel_inputs, dt);
            }
            require(duel_level->player(0).weapon_ammo() < before_ammo &&
                enemy_wall->hits_left() < before_hits,
                "A weapon pressed flush against an enemy ProjectileWall shot through it");
        }
        // F005: a deployed wall must not self-delete on an enemy between owner
        // and reach, must clear overhead jump-through platforms and low ceilings,
        // must stop flush before a side wall without planting mid-air, and must
        // plant when standing on top of a jump-through platform.
        {
            const Vector2F wsize = tuning.body.details.col_rect_size;
            const RectangleF floor_rect(-500.0f, 300.0f, 1500.0f, 80.0f);
            auto floor_obj = std::make_unique<Structure>("sprite_sheet_1", "square_white_4",
                floor_rect, std::make_unique<RectangleF>(floor_rect),
                &world.assets.render, CollisionObjectType::structure);
            const auto make_wall = [&](Vector2F centre)
            {
                return std::make_unique<ProjectileWall>(RectangleF(centre, wsize),
                    Vector2F(0.0f, tuning.throw_speed), PlayerTeam::a, 0, Colour::white,
                    &world.assets.render, strip(tuning.body), strip(tuning.burst), &tuning);
            };
            const Vector2F owner_centre(100.0f, floor_rect.top() - game.player().size.y / 2.0f);
            const Vector2F drop_centre(owner_centre.x + tuning.reach,
                floor_rect.top() - wsize.y / 2.0f - 1.0f);
            // Enemy between owner and reach: wall must survive launch and plant.
            {
                MatchSetup duel = setup(MatchVariant::standard, false);
                duel.set_player_sub(0, SubType::wall);
                auto players_vec = world.players(duel);
                Player& enemy = *players_vec[1];
                const float enemy_hp = enemy.health();
                enemy.place_at(Vector2F(owner_centre.x + tuning.reach * 0.5f - game.player().size.x / 2.0f,
                    floor_rect.top() - game.player().size.y));
                auto w = make_wall(drop_centre);
                std::array<CollisionObject*, 2> targets{ floor_obj.get(), &enemy };
                w->resolve_launch_obstruction(w->launch_origin(owner_centre), targets);
                require(!w->for_deletion() && !w->planted() && enemy.health() == enemy_hp,
                    "ProjectileWall deleted itself or harmed an enemy during launch");
                for (int i = 0; !w->planted() && i < 60; ++i)
                {
                    w->update(dt);
                    w->resolve_movement_contacts(targets);
                }
                require(w->planted() && !w->for_deletion() &&
                    close_to(w->bounds().bottom(), floor_rect.top(), 2.0f),
                    "ProjectileWall did not plant on the floor past a nearby enemy");
            }
            // Side wall between owner and reach: stops flush without planting mid-air, then drops to floor.
            {
                const RectangleF side_rect(owner_centre.x + 80.0f, floor_rect.top() - 320.0f, 40.0f, 220.0f);
                auto side_wall = std::make_unique<Structure>("sprite_sheet_1", "square_white_4",
                    side_rect, std::make_unique<RectangleF>(side_rect),
                    &world.assets.render, CollisionObjectType::structure);
                auto w = make_wall(drop_centre);
                std::array<CollisionObject*, 2> targets{ floor_obj.get(), side_wall.get() };
                w->resolve_launch_obstruction(w->launch_origin(owner_centre), targets);
                require(!w->for_deletion() && !w->planted() && w->bounds().right() <= side_rect.left() + 0.05f,
                    "ProjectileWall planted mid-air or penetrated a side wall during launch");
                for (int i = 0; !w->planted() && i < 60; ++i)
                {
                    w->update(dt);
                    w->resolve_movement_contacts(targets);
                }
                require(w->planted() && close_to(w->bounds().bottom(), floor_rect.top(), 2.0f),
                    "ProjectileWall did not drop onto the floor after stopping before a side wall");
            }
            // Jump-through platform 130 units above floor: ignored when launched underneath; planted on from above.
            {
                const RectangleF plat_rect(owner_centre.x - 100.0f, floor_rect.top() - 130.0f, 400.0f, 20.0f);
                auto platform = std::make_unique<Structure>("sprite_sheet_1", "square_white_4",
                    plat_rect, std::make_unique<RectangleF>(plat_rect),
                    &world.assets.render, CollisionObjectType::structure_jump_through);
                std::array<CollisionObject*, 2> targets{ floor_obj.get(), platform.get() };
                auto under = make_wall(drop_centre);
                under->resolve_launch_obstruction(under->launch_origin(owner_centre), targets);
                require(!under->for_deletion() && !under->planted(),
                    "ProjectileWall snagged or deleted on an overhead jump-through platform during launch");
                for (int i = 0; !under->planted() && i < 60; ++i)
                {
                    under->update(dt);
                    under->resolve_movement_contacts(targets);
                }
                require(under->planted() && close_to(under->bounds().bottom(), floor_rect.top(), 2.0f),
                    "ProjectileWall planted on an overhead jump-through platform instead of the floor");

                const Vector2F on_plat_owner(owner_centre.x, plat_rect.top() - game.player().size.y / 2.0f);
                const Vector2F on_plat_drop(on_plat_owner.x + tuning.reach,
                    plat_rect.top() - wsize.y / 2.0f - 1.0f);
                auto above = make_wall(on_plat_drop);
                above->resolve_launch_obstruction(above->launch_origin(on_plat_owner), targets);
                for (int i = 0; !above->planted() && i < 60; ++i)
                {
                    above->update(dt);
                    above->resolve_movement_contacts(targets);
                }
                require(above->planted() && close_to(above->bounds().bottom(), plat_rect.top(), 2.0f),
                    "ProjectileWall did not plant on top of a jump-through platform");
            }
            // Low solid ceiling: must not plant hanging from the ceiling during launch.
            {
                const RectangleF ceil_rect(owner_centre.x - 100.0f, floor_rect.top() - 190.0f, 400.0f, 40.0f);
                auto ceiling = std::make_unique<Structure>("sprite_sheet_1", "square_white_4",
                    ceil_rect, std::make_unique<RectangleF>(ceil_rect),
                    &world.assets.render, CollisionObjectType::structure);
                std::array<CollisionObject*, 2> targets{ floor_obj.get(), ceiling.get() };
                auto under_ceil = make_wall(drop_centre);
                under_ceil->resolve_launch_obstruction(under_ceil->launch_origin(owner_centre), targets);
                require(!under_ceil->for_deletion() && !under_ceil->planted(),
                    "ProjectileWall planted on or deleted by a low ceiling during launch");
            }
            // Low solid ceiling with enough headroom (190u gap for a 180u wall):
            // must clear launch and plant cleanly on the floor below the ceiling.
            {
                const RectangleF ceil_rect(owner_centre.x - 100.0f, floor_rect.top() - 230.0f, 400.0f, 40.0f);
                auto ceiling = std::make_unique<Structure>("sprite_sheet_1", "square_white_4",
                    ceil_rect, std::make_unique<RectangleF>(ceil_rect),
                    &world.assets.render, CollisionObjectType::structure);
                std::array<CollisionObject*, 2> targets{ floor_obj.get(), ceiling.get() };
                auto under_ceil = make_wall(drop_centre);
                under_ceil->resolve_launch_obstruction(under_ceil->launch_origin(owner_centre), targets);
                require(!under_ceil->for_deletion() && !under_ceil->planted(),
                    "ProjectileWall planted on or deleted by a ceiling during launch");
                for (int i = 0; !under_ceil->planted() && i < 60; ++i)
                {
                    under_ceil->update(dt);
                    under_ceil->resolve_movement_contacts(targets);
                }
                require(under_ceil->planted() && close_to(under_ceil->bounds().bottom(), floor_rect.top(), 2.0f) &&
                    under_ceil->bounds().top() >= ceil_rect.bottom() - 0.5f,
                    "ProjectileWall did not drop and plant cleanly beneath a low ceiling");
            }
        }
        std::cout << "PASS wall: set down " << tuning.reach << " to either side at the player's feet; it stands, "
            "stops enemy shots and not its own team's, paints beneath, goes after its lifetime and on its "
            << tuning.hits << "th hit; a shot meets it along its path, not by its travel's box, and before "
            "a player behind its face; survives nearby enemies and clears side walls, overhead platforms and low ceilings\n";
    }
}
