#pragma once

#include "engine/render/screen_resolution.h"
#include "game/objects/team_colour.h"
#include "game/config/play_settings.h"
#include "game/save/match_records.h"
#include "game/save/last_match_setup.h"
#include "game/input/input_bindings.h"
#include "game/save/player_profiles.h"

struct SaveData
{
	// Default to the menus' 1920x1080 design resolution.
	labrador::ScreenResolution resolution = labrador::ScreenResolution::s_1920_1080;
	bool fullscreen = false;
	TeamColourPair team_palette = TeamColourPair::random;
	// Whether presenting waits for the display. Gameplay steps at
	// simulation::simulation_hz either way; off trades tearing or extra frames for latency.
	bool vsync = true;
	PlaySettings play;
	InputBindings input_bindings;
	MatchRecords records;
	std::optional<LastMatchSetup> last_match;
	PlayerProfiles profiles;
};

// The per-user save file. Its content is a list of SaveSection objects read
// from and written to one root object; "save_version" names the layout.
class Save
{
public:
	// 0 is the original flat file with no version key. 1 adds the version key
	// and nested sections ("records") beside the same flat preference keys.
	// 2 adds the independent nested "last_match" setup; older saves omit it.
	// 3 adds independent keyboard Jump preferences under "input_bindings".
	// Its optional "pads" array adds per-slot Jump/Shoot/Pause controls; absent
	// entries keep the defaults. An older "pad_jump" face-button array is still
	// read when "pads" is absent, without changing version-3 meanings.
	// 4 adds the independent "profiles" list; older saves have none.
	// 5 adds "last_match.stage_rule", the series stage rule, written only when
	// it is not the default. The default became Rotate on 2026-11-05 without a
	// version change: every save without the key, older ones included, reads
	// as Rotate, and Same is now written explicitly.
	// 6 adds the flat "vsync" preference; older saves have none and read as
	// On, which is how they played.
	// 7 adds "last_match.variant"; absent is Standard, the older match policy.
	// 8 adds each "last_match.players[].sub"; absent is the grenade, which
	// every older match carried.
	// 9 adds the Sub action to "input_bindings": "keyboard.sub" and each pad
	// profile's "sub" (also in "profiles"). Absent reads as the right mouse
	// button (the left when Shoot has the right) and RB (else LB, else the
	// first free pad control), which is where older builds put it.
	// 10 adds "toggle_fire" to each "pad_comfort" entry and each "profiles"
	// entry; absent reads as false, hold to fire, as older builds played.
	// 11 adds default-off restart-only CRT monitor preference.
	static constexpr int version = 11;

	Save() = default;
	// Only a missing save without a legacy file uses these first-run defaults.
	// The shell chooses the display from the monitor and the shared Reduce
	// effects from Windows' Animation effects (POL#49) before loading.
	Save(labrador::ScreenResolution initial_resolution, bool initial_fullscreen,
		bool initial_reduce_effects = false);
	// Reads the file, or a legacy one, or keeps the defaults. A SettingsSession
	// borrowing this Save rereads through its own load_save_file instead.
	void load_save_file();
	bool first_run() const;
	// A failed write leaves the active preferences intact and returns false.
	// Interactive callers report that outcome in their own settings screen.
	// Every successful write also makes sure the player's stages folder
	// (directory_consts::user_stage_directory) exists, so the first creates it.
	bool save_to_file() const;
	// What the file holds: each pad slot's own settings, whatever it wears.
	SaveData save_data() const;
	// The three-setting form keeps the saved vsync preference.
	bool set_display_settings_and_save(labrador::ScreenResolution resolution,
		bool fullscreen, TeamColourPair palette);
	bool set_display_settings_and_save(labrador::ScreenResolution resolution,
		bool fullscreen, TeamColourPair palette, bool vsync);
	labrador::ScreenResolution resolution() const;
	bool fullscreen() const;
	TeamColourPair team_palette() const;
	bool vsync() const;

	// What the file holds: each pad slot's own play settings and buttons,
	// whatever it wears. The settings in effect, with worn profiles laid over
	// them, are SettingsSession's; read those unless the file is the point.
	const PlaySettings& saved_play_settings() const;
	const InputBindings& saved_input_bindings() const;
	// Throws invalid_argument outside the supported ranges; otherwise returns
	// `settings` with each stick deadzone normalized.
	static PlaySettings checked_play_settings(const PlaySettings& settings);
	// The setters without "_and_save" change memory only and are for
	// SettingsSession, which writes once it has made every change.
	// Throws as checked_play_settings and stores the checked value.
	void set_play_settings(const PlaySettings& settings);
	// Throws as InputBindings::validate.
	void set_input_bindings(const InputBindings& bindings);

	// Player profiles (ROAD#21). Which pad wears which profile is the run's,
	// and SettingsSession's; the Save holds only the list.
	const PlayerProfiles& profiles() const;
	// Normalizes the name. Throws invalid_argument for a bad or taken name,
	// or when full, before changing anything. Returns the new index; the
	// write's outcome goes to `saved`, and the profile stays either way.
	int add_profile_and_save(PlayerProfile profile, bool& saved);
	// Throws invalid_argument for an unknown index or a bad or taken name.
	bool rename_profile_and_save(int profile, const std::string& name);
	// Throws invalid_argument outside handicaps::valid or for an unknown index.
	bool set_profile_boost_and_save(int profile, int boost);
	void set_profile_boost(int profile, int boost);
	// A profile's stick, rumble and comfort settings, and its buttons. Throw
	// invalid_argument for an unknown index.
	void set_profile_controls(int profile, const StickSettings& sticks, bool rumble,
		const SeatComfort& comfort);
	void set_profile_buttons(int profile, const PadProfile& buttons);
	// Later profiles' indices shift down. Throws for an unknown index. While
	// a SettingsSession borrows this Save, delete through it so the pads
	// wearing profiles follow the shift.
	bool delete_profile_and_save(int profile);
	const MatchRecords& records() const;
	// Counts one finished match on `stage` and writes the save. A failed
	// write keeps the record for this run and reports it on stderr only.
	RecordOutcome record_result_and_save(const std::string& stage,
		const LevelEndInfo& result);
	const std::optional<LastMatchSetup>& last_match_setup() const;
	// Writes a validated resolved setup. Unlike active display/play settings,
	// the remembered setup changes in memory only after a successful write.
	bool remember_match_setup_and_save(const LastMatchSetup& setup);
private:
	SaveData save_data_ = SaveData();
	SaveData initial_defaults_ = SaveData();
	bool first_run_ = false;
	// The file's save_version, when it is newer than this build's: the first
	// write copies the file aside before dropping what it does not know, then
	// clears this. Mutable because every write is const.
	mutable int newer_save_version_ = 0;
	PlayerProfile& profile_at(int profile);
	SaveData load_from_json(const char* json_path, int& saved_version) const;
	bool write_save_file(const SaveData& data) const;

	static bool file_exists(const std::string& path);
};
