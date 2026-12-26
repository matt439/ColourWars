#include "game/pch.h"
#include "game/config/crt_trial.h"
#include "game/config/locale.h"
#include "game/config/sound_groups.h"
#include "game/carried/removed_members.h"
#include "engine/app/application.h"
#include "engine/input/scripted_gamepad_source.h"
#include "engine/core/file_path.h"
#include "engine/render/visual.h"
#include "game/input/input_slots.h"
#include "game/objects/level/level_builder.h"
#include "game/objects/projectiles/projectile_spray.h"
#include "game/objects/weapons/weapon_feedback.h"
#include "game/objects/weapons/combat_feedback.h"
#include "game/objects/weapons/blocked_shot_feedback.h"
#include "game/objects/weapons/idle_drip.h"
#include "game/objects/opening/screen_cursor.h"
#include "game/objects/opening/monitor.h"
#include "game/objects/opening/silhouette.h"
#include "game/objects/player/player_badge.h"
#include "game/objects/opening/countdown_art.h"
#include "game/objects/opening/reveal_art.h"
#include "game/objects/player/figure_acting.h"
#include "game/objects/terrain/drifting_visual.h"
#include "game/objects/terrain/terrain_material.h"
#include "game/objects/terrain/fixed_slab_paintable.h"
#include "game/objects/terrain/fixed_slab_shadow.h"
#include "game/objects/terrain/team_gate_structure_paintable.h"
#include "game/objects/terrain/translating_structure_paintable.h"
#include "game/objects/terrain/translated_draw_scope.h"
#include "game/objects/player/player_builder.h"
#include "game/objects/weapons/weapon_builder.h"
#include "game/game_data.h"
#include "game/states/main_menu/stage_preview.h"
#include "game/states/main_menu/user_stage_refusals_menu.h"
#include "game/states/match/match_start.h"
#include "game/config/stage_loading.h"
#include "game/config/stage_scan_diagnostics.h"
#include "engine/math/triangle.h"
#include "game/states/menu_panel.h"
#include "game/states/match/game_states.h"
#include "game/states/match/end_menu.h"
#include "game/states/match/pause_menu.h"
#include "game/states/match/results_menu.h"
#include "game/states/main_menu/main_menu.h"
#include "game/states/menu_content_validation.h"
#include "game/states/settings/display_confirmation.h"
#include "game/config/presentation/menu_geometry.h"
#include "game/states/settings/controls_settings_menu.h"
#include "game/states/settings/stick_settings_menu.h"
#include "game/states/settings/keyboard_keys_menu.h"
#include "game/states/settings/pad_buttons_menu.h"
#include "game/states/settings/profiles_menu.h"
#include "game/input/controls_text.h"
#include "game/objects/player/stick_response.h"
#include "game/save/save.h"
#include "game/debug/dev_tools.h"
#if COLOURWARS_DEV_TOOLS
#include "game/debug/replay/match_fingerprint.h"
#include "game/debug/debug_director_impl.h"
#include "game/debug/console/debug_console_view.h"
#include "game/debug/capture/debug_perf.h"
#include "game/debug/tune/tune_document.h"
#include "game/debug/replay/hash.h"
#include "game/debug/tune/tune_target.h"
#include "game/debug/replay/replay.h"
#endif

#include <filesystem>
#include <bit>
#include <concepts>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <optional>
#include <string_view>
#include <thread>
#include <cstdio>
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#include <objbase.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include "scripts/probes/painter_visual/fixtures/rumble_sink_fixture.h"
#include "scripts/acceptance/support/probe.h"
#include "scripts/acceptance/support/isolated_save.h"
#include "scripts/acceptance/support/stderr_capture.h"
#include "scripts/acceptance/support/json_fixture.h"
#include "game/contracts/simulation.h"
#include "scripts/acceptance/support/slot_seats.h"
#include "engine/render/text_encoding.h"
#include "scripts/acceptance/support/stage_catalog.h"

#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
// The focused fixture selects Labrador's supported scripted source. It
// outlives the borrowing Application; normal painter binaries keep SDL3 gamepads.
// The authored snapshots remain convenient to edit between explicit polls.
namespace painter_scripted_pads
{
    std::array<labrador::GamepadState, labrador::Gamepads::max_count> states{};
    labrador::ScriptedGamepadSource source;
}
#endif

using namespace labrador;

namespace
{
    void poll_gamepads(Application& app)
    {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
        for (int slot = 0; slot < Gamepads::max_count; ++slot)
        {
            painter_scripted_pads::source.set_state(slot,
                painter_scripted_pads::states[static_cast<size_t>(slot)]);
            // Rumble is observed through the game's RumbleSink fixture.
            painter_scripted_pads::source.set_vibration_available(slot, false);
        }
        // These raster checks do not inspect transport records. Bound their
        // retained history to this poll rather than the entire painter run.
        painter_scripted_pads::source.clear_records();
#endif
        app.gamepads()->poll();
    }

    constexpr bool admits_adapter(RenderDeviceKind kind, bool hosted_software)
    {
        return kind == (hosted_software ? RenderDeviceKind::software : RenderDeviceKind::hardware);
    }
    static_assert(admits_adapter(RenderDeviceKind::hardware, false));
    static_assert(!admits_adapter(RenderDeviceKind::software, false));
    static_assert(admits_adapter(RenderDeviceKind::software, true));
    static_assert(!admits_adapter(RenderDeviceKind::hardware, true));
    static_assert(!admits_adapter(RenderDeviceKind::null_device, false));
    static_assert(!admits_adapter(RenderDeviceKind::null_device, true));
    static_assert(!admits_adapter(static_cast<RenderDeviceKind>(99), false));
    static_assert(!admits_adapter(static_cast<RenderDeviceKind>(99), true));

#include "scripts/probes/painter_visual/fixtures/painter_fixtures.h"
#include "scripts/probes/painter_visual/menus/graphics_settings_checks.h"
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
#include "scripts/probes/painter_visual/menus/setup_status_checks.h"
#include "scripts/probes/painter_visual/menus/how_to_play_checks.h"
#include "scripts/probes/painter_visual/menus/first_match_flow_checks.h"
#include "scripts/probes/painter_visual/menus/duel_flow_checks.h"
#endif
#include "scripts/probes/painter_visual/fixtures/scripted_menu_owner.h"
#include "scripts/probes/painter_visual/hud/action_combat_checks.h"
#include "scripts/probes/painter_visual/hud/tool_checks.h"
#include "scripts/probes/painter_visual/hud/blocked_shot_checks.h"
#include "scripts/probes/painter_visual/hud/movement_contact_checks.h"
#include "scripts/probes/painter_visual/hud/quiet_checks.h"
#include "scripts/probes/painter_visual/hud/reduced_effects_checks.h"
#include "scripts/probes/painter_visual/hud/view_shake_checks.h"
#include "scripts/probes/painter_visual/hud/aim_marker_checks.h"
#include "scripts/probes/painter_visual/hud/drift_checks.h"
#include "scripts/probes/painter_visual/hud/foreground_checks.h"
#include "scripts/probes/painter_visual/arenas/monitor_checks.h"
#include "scripts/probes/painter_visual/arenas/miniature_reference_checks.h"
#include "scripts/probes/painter_visual/arenas/miniature_terrain_checks.h"
#include "scripts/probes/painter_visual/hud/countdown_checks.h"
#include "scripts/probes/painter_visual/arenas/crt_trial_checks.h"
#include "scripts/probes/painter_visual/arenas/cq_blockout_checks.h"
#include "scripts/probes/painter_visual/arenas/crossfeed_checks.h"
#include "scripts/probes/painter_visual/arenas/gate_permission_checks.h"
#include "scripts/probes/painter_visual/arenas/ferry_direction_checks.h"
#include "scripts/probes/painter_visual/arenas/turbulence_mover_checks.h"
#include "scripts/probes/painter_visual/arenas/turbulence_shoulder_checks.h"
#include "scripts/probes/painter_visual/arenas/turbulence_slabs_checks.h"
#include "scripts/probes/painter_visual/arenas/press_tower_checks.h"
#include "scripts/probes/painter_visual/arenas/turbulence_blockout_checks.h"
#include "scripts/probes/painter_visual/arenas/miniature_path_checks.h"
#include "scripts/probes/painter_visual/arenas/surface_finish_checks.h"
#include "scripts/probes/painter_visual/arenas/route_warning_checks.h"
#include "scripts/probes/painter_visual/arenas/landmark_checks.h"
#include "scripts/probes/painter_visual/arenas/parallax_checks.h"
#include "scripts/probes/painter_visual/arenas/reveal_checks.h"
#include "scripts/probes/painter_visual/hud/hud_checks.h"
#include "scripts/probes/painter_visual/hud/supply_checks.h"
#include "scripts/probes/painter_visual/fixtures/resume_fixture.h"
#include "scripts/probes/painter_visual/hud/music_flow_checks.h"
#if COLOURWARS_DEV_TOOLS
#include "scripts/probes/painter_visual/hud/debug_frame_text_checks.h"
#endif
#include "scripts/probes/painter_visual/menus/resume_checks.h"
#include "scripts/probes/painter_visual/menus/end_menu_checks.h"
#include "scripts/probes/painter_visual/menus/end_heading_checks.h"
#include "scripts/probes/painter_visual/menus/pause_menu_checks.h"
#include "scripts/probes/painter_visual/menus/pause_item_checks.h"
#include "scripts/probes/painter_visual/menus/pause_question_checks.h"
#include "scripts/probes/painter_visual/menus/results_menu_checks.h"
#include "scripts/probes/painter_visual/arenas/arena_png_checks.h"
#include "scripts/probes/painter_visual/menus/main_menu_checks.h"
#include "scripts/probes/painter_visual/menus/title_home_text_checks.h"
#if COLOURWARS_DEV_TOOLS
#include "scripts/probes/painter_visual/tune_colours/tune_colour_checks.h"
#endif
#include "scripts/probes/painter_visual/tune_colours/feedback_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/combat_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/blocked_shot_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/idle_drip_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/respawn_pen_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/cursor_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/silhouette_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/reveal_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/cursor_material_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/desktop_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/power_light_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/program_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/program_level_visibility_checks.h"
#include "scripts/probes/painter_visual/tune_colours/acting_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/glass_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/silhouette_body_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/scribble_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/hud_health_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/hud_track_tune_colour_checks.h"
#include "scripts/probes/painter_visual/fixtures/crack_colour_fixture.h"
#include "scripts/probes/painter_visual/tune_colours/crack_tune_colour_checks.h"
#include "scripts/probes/painter_visual/fixtures/limb_colour_fixture.h"
#include "scripts/probes/painter_visual/tune_colours/limb_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/quiet_face_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/hud_timer_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/hud_closing_text_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/hud_closing_material_checks.h"
#include "scripts/probes/painter_visual/tune_colours/hud_closing_shade_checks.h"
#include "scripts/probes/painter_visual/tune_colours/hud_paper_tune_colour_checks.h"
#include "scripts/probes/painter_visual/tune_colours/hud_label_tune_colour_checks.h"
#include "scripts/probes/painter_visual/hud/player_identity_ink_checks.h"
#include "scripts/probes/painter_visual/hud/player_identity_background_checks.h"
#include "scripts/probes/painter_visual/hud/player_identity_checks.h"
#include "scripts/probes/painter_visual/menus/setup_paper_checks.h"
#include "scripts/probes/painter_visual/menus/weapon_catalog_checks.h"
#include "scripts/probes/painter_visual/menus/menu_item_page_checks.h"
#include "scripts/probes/painter_visual/menus/menu_setup_text_checks.h"
#include "scripts/probes/painter_visual/menus/menu_text_checks.h"
#include "scripts/probes/painter_visual/arenas/stage_random_text_checks.h"
#include "scripts/probes/painter_visual/arenas/stage_briefing_text_checks.h"
#include "scripts/probes/painter_visual/arenas/stage_cue_text_checks.h"
#include "scripts/probes/painter_visual/arenas/stage_count_checks.h"
#include "scripts/probes/painter_visual/arenas/stage_scan_checks.h"
#include "scripts/probes/painter_visual/menus/save_status_checks.h"
#include "scripts/probes/painter_visual/menus/settings_value_checks.h"
#include "scripts/probes/painter_visual/menus/settings_menu_checks.h"
#include "scripts/probes/painter_visual/menus/controls_help_checks.h"
#include "scripts/probes/painter_visual/menus/controls_menu_item_checks.h"
#include "scripts/probes/painter_visual/menus/controls_menu_checks.h"
#include "scripts/probes/painter_visual/menus/stick_settings_checks.h"
#include "scripts/probes/painter_visual/menus/keyboard_jump_checks.h"
#include "scripts/probes/painter_visual/menus/keyboard_jump_ownership_checks.h"
#include "scripts/probes/painter_visual/menus/pad_buttons_checks.h"
#include "scripts/probes/painter_visual/menus/rumble_settings_checks.h"
#include "scripts/probes/painter_visual/menus/rumble_owner_checks.h"
#include "scripts/probes/painter_visual/hud/debug_background_checks.h"
#include "scripts/probes/painter_visual/menus/percentage_checks.h"
#include "scripts/probes/painter_visual/menus/menu_motion_checks.h"
#include "scripts/probes/painter_visual/menus/home_alpha_checks.h"
#include "scripts/probes/painter_visual/hud/movement_debug_alpha_checks.h"
#if COLOURWARS_DEV_TOOLS
#include "scripts/probes/painter_visual/hud/debug_console_alpha_checks.h"
#endif
#include "scripts/probes/painter_visual/menus/duration_text_checks.h"
#include "scripts/probes/painter_visual/menus/resolution_text_checks.h"
#include "scripts/probes/painter_visual/menus/end_continuation_checks.h"
#include "scripts/probes/painter_visual/fixtures/results_accent_reference.h"
#include "scripts/probes/painter_visual/menus/results_text_checks.h"
#include "scripts/probes/painter_visual/menus/session_result_checks.h"
#include "scripts/probes/painter_visual/menus/series_score_checks.h"
#include "scripts/probes/painter_visual/menus/round_heading_checks.h"
#include "scripts/probes/painter_visual/menus/competitive_winner_checks.h"
#include "scripts/probes/painter_visual/menus/contribution_team_checks.h"
#include "scripts/probes/painter_visual/menus/result_percentage_checks.h"
#include "scripts/probes/painter_visual/menus/series_repick_checks.h"
#include "scripts/probes/painter_visual/menus/practice_replay_checks.h"
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
#include "scripts/probes/painter_visual/menus/team_setup_checks.h"
#include "scripts/probes/painter_visual/menus/remembered_setup_checks.h"
#include "scripts/probes/painter_visual/menus/bot_setup_checks.h"
#include "scripts/probes/painter_visual/menus/bot_runtime_checks.h"
#include "scripts/probes/painter_visual/menus/connection_text_checks.h"
#include "scripts/probes/painter_visual/menus/stick_readout_checks.h"
#include "scripts/probes/painter_visual/menus/setup_motion_checks.h"
#include "scripts/probes/painter_visual/menus/join_stage_motion_checks.h"
#include "scripts/probes/painter_visual/menus/join_paper_checks.h"
#include "scripts/probes/painter_visual/menus/team_paper_checks.h"
#include "scripts/probes/painter_visual/menus/team_focus_checks.h"
#include "scripts/probes/painter_visual/menus/menu_label_checks.h"
#include "scripts/probes/painter_visual/menus/weapon_paper_checks.h"
#include "scripts/probes/painter_visual/tune_colours/weapon_tune_colour_checks.h"
#include "scripts/probes/painter_visual/arenas/stage_paper_checks.h"
#include "scripts/probes/painter_visual/tune_colours/stage_preview_background_tune_colour_checks.h"
#include "scripts/probes/painter_visual/arenas/stage_summary_checks.h"
#include "scripts/probes/painter_visual/menus/home_return_focus_checks.h"
#include "scripts/probes/painter_visual/menus/home_exit_checks.h"
#include "scripts/probes/painter_visual/fixtures/options_reference.h"
#include "scripts/probes/painter_visual/menus/options_defaults_checks.h"
#include "scripts/probes/painter_visual/menus/display_trial_checks.h"
#include "scripts/probes/painter_visual/menus/paused_options_checks.h"
#endif
    struct PainterRunContext
    {
        Application& app;
        Registry<LevelLoadedInfo>& levels;
        LevelBuilder& builder;
        const Canvas& canvas;
        GameTuning& tuning;
        Presentation& presentation;
        PlaySettings& preferences;
        const std::filesystem::path& content;
        const std::filesystem::path& output;
        std::ofstream& records;
        const crt_trial::Runtime& crt_runtime;
        const std::filesystem::path& trial_path;
    };

    enum class LeafReader : uint8_t { normal, scripted, either };

    struct LeafSpec
    {
        const wchar_t* name;
        LeafReader reader;
        bool debug_only;
        bool localized;
        bool needs_1080p;
        int view_capacity;
        bool takes_trial;
        void (*run)(const PainterRunContext&);
    };

    // The clean/heavy pairs (Crossfeed and the four Turbulence matrices)
    // compare actor motion on clean and heavily painted floors, so they run
    // on a copy of the tuning with paint underfoot off; the shipped tuning
    // has it on (POL#30).
    GameTuning underfoot_off(const PainterRunContext& ctx)
    {
        std::ifstream input(ctx.content / "tuning.json", std::ios::binary);
        require(input.good(), "Cannot read tuning for the underfoot-off clean/heavy copy");
        const std::string bytes{ std::istreambuf_iterator<char>(input), {} };
        rapidjson::Document document; document.Parse(bytes.c_str());
        require(!document.HasParseError(), "Cannot parse tuning for the underfoot-off clean/heavy copy");
        document["player"]["paint_underfoot"]["enabled"].SetBool(false);
        rapidjson::StringBuffer buffer; rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        require(document.Accept(writer), "Cannot encode the underfoot-off clean/heavy copy");
        GameTuning copy(labrador::parse_json(buffer.GetString(), "painter-underfoot-off"));
        copy.validate_resources(*ctx.app.render_resources(), *ctx.app.audio_resources());
        return copy;
    }

    template <typename ConsumerFn, typename TuneFn>
    void run_tune_colour_pair(const PainterRunContext& ctx, const char* release_label,
        ConsumerFn consumer, TuneFn tune)
    {
        consumer(ctx);
#if COLOURWARS_DEV_TOOLS
        (void)release_label;
        tune(ctx);
#else
        (void)tune;
        if (release_label != nullptr)
        {
            std::cout << "PASS " << release_label << " Release consumer-only scope; no developer commands executed\n";
        }
#endif
    }

    constexpr LeafSpec leaf_specs[] = {
        // Trial-argument leaves (argc == 5)
        { L"turbulence-mover", LeafReader::normal, false, false, false, 5, true, [](const PainterRunContext& c) {
            const GameTuning still = underfoot_off(c);
            turbulence_mover_matrix(c.app, c.levels, c.canvas, still, c.presentation, c.preferences, c.trial_path, c.output);
        } },
        { L"turbulence-shoulder", LeafReader::normal, false, false, false, 5, true, [](const PainterRunContext& c) {
            const GameTuning still = underfoot_off(c);
            turbulence_shoulder_matrix(c.app, c.levels, c.canvas, still, c.presentation, c.preferences, c.trial_path, c.output);
        } },
        { L"turbulence-slab", LeafReader::normal, false, false, false, 5, true, [](const PainterRunContext& c) {
            const GameTuning still = underfoot_off(c);
            turbulence_slab_matrix(c.app, c.levels, c.canvas, still, c.presentation, c.preferences, c.trial_path, c.output);
        } },

        // Scripted-pad focused leaves
        { L"first-match-flow", LeafReader::scripted, false, true, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            first_match_flow(c.app, c.tuning, c.presentation, c.content, c.output, c.crt_runtime);
            duel_flow(c.app, c.tuning, c.presentation, c.content, c.output, c.crt_runtime);
#else
            (void)c;
            throw std::runtime_error("First flow requires scripted gamepads");
#endif
        } },
        { L"how-to-play", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            how_to_play_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
#else
            (void)c;
            throw std::runtime_error("How to play checks require scripted gamepads");
#endif
        } },
        { L"team-setup", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            team_setup_matrix(c.app, c.levels, c.tuning, c.presentation, c.output);
            std::cout << "PASS team-setup-only actual menu visual check; scripted backend, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"bot-players", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            check_playable_bot_setup(c.app, c.levels, c.tuning, c.presentation, c.output);
            check_playable_bot_runtime(c.app, c.levels, c.tuning, c.presentation, c.output);
#else
            (void)c;
#endif
        } },
        { L"remembered-setup", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            remembered_setup_matrix(c.app, c.levels, c.tuning, c.presentation, c.content, c.output, false);
#else
            (void)c;
#endif
        } },
        { L"remembered-setup-read", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            remembered_setup_matrix(c.app, c.levels, c.tuning, c.presentation, c.content, c.output, true);
#else
            (void)c;
#endif
        } },
        { L"connection-text", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            connection_text_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
#else
            (void)c;
#endif
        } },
        { L"stick-readouts", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            stick_readout_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
#else
            (void)c;
#endif
        } },
        { L"team-focus", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            team_focus_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
#else
            (void)c;
#endif
        } },
        { L"team-tune-colours", LeafReader::scripted, true, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS) && COLOURWARS_DEV_TOOLS
            team_tune_colour_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.content, c.output);
#else
            (void)c;
#endif
        } },
        { L"weapon-tune-colours", LeafReader::scripted, true, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS) && COLOURWARS_DEV_TOOLS
            weapon_tune_colour_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.content, c.output);
#else
            (void)c;
#endif
        } },
        { L"stage-summary", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            stage_summary_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
#else
            (void)c;
#endif
        } },
        { L"stage-preview-background-tune-colour", LeafReader::scripted, false, false, true, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            const auto backing = stage_preview_background_consumer_checks(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
#if COLOURWARS_DEV_TOOLS
            stage_preview_background_command_checks(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.content, c.output, backing);
#else
            (void)backing;
#endif
#else
            (void)c;
#endif
        } },
        { L"menu-labels", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            menu_label_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
#else
            (void)c;
#endif
        } },
        { L"keyboard-jump", LeafReader::scripted, false, false, false, 5, false, [](const PainterRunContext& c) {
            keyboard_jump_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.content, c.output);
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            keyboard_jump_ownership_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.content, c.output);
            pad_buttons_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.content, c.output);
#endif
        } },
        { L"rumble", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            rumble_owner_checks(c.app, c.levels, c.tuning, c.presentation, c.content, c.output);
            rumble_settings_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
#if COLOURWARS_DEV_TOOLS
            debug_background_checks(c.app, c.levels, c.tuning, c.presentation, c.content, c.output);
#endif
#else
            (void)c;
#endif
        } },
        { L"practice-replay", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
            practice_replay_checks(c.app, c.levels, c.tuning, c.presentation, c.output);
        } },
        { L"setup-motion", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            setup_motion_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS setup-motion-only actual pages; scripted backend, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"join-stage-motion", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            join_stage_motion_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS join-stage-motion-only actual pages; scripted backend, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"join-paper", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            join_paper_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS join-paper-only actual pages; scripted reader, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"team-paper", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            team_paper_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS team-paper-only actual pages; scripted reader, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"weapon-paper", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            weapon_paper_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS weapon-paper-only actual pages; scripted reader, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"stage-paper", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            stage_paper_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS stage-paper-only actual pages; scripted reader, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"home-return-focus", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            home_return_focus_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS home-return-focus-only actual pages; scripted reader, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"home-exit", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            home_exit_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS home-exit-only actual pages; scripted reader, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"options-defaults", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            options_defaults_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS options-defaults-only actual pages; scripted reader, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"display-trial", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            display_trial_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS display-trial-only actual pages; scripted reader, no physical-pad acceptance\n";
#else
            (void)c;
#endif
        } },
        { L"paused-options", LeafReader::scripted, false, false, false, 4, false, [](const PainterRunContext& c) {
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
            paused_options_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS paused-options-only actual live match/pages; scripted reader, private windowed profile\n";
#else
            (void)c;
#endif
        } },

        // Either-reader leaves
        { L"menu-text", LeafReader::either, false, false, false, 4, false, [](const PainterRunContext& c) {
            menu_text_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS menu-text-only visual check; other painter matrices were not run\n";
        } },

        // Normal-reader leaves
        { L"graphics-settings", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            graphics_settings_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"crt-trial", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            crt_trial_capture(c.app, c.builder, c.preferences, c.crt_runtime, c.levels, c.tuning, c.presentation, c.output);
            std::cout << "PASS focused CRT story captures; pixel A/B comparison is a separate gate\n";
        } },
        { L"result-percentage", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            result_percentage_checks(c.app, c.levels, c.tuning, c.presentation, c.output);
        } },
        { L"contribution-team", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            contribution_team_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"competitive-winner", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            competitive_winner_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"round-heading", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            round_heading_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"series-score", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            series_score_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"session-result", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            session_result_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"results-text", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            results_text_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"end-continuation", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            end_continuation_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"resolution-text", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            resolution_text_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"duration-text", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            duration_text_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
#if COLOURWARS_DEV_TOOLS
            duration_target_checks(c.app, c.tuning, c.presentation, c.content, c.output);
#endif
        } },
        { L"exposed-colour-alpha", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            home_alpha_checks(c.app, c.levels, c.tuning, c.presentation, c.content, c.output);
            movement_debug_alpha_checks(c.app, c.levels, c.tuning, c.presentation, c.output);
#if COLOURWARS_DEV_TOOLS
            debug_console_alpha_checks(c.app, c.levels, c.tuning, c.presentation, c.content, c.output);
#endif
        } },
        { L"limb-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "limb-tune-colours-only",
                [](const PainterRunContext& x) { limb_colour_consumer_checks(x.app, x.tuning, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    limb_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
            quiet_face_colour_consumer_checks(c.app, c.presentation, c.output);
#if COLOURWARS_DEV_TOOLS
            quiet_face_tune_colour_checks(c.app, c.tuning, c.presentation, c.content, c.output);
#endif
        } },
        { L"crack-tune-colour", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "crack-tune-colour-only",
                [](const PainterRunContext& x) { crack_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    crack_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"hud-paper-tune-colours", LeafReader::normal, false, false, true, 4, false, [](const PainterRunContext& c) {
            hud_paper_tune_colour_checks(c.app, c.tuning, c.presentation, c.content, c.output);
        } },
        { L"hud-closing-shade", LeafReader::normal, false, false, true, 4, false, [](const PainterRunContext& c) {
            hud_closing_shade_checks(c.app, c.tuning, c.presentation, c.content, c.output);
        } },
        { L"hud-closing-materials", LeafReader::normal, false, false, true, 4, false, [](const PainterRunContext& c) {
            hud_closing_material_consumer_checks(c.app, c.presentation, c.output);
#if COLOURWARS_DEV_TOOLS
            hud_closing_material_tune_checks(c.app, c.tuning, c.presentation, c.content, c.output);
#else
            std::cout << "PASS hud-closing-materials-only Release consumer scope; no developer commands executed\n";
#endif
        } },
        { L"hud-label-tune-colours", LeafReader::normal, false, false, true, 4, false, [](const PainterRunContext& c) {
            hud_label_colour_consumer_checks(c.app, c.presentation, c.output);
#if COLOURWARS_DEV_TOOLS
            hud_label_tune_colour_checks(c.app, c.tuning, c.presentation, c.content, c.output);
#endif
        } },
        { L"hud-timer-tune-colour", LeafReader::normal, false, false, true, 4, false, [](const PainterRunContext& c) {
            hud_timer_colour_consumer_checks(c.app, c.presentation, c.output);
#if COLOURWARS_DEV_TOOLS
            hud_timer_tune_colour_checks(c.app, c.tuning, c.presentation, c.content, c.output);
#else
            std::cout << "PASS normal HUD timer Release consumer scope; no developer commands executed\n";
#endif
            hud_timer_colour_consumer_checks(c.app, c.presentation, c.output, HudTimerSubject::shadow);
#if COLOURWARS_DEV_TOOLS
            hud_timer_tune_colour_checks(c.app, c.tuning, c.presentation, c.content, c.output, HudTimerSubject::shadow);
#endif
            hud_closing_text_colour_consumer_checks(c.app, c.presentation, c.output);
#if COLOURWARS_DEV_TOOLS
            hud_closing_text_tune_colour_checks(c.app, c.tuning, c.presentation, c.content, c.output);
#endif
        } },
        { L"hud-track-tune-colour", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "hud-track-tune-colour-only",
                [](const PainterRunContext& x) { hud_track_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    hud_track_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"hud-health-tune-colour", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "hud-health-tune-colour-only",
                [](const PainterRunContext& x) { hud_health_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    hud_health_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"scribble-tune-colour", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "scribble-tune-colour-only",
                [](const PainterRunContext& x) { scribble_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    scribble_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"silhouette-body-tune-colour", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "silhouette-body-tune-colour-only",
                [](const PainterRunContext& x) { silhouette_body_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    silhouette_body_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"glass-tune-colour", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "glass-tune-colour-only",
                [](const PainterRunContext& x) { glass_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    glass_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"acting-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "acting-tune-colours-only",
                [](const PainterRunContext& x) { acting_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    acting_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"program-level-visibility", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            program_level_visibility_checks(c.app, c.levels, c.tuning, c.presentation, c.preferences, c.output);
        } },
        { L"program-tune-colour", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "program-tune-colour-only",
                [](const PainterRunContext& x) { program_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    program_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"power-light-tune-colour", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "power-light-tune-colour-only",
                [](const PainterRunContext& x) { power_light_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    power_light_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"desktop-tune-colour", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "desktop-tune-colour-only",
                [](const PainterRunContext& x) { desktop_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    desktop_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"cursor-material-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "cursor-material-tune-colours-only",
                [](const PainterRunContext& x) { cursor_material_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    cursor_material_tune_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"reveal-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "reveal-tune-colours-only",
                [](const PainterRunContext& x) { reveal_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    reveal_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"silhouette-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "silhouette-tune-colours-only",
                [](const PainterRunContext& x) { silhouette_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    silhouette_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"cursor-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "cursor-tune-colours-only",
                [](const PainterRunContext& x) { cursor_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    cursor_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"respawn-pen-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "respawn-pen-tune-colours-only",
                [](const PainterRunContext& x) { respawn_pen_consumer_checks(x.app, x.levels, x.tuning, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    respawn_pen_tune_checks(x.app, x.levels, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"idle-drip-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "idle-drip-tune-colours-only",
                [](const PainterRunContext& x) { idle_drip_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    idle_drip_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"blocked-shot-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "blocked-shot-tune-colours-only",
                [](const PainterRunContext& x) { blocked_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    blocked_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"combat-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "combat-tune-colours-only",
                [](const PainterRunContext& x) { combat_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    combat_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"feedback-tune-colours", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            run_tune_colour_pair(c, "feedback-tune-colours-only",
                [](const PainterRunContext& x) { feedback_colour_consumer_checks(x.app, x.presentation, x.output); },
                [](const PainterRunContext& x) {
#if COLOURWARS_DEV_TOOLS
                    feedback_tune_colour_checks(x.app, x.tuning, x.presentation, x.content, x.output);
#else
                    (void)x;
#endif
                });
        } },
        { L"tune-colours", LeafReader::normal, true, false, false, 4, false, [](const PainterRunContext& c) {
#if COLOURWARS_DEV_TOOLS
            tune_colour_matrix(c.app, c.tuning, c.presentation, c.content, c.output);
#else
            (void)c;
#endif
        } },
        { L"percentage-text", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            percentage_text_checks(c.app, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"parallax", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            parallax_matrix(c.app, c.levels, c.tuning, c.presentation, c.preferences, c.output);
        } },
        { L"stage-scan", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            stage_scan_matrix(c.app, c.canvas, c.tuning, c.presentation, c.content, c.output);
        } },
        { L"stage-counts", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            stage_count_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
        } },
        { L"landmark", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            landmark_matrix(c.app, c.levels, c.builder, c.tuning, c.presentation, c.preferences, c.content, c.output);
        } },
        { L"miniature-terrain", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            miniature_terrain_matrix(c.app, c.levels, c.builder, c.canvas, c.tuning, c.presentation, c.preferences, c.output);
        } },
        { L"route-warning", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            const GameTuning still = underfoot_off(c);
            route_warning_matrix(c.app, c.levels, still, c.presentation, c.preferences, c.output);
        } },
        { L"gate-permission", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            gate_permission_matrix(c.app, c.builder, c.levels, c.canvas, c.tuning, c.presentation, c.preferences, c.output);
        } },
        { L"ferry-direction", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            ferry_direction_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.preferences, c.content, c.output);
        } },
        { L"surface-finish", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            surface_finish_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.preferences, c.output);
        } },
        { L"crossfeed", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            const GameTuning still = underfoot_off(c);
            crossfeed_matrix(c.app, c.levels, c.canvas, still, c.presentation, c.preferences, c.output);
        } },
        { L"press-tower", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            press_tower_matrix(c.app, c.levels, c.tuning, c.presentation, c.preferences, c.output);
        } },
        { L"turbulence-blockout", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            const GameTuning still = underfoot_off(c);
            turbulence_blockout_matrix(c.app, c.levels, c.canvas, still, c.presentation, c.preferences, c.output);
        } },
        { L"cq-blockout", LeafReader::normal, false, false, false, 5, false, [](const PainterRunContext& c) {
            cq_blockout_matrix(c.app, c.levels, c.builder, c.canvas, c.tuning, c.presentation, c.preferences, c.output);
        } },
        { L"drift", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            drift_matrix(c.app, c.levels, c.canvas, c.builder, c.preferences, c.output);
        } },
        { L"setup-paper", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            setup_paper_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS setup-paper-only actual pages; normal reader, keyboard-driven only\n";
        } },
        { L"menu-motion", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            menu_motion_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS menu-motion-only visual check; other painter matrices were not run\n";
        } },
        { L"weapon-catalog", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            weapon_catalog_matrix(c.app, c.levels, c.tuning, c.presentation, c.output);
            std::cout << "PASS weapon-catalog-only visual check; other painter matrices were not run\n";
        } },
        { L"stick-settings", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            stick_settings_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS stick-settings-only visual check; other painter matrices were not run\n";
        } },
        { L"controls-menu", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            controls_menu_matrix(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.content, c.output);
            stick_settings_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS controls-menu-only visual check; other painter matrices were not run\n";
        } },
        { L"settings-menu", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            settings_menu_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS settings-menu-only visual check; other painter matrices were not run\n";
        } },
        { L"main-menu", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            main_menu_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS main-menu-only visual check; other painter matrices were not run\n";
        } },
        { L"results-menu", LeafReader::normal, false, true, false, 4, false, [](const PainterRunContext& c) {
            results_menu_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            arena_png_checks(c.app, c.levels, c.tuning, c.presentation, c.output);
            std::cout << "PASS results-menu-only visual check; other painter matrices were not run\n";
        } },
        { L"pause-menu", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            pause_menu_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS pause-menu-only visual check; other painter matrices were not run\n";
        } },
        { L"end-menu", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            end_menu_matrix(c.app, c.canvas, c.tuning, c.presentation, c.output);
            series_repick_checks(c.app, c.levels, c.canvas, c.tuning, c.presentation, c.output);
            std::cout << "PASS end-menu-only visual check; other painter matrices were not run\n";
        } },
        { L"resume", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            resume_matrix(c.app, c.levels, c.tuning, c.presentation, c.content, c.output);
            std::cout << "PASS resume-only actual GameLevel visual check\n";
        } },
        { L"hud", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            hud_matrix(c.app, c.builder, c.canvas, c.presentation, c.output);
            std::cout << "PASS HUD-only visual check; other painter matrices were not run\n";
        } },
        { L"supply", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            supply_art_checks(c.app, c.builder, c.canvas, c.tuning, c.presentation, c.preferences, c.output);
            std::cout << "PASS supply-only visual check; other painter matrices were not run\n";
        } },
        { L"closing", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            closing_matrix(c.app, c.builder, c.canvas, c.tuning, c.presentation, c.preferences, c.output);
            require(c.records.good(), "Capture record write failed");
            std::cout << "PASS closing-only visual check; other painter matrices were not run\n";
        } },
        { L"countdown", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            countdown_matrix(c.app, c.builder, c.canvas, c.tuning, c.presentation, c.preferences, c.content, c.output);
            require(c.records.good(), "Capture record write failed");
            std::cout << "PASS countdown-only visual check; other painter matrices were not run\n";
        } },
        { L"monitor", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            monitor_matrix(c.app, c.builder, c.canvas, c.tuning, c.presentation, c.preferences, c.content, c.output);
            require(c.records.good(), "Capture record write failed");
            std::cout << "PASS monitor-only visual check; other painter matrices were not run\n";
        } },
        { L"identity", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            identity_matrix(c.app, c.builder, c.tuning, c.presentation, c.preferences, c.content, c.output);
            require(c.records.good(), "Capture record write failed");
            std::cout << "PASS identity-only visual check; other painter matrices were not run\n";
        } },
        { L"quiet", LeafReader::normal, false, false, false, 4, false, [](const PainterRunContext& c) {
            quiet_matrix(c.app, c.builder, c.canvas, c.presentation, c.output, c.records);
            wet_tool_matrix(c.app, c.builder, c.canvas, c.presentation, c.preferences, c.output, c.records);
            require(c.records.good(), "Capture record write failed");
            std::cout << "PASS quiet-only visual check; other painter matrices were not run\n";
        } },
    };

    const LeafSpec* find_leaf(std::wstring_view name)
    {
        for (const LeafSpec& spec : leaf_specs)
        {
            if (name == spec.name) { return &spec; }
        }
        return nullptr;
    }

    void run_full_matrix(const PainterRunContext& ctx)
    {
        Application& app = ctx.app;
        Registry<LevelLoadedInfo>& levels = ctx.levels;
        LevelBuilder& builder = ctx.builder;
        const Canvas& canvas = ctx.canvas;
        GameTuning& tuning = ctx.tuning;
        Presentation& presentation = ctx.presentation;
        PlaySettings& preferences = ctx.preferences;
        const std::filesystem::path& content = ctx.content;
        const std::filesystem::path& output = ctx.output;
        std::ofstream& records = ctx.records;

        // Base captures below keep their normal movement effects. Disable them
        // only while checking action-body frame differences in this matrix.
        drift_matrix(app, levels, canvas, builder, preferences, output);
        presentation.set_movement_feedback_enabled(false);
        for (const bool right : { true, false })
        {
            for (const auto& tool : std::array<std::pair<WeaponType, const char*>, 5>{{
                { WeaponType::sprayer, "sprayer" }, { WeaponType::sniper, "sniper" },
                { WeaponType::roller, "roller" }, { WeaponType::mister, "mister" },
                { WeaponType::bucket, "bucket" } }})
            {
                tool_matrix(app, builder, canvas, output, records, 1,
                    TeamColourPair::blue_orange, right, tool.first, tool.second, presentation);
            }
        }
        for (const TeamColourPair palette : { TeamColourPair::blue_orange,
            TeamColourPair::pink_green, TeamColourPair::blue_yellow })
        {
            tool_matrix(app, builder, canvas, output, records, 4, palette, true,
                WeaponType::none, "mixed", presentation);
            tool_matrix(app, builder, canvas, output, records, 4, palette, false,
                WeaponType::roller, "roller", presentation);
        }
        for (const bool right : { true, false })
        {
            action_matrix(app, builder, canvas, tuning, presentation, output, records, 1,
                TeamColourPair::blue_orange, right);
        }
        for (const TeamColourPair palette : { TeamColourPair::blue_orange,
            TeamColourPair::pink_green, TeamColourPair::blue_yellow })
        {
            action_matrix(app, builder, canvas, tuning, presentation, output, records, 4, palette,
                palette != TeamColourPair::blue_orange);
        }
        combat_matrix(app, builder, canvas, tuning, presentation, output, records);
        weapon_feedback_matrix(app, builder, canvas, presentation, output, records);
        blocked_matrix(app, builder, canvas, presentation, output);
        contact_matrix(app, builder, canvas, tuning, presentation, output, records);
        quiet_matrix(app, builder, canvas, presentation, output, records);
        wet_tool_matrix(app, builder, canvas, presentation, preferences, output, records);
        reduced_effects_matrix(app, builder, canvas, presentation, preferences, output, records);
        shake_matrix(app, builder, tuning, presentation, preferences, output);
        identity_matrix(app, builder, tuning, presentation, preferences, content, output);
        monitor_matrix(app, builder, canvas, tuning, presentation, preferences, content, output);
        countdown_matrix(app, builder, canvas, tuning, presentation, preferences, content, output);
        closing_matrix(app, builder, canvas, tuning, presentation, preferences, output);
        hud_matrix(app, builder, canvas, presentation, output, false);
        supply_art_checks(app, builder, canvas, tuning, presentation, preferences, output);
        {
            AudioResources marker_audio;
            marker_audio.add_sound_bank("paint_exe", SoundBank::silent());
            LevelBuilder marker_builder(app.viewport_manager(), app.render_resources(),
                &marker_audio, &preferences, &levels, &tuning, &presentation,
                app.resolution_manager(), app.thread_pool(), app.partitioner());
            marker_matrix(app, marker_builder, canvas, tuning, preferences, output);
        }
        presentation.set_movement_feedback_enabled(true);
        for (int count : { 1, 4 })
        {
            auto level = build(app, builder, count, TeamColourPair::blue_orange);
            auto inputs = neutral_inputs();
            settle(*level, inputs);
            for (int phase = 0; phase < 8; ++phase)
            {
                const bool right = phase < 4;
                for (auto& input : inputs) { input.x_movement = right ? 1.0f : -1.0f; }
                for (int tick = 0; tick < 8; ++tick)
                {
                    const float angle = pi * (-0.25f + 0.5f * static_cast<float>(phase % 4) +
                        0.5f * static_cast<float>(tick + 1) / 8.0f);
                    for (auto& input : inputs)
                    {
                        input.shoot_angle = std::atan2(std::sin(angle), std::cos(angle));
                        input.shoot_direction = Vector2F::unit_vec_from_angle(input.shoot_angle);
                    }
                    level->update(acceptance::slot_seats(*level, inputs), dt);
                }
                for (int view = 0; view < count; ++view)
                {
                    require(level->player(view).state() == PlayerState::alive &&
                        level->player(view).facing_right() == right,
                        "scripted moving aim sweep did not preserve a live facing");
                }
                for (const Vector2I size : { Vector2I(1280, 720), Vector2I(1920, 1080), Vector2I(2560, 1440) })
                {
                    if (size.x != 1280 && phase != 1 && phase != 5) { continue; }
                    resize(app, *level, size);
                    const std::string stem = std::to_string(count) + "p-blue_orange-" +
                        (right ? "right" : "left") + "-q" + std::to_string(phase % 4 + 1) + "-" +
                        std::to_string(size.x) + "x" + std::to_string(size.y);
                    capture(app, *level, canvas, output, stem, records);
                }
            }
            resize(app, *level, { 1280, 720 });
            level->suspend();
            capture(app, *level, canvas, output, std::to_string(count) + "p-paused", records);
            level->resume();
        }
        for (const TeamColourPair palette : { TeamColourPair::pink_green, TeamColourPair::blue_yellow })
        {
            auto level = build(app, builder, 4, palette);
            const auto inputs = neutral_inputs();
            settle(*level, inputs);
            resize(app, *level, { 1280, 720 });
            capture(app, *level, canvas, output, std::string("4p-") + TeamColourTools::palette_key(palette), records);
        }
        {
            auto teammates = build(app, builder, 4, TeamColourPair::blue_orange, false, true);
            auto teammate_inputs = neutral_inputs();
            settle(*teammates, teammate_inputs);
            resize(app, *teammates, { 1280, 720 });
            for (bool right : { true, false })
            {
                const float angle = right ? pi * 0.25f : pi * 0.75f;
                for (auto& input : teammate_inputs)
                {
                    input.x_movement = right ? 1.0f : -1.0f;
                    input.shoot_angle = angle;
                    input.shoot_direction = Vector2F::unit_vec_from_angle(angle);
                }
                for (int tick = 0; tick < 8; ++tick) { teammates->update(acceptance::slot_seats(*teammates, teammate_inputs), dt); }
                for (int view = 0; view < 4; ++view)
                {
                    require(teammates->player(view).team() == PlayerTeam::a &&
                        teammates->player(view).state() == PlayerState::alive &&
                        teammates->player(view).facing_right() == right,
                        "same-team roster did not preserve four live teammate facings");
                }
                capture(app, *teammates, canvas, output,
                    right ? "4p-same-team-right" : "4p-same-team-left", records);
            }
        }
        auto level = build(app, builder, 1, TeamColourPair::blue_orange, true);
        const auto inputs = neutral_inputs();
        settle(*level, inputs);
        resize(app, *level, { 1280, 720 });
        capture(app, *level, canvas, output, "1p-roller", records);
        Player& player = const_cast<Player&>(level->player(0));
        const auto before_pose = observation(*level);
        player.set_pose({ Vector2F(4, 0), 0.15f, false, false });
        capture(app, *level, canvas, output, "1p-story-tool-free-squash", records);
        require(before_pose == observation(*level), "story pose changed simulation state");
        player.set_pose({});
        require(level->kill_player(0), "could not request elimination");
        level->update(acceptance::slot_seats(*level, inputs), dt);
        require(player.state() == PlayerState::dead, "elimination did not enter death");
        const Camera whole_camera = player.camera();
        player.set_pose({ Vector2F::zero, 0, false, true });
        const Frame early_whole = isolated(&player, player,
            app.viewport_manager()->player_viewport(0), *app.renderer(), canvas);
        player.set_pose({});
        for (int tick = 0; tick < 60 && (player.animation_state() == PlayerAnimationState::elimination ||
            player.combat_feedback().elimination_remaining() > 0.0f); ++tick)
        {
            level->update(acceptance::slot_seats(*level, inputs), dt);
        }
        require(player.animation_state() == PlayerAnimationState::idle &&
            player.combat_feedback().elimination_remaining() == 0.0f,
            "elimination pose/burst did not finish before the outline redraw");
        const Camera live_camera = player.camera();
        player.set_camera(whole_camera);
        player.set_pose({ Vector2F::zero, 0, false, true });
        const Frame settled_whole = isolated(&player, player,
            app.viewport_manager()->player_viewport(0), *app.renderer(), canvas);
        require(early_whole.pixels == settled_whole.pixels,
            "whole-dead story figure inherited an elimination frame instead of its idle figure");
        player.set_pose({});
        player.set_camera(live_camera);
        capture(app, *level, canvas, output, "1p-death", records, false);
        const float outline_at = (presentation.respawn_redraw().draw_from +
            presentation.respawn_redraw().fill_at) * 0.5f;
        while (player.state() == PlayerState::dead && player.respawn_progress() < outline_at) { level->update(acceptance::slot_seats(*level, inputs), dt); }
        require(player.state() == PlayerState::dead, "outline phase missed the respawn wait");
        capture(app, *level, canvas, output, "1p-redraw-outline", records);
        player.set_pose({ Vector2F::zero, 0.0f, false, true });
        capture(app, *level, canvas, output, "1p-story-dead-whole", records);
        player.set_pose({});
        while (player.state() == PlayerState::dead && player.respawn_progress() < presentation.respawn_redraw().fill_at)
        {
            level->update(acceptance::slot_seats(*level, inputs), dt);
        }
        require(player.state() == PlayerState::dead, "filled phase missed the respawn wait");
        capture(app, *level, canvas, output, "1p-redraw-filled", records);
        for (int tick = 0; tick < 600 && player.state() == PlayerState::dead; ++tick) { level->update(acceptance::slot_seats(*level, inputs), dt); }
        require(player.state() == PlayerState::alive, "redraw did not respawn within 600 ticks");
        capture(app, *level, canvas, output, "1p-respawn", records);
        resume_matrix(app, levels, tuning, presentation, content, output);
        end_menu_matrix(app, canvas, tuning, presentation, output);
        series_repick_checks(app, levels, canvas, tuning, presentation, output);
        pause_menu_matrix(app, canvas, tuning, presentation, output);
        results_menu_matrix(app, canvas, tuning, presentation, output);
        arena_png_checks(app, levels, tuning, presentation, output);
        settings_menu_matrix(app, canvas, tuning, presentation, output);
        controls_menu_matrix(app, levels, canvas, tuning, presentation, content, output);
        stick_settings_matrix(app, canvas, tuning, presentation, output);
        menu_text_matrix(app, levels, canvas, tuning, presentation, output);
        weapon_catalog_matrix(app, levels, tuning, presentation, output);
        menu_motion_matrix(app, canvas, tuning, presentation, output);
        main_menu_matrix(app, canvas, tuning, presentation, output);
        require(records.good(), "capture record write failed");
        std::cout << "PASS real builder roster; 1P/4P 720p/1080p/QHD; three palettes; "
            "five action clips and five tool mechanisms, distinct pinned body/tool rasters; "
            "paid fire/hold/release/recovery, hose/bucket travel, roller lift/travel; "
            "moving aim quadrants and both facings; four same-team figures; frozen motion/redraw; "
            "raster culling bounds; death/outline/fill/respawn; tool-free and whole story poses\n";
    }
}

int wmain(int argc, wchar_t** argv)
{
    return acceptance::run_probe("painter visual", [&]
    {
        // Consume only the explicit final policy flag; leave the existing
        // matrix/trial argument validation and every pixel assertion intact.
        const bool hosted_software = argc > 1 &&
            std::wstring(argv[argc - 1]) == L"--hosted-software-functional";
        if (hosted_software) --argc;

        const LeafSpec* leaf = (argc == 4 || argc == 5) ? find_leaf(argv[3]) : nullptr;
        const bool valid_args = argc == 3 ||
            (argc == 4 && leaf != nullptr && !leaf->takes_trial) ||
            (argc == 5 && leaf != nullptr && leaf->takes_trial && !std::wstring(argv[4]).empty());
        require(valid_args,
            "usage: painter_visual <staged-content> <output> [<leaf>] | "
            "painter_visual <staged-content> <output> (turbulence-mover|turbulence-shoulder|turbulence-slab) <private-trial.json>");

#if !COLOURWARS_DEV_TOOLS
        require(leaf == nullptr || !leaf->debug_only, "Selected painter leaf requires a Debug build");
#endif
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
        require(leaf != nullptr && leaf->reader != LeafReader::normal,
            "The scripted gamepad backend is restricted to focused input acceptance");
#else
        require(leaf == nullptr || leaf->reader != LeafReader::scripted,
            "Use check-painter.ps1 focused scripted input switches to compile the scripted input seam");
#endif

        std::cout << std::unitbuf;
        const std::filesystem::path content = std::filesystem::absolute(argv[1]);
        const std::filesystem::path output = std::filesystem::absolute(argv[2]);
        std::filesystem::create_directories(output);
        std::ofstream records(output / "painter.csv");
        records << "capture,view,input_slot,painter_pixels,facing_right,tool_angle,respawn_progress,animation_state,action_age,action_frame,tool_pose,pressure,valve,travel_phase,mist_tail_remaining,muzzle_remaining,empty_remaining,recovered_remaining,hurt_remaining,elimination_remaining,death_x,death_y,death_width,death_height,breath,lean,blinking\n";
        Registry<LevelLoadedInfo> levels("Level");
        StageList stages;
        GameTuning tuning((content / "tuning.json").string().c_str());
        // First-match qualification follows the standalone game's selected locale.
        // Other historical exact-raster leaves retain their authored base locale.
        const bool localized_flow = leaf != nullptr && leaf->localized;
        const ActiveLocale active_locale(Locales::read((content / "locales").string()),
            localized_flow ? locale_selection::requested_from_environment() : std::string{});
        Presentation presentation(active_locale.presentation((content / "presentation.json").string()));
        if (localized_flow) { std::cout << "FLOW locale=" << active_locale.tag() << '\n'; }
        Save saved_preferences; SettingsSession saved_preferences_session(saved_preferences);
        saved_preferences_session.load_save_file();
        require(!saved_preferences_session.play_settings().aim_marker, "Isolated visual save did not preserve aim_marker=false");
        PlaySettings preferences = saved_preferences_session.play_settings();
        preferences.music_volume = 0;
        preferences.sfx_volume = 0;
        // Existing comparisons isolate their own visual feature. The marker
        // matrix enables its preference explicitly at identical match state.
        preferences.aim_marker = false;
        const crt_trial::Runtime crt_runtime(preferences.crt_monitor);
        ApplicationOptions options;
        options.window_class_name = L"ColourWarsPainterProbe";
        options.window_title = L"ColourWars painter validation";
        options.resolution = (leaf != nullptr && leaf->needs_1080p) ? ScreenResolution::s_1920_1080 : ScreenResolution::s_1280_720;
        options.fullscreen = false;
        options.max_threads = 4;
        options.view_capacity = leaf != nullptr ? leaf->view_capacity : 4;
        if (crt_runtime.enabled()) { options.view_capacity = crt_runtime.view_capacity(); }
        options.visible = false;
#if defined(COLOURWARS_PAINTER_SCRIPTED_PADS)
        options.scripted_gamepad_source = &painter_scripted_pads::source;
#endif
        Application app(options);
        app.initialize();
        crt_runtime.initialize(*app.renderer());
        const auto& device = app.renderer()->device_info();
        std::cout << "DEVICE backend=" << device.backend << " api=" << device.api
            << " name=" << device.device_name << " vendor=" << device.vendor_id
            << " device=" << device.device_id
            << " kind=" << (device.kind == RenderDeviceKind::hardware ? "hardware" :
                device.kind == RenderDeviceKind::software ? "software" : "unknown") << '\n';
        std::cout << "ADAPTER_POLICY " << (hosted_software ?
            "hosted_software_functional_only" : "hardware_only") << '\n';
        require(device.backend == "d3d11" && admits_adapter(device.kind, hosted_software),
            "adapter does not match D3D11 hardware-default or explicit hosted-software-functional policy");
        app.resource_loader()->register_kind("level", {
            [&](const std::string& directory, const std::string& name, bool) {
                auto info = std::make_unique<LevelLoadedInfo>((directory + name + ".json").c_str());
                info->validate();
                stages.push_back(Stage{ name });
                levels.add(name, std::move(info));
            }, nullptr });
        app.load_manifest((content / "manifest.json").string().c_str());
        // Silence through the groups the game assigns, as main.cpp does.
        sound_groups::set_muted(sound_groups::muted_by_environment());
        sound_groups::assign(*app.audio_resources(), tuning, presentation, levels, stages);
        sound_groups::apply(*app.audio_resources(), preferences);
        tuning.validate_resources(*app.render_resources(), *app.audio_resources());
        presentation.validate_resources(*app.render_resources(), *app.audio_resources());
        LevelBuilder builder(app.viewport_manager(), app.render_resources(),
            app.audio_resources(), &preferences, &levels, &tuning, &presentation,
            app.resolution_manager(), app.thread_pool(), app.partitioner(), nullptr, &crt_runtime);
        const Canvas canvas(app.render_resources());
        const std::filesystem::path trial_path = argc == 5 ? std::filesystem::path(argv[4]) : std::filesystem::path{};
        const PainterRunContext ctx{ app, levels, builder, canvas, tuning, presentation,
            preferences, content, output, records, crt_runtime, trial_path };
        if (leaf != nullptr)
        {
            leaf->run(ctx);
            return 0;
        }
        run_full_matrix(ctx);
        return 0;
    });
}
