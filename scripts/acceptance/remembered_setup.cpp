#include "game/pch.h"
#include "game/save/last_match_setup.h"
#include "game/save/save.h"
#include "game/config/settings_session.h"
#include "game/input/input_slots.h"
#include "game/objects/level/level_end_info.h"
#include "game/objects/level/stage.h"
#include "game/match/match_setup.h"
#include "engine/assets/json.h"
#include "scripts/acceptance/support/probe.h"
#include "scripts/acceptance/support/isolated_save.h"

#include <objbase.h>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>

void check_bot_remembered_setup(const std::filesystem::path& save_path);
void check_handicap_remembered_setup(const std::filesystem::path& save_path);
void check_sub_remembered_setup(const std::filesystem::path& save_path);

namespace
{
    using acceptance::require;

    template<class Action> void rejects(Action action, const char* message)
    {
        bool rejected = false;
        try { action(); }
        catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, message);
    }

    const std::string other_sections =
        "\"resolution\":{\"x\":1280,\"y\":720},\"fullscreen\":true,"
        "\"team_palette\":\"pink_green\",\"aim_sensitivity\":4,\"music_volume\":23,\"sfx_volume\":67,"
        "\"view_shake\":false,\"aim_marker\":false,\"reduce_effects\":true,"
        "\"pad_sticks\":[{\"movement_deadzone\":0,\"aim_deadzone\":90},"
        "{\"movement_deadzone\":10,\"aim_deadzone\":35},{\"movement_deadzone\":25,\"aim_deadzone\":55},"
        "{\"movement_deadzone\":-1,\"aim_deadzone\":-1}],"
        "\"records\":[{\"stage\":\"retired\",\"versus_played\":7,\"team_a_wins\":4,"
        "\"team_b_wins\":2,\"draws\":1,\"best_win_percentage\":75,\"practice_played\":3,"
        "\"best_coverage_percentage\":37.5}]";

    const StageList stages{ { "arena", "Arena", "", true },
        { "movement_course", "Movement Course", "", false } };
    const std::array<labrador::ScreenLayout, 4> layouts{ labrador::ScreenLayout::one_player,
        labrador::ScreenLayout::two_player, labrador::ScreenLayout::three_player,
        labrador::ScreenLayout::four_player };
    const std::array<const char*, 4> layout_keys{ "one_player", "two_player", "three_player", "four_player" };
    const std::array<WeaponType, 6> weapons{ WeaponType::sprayer, WeaponType::sniper,
        WeaponType::roller, WeaponType::mister, WeaponType::bucket, WeaponType::umbrella };
    const std::array<const char*, 6> weapon_keys{ "sprayer", "sniper", "roller", "mister", "bucket", "umbrella" };

    Save load(const acceptance::IsolatedSave& directory, const std::string& section,
        const std::string& version = "2")
    {
        directory.write_save("{" + (version.empty() ? "" : "\"save_version\":" + version + ",") +
            other_sections + (section.empty() ? "" : ",\"last_match\":" + section) + "}");
        Save save; SettingsSession save_session(save);
        save_session.load_save_file();
        return save;
    }

    void require_other_sections(const Save& save)
    {
        const auto& play = save.saved_play_settings();
        require(save.resolution() == labrador::ScreenResolution::s_1280_720 && save.fullscreen() &&
            save.team_palette() == TeamColourPair::pink_green && play.aim_sensitivity == 4 &&
            play.music_volume == 23 && play.sfx_volume == 67 && !play.view_shake && !play.aim_marker &&
            play.reduce_effects, "Remembered setup changed independent display/play preferences");
        const std::array<StickSettings, 4> sticks{ StickSettings{0, 90}, StickSettings{10, 35},
            StickSettings{25, 55}, StickSettings{-1, -1} };
        for (size_t slot = 0; slot < sticks.size(); ++slot)
        {
            require(play.sticks[slot].movement_deadzone == sticks[slot].movement_deadzone &&
                play.sticks[slot].aim_deadzone == sticks[slot].aim_deadzone,
                "Remembered setup changed an independent pad profile");
        }
        const StageRecord* record = save.records().find("retired");
        require(save.records().stages().size() == 1 && record != nullptr && record->versus_played == 7 &&
            record->team_a_wins == 4 && record->team_b_wins == 2 && record->draws == 1 &&
            record->best_win_percentage == 75.0f && record->practice_played == 3 &&
            record->best_coverage_percentage == 37.5f, "Remembered setup lost a removed stage's records");
    }

    MatchSetup settings(int count, size_t variant)
    {
        MatchSetup result;
        result.set_player_count(count);
        result.set_screen_layout(layouts[static_cast<size_t>(count - 1)]);
        result.set_stage(variant % 2 == 0 ? "arena" : "movement_course");
        result.set_duration(variant % 2 == 0 ? std::nullopt : std::optional<float>{123.5f});
        result.set_variant(variant % 2 == 0 ? MatchVariant::standard : MatchVariant::endless_paint);
        result.set_best_of(count == 1 ? 1 : std::array<int, 3>{1, 3, 5}[variant % 3]);
        result.begin_input_claims(input_slots::keyboard_and_mouse);
        const std::array<int, 3> slots{2, 0, 3};
        for (int seat = 0; seat < count; ++seat)
        {
            result.set_player_team(seat, (count == 1 ? variant % 2 != 0 : seat % 2 != 0) ?
                PlayerTeam::b : PlayerTeam::a);
            result.set_player_weapon(seat, weapons[(variant + static_cast<size_t>(seat)) % weapons.size()]);
            if (seat != 0) { require(result.claim_input_slot(slots[static_cast<size_t>(seat - 1)]),
                "Cannot prepare explicit sparse fixture devices"); }
        }
        require(result.input_roster_complete(), "Fixture did not claim its complete roster");
        return result;
    }

    bool same(const LastMatchSetup& actual, const LastMatchSetup& expected)
    {
        if (actual.players.size() != expected.players.size() || actual.stage != expected.stage ||
            actual.layout != expected.layout || actual.duration != expected.duration ||
            actual.best_of != expected.best_of || actual.variant != expected.variant) { return false; }
        for (size_t seat = 0; seat < actual.players.size(); ++seat)
        {
            if (actual.players[seat].team != expected.players[seat].team ||
                actual.players[seat].weapon != expected.players[seat].weapon ||
                actual.players[seat].controller != expected.players[seat].controller ||
                actual.players[seat].difficulty != expected.players[seat].difficulty) { return false; }
        }
        return true;
    }

    void require_choices(const LastMatchSetup& actual, const MatchSetup& expected)
    {
        require(actual.players.size() == static_cast<size_t>(expected.player_count()) &&
            actual.stage == expected.stage() && actual.layout == expected.screen_layout() &&
            actual.duration == expected.duration() && actual.best_of == expected.best_of() &&
            actual.variant == expected.variant(),
            "Remembered setup changed concrete match choices");
        for (int seat = 0; seat < expected.player_count(); ++seat)
        {
            require(actual.players[static_cast<size_t>(seat)].team == expected.player_team(seat) &&
                actual.players[static_cast<size_t>(seat)].weapon == expected.player_weapon(seat),
                "Remembered setup reordered seats or changed a concrete team/tool");
        }
    }

    void require_fresh(const MatchSetup& actual)
    {
        require(!actual.input_roster_complete(), "Restored setup retained match readiness");
        for (const auto& player : actual.player_settings())
        {
            require(player.num == -1, "Restored setup silently claimed a saved device");
        }
        for (int slot = 0; slot < input_slots::count; ++slot)
        {
            require(actual.player_index_for_slot(slot) == -1, "Restored setup retained a device assignment");
        }
    }

    void check_round_trips(const acceptance::IsolatedSave& directory)
    {
        require(Save::version >= 2, "Current saves no longer support the remembered setup schema");
        for (int count = 1; count <= 4; ++count)
        {
            for (size_t variant = 0; variant < weapons.size(); ++variant)
            {
                Save save = load(directory, "");
                const auto original = settings(count, variant);
                const LastMatchSetup captured = LastMatchSetup::capture(original);
                require_choices(captured, original);
                require(same(captured.normalised(), captured), "Valid setup normalisation changed choices");
                captured.validate();
                require(save.remember_match_setup_and_save(captured), "Cannot persist remembered setup");
                require(save.last_match_setup() && same(*save.last_match_setup(), captured),
                    "Successful save did not adopt remembered choices in memory");
                require_other_sections(save);

                // Check the public on-disk schema independently of its reader.
                const auto document = labrador::read_json_file(directory.save_path().string().c_str());
                const auto root = document.root();
                const auto section = root.object("last_match");
                const auto players = section.array("players");
                require(root.integer("save_version") == Save::version && players.size() == static_cast<size_t>(count) &&
                    section.string("stage") == original.stage() && section.string("layout") ==
                    layout_keys[static_cast<size_t>(count - 1)] && section.integer("best_of") == original.best_of() &&
                    section.has("duration") == original.duration().has_value(), "Saved setup schema or enum keys drifted");
                if (original.duration()) { require(section.number("duration") == 123.5f,
                    "Saved duration lost its fractional seconds"); }
                require(section.has("variant") == (original.variant() != MatchVariant::standard),
                    "Saved setup must omit Standard and explicitly name Endless paint");
                if (section.has("variant")) { require(section.identifier("variant") == "endless_paint",
                    "Saved match variant did not use its named contract"); }
                for (int seat = 0; seat < count; ++seat)
                {
                    const auto player = players.at(static_cast<size_t>(seat));
                    require(player.string("team") == (original.player_team(seat) == PlayerTeam::a ? "a" : "b") &&
                        player.string("weapon") == weapon_keys[(variant + static_cast<size_t>(seat)) % weapons.size()],
                        "Saved seat used a numeric or incorrect concrete team/tool key");
                    for (const char* key : {"num", "device", "slot", "ready", "confirmed"})
                    {
                        require(!player.has(key), "Save persisted a transient device claim or confirmation");
                    }
                }
                for (const char* key : {"player_count", "claims", "ready", "round", "score", "session"})
                {
                    require(!section.has(key), "Remembered choices included live session state or a second count");
                }

                Save reread; SettingsSession reread_session(reread);
                reread_session.load_save_file();
                require(reread.last_match_setup() && same(*reread.last_match_setup(), captured),
                    "Save reload changed remembered choices");
                require_other_sections(reread);
                std::srand(3491); const int expected_random = std::rand(); std::srand(3491);
                auto restored = reread.last_match_setup()->restore(stages);
                require(std::rand() == expected_random, "Restoring concrete choices consumed gameplay RNG");
                require_choices(LastMatchSetup::capture(restored), original);
                require_fresh(restored);
                restored.begin_input_claims(1);
                require(restored.player_index_for_slot(1) == 0 &&
                    restored.input_roster_complete() == (count == 1), "Fresh setup did not require explicit new joins");
                for (int seat = 1; seat < count; ++seat)
                {
                    require(restored.player_settings()[static_cast<size_t>(seat)].num == -1,
                        "Beginning new setup restored another player's old device");
                }
                require(original.input_roster_complete() &&
                    original.player_index_for_slot(input_slots::keyboard_and_mouse) == 0,
                    "Capture or restore mutated the active input roster");
            }
        }
    }

    const std::string valid_section =
        "{\"players\":[{\"team\":\"b\",\"weapon\":\"bucket\"},{\"team\":\"a\",\"weapon\":\"mister\"}],"
        "\"stage\":\"movement_course\",\"layout\":\"two_player\",\"best_of\":5,\"duration\":45.25}";

    void check_versions_and_sections(const acceptance::IsolatedSave& directory)
    {
        for (const std::string version : {std::string(), std::string("1"), std::string("2"), std::string("8")})
        {
            Save legacy = load(directory, "", version);
            require(!legacy.last_match_setup(), "Save without remembered section gained a remembered match");
            require_other_sections(legacy);
            require(legacy.save_to_file(), "Cannot rewrite legacy save");
            require(directory.save_bytes().rfind("{\"save_version\":" + std::to_string(Save::version) + ",", 0) == 0 &&
                directory.save_bytes().find("\"last_match\"") == std::string::npos,
                "Rewriting absent remembered setup invented choices or wrote an old version");
            Save known = load(directory, valid_section, version);
            require(known.last_match_setup() && known.last_match_setup()->players.size() == 2 &&
                known.last_match_setup()->players[0].team == PlayerTeam::b &&
                known.last_match_setup()->players[0].weapon == WeaponType::bucket &&
                known.last_match_setup()->best_of == 5 && known.last_match_setup()->duration == 45.25f &&
                known.last_match_setup()->variant == MatchVariant::standard,
                "Versioned save discarded a known remembered section");
            require_other_sections(known);
        }
        for (const char* broken : {"null", "false", "7", "\"match\"", "[]", "{}",
            "{\"players\":null}", "{\"players\":{}}", "{\"players\":[]}",
            "{\"players\":[{},{},{},{},{}]}"})
        {
            Save save = load(directory, broken);
            require(!save.last_match_setup(), "Malformed whole remembered section produced a roster");
            require_other_sections(save);
        }
        // A bad independent section must not discard valid remembered choices.
        directory.write_save("{\"save_version\":2,\"records\":true,\"resolution\":false,"
            "\"aim_sensitivity\":\"bad\",\"last_match\":" + valid_section + "}");
        Save independent; SettingsSession independent_session(independent);
        independent_session.load_save_file();
        require(independent.last_match_setup() && independent.last_match_setup()->stage == "movement_course" &&
            independent.last_match_setup()->best_of == 5 && independent.records().stages().empty(),
            "Broken preferences or records discarded remembered setup");
    }

    void check_defensive_restore(const acceptance::IsolatedSave& directory)
    {
        for (const char* team : {"\"b\"", "\"a\"", "\"missing\"", "null", "4"})
        {
            Save save = load(directory, std::string("{\"players\":[{\"team\":") + team +
                ",\"weapon\":\"sniper\"}],\"stage\":\"retired\",\"layout\":\"four_player\",\"best_of\":5}");
            require(save.last_match_setup().has_value(), "A bad individual field discarded a valid-size roster");
            const auto restored = save.last_match_setup()->restore(stages);
            require(restored.player_team(0) == (std::string(team) == "\"b\"" ? PlayerTeam::b : PlayerTeam::a) &&
                restored.player_weapon(0) == WeaponType::sniper && restored.best_of() == 1 &&
                restored.screen_layout() == labrador::ScreenLayout::one_player && restored.stage() == "arena" &&
                !restored.duration(), "Solo recovery failed to preserve B or normalise stale choices");
            require_fresh(restored);
        }
        for (const char* entries : {"null,\"seat\",7,{}",
            "{\"team\":\"a\",\"weapon\":\"random_primary\"},{\"team\":\"a\",\"weapon\":\"grenade_std\"},"
            "{\"team\":\"a\",\"weapon\":\"none\"},{\"team\":\"a\",\"weapon\":999}"})
        {
            Save save = load(directory, std::string("{\"players\":[") + entries +
                "],\"stage\":\"movement_course\",\"layout\":\"bogus\",\"best_of\":2,\"duration\":-1}");
            require(save.last_match_setup().has_value(), "Invalid seat fields discarded a recoverable roster");
            const auto restored = save.last_match_setup()->restore(stages);
            require(restored.player_count() == 4 && restored.screen_layout() == labrador::ScreenLayout::four_player &&
                restored.best_of() == 1 && !restored.duration() && restored.stage() == "movement_course",
                "Multiplayer recovery changed count/stage or retained invalid optional fields");
            for (int seat = 0; seat < 4; ++seat)
            {
                require(restored.player_team(seat) == (seat % 2 == 0 ? PlayerTeam::a : PlayerTeam::b) &&
                    restored.player_weapon(seat) == WeaponType::sprayer,
                    "Invalid or one-sided multiplayer choices did not recover usable teams/tools");
            }
            require_fresh(restored);
        }
        for (const char* duration : {"0", "-0.5", "1e100", "null", "\"45\"", "true", "[]"})
        {
            Save save = load(directory, std::string("{\"players\":[{}],\"duration\":") + duration + "}");
            require(save.last_match_setup() && !save.last_match_setup()->restore(stages).duration(),
                "Invalid duration survived recovery or discarded the roster");
        }
        for (const char* variant : {"\"roulette\"", "\"\"", "null", "true", "1", "[]", "{}"})
        {
            Save save = load(directory, std::string("{\"players\":[{\"weapon\":\"bucket\"}],\"variant\":") +
                variant + "}");
            require(save.last_match_setup() && save.last_match_setup()->variant == MatchVariant::standard &&
                save.last_match_setup()->players[0].weapon == WeaponType::bucket,
                "Invalid match variant discarded the roster or changed independent choices");
            require_other_sections(save);
        }
        for (const char* best_of : {"0", "-1", "2", "7", "1.5", "null", "\"3\""})
        {
            Save save = load(directory, std::string("{\"players\":[{\"team\":\"a\"},{\"team\":\"b\"}],\"best_of\":") +
                best_of + "}");
            require(save.last_match_setup() && save.last_match_setup()->restore(stages).best_of() == 1,
                "Invalid multiplayer series length survived recovery");
        }
        for (const char* stage : {"null", "7", "\"\"", "\"removed\""})
        {
            Save save = load(directory, std::string("{\"players\":[{}],\"stage\":") + stage + "}");
            require(save.last_match_setup() && save.last_match_setup()->restore(stages).stage() == "arena",
                "Invalid stage did not select the manifest's first entry");
        }
        auto raw = LastMatchSetup::capture(settings(3, 3));
        raw.players[0].team = PlayerTeam::none;
        raw.players[1].weapon = WeaponType::random_primary;
        raw.layout = static_cast<labrador::ScreenLayout>(-1);
        raw.duration = std::numeric_limits<float>::quiet_NaN();
        raw.best_of = 4;
        raw.variant = static_cast<MatchVariant>(-1);
        raw.stage = "removed";
        std::srand(7723); const int expected_random = std::rand(); std::srand(7723);
        const auto restored = raw.restore(stages);
        require(std::rand() == expected_random, "Repairing a stale setup consumed gameplay RNG");
        require(restored.player_team(0) == PlayerTeam::a && restored.player_team(1) == PlayerTeam::b &&
            restored.player_team(2) == PlayerTeam::a && restored.player_weapon(1) == WeaponType::sprayer &&
            restored.screen_layout() == labrador::ScreenLayout::three_player && restored.best_of() == 1 &&
            !restored.duration() && restored.stage() == "arena" && restored.variant() == MatchVariant::standard,
            "Restore did not defensively normalise direct aggregate data");
        require_fresh(restored);
        rejects([&] { raw.restore({}); }, "Empty stage catalogue was accepted");
        for (size_t count : {size_t{0}, size_t{5}})
        {
            auto invalid_count = raw; invalid_count.players.resize(count);
            rejects([&] { invalid_count.normalised(); }, "Invalid aggregate count was silently normalised");
            rejects([&] { invalid_count.restore(stages); }, "Invalid aggregate count was restored");
        }
        auto asymmetric = LastMatchSetup::capture(settings(4, 2));
        asymmetric.players[1].team = PlayerTeam::a;
        asymmetric.players[3].team = PlayerTeam::b;
        require(same(LastMatchSetup::capture(asymmetric.restore(stages)), asymmetric),
            "Restore rebalanced an intentional valid three-versus-one roster");
        Save transient = load(directory,
            "{\"players\":[{\"team\":\"b\",\"weapon\":\"roller\",\"num\":4,\"ready\":true}],"
            "\"stage\":\"arena\",\"layout\":\"one_player\",\"claims\":[4],\"score\":99,\"round\":3}");
        require(transient.last_match_setup().has_value(), "Unknown transient fields discarded concrete choices");
        require_fresh(transient.last_match_setup()->restore(stages));
    }

    void check_validation(const acceptance::IsolatedSave& directory)
    {
        MatchSetup selected;
        require(selected.variant() == MatchVariant::standard, "A fresh setup changed the standard match policy");
        selected.set_variant(MatchVariant::endless_paint);
        for (const MatchVariant bad : { static_cast<MatchVariant>(-1), static_cast<MatchVariant>(2) })
        {
            rejects([&] { selected.set_variant(bad); }, "An unknown named match variant was accepted");
            require(selected.variant() == MatchVariant::endless_paint, "Refused variant changed selected setup");
        }
        MatchSetup copied = selected;
        copied.set_player_count(4); copied.begin_input_claims(0); copied.set_best_of(5);
        require(copied.variant() == MatchVariant::endless_paint && selected.variant() == MatchVariant::endless_paint,
            "Copying or completing setup dropped the chosen match variant");
        Save save = load(directory, valid_section);
        const LastMatchSetup before = *save.last_match_setup();
        const std::string bytes = directory.save_bytes();
        const auto invalid = [&](LastMatchSetup candidate)
        {
            rejects([&] { candidate.validate(); }, "Invalid remembered aggregate passed validation");
            rejects([&] { save.remember_match_setup_and_save(candidate); }, "Invalid remembered aggregate was saved");
            require(save.last_match_setup() && same(*save.last_match_setup(), before) &&
                directory.save_bytes() == bytes && !directory.temporary_left(),
                "Rejected remembered setup changed memory, bytes or staging files");
        };
        auto candidate = before; candidate.players.clear(); invalid(candidate);
        candidate = before; candidate.players.resize(5); invalid(candidate);
        candidate = before; candidate.stage.clear(); invalid(candidate);
        candidate = before; candidate.stage = std::string("arena\0alias", 11); invalid(candidate);
        candidate = before; candidate.players[0].team = PlayerTeam::none; invalid(candidate);
        candidate = before; candidate.players[0].team = static_cast<PlayerTeam>(999); invalid(candidate);
        candidate = before; candidate.players[1].team = PlayerTeam::b; invalid(candidate);
        for (WeaponType weapon : {WeaponType::random_primary,
            WeaponType::none, static_cast<WeaponType>(999)})
        {
            candidate = before; candidate.players[0].weapon = weapon; invalid(candidate);
        }
        candidate = before; candidate.layout = labrador::ScreenLayout::four_player; invalid(candidate);
        candidate = before; candidate.layout = static_cast<labrador::ScreenLayout>(-1); invalid(candidate);
        candidate = before; candidate.variant = static_cast<MatchVariant>(-1); invalid(candidate);
        for (int best_of : {0, 2, 7}) { candidate = before; candidate.best_of = best_of; invalid(candidate); }
        candidate = LastMatchSetup::capture(settings(1, 1)); candidate.best_of = 3; invalid(candidate);
        for (float duration : {0.0f, -1.0f, std::numeric_limits<float>::infinity(),
            std::numeric_limits<float>::quiet_NaN()})
        {
            candidate = before; candidate.duration = duration; invalid(candidate);
        }
        rejects([] { LastMatchSetup::capture(MatchSetup{}); }, "An unresolved empty menu was captured");
        auto menu = settings(2, 1); menu.set_stage("");
        rejects([&] { LastMatchSetup::capture(menu); }, "An unresolved stage was captured");
        menu = settings(2, 1); menu.set_player_team(1, PlayerTeam::none);
        rejects([&] { LastMatchSetup::capture(menu); }, "An unresolved team was captured");
        menu = settings(2, 1); menu.set_player_weapon(0, WeaponType::random_primary);
        rejects([&] { LastMatchSetup::capture(menu); }, "An unresolved random tool was captured");
        menu = settings(2, 1); menu.set_screen_layout(labrador::ScreenLayout::one_player);
        rejects([&] { LastMatchSetup::capture(menu); }, "A mismatched layout was captured");
        require(directory.save_bytes() == bytes, "Capture validation wrote to the save");
    }

    // The save's temporary is uniquely named (replace_file_atomically), so
    // the failure is the replacing move, refused by a lock on the old save.
    void check_failures_and_independence(const acceptance::IsolatedSave& directory)
    {
        {
            Save save = load(directory, valid_section);
            const auto old = *save.last_match_setup();
            const std::string bytes = directory.save_bytes();
            const auto active = settings(4, 4);
            const auto proposed = LastMatchSetup::capture(active);
            {
                acceptance::ReplacementLock lock(directory.save_path());
                require(lock.hold(), "Cannot lock private save replacement");
                require(!save.remember_match_setup_and_save(proposed), "Locked save replacement unexpectedly succeeded");
            }
            require(save.last_match_setup() && same(*save.last_match_setup(), old) && directory.save_bytes() == bytes &&
                !directory.temporary_left(),
                "Failed remembered save changed old memory/bytes or left a temporary file");
            require_other_sections(save);
            require(active.input_roster_complete() && active.player_index_for_slot(2) == 1 &&
                active.stage() == "arena", "Failed persistence mutated the active match setup");
            Save old_disk; SettingsSession old_disk_session(old_disk);
            old_disk_session.load_save_file();
            require(old_disk.last_match_setup() && same(*old_disk.last_match_setup(), old),
                "Failed remembered write damaged the reloadable previous setup");
            require(save.remember_match_setup_and_save(proposed), "Remembered save did not recover after releasing blocker");
            require(save.last_match_setup() && same(*save.last_match_setup(), proposed), "Successful retry kept old memory");
            Save retry; SettingsSession retry_session(retry);
            retry_session.load_save_file();
            require(retry.last_match_setup() && same(*retry.last_match_setup(), proposed), "Successful retry did not persist");
            require_other_sections(retry);
        }
        Save save = load(directory, valid_section); SettingsSession save_session(save);
        const auto remembered = *save.last_match_setup();
        auto play = save_session.play_settings(); play.music_volume = 81; play.sticks[2] = {35, 75};
        require(save_session.set_play_settings_and_save(play) &&
            save.set_display_settings_and_save(labrador::ScreenResolution::s_3840_2160, false, TeamColourPair::blue_orange),
            "Cannot persist independent preference changes");
        LevelEndInfo result; result.total_area = 200.0f; result.team_a_area = 150.0f; result.team_b_area = 50.0f;
        require(save.record_result_and_save("new_stage", result).recorded, "Cannot add independent stage record");
        Save reread; SettingsSession reread_session(reread);
        reread_session.load_save_file();
        require(reread.last_match_setup() && same(*reread.last_match_setup(), remembered) &&
            reread.resolution() == labrador::ScreenResolution::s_3840_2160 && !reread.fullscreen() &&
            reread.team_palette() == TeamColourPair::blue_orange && reread_session.play_settings().music_volume == 81 &&
            reread_session.play_settings().sticks[2].movement_deadzone == 35 &&
            reread_session.play_settings().sticks[2].aim_deadzone == 75 && reread.records().find("retired") != nullptr &&
            reread.records().find("new_stage") != nullptr && reread.records().find("new_stage")->team_a_wins == 1,
            "Independent section saves overwrote remembered setup or each other");
    }
}

int main(int argc, char** /*argv*/)
{
    return acceptance::run_probe("remembered setup", [&]
    {
        require(argc == 2, "Usage: remembered_setup.exe <staged content directory>");
        const acceptance::IsolatedSave directory(L"remembered-setup");
        check_round_trips(directory);
        check_versions_and_sections(directory);
        check_defensive_restore(directory);
        check_validation(directory);
        check_failures_and_independence(directory);
        check_bot_remembered_setup(directory.save_path());
        check_handicap_remembered_setup(directory.save_path());
        check_sub_remembered_setup(directory.save_path());
        std::cout << "PASS remembered setup: all 1-4 seat layouts/six tools, concrete schema, solo B, fresh claims, "
            "deterministic stage fallback/no RNG, legacy/newer/independent sections, malformed recovery, "
            "strict capture/save validation, actual staged-write/replacement failures, unchanged bytes/memory and retry; "
            "mixed bot rosters/all difficulties, human-only views, metadata recovery and legacy human defaults; "
            "per-seat handicaps round-trip, recover to none and are refused unresolved; "
            "per-seat subs round-trip, recover to the grenade and are refused unresolved; "
            "GUID-isolated profile, no window/device\n";
        return 0;
    });
}
