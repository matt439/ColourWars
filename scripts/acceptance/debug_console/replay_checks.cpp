#include "game/pch.h"
#include "scripts/acceptance/debug_console/fixtures.h"
#include "scripts/acceptance/debug_console/cpu_level.h"

#if COLOURWARS_DEV_TOOLS
#include "game/debug/replay/bot.h"
#include "game/debug/replay/match_fingerprint.h"
#include "game/debug/replay/replay.h"
#include "game/debug/tune/tune_document.h"
#include "game/debug/tune/tune_scope.h"
#include "game/objects/weapons/round_shot_shape.h"
#include "game/directory_consts.h"
#include "engine/render/text_encoding.h"
#include "engine/core/file_path.h"
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <optional>
#include <process.h>
#include <tuple>

// Replay: record and play on a real Level built on the CPU without a device.
namespace debug_console_acceptance
{
	namespace
	{
	int count_of_lines(const DebugLog& log, const std::string& text)
	{
		int count = 0;
		for (const DebugLogLine& line : log.lines())
		{
			count += line.text.find(text) != std::string::npos ? 1 : 0;
		}
		return count;
	}

	// `tape`'s cheats, steps and gaps under another setup.
	RoundTape retaped(const RoundTape& tape, const MatchSetup& settings)
	{
		RoundTape copy;
		copy.start(tape.seed(), settings);
		copy.set_cheats(tape.damage_immune(), tape.infinite_ammo());
		std::size_t gap = 0;
		for (int step = 0; step <= tape.steps(); ++step)
		{
			for (; gap < tape.gaps().size() && tape.gaps()[gap].step == step; ++gap)
			{
				if (tape.gaps()[gap].resume) { copy.record_resume(tape.gaps()[gap].seats); }
				else { copy.record_suspend(); }
			}
			if (step < tape.steps()) { copy.record_step(tape.seats(step), tape.dt(step)); }
		}
		return copy;
	}

	// The distinct steps a suspend was recorded before, in order.
	std::vector<int> suspend_steps(const RoundTape& tape)
	{
		std::vector<int> steps;
		for (const RoundTape::Gap& gap : tape.gaps())
		{
			if (!gap.resume && (steps.empty() || steps.back() != gap.step)) { steps.push_back(gap.step); }
		}
		return steps;
	}
	}

	namespace
	{
	// Steps the match until `done`, the way GameLevel does: the director's
	// hooks, then its clock's updates. Returns the steps taken.
	template <typename Done>
	int drive(DebugDirector& director, CpuMatch& match, float dt, int limit, Done done,
		int suspend_at = -1)
	{
		DebugDirectorImpl& impl = *director.impl();
		int step = 0;
		bool suspended = false;
		for (; step < limit && !done(); ++step)
		{
			if (director.before_match_update(match, dt))
			{
				continue;
			}
			if (!suspended && suspend_at >= 0 && impl.level_updates() == suspend_at)
			{
				match.suspend();
				suspended = true;
			}
			update_match(director, match, keyboard_step(impl.level_updates()), dt);
		}
		return step;
	}
	}

	std::string check_replay_cpu_match(const std::filesystem::path& game_directory)
	{
		check_loaded_stage_replay(game_directory);
		ScratchContent scratch(game_directory, L"replay");
		GameTuning tuning((scratch.staged / L"tuning.json").string().c_str());
		Presentation presentation((scratch.staged / L"presentation.json").string().c_str());
		CpuWorld world(game_directory, tuning, presentation);
		GameData data;
		data.set_stage_catalog(&world.catalog);
		DebugDirector director(&tuning, &presentation);
		director.attach(nullptr, &data);
		DebugDirectorImpl& impl = *director.impl();
		impl.log().set_mirror_to_debugger(false);
		impl.set_content_directories(scratch.source, scratch.staged);
		const DebugLog& log = impl.log();
		const float dt = 1.0f / 60.0f;
		const int length = 600;

		// +seed 7 +stage movement_course +players 4 +bot all paint, built directly.
		require(impl.execute("seed 7").ok && impl.execute("bot all paint").ok, "seed and bot in the menus");
		MatchRequest roster;
		roster.stage = "movement_course";
		roster.players = 4;
		const MatchPlan plan = MatchPlanner(&world.stages).resolve(nullptr, roster,
			MatchPlanner::ConnectedPads{}, [] { return 0u; });
		require(plan.ok, "The CPU roster resolves");
		CpuMatch match(world, director);
		match.settings = plan.settings;
		director.attach_match(match);
		match.build();
		check_bot_replay_inputs(*match.level);
		require(impl.status_strip().find("BOTS 3x paint") != std::string::npos, "Three paint bots");

		// Record 600 updates, with a suspend (a console, say) at update 300.
		require(impl.execute("record cpu 600").ok && impl.request().restart, "record queues a fresh build");
		drive(director, match, dt, 2000, [&] { return impl.recording() || match.builds >= 2; });
		require(impl.recording() && impl.level_updates() == 0, "Recording starts at a fresh build");
		const std::string recorded_colour = impl.tune_token("presentation.debug_overlay.station_label.colour");
		const std::string recorded_quiet_face = impl.tune_token("presentation.figure.quiet.face_colour");
		const std::string recorded_timer_colour = impl.tune_token("presentation.hud.timer.colour");
		const std::string recorded_timer_shadow = impl.tune_token("presentation.hud.timer.shadow_colour");
		const std::string recorded_closing_text = impl.tune_token("presentation.hud.closing_clock.text");
		const std::string recorded_hud_label = impl.tune_token("presentation.hud.player_identity.colour");
		const std::string recorded_hud_identity_shadow = impl.tune_token("presentation.hud.player_identity.shadow_colour");
		const std::string recorded_preview_background = impl.tune_token("presentation.main_menu.stage_select.preview_background");
        const std::string recorded_closing_ink = impl.tune_token("presentation.hud.closing_clock.ink");
        const std::string recorded_closing_paper = impl.tune_token("presentation.hud.closing_clock.paper");
        const std::string recorded_closing_accent = impl.tune_token("presentation.hud.closing_clock.accent");
        const std::string recorded_closing_shade = impl.tune_token("presentation.hud.closing_clock.shade");
        const std::string recorded_shared_ink = impl.tune_token("presentation.hud.paper.ink");
        const std::string recorded_shared_paper = impl.tune_token("presentation.hud.paper.paper");
        const std::string recorded_shared_shade = impl.tune_token("presentation.hud.paper.shade");
		const std::string recorded_presentation = impl.tune_document("presentation")->current().text();
        require(presentation.hud().paper.ink != labrador::Colour("2060C0FF") &&
            presentation.hud().paper.paper != labrador::Colour("2060C0FF") &&
            presentation.hud().paper.ink != labrador::Colour("A532D6FF") &&
            presentation.hud().paper.paper != labrador::Colour("A532D6FF"),
            "Shared-paper record/replay write attempts are opaque and distinct from the unchanged real counterpart");
        const std::string recording_baseline = impl.tune_document("presentation")->baseline().text();
        const auto presentation_ledger = [&]
        {
            std::vector<std::string> entries;
            for (const auto& [key, edit] : impl.tune_document("presentation")->edits())
                { entries.push_back(key + '=' + edit.baseline_token + "->" + edit.current_token); }
            return entries;
        };
        const auto recording_edits = presentation_ledger();
        const std::string recording_source = read_text(scratch.source / L"presentation.json");
        const std::string recording_staged = read_text(scratch.staged / L"presentation.json");
		require(impl.execute("tune presentation.debug_overlay.station_label.colour").ok &&
			!impl.execute("tune presentation.debug_overlay.station_label.colour 12345678").ok &&
			!impl.execute("tune.reset presentation.debug_overlay.station_label.colour").ok &&
			!impl.execute("tune.save presentation").ok && impl.recording() &&
			impl.tune_token("presentation.debug_overlay.station_label.colour") == recorded_colour &&
			impl.tune_document("presentation")->current().text() == recorded_presentation,
			"A recording permits colour inspection but refuses colour edits/reset/save without changing its content hash");
		require(impl.execute("tune presentation.figure.quiet.face_colour").ok &&
			!impl.execute("tune presentation.figure.quiet.face_colour 2060C080").ok &&
			!impl.execute("tune.reset presentation.figure.quiet.face_colour").ok &&
			!impl.execute("tune.save presentation").ok && impl.recording() &&
			impl.tune_token("presentation.figure.quiet.face_colour") == recorded_quiet_face &&
			impl.tune_document("presentation")->current().text() == recorded_presentation,
			"Recording rejects quiet-face writes while allowing inspection and preserving the complete presentation bytes");
		for (const auto& [path, token] : std::array<std::pair<const char*, std::string>, 13>{ {
			{ "presentation.hud.timer.colour", recorded_timer_colour },
			{ "presentation.hud.timer.shadow_colour", recorded_timer_shadow },
			{ "presentation.hud.closing_clock.text", recorded_closing_text },
			{ "presentation.hud.player_identity.colour", recorded_hud_label },
			{ "presentation.hud.player_identity.shadow_colour", recorded_hud_identity_shadow },
			{ "presentation.main_menu.stage_select.preview_background", recorded_preview_background },
            { "presentation.hud.closing_clock.ink", recorded_closing_ink },
            { "presentation.hud.closing_clock.paper", recorded_closing_paper },
            { "presentation.hud.closing_clock.accent", recorded_closing_accent },
            { "presentation.hud.closing_clock.shade", recorded_closing_shade },
            { "presentation.hud.paper.ink", recorded_shared_ink },
            { "presentation.hud.paper.paper", recorded_shared_paper },
            { "presentation.hud.paper.shade", recorded_shared_shade } } })
		{
			require(impl.execute(std::string("tune ") + path).ok &&
				!impl.execute(std::string("tune ") + path + ((std::string(path) == "presentation.hud.closing_clock.text" || std::string(path) == "presentation.hud.closing_clock.ink" || std::string(path) == "presentation.hud.closing_clock.paper" || std::string(path) == "presentation.hud.closing_clock.accent" || std::string(path) == "presentation.hud.paper.ink" || std::string(path) == "presentation.hud.paper.paper") ? " 2060C0FF" : " 2060C080")).ok &&
				!impl.execute(std::string("tune.reset ") + path).ok &&
				!impl.execute("tune.save presentation").ok && impl.recording() &&
				impl.tune_token(path) == token && impl.tune_document("presentation")->current().text() == recorded_presentation &&
                impl.tune_document("presentation")->baseline().text() == recording_baseline &&
                presentation_ledger() == recording_edits &&
                read_text(scratch.source / L"presentation.json") == recording_source &&
                read_text(scratch.staged / L"presentation.json") == recording_staged,
				"HUD clock/label and captured preview colours permit inspection but refuse writes/reset/save during recording without changing presentation bytes");
		}
		const int recorded_steps = drive(director, match, dt, 2000, [&] { return !impl.recording(); }, 300);
		require(!impl.recording() && recorded_steps >= length && log_contains(log, "record: saved", DebugSeverity::info) &&
			log_contains(log, "(600 updates, checksum", DebugSeverity::info), "record stops by itself after 600 updates");
		const std::filesystem::path saved = std::filesystem::path(labrador::widen(
			directory_consts::replay_directory())) / L"cpu.json";
		const ReplayFile file = ReplayFile::read(saved);
		// The tape counts the steps that took input; the countdown's updates
		// before them took none.
		const int countdown_updates = file.updates - file.tape.steps();
		require(file.updates == length && file.checkpoints.size() == 10 && countdown_updates > 0 &&
			suspend_steps(file.tape) == std::vector<int>{ 300 - countdown_updates } &&
			file.suspended_at(300) && !file.suspended_at(300 - countdown_updates) &&
			file.inputs_by_seat().size() == 4 &&
			file.seed == 7u && file.dt_bits == std::bit_cast<std::uint32_t>(dt),
			"The file holds 600 updates, 10 checkpoints, the suspend, four seats, the seed and dt");
		require(file.final_print.team_a != 0 || file.final_print.team_b != 0, "The bots painted");
		const LevelEndInfo held = match.level->level_end_info();
		float credited = 0.0f;
		float bot_credit = 0.0f;
		for (int view = 0; view < match.level->player_count(); ++view)
		{
			const int device = match.level->player(view).player_num();
			const float area = held.player_areas.at(static_cast<size_t>(paint_owners::index(device, view)));
			credited += area;
			if (device == -1) { bot_credit += area; }
		}
		require(bot_credit > 0.0f && std::fabs(credited - held.team_a_area - held.team_b_area) < 1.0f,
			"Real bot projectiles credit device-less seats and account for all held paint");
		// Recorded seats are post-filter: the keyboard seat as scripted, the bots' own.
		const std::vector<std::vector<PlayerInputData>> recorded_inputs = file.inputs_by_seat();
		require(recorded_inputs[0].size() == recorded_inputs[1].size() && recorded_inputs[1].size() > 300 &&
			std::any_of(recorded_inputs[2].begin(), recorded_inputs[2].end(), [](const PlayerInputData& input)
				{ return input.primary_shoot; }), "Every seat's input is recorded, the bots' included");

		// Catalog tokens select private legacy tapes; this block never arms or updates a match.
		{
			const std::string recorded_bytes = read_text(saved);
			const auto original_state = [&] { return std::make_tuple(impl.request().empty(),
				impl.request().exact_label, impl.playing(), impl.recording(), impl.clock().paused(),
				impl.clock().timescale(), impl.clock().pending_steps(), impl.level_updates(), impl.seed()); };
			const auto state_before = original_state();
			const auto print_before = impl.fingerprint();
			require(impl.request().empty() && impl.request().exact_label.empty() && print_before,
				"The catalog fixture starts without a queued request on the recorded CPU match");
			const auto crt_environment = []() -> std::optional<std::wstring>
			{
				wchar_t* raw = nullptr;
				size_t length = 0;
				const errno_t result = _wdupenv_s(&raw, &length, L"LOCALAPPDATA");
				const std::unique_ptr<wchar_t, decltype(&std::free)> value(raw, &std::free);
				require(result == 0, "Capture the CRT LOCALAPPDATA without opening its path");
				return value ? std::optional<std::wstring>(value.get()) : std::nullopt;
			};
			const auto windows_environment = []() -> std::optional<std::wstring>
			{
				SetLastError(ERROR_SUCCESS);
				const DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
				if (size == 0)
				{
					const DWORD error = GetLastError();
					require(error == ERROR_ENVVAR_NOT_FOUND || error == ERROR_SUCCESS, "Capture Win32 LOCALAPPDATA");
					return error == ERROR_ENVVAR_NOT_FOUND ? std::nullopt : std::optional<std::wstring>(L"");
				}
				std::vector<wchar_t> value(size);
				const DWORD copied = GetEnvironmentVariableW(L"LOCALAPPDATA", value.data(), size);
				require(copied > 0 && copied < size, "Read the complete Win32 LOCALAPPDATA value");
				return std::wstring(value.data(), copied);
			};
			const auto old_crt = crt_environment();
			const auto old_windows = windows_environment();
			const auto old_directory = std::filesystem::current_path();
			bool environment_restored = false;
			{
				acceptance::ScratchDirectory catalog(L"dbg16_catalog");
				require(catalog.root().is_absolute() && std::filesystem::is_directory(catalog.root()) &&
					std::filesystem::equivalent(catalog.root().parent_path(), std::filesystem::temp_directory_path()),
					"The owned catalog root is the expected private Temp child");
				struct RestoreEnvironment
				{
					std::optional<std::wstring> crt;
					std::optional<std::wstring> windows;
					bool& restored;
					~RestoreEnvironment()
					{
						const errno_t crt_result = _wputenv_s(L"LOCALAPPDATA", crt ? crt->c_str() : L"");
						const BOOL windows_result = SetEnvironmentVariableW(L"LOCALAPPDATA", windows ? windows->c_str() : nullptr);
						restored = crt_result == 0 && windows_result != FALSE;
					}
				} restore{ old_crt, old_windows, environment_restored };
				require(_wputenv_s(L"LOCALAPPDATA", catalog.root().c_str()) == 0, "Set the private CRT replay root");
				require(SetEnvironmentVariableW(L"LOCALAPPDATA", catalog.root().c_str()) != FALSE, "Set the private Win32 replay root");
				require(crt_environment() == catalog.root().wstring() && windows_environment() == catalog.root().wstring(),
					"Both environment views select only the owned catalog root");
				const auto replay_root = catalog.root() / L"ColourWars" / L"replays";
				require(std::filesystem::path(labrador::widen(directory_consts::replay_directory())) == replay_root,
					"Public replay commands resolve beneath the private LOCALAPPDATA");
				const std::vector<std::pair<std::string, std::string>> tapes{
					{ "_json.json", "_json" }, { "plain.json", "plain" }, { "round.json", "round" },
					{ "round_json.json", "round_json" }, { "round_json_json.json", "round_json_json" }, { "stop.json", "stop" } };
				for (std::size_t i = 0; i < tapes.size(); ++i)
				{
					ReplayFile legacy = file;
					legacy.stage_hash.reset();
					MatchSetup staged = file.tape.settings();
					staged.set_stage("dbg16_catalog_" + std::to_string(i));
					legacy.tape = retaped(file.tape, staged);
					legacy.write(replay_root / labrador::widen(tapes[i].first));
				}
				write_text(replay_root / L"ignored.JSON", "Wrong-case extension control");
				std::filesystem::create_directories(replay_root / L"folder.json");
				TestDirector catalog_director(tuning, presentation);
				auto& catalog_impl = catalog_director.impl;
				const bool catalog_paused = catalog_impl.clock().paused();
				const auto snapshot = [&]
				{
					std::map<std::filesystem::path, std::pair<bool, std::string>> tree;
					for (const auto& entry : std::filesystem::recursive_directory_iterator(catalog.root()))
					{
						const bool directory = entry.is_directory();
						require(directory || entry.is_regular_file(), "The owned catalog contains only ordinary files and directories");
						tree.emplace(entry.path().lexically_relative(catalog.root()),
							std::make_pair(directory, directory ? std::string() : read_text(entry.path())));
					}
					return tree;
				};
				const auto bytes_before = snapshot();
				const auto first = catalog_impl.registry().complete("play round_json.");
				require(first.line == "play round_json.json " && first.candidates.empty(),
					"DBG#16: play completion returns the full stored filename before any catalog play probe");
				const std::vector<std::string> choices{ "_json.json", "plain.json", "round.json",
					"round_json.json", "round_json_json.json", "stop", "stop.json" };
				const auto all = catalog_impl.registry().complete("play ");
				require(all.line == "play " && all.candidates == choices,
					"The sorted catalog supplies literal filenames alongside the builtin stop control");
				catalog_impl.log().clear();
				const DebugStatus listed = catalog_impl.execute("replays");
				std::vector<std::string> expected_lines;
				for (const auto& tape : tapes) { expected_lines.push_back("  " + tape.first); }
				expected_lines.push_back("6 replay(s) in " + directory_consts::replay_directory());
				std::vector<std::string> actual_lines;
				for (const auto& line : catalog_impl.log().lines())
				{
					require(line.severity == DebugSeverity::info, "The fresh catalog listing contains only info rows");
					actual_lines.push_back(line.text);
				}
				require(listed.ok && !listed.close_console && listed.message.empty() && actual_lines == expected_lines,
					"replays logs exact sorted full filenames and its summary, excluding directories and .JSON");
				const auto legacy_refusal = [&](const std::string& token, const std::string& stem, std::size_t marker)
				{
					const DebugStatus result = catalog_impl.execute("play " + token);
					require(!result.ok && !result.close_console && result.message == "play: legacy recording '" + stem +
						"' has no stage fingerprint for 'dbg16_catalog_" + std::to_string(marker) +
						"'; record a new run with this build" && catalog_impl.request().empty() &&
						!catalog_impl.playing() && !catalog_impl.recording() && catalog_impl.clock().paused() == catalog_paused,
						"The public play token selects its exact private tape and refuses before arming: " + token);
				};
				for (std::size_t i = 0; i < tapes.size(); ++i)
				{
					const auto completion = catalog_impl.registry().complete("play " + tapes[i].first);
					require(completion.line == "play " + tapes[i].first + " " && completion.candidates.empty(),
						"Each full catalog filename is an exact unique completion");
					legacy_refusal(tapes[i].first, tapes[i].second, i);
				}
				legacy_refusal("round_json", "round", 2);
				const DebugStatus stopped = catalog_impl.execute("play stop");
				require(!stopped.ok && !stopped.close_console && stopped.message == "play stop: no replay is running" &&
					catalog_impl.request().empty(), "play stop retains its control meaning separately from stop.json");
				require(snapshot() == bytes_before, "Catalog completion, listing and refused playback preserve the entire private tree byte for byte");
			}
			require(environment_restored && crt_environment() == old_crt && windows_environment() == old_windows &&
				std::filesystem::current_path() == old_directory, "Catalog checks restore both caller environment views and preserve its directory");
			require(read_text(saved) == recorded_bytes, "The original private cpu.json remains byte-identical after catalog checks");
			const auto print_after = impl.fingerprint();
			require(original_state() == state_before && print_after && print_after->hash == print_before->hash &&
				MatchFingerprint::difference(*print_before, *print_after).empty(), "Catalog checks preserve the original CPU match and director state");
			std::printf("DBG#16: 6 private catalog tapes, 7 legacy lookup refusals; no playback armed\n");
		}

		// The same seeded bot match again, unrecorded, ends identically.
		impl.execute("restart");
		drive(director, match, dt, 2000, [&] { return impl.level_updates() >= length; }, 300);
		const std::optional<MatchFingerprint> again = impl.fingerprint();
		require(again && again->hash == file.final_print.hash,
			"The same seed, bots and keys give the same match: " + MatchFingerprint::difference(file.final_print, *again));

		// Replays.
		const auto play = [&](const std::string& line)
			{
				require(impl.execute(line).ok, line + " is accepted");
				require(director.before_match_update(match, dt) && impl.playing(),
					line + " rebuilds the match into the replay");
				require(!impl.clock().paused(), line + " resumes the clock the last replay held");
				drive(director, match, dt, 4000, [&] { return !impl.playing() || impl.level_updates() >= length; });
			};
		// One after another, with no `pause off` between: each ends holding
		// its last frame, and the next play resumes from a paused clock.
		play("play cpu");
		require(log_contains(log, "replay cpu: MATCH (600 updates, 10 checkpoints", DebugSeverity::info),
			"The replay matches the recording");
		require(impl.status_strip().find("PLAY cpu done (MATCH)") != std::string::npos,
			"A finished replay's strip says done and how it ended, got '" + impl.status_strip() + "'");
		require(match.seat_labels.size() == 4 && std::all_of(match.seat_labels.begin(),
			match.seat_labels.end(), [](const std::wstring& label) { return label == L"Replay"; }),
			"Every seat's HUD says Replay while a replay drives the match");
		require(impl.execute("god on").ok && impl.execute("god off").ok,
			"Once the replay has ended, cheats are accepted again");

		impl.execute("timescale 4");
		play("play cpu");
		impl.execute("timescale 1");
		require(count_of_lines(log, "replay cpu: MATCH") == 2, "At timescale 4 the replay still matches");

		world.resolution.set_resolution(labrador::Vector2F(1280.0f, 720.0f));
		play("play cpu");
		require(count_of_lines(log, "replay cpu: MATCH") == 3,
			"At another window size the replay still matches (the camera only feeds recorded aim)");
		require(impl.clock().paused() && !log_contains(log, "which the recording was not", DebugSeverity::warning),
			"A held last frame and a paused rebuild are not suspends");

		// A pause the user chose stays, and stepping the replay one update at
		// a time is neutral: the paused clock pauses voices, not players.
		require(impl.execute("pause off").ok && impl.execute("pause on").ok && impl.execute("play cpu").ok &&
			director.before_match_update(match, dt) && impl.playing() && impl.clock().paused(),
			"play keeps a pause the user set");
		const int matched = count_of_lines(log, "replay cpu: MATCH");
		for (int step = 0; step < length + 10 && impl.playing() && !impl.replay_finished(); ++step)
		{
			// What `step 1` (F7) does, without a log line per update.
			impl.clock().request_steps(1);
			update_match(director, match, keyboard_step(step), dt);
		}
		require(count_of_lines(log, "replay cpu: MATCH") == matched + 1 &&
			!log_contains(log, "which the recording was not", DebugSeverity::warning),
			"A replay stepped one update at a time still matches");
		impl.execute("pause off");

		// During a replay the simulation's side doors are shut.
		require(impl.execute("play cpu").ok && director.before_match_update(match, dt) && impl.playing(),
			"play again");
		drive(director, match, dt, 20, [] { return false; });
		require(!impl.execute("god on").ok && !impl.execute("respawn 1").ok &&
			!impl.execute("tune tuning.player.gravity next").ok && !impl.execute("bot all walk").ok &&
			!impl.execute("tune.save").ok && !impl.execute("tune.reset").ok,
			"god, respawn, tune, tune.save, tune.reset and bot are refused while a replay runs");
		require(log_contains(log, "tune.save: replaying 'cpu' would diverge", DebugSeverity::error),
			"tune.save says why");
        const std::string underfoot_before = impl.tune_document("tuning")->current().text();
        const auto underfoot_edits = impl.tune_document("tuning")->edits().size();
        require(impl.execute("tune tuning.player.paint_underfoot.enabled").ok &&
            !impl.execute("tune tuning.player.paint_underfoot.enabled off").ok &&
            !impl.execute("tune tuning.player.paint_underfoot.own_speed_multiplier 1.2").ok &&
            !impl.execute("tune.reset tuning.player.paint_underfoot.enabled").ok &&
            impl.tune_document("tuning")->current().text() == underfoot_before &&
            impl.tune_document("tuning")->edits().size() == underfoot_edits && tuning.player().paint_underfoot.enabled,
            "Replay allowed underfoot mutation/reset or changed live data/ledger while refusing it");
		const std::string replayed_presentation = impl.tune_document("presentation")->current().text();
		require(impl.execute("tune presentation.debug_overlay.station_label.colour").ok &&
			!impl.execute("tune presentation.debug_overlay.station_label.colour ABCDEF").ok &&
			!impl.execute("tune.reset presentation.debug_overlay.station_label.colour").ok &&
			impl.tune_token("presentation.debug_overlay.station_label.colour") == recorded_colour &&
			impl.tune_document("presentation")->current().text() == replayed_presentation && impl.playing(),
			"A running replay permits the colour getter but refuses string edits/reset while preserving the presentation bytes");
		require(impl.execute("tune presentation.figure.quiet.face_colour").ok &&
			!impl.execute("tune presentation.figure.quiet.face_colour A532D600").ok &&
			!impl.execute("tune.reset presentation.figure.quiet.face_colour").ok &&
			!impl.execute("tune.save presentation").ok && impl.playing() &&
			impl.tune_token("presentation.figure.quiet.face_colour") == recorded_quiet_face &&
			impl.tune_document("presentation")->current().text() == replayed_presentation,
			"Replay rejects quiet-face writes while allowing inspection and preserving the complete presentation bytes");
		for (const auto& [path, token] : std::array<std::pair<const char*, std::string>, 13>{ {
			{ "presentation.hud.timer.colour", recorded_timer_colour },
			{ "presentation.hud.timer.shadow_colour", recorded_timer_shadow },
			{ "presentation.hud.closing_clock.text", recorded_closing_text },
			{ "presentation.hud.player_identity.colour", recorded_hud_label },
			{ "presentation.hud.player_identity.shadow_colour", recorded_hud_identity_shadow },
			{ "presentation.main_menu.stage_select.preview_background", recorded_preview_background },
            { "presentation.hud.closing_clock.ink", recorded_closing_ink },
            { "presentation.hud.closing_clock.paper", recorded_closing_paper },
            { "presentation.hud.closing_clock.accent", recorded_closing_accent },
            { "presentation.hud.closing_clock.shade", recorded_closing_shade },
            { "presentation.hud.paper.ink", recorded_shared_ink },
            { "presentation.hud.paper.paper", recorded_shared_paper },
            { "presentation.hud.paper.shade", recorded_shared_shade } } })
		{
			require(impl.execute(std::string("tune ") + path).ok &&
				!impl.execute(std::string("tune ") + path + ((std::string(path) == "presentation.hud.closing_clock.text" || std::string(path) == "presentation.hud.closing_clock.ink" || std::string(path) == "presentation.hud.closing_clock.paper" || std::string(path) == "presentation.hud.closing_clock.accent" || std::string(path) == "presentation.hud.paper.ink" || std::string(path) == "presentation.hud.paper.paper") ? " A532D6FF" : (std::string(path) == "presentation.hud.closing_clock.shade" || std::string(path) == "presentation.hud.paper.shade") ? " A532D601" : " A532D600")).ok &&
				!impl.execute(std::string("tune.reset ") + path).ok &&
				!impl.execute("tune.save presentation").ok && impl.playing() &&
				impl.tune_token(path) == token && impl.tune_document("presentation")->current().text() == replayed_presentation &&
                impl.tune_document("presentation")->baseline().text() == recording_baseline &&
                presentation_ledger() == recording_edits &&
                read_text(scratch.source / L"presentation.json") == recording_source &&
                read_text(scratch.staged / L"presentation.json") == recording_staged,
				"HUD clock/label and captured preview colours permit inspection but refuse writes/reset/save during playing without changing presentation bytes");
			const RoundShotShape shape_before = round_shot_shape();
			require(!impl.execute("shots.round circle").ok && round_shot_shape() == shape_before,
				"shots.round refuses writes while replaying");
		}
		// A script runs under a replay exactly as typed lines do: wait and echo
		// pass, a command that would change the simulation is refused, and that
		// refusal stops the script at its line.
		{
			const acceptance::ScratchDirectory script_scratch(L"replay-scripts");
			const std::filesystem::path& scripts = script_scratch.root();
			write_text(scripts / L"under_replay.cfg", "echo under-replay-1\nwait 3\necho under-replay-2\n"
				"god on\necho under-replay-3\n");
			impl.set_script_directories({ scripts });
			require(impl.execute("exec under_replay").ok, "exec under a replay");
			drive(director, match, dt, 10, [&] { return log_contains(log, "under_replay.cfg:4 stopped",
				DebugSeverity::error); });
			require(log_contains(log, "under-replay-2", DebugSeverity::info) &&
				!log_contains(log, "under-replay-3", DebugSeverity::info) &&
				log_contains(log, "under_replay.cfg:4 stopped: god: replaying 'cpu' would diverge",
					DebugSeverity::error) && impl.playing(),
				"Under a replay, wait and echo run and god stops the script at its line");
			impl.set_script_directories({});
		}
		require(director.drives_slot(input_slots::keyboard_and_mouse), "A replay drives every recorded slot");
		match.suspend();
		require(log_contains(log, "which the recording was not", DebugSeverity::warning),
			"A suspend the recording lacks is reported as the cause of a divergence");
		require(impl.execute("play stop").ok && !impl.playing(), "play stop");

		// Other tuning: refused, then forced and diverged.
		require(impl.execute("tune tuning.player.gravity " + tune_format(std::stod(
			impl.tune_token("tuning.player.gravity")) + 500.0, impl.tune_token("tuning.player.gravity"))).ok,
			"tune gravity");
		require(!impl.execute("play cpu").ok && log_contains(log, "recorded with other tuning", DebugSeverity::error),
			"A replay with other tuning is refused");
		play("play cpu force");
		require(log_contains(log, "replay cpu: DIVERGED at update", DebugSeverity::error),
			"Forced with other gravity it diverges, at a checkpoint");
		impl.execute("tune.reset");

		// Another step size: refused at the first update. God is on before
		// play (the recording had it off), so the refusal must put it back.
		require(impl.execute("god on").ok && match.god, "god on before the wrong-dt play");
		const bool wrong_dt_played = impl.execute("play cpu").ok;
		const bool wrong_dt_built = director.before_match_update(match, dt);
		require(wrong_dt_played && wrong_dt_built && impl.playing(),
			"play with the wrong dt: " + log.lines().back().text);


		update_match(director, match, keyboard_step(0), 0.0166666f);
		require(!impl.playing() && log_contains(log, "refused: recorded at dt", DebugSeverity::error),
			"A replay at another dt (the executable's StepTimer gives 0.0166666) is refused");
		require(match.god && impl.status_strip().find("BOTS 3x paint") != std::string::npos,
			"The refused replay hands back the cheats and the bots, as play stop does: god " +
			std::to_string(match.god) + ", strip '" + impl.status_strip() + "'");
		require(std::none_of(match.seat_labels.begin(), match.seat_labels.end(),
			[](const std::wstring& label) { return label == L"Replay"; }) &&
			std::count(match.seat_labels.begin(), match.seat_labels.end(), L"Bot: paint") == 3,
			"The refused replay's HUDs say Bot again, not Replay");
		require(impl.execute("god off").ok && !match.god, "god off");
		require(!impl.execute("play cpu").ok && log_contains(log, "a replay never matches across step sizes",
			DebugSeverity::error), "and play itself refuses once the step is known");
		update_match(director, match, keyboard_step(0), dt);

		// A replay armed and then left behind does not take over the next match.
		require(impl.execute("play cpu").ok && impl.execute("menu").ok &&
			director.before_match_update(match, dt) && !impl.playing() &&
			log_contains(log, "play cpu: disarmed (the match was left)", DebugSeverity::warning),
			"Leaving the match disarms the replay it queued");
		match.build();
		require(!impl.playing() && impl.status_strip().find("BOTS 3x paint") != std::string::npos,
			"The next match is a live one, with its bots");

		// From the menus: play starts the match with the recorded settings.
		director.detach_match(match);
		require(impl.execute("play cpu").ok && impl.request().stage == std::optional<std::string>("movement_course"),
			"play in the menus queues the recorded stage");
		FakePage page;
		page.start_result = true;
		require(director.before_page_update(page, dt) && page.starts == 1 &&
			page.started.player_count() == 4 && page.started.stage() == "movement_course",
			"and the main menu starts it with the recorded settings");
		CpuMatch fresh(world, director);
		fresh.settings = page.started;
		director.attach_match(fresh);
		fresh.build();
		require(impl.playing(), "The match started from the menus is the replay");
		const int matched_before = count_of_lines(log, "replay cpu: MATCH");
		drive(director, fresh, dt, 4000, [&] { return !impl.playing() || impl.level_updates() >= length; });
		require(count_of_lines(log, "replay cpu: MATCH") == matched_before + 1, "and it matches");
        // Exercise actual active Level fingerprints and record/play with the
        // switch on, as it ships (POL#30). This remains a CPU determinism check.
        // A completed replay retains its input player until explicitly stopped;
        // recording correctly refuses that attached player, even after MATCH.
        const DebugStatus stopped_replay = impl.execute("play stop");
        require(stopped_replay.ok && !impl.playing(),
            "Cannot release the completed replay before active recording: " + stopped_replay.message);
        require(impl.execute("pause off").ok && tuning.player().paint_underfoot.enabled,
            "The active replay fixture expects paint underfoot to ship enabled");
        const std::string underfoot_name = "pol36_active_" + std::to_string(_getpid());
        const DebugStatus underfoot_record = impl.execute("record " + underfoot_name + " 600");
        require(underfoot_record.ok, "Cannot queue actual paint-underfoot recording: " + underfoot_record.message);
        drive(director, fresh, dt, 2000, [&] { return impl.recording(); });
        require(impl.recording(), "Active recording did not start after its fresh build");
        bool consumed_owned_step = false;
        drive(director, fresh, dt, 2000, [&]
        {
            if (fresh.level)
            {
                for (int seat = 0; seat < fresh.level->player_count(); ++seat)
                {
                    const auto effect = fresh.level->player(seat).paint_underfoot_state();
                    consumed_owned_step |= effect.enabled && effect.step_team != PlayerTeam::none;
                }
            }
            return !impl.recording();
        });
        require(!impl.recording() && consumed_owned_step, "Active replay control never consumed a nonneutral step_team");
        const std::filesystem::path underfoot_path = std::filesystem::path(labrador::widen(
            directory_consts::replay_directory())) / labrador::path_from_utf8(underfoot_name + ".json");
        const ReplayFile underfoot = ReplayFile::read(underfoot_path);
        require(underfoot.updates == 600 && !underfoot.final_print.seats.empty() &&
            std::all_of(underfoot.final_print.seats.begin(), underfoot.final_print.seats.end(),
                [](const MatchFingerprint::Seat& seat) { return seat.paint_underfoot; }),
            "Actual active fingerprints omitted their future-affecting effect state");
        require(impl.execute("play " + underfoot_name).ok && director.before_match_update(fresh, dt) && impl.playing(),
            "Cannot build actual paint-underfoot replay");
        drive(director, fresh, dt, 4000, [&] { return !impl.playing() || impl.level_updates() >= 600; });
        require(log_contains(log, "replay " + underfoot_name + ": MATCH (600 updates", DebugSeverity::info),
            "Actual paint-underfoot replay diverged");
        require(tuning.player().paint_underfoot.enabled,
            "Active replay fixture changed the shipped paint-underfoot switch");
		// HYG#39: with no seed, a recording writes the round seed the build
		// drew, and playback builds from that one, not from a new draw.
		// A finished replay holds its last frame on a paused clock.
		require(impl.execute("play stop").ok && !impl.playing() && impl.execute("seed off").ok &&
			impl.execute("pause off").ok, "Cannot leave the seeded replay for an unseeded recording");
		const std::string unseeded_name = "hyg39_unseeded_" + std::to_string(_getpid());
		fresh.drawn_seed = 90210u;
		require(impl.execute("record " + unseeded_name + " 120").ok, "Cannot queue an unseeded recording");
		drive(director, fresh, dt, 2000, [&] { return impl.recording(); });
		drive(director, fresh, dt, 2000, [&] { return !impl.recording(); });
		require(!impl.recording(), "The unseeded recording did not finish");
		const std::filesystem::path unseeded_path = std::filesystem::path(labrador::widen(
			directory_consts::replay_directory())) / labrador::path_from_utf8(unseeded_name + ".json");
		const ReplayFile unseeded = ReplayFile::read(unseeded_path);
		require(unseeded.updates == 120 && unseeded.seed == 90210u && unseeded.tape.seed() == 90210u,
			"An unseeded recording did not write the round seed it was built from");
		// A replay's build re-seeds rand() with the round seed it overrides.
		std::srand(90210u); const int after_round = std::rand(); std::srand(1u);
		fresh.drawn_seed = 4321u;
		require(impl.execute("play " + unseeded_name).ok && director.before_match_update(fresh, dt) && impl.playing(),
			"Cannot build the unseeded recording's replay");
		require(std::rand() == after_round, "Playback did not build from the recorded round seed");
		drive(director, fresh, dt, 4000, [&] { return !impl.playing() || impl.level_updates() >= 120; });
		require(log_contains(log, "replay " + unseeded_name + ": MATCH (120 updates", DebugSeverity::info),
			"An unseeded recording did not replay from its own round seed");
		require(impl.execute("play stop").ok, "Cannot stop the unseeded replay");
		// 0-update Umbrella recording saves cleanly without throwing in validate_canopies.
		{
			const std::string zero_name = "zero_umbrella_" + std::to_string(_getpid());
			require(impl.execute("seed 7").ok && impl.execute("stage close_quarters").ok &&
				impl.execute("players 1").ok && impl.execute("weapon 1 umbrella").ok &&
				impl.execute("record " + zero_name + " 60").ok &&
				director.before_match_update(fresh, dt) && impl.recording() &&
				impl.level_updates() == 0 && impl.execute("record stop").ok && !impl.recording(),
				"Cannot record and stop a 0-update Umbrella match");
			const std::filesystem::path zero_path = std::filesystem::path(labrador::widen(
				directory_consts::replay_directory())) / labrador::path_from_utf8(zero_name + ".json");
			const ReplayFile zero_file = ReplayFile::read(zero_path);
			require(zero_file.updates == 0, "0-update Umbrella replay did not reload cleanly");
			std::error_code ignored_zero;
			std::filesystem::remove(zero_path, ignored_zero);
		}
		fresh.drawn_seed = 0;
		{ std::error_code ignored_unseeded; std::filesystem::remove(unseeded_path, ignored_unseeded); }
		// F025: record/record stop disarm clears its own restart, bare record
		// disarms, overlapping armed/series requests and extra stop args fail.
		{
			require(impl.execute("record foo").ok && impl.request().restart,
				"F025: arming a recording in a match queues a restart");
			require(!impl.execute("record bar").ok,
				"F025: arming a second recording while armed is refused");
			require(!impl.execute("record stop extra").ok,
				"F025: record stop rejects trailing arguments");
			require(!impl.execute("play stop extra").ok,
				"F025: play stop rejects trailing arguments");
			require(impl.execute("record stop").ok && !impl.request().restart,
				"F025: record stop disarms and clears the restart it queued");
			require(impl.execute("record foo").ok && impl.request().restart &&
				impl.execute("record").ok && !impl.request().restart,
				"F025: bare record while armed disarms and clears the restart it queued");
			require(impl.execute("record series_overlap").ok, "F025: arm series recording");
			fresh.build();
			require(impl.recording(), "F025: series recording started");
			fresh.level->finish_immediately();
			std::ignore = director.after_match_step(fresh);
			require(!impl.recording() && impl.record_continues(),
				"F025: round ending leaves a continuing record series");
			require(!impl.execute("record other").ok &&
				log_contains(log, "record stop first", DebugSeverity::error),
				"F025: arming a new recording while a series waits is refused");
			require(impl.execute("record stop").ok && !impl.record_continues(),
				"F025: record stop ends the waiting series");
			std::error_code ignored_series;
			std::filesystem::remove(std::filesystem::path(labrador::widen(
				directory_consts::replay_directory())) / L"series_overlap.json", ignored_series);
		}
		// F110: stage/players/weapon/seat clear an armed replay's request_.exact
		// instead of leaving edits silently ignored.
		{
			impl.log().clear();
			require(impl.execute("play cpu").ok && impl.request().exact.has_value(),
				"F110: play cpu arms request_.exact");
			require(impl.execute("stage movement_course").ok &&
				!impl.request().exact.has_value() &&
				impl.request().stage == "movement_course" &&
				log_contains(log, "disarmed (replaced by a new match request)", DebugSeverity::warning),
				"F110: stage clears an armed replay and preserves the queued stage");
			impl.log().clear();
			require(impl.execute("play cpu").ok && impl.request().exact.has_value(),
				"F110: play cpu arms request_.exact before players");
			require(impl.execute("players 2").ok &&
				!impl.request().exact.has_value() &&
				!impl.request().stage.has_value() &&
				impl.request().players == 2 &&
				log_contains(log, "disarmed (replaced by a new match request)", DebugSeverity::warning),
				"F110: players clears an armed replay and its stage while queuing players");
		}
		// Wave 2 (C45): armed play refuses side-door mutations, and arming
		// record or play clears any queued pending_goto_.
		{
			impl.log().clear();
			require(impl.execute("play cpu").ok, "C45: arm play cpu");
			require(!impl.execute("tune tuning.player.gravity 2600").ok,
				"C45: tune refused while play is armed");
			require(!impl.execute("reload").ok,
				"C45: reload refused while play is armed");
			require(!impl.execute("goto high_step").ok,
				"C45: goto refused while play is armed");
			require(impl.execute("play stop").ok, "C45: disarm play cpu");

			impl.log().clear();
			require(impl.execute("stage movement_course").ok, "C45: queue stage");
			require(impl.execute("goto high_step").ok, "C45: queue goto");
			require(impl.execute("record goto_clear").ok, "C45: arm record");
			require(!impl.execute("goto high_step").ok,
				"C45: goto refused while record is armed");
			require(log_contains(log, "dropped queued goto high_step", DebugSeverity::warning),
				"C45: arming record drops queued goto");
			require(impl.execute("record stop").ok, "C45: disarm record");
		}
		director.detach_match(fresh);
		impl.execute("bot off");
		impl.execute("seed off");
		std::error_code ignored;
		std::filesystem::remove(saved, ignored);
		return "real Level";
	}
}
#endif
