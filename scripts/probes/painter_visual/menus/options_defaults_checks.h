// Options restores only its staged display fields. Actual writes live in a
// nested profile, leaving the runner's immutable save and desktop untouched.
void options_defaults_matrix(Application& app, const Canvas& canvas, GameTuning& tuning,
    Presentation& presentation, const std::filesystem::path& output)
{
    const acceptance::IsolatedSave isolated(output / "options-defaults-profile");
    const auto save_path = acceptance::save_path_in(output / "options-defaults-profile");
    acceptance::ReplacementLock blocked(save_path);
    Save preferences; SettingsSession preferences_session(preferences); PlaySettings expected;
    expected.aim_sensitivity = 5; expected.music_volume = expected.sfx_volume = 0;
    expected.view_shake = expected.aim_marker = false; expected.reduce_effects = false;
    for (size_t slot = 0; slot < expected.sticks.size(); ++slot)
    {
        expected.sticks[slot].movement_deadzone = 9 + static_cast<int>(slot) * 11;
        expected.sticks[slot].aim_deadzone = 21 + static_cast<int>(slot) * 13;
    }
    const auto preserved = [&](const PlaySettings& actual)
    {
        require(actual.aim_sensitivity == expected.aim_sensitivity && actual.music_volume == expected.music_volume &&
            actual.sfx_volume == expected.sfx_volume && actual.view_shake == expected.view_shake &&
            actual.aim_marker == expected.aim_marker && actual.reduce_effects == expected.reduce_effects,
            "Options defaults replaced unrelated shared play preferences");
        for (size_t slot = 0; slot < expected.sticks.size(); ++slot)
        {
            require(actual.sticks[slot].movement_deadzone == expected.sticks[slot].movement_deadzone &&
                actual.sticks[slot].aim_deadzone == expected.sticks[slot].aim_deadzone,
                "Options defaults replaced an input-slot deadzone profile");
        }
    };
    const auto bytes = [&]
    {
        std::ifstream stream(save_path, std::ios::binary); require(stream.good(), "Options defaults lost its isolated save");
        return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
    };
    GameData data; data.set_application(&app); data.set_save(&preferences); data.set_settings_session(&preferences_session); data.set_tuning(&tuning); data.set_presentation(&presentation);
    MenuInput input(app.gamepads(), app.keyboard(), &tuning); MatchSetup settings;
    MenuContext context(&data, &input, &settings); StateContext& stack = app; MenuPage* active = nullptr;
    struct ClearDefaults
    {
        StateContext& stack; acceptance::ReplacementLock& blocked;
        ~ClearDefaults() { this->stack.clear(); painter_scripted_pads::states = {}; this->blocked.release(); }
    } clear{ stack, blocked };
    const auto& style = presentation.menu(); const auto& look = presentation.main_menu();
    require(presentation.menu_text().item(MenuItem::restore_defaults) == options_reference_labels[6] &&
        SaveData{}.resolution == ScreenResolution::s_1920_1080 && !SaveData{}.fullscreen && SaveData{}.vsync && SaveData{}.team_palette == TeamColourPair::random,
        "Options defaults independent copy or canonical display defaults drifted");
    const int keyboard = input_slots::keyboard_and_mouse; int device = keyboard, row = 0, status = 0;
    bool staged = false, saved_fullscreen = false, shown_vsync = false; std::string before_bytes;
    const float settled = std::max(style.motion.focus_duration, style.motion.press_duration) + 0.01f;
    const auto tick = [&](float elapsed = 0.0f) { poll_gamepads(app); app.keyboard()->poll(); app.mouse()->poll(); stack.update(elapsed); };
    const auto hold = [&](GamepadButton button, bool down)
    {
        if (device == keyboard)
        {
            const Key key = button == GamepadButton::a ? Key::enter : button == GamepadButton::b ? Key::escape :
                button == GamepadButton::dpad_up ? Key::up : button == GamepadButton::dpad_down ? Key::down : Key::right;
            if (down) { app.keyboard()->on_key_down(key); } else { app.keyboard()->on_key_up(key); }
        }
        else
        {
            const auto bit = static_cast<uint16_t>(1u << static_cast<unsigned int>(button)); auto& buttons = painter_scripted_pads::states[3].buttons;
            buttons = down ? static_cast<uint16_t>(buttons | bit) : static_cast<uint16_t>(buttons & static_cast<uint16_t>(~bit));
        }
    };
    const auto tap = [&](GamepadButton button) { hold(button, true); tick(); hold(button, false); tick(); tick(settled); };
    const auto resize = [&](Vector2I size) { app.resolution_manager()->set_resolution_exactly(size); std::ignore = app.renderer()->window_size_changed(size.x, size.y); };
    const auto frame = [&] { return stack_frame(app); };
    const auto seed = [&](bool fullscreen = false)
    {
        // Seed the durable play preferences, not only Save's effective view:
        // since ROAD#21 play_settings() is derived from them plus worn
        // profiles, and every later save serializes the durable copy.
        stack.clear(); require(preferences_session.set_play_settings_and_save(expected), "Cannot seed Options defaults play preferences");
        // Vsync starts Off, and the renderer with it, so Restore has a value to
        // change and only Apply may reach the renderer.
        require(preferences.set_display_settings_and_save(ScreenResolution::s_1280_720, fullscreen, TeamColourPair::blue_yellow, false), "Cannot seed Options defaults preferences");
        app.renderer()->set_vsync(false);
        saved_fullscreen = fullscreen; before_bytes = bytes(); staged = false; status = 0;
    };
    const auto open = [&]
    {
        stack.clear(); stack.notify_activation(true); app.keyboard()->set_focused(true); app.mouse()->set_focused(true);
        for (Key key : { Key::up, Key::down, Key::right, Key::enter, Key::escape, Key::space }) { app.keyboard()->on_key_up(key); }
        painter_scripted_pads::states = {}; painter_scripted_pads::states[3].connected = device == 3;
        poll_gamepads(app); poll_gamepads(app); app.keyboard()->poll(); app.keyboard()->poll(); app.mouse()->poll(); app.mouse()->poll(); input.reset_actions();
        stack.push(std::make_unique<CanvasProbeRoot>(app, canvas)); auto page = std::make_unique<MainMenuOptions>(&context); active = page.get(); stack.push(std::move(page));
        row = saved_fullscreen ? 1 : 0; status = 0; shown_vsync = preferences.vsync(); tick(); tick();
        require(stack.depth() == 2 && !app.fullscreen() && IsWindowVisible(static_cast<HWND>(app.window())) == FALSE, "Options defaults exposed its hidden window or failed to open");
    };
    const auto go = [&](int wanted)
    {
        while (row != wanted) { const bool down = row < wanted; tap(down ? GamepadButton::dpad_down : GamepadButton::dpad_up); row += down ? 1 : -1; }
    };
    const auto unchanged = [&](Vector2I resolution)
    {
        preserved(preferences_session.play_settings()); require(preferences.resolution() == ScreenResolution::s_1280_720 &&
            preferences.fullscreen() == saved_fullscreen && preferences.team_palette() == TeamColourPair::blue_yellow && !preferences.vsync() && !app.renderer()->vsync() && bytes() == before_bytes &&
            app.resolution_manager()->resolution_ivec() == resolution && !app.fullscreen() && IsWindowVisible(static_cast<HWND>(app.window())) == FALSE &&
            GetForegroundWindow() != static_cast<HWND>(app.window()), "Staged Options defaults changed active display, window, file or play preferences before Apply");
    };
    const auto restore = [&]
    {
        go(6); const Vector2I size = app.resolution_manager()->resolution_ivec(); tap(GamepadButton::a); staged = true; shown_vsync = true; status = 1; unchanged(size);
    };
    const auto applied = [&]
    {
        preserved(preferences_session.play_settings()); require(preferences.resolution() == ScreenResolution::s_1920_1080 && !preferences.fullscreen() &&
            preferences.team_palette() == TeamColourPair::random && preferences.vsync() && app.renderer()->vsync() && !app.fullscreen(), "Options defaults Apply lost canonical display choices");
    };
    const auto reload = [&](bool defaults)
    {
        Save loaded; SettingsSession loaded_session(loaded); loaded_session.load_save_file(); preserved(loaded_session.play_settings()); require(loaded.resolution() == (defaults ? ScreenResolution::s_1920_1080 : ScreenResolution::s_1280_720) &&
            loaded.team_palette() == (defaults ? TeamColourPair::random : TeamColourPair::blue_yellow) && loaded.fullscreen() == (defaults ? false : saved_fullscreen) && loaded.vsync() == defaults, "Options defaults persisted the wrong display choices");
    };
    const auto apply = [&](Vector2I size, bool success)
    {
        go(7); const HWND window = static_cast<HWND>(app.window());
        const auto before = bytes(); const auto resolution = preferences.resolution();
        const bool fullscreen = preferences.fullscreen(); const auto palette = preferences.team_palette();
        const bool display_trial = resolution != ScreenResolution::s_1920_1080 || fullscreen || app.fullscreen();
        tap(GamepadButton::a); tick();
        require(stack.depth() == (display_trial ? 3 : 2), "Options defaults Apply did not use the expected trial or direct-save route");
        if (stack.depth() == 3)
        {
            require(bytes() == before && preferences.resolution() == resolution && preferences.fullscreen() == fullscreen &&
                preferences.team_palette() == palette, "Display defaults trial committed preferences before Keep");
            tap(GamepadButton::dpad_up); tap(GamepadButton::a);
            tick();
            require(stack.depth() == 2, "Display defaults Keep did not return to the existing Options page");
        }
        require(IsWindowVisible(window) == FALSE && GetForegroundWindow() != window && !app.fullscreen(), "Options defaults Apply showed, activated or fullscreened its private window");
        applied(); saved_fullscreen = false; status = success ? 2 : 3; resize(size);
    };
    std::ofstream records(output / "options-defaults.csv"); records << "case,width,height,input_slot,row,staged,active_fullscreen,status,full_frame_matches\n";
    const auto compare = [&](const std::string& name, bool capture = false)
    {
        preserved(preferences_session.play_settings()); const Frame actual = frame(); const RectangleF design(Vector2F::zero, menu_consts::design_resolution);
        const RectangleF paper((Vector2F(1920.0f, style.footer_y) - look.options_box_size) / 2.0f, look.options_box_size);
        const std::array<std::wstring, 4> values{ saved_fullscreen ? std::to_wstring(actual.width) + L"x" + std::to_wstring(actual.height) : staged ? L"1920x1080" : L"1280x720",
            staged ? L"Off" : saved_fullscreen ? L"On" : L"Off", shown_vsync ? L"On" : L"Off", staged ? L"Random" : L"A: Blue / B: Yellow" };
        const std::array<std::wstring, 4> messages{ L"", L"Apply to save changes.", L"Settings applied and saved.", L"Settings active for this run. Could not save for next time." };
        const Frame expected_frame = options_reference(app, canvas, presentation, { row, values, saved_fullscreen,
            messages[static_cast<size_t>(status)], status == 3, {}, {}, {}, true, true });
        const Camera camera = Camera::frame(design, app.viewport_manager()->fullscreen_viewport());
        const std::string stem = "options-defaults-" + name + (device == keyboard ? "-keyboard-" : "-pad3-") + std::to_string(actual.width) + 'x' + std::to_string(actual.height);
        if (actual.pixels != expected_frame.pixels) { save(actual, output / (stem + "-failure-actual.ppm")); save(expected_frame, output / (stem + "-failure-expected.ppm")); const auto delta = foreground_delta_bounds(actual, expected_frame); std::cerr << "OPTIONS DEFAULTS " << name << " row=" << row << " delta=" << delta.x << ',' << delta.y << ',' << delta.width << ',' << delta.height << '\n'; }
        require(stack.depth() == 2 && actual.pixels == expected_frame.pixels, "Actual Options defaults differs from independent complete eight-row paper/text/value/status reference");
        std::srand(7567); const int next = std::rand(); std::srand(7567); require(actual.pixels == frame().pixels && actual.pixels == frame().pixels && std::rand() == next, "Frozen Options defaults changed pixels or draw RNG");
        if (capture) { save(actual, output / (stem + ".ppm")); save(foreground_crop(actual, pixel_bounds(camera.calculate_view_rectangle(paper)), 0), output / (stem + "-detail.ppm")); }
        records << name << ',' << actual.width << ',' << actual.height << ',' << device << ',' << row << ',' << staged << ',' << saved_fullscreen << ',' << status << ",true\n"; return actual;
    };
    for (const Vector2I size : { Vector2I(1280, 720), Vector2I(1920, 1080), Vector2I(2560, 1440), Vector2I(1600, 1200), Vector2I(1920, 1200), Vector2I(2560, 1080) })
    {
        device = keyboard; resize(size); seed(); open();
        for (int focus = 0; focus < 9; ++focus) { go(focus); compare("initial-row" + std::to_string(focus), focus == 6); }
        restore(); compare("restored-pending", true); restore(); compare("repeat-restore");
        apply(size, true); compare("saved", true); reload(true); const auto once = bytes(); apply(size, true); require(bytes() == once, "Repeated defaults Apply changed serialized preferences"); compare("repeat-apply");
        seed(); open(); restore(); const auto prior = bytes(); require(blocked.hold(), "Cannot lock the isolated defaults save");
        apply(size, false); require(bytes() == prior, "Failed defaults save replaced the previous JSON"); compare("failed-save", true);
        Save old; SettingsSession old_session(old); old_session.load_save_file(); preserved(old_session.play_settings()); require(old.resolution() == ScreenResolution::s_1280_720 && old.team_palette() == TeamColourPair::blue_yellow && !old.vsync(), "Failed defaults write lost prior durable preferences");
        require(blocked.release(), "Cannot remove isolated defaults write refusal"); apply(size, true); reload(true); compare("recovered-save");
        std::cout << "PASS Options defaults complete states " << size.x << 'x' << size.y << '\n';
    }
    const Vector2I size(1280, 720); resize(size);
    for (int slot : { keyboard, 3 })
    {
        device = slot; seed(); stack.clear(); stack.push(std::make_unique<CanvasProbeRoot>(app, canvas));
        stack.push(std::make_unique<MainMenuHome>(&context, MainMenuHome::InitialFocus::options)); tick(); tick(); const Frame home_destination = frame();
        open(); go(6); hold(GamepadButton::a, true); tick();
        if (slot == keyboard) { static_cast<WindowNotify&>(app).on_deactivated(); tick(); static_cast<WindowNotify&>(app).on_activated(); tick(); }
        else { painter_scripted_pads::states[3].connected = false; tick(); painter_scripted_pads::states[3].connected = true; tick(); tick(); }
        hold(GamepadButton::a, false); tick(); tick(); tick(settled); unchanged(size); compare("interrupted-restore");
        restore(); compare("fresh-restore", true); go(4); const Frame parent = compare("before-controls"); tap(GamepadButton::a); tick(); require(stack.depth() == 3, "Defaults Controls row did not push child");
        // Five down is SFX (Controls rows listed below): stage an edit the child then discards.
        for (int move = 0; move < 5; ++move) { tap(GamepadButton::dpad_down); } tap(GamepadButton::dpad_right);
        tap(GamepadButton::b); tick(); require(parent.pixels == frame().pixels && stack.depth() == 2, "Controls return lost pending defaults or parent focus"); unchanged(size); compare("after-controls");
        const auto home_paper_crop = [&](const Frame& full)
        {
            const auto& home_look = presentation.main_menu();
            const RectangleF home_panel((Vector2F(menu_consts::design_resolution.x, presentation.menu().footer_y) - home_look.home_box_size) / 2.0f,
                home_look.home_box_size);
            const Camera cam = Camera::frame(RectangleF(Vector2F::zero, menu_consts::design_resolution),
                app.viewport_manager()->fullscreen_viewport());
            return foreground_crop(full, pixel_bounds(cam.calculate_view_rectangle(home_panel)), 0);
        };
        go(8); tap(GamepadButton::a); require(stack.depth() == 2 && home_paper_crop(frame()).pixels == home_paper_crop(home_destination).pixels, "Defaults Back did not return actual Home Options focus"); unchanged(size); staged = false; open(); compare("back-discard");
        restore(); tap(GamepadButton::b); require(stack.depth() == 2 && home_paper_crop(frame()).pixels == home_paper_crop(home_destination).pixels, "Defaults Escape did not return actual Home Options focus"); unchanged(size); staged = false; open(); compare("escape-discard");
        restore(); stack.notify_activation(false); compare("deactivated-restore"); stack.notify_activation(true); tick(); active->debug_reset_input(slot); compare("developer-reset");
        expected.reduce_effects = true; live_play_settings(preferences_session).reduce_effects = true; restore(); const Frame quiet = compare("reduced-restore"); tick(0.0f); tick(-0.5f); tick(settled); require(quiet.pixels == frame().pixels, "Reduced defaults response moved or nonpositive time changed it");
        expected.reduce_effects = false; live_play_settings(preferences_session).reduce_effects = false;
        seed(true); open(); compare("fullscreen-metadata", true); restore(); compare("fullscreen-staged-off", true); apply(size, true); reload(true); compare("fullscreen-applied-off");
    }
    // A real Controls Apply may update shared preferences while display defaults
    // remain pending. Parent Apply must preserve that independently saved edit.
    // Controls rows: Pad sticks, Keyboard Keys, Pad buttons, Profiles, Music,
    // SFX, View shake, Aim marker, Reduce effects, Apply, Back - so View shake
    // is six down and Apply three more.
    device = keyboard; seed(); open(); restore(); go(4); tap(GamepadButton::a); tick();
    for (int move = 0; move < 6; ++move) { tap(GamepadButton::dpad_down); } tap(GamepadButton::dpad_right);
    for (int move = 0; move < 3; ++move) { tap(GamepadButton::dpad_down); } tap(GamepadButton::a); expected.view_shake = true; preserved(preferences_session.play_settings());
    tap(GamepadButton::b); tick(); compare("controls-saved-parent-pending"); apply(size, true); reload(true); compare("controls-merge-applied");
    // Vsync alone is the Apply that takes neither a display trial nor a resize,
    // yet it must reach the renderer and the file.
    seed(); open(); go(2); tap(GamepadButton::dpad_right); shown_vsync = true; status = 1; unchanged(size); compare("vsync-pending", true);
    go(7); tap(GamepadButton::a); tick();
    require(stack.depth() == 2 && preferences.vsync() && app.renderer()->vsync() && preferences.resolution() == ScreenResolution::s_1280_720 &&
        preferences.team_palette() == TeamColourPair::blue_yellow && app.resolution_manager()->resolution_ivec() == size,
        "Vsync-only Apply opened a trial, resized or missed the renderer");
    status = 2; compare("vsync-applied", true);
    Save vsync_saved; SettingsSession vsync_session(vsync_saved); vsync_session.load_save_file(); preserved(vsync_session.play_settings());
    require(vsync_saved.vsync() && vsync_saved.resolution() == ScreenResolution::s_1280_720 && vsync_saved.team_palette() == TeamColourPair::blue_yellow,
        "Vsync-only Apply persisted the wrong display choices");
    require(records.good(), "Options defaults evidence write failed");
    std::cout << "PASS Options defaults independent complete eight rows; staged/no-write restore, repeat/discard/Controls merge, hidden windowed Apply/reload/failure/recovery, Vsync-only direct Apply, all preserved play/pad fields and keyboard/sparse-pad rearming\n";
}
