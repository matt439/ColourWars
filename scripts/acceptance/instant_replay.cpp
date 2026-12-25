#include "game/pch.h"
#include "scripts/acceptance/paint_surfaces/fixtures.h"
#include "game/contracts/simulation.h"
#include "game/match/round_tape.h"
#include "game/objects/terrain/paint_fill.h"
#include "game/objects/weapons/weapon.h"
#include "scripts/acceptance/support/probe.h"
#include "scripts/acceptance/support/json_fixture.h"
#include <iostream>

// ROAD#19: the end-of-round instant replay is the same round built again from
// its tape. A round is played as GameLevel plays it - full intro, shipping
// bots, a scripted pad human, a pause in the middle - and taped through the
// same recorder; it is then rebuilt as GameLevel::start_replay rebuilds it
// (no intro, the countdown skipped, every seat from the tape, the pause's
// gaps reapplied) and must match on every taped step, to the bit, through to
// the final paint. Uses the shipping API only, so Release checks it too.

namespace
{
    using namespace labrador;
    using paint_surfaces_acceptance::require;

    class World
    {
    public:
        explicit World(const std::filesystem::path& content) : assets(content)
        {
            for (const acceptance::ManifestEntry& stage : acceptance::manifest_level_paths(content))
            {
                auto info = std::make_unique<LevelLoadedInfo>(path_to_utf8(stage.path).c_str());
                info->validate(); levels.add(stage.name, std::move(info));
            }
        }
        std::unique_ptr<Level> build(const MatchSetup& settings, OpeningMode opening, const MatchRandom& random)
        {
            viewports.set_layout(settings.screen_layout());
            LevelBuilder builder(&viewports, &assets.render, &assets.audio, &assets.preferences,
                &levels, &assets.tuning, &assets.presentation, &resolution, nullptr, &partitioner);
            // Random, so the palette draw is part of what the seed must repeat.
            return builder.build_level(settings, TeamColourPair::random, opening, random);
        }
        paint_surfaces_acceptance::World assets;
        Registry<LevelLoadedInfo> levels{ "instant-replay" };
        ResolutionManager resolution;
        ViewportManager viewports{ &resolution };
        Partitioner partitioner;
    };

    // P1 a pad human, the other three shipping bots, on alternating teams.
    MatchSetup roster(const char* stage)
    {
        MatchSetup settings; settings.set_player_count(4);
        settings.begin_input_claims(0);
        for (int seat = 1; seat < 4; ++seat)
        {
            settings.set_player_bot(seat, static_cast<BotDifficulty>(seat % 3));
        }
        settings.set_screen_layout(layout_for_humans(settings.human_count()));
        settings.set_stage(stage); settings.set_duration(20.0f);
        for (int seat = 0; seat < 4; ++seat)
        {
            settings.set_player_team(seat, seat % 2 == 0 ? PlayerTeam::a : PlayerTeam::b);
            settings.set_player_weapon(seat, static_cast<WeaponType>((seat + 1) % 5));
        }
        return settings;
    }

    // What the replay is compared on, at one taped step.
    struct Moment
    {
        std::vector<RectangleF> players;
        std::vector<PlayerState> states;
        // The palette is drawn from the round seed's stream: the seed's part.
        std::vector<Colour> colours;
        struct Canopy
        {
            bool open;
            int hits;
            float recovery;
            bool operator==(const Canopy&) const = default;
        };
        std::vector<Canopy> canopies;
        int projectiles = 0;
        struct Fill
        {
            PlayerTeam last;
            PlayerTeam leader;
            int pending_owner;
            double cooldown;
            float area_a;
            float area_b;
            bool operator==(const Fill&) const = default;
        };
        std::optional<Fill> fill;
        bool operator==(const Moment&) const = default;
    };

    Moment moment(const Level& level)
    {
        Moment taken;
        for (int seat = 0; seat < level.player_count(); ++seat)
        {
            taken.players.push_back(level.player(seat).rectangle());
            taken.states.push_back(level.player(seat).state());
            taken.colours.push_back(level.player(seat).team_colour());
            const Weapon& weapon = level.player(seat).primary_weapon();
            if (weapon.type() == WeaponType::umbrella)
            {
                const auto canopy = weapon.canopy_state();
                taken.canopies.push_back({ canopy.open, canopy.hits_left, canopy.recovery_remaining });
            }
        }
        taken.projectiles = level.projectile_count();
        if (const PaintFill* fill = level.paint_fill())
        {
            taken.fill = Moment::Fill{ fill->last_team(), fill->leader(), fill->pending_owner(),
                fill->cooldown_remaining(), fill->trigger_area(PlayerTeam::a), fill->trigger_area(PlayerTeam::b) };
        }
        return taken;
    }

    bool same_paint(const LevelEndInfo& a, const LevelEndInfo& b)
    {
        return a.total_area == b.total_area && a.team_a_area == b.team_a_area &&
            a.team_b_area == b.team_b_area && a.player_areas == b.player_areas &&
            a.laid_areas == b.laid_areas && a.recaptured_areas == b.recaptured_areas;
    }

    // The pad human: walks, turns, jumps and sprays on a fixed script.
    PlayerInputData scripted(int tick)
    {
        PlayerInputData input; input.connected = true;
        input.x_movement = (tick / 90) % 2 == 0 ? 1.0f : -1.0f;
        input.jump_held = tick % 70 < 12;
        input.jump_pressed = tick % 70 == 0;
        input.primary_shoot = (tick / 45) % 3 != 0;
        const float angle = static_cast<float>(tick % 360) * 0.0174533f;
        input.right_analog_stick = Vector2F(std::cos(angle), std::sin(angle));
        input.shoot_direction = input.right_analog_stick;
        input.shoot_direction_requested = true;
        input.shoot_angle = input.shoot_direction.angle();
        return input;
    }

    // One viewing, as GameLevel::start_replay builds it and step_replay steps
    // it: the level built again from the tape and stepped from the tape's
    // first step to its last, each step checked against the round.
    struct Viewing
    {
        std::unique_ptr<Level> level;
        RoundTapePlayer player;
    };

    Viewing watch(World& world, const RoundTape& tape, const std::vector<Moment>& seen, const char* stage,
        int viewing)
    {
        Viewing shown{ world.build(tape.settings(), OpeningMode::off, MatchRandom(tape.seed())),
            RoundTapePlayer(&tape, 0) };
        shown.level->set_player_cheats(tape.damage_immune(), tape.infinite_ammo());
        shown.level->start_without_countdown();
        require(shown.player.replaces_bot_inputs(), "The replay let the rebuilt level's bots decide");
        std::vector<PlayerInputData> neutral(input_slots::count);
        for (auto& device : neutral) { device.connected = true; }
        while (!shown.player.finished())
        {
            const int at = shown.player.step();
            tape.apply_gaps(*shown.level, at);
            shown.level->update(neutral, tape.dt(at), &shown.player);
            require(shown.player.step() == at + 1, "A replay update did not consume exactly one taped step");
            if (!(moment(*shown.level) == seen[static_cast<size_t>(at)]))
            {
                throw std::runtime_error(std::string(stage) + ": viewing " + std::to_string(viewing) +
                    " of the replay diverged at taped step " + std::to_string(at) + " of " +
                    std::to_string(tape.steps()));
            }
        }
        return shown;
    }

    void check_canopy_replay(World& world, const std::filesystem::path& content)
    {
        // Face two humans across Crossfeed's centre mixer. Only their starting
        // positions change so the interaction can be captured as ordinary input.
        acceptance::JsonVariants arena(content / "levels/crossfeed.json", L"canopy-replay");
        const auto path = arena.write([](auto& doc)
        {
            auto& spawns = doc["spawn_locations"];
            spawns["team_a"][0]["x"].SetInt(1668); spawns["team_a"][0]["y"].SetInt(760);
            spawns["team_b"][0]["x"].SetInt(1876); spawns["team_b"][0]["y"].SetInt(760);
        });
        auto info = std::make_unique<LevelLoadedInfo>(path_to_utf8(path).c_str());
        info->validate();
        constexpr char stage[] = "canopy_replay";
        world.levels.add(stage, std::move(info));
        MatchSetup settings;
        settings.set_player_count(2); settings.begin_input_claims(0);
        require(settings.claim_input_slot(1), "Cannot claim the second canopy-replay pad");
        settings.set_stage(stage); settings.set_screen_layout(ScreenLayout::two_player);
        settings.set_player_team(0, PlayerTeam::a); settings.set_player_team(1, PlayerTeam::b);
        settings.set_player_weapon(0, WeaponType::umbrella); settings.set_player_weapon(1, WeaponType::sprayer);
        constexpr unsigned int seed = 13013;
        RoundTape tape;
        tape.start(seed, settings); tape.set_cheats(true, true);
        RoundTapeRecorder recorder(&tape);
        auto level = world.build(settings, OpeningMode::off, MatchRandom(seed));
        level->set_player_cheats(true, true);
        level->start_without_countdown();
        std::vector<PlayerInputData> inputs(input_slots::count);
        for (std::size_t seat = 0; seat < 2; ++seat)
        {
            auto& input = inputs[seat]; input.connected = true; input.primary_shoot = true;
            input.shoot_direction_requested = true;
            input.shoot_direction = Vector2F(seat == 0 ? 1.0f : -1.0f, 0.0f);
            input.shoot_angle = input.shoot_direction.angle(); input.right_analog_stick = input.shoot_direction;
        }
        std::vector<Moment> seen;
        bool opened = false, broke = false, reopened = false;
        for (int tick = 0; tick < 600; ++tick)
        {
            recorder.prepare(nullptr, simulation::seconds_per_step);
            level->update(inputs, simulation::seconds_per_step, &recorder);
            seen.push_back(moment(*level));
            const auto& canopy = seen.back().canopies.at(0);
            if (canopy.open) { opened = true; if (broke) { reopened = true; } }
            if (opened && canopy.recovery > 0.0f && canopy.hits == 0) { broke = true; }
        }
        require(opened && broke && reopened && tape.steps() == static_cast<int>(seen.size()),
            "Enemy shots did not break the held canopy and let it reopen on the recorded tape");
        const auto result = level->level_end_info();
        level.reset();
        const auto replay = watch(world, tape, seen, stage, 1);
        require(same_paint(replay.level->level_end_info(), result), "Canopy tape changed paint or player credit");
        std::cout << "PASS seeded umbrella replay: 600 steps, enemy shots, break and reopening\n";
    }

    void check_stage(World& world, const char* stage, unsigned int seed)
    {
        const MatchSetup settings = roster(stage);
        const float step = simulation::seconds_per_step;

        // The round, as GameLevel plays it.
        RoundTape tape;
        RoundTapeRecorder recorder(&tape);
        tape.start(seed, settings);
        auto level = world.build(settings, OpeningMode::full, MatchRandom(seed));
        std::vector<Moment> seen;
        std::vector<PlayerInputData> devices(input_slots::count);
        for (auto& device : devices) { device.connected = true; }
        int tick = 0;
        bool paused = false;
        while (level->state() != LevelState::zoom_out && tick < 20000)
        {
            devices[0] = scripted(tick);
            if (tape.steps() == 300 && !paused)
            {
                // Pause > Resume: the suspend, a held jump over the count-in.
                paused = true;
                tape.record_suspend(); level->suspend();
                std::vector<PlayerInputData> held = devices; held[0].jump_held = true;
                tape.record_resume(held); level->prepare_resume(held);
                level->resume();
            }
            const int before = tape.steps();
            recorder.prepare(nullptr, step);
            level->update(devices, step, &recorder);
            if (tape.steps() != before) { seen.push_back(moment(*level)); }
            ++tick;
        }
        require(level->state() == LevelState::zoom_out && paused, "The taped round did not reach time up");
        require(tape.playable() && tape.steps() == static_cast<int>(seen.size()) &&
            tape.steps() > 1100 && tape.steps() < 1300,
            "The tape did not hold exactly the round's logic steps");
        require(tape.step_before_end(8.0f) == tape.steps() - 480 && tape.step_before_end(1000.0f) == 0,
            "The replay's first step is not eight seconds before time up");
        const LevelEndInfo played = level->level_end_info();
        const std::vector<PaintSurfaceSample> played_surfaces = level->paint_surfaces();
        if (level->paint_fill())
        {
            require(std::any_of(seen.begin(), seen.end(), [](const Moment& step_state)
                { return step_state.fill && step_state.fill->last != PlayerTeam::none; }),
                "The taped fill trial never activated its painted region");
        }

        // The level the round leaves under the End menu offers Watch Replay.
        require(offers_watch_replay(tape, *level), "A finished timed round did not offer Watch Replay");
        level.reset();

        // Watch Replay, then, from the End menu it returns to, twice more: each
        // viewing builds the stage again from the same tape and must repeat the
        // round bit for bit to its final paint. The End menu loop itself is
        // the painter's (-PracticeReplayOnly), on a real GameLevel.
        for (int viewing = 1; viewing <= 3; ++viewing)
        {
            const Viewing watched = watch(world, tape, seen, stage, viewing);
            const auto& replay = watched.level;
            require(replay->state() == LevelState::zoom_out, "The replay did not end where time ran out");
            require(same_paint(replay->level_end_info(), played), "The replay's paint differs from the round's");
            const auto replay_surfaces = replay->paint_surfaces();
            require(std::equal(played_surfaces.begin(), played_surfaces.end(),
                replay_surfaces.begin(), replay_surfaces.end(), [](const PaintSurfaceSample& a, const PaintSurfaceSample& b)
                {
                    return a.source_index == b.source_index && a.face == b.face && a.corners == b.corners &&
                        a.team == b.team && a.paint_owner == b.paint_owner && a.scored_area == b.scored_area;
                }), "Replayed paint tiles differ in geometry, team or individual credit");
        }
        RoundTape spoiled = tape; spoiled.spoil();
        require(!offers_watch_replay(spoiled, *world.build(settings, OpeningMode::off, MatchRandom(seed))),
            "A spoiled tape's round still offered Watch Replay");
        std::cout << "PASS " << stage << ": " << tape.steps() << " taped steps replay bit for bit "
            "from a full-intro round with a pause, through to the final paint, on three viewings of one tape\n";
    }

    void check_tape_rules()
    {
        RoundTape tape;
        require(!tape.playable(), "An unstarted tape was playable");
        tape.start(7, MatchSetup());
        require(!tape.playable(), "An empty tape was playable");
        tape.set_cheats(true, false);
        require(tape.damage_immune() && !tape.infinite_ammo(), "Cheats before the first step were lost");
        tape.record_step(std::vector<PlayerInputData>(2), 0.5f);
        tape.record_step(std::vector<PlayerInputData>(2), 0.5f);
        require(tape.playable() && tape.steps() == 2 && tape.step_before_end(0.75f) == 0 &&
            tape.step_before_end(0.5f) == 1, "Tape steps or their seconds were miscounted");
        tape.set_cheats(true, false);
        require(tape.playable(), "Re-applying the same cheats spoiled the tape");
        tape.set_cheats(false, false);
        require(!tape.playable(), "Changing cheats mid-round left the tape playable");
        tape.start(8, MatchSetup());
        tape.record_step(std::vector<PlayerInputData>(2), 0.5f);
        tape.spoil();
        tape.record_step(std::vector<PlayerInputData>(2), 0.5f);
        require(!tape.playable() && tape.seed() == 8, "A spoiled tape recorded again or lost its seed");
        tape.start(9, MatchSetup());
        require(!tape.playable() && tape.steps() == 0 && tape.seed() == 9 && !tape.damage_immune(),
            "A new round's tape kept the last round's steps, spoil or cheats");
        std::cout << "PASS tape rules: empty and spoiled tapes are not offered; cheats change only before play\n";
    }

    // HYG#39: a build draws from its own MatchRandom streams, so what one use
    // draws never moves another, and the global rand() is never touched.
    void check_streams(World& world)
    {
        // Four pad humans on the same alternating teams as roster(): no bots.
        MatchSetup humans; humans.set_player_count(4);
        humans.begin_input_claims(0);
        for (int slot = 1; slot < 4; ++slot) { require(humans.claim_input_slot(slot), "Cannot claim a human slot"); }
        humans.set_screen_layout(ScreenLayout::four_player);
        humans.set_stage("crossfeed"); humans.set_duration(20.0f);
        for (int seat = 0; seat < 4; ++seat)
        {
            humans.set_player_team(seat, seat % 2 == 0 ? PlayerTeam::a : PlayerTeam::b);
            humans.set_player_weapon(seat, static_cast<WeaponType>((seat + 1) % 5));
        }
        const auto pair = [](const Level& level)
        { return std::make_pair(level.player(0).team_colour(), level.player(1).team_colour()); };
        std::vector<std::pair<Colour, Colour>> drawn;
        for (unsigned int seed : { 0u, 1u, 2u, 7u, 211u, 19019u })
        {
            const MatchRandom random(seed);
            const auto bare = pair(*world.build(humans, OpeningMode::off, random));
            const auto intro = pair(*world.build(humans, OpeningMode::full, random));
            const auto bots = pair(*world.build(roster("crossfeed"), OpeningMode::full, random));
            require(bare == intro && bare == bots,
                "A round seed's palette moved with the intro's persona or the shipping bots");
            if (std::find(drawn.begin(), drawn.end(), bare) == drawn.end()) { drawn.push_back(bare); }
        }
        require(drawn.size() > 1, "Every round seed drew the same Random palette");

        std::srand(4057u); const int expected_random = std::rand(); std::srand(4057u);
        auto level = world.build(roster("crossfeed"), OpeningMode::full, MatchRandom(4057u));
        require(std::rand() == expected_random,
            "A build with a Random palette, shipping bots and a full intro consumed the global rand()");
        std::cout << "PASS round streams: the palette ignores the intro and the bots; a build never touches rand()\n";
    }

    void check_disabled_capture(World& world)
    {
        class InputReplacement final : public SeatInputFilter
        {
        public:
            void filter_seats(std::vector<PlayerInputData>& seats, const Level&) override
            {
                for (auto& seat : seats) { seat = scripted(calls); }
                ++calls;
            }
            bool replaces_bot_inputs() const override { return true; }
            int calls = 0;
        } next;

        // The same recorder stays in the chain when capture is disabled. It
        // must still supply downstream input and suppress the shipping bots.
        RoundTape tape;
        RoundTapeRecorder recorder(&tape);
        const auto level = world.build(roster("crossfeed"), OpeningMode::off, MatchRandom());
        const auto same_input = [](const PlayerInputData& actual, const PlayerInputData& expected)
        {
            return actual.connected == expected.connected && actual.x_movement == expected.x_movement &&
                actual.jump_pressed == expected.jump_pressed && actual.jump_held == expected.jump_held &&
                actual.primary_shoot == expected.primary_shoot && actual.shoot_direction == expected.shoot_direction;
        };
        recorder.prepare(&next, 1.0f / 60.0f);
        require(recorder.replaces_bot_inputs(), "Disabled capture lost downstream bot-input replacement");
        for (int tick = 0; tick < 10000; ++tick)
        {
            std::vector<PlayerInputData> seats(4);
            recorder.filter_seats(seats, *level);
            require(same_input(seats.front(), scripted(tick)) && same_input(seats.back(), scripted(tick)),
                "Disabled capture did not forward downstream final input");
            tape.record_suspend(); tape.record_resume(seats);
        }
        require(next.calls == 10000 && tape.steps() == 0 && !tape.playable(),
            "Disabled capture grew input steps or skipped the downstream filter");
        // Capture may be enabled again for the next timed round.
        tape.start(10, roster("crossfeed"));
        tape.record_step(std::vector<PlayerInputData>(4), 1.0f / 60.0f);
        require(tape.steps() == 1 && tape.playable(), "Capture did not restart after being disabled");
        tape.clear();
        recorder.prepare(nullptr, 1.0f / 60.0f);
        require(!recorder.replaces_bot_inputs(), "Disabled capture replaced bots without a downstream filter");
        std::vector<PlayerInputData> unchanged(4, scripted(37));
        recorder.filter_seats(unchanged, *level);
        require(same_input(unchanged.front(), scripted(37)) && tape.steps() == 0,
            "Disabled recorder changed ordinary final input or captured after clear");
        std::cout << "PASS disabled capture: 10000 steps forward downstream input and bot replacement; "
            "capture can restart and clear\n";
    }
}

int main(int argc, char** argv)
{
    return acceptance::run_probe("instant replay", [&]
    {
        require(argc == 2, "usage: instant_replay <content>");
        World world(std::filesystem::absolute(argv[1]));
        check_tape_rules();
        check_streams(world);
        check_disabled_capture(world);
        check_canopy_replay(world, std::filesystem::absolute(argv[1]));
        unsigned int seed = 19019;
        // The ferry trial's movers and the gate trial's gate follow the paint,
        // so they replay only if it does; the lift trial's riders are carried
        // on y (ROAD#28), and the paint lift trial's follow the paint on y.
        for (const char* stage : { "crossfeed", "turbulence", "king_of_the_hill", "close_quarters", "press_tower",
            "turbulence_ferry_trial", "turbulence_gate_trial", "turbulence_lift_trial", "turbulence_paint_lift_trial" })
        {
            check_stage(world, stage, seed++);
        }
        // This roster captures the fill at the end of a complete twenty-second round.
        check_stage(world, "turbulence_fill_trial", 1);

        // Wave 2 (C53): verify start_for_timelapse / enter_reveal_now / finish_immediately parity.
        {
            const MatchSetup settings = roster("crossfeed");
            auto live = world.build(settings, OpeningMode::quick, MatchRandom(777u));
            RoundTape tape;
            RoundTapeRecorder rec(&tape);
            tape.start(777u, settings);
            live->start_without_countdown();
            for (int tick = 0; tick < 60; ++tick)
            {
                rec.prepare(nullptr, simulation::seconds_per_step);
                live->update(std::vector<PlayerInputData>(4), simulation::seconds_per_step, &rec);
            }
            live->finish_immediately();
            const LevelEndInfo expected_end = live->level_end_info();

            auto tl = world.build(settings, OpeningMode::quick, MatchRandom(777u));
            tl->start_for_timelapse();
            tl->set_arena_view(true);
            RoundTapePlayer player(&tape, 0);
            std::vector<PlayerInputData> empty_seats(4);
            while (!player.finished())
            {
                tl->update(empty_seats, tape.dt(player.step()), &player);
            }
            tl->enter_reveal_now(expected_end);
            tl->set_arena_view(false);
            const LevelEndInfo tl_end = tl->level_end_info();
            require(std::bit_cast<std::uint32_t>(tl_end.team_a_area) ==
                    std::bit_cast<std::uint32_t>(expected_end.team_a_area) &&
                std::bit_cast<std::uint32_t>(tl_end.team_b_area) ==
                    std::bit_cast<std::uint32_t>(expected_end.team_b_area),
                "C53: post-match timelapse handoff matches finish_immediately() paint totals bit-for-bit");
            require(tl->reveal_playing() || tl->revealed() || tl->state() == LevelState::overview,
                "C53: enter_reveal_now() enters reveal/overview cleanly");
            std::cout << "PASS post-match timelapse handoff parity\n";
        }
        return 0;
    });
}
