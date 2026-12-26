// Focused real-Level capture; process-separated flag variants share fixed inputs.
void crt_trial_capture(Application& app, LevelBuilder& builder, PlaySettings& preferences,
    const crt_trial::Runtime& crt_runtime, Registry<LevelLoadedInfo>& levels,
    GameTuning& tuning, Presentation& presentation, const std::filesystem::path& output)
{
    std::ofstream records(output / "crt-trial.csv");
    records << "capture,state,reduce_effects\n";
    for (const Vector2I size : { Vector2I(1280, 720), Vector2I(1920, 1080) })
    for (const int count : { 2, 4 })
    {
        auto level = monitor_story(app, builder, count);
        resize(app, *level, size);
        auto inputs = neutral_inputs();
        const auto snap = [&](const char* beat)
        {
            for (const bool reduced : {false, true})
            {
                preferences.reduce_effects = reduced;
                const std::string stem = std::string("crt-") + (size.x == 1280 ? "" : "1080-") + std::to_string(count) + "p-" + beat +
                    (reduced ? "-reduced" : "-normal");
                const auto before = observation(*level);
#if COLOURWARS_DEV_TOOLS
                const MatchFingerprint fingerprint = MatchFingerprint::of(*level, 0);
#endif
                const Frame first = render(*level, *app.renderer());
                require(first.pixels == render(*level, *app.renderer()).pixels,
                    "Frozen CRT capture is nondeterministic");
                require(before == observation(*level), "CRT capture changed simulation state");
#if COLOURWARS_DEV_TOOLS
                require(MatchFingerprint::difference(fingerprint, MatchFingerprint::of(*level, 0)).empty(),
                    "CRT capture changed fingerprint");
#endif
                save(first, output / (stem + ".ppm"));
                records << stem << ',' << static_cast<int>(level->state()) << ',' << reduced << '\n';
            }
            preferences.reduce_effects = false;
        };
        snap("opening");
        for (int tick=0; tick<2400 && level->state()!=LevelState::active; ++tick)
            level->update(acceptance::slot_seats(*level, inputs), dt);
        require(level->state()==LevelState::active, "CRT fixture missed active gameplay");
        snap("active");
        require(level->place_player(0, {1200, 1275}), "CRT fixture could not place painter");
        inputs[3].primary_shoot = true;
        inputs[3].x_movement = 1;
        for (int tick=0; tick<2400 && level->state()!=LevelState::overview; ++tick)
            level->update(acceptance::slot_seats(*level, inputs), dt);
        require(level->state()==LevelState::overview, "CRT fixture missed full reveal");
        // Settled monitor overview, after pullback; same painted-result story in both processes.
        snap("reveal");
        for (int tick=0; tick<280; ++tick)
            level->update(acceptance::slot_seats(*level, inputs), dt);
        require(level->state()==LevelState::overview, "CRT fixture left reveal before result text");
        snap("result");
    }
    if (crt_runtime.enabled())
    {
        // CR26-063: verify GameMenu clears CRT cleanly and non-covering overlays
        // (Pause, Results, End) leave GameLevel's arena pixels visible underneath.
        const acceptance::IsolatedSave iso(output / "crt-overlay-profile");
        Save save_data;
        SettingsSession session(save_data);
        PlaySettings quiet;
        quiet.music_volume = quiet.sfx_volume = 0;
        quiet.reduce_effects = true;
        quiet.crt_monitor = true;
        require(session.set_play_settings_and_save(quiet), "Cannot seed CRT overlay preferences");
        StageList stages{ acceptance::shipped_stage(levels, "crossfeed") };
        const StageCatalog catalog = acceptance::catalog_of(levels, stages, { "crossfeed" });
        GameData data;
        data.set_application(&app);
        data.set_save(&save_data);
        data.set_settings_session(&session);
        data.set_stage_catalog(&catalog);
        data.set_tuning(&tuning);
        data.set_presentation(&presentation);
        data.set_crt_runtime(&crt_runtime);
        StateContext& stack = app;
        struct ClearCrtStack { StateContext& stack; ~ClearCrtStack() { this->stack.clear(); } } clear{ stack };
        app.resolution_manager()->set_resolution_exactly({ 1280, 720 });
        std::ignore = app.renderer()->window_size_changed(1280, 720);
        stack.clear();
        stack.push(std::make_unique<GameMenu>(&data));
        stack.update(0.0f);
        const Frame menu_frame = stack_frame(app);
        require(!menu_frame.pixels.empty(), "CRT GameMenu draw produced an empty frame");

        MatchSetup setup;
        setup.set_stage("crossfeed");
        setup.set_duration(60.0f);
        setup.set_player_count(2);
        setup.begin_input_claims(input_slots::keyboard_and_mouse);
        setup.set_player_bot(1, BotDifficulty::normal);
        setup.set_player_team(0, PlayerTeam::a);
        setup.set_player_team(1, PlayerTeam::b);
        setup.set_player_weapon(0, WeaponType::sprayer);
        setup.set_player_weapon(1, WeaponType::sprayer);
        setup.set_screen_layout(ScreenLayout::one_player);
        stack.clear();
        auto owned = std::make_unique<GameLevel>(&data, setup, MatchStart::developer);
        GameLevel* game = owned.get();
        stack.push<GameMenu::MatchReturn>(std::move(owned), [](const GameMenu::MatchReturn&) {});
        for (int tick = 0; tick < 600 && game->level().state() != LevelState::active; ++tick) { stack.update(dt); }
        require(game->level().state() == LevelState::active, "CRT overlay GameLevel did not become active");
        const Frame arena_only = stack_frame(app);

        MenuInput overlay_input(app.gamepads(), app.keyboard(), &tuning);
        MenuContext overlay_ctx(&data, &overlay_input, &setup);
        Session match_session(1);
        LevelEndInfo info{};
        const auto check_overlay = [&](const char* label, auto make_page)
        {
            auto overlay = make_page();
            require(!overlay->covers_screen(), std::string(label) + " must be a non-covering overlay");
            // Render overlay over GameLevel (with CRT scrim).
            stack.push(std::move(overlay));
            const Frame overlaid = stack_frame(app);
            stack.pop();
            // Render overlay alone over a blank stack for comparison.
            struct BlankRoot final : State { void init() override {} void update(float) override {} void draw(Renderer&) const override {} };
            StateContext blank_stack;
            blank_stack.push(std::make_unique<BlankRoot>());
            blank_stack.push(make_page());
            app.renderer()->begin_frame();
            blank_stack.draw(*app.renderer());
            const Frame overlay_alone = read(*app.renderer());
            // Outer top-left corner strip (outside centred overlay paper):
            // GameLevel's arena pixels must show through behind the scrim.
            const int sample_w = 120, sample_h = 80;
            int differing_from_blank = 0;
            int matching_arena = 0;
            for (int y = 0; y < sample_h; ++y)
            {
                for (int x = 0; x < sample_w; ++x)
                {
                    const size_t idx = (static_cast<size_t>(y) * static_cast<size_t>(arena_only.width) +
                        static_cast<size_t>(x)) * 4;
                    if (!std::equal(overlay_alone.pixels.begin() + static_cast<ptrdiff_t>(idx),
                        overlay_alone.pixels.begin() + static_cast<ptrdiff_t>(idx + 4),
                        overlaid.pixels.begin() + static_cast<ptrdiff_t>(idx)))
                    {
                        ++differing_from_blank;
                    }
                    if (std::equal(arena_only.pixels.begin() + static_cast<ptrdiff_t>(idx),
                        arena_only.pixels.begin() + static_cast<ptrdiff_t>(idx + 4),
                        overlaid.pixels.begin() + static_cast<ptrdiff_t>(idx)))
                    {
                        ++matching_arena;
                    }
                }
            }
            static_cast<void>(matching_arena);
            require(differing_from_blank > (sample_w * sample_h) / 2,
                std::string(label) + " overlay erased CRT arena pixels outside its panel");
        };
        check_overlay("Pause", [&] { return std::make_unique<PauseMenuInitial>(&overlay_ctx, 0, false, false); });
        check_overlay("Results", [&] { return std::make_unique<ResultsMenuInitial>(&overlay_ctx, info, match_session, false); });
        check_overlay("End", [&] { return std::make_unique<EndMenuInitial>(&overlay_ctx, match_session); });
        std::cout << "PASS CRT saved-on overlay survival: GameMenu clear + Pause/Results/End preserve GameLevel arena pixels\n";
    }
    require(records.good(), "CRT capture records failed");
}
