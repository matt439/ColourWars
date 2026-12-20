#pragma once

#include "game/pch.h"
#include "scripts/acceptance/paint_surfaces/fixtures.h"
#include "game/ai/match_bot.h"
#include "game/ai/match_bot_ballistics.h"
#include "game/ai/match_bot_driver.h"
#include "game/contracts/match_variant.h"
#include "game/contracts/simulation.h"
#include "game/input/input_bindings.h"
#include "game/objects/projectiles/projectile_ball.h"
#include "game/objects/projectiles/projectile_grenade.h"
#include "game/objects/projectiles/projectile_sprinkler.h"
#include "game/objects/projectiles/projectile_wall.h"
#include "game/objects/weapons/sub_weapon.h"
#include "game/objects/weapons/weapon_builder.h"
#include "game/states/main_menu/loadout_choice.h"
#include "scripts/acceptance/support/json_fixture.h"
#include "scripts/acceptance/support/probe.h"
#include <cmath>
#include <iostream>

// ROAD#11, slices 1 to 5: the paint grenade end to end. Its tuning and what
// the loader refuses; the shared tank's sub cost and Endless paint; the
// grenade's throw, cooldown and burst; every built player carrying one; the
// Sub action's default controls and their fallbacks; a real round in which a
// thrown grenade alone paints the stage; the shipping bots' throws, by
// policy at each difficulty and tool, and in real bot rounds; the
// sprinkler: its tuning, a seat that carries it, and in a real round where
// it sticks, how long it sprays, what it touches and what breaks it; and
// the paint wall: where a player sets it down, and in a real round that it
// stands on the floor, stops enemy shots and not its own team's, paints
// beneath itself, breaks and expires; the bots' answer to an enemy's planted
// subs (REV#21): the world lists each standing one, an enemy wall blocks a
// bot's sight, and a bot shoots an enemy sprinkler in its reach; and the
// loadout: Weapon Select's tool-then-sub steps, Random, the sub line's copy,
// and the HUD's readiness mark.


namespace sub_weapons_acceptance
{
    using namespace labrador;
    using acceptance::require;
    constexpr float dt = simulation::seconds_per_step;

    inline bool close_to(float actual, float expected, float tolerance = 0.0001f)
    {
        return std::fabs(actual - expected) <= tolerance;
    }

    // A projectile's velocity is its own business; one step of flight shows
    // it, give or take that step's gravity and drag: 2500 * dt is under 42
    // at 60 steps a second, so `slack` covers a ball's first step.
    inline Vector2F flown(Projectile& projectile)
    {
        const Vector2F before = projectile.bounds().center();
        projectile.update(dt);
        return (projectile.bounds().center() - before) / dt;
    }
    constexpr float slack = 50.0f;

    inline MatchSetup setup(MatchVariant variant, bool bot = true)
    {
        MatchSetup settings;
        settings.set_variant(variant);
        settings.set_player_count(2);
        if (bot) { settings.set_player_bot(1, BotDifficulty::normal); }
        settings.begin_input_claims(0);
        if (!bot) { require(settings.claim_input_slot(1), "Cannot claim the second seat"); }
        settings.set_screen_layout(layout_for_humans(settings.human_count()));
        settings.set_stage("crossfeed");
        settings.set_duration(2.0f);
        settings.set_player_team(0, PlayerTeam::a);
        settings.set_player_team(1, PlayerTeam::b);
        settings.set_player_weapon(0, WeaponType::sprayer);
        settings.set_player_weapon(1, WeaponType::roller);
        return settings;
    }

    class World final
    {
    public:
        explicit World(const std::filesystem::path& content) : assets(content)
        {
            auto info = std::make_unique<LevelLoadedInfo>(
                path_to_utf8(content / "levels/crossfeed.json").c_str());
            info->validate();
            levels.add("crossfeed", std::move(info));
        }

        std::vector<std::unique_ptr<Player>> players(const MatchSetup& settings)
        {
            viewports.set_layout(settings.screen_layout());
            PlayerBuilder builder(&assets.tuning, &assets.presentation);
            return builder.build_players(settings, levels.get(settings.stage()),
                TeamColourTools::team_colours(TeamColourPair::blue_orange, assets.presentation.team_palette()),
                &assets.render, &assets.audio, &assets.preferences, &viewports);
        }

        std::unique_ptr<Level> level(const MatchSetup& settings)
        {
            viewports.set_layout(settings.screen_layout());
            LevelBuilder builder(&viewports, &assets.render, &assets.audio, &assets.preferences,
                &levels, &assets.tuning, &assets.presentation, &resolution, nullptr, &partitioner);
            return builder.build_level(settings, TeamColourPair::blue_orange, OpeningMode::off,
                MatchRandom(1108));
        }

        std::unique_ptr<Weapon> tank()
        {
            return WeaponBuilder::build_weapon(&assets.tuning, PlayerTeam::a, 0, 0, Colour::white,
                WeaponType::sprayer, Vector2F::zero, &assets.render, &assets.audio, &assets.preferences);
        }

        std::unique_ptr<SubWeapon> grenade()
        {
            return build_sub_weapon(&assets.tuning, SubType::grenade, PlayerTeam::a, 0,
                Colour::white, &assets.render, &assets.audio);
        }

        paint_surfaces_acceptance::World assets;
        Registry<LevelLoadedInfo> levels{ "sub-weapons" };
        ResolutionManager resolution;
        ViewportManager viewports{ &resolution };
        Partitioner partitioner;
    };

    template<class Action> bool refused(Action action)
    {
        try { action(); }
        catch (const std::runtime_error&) { return true; }
        return false;
    }


    inline PlayerInputData throwing(const Vector2F& aim)
    {
        PlayerInputData input;
        input.connected = true;
        input.sub_pressed = true;
        input.shoot_direction_requested = true;
        input.shoot_direction = aim;
        input.shoot_angle = aim.angle();
        return input;
    }


    // The bot policy's fixture: flat open floor, one enemy straight ahead.
    inline MatchBotObservation bot_view(const GameTuning& tuning, WeaponType tool, Vector2F enemy)
    {
        MatchBotObservation view;
        view.alive = view.grounded = true;
        view.size = tuning.player().size;
        view.ammo = 1.0f;
        view.engage_distance = 800.0f;
        view.weapon = tool;
        view.sub = SubType::grenade;
        view.sub_ready = true;
        view.obstacles.emplace_back(-3000.0f, view.size.y * 0.5f, 6000.0f, 100.0f);
        view.supports.push_back({ view.obstacles.back(), false });
        view.enemies.push_back({ enemy, {}, 800.0f });
        return view;
    }

    // The steps a bot presses Sub over a run, ready throughout until it throws.
    struct BotRun
    {
        std::vector<int> presses;
        PlayerInputData press;
        PlayerInputData after;
    };

    inline BotRun run_bot(MatchBot& bot, MatchBotObservation view, int steps)
    {
        BotRun run;
        bool thrown = false;
        for (int step = 0; step < steps; ++step)
        {
            const PlayerInputData input = bot.think(view);
            require(input.connected && std::isfinite(input.shoot_angle), "A bot emitted invalid input");
            if (thrown && run.presses.size() == 1 && step == run.presses.front() + 1) { run.after = input; }
            if (input.sub_pressed)
            {
                run.presses.push_back(step);
                run.press = input;
                thrown = true;
                // As the player would: the throw starts the cooldown.
                view.sub_ready = false;
            }
        }
        return run;
    }


    inline bool bots_list(const Level& level, const ProjectilePlanted* sub, PlayerTeam team, SubType type)
    {
        const std::vector<BotPlantedSub> planted = level.bot_world().planted_subs();
        if (sub == nullptr) { return planted.empty(); }
        return planted.size() == 1 && planted.front().bounds == sub->bounds() &&
            planted.front().team == team && planted.front().type == type;
    }


    void check_tuning(const World& world, const std::filesystem::path& content);
    void check_tank(World& world);
    void check_throw(World& world);
    void check_players(World& world);
    void check_controls();
    void check_round(World& world);
    void check_bot_policy(const GameTuning& tuning);
    void check_bot_planted_subs(const GameTuning& tuning);
    void check_bot_answers_planted(const GameTuning& tuning);
    void check_bot_round(World& world);
    void check_sprinkler(World& world);
    void check_wall(World& world);
    void check_loadout(World& world);
}
