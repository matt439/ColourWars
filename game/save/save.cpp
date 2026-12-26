#include "game/pch.h"
#include "game/save/save.h"
#include "game/save/atomic_file.h"
#include "game/save/play_settings_json.h"
#include "engine/assets/json.h"
#include "engine/core/file_path.h"
#include "engine/math/vector2i.h"
#include "engine/render/resolution_manager.h"
#include "game/directory_consts.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <system_error>
#include <array>
#include <cmath>
#include <optional>
using namespace directory_consts;
using namespace labrador;

namespace
{
    ScreenResolution convert_ivec_to_resolution(const Vector2I& vec)
    {
        ResolutionManager manager;
        for (int index = 0; index <= static_cast<int>(ScreenResolution::max); ++index)
        {
            const auto preset = static_cast<ScreenResolution>(index);
            manager.set_resolution(preset);
            if (manager.resolution_ivec() == vec)
            {
                return preset;
            }
        }
        return SaveData{}.resolution;
    }

    Vector2I convert_resolution_to_ivec(ScreenResolution resolution)
    {
        const int index = static_cast<int>(resolution);
        if (index < 0 || index > static_cast<int>(ScreenResolution::max))
        {
            return { -1, -1 };
        }
        try
        {
            ResolutionManager manager;
            manager.set_resolution(resolution);
            return manager.resolution_ivec();
        }
        catch (const std::invalid_argument&)
        {
            return { -1, -1 };
        }
    }

    // Resolution, window mode and team palette: flat root keys since version 0.
    // Vsync joined them in version 6.
    class DisplaySection final : public SaveSection
    {
    public:
        const char* key() const override { return "display"; }

        void reset(SaveData& data) const override
        {
            const SaveData defaults;
            data.resolution = defaults.resolution;
            data.fullscreen = defaults.fullscreen;
            data.team_palette = defaults.team_palette;
            data.vsync = defaults.vsync;
        }

        void read(const JsonValue& root, SaveData& data) const override
        {
            // Recover invalid or missing settings independently so one bad
            // field does not reset the other preferences.
            try
            {
                const JsonValue resolution = root.object("resolution");
                data.resolution = convert_ivec_to_resolution(
                    Vector2I(resolution.integer("x"), resolution.integer("y")));
            }
            catch (const std::runtime_error&)
            {
            }

            try
            {
                data.fullscreen = root.boolean("fullscreen");
            }
            catch (const std::runtime_error&)
            {
            }

            try
            {
                if (root.has("vsync"))
                {
                    data.vsync = root.boolean("vsync");
                }
            }
            catch (const std::runtime_error&)
            {
            }

            try
            {
                const std::string palette = root.string("team_palette");
                for (int value = static_cast<int>(TeamColourPair::random);
                    value < static_cast<int>(TeamColourPair::count); ++value)
                {
                    const TeamColourPair pair = static_cast<TeamColourPair>(value);
                    if (palette == TeamColourTools::palette_key(pair))
                    {
                        data.team_palette = pair;
                        break;
                    }
                }
            }
            catch (const std::runtime_error&)
            {
            }
        }

        void write(SaveWriter& writer, const SaveData& data) const override
        {
            const Vector2I resolution = convert_resolution_to_ivec(data.resolution);
            writer.key("resolution");
            writer.begin_object();
            writer.key("x");
            writer.integer(resolution.x);
            writer.key("y");
            writer.integer(resolution.y);
            writer.end_object();
            writer.key("fullscreen");
            writer.boolean(data.fullscreen);
            writer.key("team_palette");
            writer.string(TeamColourTools::palette_key(data.team_palette));
            writer.key("vsync");
            writer.boolean(data.vsync);
        }
    };

    // Aim, volumes, per-pad sticks and comfort switches: flat root keys too.
    class PlaySection final : public SaveSection
    {
    public:
        const char* key() const override { return "play"; }

        void reset(SaveData& data) const override
        {
            data.play = PlaySettings();
        }

        void read(const JsonValue& root, SaveData& data) const override
        {
            const auto read_preference = [&root](const char* key, int minimum,
                int maximum, int& destination)
            {
                try
                {
                    const int value = root.integer(key);
                    if (value >= minimum && value <= maximum)
                    {
                        destination = value;
                    }
                }
                catch (const std::runtime_error&)
                {
                }
            };
            read_preference("aim_sensitivity", PlaySettings::min_aim_sensitivity,
                PlaySettings::max_aim_sensitivity, data.play.aim_sensitivity);
            read_preference("music_volume", 0, PlaySettings::max_volume, data.play.music_volume);
            read_preference("sfx_volume", 0, PlaySettings::max_volume, data.play.sfx_volume);

            // Each saved profile belongs to its gamepad slot. Missing legacy profiles
            // inherit the authored movement and the existing shared aim preference.
            // Recover each field independently, including malformed array entries.
            try
            {
                const JsonValue profiles = root.array("pad_sticks");
                const size_t count = std::min(profiles.size(), data.play.sticks.size());
                for (size_t slot = 0; slot < count; ++slot)
                {
                    read_stick_settings(profiles.at(slot), data.play.sticks[slot]);
                }
            }
            catch (const std::runtime_error&)
            {
            }

            // Physical-slot association matches pad_sticks. Each missing or
            // malformed entry independently retains its default On value.
            try
            {
                const JsonValue slots = root.array("pad_rumble");
                const size_t count = std::min(slots.size(), data.play.pad_rumble.size());
                for (size_t slot = 0; slot < count; ++slot)
                {
                    try { data.play.pad_rumble[slot] = slots.at(slot).boolean("enabled"); }
                    catch (const std::runtime_error&) {}
                }
            }
            catch (const std::runtime_error&) {}

            // Per-slot comfort overrides, also by physical slot. A missing or
            // unknown entry keeps following the shared switch.
            try
            {
                const JsonValue slots = root.array("pad_comfort");
                const size_t count = std::min(slots.size(), data.play.pad_comfort.size());
                for (size_t slot = 0; slot < count; ++slot)
                {
                    read_seat_comfort(slots.at(slot), data.play.pad_comfort[slot]);
                }
            }
            catch (const std::runtime_error&) {}

            const auto read_switch = [&root](const char* key, bool& destination)
            {
                try
                {
                    destination = root.boolean(key);
                }
                catch (const std::runtime_error&)
                {
                }
            };
            read_switch("view_shake", data.play.view_shake);
            read_switch("aim_marker", data.play.aim_marker);
            read_switch("reduce_effects", data.play.reduce_effects);
            read_switch("crt_monitor", data.play.crt_monitor);
        }

        void write(SaveWriter& writer, const SaveData& data) const override
        {
            writer.key("aim_sensitivity");
            writer.integer(data.play.aim_sensitivity);
            writer.key("pad_sticks");
            writer.begin_array();
            for (const StickSettings& settings : data.play.sticks)
            {
                writer.begin_object();
                write_stick_settings(writer, settings);
                writer.end_object();
            }
            writer.end_array();
            writer.key("pad_rumble");
            writer.begin_array();
            for (const bool enabled : data.play.pad_rumble)
            {
                writer.begin_object();
                writer.key("enabled");
                writer.boolean(enabled);
                writer.end_object();
            }
            writer.end_array();
            writer.key("pad_comfort");
            writer.begin_array();
            for (const SeatComfort& comfort : data.play.pad_comfort)
            {
                writer.begin_object();
                write_seat_comfort(writer, comfort);
                writer.end_object();
            }
            writer.end_array();
            writer.key("music_volume");
            writer.integer(data.play.music_volume);
            writer.key("sfx_volume");
            writer.integer(data.play.sfx_volume);
            writer.key("view_shake");
            writer.boolean(data.play.view_shake);
            writer.key("aim_marker");
            writer.boolean(data.play.aim_marker);
            writer.key("reduce_effects");
            writer.boolean(data.play.reduce_effects);
            writer.key("crt_monitor");
            writer.boolean(data.play.crt_monitor);
        }
    };

    // Every section, in the order the file is written. Sections hold no state,
    // so one shared list serves every Save and Save stays copyable.
    const std::array<const SaveSection*, 6>& save_sections()
    {
        static const DisplaySection display;
        static const PlaySection play;
        static const MatchRecordsSection records;
        static const LastMatchSetupSection last_match;
        static const InputBindingsSection input_bindings;
        static const PlayerProfilesSection profiles;
        static const std::array<const SaveSection*, 6> sections{
            &display, &play, &records, &last_match, &input_bindings, &profiles };
        return sections;
    }

    class FileSaveWriter final : public SaveWriter
    {
    public:
        explicit FileSaveWriter(JsonWriter& writer) : writer_(writer) {}
        void key(const char* name) override { this->writer_.key(name); }
        void integer(int value) override { this->writer_.integer(value); }
        void number(float value) override
        {
            // JSON has no NaN or infinity; a section never writes one, and a
            // zero keeps the document parseable if one ever does.
            this->writer_.number(std::isfinite(value) ? static_cast<double>(value) : 0.0);
        }
        void boolean(bool value) override { this->writer_.boolean(value); }
        void string(const std::string& value) override { this->writer_.string(value); }
        void begin_object() override { this->writer_.begin_object(); }
        void end_object() override { this->writer_.end_object(); }
        void begin_array() override { this->writer_.begin_array(); }
        void end_array() override { this->writer_.end_array(); }
    private:
        JsonWriter& writer_;
    };

    // Copies the save beside itself as save_data.<tag>-<n>.json, taking the
    // first free n. copy_file never replaces an existing file, so an earlier
    // copy is never lost. Returns the copy, or nothing with `ec` saying why.
    // Guard save reads and backup copies against oversized/corrupt local files.
    constexpr std::uintmax_t max_save_file_bytes = 8u * 1024u * 1024u;

    std::optional<std::filesystem::path> copy_save_aside(const std::filesystem::path& save,
        const wchar_t* tag, std::error_code& ec)
    {
        ec.clear();
        const std::uintmax_t size = std::filesystem::file_size(save, ec);
        if (ec) { return std::nullopt; }
        if (size > max_save_file_bytes)
        {
            ec = std::make_error_code(std::errc::file_too_large);
            return std::nullopt;
        }
        for (int copy = 1; copy <= 999; ++copy)
        {
            const std::filesystem::path aside = save.parent_path() / (save.stem().wstring() +
                L"." + tag + L"-" + std::to_wstring(copy) + save.extension().wstring());
            if (std::filesystem::copy_file(save, aside, std::filesystem::copy_options::none, ec))
            {
                return aside;
            }
            if (ec != std::errc::file_exists) { return std::nullopt; }
        }
        return std::nullopt;
    }

    // Copies a save that will not load to save_data.unreadable-<n>.json beside
    // it. Best effort: a failure is reported and the caller keeps its defaults
    // either way.
    void keep_unreadable_save(const std::filesystem::path& save, const char* cause)
    {
        const std::string from = path_to_utf8(save);
        std::error_code ec;
        if (const auto aside = copy_save_aside(save, L"unreadable", ec))
        {
            fprintf(stderr, "save: %s could not be read (%s); kept a copy at %s and started from defaults.\n",
                from.c_str(), cause, path_to_utf8(*aside).c_str());
            return;
        }
        fprintf(stderr, "save: %s could not be read (%s) and could not be copied aside (%s); started from defaults.\n",
            from.c_str(), cause, ec ? ec.message().c_str() : "no free copy name");
    }

    // Copies a save from a newer build to save_data.newer-<n>.json beside it
    // before this build's first write drops what it does not know (REV#5).
    // Best effort, like keep_unreadable_save: a failed copy is reported and
    // the write goes ahead, since refusing it would leave every later setting
    // unsaved.
    bool keep_newer_save(const std::filesystem::path& save, int saved_version)
    {
        const std::string from = path_to_utf8(save);
        std::error_code ec;
        if (const auto aside = copy_save_aside(save, L"newer", ec))
        {
            fprintf(stderr, "save: %s is save_version %d; kept a copy at %s before writing version %d.\n",
                from.c_str(), saved_version, path_to_utf8(*aside).c_str(), Save::version);
            return true;
        }
        fprintf(stderr, "save: %s is save_version %d and could not be copied aside (%s); "
            "writing version %d drops what this build does not know.\n",
            from.c_str(), saved_version, ec ? ec.message().c_str() : "no free copy name", Save::version);
        return false;
    }

    // The player's own stages folder, made on a save write so the player never
    // has to create it (FTR#14). Best effort and silent: the stage scan already
    // treats a missing folder as no stages, and the editor creates it on save.
    void ensure_user_stage_directory()
    {
        std::error_code ignored;
        std::filesystem::create_directories(path_from_utf8(user_stage_directory()), ignored);
    }
}

SaveData Save::load_from_json(const char* json_path, int& saved_version) const
{
    std::error_code size_error;
    const std::uintmax_t file_bytes = std::filesystem::file_size(path_from_utf8(json_path), size_error);
    if (!size_error && file_bytes > max_save_file_bytes)
    {
        throw std::runtime_error("Save file exceeds the maximum supported size.");
    }
    const JsonDocument document = read_json_file(json_path);
    const JsonValue root = document.root();

    // A file this build cannot have written still loads what it knows. The
    // next save copies it aside, then writes this version without the newer
    // sections.
    // Validate that the root is an object before swallowing version-field errors,
    // so non-object JSON triggers keep_unreadable_save() in load_save_file().
    const bool has_version = root.has("save_version");
    saved_version = 0;
    try
    {
        const int saved = has_version ? root.integer("save_version") : 0;
        if (saved > Save::version)
        {
            saved_version = saved;
            fprintf(stderr, "save: %s is save_version %d; this build writes %d and "
                "will copy it aside before its next save drops what it does not know.\n",
                json_path, saved, Save::version);
        }
    }
    catch (const std::runtime_error&)
    {
    }

    auto data = SaveData();
    // One malformed section resets only itself, and says so: the next write
    // replaces what it held with the defaults.
    for (const SaveSection* section : save_sections())
    {
        try
        {
            section->read(root, data);
        }
        catch (const std::exception& error)
        {
            std::fprintf(stderr, "save: %s section \"%s\" could not be read (%s); "
                "it starts from defaults.\n", json_path, section->key(), error.what());
            section->reset(data);
        }
    }
    return data;
}
Save::Save(ScreenResolution initial_resolution, bool initial_fullscreen,
    bool initial_reduce_effects)
{
    if (convert_resolution_to_ivec(initial_resolution).x <= 0)
    {
        throw std::invalid_argument("Invalid initial display resolution");
    }
    this->initial_defaults_.resolution = initial_resolution;
    this->initial_defaults_.fullscreen = initial_fullscreen;
    this->initial_defaults_.play.reduce_effects = initial_reduce_effects;
    this->save_data_ = this->initial_defaults_;
}

// Only a file that is not there is missing. One that is there but will not
// open (locked, denied) must reach the reader and be kept aside, not be
// replaced with defaults, so a failed query counts as present too.
bool Save::file_exists(const std::string& path)
{
    std::error_code ec;
    const bool present = std::filesystem::exists(path_from_utf8(path), ec);
    return present || ec;
}
void Save::load_save_file()
{
    this->first_run_ = false;
    this->newer_save_version_ = 0;
    const std::string path = save_file_path();

    if (!file_exists(path))
    {
        // If there is no per-user save, try the executable-relative legacy
        // save before writing defaults. The legacy file is left intact.
        const std::string legacy = legacy_save_file_path();
        const bool has_legacy = file_exists(legacy);
        this->first_run_ = !has_legacy;
        if (has_legacy)
        {
            try
            {
                // Nothing writes to the legacy path, so a newer one needs no
                // copy either.
                int ignored_version = 0;
                this->save_data_ = this->load_from_json(legacy.c_str(), ignored_version);
            }
            catch (const std::exception& error)
            {
                // Nothing writes to the legacy path, so it needs no copy;
                // say so like every other read failure.
                fprintf(stderr, "save: legacy save %s could not be read (%s); it was left in "
                    "place and the settings start from defaults.\n", legacy.c_str(), error.what());
                this->save_data_ = SaveData();
            }
        }
        else
        {
            this->save_data_ = this->initial_defaults_;
        }

        // The first save runs at startup, before any page could show a status
        // line (Options and Controls report their own failed saves), so a
        // dialog reports it.
        if (!this->save_to_file())
        {
            const std::wstring message = L"Could not write " +
                path_from_utf8(path).wstring() +
                L".\nYour settings will not be remembered.";
            MessageBoxW(nullptr, message.c_str(), L"ColourWars - save failure",
                MB_OK | MB_ICONWARNING);
        }
        return;
    }

    try
    {
        int saved_version = 0;
        this->save_data_ = this->load_from_json(path.c_str(), saved_version);
        this->newer_save_version_ = saved_version;
    }
    catch (const std::exception& error)
    {
        // Unreadable or corrupt saves use defaults; a later settings change retries saving.
        // The next write would replace the file, so keep a copy of it first.
        keep_unreadable_save(path_from_utf8(path), error.what());
        this->save_data_ = SaveData();
    }
}

bool Save::first_run() const { return this->first_run_; }

bool Save::write_save_file(const SaveData& data) const
{
    JsonWriter json(false);
    FileSaveWriter writer(json);
    json.begin_object();
    writer.key("save_version");
    writer.integer(Save::version);
    for (const SaveSection* section : save_sections())
    {
        section->write(writer, data);
    }
    json.end_object();
    const std::string serialized = json.finish();

    const std::filesystem::path path = path_from_utf8(save_file_path());
    if (this->newer_save_version_ > Save::version)
    {
        // Once per load: if copying aside succeeds, avoid duplicate backups on
        // later retries; if both backup and write fail, keep the flag so the
        // next retry backs up the untouched newer file first.
        if (keep_newer_save(path, this->newer_save_version_))
        {
            this->newer_save_version_ = 0;
        }
    }
    // A failed write leaves the existing settings as they were.
    if (!replace_file_atomically(path, serialized))
    {
        return false;
    }
    this->newer_save_version_ = 0;
    ensure_user_stage_directory();
    return true;
}

bool Save::save_to_file() const
{
    auto start = std::chrono::system_clock::now();
    auto legacy_start = std::chrono::system_clock::to_time_t(start);
    // ctime_s includes a trailing newline.
    char buffer[30] = {};
    if (ctime_s(buffer, sizeof(buffer), &legacy_start) != 0)
    {
        buffer[0] = '\0';
    }
    std::cout << buffer << "Saving...\n";
    if (write_save_file(this->save_data_))
    {
		std::cout << "Save was successful.\n";
        return true;
	}

    // The caller owns visible feedback; settings remain active in memory.
    const std::string message = "Could not write " + save_file_path() +
        ".\nYour settings will not be remembered.";
    fprintf(stderr, "save failure: %s\n", message.c_str());
    return false;
}

bool Save::set_display_settings_and_save(ScreenResolution resolution,
    bool fullscreen, TeamColourPair palette)
{
    return this->set_display_settings_and_save(resolution, fullscreen, palette,
        this->save_data_.vsync);
}

bool Save::set_display_settings_and_save(ScreenResolution resolution,
    bool fullscreen, TeamColourPair palette, bool vsync)
{
    // Validate the whole selection before changing any active preference.
    if (convert_resolution_to_ivec(resolution).x <= 0)
    {
        throw std::invalid_argument("Invalid display resolution");
    }
    std::ignore = TeamColourTools::palette_key(palette); // Throws for no palette.
    this->save_data_.resolution = resolution;
    this->save_data_.fullscreen = fullscreen;
    this->save_data_.team_palette = palette;
    this->save_data_.vsync = vsync;
    return this->save_to_file();
}

SaveData Save::save_data() const
{
	return this->save_data_;
}

ScreenResolution Save::resolution() const
{
	return this->save_data_.resolution;
}

bool Save::fullscreen() const
{
	return this->save_data_.fullscreen;
}

TeamColourPair Save::team_palette() const
{
    return this->save_data_.team_palette;
}

bool Save::vsync() const
{
    return this->save_data_.vsync;
}

const MatchRecords& Save::records() const
{
    return this->save_data_.records;
}

RecordOutcome Save::record_result_and_save(const std::string& stage,
    const LevelEndInfo& result)
{
    const RecordOutcome outcome = this->save_data_.records.add(stage, result);
    if (outcome.recorded)
    {
        // save_to_file already reports a failure on stderr; the results
        // still show the record, which stays for the rest of this run.
        std::ignore = this->save_to_file();
    }
    return outcome;
}

const std::optional<LastMatchSetup>& Save::last_match_setup() const
{
    return this->save_data_.last_match;
}

bool Save::remember_match_setup_and_save(const LastMatchSetup& setup)
{
    setup.validate();
    SaveData candidate = this->save_data_;
    candidate.last_match = setup;
    if (!this->write_save_file(candidate))
    {
        fprintf(stderr, "save failure: Could not write %s.\n"
            "The previous remembered match setup is unchanged.\n",
            save_file_path().c_str());
        return false;
    }
    // Only this section changes. Other active preferences and record objects
    // keep their existing semantics and identity for their borrowers.
    this->save_data_.last_match.swap(candidate.last_match);
    return true;
}
