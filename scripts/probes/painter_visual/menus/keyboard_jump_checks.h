// Included inside painter_visual.cpp's private namespace, after the settings
// fixtures. This is deliberately a small native UI/save slice. The CPU case
// owns exhaustive key-domain, gesture and font-validation coverage.
void keyboard_jump_matrix(Application& app, Registry<LevelLoadedInfo>& levels,
    const Canvas& canvas, GameTuning& tuning, Presentation& presentation,
    const std::filesystem::path& content, const std::filesystem::path& output)
{
    const acceptance::IsolatedSave isolated(output / "keyboard-jump-profile");
    const auto save_path = acceptance::save_path_in(output / "keyboard-jump-profile");
    acceptance::ReplacementLock blocked_path(save_path);
    Save preferences; SettingsSession preferences_session(preferences);
    PlaySettings quiet;
    quiet.music_volume = quiet.sfx_volume = 0;
    require(preferences_session.set_play_settings_and_save(quiet), "Cannot seed the private Jump play preferences");
    require(preferences.set_display_settings_and_save(ScreenResolution::s_1920_1080,
        false, TeamColourPair::blue_yellow), "Cannot seed the private Jump display preferences");
    StageList stages{ acceptance::shipped_stage(levels, "movement_course") };
    GameData data;
    data.set_application(&app); data.set_save(&preferences); data.set_settings_session(&preferences_session); data.set_tuning(&tuning);
    data.set_presentation(&presentation); const StageCatalog stage_catalog = acceptance::catalog_of(levels, stages, { "movement_course" }); data.set_stage_catalog(&stage_catalog);
    DebugDirector director(&tuning, &presentation);
    data.set_debug(&director);
#if COLOURWARS_DEV_TOOLS
    director.impl()->set_content_directories(content, content);
    director.impl()->set_user_directory(output / "keyboard-jump-profile" / "debug");
#else
    static_cast<void>(content);
#endif
    director.attach(&app, &data);
    MenuInput input(app.gamepads(), app.keyboard(), &tuning);
    MatchSetup settings;
    MenuContext context(&data, &input, &settings);
    StateContext& stack = app;
    const Presentation original = presentation;
    struct RestoreKeyboardJump
    {
        StateContext& stack;
        Presentation& presentation;
        const Presentation& original;
        acceptance::ReplacementLock& blocked;
        ~RestoreKeyboardJump()
        {
            this->stack.clear(); this->presentation = this->original;
            this->blocked.release();
        }
    } restore{ stack, presentation, original, blocked_path };
    const auto bytes = [&]
    {
        std::ifstream file(save_path, std::ios::binary);
        require(file.good(), "Keyboard Jump private save disappeared");
        return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    };
    size_t updates = 0, copies = 0, reloads = 0, opening_captures = 0;
    const auto tick = [&](float elapsed = 0.0f)
    {
        app.keyboard()->poll(); app.mouse()->poll(); stack.update(elapsed); ++updates;
    };
    const auto tap = [&](Key key)
    {
        app.keyboard()->on_key_down(key); tick(); app.keyboard()->on_key_up(key); tick();
    };
    const auto move = [&](Key direction, int count)
        { for (int index = 0; index < count; ++index) { tap(direction); } };
    const auto neutral = [&]
    {
        app.keyboard()->set_focused(true); app.mouse()->set_focused(true);
        for (unsigned int key = 1; key < static_cast<unsigned int>(Key::count); ++key)
            { app.keyboard()->on_key_up(static_cast<Key>(key)); }
        app.keyboard()->poll(); app.keyboard()->poll(); app.mouse()->poll(); app.mouse()->poll();
        input.reset_actions();
    };
    const auto size_to = [&](Vector2I size)
    {
        app.resolution_manager()->set_resolution_exactly(size);
        std::ignore = app.renderer()->window_size_changed(size.x, size.y);
    };
    const auto open_controls = [&]
    {
        stack.clear(); stack.notify_activation(true); neutral();
        stack.push(std::make_unique<CanvasProbeRoot>(app, canvas));
        stack.push(std::make_unique<ControlsSettingsMenu>(&context)); tick();
        require(stack.depth() == 2, "Jump fixture did not open actual Controls");
    };
    const auto child = [&]
    {
        tap(Key::enter); tick();
        require(stack.depth() == 3, "Actual Controls Keyboard Jump entry did not push its child");
    };
    const auto substitute = [](std::wstring text, const wchar_t* token, std::wstring_view label)
    {
        const size_t at = text.find(token);
        require(at != std::wstring::npos, "Independent Jump copy fixture lost its token");
        text.replace(at, std::wstring_view(token).size(), label); return text;
    };
    // The page's rows show each pending control, so its help is the static
    // authored block plus the developer-bind warning.
    const auto help_copy = [&](const KeyboardKeysMenuText& copy, Key, Key, bool warning = false)
    {
        std::wstring result = copy.help;
        if (warning) { result += L'\n' + copy.debug_collision; }
        return result;
    };
    // Independent literal labels for the controls driven below.
    const auto label_of = [](const DesktopControl& control) -> std::wstring
    {
        if (control.button == MouseButton::left) { return L"Left click"; }
        if (control.button == MouseButton::right) { return L"Right click"; }
        if (control.button == MouseButton::middle) { return L"Middle click"; }
        require(control.button == MouseButton::none, "Keyboard Keys fixture met an undeclared mouse button");
        if (control.key == Key::none) { return L"None"; }
        if (control.key == Key::space) { return L"Space"; }
        require(control.key >= Key::a && control.key <= Key::z, "Keyboard Keys fixture met an undeclared key");
        return std::wstring(1, static_cast<wchar_t>(L'A' + (static_cast<int>(control.key) - static_cast<int>(Key::a))));
    };
    const auto camera = [&]
    {
        return Camera::frame(RectangleF(Vector2F::zero, menu_consts::design_resolution),
            app.viewport_manager()->fullscreen_viewport());
    };
    const auto project = [&](const RectangleF& bounds)
        { return pixel_bounds(camera().calculate_view_rectangle(bounds)); };
    std::ofstream records(output / "keyboard-jump.csv");
    records << "case,width,height,current,pending,stack_depth,copy_matches,frozen_rng,updates\n";
    // Independently rebuild the actual help and status in the captured font,
    // measuring both dimensions. Comparisons cover every glyph, not just a
    // whole-frame difference when a key changes.
    const auto copy_check = [&](const char* name, const Presentation& snapshot, const std::wstring& help,
        const std::wstring& status, bool warning, Key current, Key pending, bool write = true,
        const InputBindings& rows = InputBindings{}, int focus_row = 2)
    {
        const auto& look = snapshot.controls_settings(); const auto& style = snapshot.menu();
        const auto& art = look.art;
        UiText help_text("independent-jump-help", help, look.help_font, look.controls_position,
            app.render_resources(), art.ink);
        const RectangleF help_raw = help_text.bounds();
        help_text.set_scale(std::min({ 1.0f, look.controls_size.x / help_raw.width,
            look.controls_size.y / help_raw.height }));
        const RectangleF panel((Vector2F(menu_consts::design_resolution.x, style.footer_y) -
            look.box_size) / 2.0f, look.box_size);
        UiText status_text("independent-jump-status", status, look.help_font, look.status_position,
            app.render_resources(), warning ? snapshot.main_menu().options_warning_colour : art.focus_ink);
        const RectangleF status_raw = status_text.bounds();
        status_text.set_scale(std::min({ 1.0f,
            (panel.right() - art.shadow_offset - art.focus_padding.x - look.status_position.x) / status_raw.width,
            (style.footer_y - look.status_position.y) / status_raw.height }));
        const bool action_copy = std::string_view(name) == "entry" || std::string_view(name) == "held-entry" ||
            std::string_view(name) == "moved-values";
        std::vector<std::unique_ptr<UiWidget>> actions;
        require(art.disabled_ink.a == 1.0f && art.disabled_ink != art.paper,
            "Controls disabled_ink must be opaque and distinct from paper");
        FocusGroup focus;
        focus.set_style({ art.focus_ink, art.ink, art.disabled_ink });
        if (action_copy)
        {
            const auto& text = snapshot.menu_text();
            MenuStyle row_style = style; row_style.item_font = look.item_font;
            const Vector2F value_limit(look.controls_position.x - art.focus_padding.x * 2.0f - art.shadow_offset -
                (look.layout.position.x + look.layout.spacing.x), look.layout.spacing.y - art.focus_padding.y * 2.0f);
            // Seven capture rows (label and pending value), then Reset, Apply, Back.
            for (size_t row = 0; row < keyboard_action_count; ++row)
            {
                const Vector2F position = look.layout.position + Vector2F(0.0f, static_cast<float>(row) * look.layout.spacing.y);
                auto option = std::make_unique<OptionRow>("independent-keyboard-row", text.keyboard_jump.row(row), position,
                    position + Vector2F(look.layout.spacing.x, 0.0f), row_style, art.ink, app.render_resources(),
                    [](Direction) {}, &art, value_limit);
                option->set_value(label_of(keyboard_control(rows, static_cast<KeyboardAction>(row))));
                actions.push_back(std::move(option));
            }
            const std::array<std::wstring, 3> labels{ text.keyboard_jump.reset,
                text.item(MenuItem::apply), text.item(MenuItem::back) };
            for (size_t row = 0; row < labels.size(); ++row)
            {
                const Vector2F position = look.layout.position + Vector2F(0.0f,
                    static_cast<float>(row + keyboard_action_count) * look.layout.spacing.y);
                auto label = std::make_unique<UiText>("independent-jump-action", labels[row], look.item_font,
                    position, app.render_resources(), art.ink);
                const RectangleF raw = label->bounds();
                label->set_scale(std::min({ 1.0f,
                    (look.controls_position.x - art.focus_padding.x * 2.0f - art.shadow_offset - position.x) / raw.width,
                    (look.layout.spacing.y - art.focus_padding.y * 2.0f) / raw.height }));
                actions.push_back(std::move(label));
            }
            for (const auto& action : actions)
            {
                focus.add(action.get());
                if (std::string_view(name) == "held-entry") { focus.set_enabled(action.get(), false); }
            }
            require(focus.set_focused(0, actions.at(static_cast<size_t>(focus_row)).get()),
                "Independent Keyboard Keys rebuild could not focus its row");
        }
        require(RectangleF(look.controls_position, look.controls_size).contains(help_text.bounds()) &&
            panel.contains(status_text.bounds()), "Keyboard Jump fitted help/status escaped its paper");
        const Frame actual = stack_frame(app);
        std::srand(6353); const int next_random = std::rand(); std::srand(6353);
        require(actual.pixels == stack_frame(app).pixels && std::rand() == next_random,
            "Frozen Keyboard Jump draw changed pixels or consumed randomness");
        Renderer& renderer = *app.renderer(); renderer.begin_frame(); renderer.set_view_count(1);
        DrawList list = renderer.view(0); list.set_viewport(app.viewport_manager()->fullscreen_viewport());
        list.set_camera(camera()); list.set_filter(TextureFilter::point);
        Canvas paper(app.render_resources(), art.paper); paper.draw(list, camera().visible_rectangle(
            app.viewport_manager()->fullscreen_viewport()));
        const MenuPaperArtwork artwork(panel, app.render_resources(), &style, &art, &focus);
        // Taller status lines reach the paper's lower inset shading. Retain
        // that actual background for every state, even without action copy.
        artwork.draw(list);
        list.set_filter(TextureFilter::linear); help_text.draw(list); status_text.draw(list);
        for (const auto& action : actions) { action->draw(list); }
        const Frame expected = read(renderer);
        const std::string stem = std::string("keyboard-jump-") + name + '-' +
            std::to_string(actual.width) + 'x' + std::to_string(actual.height);
        for (const auto& entry : { std::pair{ &help_text, "help" }, std::pair{ &status_text, "status" } })
        {
            const RectangleI crop = project(entry.first->bounds());
            const Frame observed = foreground_crop(actual, crop, 0);
            const Frame wanted = foreground_crop(expected, crop, 0);
            if (observed.pixels != wanted.pixels)
            {
                save(observed, output / (stem + '-' + entry.second + "-failure-actual.ppm"));
                save(wanted, output / (stem + '-' + entry.second + "-failure-expected.ppm"));
                throw std::runtime_error("Actual Keyboard Jump help/status differs from independently fitted linear copy");
            }
            if (write) { save(observed, output / (stem + '-' + entry.second + ".ppm")); }
        }
        for (size_t row = 0; row < actions.size(); ++row)
        {
            const RectangleI crop = project(actions[row]->bounds());
            const Frame observed = foreground_crop(actual, crop, 0);
            const Frame wanted = foreground_crop(expected, crop, 0);
            if (observed.pixels != wanted.pixels)
            {
                save(observed, output / (stem + "-action-failure-actual.ppm"));
                save(wanted, output / (stem + "-action-failure-expected.ppm"));
                throw std::runtime_error("Actual Keyboard Keys row/value/fitting/disabled ink differs from independent copy");
            }
        }
        if (action_copy)
        {
            RectangleF crop(look.layout.position, Vector2F(look.controls_position.x - look.layout.position.x,
                look.layout.spacing.y * 10.0f)); crop.inflate(art.focus_padding + Vector2F(art.shadow_offset));
            save(foreground_crop(actual, project(crop)), output / (stem + "-actions.ppm"));
        }
        if (write && (std::string_view(name) == "entry" ||
            std::string_view(name) == "applied-j" || std::string_view(name) == "parent-refreshed-j"))
        { save(actual, output / (stem + "-context.ppm")); }
        ++copies;
        records << name << ',' << actual.width << ',' << actual.height << ',' << input_key_name(current) << ',' <<
            input_key_name(pending) << ',' << stack.depth() << ",true,true," << updates << '\n';
    };
    const auto reload = [&](Key key, int music)
    {
        Save reloaded; SettingsSession reloaded_session(reloaded); reloaded_session.load_save_file(); ++reloads;
        require(reloaded_session.input_bindings().keyboard_jump == key && reloaded_session.play_settings().music_volume == music &&
            reloaded.resolution() == ScreenResolution::s_1920_1080 &&
            reloaded.team_palette() == TeamColourPair::blue_yellow,
            "Jump Apply/retry lost its key, unrelated preferences or private-save reload");
    };
    const auto& copy = original.menu_text().keyboard_jump;
    for (const Vector2I size : { Vector2I(1280, 720), Vector2I(1920, 1080) })
    {
        require(preferences_session.set_input_bindings_and_save(InputBindings{}), "Cannot reset private Jump key");
        require(preferences_session.set_play_settings_and_save(quiet), "Cannot reset private Jump volumes");
        size_to(size); open_controls();
        // Parent audio is pending when its independent child is entered.
        move(Key::down, 4); tap(Key::right); move(Key::up, 3); child();
        move(Key::down, 2); // Move left, Move right, then Jump.
        const std::string unapplied = bytes();
        copy_check("entry", original, help_copy(copy, Key::space, Key::space), copy.pending_status,
            false, Key::space, Key::space);
        // J held on entry and the Enter opener must both return to neutral.
        app.keyboard()->on_key_down(Key::j); tick(); tap(Key::enter);
        copy_check("held-entry", original, help_copy(copy, Key::space, Key::space), copy.capture_wait_neutral,
            false, Key::space, Key::space);
        app.keyboard()->on_key_up(Key::j); tick(); tick();
        copy_check("ready", original, help_copy(copy, Key::space, Key::space), copy.capture_ready,
            false, Key::space, Key::space);
        app.keyboard()->on_key_down(Key::j); tick();
        copy_check("holding-j", original, help_copy(copy, Key::space, Key::space),
            substitute(copy.capture_release, L"{key}", L"J"), false, Key::space, Key::space);
        // Re-reading this input frame cannot complete a second gesture.
        stack.update(0.0f); ++updates;
        require(preferences_session.input_bindings().keyboard_jump == Key::space && bytes() == unapplied,
            "Held/repeated-frame capture activated or saved Jump");
        app.keyboard()->on_key_up(Key::j); tick(); tick();
        copy_check("pending-j", original, help_copy(copy, Key::space, Key::j), copy.pending_status,
            false, Key::space, Key::j);
        move(Key::down, 7); tap(Key::enter); tick();
        require(stack.depth() == 2 && bytes() == unapplied &&
            preferences_session.input_bindings().keyboard_jump == Key::space,
            "Keyboard Jump Back saved its pending key or closed its parent");
        child(); // Controls retained its Keyboard Keys focus and pending audio.
        move(Key::down, 2); tap(Key::enter); tick();
        app.keyboard()->on_key_down(Key::j); app.keyboard()->on_key_down(Key::k); tick();
        copy_check("chord", original, help_copy(copy, Key::space, Key::space), copy.capture_rejected,
            true, Key::space, Key::space);
        app.keyboard()->on_key_up(Key::j); app.keyboard()->on_key_up(Key::k); tick();
        tap(Key::a);
        copy_check("conflict-a", original, help_copy(copy, Key::space, Key::space), copy.capture_conflict,
            true, Key::space, Key::space);
        tick();
        app.keyboard()->on_key_down(Key::j); tick(); app.keyboard()->on_key_down(Key::k); tick();
        app.keyboard()->on_key_up(Key::j); tick(); app.keyboard()->on_key_up(Key::k); tick();
        copy_check("overlap", original, help_copy(copy, Key::space, Key::space), copy.capture_rejected,
            true, Key::space, Key::space);
        tick(); tap(Key::digit_1);
        copy_check("unsupported", original, help_copy(copy, Key::space, Key::space), copy.capture_rejected,
            true, Key::space, Key::space);
        tap(Key::down); tick();
        copy_check("navigation-owned", original, help_copy(copy, Key::space, Key::space), copy.capture_rejected,
            true, Key::space, Key::space, false);
        tap(Key::escape); tick();
        require(stack.depth() == 3 && bytes() == unapplied, "Escape capture cancel escaped/saved the child");
        copy_check("cancel", original, help_copy(copy, Key::space, Key::space), copy.capture_cancelled,
            false, Key::space, Key::space);
        tap(Key::enter); tick(); app.keyboard()->on_key_down(Key::j); tick();
        app.keyboard()->set_focused(false); stack.notify_activation(false); tick();
        app.keyboard()->set_focused(true); stack.notify_activation(true); tick(); tick();
        copy_check("focus-cancel", original, help_copy(copy, Key::space, Key::space), copy.capture_cancelled,
            true, Key::space, Key::space);
        tap(Key::j); tick();
        require(bytes() == unapplied && preferences_session.input_bindings().keyboard_jump == Key::space,
            "A new focus-safe capture gesture activated before Apply");
        // Reset is pending; it does not change the active key or disk.
        move(Key::down, 5); tap(Key::enter);
        copy_check("reset-pending", original, help_copy(copy, Key::space, Key::space), copy.pending_status,
            false, Key::space, Key::space);
        move(Key::up, 5); tap(Key::enter); tick(); tap(Key::j); tick();
        move(Key::down, 6); tap(Key::enter); tick();
        require(preferences_session.input_bindings().keyboard_jump == Key::j &&
            preferences_session.play_settings().music_volume == 0, "Child Apply changed pending parent audio");
        reload(Key::j, 0);
        copy_check("applied-j", original, help_copy(copy, Key::j, Key::j), copy.saved_status,
            false, Key::j, Key::j);
#if COLOURWARS_DEV_TOOLS
        require(director.impl()->execute("bind j \"overlay collision\"").ok &&
            director.keyboard_key_collision(Key::j), "Cannot seed a private bare J developer-bind collision");
        tick();
        copy_check("debug-bind-warning-j", original, help_copy(copy, Key::j, Key::j, true), copy.saved_status,
            false, Key::j, Key::j);
        require(director.impl()->execute("unbind j").ok && !director.keyboard_key_collision(Key::j),
            "Removing a bare developer bind left the visible Jump collision active");
        tick();
#endif
        // A live template replacement cannot rebase this existing child.
        const_cast<MenuText&>(presentation.menu_text()).keyboard_jump.help = L"Replacement help for a later page.";
        tick();
        copy_check("retained-child-copy", original, help_copy(copy, Key::j, Key::j), copy.saved_status,
            false, Key::j, Key::j, false);
        presentation = original;
        tap(Key::down); tap(Key::enter); tick();
        std::wstring parent_help = substitute(original.menu_text().help.controls, L"{jump}", L"J");
        for (const auto& [token, words] : { std::pair{ L"{left}", L"A" }, std::pair{ L"{right}", L"D" },
            std::pair{ L"{drop}", L"S" }, std::pair{ L"{shoot}", L"Left click" }, std::pair{ L"{pause}", L"Esc" },
            std::pair{ L"{pad_shoot}", L"RT" }, std::pair{ L"{pad_jump}", L"A / LT" }, std::pair{ L"{pad_pause}", L"Start" },
            std::pair{ L"{sub}", L"Right click" }, std::pair{ L"{pad_sub}", L"RB" } })
        { parent_help = substitute(parent_help, token, words); }
        copy_check("parent-refreshed-j", original, parent_help, original.menu_text().status.controls_pending,
            false, Key::j, Key::j);
        move(Key::down, 8); tap(Key::enter); tick();
        require(preferences_session.play_settings().music_volume == 10 && preferences_session.input_bindings().keyboard_jump == Key::j,
            "Parent Apply lost its pending audio or independently applied Jump key");
        reload(Key::j, 10);
        move(Key::up, 8); child();
        // A refused write leaves the effective choice active and the old JSON
        // intact. The same real Apply widget retries after the refusal clears.
        move(Key::down, 2); tap(Key::enter); tick(); tap(Key::k); tick(); move(Key::down, 6);
        const std::string before_failure = bytes();
        require(blocked_path.hold(), "Cannot lock the private Jump save");
        tap(Key::enter); tick();
        require(preferences_session.input_bindings().keyboard_jump == Key::k && bytes() == before_failure,
            "Failed Jump write lost the active choice or replaced the old JSON");
        reload(Key::j, 10);
        copy_check("save-failed-k", original, help_copy(copy, Key::k, Key::k),
            original.menu_text().status.active_save_failed, true, Key::k, Key::k);
        require(blocked_path.release(), "Cannot release the private Jump save lock");
        tap(Key::enter); tick(); reload(Key::k, 10);
        // Reset then Back discards its Space proposal while K stays effective.
        tap(Key::up); tap(Key::enter);
        copy_check("reset-active-k", original, help_copy(copy, Key::k, Key::space), copy.pending_status,
            false, Key::k, Key::space);
        move(Key::down, 2); tap(Key::enter); tick(); child();
        copy_check("reopened-k", original, help_copy(copy, Key::k, Key::k), copy.pending_status,
            false, Key::k, Key::k);
        // Capturing Space consumes its release. It cannot confirm Apply; a
        // separate fresh Space gesture still has the fixed menu Proceed role.
        move(Key::down, 2); tap(Key::enter); tick(); tap(Key::space); tick();
        const std::string before_space_apply = bytes();
        move(Key::down, 6); tick(); tick();
        require(preferences_session.input_bindings().keyboard_jump == Key::k && bytes() == before_space_apply,
            "Space capture leaked its release into Apply");
        copy_check("space-awaits-confirm", original, help_copy(copy, Key::k, Key::space), copy.pending_status,
            false, Key::k, Key::space);
        tap(Key::space); tick(); reload(Key::space, 10);
        copy_check("space-fresh-confirm", original, help_copy(copy, Key::space, Key::space), copy.saved_status,
            false, Key::space, Key::space);
        // The other actions: Move left to J, Shoot to a middle click (Sub
        // holds the right), extra Pause to P, then Jump onto the A that Move
        // left freed.
        move(Key::up, 8); tap(Key::enter); tick(); tap(Key::j); tick();
        move(Key::down, 4); tap(Key::enter); tick();
        app.mouse()->on_button_down(MouseButton::middle); tick(); app.mouse()->on_button_up(MouseButton::middle); tick(); tick();
        move(Key::down, 1); tap(Key::enter); tick(); tap(Key::p); tick();
        move(Key::up, 3); tap(Key::enter); tick(); tap(Key::a); tick();
        InputBindings moved; moved.keyboard_move_left = Key::j; moved.keyboard_jump = Key::a;
        moved.keyboard_shoot = { Key::none, MouseButton::middle }; moved.keyboard_pause = Key::p;
        require(preferences_session.input_bindings().keyboard_jump == Key::space && preferences_session.input_bindings().keyboard_move_left == Key::a,
            "Pending Keyboard Keys captures activated before Apply");
        copy_check("moved-values", original, help_copy(copy, Key::space, Key::a), copy.pending_status,
            false, Key::space, Key::a, true, moved, 2);
        move(Key::down, 6); tap(Key::enter); tick();
        {
            Save reloaded; SettingsSession reloaded_session(reloaded); reloaded_session.load_save_file(); ++reloads;
            require(same_keyboard(reloaded_session.input_bindings(), moved) && same_keyboard(preferences_session.input_bindings(), moved) &&
                reloaded_session.input_bindings().pads == InputBindings{}.pads && reloaded_session.play_settings().music_volume == 10,
                "Keyboard Keys Apply lost a moved action, pad profiles or unrelated preferences");
        }
        // Reset all keys, then Apply, restores the shipped keys.
        move(Key::up, 1); tap(Key::enter); move(Key::down, 1); tap(Key::enter); tick(); reload(Key::space, 10);
        {
            Save reloaded; SettingsSession reloaded_session(reloaded); reloaded_session.load_save_file();
            require(same_keyboard(reloaded_session.input_bindings(), InputBindings{}), "Reset all keys did not restore every default");
        }
        stack.clear();
    }

    // Actual GameLevel -> Pause -> Options -> Controls -> Jump, during the
    // initial countdown. The covered Level never receives a simulation tick.
    // GameLevel::draw must refresh the key even at the same resolution.
    require(preferences_session.set_play_settings_and_save(quiet), "Cannot quiet the private paused reminder match");
    for (const Vector2I size : { Vector2I(1280, 720), Vector2I(1920, 1080) })
    {
        require(preferences_session.set_input_bindings_and_save(InputBindings{}), "Cannot seed paused Jump reminder");
        size_to(size); stack.clear(); stack.notify_activation(true); neutral();
        settings.set_stage("movement_course"); settings.set_duration(60.0f); settings.set_player_count(1);
        settings.begin_input_claims(input_slots::keyboard_and_mouse); settings.set_screen_layout(ScreenLayout::one_player);
        settings.set_player_team(0, PlayerTeam::a); settings.set_player_weapon(0, WeaponType::sprayer);
        stack.push(std::make_unique<ResumeProbeRoot>());
        auto owned = std::make_unique<GameLevel>(&data, settings); GameLevel* game = owned.get();
        stack.push<GameMenu::MatchReturn>(std::move(owned), [](const GameMenu::MatchReturn&)
            { throw std::runtime_error("Paused Jump reminder unexpectedly ended its match"); });
        require(game->level().state() == LevelState::start_countdown,
            "Keyboard-only actual match did not begin its countdown reminder");
        const auto draw_game = [&]
        {
            app.renderer()->begin_frame(); game->draw(*app.renderer()); return read(*app.renderer());
        };
        const Frame before = draw_game();
        const std::wstring space_reminder = L"A / D  Move    |    S  Drop through\nSpace  Jump    |    Left click  Shoot    |    Right click  Sub\nMouse  Aim    |    Esc  Pause";
        const std::wstring j_reminder = L"A / D  Move    |    S  Drop through\nJ  Jump    |    Left click  Shoot    |    Right click  Sub\nMouse  Aim    |    Esc  Pause";
        require(game->level().keyboard_controls_text() == space_reminder,
            "Built opening reminder did not show the effective default Jump key");
        tap(Key::escape); tick(); require(stack.depth() == 3, "Countdown Escape did not open actual Pause");
        move(Key::down, 2); tap(Key::enter); tick();
        require(stack.depth() == 4, "Paused Jump route did not open actual Options");
        move(Key::down, 4); tap(Key::enter); tick();
        require(stack.depth() == 5, "Paused Jump route did not open actual Controls");
        tap(Key::down); tap(Key::enter); tick();
        require(stack.depth() == 6, "Paused Controls did not open Keyboard Keys");
        const auto frozen = resume_observation(game->level());
#if COLOURWARS_DEV_TOOLS
        const auto fingerprint = MatchFingerprint::of(game->level(), 0);
#endif
        move(Key::down, 2); tap(Key::enter); tick(); tap(Key::j); tick(); move(Key::down, 6); tap(Key::enter); tick();
        // New live reminder geometry must not replace the built text snapshot.
        auto& live = const_cast<MatchPresentation&>(presentation.match());
        live.controls_padding *= 2.0f; live.controls_gap *= 2.0f;
        const Frame changed = draw_game();
        require(game->level().keyboard_controls_text() == j_reminder &&
            game->level().state() == LevelState::start_countdown && game->resume_remaining() == 0.0f &&
            frozen == resume_observation(game->level()),
            "Paused reminder missed the new key or changed public simulation/count-in state");
        const RectangleF bounds = game->level().keyboard_controls_text_bounds();
        const RectangleF card = game->level().keyboard_controls_card_bounds();
        require(bounds.width > 0.0f && bounds.height > 0.0f && card.contains(bounds),
            "Paused refreshed reminder lost fitted text/shadow inside its card");
        const RectangleI pixels = pixel_bounds(card);
        require(foreground_crop(before, pixels, 0).pixels != foreground_crop(changed, pixels, 0).pixels,
            "Paused reminder key change produced no native ink delta");
        std::srand(6373); const int next_random = std::rand(); std::srand(6373);
        require(changed.pixels == draw_game().pixels && std::rand() == next_random,
            "Paused reminder draw changed frozen pixels or consumed randomness");
        const std::string stem = "keyboard-jump-paused-opening-" + std::to_string(size.x) + 'x' + std::to_string(size.y);
        save(foreground_crop(changed, pixels), output / (stem + ".ppm"));
        // Reverse only the key, still without Level::update; captured layout
        // restores the exact old reminder despite the live geometry edit.
        require(preferences_session.set_input_bindings_and_save(InputBindings{}), "Cannot reverse paused Jump key");
        const Frame reversed = draw_game();
        const RectangleI restored = pixel_bounds(game->level().keyboard_controls_card_bounds());
        require(foreground_crop(before, restored, 0).pixels == foreground_crop(reversed, restored, 0).pixels &&
            frozen == resume_observation(game->level()),
            "Paused key reversal adopted unrelated live geometry or advanced simulation");
#if COLOURWARS_DEV_TOOLS
        require(MatchFingerprint::difference(fingerprint, MatchFingerprint::of(game->level(), 0)).empty(),
            "Paused Jump UI/refresh changed replay fingerprint");
#endif
        records << "paused-opening," << size.x << ',' << size.y << ",j,j," << stack.depth() <<
            ",true,true," << updates << '\n'; ++opening_captures;
        stack.clear(); presentation = original;
    }
    constexpr size_t expected_copies = COLOURWARS_DEV_TOOLS ? 46 : 44;
    require(copies == expected_copies && reloads == 14 && opening_captures == 2 && records.good(),
        "Keyboard Jump native evidence did not complete its bounded copy/reload/opening cases");
    // CR26-065: live Keyboard::on_key_label() / on_key_labels_invalidated() refresh.
    {
        struct ClearKeyLabels
        {
            Keyboard* kb;
            ~ClearKeyLabels() { kb->on_key_labels_invalidated(); kb->poll(); }
        } clear_labels{ app.keyboard() };
        open_controls();
        tap(Key::down);
        child();
        const Frame before_label = stack_frame(app);
        app.keyboard()->on_key_label(Key::a, "q");
        app.keyboard()->poll();
        tick();
        require(stack_frame(app).pixels != before_label.pixels,
            "KeyboardKeysMenu did not refresh row labels on Keyboard::on_key_label()");
        app.keyboard()->on_key_labels_invalidated();
        app.keyboard()->poll();
        tick();
        require(stack_frame(app).pixels == before_label.pixels,
            "KeyboardKeysMenu did not restore row labels on Keyboard::on_key_labels_invalidated()");

        // Also check active CountdownCards refresh on a real GameLevel.
        require(preferences_session.set_input_bindings_and_save(InputBindings{}), "Cannot reset bindings for CountdownCards label check");
        stack.clear(); stack.notify_activation(true); neutral();
        settings.set_stage("movement_course"); settings.set_duration(60.0f); settings.set_player_count(1);
        settings.begin_input_claims(input_slots::keyboard_and_mouse); settings.set_screen_layout(ScreenLayout::one_player);
        settings.set_player_team(0, PlayerTeam::a); settings.set_player_weapon(0, WeaponType::sprayer);
        stack.push(std::make_unique<ResumeProbeRoot>());
        auto card_owned = std::make_unique<GameLevel>(&data, settings);
        GameLevel* card_game = card_owned.get();
        stack.push<GameMenu::MatchReturn>(std::move(card_owned), [](const GameMenu::MatchReturn&) {});
        require(card_game->level().state() == LevelState::start_countdown,
            "CountdownCards live-label fixture did not start in countdown");
        const auto draw_card_game = [&]
        {
            app.renderer()->begin_frame(); card_game->draw(*app.renderer()); return read(*app.renderer());
        };
        const Frame card_before = draw_card_game();
        const std::wstring before_text(card_game->level().keyboard_controls_text());
        require(before_text.find(L"A / D") != std::wstring::npos,
            "CountdownCards default reminder did not show A / D");
        app.keyboard()->on_key_label(Key::a, "q");
        app.keyboard()->poll();
        const Frame card_after = draw_card_game();
        const std::wstring after_text(card_game->level().keyboard_controls_text());
        require(after_text.find(L"Q / D") != std::wstring::npos && card_after.pixels != card_before.pixels,
            "CountdownCards did not refresh reminder text/pixels on Keyboard::on_key_label()");
        app.keyboard()->on_key_labels_invalidated();
        app.keyboard()->poll();
        const Frame card_restored = draw_card_game();
        require(card_game->level().keyboard_controls_text() == before_text && card_restored.pixels == card_before.pixels,
            "CountdownCards did not restore reminder text/pixels on Keyboard::on_key_labels_invalidated()");
        stack.clear();
    }
    std::cout << "PASS Keyboard Keys native: " << copies << " independently fitted help/status pairs, " <<
        reloads << " private Save reloads, " << opening_captures << " actual paused countdown reminders; " <<
        updates << " locally fed menu updates at 720p/1080p; actual Controls/child Apply/Reset/Back, "
        "held entry, J release, conflict/chord/overlap/unsupported/cancel/focus, failed write/retry, "
        "independent parent audio and fresh Space Proceed; moved Move left/Shoot click/extra Pause/Jump-on-freed-A rows, "
        "Apply merge and Reset all keys; frozen RNG/public state/fingerprint where available. "
        "Scope excludes process relaunch, physical devices, exhaustive key domain and human readability.\n";
}
