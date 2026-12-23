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

    objects/team_colour.cpp

    objects/hud/cursor_marker_overlay.cpp
    objects/hud/debug_text.cpp
    objects/hud/player_identity_hud.cpp
    objects/hud/teammate_marker.cpp
    objects/hud/teammate_markers.cpp

    objects/level/interface_gameplay.cpp
    objects/level/level.cpp
    objects/level/level_audio.cpp
    objects/level/level_bot_world.cpp
    objects/level/level_builder.cpp
    objects/level/level_combat.cpp
    objects/level/level_dev_tools.cpp
    objects/level/level_draw.cpp
    objects/level/level_end_info.cpp
    objects/level/level_intro.cpp
    objects/level/level_loaded_info.cpp
    objects/level/level_object_builder.cpp
    objects/level/level_opening.cpp
    objects/level/level_practice.cpp
    objects/level/level_structures.cpp
    objects/level/match_audio.cpp
    objects/level/match_random.cpp
    objects/level/match_voices.cpp
    objects/level/practice_lessons.cpp
    objects/level/seat_commands.cpp
    objects/level/stage.cpp
    objects/level/view_shake.cpp

    objects/opening/countdown_art.cpp
    objects/opening/countdown_cards.cpp
    objects/opening/match_opening.cpp
    objects/opening/monitor.cpp
    objects/opening/reveal_art.cpp
    objects/opening/screen_cursor.cpp
    objects/opening/silhouette.cpp

    objects/player/figure_acting.cpp
    objects/player/figure_person.cpp
    objects/player/movement_audio.cpp
    objects/player/movement_feedback.cpp
    objects/player/player.cpp
    objects/player/player_audio.cpp
    objects/player/player_badge.cpp
    objects/player/player_builder.cpp
    objects/player/player_camera.cpp
    objects/player/player_combat.cpp
    objects/player/player_figure.cpp
    objects/player/player_input.cpp
    objects/player/respawn_redraw.cpp

    objects/terrain/horizontal_motion.cpp

    objects/projectiles/projectile.cpp
    objects/projectiles/projectile_ball.cpp
    objects/projectiles/projectile_builder.cpp
    objects/projectiles/projectile_contacts.cpp
    objects/projectiles/projectile_grenade.cpp
    objects/projectiles/projectile_jet.cpp
    objects/projectiles/projectile_mist.cpp
    objects/projectiles/projectile_pellet.cpp
    objects/projectiles/projectile_planted.cpp
    objects/projectiles/projectile_rolling.cpp
    objects/projectiles/projectile_spray.cpp
    objects/projectiles/projectile_sprinkler.cpp
    objects/projectiles/projectile_wall.cpp

    objects/terrain/airbrush_shadow.cpp
    objects/terrain/arena_backdrop.cpp
    objects/terrain/backdrop_splats.cpp
    objects/terrain/collider.cpp
    objects/terrain/collision_object_type.cpp
    objects/terrain/crude_drawing.cpp
    objects/terrain/drifting_visual.cpp
    objects/terrain/fixed_slab_geometry.cpp
    objects/terrain/fixed_slab_paintable.cpp
    objects/terrain/fixed_slab_shadow.cpp
    objects/terrain/paint_fill.cpp
    objects/terrain/paint_fill_draw.cpp
    objects/terrain/paint_tile.cpp
    objects/terrain/paper_card.cpp
    objects/terrain/structure.cpp
    objects/terrain/structure_paintable.cpp
    objects/terrain/structure_paintable_draw.cpp
    objects/terrain/team_gate_structure_paintable.cpp
    objects/terrain/terrain_material.cpp
    objects/terrain/terrain_material_drawings.cpp
    objects/terrain/translated_airbrush_shadow.cpp
    objects/terrain/translating_structure_paintable.cpp

    objects/weapons/blocked_shot_feedback.cpp
    objects/weapons/combat_feedback.cpp
    objects/weapons/idle_drip.cpp
    objects/weapons/paint_audio.cpp
    objects/weapons/round_shot_shape.cpp
    objects/weapons/shot_retirements.cpp
    objects/weapons/sub_weapon.cpp
    objects/weapons/weapon.cpp
    objects/weapons/weapon_bucket.cpp
    objects/weapons/weapon_builder.cpp
    objects/weapons/weapon_details.cpp
    objects/weapons/weapon_feedback.cpp
    objects/weapons/weapon_motion.cpp
    objects/weapons/weapon_roller.cpp
    objects/weapons/weapon_sniper.cpp
    objects/weapons/weapon_umbrella.cpp
    objects/weapons/weapon_umbrella_draw.cpp

    save/atomic_file.cpp
    save/last_match_setup.cpp
    save/match_records.cpp
    save/play_settings_json.cpp
    save/player_profiles.cpp
    save/png_capture.cpp
    save/save.cpp
    save/save_profiles.cpp

    states/connection_audio.cpp
    states/menu_content_validation.cpp
    states/menu_context.cpp
    states/menu_focus_motion.cpp
    states/menu_input.cpp
    states/menu_page.cpp
    states/menu_panel.cpp
    states/option_row.cpp
    states/player_label.cpp
    states/prompt_bar.cpp
    states/screen_music.cpp
    states/wrapped_text_drop_shadow.cpp

    states/main_menu/loadout_choice.cpp
    states/main_menu/main_menu.cpp
    states/main_menu/main_menu_credits.cpp
    states/main_menu/main_menu_exit.cpp
    states/main_menu/main_menu_how_to_play.cpp
    states/main_menu/main_menu_mode_select.cpp
    states/main_menu/main_menu_options.cpp
    states/main_menu/main_menu_players.cpp
    states/main_menu/main_menu_quick_match.cpp
    states/main_menu/main_menu_route.cpp
    states/main_menu/main_menu_stage_select.cpp
    states/main_menu/main_menu_team_select.cpp
    states/main_menu/main_menu_weapon_select.cpp
    states/main_menu/menu_paint_backdrop.cpp
    states/main_menu/stage_preview.cpp
    states/main_menu/user_stage_refusals_menu.cpp

    states/match/end_menu.cpp
    states/match/game_level_dev_tools.cpp
    states/match/game_level_replay.cpp
    states/match/game_level_rumble.cpp
    states/match/game_states.cpp
    states/match/match_suspension.cpp
    states/match/pause_menu.cpp
    states/match/results_accent_artwork.cpp
    states/match/results_audio.cpp
    states/match/results_menu.cpp
    states/match/resume_audio.cpp
    states/match/resume_countdown.cpp

    states/settings/controls_settings_menu.cpp
    states/settings/display_confirmation.cpp
    states/settings/display_settings_trial.cpp
    states/settings/graphics_settings_menu.cpp
    states/settings/keyboard_key_capture.cpp
    states/settings/keyboard_keys_menu.cpp
    states/settings/pad_buttons_menu.cpp
    states/settings/profiles_menu.cpp
    states/settings/settings_panel_page.cpp
    states/settings/stick_settings_menu.cpp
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
