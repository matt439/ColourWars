#include "game/pch.h"
#include "game/graphics_build.h"
#include "game/config/crt_trial.h"
#include "engine/app/application.h"
#include "engine/app/content_root.h"
#include "engine/app/motion_preference.h"
#include "engine/core/file_path.h"
#include "game/config/content_validation.h"
#include "game/states/menu_content_validation.h"
#include "game/directory_consts.h"
#include "game/crash_record.h"
#include "game/fatal_report.h"
#include "game/debug/debug_director.h"
#include "game/game_data.h"
#include "game/config/locale.h"
#include "game/config/presentation/presentation.h"
#include "game/config/tuning.h"
#include "game/states/match/game_states.h"
#include "game/save/save.h"
#include "game/config/settings_session.h"
#include "game/config/initial_display.h"
#include "game/contracts/simulation.h"
#include "engine/core/step_timer.h"
#include "game/config/sound_groups.h"
#include "game/config/stage_catalog.h"
#include "game/config/stage_loading.h"
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

using namespace directory_consts;
using namespace labrador;

// simulation.h restates the engine's tick rate; the step it derives must be
// the one StepTimer hands every update at target_fps = simulation::simulation_hz.
static_assert(StepTimer::TicksPerSecond == simulation::simulation_ticks_per_second &&
	simulation::seconds_per_step == static_cast<float>(StepTimer::TicksToSeconds(StepTimer::TicksPerSecond / simulation::simulation_hz)),
	"SECONDS_PER_STEP is not the engine's fixed step");

// Indicates to hybrid graphics systems to prefer the discrete part by default.
extern "C"
{
	__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

int WINAPI wWinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPWSTR, _In_ int)
{
	// Before anything can fail: an unhandled structured exception or a
	// terminate on this thread still leaves a record (REV#63).
	install_crash_handlers();
	FailurePhase phase = FailurePhase::preferences;
	// The crash record's phase moves with the caught one.
	const auto advance = [&phase](FailurePhase next) noexcept
	{
		phase = next;
		set_crash_phase(next);
	};
	try
	{
		// Seed the menus' Random picks (teams, weapon, stage) and the draw of
		// each round's seed; a build itself draws only from MatchRandom.
		std::srand(static_cast<unsigned int>(std::time(nullptr)));

		const InitialDisplay initial_display = initial_display_for_primary_monitor();
		// Reduce effects from Windows applies only to a fresh save (POL#49).
		Save save(initial_display.resolution, initial_display.fullscreen,
			labrador::prefers_reduced_motion());
		save.load_save_file();
		// This run's settings: the save's, with any worn profiles laid over them.
		SettingsSession settings_session(save);
        // The optional Debug playground owns the single post pass for this
        // launch. Saved preferences remain available to the next normal run.
        const crt_trial::Runtime crt_runtime(save.saved_play_settings().crt_monitor,
            DebugDirector::shader_playground_requested() ? std::optional<bool>(false) :
                crt_trial::environment_override());

		ApplicationOptions options;
        // Four player views plus the crisp physical foreground, only for the trial.
        options.view_capacity = crt_runtime.view_capacity();
		options.window_class_name = L"ColourWarsWindowClass";
		options.window_title = L"Colour Wars";
		options.resolution = save.resolution();
		options.fullscreen = save.fullscreen();
		// The hosted WARP smoke exercises presentation without waiting for a display refresh.
#if LABRADOR_D3D_SOFTWARE_TEST
		options.vsync = false;
#else
		options.vsync = save.vsync();
#endif
		options.target_fps = simulation::simulation_hz;
		options.max_threads = 16;

		// Declare borrowed game resources before Application so they outlive its states.
		// The stage list and level registry, filled in manifest order.
		StageCatalog stage_catalog;

		// The player's stage folder, attached once the manifest has loaded.
		// GameMenu lends it to Stage Select, which rescans as it opens.
		UserStageFolder user_stages;

		// Resolve early content reads beside the executable, as load_manifest does.
		const std::string content_root = executable_directory();

		// Parse tuning and presentation before creating states. Their asset names
		// are validated after the manifest loads; both objects outlive Application.
		// Mutable only through the developer director (Debug `reload`, `tune`
		// and `feedback`); GameData hands everything else const pointers.
		advance(FailurePhase::definitions);
		GameTuning tuning(
			resolved_under(content_root, tuning_path).c_str());

		// The shell's copy, in the language COLOURWARS_LOCALE asks for: its
		// locale file and fallbacks laid over presentation.json, which every
		// check below then judges as it judges the base (docs/localisation.md).
		// Every listed locale must compose, chosen or not.
		const std::string localized_presentation_path = resolved_under(content_root, directory_consts::presentation_path);
		const ActiveLocale locale(Locales::read(resolved_under(content_root, locales_directory)),
			locale_selection::requested_from_environment());
		locale.locales().check_structure(localized_presentation_path);
		Presentation presentation(locale.presentation(localized_presentation_path));

		// Inert in Release. Declared before Application so it outlives every state.
		DebugDirector debug(&tuning, &presentation);

		GameData data;

		advance(FailurePhase::initialization);
		Application app(std::move(options));
		app.initialize();
		fit_initial_window(app, save);
        crt_runtime.initialize(*app.renderer());

		// Register the game's level resource kind. Level definitions survive device
		// restoration, so this kind has no reload callback.
		app.resource_loader()->register_kind("level",
			{
				// Declared levels are required even if marked optional in the manifest.
				[&stage_catalog](const std::string& directory,
					const std::string& name, bool /*optional*/)
				{
					stage_catalog.add(read_stage_definition(directory + name + ".json", name));
				},
				nullptr
			});

		// Asset directories resolve relative to the manifest.
		advance(FailurePhase::manifest);
		app.load_manifest(manifest_path);

		// The player's own stages join after the manifest's, each checked on its
		// own: a broken one is refused with one stderr line and startup goes on.
		user_stages.attach(path_from_utf8(user_stage_directory()),
			UserStageChecks{ &tuning, &presentation, app.render_resources(),
				app.audio_resources(), &settings_session.play_settings() },
			app.audio_resources(), &stage_catalog);
		user_stages.scan();

		// Check every name, stage and authored string against the loaded assets
		// before the first menu. The Debug `reload` command runs the same checks.
		advance(FailurePhase::validation);
		// A shipped stage's title is presentation.json's menu_text.stage_names,
		// whose English must stay its level file's display_name; judged on the
		// base file, whatever the run's locale.
		check_stage_names_agree(localized_presentation_path, stage_catalog.stages());
		validate_shell_content(tuning, presentation, app.render_resources(),
			app.audio_resources(), stage_catalog.level_infos(), stage_catalog.stages(),
			settings_session.play_settings());
		// The saved Music and SFX volumes are group volumes from here on;
		// the Controls page pushes a change through the same call. The check
		// scripts set COLOURWARS_MUTE so the processes they start stay silent.
		sound_groups::set_muted(sound_groups::muted_by_environment());
		sound_groups::assign(*app.audio_resources(), tuning, presentation,
			stage_catalog.level_infos(), stage_catalog.stages());
		sound_groups::apply(*app.audio_resources(), settings_session.play_settings());

		data.set_application(&app);
        data.set_crt_runtime(&crt_runtime);
		data.set_save(&save);
		data.set_settings_session(&settings_session);
		data.set_stage_catalog(&stage_catalog);
		data.set_tuning(&tuning);
		data.set_presentation(&presentation);
		data.set_locale(&locale);
		data.set_debug(&debug);
		debug.attach(&app, &data);

		// "+stage movement_course +players 4" and the like. The CRT has already
		// split the command line for this wide-entry program.
		std::vector<std::wstring> arguments;
		if (__wargv != nullptr)
		{
			for (int i = 1; i < __argc; ++i)
			{
				arguments.emplace_back(__wargv[i]);
			}
		}
		advance(FailurePhase::launch);
		debug.run_launch_arguments(arguments);

		advance(FailurePhase::running);
		return app.run(std::make_unique<GameMenu>(&data, &user_stages));
	}
	catch (...)
	{
		return present_fatal_error(phase, std::current_exception());
	}
}
