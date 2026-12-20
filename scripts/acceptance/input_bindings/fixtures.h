#pragma once

#include "game/input/input_bindings.h"
#include "game/debug/dev_tools.h"
#include "game/input/input_slots.h"
#include "game/save/save.h"
#include "game/config/settings_session.h"
#include "game/objects/player/player_input.h"
#include "game/states/menu_input.h"
#include "engine/input/gamepad_reader.h"
#include "engine/input/scripted_gamepad_source.h"
#include "scripts/acceptance/support/probe.h"
#include "scripts/acceptance/support/isolated_save.h"
#include <objbase.h>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace input_bindings_acceptance
{
    using namespace labrador;

    using acceptance::require;

    template<class Action> void rejects(Action action, const char* message)
    {
        bool rejected = false;
        try { action(); }
        catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, message);
    }

    struct ExpectedKey { Key key; const char* name; const wchar_t* legend; };
    // Explicit physical names and legends, independent of enum arithmetic and
    // the production conversion table. Supported does not imply conflict-free.
    inline constexpr std::array<ExpectedKey, 27> expected_keys{{
        { Key::a, "a", L"A" }, { Key::b, "b", L"B" }, { Key::c, "c", L"C" },
        { Key::d, "d", L"D" }, { Key::e, "e", L"E" }, { Key::f, "f", L"F" },
        { Key::g, "g", L"G" }, { Key::h, "h", L"H" }, { Key::i, "i", L"I" },
        { Key::j, "j", L"J" }, { Key::k, "k", L"K" }, { Key::l, "l", L"L" },
        { Key::m, "m", L"M" }, { Key::n, "n", L"N" }, { Key::o, "o", L"O" },
        { Key::p, "p", L"P" }, { Key::q, "q", L"Q" }, { Key::r, "r", L"R" },
        { Key::s, "s", L"S" }, { Key::t, "t", L"T" }, { Key::u, "u", L"U" },
        { Key::v, "v", L"V" }, { Key::w, "w", L"W" }, { Key::x, "x", L"X" },
        { Key::y, "y", L"Y" }, { Key::z, "z", L"Z" }, { Key::space, "space", L"" }
    }};

    struct ExpectedControl { PadControl control; const char* name; const wchar_t* legend; };
    // Explicit tokens and legends in page order, with None first: independent of
    // the production table and of PadControl ordinals.
    inline constexpr std::array<ExpectedControl, 12> expected_controls{{
        { PadControl::none, "none", L"" }, { PadControl::a, "a", L"A" }, { PadControl::b, "b", L"B" },
        { PadControl::x, "x", L"X" }, { PadControl::y, "y", L"Y" },
        { PadControl::left_shoulder, "lb", L"LB" }, { PadControl::right_shoulder, "rb", L"RB" },
        { PadControl::left_trigger, "lt", L"LT" }, { PadControl::right_trigger, "rt", L"RT" },
        { PadControl::left_stick, "ls", L"LS" }, { PadControl::right_stick, "rs", L"RS" },
        { PadControl::start, "start", L"" }
    }};
    inline constexpr std::array<PadAction, 4> pad_actions{ PadAction::jump, PadAction::shoot, PadAction::pause, PadAction::sub };

    inline const std::array<PadProfile, input_slots::pad_count> default_pads{};

    uint16_t button_bit(GamepadButton button);
    GamepadState pressing(PadControl control, GamepadState state = {});
    // Sub (ROAD#11) takes `sub`, or by default RB, else LB, else the first
    // face button the other six leave free, as a save written before Sub reads.
    PadProfile profile(PadControl jump, PadControl jump_also, PadControl shoot, PadControl shoot_also,
        PadControl pause, PadControl pause_also, PadControl sub = PadControl::none);
    PadProfile jump_on(PadControl primary);
    std::array<PadProfile, input_slots::pad_count> jump_faces(
        const std::array<PadControl, input_slots::pad_count>& primaries);
    bool conflicting(Key key);
    void require_mapping(const ActionBindings& actual, Key jump, const PadProfile& pad = PadProfile{});
    KeyboardState keys(std::initializer_list<Key> pressed);

    struct ReaderHarness
    {
        ScriptedGamepadSource source;
        std::array<GamepadState, 4> states{};
        GamepadReader reader{ source }; Gamepads pads{ &reader }; Keyboard keyboard; Mouse mouse;
        GameTuning tuning; PlaySettings play; InputBindings bindings{ Key::j };
        PlayerInput player; MenuInput menu; std::vector<ProcessedMenuInput> menus;
        explicit ReaderHarness(const char* content) : tuning((std::filesystem::path(content) / "tuning.json").string().c_str()),
            player(&pads, &keyboard, &mouse, &tuning, &play, &bindings), menu(&pads, &keyboard, &tuning)
        {
            for (int slot = 0; slot < 4; ++slot) { source.set_vibration_available(slot, false); }
            keyboard.set_focused(true); mouse.set_focused(true);
            std::ignore = this->sample(); std::ignore = this->sample();
        }
        std::vector<SlotInput> sample()
        {
            source.clear_records();
            for (int slot = 0; slot < 4; ++slot) { source.set_state(slot, states[static_cast<size_t>(slot)]); }
            pads.poll(); keyboard.poll(); mouse.poll(); menu.update_directions(0.0f, 0.4f, 0.1f, false);
            require(!source.records_overflowed(), "Scripted pad records overflowed");
            auto result = player.player_inputs(); const auto repeated = player.player_inputs();
            require(result.size() == input_slots::count && repeated.size() == result.size(), "Actual input reader changed slot count");
            for (size_t slot = 0; slot < result.size(); ++slot)
            { require(result[slot] == repeated[slot], "Repeated reader access consumed or changed a sampled action edge"); }
            menus = menu.menu_inputs(); return result;
        }
        SlotInput desktop() { return this->sample()[input_slots::keyboard_and_mouse]; }
    };

    // The probe's private save root. A relaunch check names its own, which
    // its two processes share and its runner keeps.
    class IsolatedSaveDirectory : public acceptance::IsolatedSave
    {
    public:
        explicit IsolatedSaveDirectory(const std::filesystem::path& retained_root = {}) :
            acceptance::IsolatedSave(L"input-bindings", retained_root) {}
    };

    struct ExpectedKeyboard
    {
        const char* move_left = "a"; const char* move_right = "d"; const char* drop = "s";
        const char* shoot = "mouse_left"; const char* pause = "none"; const char* sub = "mouse_right";
    };

    std::string fixture(const std::string& bindings = "", const std::string& version = "3");
    Save load(const IsolatedSaveDirectory& directory, const std::string& bindings = "", const std::string& version = "3");
    void require_independent(const Save& save);
    void require_schema(const std::string& bytes, const char* name,
        const std::array<PadProfile, input_slots::pad_count>& expected_pads = default_pads,
        const ExpectedKeyboard& keyboard = {});

    void check_domain_and_mapping(const InputTuning& tuning);
    void check_pad_domain_and_mapping(const InputTuning& tuning);
    void check_actual_reader(const char* content);
    void check_actual_pad_reader(const char* content);
    void check_actual_resume(const char* content);
    void check_save_schema_and_recovery(const IsolatedSaveDirectory& directory);
    void check_save_validation_failures_and_independence(const IsolatedSaveDirectory& directory, const char* content);
    void check_pad_save(const IsolatedSaveDirectory& directory, const char* content);
    void check_keyboard_domain_and_mapping(const InputTuning& tuning);
    void check_keyboard_reader(const char* content);
    void check_keyboard_save(const IsolatedSaveDirectory& directory);
    void check_relaunch(const char* content, std::string_view mode, const std::filesystem::path& profile);
}
