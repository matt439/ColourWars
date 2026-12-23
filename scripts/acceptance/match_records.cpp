#include "game/pch.h"
#include "game/save/save.h"
#include "game/save/match_records.h"
#include "game/save/last_match_setup.h"
#include "game/match/match_setup.h"
#include "game/input/input_slots.h"
#include "game/objects/level/level_end_info.h"
#include "game/states/match/results_menu.h"
#include "game/directory_consts.h"
#include "engine/core/file_path.h"
#include "scripts/acceptance/support/probe.h"
#include "scripts/acceptance/support/isolated_save.h"
#include "scripts/acceptance/support/scratch.h"
#include "scripts/acceptance/support/stderr_capture.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

// Per-stage records and the sectioned, versioned save they live in. Runs on
// CPU data only, against an isolated LOCALAPPDATA.
namespace
{
	using acceptance::require;

	// The probe's private save root, and where Save puts its copies of an
	// unreadable save there.
	class IsolatedSaveDirectory : public acceptance::IsolatedSave
	{
	public:
		IsolatedSaveDirectory() : acceptance::IsolatedSave(L"match-records") {}

		std::filesystem::path side_copy(int copy) const
		{
			return this->save_path().parent_path() / (L"save_data.unreadable-" + std::to_wstring(copy) + L".json");
		}
	};

	// The flat version-0 layout every existing save has.
	const std::string flat_preferences =
		"\"resolution\":{\"x\":1280,\"y\":720},\"fullscreen\":true,"
		"\"team_palette\":\"blue_yellow\",\"aim_sensitivity\":4,"
		"\"pad_sticks\":[{\"movement_deadzone\":10,\"aim_deadzone\":15},"
		"{\"movement_deadzone\":20,\"aim_deadzone\":25},"
		"{\"movement_deadzone\":30,\"aim_deadzone\":35},"
		"{\"movement_deadzone\":40,\"aim_deadzone\":45}],"
		"\"music_volume\":20,\"sfx_volume\":80,\"view_shake\":false,"
		"\"aim_marker\":false,\"reduce_effects\":true";

	void require_flat_preferences(const Save& save, const char* message)
	{
		const PlaySettings& play = save.saved_play_settings();
		require(save.resolution() == labrador::ScreenResolution::s_1280_720 &&
			save.fullscreen() && save.team_palette() == TeamColourPair::blue_yellow &&
			play.aim_sensitivity == 4 && play.music_volume == 20 && play.sfx_volume == 80 &&
			!play.view_shake && !play.aim_marker && play.reduce_effects &&
			play.stick_settings(0).movement_deadzone == 10 && play.stick_settings(0).aim_deadzone == 15 &&
			play.stick_settings(3).movement_deadzone == 40 && play.stick_settings(3).aim_deadzone == 45,
			message);
	}

	LevelEndInfo versus(float a, float b)
	{
		LevelEndInfo info;
		info.total_area = 200.0f;
		info.team_a_area = a;
		info.team_b_area = b;
		return info;
	}

	LevelEndInfo practice(float painted, bool team_b = false)
	{
		LevelEndInfo info;
		info.total_area = 100.0f;
		info.team_a_played = !team_b;
		info.team_b_played = team_b;
		(team_b ? info.team_b_area : info.team_a_area) = painted;
		return info;
	}

	bool same(const std::optional<float>& left, const std::optional<float>& right)
	{
		return left.has_value() == right.has_value() && (!left || *left == *right);
	}

	bool same(const StageRecord& left, const StageRecord& right)
	{
		return left.stage == right.stage && left.versus_played == right.versus_played &&
			left.team_a_wins == right.team_a_wins && left.team_b_wins == right.team_b_wins &&
			left.draws == right.draws && same(left.best_win_percentage, right.best_win_percentage) &&
			left.practice_played == right.practice_played &&
			same(left.best_coverage_percentage, right.best_coverage_percentage);
	}

	void check_display_precision()
	{
		for (int tenths = 0; tenths <= 1000; ++tenths)
		{
			const float value = static_cast<float>(tenths) / 10.0f;
			const std::wstring shown = percentage_text(value);
			std::wstring digits = shown.substr(0, shown.size() - 1);
			digits.erase(digits.find(L'.'), 1);
			require(percentage_tenths(value) == std::stoi(digits),
				"percentage_tenths disagrees with the percentage the results print");
		}
		require(percentage_text(68.46f) == L"68.4%" && percentage_tenths(68.46f) == 684,
			"Displayed percentages stopped truncating to one decimal");
		require(percentage_tenths(1e20f) == std::numeric_limits<int>::max() &&
			percentage_tenths(-1e20f) == std::numeric_limits<int>::min() &&
			percentage_tenths(std::numeric_limits<float>::max()) == std::numeric_limits<int>::max() &&
			percentage_tenths(-std::numeric_limits<float>::max()) == std::numeric_limits<int>::min(),
			"percentage_tenths did not saturate large finite floats without throwing");
	}

	void check_bookkeeping()
	{
		MatchRecords records;
		// Team A wins 60%: the first result on a stage is a new best.
		RecordOutcome first = records.add("arena", versus(120.0f, 80.0f));
		require(first.recorded && first.new_best && !first.coverage && first.value && first.best &&
			percentage_tenths(*first.best) == 600, "A first versus result did not set the stage's best");
		// 60.04% shows as 60.0%: not visibly higher, so not a new best.
		RecordOutcome invisible = records.add("arena", versus(79.9f, 120.08f));
		require(invisible.recorded && !invisible.new_best && invisible.best &&
			percentage_tenths(*invisible.best) == 600,
			"A gain hidden by the one-decimal display was called a new best");
		// Expectations come from the shown percentage, whatever float rounding
		// does to the raw share.
		const int better_tenths = percentage_tenths(versus(130.0f, 70.0f).team_a_percentage());
		require(better_tenths > 600, "The better fixture is not visibly higher");
		RecordOutcome better = records.add("arena", versus(130.0f, 70.0f));
		require(better.new_best && percentage_tenths(*better.best) == better_tenths,
			"A visibly higher winning share did not become the new best");
		RecordOutcome lower = records.add("arena", versus(70.0f, 130.0f));
		require(!lower.new_best && lower.value && percentage_tenths(*lower.value) == better_tenths &&
			percentage_tenths(*lower.best) == better_tenths, "An equal share replaced or lost the stage's best");
		RecordOutcome draw = records.add("arena", versus(100.0f, 100.0f));
		require(draw.recorded && !draw.new_best && !draw.value && draw.best &&
			percentage_tenths(*draw.best) == better_tenths, "A draw set a best or hid the existing one");
		const StageRecord* arena = records.find("arena");
		require(arena != nullptr && arena->versus_played == 5 && arena->team_a_wins == 2 &&
			arena->team_b_wins == 2 && arena->draws == 1 && arena->practice_played == 0 &&
			!arena->best_coverage_percentage, "Versus results were not tallied by side and draw");

		// Solo practice keeps a separate coverage best, on either team.
		RecordOutcome empty = records.add("arena", practice(0.0f));
		require(empty.recorded && empty.coverage && !empty.new_best && !empty.best,
			"An unpainted practice run became a best");
		RecordOutcome painted = records.add("arena", practice(37.0f, true));
		const int painted_tenths = percentage_tenths(100.0f * practice(37.0f, true).coverage_ratio());
		require(painted.coverage && painted.new_best && percentage_tenths(*painted.best) == painted_tenths,
			"Practice coverage did not set its own best");
		require(arena->practice_played == 2 && percentage_tenths(*arena->best_win_percentage) == better_tenths &&
			percentage_tenths(*arena->best_coverage_percentage) == painted_tenths,
			"Practice and versus records were not kept apart");

		// A first draw on a stage counts without inventing a best.
		RecordOutcome first_draw = records.add("other", versus(0.0f, 0.0f));
		require(first_draw.recorded && !first_draw.best && records.find("other")->draws == 1,
			"A first-match draw set a best");
		require(!records.add("", versus(1.0f, 0.0f)).recorded && records.stages().size() == 2,
			"A result without a stage was recorded");
	}

	void check_results_line()
	{
		MenuRecordText text{ L"NEW BEST {percentage}", L"STAGE BEST {percentage}",
			L"BEST WIN {percentage} / {played}", L"BEST COVER {percentage} / {played}", L"{count} PLAYED" };
		require(ResultsMenuInitial::record_text(RecordOutcome(), text).empty(),
			"An unrecorded result showed a record line");
		RecordOutcome outcome;
		outcome.recorded = true;
		outcome.new_best = true;
		outcome.value = outcome.best = 68.46f;
		require(ResultsMenuInitial::record_text(outcome, text) == L"NEW BEST 68.4%",
			"A new best did not read as one, at the results' precision");
		outcome.new_best = false;
		outcome.value = 51.0f;
		require(ResultsMenuInitial::record_text(outcome, text) == L"STAGE BEST 68.4%",
			"A result under the best did not show the stage's best");
		outcome.value.reset();
		outcome.best.reset();
		require(ResultsMenuInitial::record_text(outcome, text).empty(),
			"A first-match draw showed an empty record line");
	}

	void check_versions(const IsolatedSaveDirectory& directory)
	{
		// Version 0: the flat file every existing install has.
		directory.write_save("{" + flat_preferences + "}");
		Save legacy;
		legacy.load_save_file();
		require_flat_preferences(legacy, "An unversioned save lost a preference");
		require(legacy.records().stages().empty(), "An unversioned save gained records");
		require(legacy.save_to_file(), "Could not rewrite an unversioned save");
		const std::string rewritten = directory.save_bytes();
		require(rewritten.rfind("{\"save_version\":" + std::to_string(Save::version) + ",", 0) == 0 &&
			rewritten.find("\"aim_sensitivity\":4") != std::string::npos &&
			rewritten.find("\"records\":[]") != std::string::npos,
			"Saving did not write the version key, the flat preferences and the records section");
		Save reread;
		reread.load_save_file();
		require_flat_preferences(reread, "A rewritten current-version save lost a preference");

		// A newer layout is check_newer_save's.

		for (const char* version : { "\"one\"", "null", "-1", "1.5" })
		{
			directory.write_save(std::string("{\"save_version\":") + version + "," + flat_preferences + "}");
			Save odd;
			odd.load_save_file();
			require_flat_preferences(odd, "A malformed version key reset a preference");
		}
	}

	void check_section_isolation(const IsolatedSaveDirectory& directory)
	{
		const std::string valid_records =
			"\"records\":[{\"stage\":\"arena\",\"versus_played\":4,\"team_a_wins\":3,"
			"\"team_b_wins\":1,\"draws\":0,\"best_win_percentage\":71.25,"
			"\"practice_played\":2,\"best_coverage_percentage\":12.5}]";
		// A broken records section leaves every preference.
		for (const char* broken : { "{}", "true", "null", "\"records\"", "7" })
		{
			directory.write_save("{\"save_version\":1," + flat_preferences + ",\"records\":" + broken + "}");
			Save save;
			save.load_save_file();
			require_flat_preferences(save, "A corrupt records section reset a preference");
			require(save.records().stages().empty(), "A corrupt records section produced records");
		}
		// Broken preferences leave the records.
		directory.write_save("{\"save_version\":1,\"resolution\":true,\"fullscreen\":3,"
			"\"team_palette\":[],\"aim_sensitivity\":\"x\",\"pad_sticks\":7,\"view_shake\":null," +
			valid_records + "}");
		Save broken_preferences;
		broken_preferences.load_save_file();
		const StageRecord* arena = broken_preferences.records().find("arena");
		require(arena != nullptr && arena->versus_played == 4 && arena->team_a_wins == 3 &&
			arena->team_b_wins == 1 && arena->best_win_percentage == 71.25f &&
			arena->practice_played == 2 && arena->best_coverage_percentage == 12.5f,
			"Corrupt preferences reset the records section");
		require(broken_preferences.resolution() == SaveData{}.resolution &&
			broken_preferences.saved_play_settings().aim_sensitivity == PlaySettings{}.aim_sensitivity,
			"Corrupt preferences did not use their defaults");

		// Malformed entries are skipped one by one; values are bounded.
		directory.write_save("{\"save_version\":1," + flat_preferences + ",\"records\":["
			"null,7,{\"versus_played\":3},{\"stage\":\"\"},{\"stage\":5},"
			"{\"stage\":\"kept\",\"versus_played\":-4,\"team_a_wins\":1.5,\"draws\":\"2\","
			"\"best_win_percentage\":150,\"best_coverage_percentage\":-3,\"practice_played\":6},"
			"{\"stage\":\"kept\",\"versus_played\":99},"
			"{\"stage\":\"partial\",\"best_win_percentage\":true,\"team_b_wins\":2}]}");
		Save bounded;
		bounded.load_save_file();
		require_flat_preferences(bounded, "Malformed record entries reset a preference");
		require(bounded.records().stages().size() == 2, "Malformed or duplicate record entries were kept");
		const StageRecord* kept = bounded.records().find("kept");
		require(kept != nullptr && kept->versus_played == 0 && kept->team_a_wins == 0 &&
			kept->draws == 0 && kept->best_win_percentage == 100.0f &&
			kept->best_coverage_percentage == 0.0f && kept->practice_played == 6,
			"Record fields were not recovered and bounded one by one");
		const StageRecord* partial = bounded.records().find("partial");
		require(partial != nullptr && !partial->best_win_percentage && partial->team_b_wins == 2,
			"A wrong-typed best discarded the rest of its record");
	}

	void check_round_trip(const IsolatedSaveDirectory& directory)
	{
		// A stage the manifest no longer lists keeps its record through a write.
		directory.write_save("{" + flat_preferences + ",\"records\":[{\"stage\":\"retired\","
			"\"versus_played\":9,\"team_a_wins\":5,\"team_b_wins\":3,\"draws\":1,"
			"\"best_win_percentage\":88.5,\"practice_played\":0}]}");
		Save save;
		save.load_save_file();
		const RecordOutcome won = save.record_result_and_save("movement_course", versus(150.0f, 50.0f));
		require(won.recorded && won.new_best, "Recording a result did not report a new best");
		save.record_result_and_save("movement_course", versus(100.0f, 100.0f));
		save.record_result_and_save("close_quarters", practice(42.42f));
		require(directory.save_bytes().find("\"close_quarters\"") != std::string::npos,
			"Recording a result did not write the save");

		Save restored;
		restored.load_save_file();
		require_flat_preferences(restored, "Recording results changed a preference");
		require(restored.records().stages().size() == save.records().stages().size(),
			"Records did not survive reloading");
		for (const StageRecord& record : save.records().stages())
		{
			const StageRecord* reloaded = restored.records().find(record.stage);
			require(reloaded != nullptr && same(record, *reloaded),
				"A stage record did not survive reloading exactly");
		}
		const StageRecord* retired = restored.records().find("retired");
		require(retired != nullptr && retired->versus_played == 9 && retired->best_win_percentage == 88.5f,
			"A record for a stage outside the manifest was dropped");
		const StageRecord* course = restored.records().find("movement_course");
		require(course != nullptr && course->versus_played == 2 && course->draws == 1 &&
			course->team_a_wins == 1 && percentage_tenths(*course->best_win_percentage) == 750,
			"Recorded versus results did not reload");
		const StageRecord* quarters = restored.records().find("close_quarters");
		require(quarters != nullptr && quarters->practice_played == 1 &&
			percentage_tenths(*quarters->best_coverage_percentage) == 424,
			"Recorded practice results did not reload");
	}

	void check_saturated_counts(const IsolatedSaveDirectory& directory)
	{
		constexpr int limit = std::numeric_limits<int>::max();
		const std::string near_limit = std::to_string(limit - 1);
		directory.write_save("{\"records\":[{\"stage\":\"arena\",\"versus_played\":" + near_limit +
			",\"team_a_wins\":" + near_limit + ",\"team_b_wins\":" + near_limit +
			",\"draws\":" + near_limit + ",\"practice_played\":" + near_limit + "}]}");
		Save save;
		save.load_save_file();
		save.record_result_and_save("arena", versus(125.0f, 75.0f));
		const StageRecord* record = save.records().find("arena");
		require(record != nullptr && record->versus_played == limit && record->team_a_wins == limit &&
			record->team_b_wins == limit - 1 && record->draws == limit - 1 &&
			record->practice_played == limit - 1, "The first win did not advance only its own counts");
		save.record_result_and_save("arena", versus(75.0f, 125.0f));
		save.record_result_and_save("arena", versus(100.0f, 100.0f));
		save.record_result_and_save("arena", practice(25.0f));
		require(record->versus_played == limit && record->team_a_wins == limit &&
			record->team_b_wins == limit && record->draws == limit && record->practice_played == limit,
			"A match count stopped early or overflowed while another count advanced");

		Save full;
		full.load_save_file();
		const StageRecord* loaded = full.records().find("arena");
		require(loaded != nullptr && same(*record, *loaded),
			"Counts at the limit did not load exactly");
		const RecordOutcome a_win = full.record_result_and_save("arena", versus(150.0f, 50.0f));
		const RecordOutcome b_win = full.record_result_and_save("arena", versus(25.0f, 175.0f));
		const RecordOutcome draw = full.record_result_and_save("arena", versus(100.0f, 100.0f));
		const RecordOutcome solo = full.record_result_and_save("arena", practice(50.0f));
		require(a_win.new_best && a_win.best == 75.0f && b_win.new_best && b_win.best == 87.5f,
			"Full counters prevented a new best after a win");
		require(draw.recorded && !draw.new_best && !draw.value && draw.best == 87.5f,
			"A draw at the count limit lost or replaced the best winning share");
		require(solo.coverage && solo.new_best && solo.best == 50.0f,
			"A full practice count prevented a new coverage best");
		require(loaded->versus_played == limit && loaded->team_a_wins == limit &&
			loaded->team_b_wins == limit && loaded->draws == limit && loaded->practice_played == limit,
			"A full count changed after recording a match");

		Save restored;
		restored.load_save_file();
		const StageRecord* reloaded = restored.records().find("arena");
		require(reloaded != nullptr && same(*loaded, *reloaded) && reloaded->best_win_percentage == 87.5f &&
			reloaded->best_coverage_percentage == 50.0f,
			"Full counts and updated bests did not survive reloading exactly");
	}

	// What `body` writes to stderr (the C stream), with \r\n read back as \n.
	template <typename Body>
	std::string captured_stderr(const IsolatedSaveDirectory& directory, Body body)
	{
		const std::filesystem::path path = directory.save_path().parent_path() / L"stderr.txt";
		{
			acceptance::StderrCapture capture(path);
			body();
			capture.finish();
		}
		std::string text = acceptance::read_text(path);
		std::error_code ignored;
		std::filesystem::remove(path, ignored);
		std::erase(text, '\r');
		return text;
	}

	// A save from a newer build still loads what this build knows. Its first
	// write keeps a byte-identical save_data.newer-<n>.json before dropping the
	// unknown parts (REV#5), once per load, and never replaces an earlier copy.
	// The same write makes the player's stages folder (FTR#14).
	// The smallest valid remembered setup: one human on the keyboard in Arena.
	LastMatchSetup solo_setup()
	{
		MatchSetup setup;
		setup.set_player_count(1);
		setup.set_screen_layout(labrador::ScreenLayout::one_player);
		setup.set_stage("arena");
		setup.set_best_of(1);
		setup.begin_input_claims(input_slots::keyboard_and_mouse);
		setup.set_player_team(0, PlayerTeam::a);
		setup.set_player_weapon(0, WeaponType::sprayer);
		require(setup.input_roster_complete(), "The solo setup fixture did not claim its roster");
		return LastMatchSetup::capture(setup);
	}

	void check_newer_save(const IsolatedSaveDirectory& directory)
	{
		const std::filesystem::path folder = directory.save_path().parent_path();
		const auto newer_copy = [&](int copy)
		{
			return folder / (L"save_data.newer-" + std::to_wstring(copy) + L".json");
		};
		const std::filesystem::path stages = folder / L"stages";
		std::error_code ignored;
		std::filesystem::remove_all(stages, ignored);
		const std::string saved_version = std::to_string(Save::version + 1);
		const std::string bytes = "{\"save_version\":" + saved_version + "," + flat_preferences +
			",\"records\":[{\"stage\":\"arena\",\"versus_played\":3}],\"future\":{\"x\":1}}";
		const std::string current = "{\"save_version\":" + std::to_string(Save::version) + ",";

		for (int copy = 1; copy <= 2; ++copy)
		{
			directory.write_save(bytes);
			Save newer;
			std::string errors = captured_stderr(directory, [&] { newer.load_save_file(); });
			require_flat_preferences(newer, "A newer save lost a preference this build knows");
			require(newer.records().find("arena") != nullptr && newer.records().find("arena")->versus_played == 3,
				"A newer save lost records this build knows");
			require(std::count(errors.begin(), errors.end(), '\n') == 1 &&
				errors.find("save_data.json is save_version " + saved_version) != std::string::npos &&
				errors.find("copy it aside") != std::string::npos,
				"Loading a newer save did not print one stderr line naming it, its version and the copy to come");
			require(directory.save_bytes() == bytes && !std::filesystem::exists(newer_copy(copy)),
				"Loading a newer save changed it or copied it before any write");

			// The first write: the first pass goes through save_to_file, the
			// second through remember_match_setup_and_save, which writes a
			// candidate and leaves save_to_file out. Both reach write_save_file.
			bool written = false;
			errors = captured_stderr(directory, [&]
			{
				written = copy == 1 ? newer.save_to_file() :
					newer.remember_match_setup_and_save(solo_setup());
			});
			require(written, "Saving over a newer save did not write");
			require(std::count(errors.begin(), errors.end(), '\n') == 1 &&
				errors.find("save_version " + saved_version) != std::string::npos &&
				errors.find("save_data.newer-" + std::to_string(copy) + ".json") != std::string::npos,
				"Saving over a newer save did not print one stderr line naming the copy");
			require(std::filesystem::exists(newer_copy(copy)) && acceptance::read_text(newer_copy(copy)) == bytes,
				"A newer save was not copied aside byte for byte before the write");
			require(acceptance::read_text(newer_copy(1)) == bytes, "A later downgrade write replaced an earlier copy");
			require(!std::filesystem::exists(newer_copy(copy + 1)), "A newer save was copied twice");
			require(directory.save_bytes().find("future") == std::string::npos &&
				directory.save_bytes().rfind(current, 0) == 0,
				"Saving over a newer layout did not write this build's version");
			require(std::filesystem::is_directory(stages), "A save write did not create the stages folder");

			// The file is this build's now: a later write copies nothing.
			errors = captured_stderr(directory, [&] { written = newer.save_to_file(); });
			require(written && errors.empty() && !std::filesystem::exists(newer_copy(copy + 1)),
				"A second write after a newer load copied the save again");
		}

		// The folder is created, never refilled or replaced: a stage in it stays.
		const std::filesystem::path kept = stages / L"mine.json";
		{
			std::ofstream output(kept, std::ios::binary);
			output << "{}";
			require(output.good(), "Could not write the stages fixture");
		}
		Save again;
		again.load_save_file();
		require(again.save_to_file() && acceptance::read_text(kept) == "{}",
			"A save write disturbed the stages folder");
		for (int copy = 1; copy <= 2; ++copy) { std::filesystem::remove(newer_copy(copy), ignored); }
		std::filesystem::remove_all(stages, ignored);
	}

	// A malformed section still resets alone, but now says so: one stderr line
	// naming the save, the section's key and the reader's error. Sections that
	// recover field by field throw nothing and print nothing.
	void check_section_reset_report(const IsolatedSaveDirectory& directory)
	{
		directory.write_save("{\"save_version\":1," + flat_preferences + ",\"records\":7}");
		Save broken_records;
		const std::string errors = captured_stderr(directory, [&] { broken_records.load_save_file(); });
		require(broken_records.records().stages().empty(), "A corrupt records section produced records");
		require_flat_preferences(broken_records, "A corrupt records section reset a preference");
		require(std::count(errors.begin(), errors.end(), '\n') == 1 &&
			errors.find("save_data.json") != std::string::npos &&
			errors.find("section \"records\" could not be read (") != std::string::npos &&
			errors.find("); it starts from defaults.") != std::string::npos,
			"A reset section did not print one stderr line naming the save, its key and the error");

		directory.write_save("{\"save_version\":1,\"resolution\":true,\"fullscreen\":3,"
			"\"team_palette\":[],\"aim_sensitivity\":\"x\",\"pad_sticks\":7,\"view_shake\":null}");
		Save broken_fields;
		const std::string quiet = captured_stderr(directory, [&] { broken_fields.load_save_file(); });
		require(quiet.empty(), "Fields that recover one by one reported a section reset");
	}

	// A save that fails as a whole keeps its defaults, as before, but is first
	// copied aside under a name never reused, so the next write cannot lose it.
	void check_unreadable_save(const IsolatedSaveDirectory& directory)
	{
		const std::string corrupt[] = {
			"{\"save_version\":5," + flat_preferences.substr(0, flat_preferences.size() / 2),
			"not a save {\"save_version\":5}" };
		std::unique_ptr<Save> last;
		for (int copy = 1; copy <= 2; ++copy)
		{
			const std::string& bytes = corrupt[copy - 1];
			directory.write_save(bytes);
			auto save = std::make_unique<Save>();
			const std::string errors = captured_stderr(directory, [&] { save->load_save_file(); });
			require(save->resolution() == SaveData{}.resolution &&
				save->saved_play_settings().aim_sensitivity == PlaySettings{}.aim_sensitivity &&
				save->records().stages().empty(), "An unreadable save did not leave the defaults");
			require(std::count(errors.begin(), errors.end(), '\n') == 1 &&
				errors.find("save_data.json") != std::string::npos &&
				errors.find("save_data.unreadable-" + std::to_string(copy) + ".json") != std::string::npos,
				"An unreadable save did not print one stderr line naming both paths");
			require(std::filesystem::exists(directory.side_copy(copy)) && acceptance::read_text(directory.side_copy(copy)) == bytes,
				"An unreadable save was not copied aside byte for byte");
			require(directory.save_bytes() == bytes, "Loading an unreadable save changed it");
			// The earlier copy survives the second corrupt load untouched.
			require(acceptance::read_text(directory.side_copy(1)) == corrupt[0], "A later corrupt load overwrote an earlier copy");
			require(!std::filesystem::exists(directory.side_copy(copy + 1)), "An unreadable save was copied twice");
			last = std::move(save);
		}
		require(last->save_to_file(), "A save after an unreadable load did not write");
		Save restored;
		const std::string errors = captured_stderr(directory, [&] { restored.load_save_file(); });
		require(errors.empty() && directory.save_bytes().find("\"save_version\":" + std::to_string(Save::version)) != std::string::npos,
			"A save after an unreadable load did not write the real path");
		require(acceptance::read_text(directory.side_copy(1)) == corrupt[0] && acceptance::read_text(directory.side_copy(2)) == corrupt[1] &&
			!std::filesystem::exists(directory.side_copy(3)), "Writing the save disturbed its side copies");
	}

	// Another process holding the save open for delete, sharing everything, is
	// enough to make the CRT's open fail: it does not share delete. A file copy
	// does, so this is a save that is present, will not open, and can still be
	// kept aside.
	class OpenForDelete
	{
	public:
		explicit OpenForDelete(const std::filesystem::path& path) : file_(CreateFileW(path.c_str(), DELETE,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL, nullptr))
		{
			require(this->file_ != INVALID_HANDLE_VALUE, "Could not hold the save open for delete");
		}
		~OpenForDelete() { CloseHandle(this->file_); }
		OpenForDelete(const OpenForDelete&) = delete;
		OpenForDelete& operator=(const OpenForDelete&) = delete;
	private:
		HANDLE file_;
	};

	// A save that is there but will not open is not a missing save: loading
	// keeps the defaults, copies it aside and leaves it as it was, where it
	// used to write the defaults over it.
	void check_unopenable_save(const IsolatedSaveDirectory& directory)
	{
		std::error_code ignored;
		for (int copy = 1; copy <= 3; ++copy) { std::filesystem::remove(directory.side_copy(copy), ignored); }
		const std::string bytes = "{" + flat_preferences + "}";
		directory.write_save(bytes);
		Save save;
		std::string errors;
		{
			const OpenForDelete held(directory.save_path());
			FILE* probe = nullptr;
			const bool opened = _wfopen_s(&probe, directory.save_path().c_str(), L"rb") == 0 && probe != nullptr;
			if (probe != nullptr) { std::fclose(probe); }
			require(!opened, "The held save still opened, so this fixture tests nothing");
			errors = captured_stderr(directory, [&] { save.load_save_file(); });
		}
		require(save.saved_play_settings().aim_sensitivity == PlaySettings{}.aim_sensitivity &&
			save.resolution() == SaveData{}.resolution, "An unopenable save did not leave the defaults");
		require(std::count(errors.begin(), errors.end(), '\n') == 1 &&
			errors.find("save_data.json") != std::string::npos &&
			errors.find("save_data.unreadable-1.json") != std::string::npos,
			"An unopenable save did not print one stderr line naming both paths");
		require(std::filesystem::exists(directory.side_copy(1)) && acceptance::read_text(directory.side_copy(1)) == bytes,
			"An unopenable save was not copied aside byte for byte");
		require(directory.save_bytes() == bytes, "Loading an unopenable save wrote over it");
		require(!acceptance::temporary_beside(directory.save_path()),
			"Loading an unopenable save left a temporary file");
	}

	constexpr char legacy_child_argument[] = "--legacy-save-child";
	const std::string corrupt_legacy = "{\"save_version\":1,\"resolution\":";

	// Runs in a copy of this probe, whose executable-relative legacy save is
	// its own, against its own empty per-user save. A legacy save that will
	// not load, whether corrupt or held open, is reported on stderr and left
	// in place; the defaults are kept and written to the per-user path.
	int check_legacy_save_child()
	{
		const IsolatedSaveDirectory directory;
		const std::filesystem::path legacy = labrador::path_from_utf8(directory_consts::legacy_save_file_path());
		require(acceptance::read_text(legacy) == corrupt_legacy, "The legacy fixture is not the parent's");
		// The stderr capture goes beside the per-user save, which is not there yet.
		std::filesystem::create_directories(directory.save_path().parent_path());
		for (const bool held : { false, true })
		{
			std::error_code ignored;
			std::filesystem::remove(directory.save_path(), ignored);
			Save save;
			std::string errors;
			{
				std::unique_ptr<OpenForDelete> hold;
				if (held) { hold = std::make_unique<OpenForDelete>(legacy); }
				errors = captured_stderr(directory, [&] { save.load_save_file(); });
			}
			const char* which = held ? "A held-open legacy save" : "A corrupt legacy save";
			require(save.saved_play_settings().aim_sensitivity == PlaySettings{}.aim_sensitivity,
				std::string(which) + " did not leave the defaults");
			require(std::count(errors.begin(), errors.end(), '\n') == 1 &&
				errors.find("legacy save " + labrador::path_to_utf8(legacy) + " could not be read (") != std::string::npos &&
				errors.find("it was left in place") != std::string::npos,
				std::string(which) + " was not reported in one stderr line naming it");
			require(acceptance::read_text(legacy) == corrupt_legacy, std::string(which) + " was changed");
			require(directory.save_bytes().find("\"save_version\":" + std::to_string(Save::version)) != std::string::npos,
				std::string(which) + " did not leave the defaults written to the per-user save");
		}
		return 0;
	}

	// The legacy save sits beside the executable, which every acceptance
	// probe shares, so the check runs in a private copy of this probe.
	void check_legacy_save()
	{
		wchar_t own[32768] = {};
		const DWORD length = GetModuleFileNameW(nullptr, own, static_cast<DWORD>(std::size(own)));
		require(length > 0 && length < std::size(own), "Could not find this probe's executable");
		const acceptance::ScratchDirectory scratch_dir(L"cwr-legacy");
		const std::filesystem::path& scratch = scratch_dir.root();
		std::filesystem::create_directories(scratch / L"save");
		const std::filesystem::path child = scratch / L"match_records.exe";
		std::filesystem::copy_file(own, child);
		{
			std::ofstream output(scratch / L"save" / L"save_data.json", std::ios::binary);
			output << corrupt_legacy;
			require(output.good(), "Could not write the legacy save fixture");
		}

		std::wstring command = L"\"" + child.wstring() + L"\" --legacy-save-child";
		STARTUPINFOW startup{};
		startup.cb = sizeof(startup);
		PROCESS_INFORMATION process{};
		require(CreateProcessW(child.c_str(), command.data(), nullptr, nullptr, TRUE, 0, nullptr,
			scratch.c_str(), &startup, &process) != 0, "Could not start the legacy-save child");
		struct ProcessHandles
		{
			HANDLE thread;
			HANDLE process;
			~ProcessHandles()
			{
				if (thread != nullptr) { CloseHandle(thread); }
				if (process != nullptr) { CloseHandle(process); }
			}
		} handles{ process.hThread, process.hProcess };
		WaitForSingleObject(process.hProcess, INFINITE);
		DWORD exit_code = 1;
		GetExitCodeProcess(process.hProcess, &exit_code);
		const bool kept = acceptance::read_text(scratch / L"save" / L"save_data.json") == corrupt_legacy;
		require(exit_code == 0, "The legacy-save child failed; its FAIL line is above");
		require(kept, "Loading changed the legacy save");
	}
}

int main(int argc, char** argv)
{
	if (argc == 2 && std::string(argv[1]) == legacy_child_argument)
	{
		return acceptance::run_probe("match records legacy save", [] { return check_legacy_save_child(); });
	}
	return acceptance::run_probe("match records", [&]
	{
		const IsolatedSaveDirectory directory;
		check_display_precision();
		check_bookkeeping();
		check_results_line();
		check_versions(directory);
		check_section_isolation(directory);
		check_round_trip(directory);
		check_saturated_counts(directory);
		check_section_reset_report(directory);
		check_newer_save(directory);
		check_unreadable_save(directory);
		check_unopenable_save(directory);
		check_legacy_save();
		std::cout << "PASS match records: display-precision bests, side/draw/practice tallies, "
			"results line, version 0/1/newer saves, newer saves copied aside before a downgrade "
			"write, the stages folder made on a save write, per-section and per-entry recovery, "
			"bounded values, saturated counts with new bests, retired-stage retention, exact round trip, unreadable and "
			"unopenable saves kept aside, and unloadable legacy saves reported and left\n";
		return 0;
	});
}
