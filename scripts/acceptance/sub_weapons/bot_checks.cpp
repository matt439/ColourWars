#include "game/pch.h"
#include "scripts/acceptance/sub_weapons/fixtures.h"

namespace sub_weapons_acceptance
{
    void check_bot_policy(const GameTuning& tuning)
    {
        const SubTuning& grenade = tuning.sub(SubType::grenade);
        const Vector2F near_enemy(320.0f, 0.0f);
        int throwers = 0;
        for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
        {
            const int window = tuning.bot(difficulty).reaction_steps * 3 + 2;
            const float error = tuning.bot(difficulty).aim_error_radians;
            for (const WeaponType tool : { WeaponType::sprayer, WeaponType::sniper, WeaponType::roller,
                WeaponType::mister, WeaponType::bucket, WeaponType::umbrella })
            {
                const MatchBotObservation view = bot_view(tuning, tool, near_enemy);
                std::optional<float> fixed;
                if (tool == WeaponType::roller) { fixed = -tuning.weapon(WeaponType::roller).aim_tilt; }
                const std::optional<float> expected = match_bot_ballistics::throw_angle(grenade, {},
                    near_enemy, {}, fixed, tuning.bots().sub_throw_miss);
                MatchBot bot(&tuning, difficulty, 31);
                const BotRun run = run_bot(bot, view, window);
                require(run.presses.size() == (expected ? 1u : 0u),
                    "A bot's throws at a reachable enemy did not match the ballistics");
                if (!expected) { continue; }
                ++throwers;
                const Vector2F aim = Vector2F::unit_vec_from_angle(*expected);
                require(Vector2F::dot(run.press.shoot_direction, aim) >= std::cos(error) - 0.001f &&
                    run.press.shoot_direction_requested && !run.press.primary_shoot,
                    "A bot's throw strayed past its difficulty's aim error or fired the tool with it");
                require(!run.after.sub_pressed, "A bot held Sub past one step");
                // Not ready, no sub, or an enemy out of reach: never a press.
                MatchBotObservation idle = view; idle.sub_ready = false;
                MatchBot waiting(&tuning, difficulty, 31);
                require(run_bot(waiting, idle, window).presses.empty(), "A bot pressed Sub while not ready");
                MatchBotObservation bare = view; bare.sub.reset();
                MatchBot unarmed(&tuning, difficulty, 31);
                require(run_bot(unarmed, bare, window).presses.empty(), "A bot without a sub pressed Sub");
                const MatchBotObservation remote = bot_view(tuning, tool, { 1500.0f, 0.0f });
                MatchBot distant(&tuning, difficulty, 31);
                require(run_bot(distant, remote, window).presses.empty(), "A bot threw at an enemy out of reach");
                // In a fight, a throw that would leave the reserve at its low
                // mark waits; one that leaves it just above goes.
                const float cost = grenade.cost / tuning.starting_ammo();
                MatchBotObservation short_tank = view;
                short_tank.ammo = tuning.bots().reserve_low + cost - 0.01f;
                MatchBot careful(&tuning, difficulty, 31);
                require(run_bot(careful, short_tank, window).presses.empty(),
                    "A bot threw its reserve below the low mark");
                MatchBotObservation fighting = view;
                fighting.ammo = tuning.bots().reserve_low + cost + 0.01f;
                MatchBot spender(&tuning, difficulty, 31);
                require(run_bot(spender, fighting, window).presses.size() == 1,
                    "A bot in a fight held a throw that left its reserve above the low mark");
                // Outside a fight (the enemy beyond its tool's reach), the
                // throw must leave the sub reserve; a full tank throws.
                MatchBotObservation reaching = view;
                reaching.engage_distance = near_enemy.x * 0.5f;
                reaching.ammo = tuning.bots().sub_reserve + cost - 0.01f;
                MatchBot reserved(&tuning, difficulty, 31);
                require(run_bot(reserved, reaching, window).presses.empty(),
                    "A bot outside a fight threw its tank below the sub reserve");
                reaching.ammo = 1.0f;
                if (tool == WeaponType::umbrella)
                {
                    MatchBot guarding(&tuning, difficulty, 31);
                    require(run_bot(guarding, reaching, window).presses.empty(),
                        "An Umbrella bot dropped its canopy under distant enemy threat to throw");
                    reaching.canopy_broken = true;
                }
                MatchBot full(&tuning, difficulty, 31);
                require(run_bot(full, reaching, window).presses.size() == 1,
                    "A bot outside a fight did not throw from a full tank");
                short_tank.refill_enabled = false;
                MatchBot endless(&tuning, difficulty, 31);
                require(run_bot(endless, short_tank, window).presses.size() == 1,
                    "Endless paint did not let a bot throw on a short tank");
            }
        }
        require(throwers >= 12, "Too few tools could throw at a nearby enemy");
        std::cout << "PASS bot policy: " << throwers << " difficulty/tool pairs throw once, on aim, "
            "never unready, unarmed, out of reach, below the reserve, or below the sub reserve beyond the tool's reach; "
            "Endless paint throws\n";
    }

    // The sprinkler and the wall each have their own rule (slice 6): the
    // sprinkler is planted on unowned scoring floor ahead while no enemy is
    // engaged, the wall set down between the bot and a visible enemy whose
    // tool reaches it, within the wall's height.
    void check_bot_planted_subs(const GameTuning& tuning)
    {
        const SubTuning& sprinkler = tuning.sub(SubType::sprinkler);
        const SubTuning& wall = tuning.sub(SubType::wall);
        int planters = 0;
        for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
        {
            const int window = tuning.bot(difficulty).reaction_steps * 3 + 2;
            const float error = tuning.bot(difficulty).aim_error_radians;
            for (const WeaponType tool : { WeaponType::sprayer, WeaponType::sniper, WeaponType::roller,
                WeaponType::mister, WeaponType::bucket, WeaponType::umbrella })
            {
                // Sprinkler: open paintable floor, nobody in sight.
                MatchBotObservation open = bot_view(tuning, tool, {});
                open.enemies.clear();
                open.sub = SubType::sprinkler;
                open.supports.back().paintable = true;
                MatchBot planter(&tuning, difficulty, 31);
                const BotRun planted = run_bot(planter, open, window);
                require(planted.presses.size() <= 1, "A bot planted its sprinkler twice on one cooldown");
                if (!planted.presses.empty())
                {
                    ++planters;
                    // A throw at floor level a few strides out on either side.
                    bool on_aim = false;
                    for (const float side : { 1.0f, -1.0f })
                    {
                        std::optional<float> fixed;
                        if (tool == WeaponType::roller)
                        {
                            const float tilt = tuning.weapon(WeaponType::roller).aim_tilt;
                            fixed = side > 0.0f ? -tilt : pi + tilt;
                        }
                        const std::optional<float> expected = match_bot_ballistics::throw_angle(sprinkler, {},
                            { side * open.size.x * 3.0f, open.size.y * 0.5f }, {}, fixed, tuning.bots().sub_throw_miss);
                        on_aim = on_aim || (expected && Vector2F::dot(planted.press.shoot_direction,
                            Vector2F::unit_vec_from_angle(*expected)) >= std::cos(error) - 0.001f);
                    }
                    require(on_aim && !planted.press.primary_shoot,
                        "A bot's sprinkler missed the floor ahead or fired the tool with it");
                    // The grenade's sub reserve is not the sprinkler's: a tank
                    // left just above the low mark still plants.
                    MatchBotObservation lean = open;
                    lean.ammo = tuning.bots().reserve_low + sprinkler.cost / tuning.starting_ammo() + 0.01f;
                    MatchBot thrifty(&tuning, difficulty, 31);
                    require(run_bot(thrifty, lean, window).presses.size() == 1,
                        "A bot held its sprinkler for the grenade's sub reserve");
                }
                // Never on its own paint, on floor that scores nothing, or in a fight.
                MatchBotObservation owned = open; owned.footing = MatchBotFooting::own;
                MatchBot proud(&tuning, difficulty, 31);
                require(run_bot(proud, owned, window).presses.empty(), "A bot planted a sprinkler on its own paint");
                MatchBotObservation bare = open; bare.supports.back().paintable = false;
                MatchBot wasteful(&tuning, difficulty, 31);
                require(run_bot(wasteful, bare, window).presses.empty(), "A bot planted a sprinkler on unscored floor");
                MatchBotObservation fight = bot_view(tuning, tool, { 320.0f, 0.0f });
                fight.sub = SubType::sprinkler;
                fight.supports.back().paintable = true;
                MatchBot fighter(&tuning, difficulty, 31);
                require(run_bot(fighter, fight, window).presses.empty(), "A bot planted a sprinkler mid-fight");

                // Wall: an enemy on the bot's floor, clear of where it lands.
                const float clear = wall.reach + wall.body.details.col_rect_size.x * 0.5f + open.size.x * 0.5f;
                for (const float side : { 1.0f, -1.0f })
                {
                    MatchBotObservation duel = bot_view(tuning, tool, { side * (clear + 120.0f), 0.0f });
                    duel.sub = SubType::wall;
                    MatchBot guard(&tuning, difficulty, 31);
                    const BotRun walled = run_bot(guard, duel, window);
                    // Active combat movement turns even a roller toward a duelling opponent,
                    // so every tool faces the enemy on either side and places its wall.
                    const size_t expected = 1u;
                    require(walled.presses.size() == expected, "A bot did not set its wall down against a duel");
                    if (expected == 1u)
                    {
                        require(walled.press.shoot_direction.x * side > 0.0f && !walled.press.primary_shoot,
                            "A bot set its wall down on the wrong side or fired the tool with it");
                    }
                }
                const auto never = [&](MatchBotObservation view, const char* message)
                {
                    view.sub = SubType::wall;
                    MatchBot bot(&tuning, difficulty, 31);
                    require(run_bot(bot, view, window).presses.empty(), message);
                };
                never(bot_view(tuning, tool, { clear - 10.0f, 0.0f }), "A bot walled an enemy inside the wall's reach");
                never(bot_view(tuning, tool, { clear + 120.0f, -wall.body.details.col_rect_size.y }),
                    "A bot walled an enemy above the wall's top");
                never(bot_view(tuning, tool, { clear + 120.0f, open.size.y }), "A bot walled an enemy below its floor");
                MatchBotObservation harmless = bot_view(tuning, tool, { clear + 120.0f, 0.0f });
                harmless.enemies.back().engage_distance = clear;
                never(harmless, "A bot walled an enemy whose tool cannot reach it");
                MatchBotObservation alone = open; alone.supports.back().paintable = false;
                never(alone, "A bot set a wall down with nobody to stop");
            }
        }
        require(planters >= 12, "Too few tools planted a sprinkler on open floor");
        std::cout << "PASS bot planted subs: " << planters << " difficulty/tool pairs plant a sprinkler ahead, never "
            "on own paint, unscored floor or mid-fight; walls go down between duels, never too close, outside the "
            "wall's height, against a harmless or absent enemy\n";
    }

    // REV#21's driver fixture: flat open floor, the bot (team A) at the
    // origin and one enemy (team B) on the floor ahead, every sight line
    // clear but for the planted subs it lists.
    class PlantedWorld final : public BotWorld
    {
    public:
        PlantedWorld(const GameTuning& tuning, WeaponType tool) : tuning_(&tuning), tool_(tool) {}

        Vector2F enemy;
        bool enemy_alive = true;
        std::vector<BotPlantedSub> planted;

        int participant_count() const override { return 2; }
        BotBody body(int participant) const override
        {
            BotBody result;
            result.team = participant == 0 ? PlayerTeam::a : PlayerTeam::b;
            result.center = participant == 0 ? Vector2F::zero : this->enemy;
            result.alive = participant == 0 || this->enemy_alive;
            result.health = 100.0f;
            result.grounded = true;
            result.ammo = this->tuning_->starting_ammo();
            result.weapon = participant == 0 ? this->tool_ : WeaponType::sprayer;
            result.tool_ready = true;
            return result;
        }
        std::vector<PlayerTeam> gate_permissions() const override { return {}; }
        std::vector<PaintSurfaceSample> paint_surfaces() const override { return {}; }
        std::vector<RectangleF> obstacles(PlayerTeam) const override { return { floor() }; }
        std::vector<MatchBotSupport> supports(PlayerTeam) const override { return { { floor(), false } }; }
        std::vector<MatchBotRamp> ramps() const override { return {}; }
        std::optional<PlayerTeam> top_paint_team(Vector2F, PlayerTeam) const override { return std::nullopt; }
        std::vector<BotPlantedSub> planted_subs() const override { return this->planted; }
        bool line_of_sight(Vector2F, Vector2F) const override { return true; }
        bool traversal_line_of_sight(Vector2F, Vector2F, PlayerTeam) const override { return true; }

        RectangleF floor() const
        { return { -3000.0f, this->tuning_->player().size.y * 0.5f, 6000.0f, 100.0f }; }

    private:
        const GameTuning* tuning_;
        WeaponType tool_;
    };

    // Bots answer an enemy's planted subs (REV#21): an enemy paint wall
    // blocks their sight and their own team's does not; an enemy sprinkler
    // in the tool's reach is shot while no enemy is engaged, and an engaged
    // enemy comes first. Driven through MatchBotDriver, as a match drives it.
    void check_bot_answers_planted(const GameTuning& tuning)
    {
        const Vector2F wall_size = tuning.sub(SubType::wall).body.details.col_rect_size;
        const Vector2F sprinkler_size = tuning.sub(SubType::sprinkler).body.details.col_rect_size;
        const float floor_top = tuning.player().size.y * 0.5f;
        int pairs = 0;
        for (const BotDifficulty difficulty : { BotDifficulty::easy, BotDifficulty::normal, BotDifficulty::hard })
        {
            const int window = tuning.bot(difficulty).reaction_steps * 3 + 2;
            const float error = tuning.bot(difficulty).aim_error_radians;
            for (const WeaponType tool : { WeaponType::sprayer, WeaponType::sniper })
            {
                const WeaponTuning& weapon = tuning.weapon(tool);
                const ProjectileTuning& shot = tuning.projectile(weapon.details.proj_type);
                // MatchBotDriver's engagement distance for a body with no muzzle reach.
                const float reach = match_bot_ballistics::horizontal_reach(weapon, shot) +
                    shot.details.col_rect_size.x * 0.5f + tuning.player().size.x * 0.5f;
                const auto run = [&](const PlantedWorld& world)
                {
                    MatchBotDriver driver(&tuning,
                        std::vector<std::optional<BotDifficulty>>{ difficulty, std::nullopt }, 41);
                    std::vector<PlayerInputData> inputs(2);
                    for (int step = 0; step < window; ++step) { driver.drive(inputs, world); }
                    require(inputs.front().connected && std::isfinite(inputs.front().shoot_angle),
                        "A bot emitted invalid input");
                    return inputs.front();
                };
                // Whether the shot is on the aim at target, within the difficulty's error.
                const auto aims_at = [&](const PlayerInputData& input, Vector2F target)
                {
                    const Vector2F aim = match_bot_ballistics::aim_direction(weapon, shot, {}, target, {}).normalized();
                    return input.shoot_direction_requested &&
                        Vector2F::dot(input.shoot_direction, aim) >= std::cos(error) - 0.001f;
                };
                const auto wall_at = [&](float x, PlayerTeam team)
                {
                    return BotPlantedSub{ RectangleF(x - wall_size.x * 0.5f, floor_top - wall_size.y,
                        wall_size.x, wall_size.y), team, SubType::wall };
                };
                // Stuck under cover above the floor: its centre lies well clear
                // of the floor-ward aim a bot with no target takes.
                const auto sprinkler_at = [&](float x, PlayerTeam team)
                {
                    return BotPlantedSub{ RectangleF(x - sprinkler_size.x * 0.5f, -150.0f - sprinkler_size.y * 0.5f,
                        sprinkler_size.x, sprinkler_size.y), team, SubType::sprinkler };
                };

                // An enemy in reach: aimed at in clear sight and past its own
                // team's wall, never through an enemy wall.
                PlantedWorld duel(tuning, tool);
                duel.enemy = Vector2F(reach * 0.5f, 0.0f);
                require(aims_at(run(duel), duel.enemy), "A bot did not aim at an enemy in clear sight");
                duel.planted = { wall_at(reach * 0.25f, PlayerTeam::b) };
                require(!aims_at(run(duel), duel.enemy), "A bot aimed at an enemy through an enemy paint wall");
                duel.planted = { wall_at(reach * 0.25f, PlayerTeam::a) };
                require(aims_at(run(duel), duel.enemy), "Its own team's wall hid an enemy from a bot");

                // No enemy alive: an enemy sprinkler in reach ahead is fired
                // on; its own team's, one out of reach, or one
                // behind an enemy wall is not.
                PlantedWorld lone(tuning, tool);
                lone.enemy = Vector2F(reach * 0.5f, 0.0f);
                lone.enemy_alive = false;
                const BotPlantedSub target = sprinkler_at(reach * 0.6f, PlayerTeam::b);
                const Vector2F centre = target.bounds.center();
                lone.planted = { target };
                const PlayerInputData fired = run(lone);
                require(aims_at(fired, centre) && fired.primary_shoot,
                    "A bot did not shoot an enemy sprinkler in its reach");
                lone.planted = { sprinkler_at(reach * 0.6f, PlayerTeam::a) };
                require(!aims_at(run(lone), centre), "A bot shot its own team's sprinkler");
                const BotPlantedSub remote = sprinkler_at(reach + sprinkler_size.x, PlayerTeam::b);
                lone.planted = { remote };
                require(!aims_at(run(lone), remote.bounds.center()),
                    "A bot shot at an enemy sprinkler beyond its reach");
                lone.planted = { target, wall_at(reach * 0.3f, PlayerTeam::b) };
                require(!aims_at(run(lone), centre), "A bot shot at an enemy sprinkler through an enemy wall");

                // An enemy in reach on one side and a sprinkler on the other:
                // the enemy first.
                PlantedWorld both(tuning, tool);
                both.enemy = Vector2F(reach * 0.5f, 0.0f);
                both.planted = { sprinkler_at(-reach * 0.5f, PlayerTeam::b) };
                const PlayerInputData fight = run(both);
                require(aims_at(fight, both.enemy) && !aims_at(fight, both.planted.front().bounds.center()),
                    "A bot shot a sprinkler while an enemy in reach was engaged");
                ++pairs;
            }
        }
        std::cout << "PASS bot answers planted subs: " << pairs << " difficulty/tool pairs aim past their own "
            "wall and never through an enemy's, shoot an enemy sprinkler in reach and in sight (never their own, "
            "one out of reach or behind an enemy wall), and fight an engaged enemy first\n";
    }

    // A roller and a sprayer bot on crossfeed for a minute, under either
    // refill rule, carrying each sub in turn.
    void check_bot_round(World& world)
    {
        for (const SubType carried : { SubType::grenade, SubType::sprinkler, SubType::wall })
        {
        int used = 0;
        for (const MatchVariant variant : { MatchVariant::standard, MatchVariant::endless_paint })
        {
            // The host stays human and idle; a sprayer bot joins its team.
            MatchSetup settings = setup(variant);
            settings.set_player_count(3);
            settings.set_player_bot(2, BotDifficulty::hard);
            settings.set_player_team(2, PlayerTeam::a);
            settings.set_player_weapon(2, WeaponType::sprayer);
            settings.set_player_sub(1, carried);
            settings.set_player_sub(2, carried);
            settings.set_screen_layout(layout_for_humans(settings.human_count()));
            settings.set_duration(120.0f);
            auto level = world.level(settings);
            level->start_without_countdown();
            const std::vector<PlayerInputData> devices(input_slots::count);
            std::array<int, 2> throws{};
            std::array<float, 2> cooldown{};
            for (int step = 0; step < 60 * simulation::simulation_hz; ++step)
            {
                level->update(devices, dt);
                for (size_t index = 0; index < throws.size(); ++index)
                {
                    const SubWeapon* sub = level->player(static_cast<int>(index) + 1).sub_weapon();
                    require(sub != nullptr && sub->type() == carried, "A bot seat did not carry its sub");
                    const float now = sub->cooldown_remaining();
                    if (now > cooldown[index]) { ++throws[index]; }
                    cooldown[index] = now;
                }
            }
            // Where the two bots meet is the stage's business; that they use
            // each sub when they should, at each tool, is the policy checks'.
            // Here: a real round's bots use it, never faster than the cooldown.
            const int most = static_cast<int>(60.0f / world.assets.tuning.sub(carried).cooldown) + 1;
            used += throws[0] + throws[1];
            require(throws[0] <= most && throws[1] <= most, "A bot used its sub faster than the cooldown");
            std::cout << "PASS bot round " << sub_name(carried) << " " << match_variant_key(variant) <<
                ": roller used " << throws[0] << ", sprayer used " << throws[1] << " in a minute\n";
        }
        require(used > 0, std::string("No bot used its ") + sub_name(carried) + " in either round");
        }
    }
}
