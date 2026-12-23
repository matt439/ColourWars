#include "game/pch.h"
#include "game/states/menu_input.h"
#include "game/match/match_setup.h"
#include "game/states/match/pause_menu.h"
#include "game/config/presentation/presentation.h"
#include "game/states/player_label.h"
#include "engine/input/scripted_gamepad_source.h"
#include "scripts/acceptance/support/probe.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <stdexcept>

using namespace labrador;

namespace
{
    using acceptance::require;

    struct InputVariant
    {
        std::filesystem::path path = std::filesystem::temp_directory_path() /
            ("ColourWars-input-" + std::to_string(GetCurrentProcessId()) + ".json");
        std::string source;

        explicit InputVariant(const std::filesystem::path& content)
        {
            std::ifstream file(content / "tuning.json");
            source.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        }
        ~InputVariant()
        {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
        }
        // Writes the variant and returns its path. Every failure here is the
        // fixture's own and throws outside any caller's rejection `try`.
        std::filesystem::path write(const char* key, const char* value) const
        {
            require(!source.empty(), "Input tuning fixture must read tuning.json");
            std::string text = source;
            const size_t field = text.find(std::string("\"") + key + "\"");
            require(field != std::string::npos, "Input tuning field must exist");
            const size_t colon = text.find(':', field);
            const size_t end = text.find_first_of(",}", colon);
            require(colon != std::string::npos && end != std::string::npos, "Input tuning field must have a value");
            text.replace(colon + 1, end - colon - 1, value);
            std::ofstream file(path);
            file << text;
            file.close();
            require(!file.fail(), "Input tuning variant must be written");
            return path;
        }
        GameTuning load(const char* key, const char* value) const
        {
            return GameTuning(write(key, value).string().c_str());
        }
        // True when GameTuning refuses the variant. The substitution runs
        // first, so a fixture failure escapes instead of counting as a refusal.
        bool rejects(const char* key, const char* value) const
        {
            const std::string file = write(key, value).string();
            try { GameTuning tuning(file.c_str()); }
            catch (const std::exception&) { return true; }
            return false;
        }
    };

    uint16_t button(GamepadButton value)
    {
        return static_cast<uint16_t>(1u << static_cast<unsigned>(value));
    }

    void check_owner_routing()
    {
        MatchSetup roster;
        roster.set_player_count(2);
        roster.begin_input_claims(3);
        require(roster.claim_input_slot(0), "Owner-routing fixture must retain sparse pad slots 3 and 0");
        std::vector<ProcessedMenuInput> inputs(input_slots::count);
        const auto same = [](const ProcessedMenuInput& left, const ProcessedMenuInput& right)
        {
            return left.connected == right.connected && left.direction == right.direction && left.action == right.action;
        };
        const auto neutral = [&](const ProcessedMenuInput& result) { return same(result, ProcessedMenuInput()); };
        inputs[0] = { Direction::down, MenuInputAction::shuffle, true };
        inputs[1] = { Direction::left, MenuInputAction::proceed, true };
        inputs[3] = { Direction::right, MenuInputAction::back, true };
        inputs[input_slots::keyboard_and_mouse] = { Direction::up, MenuInputAction::pause, true };
        require(same(menu_input_for_owner(inputs, 3, roster), inputs[3]),
            "A connected owner must retain action and direction despite other participants and nonparticipants");
        inputs[3] = { Direction::none, MenuInputAction::none, true };
        require(same(menu_input_for_owner(inputs, 3, roster), inputs[3]),
            "A connected neutral owner must keep exclusive control");
        inputs[2] = { Direction::up, MenuInputAction::pause, true };
        require(roster.player_index_for_slot(2) == -1 && same(menu_input_for_owner(inputs, 2, roster), inputs[2]),
            "The shared owner helper must preserve a connected opening device even outside the roster");
        inputs[2].connected = false;
        inputs[3] = { Direction::right, MenuInputAction::back, true };
        require(same(menu_input_for_owner(inputs, 2, roster), inputs[0]),
            "A missing owner must fall back to an active participant in device-slot order, not roster order");
        inputs[0] = { Direction::none, MenuInputAction::none, true };
        require(same(menu_input_for_owner(inputs, 2, roster), inputs[3]),
            "A neutral earlier participant must allow a later participant's action and direction");
        inputs[3] = { Direction::right, MenuInputAction::none, true };
        require(same(menu_input_for_owner(inputs, 2, roster), inputs[3]),
            "Participant fallback must preserve navigation without an action");
        inputs[3] = { Direction::none, MenuInputAction::back, true };
        require(same(menu_input_for_owner(inputs, 2, roster), inputs[3]),
            "Participant fallback must preserve an action without navigation");
        inputs[3] = { Direction::none, MenuInputAction::none, true };
        inputs[0].connected = false;
        require(neutral(menu_input_for_owner(inputs, 2, roster)),
            "One connected neutral participant must block rescue by an active nonparticipant or keyboard");
        inputs[0] = { Direction::down, MenuInputAction::shuffle, false };
        inputs[3] = { Direction::right, MenuInputAction::back, false };
        require(same(menu_input_for_owner(inputs, 2, roster), inputs[1]),
            "When every participant is missing, the first active connected device must rescue the menu");
        inputs[1] = { Direction::none, MenuInputAction::none, true };
        require(same(menu_input_for_owner(inputs, 2, roster), inputs[input_slots::keyboard_and_mouse]),
            "Neutral nonparticipants must not block keyboard rescue when every participant is missing");
        inputs[input_slots::keyboard_and_mouse] = { Direction::none, MenuInputAction::none, true };
        require(neutral(menu_input_for_owner(inputs, 2, roster)),
            "All missing or neutral devices must leave owner routing neutral");
        inputs[1] = { Direction::left, MenuInputAction::proceed, true };
        for (const int invalid : { -1, input_slots::count, input_slots::count + 7 })
        {
            require(neutral(menu_input_for_owner(inputs, invalid, roster)),
                "An invalid opening slot must not route another device's activity");
        }
        const std::vector<ProcessedMenuInput> short_inputs(inputs.begin(), inputs.begin() + 2);
        require(neutral(menu_input_for_owner(short_inputs, 3, roster)) &&
            neutral(menu_input_for_owner({}, 0, roster)),
            "An owner outside the supplied input vector must stay neutral");
    }

    // ROAD#4: a pad back in another slot takes its seat with Start while the
    // match waits. The seat keeps its slot as identity and reads the new pad.
    void check_seat_reclaim(const MenuText& text)
    {
        MatchSetup roster;
        roster.set_player_count(3);
        roster.begin_input_claims(0);
        require(roster.claim_input_slot(1) && roster.claim_input_slot(input_slots::keyboard_and_mouse),
            "Reclaim fixture must seat pads 1 and 2 and the keyboard");
        require(roster.device_slot(0) == 0 && roster.device_slot(1) == 1 &&
            roster.device_slot(input_slots::keyboard_and_mouse) == input_slots::keyboard_and_mouse &&
            roster.player_index_for_device(1) == 1 && roster.player_index_for_device(2) == -1,
            "Every seat must read its own slot until a pad reclaims it");

        std::vector<ProcessedMenuInput> inputs(input_slots::count);
        const ProcessedMenuInput start{ Direction::none, MenuInputAction::pause, true };
        const unsigned int first_missing = 1u << 0;
        require(reclaim_missing_seat(roster, inputs, first_missing) == -1,
            "No press must reclaim nothing");
        inputs[1] = start;
        inputs[input_slots::keyboard_and_mouse] = start;
        inputs[2] = { Direction::none, MenuInputAction::pause, false };
        inputs[3] = { Direction::up, MenuInputAction::proceed, true };
        require(reclaim_missing_seat(roster, inputs, first_missing) == -1 && roster.device_slot(0) == 0,
            "A seated pad, the keyboard, a disconnected pad and a non-Start press must not reclaim");
        inputs[2].connected = true;
        require(reclaim_missing_seat(roster, inputs, 0) == -1 && roster.device_slot(0) == 0,
            "Start must reclaim nothing when no seat is missing");
        require(reclaim_missing_seat(roster, inputs, first_missing) == 0,
            "Start on a spare pad must take the missing seat");
        require(roster.device_slot(0) == 2 && roster.player_index_for_slot(0) == 0 &&
            roster.player_index_for_device(2) == 0 && roster.player_index_for_device(0) == -1,
            "The reclaimed seat must keep its identity slot and read the new pad only");
        require(roster.pad_devices() == std::array<int, input_slots::pad_count>{ 2, 1, 2, 3 },
            "Indexed readers must see the seat's new pad in its own slot");
        require(player_label(roster, 0, text) == text.roster_label(0, 2),
            "The roster must name the pad the seat now uses");

        const auto same = [](const ProcessedMenuInput& left, const ProcessedMenuInput& right)
        {
            return left.connected == right.connected && left.direction == right.direction && left.action == right.action;
        };
        inputs = std::vector<ProcessedMenuInput>(input_slots::count);
        inputs[0] = { Direction::down, MenuInputAction::proceed, true };
        inputs[2] = { Direction::left, MenuInputAction::back, true };
        require(same(menu_input_for_owner(inputs, 0, roster), inputs[2]),
            "A reclaimed owner's menu must follow its new pad, not the slot it left");
        inputs[2].connected = false;
        inputs[1] = { Direction::none, MenuInputAction::none, true };
        require(same(menu_input_for_owner(inputs, 0, roster), ProcessedMenuInput()),
            "The slot a seat left must not count as a participant for the fallback");

        inputs = std::vector<ProcessedMenuInput>(input_slots::count);
        inputs[0] = start;
        inputs[3] = start;
        require(reclaim_missing_seat(roster, inputs, (1u << 1) | (1u << 0)) == 0 &&
            roster.device_slot(0) == 0 && roster.device_slot(1) == 1,
            "Two missing seats must fill in roster order, the first back onto its own pad");
        require(reclaim_missing_seat(roster, inputs, 1u << 1) == 1 && roster.device_slot(1) == 3,
            "A second missing seat must take the next spare pad");
        require(roster.player_index_for_device(1) == -1 && roster.player_index_for_device(3) == 1,
            "The second seat must leave its old slot");

        require(!roster.move_to_device(0, 3) && roster.device_slot(0) == 0,
            "A pad another seat reads must not be taken");
        require(!roster.move_to_device(0, input_slots::keyboard_and_mouse) &&
            !roster.move_to_device(input_slots::keyboard_and_mouse, 2) && !roster.move_to_device(2, 2),
            "Only a seated pad slot may move, and only onto a pad");
        require(roster.move_to_device(1, 1) && roster.device_slot(1) == 1,
            "A seat may move back onto its own slot");
        require(roster.move_to_device(1, 2) && roster.release_input_slot(1) &&
            roster.device_slot(1) == 1 && roster.player_index_for_device(2) == -1,
            "A setup claim operation must put every seat back on its own slot");

        MatchSetup with_bot;
        with_bot.set_player_count(2);
        with_bot.begin_input_claims(0);
        with_bot.set_player_bot(1, BotDifficulty::normal);
        inputs = std::vector<ProcessedMenuInput>(input_slots::count);
        inputs[2] = start;
        require(reclaim_missing_seat(with_bot, inputs, 1u << 1) == -1,
            "A bot seat must never be reclaimed");
    }

    // F007: MenuInput::player_inputs must follow MatchSetup::device_slot after
    // a pad disconnects and reclaims its seat onto another physical pad slot.
    void check_reclaimed_player_inputs(const GameTuning& tuning)
    {
        ScriptedGamepadSource source;
        GamepadReader reader(source);
        Gamepads pads(&reader);
        Keyboard keyboard;
        keyboard.set_focused(true);
        keyboard.poll();
        keyboard.poll();
        MenuInput input(&pads, &keyboard, &tuning);

        MatchSetup roster;
        roster.set_player_count(2);
        roster.begin_input_claims(0);
        require(roster.claim_input_slot(1), "Could not claim pad 2 for reclaimed player_inputs check");
        require(roster.move_to_device(0, 2), "Could not reclaim seat 0 onto pad 3");

        auto frame_with = [&](bool pad0_connected, bool pad0_down, bool pad2_connected, bool pad2_right)
        {
            GamepadState pad0;
            pad0.connected = pad0_connected;
            if (pad0_down) { pad0.buttons |= gamepad_button_bit(GamepadButton::dpad_down); }
            GamepadState pad1;
            pad1.connected = true;
            GamepadState pad2;
            pad2.connected = pad2_connected;
            if (pad2_right) { pad2.buttons |= gamepad_button_bit(GamepadButton::dpad_right); }
            source.set_state(0, pad0);
            source.set_state(1, pad1);
            source.set_state(2, pad2);
            pads.poll();
            keyboard.poll();
            input.update_directions(0.016f, 0.35f, 0.1f, true);
            return input.player_inputs(roster);
        };

        // First sample connects pad 3 while vacated pad 1 is disconnected;
        // second neutral sample arms direction repeat (just_connected clears).
        auto first = frame_with(false, false, true, false);
        require(first.size() == 2 && first[0].connected && first[1].connected,
            "MenuInput::player_inputs did not follow reclaimed device_slot when old pad was disconnected");
        (void)frame_with(true, false, true, false);
        (void)frame_with(true, false, true, false);
        // Press on reclaimed pad 3 reaches seat 0; press on vacated pad 1 must not.
        auto second = frame_with(true, true, true, true);
        require(second[0].connected && second[0].direction == Direction::right,
            "MenuInput::player_inputs did not read direction from the reclaimed pad slot");
        auto third = frame_with(true, true, true, false);
        require(third[0].connected && third[0].direction == Direction::none,
            "MenuInput::player_inputs leaked input from the vacated pad slot into the reclaimed seat");
    }
}


namespace
{
    // REV#33: the keyboard seat's left click proceeds and right click backs
    // through an armed release like the keys', so a click held from play (default
    // Shoot and Sub) cannot confirm the menu it lands on.
    void check_menu_mouse(const GameTuning& tuning)
    {
        GamepadReader reader;
        Gamepads pads(&reader);
        Keyboard keyboard;
        Mouse mouse;
        keyboard.set_focused(true);
        mouse.set_focused(true);
        keyboard.poll();
        mouse.poll();
        keyboard.poll();
        mouse.poll();
        MenuInput input(&pads, &keyboard, &tuning, &mouse);
        MenuInput keys_only(&pads, &keyboard, &tuning);
        // keys_only shares the keyboard, so it sees only what the keys did.
        MenuInputAction from_keys = MenuInputAction::none;
        const auto frame = [&]
        {
            keyboard.poll();
            mouse.poll();
            const MenuInputAction action = input.menu_inputs()[input_slots::keyboard_and_mouse].action;
            require(action == input.menu_inputs()[input_slots::keyboard_and_mouse].action,
                "Repeated reads must return the same mouse action");
            from_keys = keys_only.menu_inputs()[input_slots::keyboard_and_mouse].action;
            return action;
        };
        const auto click_frame = [&]
        {
            const MenuInputAction action = frame();
            require(from_keys == MenuInputAction::none, "A menu reader given no mouse must ignore clicks");
            return action;
        };
        click_frame();

        mouse.on_button_down(MouseButton::left);
        require(click_frame() == MenuInputAction::none, "Left click must wait for its release");
        mouse.on_button_up(MouseButton::left);
        require(click_frame() == MenuInputAction::proceed, "Releasing an observed left click must proceed");
        require(click_frame() == MenuInputAction::none, "A click must proceed once");

        mouse.on_button_down(MouseButton::right);
        click_frame();
        mouse.on_button_up(MouseButton::right);
        require(click_frame() == MenuInputAction::back, "Releasing an observed right click must back");

        // Sub-frame clicks (down and up before the next poll) still act once,
        // unless conflicting buttons are involved.
        mouse.on_button_down(MouseButton::left);
        mouse.on_button_up(MouseButton::left);
        require(click_frame() == MenuInputAction::proceed, "A sub-frame left click must proceed");
        require(click_frame() == MenuInputAction::none, "A sub-frame left click must proceed once");

        mouse.on_button_down(MouseButton::right);
        mouse.on_button_up(MouseButton::right);
        require(click_frame() == MenuInputAction::back, "A sub-frame right click must back");
        require(click_frame() == MenuInputAction::none, "A sub-frame right click must back once");

        mouse.on_button_down(MouseButton::left);
        mouse.on_button_down(MouseButton::right);
        mouse.on_button_up(MouseButton::left);
        mouse.on_button_up(MouseButton::right);
        require(click_frame() == MenuInputAction::none, "Simultaneous sub-frame left and right clicks must choose neither");

        mouse.on_button_down(MouseButton::right);
        click_frame();
        mouse.on_button_down(MouseButton::left);
        mouse.on_button_up(MouseButton::left);
        require(click_frame() == MenuInputAction::none, "A sub-frame left click while right is held must choose neither");
        mouse.on_button_up(MouseButton::right);
        require(click_frame() == MenuInputAction::back, "Releasing the still-held right button alone afterward backs");

        // Shoot (left) and Sub (right) held from play into a new menu.
        for (const MouseButton held : { MouseButton::left, MouseButton::right })
        {
            mouse.on_button_down(held);
            click_frame();
            click_frame();
            input.reset_actions();
            require(click_frame() == MenuInputAction::none, "A click held into a menu must stay neutral");
            mouse.on_button_up(held);
            require(click_frame() == MenuInputAction::none,
                "Releasing a click held from play must not confirm or back the menu");
        }
        mouse.on_button_down(MouseButton::left);
        click_frame();
        mouse.on_button_up(MouseButton::left);
        require(click_frame() == MenuInputAction::proceed, "A fresh click after a held one must proceed");

        mouse.on_button_down(MouseButton::left);
        mouse.on_button_down(MouseButton::right);
        click_frame();
        mouse.on_button_up(MouseButton::left);
        mouse.on_button_up(MouseButton::right);
        require(click_frame() == MenuInputAction::none, "Releasing both buttons together must choose neither");

        mouse.on_button_down(MouseButton::left);
        click_frame();
        mouse.cancel_buttons();
        require(click_frame() == MenuInputAction::none, "A cancelled capture must not release a click");
        require(click_frame() == MenuInputAction::none, "A cancelled click must stay neutral");

        mouse.on_button_down(MouseButton::left);
        click_frame();
        mouse.set_focused(false);
        require(click_frame() == MenuInputAction::none, "Losing focus mid-click must not proceed");
        mouse.set_focused(true);
        mouse.on_button_down(MouseButton::left);
        require(click_frame() == MenuInputAction::none, "Focus return must disarm a held click");
        mouse.on_button_up(MouseButton::left);
        require(click_frame() == MenuInputAction::none, "A click held across focus return must not proceed");

        mouse.on_button_down(MouseButton::middle);
        click_frame();
        mouse.on_button_up(MouseButton::middle);
        require(click_frame() == MenuInputAction::none, "Other mouse buttons must not act in menus");

        mouse.on_button_down(MouseButton::left);
        click_frame();
        input.reset_pad_actions(0);
        mouse.on_button_up(MouseButton::left);
        require(click_frame() == MenuInputAction::proceed, "Resetting a pad must keep the mouse's armed click");

        // A key still works over a click held from play: Enter and Escape
        // release as usual, and the held click releases nothing afterwards.
        const std::pair<MouseButton, Key> over[]{ { MouseButton::left, Key::enter },
            { MouseButton::right, Key::escape }, { MouseButton::left, Key::escape } };
        for (const auto& [held, key] : over)
        {
            mouse.on_button_down(held);
            frame();
            input.reset_actions();
            frame();
            keyboard.on_key_down(key);
            require(frame() == MenuInputAction::none, "A key over a held click must wait for its release");
            keyboard.on_key_up(key);
            require(frame() == (key == Key::enter ? MenuInputAction::proceed : MenuInputAction::back),
                "A click held from play must not hold up a key's release");
            mouse.on_button_up(held);
            require(frame() == MenuInputAction::none, "A click held from play released an action after a key");
        }
    }
}

int main(int argc, char** argv)
{
    return acceptance::run_probe("menu navigation", [&]
    {
        require(argc == 2, "Expected staged content directory");
        const Presentation look((std::filesystem::path(argv[1]) / "presentation.json").string().c_str());
        const GameTuning tuning((std::filesystem::path(argv[1]) / "tuning.json").string().c_str());
        const float delay = look.menu().repeat_delay;
        const float interval = look.menu().repeat_interval;
        check_owner_routing();
        check_seat_reclaim(look.menu_text());
        check_reclaimed_player_inputs(tuning);
        check_menu_mouse(tuning);
        require(delay > interval && interval > 0, "Authored repeat must have a longer first delay");
        MenuDirectionRepeat navigation;
        GamepadState pad;
        pad.connected = true;
        const auto step = [&](float dt = 0.0f)
        {
            return navigation.update_pad(pad, dt, delay, interval, tuning.input());
        };
        pad.buttons = button(GamepadButton::dpad_down);
        require(step(10) == Direction::none, "Opening under a held dpad must stay neutral");
        pad.buttons = 0;
        require(step() == Direction::none, "Release must not navigate");
        pad.buttons = button(GamepadButton::dpad_down);
        require(step() == Direction::down, "Dpad must fire on press");
        require(step(delay * 0.75f) == Direction::none, "Repeat must wait for first delay");
        require(step(delay * 0.3f) == Direction::down, "Held dpad must repeat");
        require(step(interval * 0.5f) == Direction::none, "Repeat interval must be respected");
        require(step(interval * 0.6f) == Direction::down, "Later repeats use short interval");
        require(step(10) == Direction::down && step() == Direction::none,
            "A hitch must emit at most one move with no catch-up burst");
        navigation = MenuDirectionRepeat();
        require(step(10) == Direction::none, "New page must discard held repeat");
        pad.buttons = 0;
        step();
        pad.left_stick = { 0.0f, -0.9f };
        require(step() == Direction::up, "Stick must fire on engagement");
        pad.left_stick.y = -0.7f;
        require(step(delay + interval) == Direction::up, "Stick hysteresis must retain direction below engagement");
        pad.left_stick.y = -0.5f;
        require(step() == Direction::none, "Stick release must be neutral");
        pad.left_stick.y = -0.7f;
        require(step() == Direction::none, "Subthreshold stick must not engage after release");
        pad.left_stick = { 0.9f, -0.9f };
        require(step() == Direction::none, "Ambiguous diagonal must not choose a row");
        pad.left_stick.y = 0;
        require(step(10) == Direction::none, "Ambiguous input must rearm through neutral");
        pad.left_stick = {};
        step();
        pad.left_stick.x = 0.9f;
        require(step() == Direction::right, "Neutral must rearm stick navigation");

        // Calibration reserves both sticks for the response preview. A full
        // stick push cannot change the selected pad, row or deadzone, while
        // the D-pad keeps ordinary press, repeat and page-rearming behavior.
        MenuDirectionRepeat dpad_only;
        GamepadState calibration;
        calibration.connected = true;
        calibration.left_stick = { 1.0f, 1.0f };
        calibration.right_stick = { -1.0f, -1.0f };
        const auto calibration_step = [&](float dt = 0.0f)
        {
            return dpad_only.update_pad(calibration, dt, delay, interval, tuning.input(), false);
        };
        require(calibration_step() == Direction::none && calibration_step(10.0f) == Direction::none,
            "Calibration stick movement must not navigate or repeat without D-pad input");
        calibration.buttons = button(GamepadButton::dpad_down);
        require(calibration_step() == Direction::down,
            "Calibration D-pad must navigate while both sticks are held");
        require(calibration_step(delay + interval) == Direction::down,
            "Calibration D-pad must retain held navigation repeat");
        calibration.buttons = 0;
        require(calibration_step() == Direction::none,
            "Calibration D-pad release must stay neutral with sticks held");
        calibration.left_stick = { -1.0f, 0.0f };
        calibration.buttons = button(GamepadButton::dpad_right);
        require(calibration_step() == Direction::right,
            "An opposing calibration stick must not cancel D-pad navigation");
        dpad_only = MenuDirectionRepeat();
        require(calibration_step(10.0f) == Direction::none,
            "Calibration page reset must discard a held D-pad");
        calibration.buttons = 0;
        require(calibration_step() == Direction::none,
            "Calibration D-pad must rearm through neutral even with a full stick held");
        calibration.buttons = button(GamepadButton::dpad_right);
        require(calibration_step() == Direction::right,
            "Calibration D-pad must work after the page reset and neutral input");

        // Exercise authored thresholds that would fail with the old constants.
        InputVariant variant(argv[1]);
        const GameTuning lower_engage = variant.load("menu_engage_threshold", "0.65");
        const GameTuning lower_release = variant.load("menu_release_threshold", "0.3");
        navigation = MenuDirectionRepeat();
        pad.left_stick = {};
        navigation.update_pad(pad, 0, delay, interval, lower_engage.input());
        pad.left_stick.y = -0.7f;
        require(navigation.update_pad(pad, 0, delay, interval, lower_engage.input()) == Direction::up,
            "Authored engagement threshold must control navigation");
        pad.left_stick.y = -0.4f;
        require(navigation.update_pad(pad, delay + interval, delay, interval, lower_release.input()) == Direction::up,
            "Authored release threshold must control hysteresis");
        pad.left_stick.y = -0.2f;
        require(navigation.update_pad(pad, 0, delay, interval, lower_release.input()) == Direction::none,
            "Authored release threshold must allow neutral");
        for (const char* field : { "trigger_shoot_threshold", "trigger_jump_threshold",
            "movement_deadzone", "menu_engage_threshold", "menu_release_threshold" })
        {
            for (const char* value : { "-0.01", "1.01", "1e40" })
            {
                require(variant.rejects(field, value), "Out-of-range input threshold must be rejected");
            }
        }
        for (const auto& invalid : { std::pair{ "movement_deadzone", "1" },
            std::pair{ "menu_release_threshold", "0" },
            std::pair{ "menu_release_threshold", "0.8" },
            std::pair{ "menu_engage_threshold", "0.5" } })
        {
            require(variant.rejects(invalid.first, invalid.second), "Unusable input ranges must be rejected");
        }

        GamepadReader reader;
        Gamepads pads(&reader);
        Keyboard keyboard;
        keyboard.set_focused(true);
        keyboard.poll();
        keyboard.poll();
        MenuInput input(&pads, &keyboard, &tuning);
        const auto keys = [&](float dt = 0.0f)
        {
            keyboard.poll();
            input.update_directions(dt, delay, interval);
            const ProcessedMenuInput first = input.menu_inputs()[input_slots::keyboard_and_mouse];
            require(first.direction == input.menu_inputs()[input_slots::keyboard_and_mouse].direction,
                "Repeated reads must not advance repeat time");
            return first;
        };
        keys();
        keyboard.on_key_down(Key::s);
        require(keys().direction == Direction::down, "WASD must navigate on press");
        require(keys(delay + interval).direction == Direction::down, "Held keyboard must repeat");
        input.reset_directions();
        require(keys(10).direction == Direction::none, "Page change must block held keys");
        keyboard.on_key_up(Key::s);
        require(keys().direction == Direction::none, "Releasing across a page change must not move");
        keyboard.on_key_down(Key::down);
        require(keys().direction == Direction::down, "Arrow keys must rearm after neutral");
        keyboard.set_focused(false);
        require(keys().direction == Direction::none, "Focus loss must clear navigation");
        keyboard.set_focused(true);
        keyboard.on_key_down(Key::down);
        require(keys(10).direction == Direction::none, "Focus return must suppress held keys");
        require(keys(10).direction == Direction::none, "Focus-held keys must not repeat later");
        keyboard.on_key_up(Key::down);
        keys();
        keyboard.on_key_down(Key::up);
        require(keys().direction == Direction::up, "Focus return must rearm through neutral");
        keyboard.on_key_down(Key::enter);
        require(keys().action == MenuInputAction::none, "Confirm remains release-triggered");
        keyboard.on_key_up(Key::enter);
        require(keys().action == MenuInputAction::proceed, "Navigation must preserve confirm ownership");
        const Direction before_reset = input.menu_inputs()[input_slots::keyboard_and_mouse].direction;
        input.reset_pad_actions(0);
        require(input.menu_inputs()[input_slots::keyboard_and_mouse].direction == before_reset,
            "Resetting one pad must preserve other device results");
        std::cout << "PASS menu navigation: press, repeat, hysteresis, page arming, focus, stable reads, owner routing, seat reclaim and mouse clicks\n";
        return EXIT_SUCCESS;
    });
}
