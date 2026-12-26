// ROAD#31: actual GameLevel qualification on the hidden native shell. The
// explicit template instantiations inspect private state without changing the
// production layout or adding test-only accessors. No drawing or readback.
namespace practice_replay_acceptance
{
    template<class Tag, typename Tag::Type Member> struct Access
    {
        friend typename Tag::Type member(Tag) { return Member; }
    };
    struct TapeTag { using Type = RoundTape GameLevel::*; friend Type member(TapeTag); };
    struct SettingsTag { using Type = MatchSetup GameLevel::*; friend Type member(SettingsTag); };
    struct StartTag { using Type = MatchStart GameLevel::*; friend Type member(StartTag); };
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
    struct LevelTag { using Type = std::unique_ptr<Level> GameLevel::*; friend Type member(LevelTag); };
    template struct Access<LevelTag, &GameLevel::level_>;
#endif
    struct BuildTag { using Type = void (GameLevel::*)(); friend Type member(BuildTag); };
    struct EndMenuTag { using Type = void (GameLevel::*)(); friend Type member(EndMenuTag); };
    struct StepReplayTag { using Type = void (GameLevel::*)(); friend Type member(StepReplayTag); };
    struct EndReplayTag { using Type = void (GameLevel::*)(); friend Type member(EndReplayTag); };
    struct ReplayPlayerTag
    {
        using Type = std::unique_ptr<RoundTapePlayer> GameLevel::*;
        friend Type member(ReplayPlayerTag);
    };
    struct UpdateTag
    {
        using Type = void (GameLevel::*)(const std::vector<SlotInput>&, float, SeatInputFilter*);
        friend Type member(UpdateTag);
    };
    struct PostMatchTimelapseTag
    {
        using Type = bool GameLevel::*;
        friend Type member(PostMatchTimelapseTag);
    };
    struct PostMatchTimelapseDoneTag
    {
        using Type = bool GameLevel::*;
        friend Type member(PostMatchTimelapseDoneTag);
    };
    struct PostMatchTimelapseElapsedTag
    {
        using Type = float GameLevel::*;
        friend Type member(PostMatchTimelapseElapsedTag);
    };
    struct PostMatchFinishedLevelTag
    {
        using Type = std::unique_ptr<Level> GameLevel::*;
        friend Type member(PostMatchFinishedLevelTag);
    };
    template struct Access<TapeTag, &GameLevel::tape_>;
    template struct Access<SettingsTag, &GameLevel::settings_>;
    template struct Access<StartTag, &GameLevel::start_>;
    template struct Access<BuildTag, &GameLevel::build_and_enter_level>;
    template struct Access<EndMenuTag, &GameLevel::open_end_menu>;
    template struct Access<StepReplayTag, &GameLevel::step_replay>;
    template struct Access<EndReplayTag, &GameLevel::end_replay>;
    template struct Access<ReplayPlayerTag, &GameLevel::replay_player_>;
    template struct Access<UpdateTag, &GameLevel::step_match>;
    template struct Access<PostMatchTimelapseTag, &GameLevel::post_match_timelapse_>;
    template struct Access<PostMatchTimelapseDoneTag, &GameLevel::post_match_timelapse_done_>;
    template struct Access<PostMatchTimelapseElapsedTag, &GameLevel::post_match_timelapse_elapsed_>;
    template struct Access<PostMatchFinishedLevelTag, &GameLevel::post_match_finished_level_>;

    const RoundTape& tape(const GameLevel& game) { return game.*member(TapeTag{}); }
    // The replay's tape player while a viewing owns the GameLevel, else null.
    const RoundTapePlayer* replay(const GameLevel& game) { return (game.*member(ReplayPlayerTag{})).get(); }
    size_t gaps(const GameLevel& game) { return tape(game).gaps().size(); }
    void empty(const GameLevel& game)
    {
        require(game.level().practice() && tape(game).steps() == 0 && gaps(game) == 0 && !tape(game).playable(),
            "Untimed actual GameLevel retained shipping replay inputs or suspend/resume gaps");
    }

    MatchSetup settings(const char* stage, int count = 1)
    {
        MatchSetup result; result.set_stage(stage); result.set_duration(3.0f);
        result.set_player_count(count); result.begin_input_claims(input_slots::keyboard_and_mouse);
        for (int seat = 0; seat < count; ++seat)
        {
            if (seat > 0) { result.set_player_bot(seat, BotDifficulty::normal); }
            result.set_player_team(seat, seat % 2 == 0 ? PlayerTeam::a : PlayerTeam::b);
            result.set_player_weapon(seat, WeaponType::sprayer);
        }
        result.set_screen_layout(ScreenLayout::one_player);
        return result;
    }

    // Exact bits of public gameplay quantities, plus every scoring tile's
    // identity/geometry/ownership. Cosmetic countdown and emphasis clocks are
    // deliberately absent: replay bypasses that opening and re-emphasizes seats.
    struct Moment
    {
        std::vector<std::uint32_t> players;
        int projectiles = 0;
        std::uint64_t paint = 14695981039346656037ULL;
        bool operator==(const Moment&) const = default;
    };
    Moment moment(const Level& level)
    {
        Moment result; result.projectiles = level.projectile_count();
        for (int seat = 0; seat < level.player_count(); ++seat)
        {
            const Player& player = level.player(seat);
            const RectangleF body = player.rectangle();
            const Colour colour = player.team_colour();
            for (float value : { body.x, body.y, body.width, body.height, player.velocity().x,
                player.velocity().y, player.health(), player.weapon_ammo(), player.respawn_timer(),
                static_cast<float>(player.state()), static_cast<float>(player.move_state()),
                colour.r, colour.g, colour.b, colour.a })
            { result.players.push_back(std::bit_cast<std::uint32_t>(value)); }
        }
        const auto hash = [&](std::uint64_t value)
        { result.paint ^= value; result.paint *= 1099511628211ULL; };
        for (const PaintSurfaceSample& tile : level.paint_surfaces())
        {
            hash(tile.source_index); hash(static_cast<unsigned int>(tile.face));
            hash(static_cast<unsigned int>(tile.team)); hash(static_cast<unsigned int>(tile.paint_owner));
            hash(std::bit_cast<std::uint32_t>(tile.scored_area));
            for (const Vector2F& corner : tile.corners)
            { hash(std::bit_cast<std::uint32_t>(corner.x)); hash(std::bit_cast<std::uint32_t>(corner.y)); }
        }
        return result;
    }
}

void practice_replay_checks(Application& app, Registry<LevelLoadedInfo>& levels,
    GameTuning& tuning, Presentation& presentation, const std::filesystem::path& output)
{
    using namespace practice_replay_acceptance;
    const acceptance::IsolatedSave profile(output / "practice-replay-profile");
    Save preferences; seed_play_settings(preferences, [](PlaySettings& play) { play.music_volume = play.sfx_volume = 0; play.aim_marker = false; });
    SettingsSession preferences_session(preferences);
    StageList stages{ acceptance::shipped_stage(levels, "movement_course"),
        acceptance::shipped_stage(levels, "crossfeed") };
    GameData data; data.set_application(&app); data.set_save(&preferences); data.set_settings_session(&preferences_session);
    const StageCatalog stage_catalog = acceptance::catalog_of(levels, stages, { "crossfeed", "movement_course" }); data.set_stage_catalog(&stage_catalog); data.set_tuning(&tuning); data.set_presentation(&presentation);
    // The inert director leaves the shipping path intact in both presets.
    // Debug's independent recorder is supplied explicitly below.
    StateContext& stack = app;
    const bool old_active = stack.active(), old_keyboard = app.keyboard()->focused(), old_mouse = app.mouse()->focused();
    struct Cleanup
    {
        StateContext& stack; Application& app; bool active, keyboard, mouse;
        ~Cleanup()
        {
            stack.clear();
            for (Key key : { Key::a, Key::d, Key::space, Key::escape, Key::enter, Key::up, Key::down, Key::left, Key::right })
            { app.keyboard()->on_key_up(key); }
            app.mouse()->on_button_up(MouseButton::left);
            app.mouse()->on_button_up(MouseButton::right);
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            painter_scripted_pads::states = {};
            poll_gamepads(app);
#endif
            app.keyboard()->poll(); app.keyboard()->poll(); app.mouse()->poll(); app.mouse()->poll();
            stack.notify_activation(active); app.keyboard()->set_focused(keyboard); app.mouse()->set_focused(mouse);
        }
    } cleanup{ stack, app, old_active, old_keyboard, old_mouse };
    stack.clear(); stack.notify_activation(true); app.keyboard()->set_focused(true); app.mouse()->set_focused(true);
    app.keyboard()->poll(); app.keyboard()->poll(); app.mouse()->poll(); app.mouse()->poll();
    int updates = 0, practice_steps = 0, replay_steps = 0, timed_cases = 0;
    std::ofstream csv(output / "practice-replay.csv");
    csv << "case,practice,tape_steps,gaps,reproduced_steps\n";
    const auto note = [&](const char* name, const GameLevel& game, int reproduced = 0)
    { csv << name << ',' << game.level().practice() << ',' << tape(game).steps() << ',' << gaps(game) << ',' << reproduced << '\n'; };
    const auto tick = [&](float elapsed = dt)
    { poll_gamepads(app); app.keyboard()->poll(); app.mouse()->poll(); stack.update(elapsed); ++updates; };
    const auto tap = [&](Key key)
    { app.keyboard()->on_key_down(key); tick(0.0f); app.keyboard()->on_key_up(key); tick(0.0f); };
    const auto push = [&](const MatchSetup& plan, MatchStart start)
    {
        stack.clear(); stack.push(std::make_unique<ResumeProbeRoot>());
        auto owned = std::make_unique<GameLevel>(&data, plan, start); GameLevel* game = owned.get();
        stack.push<GameMenu::MatchReturn>(std::move(owned), [](const GameMenu::MatchReturn&) {});
        return game;
    };
    const auto live = [&](GameLevel& game)
    {
        for (int step = 0; step < 1200 && game.level().state() != LevelState::active; ++step) { tick(); }
        require(stack.depth() == 2 && game.level().state() == LevelState::active, "Actual GameLevel did not enter play");
    };
    const auto pause = [&]
    {
        tap(Key::escape);
        require(stack.depth() == 3, "Actual practice/replay fixture failed to open Pause");
        tick(0.0f);
    };
    const auto resume = [&](GameLevel& game)
    {
        tap(Key::enter); require(stack.depth() == 2 && game.resume_remaining() > 0.0f, "Actual Resume omitted count-in");
        tick(game.resume_remaining() + 1.0f); require(game.resume_remaining() == 0.0f, "Actual Resume did not complete");
    };

    GameLevel* game = push(settings("movement_course"), MatchStart::menu);
    live(*game); empty(*game);
    for (int step = 0; step < 3600; ++step) { tick(); ++practice_steps; }
    empty(*game); note("sustained-practice-60-seconds", *game);
    pause(); empty(*game); resume(*game); empty(*game);
    stack.notify_activation(false); stack.notify_activation(true);
    require(game->resume_remaining() > 0.0f, "Practice focus return omitted count-in");
    tick(game->resume_remaining() + 1.0f); empty(*game); note("practice-pause-focus-resume", *game);
    pause(); tap(Key::down); tap(Key::down); tap(Key::down); tap(Key::enter);
    require(stack.depth() == 3, "Practice Restart did not open its confirmation");
    tick(0.0f); tap(Key::up); tap(Key::enter);
    require(stack.depth() == 2 && game->level().state() == LevelState::start_countdown,
        "Actual practice Restart did not rebuild the match");
    live(*game);
    for (int step = 0; step < 600; ++step) { tick(); ++practice_steps; }
    empty(*game); note("practice-restart", *game);

#if COLOURWARS_DEV_TOOLS
    // The actual Debug recorder sits downstream of the shipping filter, as in
    // GameLevel::update's step loop. This deliberately keeps the existing practice
    // Level: the user-facing record command rebuilds a developer/timed course.
    const std::vector<SlotInput> neutral = acceptance::slot_inputs(neutral_inputs());
    const Vector2F before_debug = game->level().player(0).rectangle().position();
    class Drive final : public SeatInputFilter
    {
    public:
        void filter_seats(std::vector<PlayerInputData>& seats, const Level&) override
        { seats.at(0).x_movement = 1.0f; }
    } drive;
    ReplayRecorder driven_recorder("practice-driven", ReplayFile{}, &drive, 0);
    for (int step = 0; step < 120; ++step)
    { (game->*member(UpdateTag{}))(neutral, dt, &driven_recorder); ++practice_steps; }
    empty(*game);
    const auto driven_inputs = driven_recorder.file().inputs_by_seat();
    require(driven_inputs.size() == 1 && driven_inputs[0].size() == 120 &&
        game->level().player(0).rectangle().position() != before_debug,
        "Disabled shipping tape blocked actual Debug recording or its downstream input driver");
    for (const PlayerInputData& input : driven_inputs[0])
    { require(input.x_movement == 1.0f, "Debug recorder missed the downstream driver's final input"); }
    note("independent-debug-recorder", *game);
#endif

#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
    const std::vector<LevelStation> stations = levels.get("movement_course")->stations();
    const auto station = std::find_if(stations.begin(), stations.end(),
        [](const LevelStation& point) { return point.name == "sub"; });
    require(station != stations.end(), "The actual course has no sub station");
    for (const bool scripted_pad : { false, true })
    {
        GamepadState& pad = painter_scripted_pads::states[0];
        pad.connected = scripted_pad;
        tick(0.0f); tick(0.0f);
        MatchSetup setup = settings("movement_course");
        setup.begin_input_claims(scripted_pad ? 0 : input_slots::keyboard_and_mouse);
        setup.set_player_weapon(0, WeaponType::mister);
        game = push(setup, MatchStart::menu);
        live(*game);
        Level& level = *(game->*member(LevelTag{}));
        require(level.place_player(level.participant_for_view(0), station->position), "Could not enter the sub station");
        for (int settle = 0; settle < 10; ++settle) { tick(); }
        const Vector2F stood = game->level().player(0).rectangle().position();
        const auto act = [&](Key key, GamepadButton button)
        {
            if (scripted_pad)
            {
                pad.buttons = gamepad_button_bit(button); tick(0.0f);
                pad.buttons = 0; tick(0.0f);
            }
            else { tap(key); }
        };
        const auto open_choice = [&]
        {
            act(Key::escape, GamepadButton::start);
            require(stack.depth() == 3, "Owning device did not open practice Pause");
            tick(0.0f); // Let the new page read neutral directions before navigating.
            act(Key::down, GamepadButton::dpad_down);
            act(Key::down, GamepadButton::dpad_down);
        };
        const auto verify_loadout = [&](SubType sub)
        {
            const Player& player = game->level().player(0);
            const int lesson = game->level().active_lesson();
            require(game->level().state() == LevelState::active && lesson >= 0 &&
                game->level().lesson(lesson).station == "sub" &&
                (player.rectangle().position() - stood).length_squared() < 0.25f &&
                player.primary_weapon().type() == WeaponType::mister && player.sub_weapon() != nullptr &&
                player.sub_weapon()->type() == sub, "Practice Pause lost the chosen sub, main tool or living player's place");
            empty(*game);
        };
        const auto verify_resume = [&](const char* action)
        {
            require(stack.depth() == 2 && game->resume_remaining() > 0.0f,
                std::string(action) + " skipped regular Resume for " + (scripted_pad ? "scripted pad" : "keyboard"));
            tick(game->resume_remaining() + 1.0f); tick();
            verify_loadout(SubType::grenade);
        };
        open_choice(); act(Key::left, GamepadButton::dpad_left); act(Key::escape, GamepadButton::b);
        verify_resume("Back");
        open_choice(); act(Key::right, GamepadButton::dpad_right);
        act(Key::up, GamepadButton::dpad_up); act(Key::up, GamepadButton::dpad_up);
        act(Key::enter, GamepadButton::a); verify_resume("Resume");
        for (const SubType sub : { SubType::sprinkler, SubType::wall, SubType::grenade })
        {
            open_choice(); act(Key::right, GamepadButton::dpad_right); act(Key::enter, GamepadButton::a);
            require(stack.depth() == 2 && game->resume_remaining() == 0.0f,
                "Confirming a sub choice did not rebuild directly into play");
            live(*game); tick(); verify_loadout(sub);
            const float full = game->level().player(0).weapon_ammo();
            if (scripted_pad)
            {
                pad.right_stick = Vector2F::direction_right;
                pad.buttons = gamepad_button_bit(GamepadButton::right_shoulder);
            }
            else
            {
                app.mouse()->on_move({ app.resolution_manager()->resolution_ivec().x - 1, 370 });
                app.mouse()->on_button_down(MouseButton::right);
            }
            tick();
            const float spent = full - game->level().player(0).weapon_ammo();
            pad.right_stick = Vector2F::zero; pad.buttons = 0;
            app.mouse()->on_button_up(MouseButton::right); tick(0.0f);
            require(std::abs(spent - tuning.sub(sub).cost) < 0.5f,
                "Ordinary Sub action from the station did not spend the chosen sub's reserve cost");
        }
        note(scripted_pad ? "practice-subs-scripted-pad" : "practice-subs-keyboard-mouse", *game);
        std::cout << "PASS practice Pause " << (scripted_pad ? "scripted pad" : "keyboard/mouse") <<
            ": Back, Resume, three changes at the sub station and ordinary reserve costs\n";
        pad = {};
    }
#endif

    // Real timed GameLevels: ordinary menu solo, developer timed course, and a
    // human-versus-shipping-bot match. Only the keyboard/mouse host is claimed.
    for (int which = 0; which < 3; ++which)
    {
        const char* name = which == 0 ? "timed-menu-solo" : which == 1 ? "timed-developer-course" : "timed-multiplayer";
        game = push(settings(which == 1 ? "movement_course" : "crossfeed", which == 2 ? 2 : 1),
            which == 1 ? MatchStart::developer : MatchStart::menu);
        require(!game->level().practice(), "Timed actual GameLevel was mistaken for untimed practice");
        // Retain the actual authored opening/countdown. It supplies no taped
        // steps; collect from the first real simulation step, including 2P's
        // full opening before the delayed pause.
        std::vector<Moment> seen;
        app.mouse()->on_move({ 700, 360 }); app.mouse()->on_button_down(MouseButton::left);
        app.keyboard()->on_key_down(Key::d);
        bool paused = false;
        for (int step = 0; step < 2400 && game->level().state() != LevelState::zoom_out; ++step)
        {
            if (tape(*game).steps() == 60 && !paused)
            {
                pause();
                // D moves in play and is also Right on menus. Release it
                // while Pause owns input so its direction gate can rearm.
                app.keyboard()->on_key_up(Key::d); tick(0.0f);
                tap(Key::down); tap(Key::enter);
                require(stack.depth() == 3, "Timed Pause's second row applied a practice loadout");
                tap(Key::escape);
                require(stack.depth() == 3, "Timed Pause's second row did not open Restart confirmation");
                resume(*game); paused = true;
                app.keyboard()->on_key_down(Key::d);
            }
            const int before = tape(*game).steps(); tick();
            if (tape(*game).steps() > before) { seen.push_back(moment(game->level())); }
        }
        app.keyboard()->on_key_up(Key::d); app.mouse()->on_button_up(MouseButton::left); tick(0.0f);
        std::cout << "Timed control " << name << ": state=" << static_cast<int>(game->level().state()) <<
            " steps=" << tape(*game).steps() << " seen=" << seen.size() << " gaps=" << gaps(*game) <<
            " paused=" << paused << '\n';
        require(paused && game->level().state() == LevelState::zoom_out && tape(*game).playable() &&
            tape(*game).steps() == static_cast<int>(seen.size()) && gaps(*game) >= 2,
            "Timed GameLevel lost its shipping tape or pause gaps");
        const RoundTape recorded = tape(*game);
        // Invoke the production offer gate, then choose Watch Replay through
        // the actual End page. Results animation/record persistence is separate.
        (game->*member(EndMenuTag{}))(); require(stack.depth() == 3, "Actual End menu did not open"); tick(0.0f);
        tap(Key::down); tap(Key::enter);
        require(stack.depth() == 2 && game->level().state() == LevelState::start_countdown,
            "Actual End page did not offer/launch Watch Replay on row one");
        // Viewing one: every step but the last through step_replay, checked
        // bit for bit; the last through GameLevel::update's own replay path,
        // which finishes the viewing and must put the End menu back on top.
        for (int step = 0; step + 1 < recorded.steps(); ++step)
        {
            (game->*member(StepReplayTag{}))();
            require(moment(game->level()) == seen.at(static_cast<size_t>(step)),
                "Actual GameLevel replay diverged in public gameplay bits or exact paint-tile hash");
            ++replay_steps;
        }
        for (int frame = 0; frame < 4 && stack.depth() == 2; ++frame) { tick(); }
        ++replay_steps;
        require(stack.depth() == 3 && replay(*game) == nullptr && game->level().state() == LevelState::zoom_out &&
            moment(game->level()) == seen.back(), "A finished actual replay did not return to the End menu at time up");
        // Viewing two, chosen again from that End menu and run only by
        // GameLevel::update: it prepares, plays and returns by itself.
        const auto choose_watch_replay = [&](const char* viewing)
        {
            tick(0.0f); tap(Key::down); tap(Key::enter);
            require(stack.depth() == 2 && replay(*game) != nullptr && replay(*game)->step() == 0 &&
                game->level().state() == LevelState::start_countdown,
                std::string("The End menu did not offer/launch Watch Replay for viewing ") + viewing);
        };
        choose_watch_replay("two");
        int frames = 0;
        for (; frames < recorded.steps() + 600 && stack.depth() == 2; ++frames) { tick(); }
        require(stack.depth() == 3 && replay(*game) == nullptr && game->level().state() == LevelState::zoom_out &&
            moment(game->level()) == seen.back(),
            "A second actual viewing did not replay to the round's final moment and return to the End menu");
        replay_steps += recorded.steps();
        // Viewing three, left with a confirm press part-way: the End menu
        // comes back over the frame it was left on, and offers it once more.
        choose_watch_replay("three");
        int left_at = 0;
        for (int frame = 0; frame < recorded.steps() + 600 && stack.depth() == 2; ++frame)
        {
            tick();
            if (replay(*game) != nullptr && replay(*game)->step() >= recorded.steps() / 2)
            { left_at = replay(*game)->step(); break; }
        }
        require(left_at > 0 && left_at < recorded.steps() && stack.depth() == 2, "Viewing three never reached half way");
        tap(Key::enter);
        require(stack.depth() == 3 && replay(*game) == nullptr && game->level().state() != LevelState::zoom_out,
            "A confirm press part-way through the actual replay did not return to the End menu");
        choose_watch_replay("four");
        std::cout << "Actual Watch Replay loop " << name << ": viewing two returned after " << frames <<
            " frames; viewing three left at step " << left_at << " of " << recorded.steps() << '\n';
        require(game->level().state() == LevelState::start_countdown, "Actual replay did not rebuild for viewing four");
        note(name, *game, recorded.steps()); ++timed_cases;
        (game->*member(EndReplayTag{}))();
    }
    require(tape(*game).steps() > 0 && gaps(*game) > 0, "Transition control had no old tape/gaps to clear");
    game->*member(SettingsTag{}) = settings("movement_course");
    game->*member(StartTag{}) = MatchStart::menu;
    (game->*member(BuildTag{}))(); empty(*game); live(*game);
    for (int step = 0; step < 600; ++step) { tick(); ++practice_steps; }
    pause(); resume(*game); empty(*game); note("timed-to-practice-clears-old-tape", *game);

    // CR26-056: natural post-match CRT time-lapse completion, 0.35s skip gate
    // restoring the saved finished Level, DebugDirector guards, and subsequent
    // EndMenu Watch Replay launch. Keep practice-replay.csv/.json exact.
    {
        PlaySettings live_play = preferences_session.play_settings();
        live_play.reduce_effects = false;
        require(preferences_session.set_play_settings_and_save(live_play),
            "Could not enable non-reduced effects for post-match timelapse checks");
        const auto run_to_timelapse = [&]() -> GameLevel*
        {
            GameLevel* match = push(settings("crossfeed", 2), MatchStart::menu);
            for (int step = 0; step < 3600 && !(match->*member(PostMatchTimelapseTag{})); ++step)
            {
                tick();
            }
            require((match->*member(PostMatchTimelapseTag{})) &&
                (match->*member(PostMatchTimelapseDoneTag{})) &&
                (match->*member(PostMatchFinishedLevelTag{})) != nullptr &&
                replay(*match) != nullptr,
                "2P timed GameLevel did not enter post-match CRT time-lapse naturally");
            return match;
        };
        // 1) Natural completion -> overview -> Results -> End -> Watch Replay.
        {
            GameLevel* match = run_to_timelapse();
            for (int step = 0; step < 600 && (match->*member(PostMatchTimelapseTag{})); ++step)
            {
                tick();
            }
            require(!(match->*member(PostMatchTimelapseTag{})) &&
                (match->*member(PostMatchFinishedLevelTag{})) == nullptr &&
                match->level().state() == LevelState::overview,
                "Natural post-match timelapse did not finish into overview and drop saved level");
            for (int step = 0; step < 1200 && stack.depth() == 2; ++step) { tick(); }
            require(stack.depth() == 3, "Natural post-match timelapse overview did not open Results");
            const auto& rlook = presentation.results_menu();
            const int wait_ticks = static_cast<int>((rlook.team_fill_delay + rlook.team_fill_time +
                rlook.show_results_delay + 1.0f) / dt) + 4;
            for (int step = 0; step < wait_ticks; ++step) { tick(); }
            tap(Key::enter); tick(0.0f);
            tap(Key::down); tap(Key::enter);
            require(stack.depth() == 2 && replay(*match) != nullptr &&
                match->level().state() == LevelState::start_countdown,
                "EndMenu Watch Replay did not launch after natural post-match timelapse");
            (match->*member(EndReplayTag{}))();
        }
        // 2) Skip gate: ignored < 0.35s, restores saved finished Level >= 0.35s.
        {
            GameLevel* match = run_to_timelapse();
            const Moment saved_moment = moment(*(match->*member(PostMatchFinishedLevelTag{})));
            tap(Key::space);
            require((match->*member(PostMatchTimelapseTag{})) &&
                (match->*member(PostMatchTimelapseElapsedTag{})) < 0.35f,
                "Post-match timelapse skipped before its 0.35s guard");
            for (int step = 0; step < 60 && (match->*member(PostMatchTimelapseElapsedTag{})) < 0.36f; ++step)
            {
                tick();
            }
            require((match->*member(PostMatchTimelapseTag{})) &&
                (match->*member(PostMatchTimelapseElapsedTag{})) >= 0.35f,
                "Post-match timelapse did not stay active past 0.35s guard");
            tap(Key::enter);
            require(!(match->*member(PostMatchTimelapseTag{})) &&
                (match->*member(PostMatchFinishedLevelTag{})) == nullptr &&
                stack.depth() == 3 &&
                moment(match->level()) == saved_moment,
                "Skipping post-match timelapse after 0.35s did not restore saved finished Level and open Results");
            const auto& rlook = presentation.results_menu();
            const int wait_ticks = static_cast<int>((rlook.team_fill_delay + rlook.team_fill_time +
                rlook.show_results_delay + 1.0f) / dt) + 4;
            for (int step = 0; step < wait_ticks; ++step) { tick(); }
            tap(Key::enter); tick(0.0f);
            tap(Key::down); tap(Key::enter);
            require(stack.depth() == 2 && replay(*match) != nullptr &&
                match->level().state() == LevelState::start_countdown,
                "EndMenu Watch Replay did not launch after skipped post-match timelapse");
            (match->*member(EndReplayTag{}))();
        }
#if COLOURWARS_DEV_TOOLS
        // 3) DebugDirector guards: pause, record, and play suppress timelapse & reveal skip.
        {
            DebugDirector guard_director(&tuning, &presentation);
            struct RestoreDirector
            {
                StateContext& stack;
                GameData& data;
                DebugDirector* previous;
                ~RestoreDirector() { stack.clear(); data.set_debug(previous); }
            } restore_director{ stack, data, nullptr };
            data.set_debug(&guard_director);
            DebugDirectorImpl& guard = *guard_director.impl();
            guard.set_content_directories(output / "unused-source", output / "unused-content");
            guard.set_user_directory(output / "practice-replay-profile" / "debug");
            guard.set_script_directories({ output / "practice-replay-profile" / "debug" });
            guard.log().set_mirror_to_debugger(false);
            guard_director.attach(&app, &data);

            GameLevel* match = push(settings("crossfeed", 2), MatchStart::menu);
            live(*match);
            require(guard_director.allow_post_match_timelapse() && guard_director.allow_reveal_skip(),
                "Idle DebugDirector must allow post-match timelapse and reveal skip");
            require(guard.execute("pause 1").ok &&
                !guard_director.allow_post_match_timelapse() && guard_director.allow_reveal_skip(),
                "Paused DebugDirector must suppress post-match timelapse while allowing reveal skip");
            require(guard.execute("pause 0").ok &&
                guard_director.allow_post_match_timelapse() && guard_director.allow_reveal_skip(),
                "Unpaused DebugDirector must restore post-match timelapse and reveal skip");
            require(guard.execute("record guard_timelapse").ok,
                "Could not start recording for DebugDirector timelapse guard check");
            // Advance one tick so the armed recording rebuilds and attaches recorder_.
            tick();
            require(!guard_director.allow_post_match_timelapse() && guard_director.allow_reveal_skip(),
                "Recording DebugDirector must suppress post-match timelapse while allowing reveal skip");
            for (int step = 0; step < 3600 && match->level().state() != LevelState::overview; ++step)
            {
                tick();
            }
            require(match->level().state() == LevelState::overview &&
                !(match->*member(PostMatchTimelapseTag{})) &&
                !(match->*member(PostMatchTimelapseDoneTag{})),
                "Recording match unexpectedly launched post-match timelapse");
            std::ignore = guard.execute("record stop");
            stack.clear();
        }
#endif
        live_play.reduce_effects = true;
        std::ignore = preferences_session.set_play_settings_and_save(live_play);
        std::cout << "PASS post-match CRT timelapse: natural completion, 0.35s skip gate, saved-level restore, EndMenu Watch Replay"
#if COLOURWARS_DEV_TOOLS
            ", and DebugDirector pause/record guards"
#endif
            "\n";
    }
    require(csv.good(), "Cannot retain actual GameLevel replay cases");
    std::ofstream summary(output / "practice-replay-summary.json");
    summary << "{\"outcome\":\"passed\",\"scope\":\"actual-GameLevel-practice-replay\",\"practice_steps\":" << practice_steps <<
        ",\"state_updates\":" << updates << ",\"timed_cases\":" << timed_cases << ",\"reproduced_steps\":" << replay_steps <<
        ",\"practice_steps_retained\":0,\"practice_gaps_retained\":0,\"GPU_draws\":0,\"GPU_reads\":0,\"physical_pad_claim\":false,\"debug_recorder\":" <<
#if COLOURWARS_DEV_TOOLS
        "true"
#else
        "false"
#endif
        << "}\n";
    require(summary.good(), "Cannot retain actual GameLevel replay summary");
    std::cout << "PASS actual GameLevel practice replay: " << practice_steps << " practice steps retain zero inputs/gaps; " <<
        timed_cases << " timed controls offer Watch Replay and reproduce " << replay_steps << " steps; each returns to an End menu "
        "that offers it again, played through or left with a press. No raster or physical-pad claim.\n";
}
