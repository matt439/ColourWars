# Every consumer acceptance case, declared once. run-acceptance.ps1 reads this
# file for selection, sources, arguments and scheduling; CI selects through the
# runner's switches rather than writing case names out. A case compiles
# scripts/acceptance/<Name>.cpp, then its Sources, then every .cpp in a
# same-named folder, against the game library and both platform adapters.
#
#   Group        'default' (omitted): in the default list of every preset
#                (x64-asan runs Release's list).
#                'debug-only': in the Debug default list; refused in Release.
#                'opt-in': never run by default; -OptIn selects all of them.
#                CI compiles them all; nightly.yml runs them.
#   Sources      Extra sources, relative to the repository root.
#   Arguments    What the probe is given, in order: 'game' is the staged game
#                folder, 'repo' the checkout. Omitted means @('game').
#   StartRank    Started first, lowest rank first, when cases run in parallel:
#                the slowest cases in CI timings (acceptance-summary.json).
#   SlowInDebug  Left out by -SkipSlowDebug for a quicker local Debug run:
#                minutes each under Debug's checked iterators. CI runs them.
#   Utf8Output   Its output is decoded as UTF-8 (all probes decode UTF-8 per
#                command via OwnedCommand and can run in parallel).
#   Quick        An opt-in case short enough for every pull request; CI runs
#                these in Release with -QuickOptIn.
#   OwnLeg       Debug CI gives it a leg of its own (-OwnLegOnly; -SkipOwnLeg is
#                the rest), because it alone outlasts the other cases together.
#   NeedsTrial   An opt-in case that takes a private trial file the runner
#                cannot supply: it compiles, and -OptIn leaves it out of a run.
#   LinkEditorDocument
#                Links editor/colourwars_level_document.lib from the build.
@{
Cases = @(
    @{ Name = 'display_awake' }
    @{ Name = 'rumble' }
    @{ Name = 'rumble_adapter' }
    @{ Name = 'action_bindings' }
    @{ Name = 'toggle_fire' }
    @{ Name = 'input_bindings' }
    @{
        # HYG#102: the README and HOW-TO-PLAY controls tables name the defaults.
        Name = 'controls_help'
        Arguments = @('repo')
    }
    @{ Name = 'keyboard_jump_capture' }
    @{ Name = 'ammo' }
    @{ Name = 'match_variants' }
    @{ Name = 'sub_weapons' }
    @{ Name = 'settings' }
    @{ Name = 'initial_display' }
    @{ Name = 'crt_trial' }
    @{ Name = 'player_profiles' }
    @{ Name = 'match_records' }
    @{ Name = 'remembered_setup' }
    @{ Name = 'bot_roster' }
    @{ Name = 'stick_settings' }
    @{ Name = 'paint' }
    @{ Name = 'camera_framing' }
    @{ Name = 'view_shake' }
    @{
        Name = 'movement'
        StartRank = 12
    }
    @{ Name = 'movement_contact' }
    @{ Name = 'combat_feedback' }
    @{ Name = 'tool_motion' }
    @{ Name = 'weapon_feedback' }
    @{ Name = 'low_paint' }
    @{ Name = 'aim_marker' }
    @{ Name = 'player_identity' }
    @{ Name = 'blocked_shot' }
    @{ Name = 'round_shots' }
    @{ Name = 'idle_drip' }
    @{ Name = 'quiet_character' }
    @{ Name = 'figure_slips' }
    @{ Name = 'stage_selection' }
    @{ Name = 'team_palette' }
    @{ Name = 'team_selection' }
    @{ Name = 'menu_navigation' }
    @{
        Name = 'movement_course'
        StartRank = 8
    }
    @{
        Name = 'cq_blockout'
        Sources = @('scripts/acceptance/support/route_run.cpp')
        StartRank = 10
    }
    @{
        Name = 'crossfeed'
        Sources = @('scripts/acceptance/support/route_run.cpp')
        OwnLeg = $true
        StartRank = 1
        SlowInDebug = $true
    }
    @{
        Name = 'press_tower'
        Sources = @('scripts/acceptance/support/route_run.cpp')
        StartRank = 2
        SlowInDebug = $true
    }
    @{
        # Optional CLI sub-modes (--tools, --escape, --exchange) are manual-only design checks.
        Name = 'turbulence_blockout'
        StartRank = 13
    }
    @{ Name = 'resume_countdown' }
    @{ Name = 'match_suspension' }
    @{
        Name = 'debug_console'
        StartRank = 4
        SlowInDebug = $true
    }
    @{
        # The real game objects use the engine's audio seam unchanged. Its
        # recording backend, compiled ahead of the static engine archive, lets
        # this case observe sound calls without opening hardware.
        Name = 'story_audio'
        StartRank = 7
        Sources = @('external/labrador/engine/audio/null/audio_device.cpp')
    }
    @{
        Name = 'level_format'
        Arguments = @('game', 'repo')
        LinkEditorDocument = $true
    }
    @{ Name = 'fatal_report' }
    @{ Name = 'crash_record' }
    @{ Name = 'gameplay_tuning' }
    @{
        Name = 'menu_presentation'
        StartRank = 14
    }
    @{
        Name = 'weapon_catalog'
        StartRank = 17
    }
    @{
        Name = 'menu_text'
        StartRank = 3
        SlowInDebug = $true
    }
    @{ Name = 'locales' }
    @{ Name = 'menu_focus_motion' }
    @{ Name = 'display_trial' }
    @{ Name = 'tunnelling' }
    @{ Name = 'text_wrap' }
    @{ Name = 'terrain' }
    @{ Name = 'lethal_provenance' }
    @{ Name = 'out_of_bounds' }
    @{ Name = 'skirmish_bot' }
    @{ Name = 'paint_surfaces' }
    @{ Name = 'balance_regions' }
    @{
        Name = 'paint_underfoot'
        StartRank = 15
    }
    @{
        Name = 'moving_structure'
        StartRank = 6
        LinkEditorDocument = $true
    }
    @{
        Name = 'fixed_slab'
        StartRank = 16
        LinkEditorDocument = $true
    }
    @{ Name = 'practice_workshop' }
    @{ Name = 'results_awards' }
    @{
        Name = 'paint_ferry'
        StartRank = 5
    }
    @{
        Name = 'team_gate'
        StartRank = 9
    }
    @{ Name = 'bot_driver' }
    @{ Name = 'bot_runtime' }
    @{ Name = 'bot_recovery' }
    @{ Name = 'bot_ballistics' }
    @{ Name = 'bot_navigation' }
    @{ Name = 'bot_territory' }
    @{ Name = 'bot_gate_routes' }
    @{ Name = 'umbrella' }
    @{ Name = 'yard_fill' }
    @{ Name = 'sluice_works'; Sources = @('scripts/acceptance/support/route_run.cpp') }
    @{ Name = 'handicap' }
    @{
        Name = 'instant_replay'
        StartRank = 11
    }
    @{ Name = 'user_stages' }
    @{ Name = 'series_stage_rule' }
    @{ Name = 'session' }
    @{ Name = 'teammate_markers' }
    @{ Name = 'cursor_marker' }
    @{
        # Reuses only the reviewed measurement and serializer, not their
        # fixture or main. Its console output is UTF-8, decoded per command
        # via OwnedCommand.
        Name = 'balance_runner'
        Group = 'debug-only'
        Sources = @('scripts/acceptance/balance_regions/metrics.cpp', 'scripts/acceptance/balance_regions/csv.cpp')
        Utf8Output = $true
    }
    @{
        # Repeated Level builds on every stage between two _CrtMemCheckpoint
        # calls; the debug heap exists only in Debug (HYG#100).
        Name = 'level_heap'
        Group = 'debug-only'
    }
    @{
        Name = 'bot_trials'
        Quick = $true
        Group = 'opt-in'
    }
    @{
        Name = 'bot_combat_trials'
        Quick = $true
        Group = 'opt-in'
    }
    @{
        # Reuses balance_regions' reviewed measurement.
        Name = 'bot_team_trials'
        Group = 'opt-in'
        Sources = @('scripts/acceptance/balance_regions/metrics.cpp')
    }
    @{
        Name = 'bot_ascents'
        Quick = $true
        Group = 'opt-in'
    }
    @{
        Name = 'bot_arena_routes'
        Quick = $true
        Group = 'opt-in'
    }
    @{
        Name = 'bot_hill_routes'
        Quick = $true
        Group = 'opt-in'
    }
    @{
        Name = 'bot_turbulence_routes'
        Quick = $true
        Group = 'opt-in'
    }
    @{
        Name = 'bot_scan_cost'
        Group = 'opt-in'
    }
    @{
        Name = 'bot_mover_routes'
        Quick = $true
        Group = 'opt-in'
    }
    @{
        Name = 'bot_slab_routes'
        Quick = $true
        Group = 'opt-in'
    }
    @{
        Name = 'bot_blockout_routes'
        Quick = $true
        Group = 'opt-in'
    }
    @{
        # Optional CLI sub-modes (--routes, --replay, --pressure, --local-roles) are manual-only design checks.
        Name = 'turbulence_movers'
        Quick = $true
        Group = 'opt-in'
        LinkEditorDocument = $true
    }
    @{
        # Optional CLI sub-modes (--tools, --comparison) are manual-only design checks.
        Name = 'turbulence_slopes'
        Quick = $true
        Group = 'opt-in'
        Sources = @('scripts/acceptance/turbulence_movers/fixtures.cpp')
        LinkEditorDocument = $true
    }
    @{
        Name = 'turbulence_slab_routes'
        NeedsTrial = $true
        Group = 'opt-in'
        LinkEditorDocument = $true
    }
    @{
        Name = 'turbulence_slab_stage'
        Quick = $true
        Group = 'opt-in'
        Arguments = @('game', 'repo')
    }
    @{
        Name = 'turbulence_slab_tools'
        NeedsTrial = $true
        Group = 'opt-in'
        LinkEditorDocument = $true
    }
    @{
        # Fixed-seed mutants of the shipped levels and of three saves, through
        # the user-stage scan and Save: each loads or is refused (REV#62).
        Name = 'reader_mutations'
        Quick = $true
        Group = 'opt-in'
    }
)
}
