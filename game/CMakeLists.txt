# Every game source except the entry point and the two platform adapters. The
# executable and the acceptance probes link this one library, so a probe sees
# the game exactly as the executable does without reaching into its objects.
add_library(colourwars_game STATIC
    crash_record.cpp
    directory_consts.cpp
    fatal_report.cpp
    game_data.cpp

    ai/bot_random.cpp
    ai/match_bot.cpp
    ai/match_bot_ascent.cpp
    ai/match_bot_ballistics.cpp
    ai/match_bot_combat.cpp
    ai/match_bot_driver.cpp
    ai/match_bot_locomotion.cpp
    ai/match_bot_navigation.cpp
    ai/match_bot_ramp.cpp

    carried/animation_object.cpp
    carried/camera_tools.cpp
    carried/moving_object.cpp
    carried/sound_bank_object.cpp
    carried/text_drop_shadow.cpp
    carried/ui_text_drop_shadow.cpp

    config/content_validation.cpp
    config/content_value.cpp
    config/drawable_text.cpp
    config/initial_display.cpp
    config/locale.cpp
    config/settings_session.cpp
    config/sound_groups.cpp
    config/stage_catalog.cpp
    config/stage_loading.cpp
    config/stage_scan_diagnostics.cpp
    config/text_wrap.cpp
    config/tuning.cpp
    config/tuning_validation.cpp
    config/tunnelling_limits.cpp

    config/presentation/menu_geometry.cpp
    config/presentation/presentation.cpp
    config/presentation/presentation_menu_text.cpp
    config/presentation/presentation_read_match.cpp
    config/presentation/presentation_read_menu.cpp
    config/presentation/presentation_validation.cpp
    config/presentation/presentation_validation_assets.cpp
    config/presentation/presentation_validation_catalog.cpp
    config/presentation/presentation_validation_end.cpp
    config/presentation/presentation_validation_menu.cpp
    config/presentation/presentation_validation_metrics.cpp
    config/presentation/presentation_validation_options.cpp
    config/presentation/presentation_validation_pause.cpp
    config/presentation/presentation_validation_results.cpp
    config/presentation/presentation_validation_settings.cpp
    config/presentation/presentation_validation_setup.cpp
    config/presentation/presentation_validation_stage.cpp
    config/presentation/presentation_validation_stage_scan.cpp
    config/presentation/presentation_validation_text.cpp

    debug/debug_director.cpp
    debug/debug_director_hooks.cpp
    debug/debug_director_impl.cpp
    debug/debug_overlay_draw.cpp
    debug/debug_status_text.cpp
    debug/shader_playground.cpp

    debug/capture/debug_perf.cpp
    debug/capture/debug_screenshot.cpp

    debug/commands/debug_command.cpp
    debug/commands/debug_entry.cpp
    debug/commands/debug_log.cpp
    debug/commands/debug_registry.cpp
    debug/commands/debug_tokenizer.cpp
    debug/commands/debug_variable.cpp
    debug/commands/game_commands.cpp
    debug/commands/player_commands.cpp
    debug/commands/view_commands.cpp

    debug/console/debug_console_state.cpp
    debug/console/debug_console_view.cpp
    debug/console/debug_menu_model.cpp
    debug/console/debug_menu_page.cpp
    debug/console/debug_text_field.cpp

    debug/input/bind_commands.cpp
    debug/input/debug_background.cpp
    debug/input/debug_binds.cpp
    debug/input/debug_chord.cpp
    debug/input/debug_keys.cpp

    debug/replay/bot.cpp
    debug/replay/bot_driver.cpp
    debug/replay/debug_clock.cpp
    debug/replay/match_fingerprint.cpp
    debug/replay/match_plan.cpp
    debug/replay/replay.cpp
    debug/replay/replay_commands.cpp
    debug/replay/timelapse_commands.cpp

    debug/script/debug_files.cpp
    debug/script/debug_script.cpp
    debug/script/debug_script_runner.cpp
    debug/script/debug_wait.cpp
    debug/script/script_commands.cpp

    debug/tune/json_spans.cpp
    debug/tune/tune_commands.cpp
    debug/tune/tune_document.cpp
    debug/tune/tune_scope.cpp
    debug/tune/tune_target.cpp

    input/action_bindings.cpp
    input/controls_text.cpp
    input/input_bindings.cpp
    input/rumble.cpp

    match/match_setup.cpp
    match/round_tape.cpp
    match/series_stage_rule.cpp
    match/session.cpp

    objects/airbrush_shadow.cpp
    objects/arena_backdrop.cpp
    objects/backdrop_splats.cpp
    objects/blocked_shot_feedback.cpp
    objects/collider.cpp
    objects/collision_object_type.cpp
    objects/combat_feedback.cpp
    objects/countdown_art.cpp
    objects/countdown_cards.cpp
    objects/crude_drawing.cpp
    objects/cursor_marker_overlay.cpp
    objects/debug_text.cpp
    objects/drifting_visual.cpp
    objects/figure_acting.cpp
    objects/figure_person.cpp
    objects/fixed_slab_geometry.cpp
    objects/fixed_slab_paintable.cpp
    objects/fixed_slab_shadow.cpp
    objects/horizontal_motion.cpp
    objects/idle_drip.cpp
    objects/interface_gameplay.cpp
    objects/level.cpp
    objects/level_audio.cpp
    objects/level_bot_world.cpp
    objects/level_builder.cpp
    objects/level_combat.cpp
    objects/level_dev_tools.cpp
    objects/level_draw.cpp
    objects/level_end_info.cpp
    objects/level_intro.cpp
    objects/level_loaded_info.cpp
    objects/level_object_builder.cpp
    objects/level_opening.cpp
    objects/level_practice.cpp
    objects/level_structures.cpp
    objects/match_audio.cpp
    objects/match_opening.cpp
    objects/match_random.cpp
    objects/match_voices.cpp
    objects/monitor.cpp
    objects/movement_audio.cpp
    objects/movement_feedback.cpp
    objects/paint_audio.cpp
    objects/paint_fill.cpp
    objects/paint_fill_draw.cpp
    objects/paint_tile.cpp
    objects/paper_card.cpp
    objects/player.cpp
    objects/player_audio.cpp
    objects/player_badge.cpp
    objects/player_builder.cpp
    objects/player_camera.cpp
    objects/player_combat.cpp
    objects/player_figure.cpp
    objects/player_identity_hud.cpp
    objects/player_input.cpp
    objects/practice_lessons.cpp
    objects/projectile.cpp
    objects/projectile_ball.cpp
    objects/projectile_builder.cpp
    objects/projectile_contacts.cpp
    objects/projectile_grenade.cpp
    objects/projectile_jet.cpp
    objects/projectile_mist.cpp
    objects/projectile_pellet.cpp
    objects/projectile_planted.cpp
    objects/projectile_rolling.cpp
    objects/projectile_spray.cpp
    objects/projectile_sprinkler.cpp
    objects/projectile_wall.cpp
    objects/respawn_redraw.cpp
    objects/reveal_art.cpp
    objects/round_shot_shape.cpp
    objects/screen_cursor.cpp
    objects/seat_commands.cpp
    objects/shot_retirements.cpp
    objects/silhouette.cpp
    objects/stage.cpp
    objects/structure.cpp
    objects/structure_paintable.cpp
    objects/structure_paintable_draw.cpp
    objects/sub_weapon.cpp
    objects/team_colour.cpp
    objects/team_gate_structure_paintable.cpp
    objects/teammate_marker.cpp
    objects/teammate_markers.cpp
    objects/terrain_material.cpp
    objects/terrain_material_drawings.cpp
    objects/translated_airbrush_shadow.cpp
    objects/translating_structure_paintable.cpp
    objects/view_shake.cpp
    objects/weapon.cpp
    objects/weapon_bucket.cpp
    objects/weapon_builder.cpp
    objects/weapon_details.cpp
    objects/weapon_feedback.cpp
    objects/weapon_motion.cpp
    objects/weapon_roller.cpp
    objects/weapon_sniper.cpp
    objects/weapon_umbrella.cpp
    objects/weapon_umbrella_draw.cpp

    save/atomic_file.cpp
    save/last_match_setup.cpp
    save/match_records.cpp
    save/play_settings_json.cpp
    save/player_profiles.cpp
    save/png_capture.cpp
    save/save.cpp
    save/save_profiles.cpp

    states/connection_audio.cpp
    states/controls_settings_menu.cpp
    states/display_confirmation.cpp
    states/display_settings_trial.cpp
    states/end_menu.cpp
    states/game_level_dev_tools.cpp
    states/game_level_replay.cpp
    states/game_level_rumble.cpp
    states/game_states.cpp
    states/graphics_settings_menu.cpp
    states/keyboard_key_capture.cpp
    states/keyboard_keys_menu.cpp
    states/loadout_choice.cpp
    states/main_menu.cpp
    states/main_menu_credits.cpp
    states/main_menu_exit.cpp
    states/main_menu_how_to_play.cpp
    states/main_menu_mode_select.cpp
    states/main_menu_options.cpp
    states/main_menu_players.cpp
    states/main_menu_quick_match.cpp
    states/main_menu_route.cpp
    states/main_menu_stage_select.cpp
    states/main_menu_team_select.cpp
    states/main_menu_weapon_select.cpp
    states/match_suspension.cpp
    states/menu_content_validation.cpp
    states/menu_context.cpp
    states/menu_focus_motion.cpp
    states/menu_input.cpp
    states/menu_page.cpp
    states/menu_paint_backdrop.cpp
    states/menu_panel.cpp
    states/option_row.cpp
    states/pad_buttons_menu.cpp
    states/pause_menu.cpp
    states/player_label.cpp
    states/profiles_menu.cpp
    states/prompt_bar.cpp
    states/results_accent_artwork.cpp
    states/results_audio.cpp
    states/results_menu.cpp
    states/resume_audio.cpp
    states/resume_countdown.cpp
    states/screen_music.cpp
    states/settings_panel_page.cpp
    states/stage_preview.cpp
    states/stick_settings_menu.cpp
    states/user_stage_refusals_menu.cpp
    states/wrapped_text_drop_shadow.cpp
)
# Resolve game includes from this repository's root.
target_include_directories(colourwars_game PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/.."
)

# Save serialization and Debug JSON spans use the vendored RapidJSON headers.
# SYSTEM keeps third-party headers outside the game's /W4 /WX checks.
target_include_directories(colourwars_game SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../external/rapidjson/include"
)
target_link_libraries(colourwars_game
    PUBLIC
        LabradorEngine
        comctl32
        shell32
    PRIVATE
        labrador_settings
        labrador_strict_warnings
)
target_precompile_headers(colourwars_game PRIVATE pch.h)

# The playground and its embedded shader are absent from non-Debug builds.
# Presets use single-config Ninja; the C++ gate still comes from _DEBUG.
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    labrador_add_material(colourwars_game colourwars_shader_playground
        SOURCE shaders/shader_playground.hlsl
        DEPENDS shaders/desktop_90s.hlsli shaders/crt_monitors.hlsli)
endif()

# The platform adapters are libraries of their own, so a probe chooses each by
# linking it or supplying its own definitions: make_rumble_sink() for the motor
# adapter, DisplayAwake's default constructor for the display-idle request.
# Each implements a seam the game library declares, so it builds against that
# library's headers and precompiled header; the game library never names them.
add_library(colourwars_rumble_gamepads STATIC input/rumble_gamepads.cpp)
add_library(colourwars_display_awake STATIC display_awake.cpp)
foreach(adapter IN ITEMS colourwars_rumble_gamepads colourwars_display_awake)
    target_link_libraries(${adapter} PRIVATE colourwars_game labrador_settings labrador_strict_warnings)
    target_precompile_headers(${adapter} REUSE_FROM colourwars_game)
endforeach()

add_executable(ColourWars WIN32
    main.cpp
    resource.rc
    settings.manifest
)
file(CONFIGURE OUTPUT "${PROJECT_BINARY_DIR}/generated/game/graphics_build.h"
    CONTENT [=[#pragma once
#cmakedefine01 LABRADOR_D3D_SOFTWARE_TEST
]=])
# REL#7: the Release PDB. /DEBUG turns /OPT:REF and /OPT:ICF off unless they
# are named, and /PDBALTPATH:%_PDB% records the PDB's file name without the
# build machine's path. CI uploads the PDB; the ZIP leaves it out.
if(MSVC)
    target_link_options(ColourWars PRIVATE
        "$<$<CONFIG:Release>:/DEBUG:FULL;/OPT:REF;/OPT:ICF;/PDBALTPATH:%_PDB%>")
endif()
target_link_libraries(ColourWars PRIVATE
    colourwars_game
    colourwars_rumble_gamepads
    colourwars_display_awake
    labrador_settings
    labrador_strict_warnings
)
target_precompile_headers(ColourWars REUSE_FROM colourwars_game)

# The engine-free contracts the editor shares include only the standard library
# and each other. Building the game or the editor library runs the check.
add_custom_target(colourwars_check_contract_includes ALL
    COMMAND "${CMAKE_COMMAND}"
        "-DCONTRACTS_DIR=${CMAKE_CURRENT_SOURCE_DIR}/contracts"
        -P "${PROJECT_SOURCE_DIR}/cmake/check_contract_includes.cmake"
    COMMENT "Checking game/contracts/ includes"
    VERBATIM
)
add_dependencies(colourwars_game colourwars_check_contract_includes)

# The layering facts docs/architecture.md lists under "Dependency direction":
# no states/ include or GameData under objects/, ai/ and carried/, carried/
# alone, ai/ reaching objects/ only through value headers, and the three-header
# Debug seam. Building the game library runs the check.
add_custom_target(colourwars_check_layer_includes ALL
    COMMAND "${CMAKE_COMMAND}"
        "-DGAME_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
        -P "${PROJECT_SOURCE_DIR}/cmake/check_layer_includes.cmake"
    COMMENT "Checking game/ layering includes"
    VERBATIM
)
add_dependencies(colourwars_game colourwars_check_layer_includes)

add_custom_target(colourwars_build_info
    COMMAND "${CMAKE_COMMAND}"
        "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
        "-DVERSION=${PROJECT_VERSION}"
        "-DOUTPUT_DIR=${PROJECT_BINARY_DIR}/generated"
        "-DCONFIG=$<CONFIG>"
        "-DRENDER_BACKEND=${LABRADOR_RENDER_BACKEND}"
        "-DAUDIO_BACKEND=${LABRADOR_AUDIO_BACKEND}"
        -P "${PROJECT_SOURCE_DIR}/cmake/write_build_info.cmake"
    BYPRODUCTS "${PROJECT_BINARY_DIR}/generated/game/build_info.h"
        "${PROJECT_BINARY_DIR}/generated/build-info.txt"
    VERBATIM
)
add_dependencies(colourwars_game colourwars_build_info)

# The Debug developer console's `reload` reads tuning and presentation from the
# source tree, so edits apply without a rebuild, `tune.save` writes edits back
# to it, and `exec` finds the shipped review scripts in scripts/debug. Generated
# at configure time and included only by Debug-only translation units
# (game/debug/tune/tune_commands.cpp and game/debug/script/script_commands.cpp)
# and the debug_console probe; Release never includes it, so its executable
# carries no source path.
file(CONFIGURE OUTPUT "${PROJECT_BINARY_DIR}/generated/game/source_paths.h"
    CONTENT "#pragma once

// Generated by game/CMakeLists.txt. Debug-only: see game/debug/tune/tune_commands.cpp
// and game/debug/script/script_commands.cpp.
namespace source_paths
{
	inline constexpr char content_directory[] = R\"colourwars(${CMAKE_CURRENT_SOURCE_DIR}/content)colourwars\";
	inline constexpr char scripts_directory[] = R\"colourwars(${PROJECT_SOURCE_DIR}/scripts/debug)colourwars\";
}
"
    @ONLY)
# resource.rc stamps the executable's VERSIONINFO from project(VERSION) - the
# same number as CPACK_PACKAGE_VERSION. Version only, written at configure
# time: the revision stays in build_info.h and build-info.txt, so a commit does
# not recompile the resource.
file(CONFIGURE OUTPUT "${PROJECT_BINARY_DIR}/generated/game/version.rc.h"
    CONTENT "#pragma once

// Generated by game/CMakeLists.txt from project(VERSION); read by game/resource.rc.
#define COLOURWARS_VERSION_NUMBERS ${PROJECT_VERSION_MAJOR},${PROJECT_VERSION_MINOR},${PROJECT_VERSION_PATCH},0
#define COLOURWARS_VERSION_STRING \"${PROJECT_VERSION}\"
"
    @ONLY)
target_include_directories(colourwars_game PUBLIC "${PROJECT_BINARY_DIR}/generated")

# Stage the same reviewed assets as Release, pruning stale files only inside
# the build's five owned content directories. Root DLLs and other outputs stay.
# Run every build so asset-only edits/removals need no executable relink.
add_custom_target(colourwars_content ALL
    COMMAND "${CMAKE_COMMAND}"
        "-DCONTENT_DIR=${CMAKE_CURRENT_SOURCE_DIR}/content"
        "-DBUILD_DIR=${PROJECT_BINARY_DIR}"
        "-DSTAGE_DIR=$<TARGET_FILE_DIR:ColourWars>"
        -P "${PROJECT_SOURCE_DIR}/cmake/stage_runtime_assets.cmake"
    VERBATIM
)
add_dependencies(ColourWars colourwars_content)
