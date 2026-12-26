#pragma once

// The display copy read from presentation.json's menu_text section: the fixed
// heading, prompt and item roles, the per-screen text records, and MenuText.
// Text, not layout; the formatters are defined in presentation_menu_text.cpp.

#include "game/match/match_award.h"
#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include "game/match/player_control.h"
#include "game/match/series_stage_rule.h"
#include "game/contracts/match_variant.h"
#include "game/config/presentation/presentation_match.h"
#include "game/input/controls_copy.h"
#include "game/objects/sub_type.h"

namespace labrador { class Keyboard; }

enum class MenuHeading
{
	home, options, credits, controls_audio, pad_sticks, players, join_players,
	mode, teams, weapons, arena, count
};

enum class MenuPrompt
{
	title, select_back, options, controls, sticks, mode, join, team, team_shuffle,
	weapon, arena_browse, arena_locked, missing_player, pause, pause_practice, pause_missing,
	select, credits, bot_team, bot_weapon, profiles, profile_name, count
};

enum class MenuItem
{
	play, options, credits, exit, resolution, fullscreen, team_palette,
	controls_audio, apply, back, single_match, best_of_three, best_of_five,
	match_length, one_player_practice, two_players, three_players, four_players,
	resume, restart, quit, yes, no, change_teams, change_weapons, change_level,
	exit_to_main_menu, pad_sticks, music_volume, sfx_volume, view_shake, aim_marker,
	reduce_effects, pad, move_deadzone, aim_deadzone, restore_defaults, keep, revert, keyboard_jump, pad_buttons, rumble, watch_replay, profiles, series_stage, vsync, variant, toggle_fire, graphics, crt_monitor, how_to_play, open_save_folder, count
};

struct MenuTitleText
{
	std::wstring wordmark;
	std::wstring subtitle;
	std::wstring start;
	std::wstring no_controller;
	// The build line under the title: {version}, {revision} and
	// {configuration}, each once (REL#5).
	std::wstring build;

	// build, formatted with this executable's build_info.
	std::wstring build_label() const;
};

struct MenuHelpText
{
	std::wstring controls;
	std::wstring pad_association;
	std::wstring aim_cutoff;
};

// The Keyboard Keys page (formerly Keyboard Jump): one capture row per
// KeyboardAction, then Reset, Apply and Back. Control labels are the game's
// (input_bindings.h); capture_ready_mouse is the Shoot row's prompt.
struct KeyboardKeysMenuText
{
	std::wstring heading, move_left, move_right, jump, drop, shoot, pause, sub, reset, help;
	std::wstring pending_status, saved_status, capture_wait_neutral, capture_ready, capture_ready_mouse;
	std::wstring capture_release, capture_rejected, capture_conflict, capture_cancelled, debug_collision;
	// menu_text.controls.labels, copied when read, which release_key names.
	ControlLabels labels;
	std::wstring release_key(std::wstring_view label, const labrador::Keyboard* keyboard = nullptr) const;
	// Clear-key prompt for Pause (also) using the localized None label without
	// loosening controls_text::key_line's strict A-Z/Space/mouse contract.
	std::wstring release_clear() const;
	// Index by KeyboardAction: move_left, move_right, jump, drop, shoot, pause, sub.
	const std::wstring& row(size_t index) const;
};

// The Pad Buttons page: one row per action entry, in PadAction order with the
// alternate after each primary (Sub has none). Control labels are the game's
// (input_bindings.h).
struct PadButtonsMenuText
{
	std::wstring heading, jump, jump_alternate, shoot, shoot_alternate, pause, pause_alternate, sub;
	std::wstring reset, help, pending_status, saved_status, conflict_status;
	// Index 0-6: jump, jump_alternate, shoot, shoot_alternate, pause, pause_alternate, sub.
	const std::wstring& row(size_t index) const;
};

// The Profiles page (ROAD#21): rows, help and its status lines. Names are
// the save's A-Z, 0-9 and spaces, widened as they are.
struct ProfilesMenuText
{
	std::wstring heading, profile, none, name, boost, worn_by, nobody, new_profile, delete_profile, help;
	std::wstring idle_status, saved_status, editing_status, name_taken_status, full_status,
		delete_confirm_status, deleted_status;
};

struct GraphicsMenuText
{
	std::wstring heading, help, pending, saved, saved_override, save_failed, launch_on, launch_off, override_on, override_off;
};

struct MenuStatusText
{
	std::wstring options_pending;
	std::wstring options_saved;
	std::wstring options_save_failed;
	std::wstring controls_pending;
	std::wstring controls_saved;
	std::wstring active_save_failed;
	std::wstring sticks_pending;
	std::wstring sticks_saved;
	std::wstring options_reverted;
	std::wstring options_display_failed;
	std::wstring options_rollback_failed;
	std::wstring options_open_save_folder_failed;
};

struct MenuValueText
{
	std::wstring on;
	std::wstring off;
	std::wstring random;
	std::wstring percentage;
	std::wstring duration_minutes;
	std::wstring duration_default;
	std::wstring resolution;
	std::wstring shared;
	// The Mode page's Series stage values, one per SeriesStageRule.
	std::wstring series_stage_same;
	std::wstring series_stage_rotate;
	std::wstring series_stage_losers_pick;
	// The Mode page's named match variants, one per MatchVariant.
	std::wstring variant_standard;
	std::wstring variant_endless_paint;
};

struct MenuConfirmationText
{
	std::wstring restart;
	std::wstring quit;
	std::wstring exit;
	std::wstring display;
};

struct MenuEndText
{
	std::wstring match_complete;
	std::wstring round_complete;
	std::wstring series_complete;
	std::wstring rematch;
	std::wstring play_series_again;
	std::wstring replay_draw;
	std::wstring next_round;
};

struct MenuResultsText
{
	std::wstring single_match_heading;
	std::wstring proceed;
	std::wstring continue_action;
	std::wstring save_arena;
	std::wstring arena_saved;
	std::wstring arena_save_failed;
	std::wstring contribution_heading;
	std::wstring share_basis;
	std::wstring empty_share_basis;
	std::wstring series_team_a_wins;
	std::wstring series_team_b_wins;
	std::wstring draw_no_win;
	std::wstring series_continues;
	std::wstring series_score;
	std::wstring round_heading;
	std::wstring competitive_team_a_wins;
	std::wstring competitive_team_b_wins;
	std::wstring competitive_draw;
	std::wstring contribution_team_a;
	std::wstring contribution_team_b;
	std::wstring solo_coverage;
	std::wstring team_a_percentage;
	std::wstring team_b_percentage;
	// The call-outs at the right of the contribution rows, one per award.
	std::wstring award_paint_laid;
	std::wstring award_recaptured;
	std::wstring award_airtime;
	std::wstring award_splats;
	const std::wstring& award_line(MatchAward award) const;
	// The caller renders the percentage. These wrappers preserve that string,
	// including unusual numeric spellings, without imposing a numeric domain.
	std::wstring solo_coverage_line(const std::wstring& percentage) const;
	std::wstring team_a_percentage_line(const std::wstring& percentage) const;
	std::wstring team_b_percentage_line(const std::wstring& percentage) const;
	// Current Sessions are first to 1, 2 or 3; completion prevents both
	// teams reaching the target in the same ledger.
	std::wstring score_line(int team_a_wins, int team_b_wins, int target) const;
	// Draws can advance a series beyond its best-of length. Every positive
	// int is supported; resource validation requires finite line spacing,
	// glyph offsets/advances and resulting pen/extents. Spacing may be zero or negative.
	std::wstring round_title(int round) const;
};

struct MenuStageText
{
	std::wstring browse_status;
	std::wstring locked_status;
	std::wstring briefing_label;
	std::wstring goal;
	std::wstring solo_objective;
	std::wstring versus_objective;
	std::wstring random_navigation;
	std::wstring locked_hint;
	std::wstring browse_hint;
	// Unconfirmed user stage (ROAD#16), in browse_hint's place.
	std::wstring user_hint;
	std::wstring solo_mode;
	std::wstring single_match_mode;
	std::wstring best_of_mode;
	std::wstring solo_roster;
	std::wstring versus_roster;
	std::wstring numbered_navigation;
	std::wstring random_hint;
	// Stage Select's heading when a losing team picks the next round's stage.
	std::wstring team_a_picks;
	std::wstring team_b_picks;
	// Drawn over the preview while Random is shown, in main_menu.fonts.announcement.
	std::wstring random_mark;
};

// Templates for the per-stage records. The caller renders the percentage
// (percentage_text); the templates own the words, their order and the joins.
// new_best and stage_best take {percentage}; played takes {count}; best_win and
// best_coverage take {percentage} and {played}, the formatted played line.
struct MenuRecordText
{
	std::wstring new_best;
	std::wstring stage_best;
	std::wstring best_win;
	std::wstring best_coverage;
	std::wstring played;
	std::wstring new_best_line(const std::wstring& percentage) const;
	std::wstring stage_best_line(const std::wstring& percentage) const;
	std::wstring played_line(int count) const;
	// Stage Select's line: solo practice's coverage or a versus roster's win share.
	std::wstring best_line(bool solo, const std::wstring& percentage, int count) const;
};

// Menu-only device names and roster rows. The player token retains the
// canonical P1-P4 badge identity; hardware slots remain separate from seats.
struct MenuLabelText
{
	std::wstring pad;
	std::wstring keyboard_mouse;
	std::wstring waiting;
	std::wstring roster_row;
	std::wstring bot;
	std::wstring bot_easy;
	std::wstring bot_normal;
	std::wstring bot_hard;
	// A seat's handicap on Weapon Select, one per level from none upward.
	std::wstring handicap_none;
	std::wstring handicap_plus_one;
	std::wstring handicap_plus_two;
	// A pad or Join row whose pad wears a profile: {device} and {name}.
	std::wstring worn_profile;
};

// Authored connection copy; the missing roster is assembled by the menu.
// Only pause_player_title has a numeric {player} token.
struct MenuConnectionText
{
	std::wstring join_reconnect_suffix;
	std::wstring join_ready;
	std::wstring join_waiting;
	std::wstring pause_title;
	std::wstring pause_player_title;
	std::wstring controller_lost;
	std::wstring all_connected;
	std::wstring teams_required;
	std::wstring team_choice_required;
};

// Pad Sticks preview copy. Percent signs and authored line breaks are literal;
// the menu supplies rounded integers rather than formatting raw input here.
struct MenuStickReadoutsText
{
	std::wstring connected;
	std::wstring disconnected;
	std::wstring raw_movement;
	std::wstring movement_response;
	std::wstring aim_inactive;
	std::wstring aim_active;
};

// The match countdown card's headings: before the opening count, before a
// resumed match and above a watched replay.
struct MenuCountdownText
{
	std::wstring get_ready;
	std::wstring resuming;
	std::wstring replay;
};

struct StageScanMenuText
{
	std::wstring heading = L"User-stage scan";
	std::wstring status = L"User-stage scan: {count} issue(s).";
	std::wstring browse_prompt = L"Left/Right Arena   Down Scan details   A/Enter Lock   B/Esc Back";
	std::wstring details_prompt = L"Left/Right Issue   Up/Down Page   A/Enter or B/Esc Back";
	std::wstring counter = L"Issue {file} of {files}   Page {page} of {pages}";
	std::wstring no_refusals = L"No user-stage issues were found.";
	std::wstring unicode_hint = L"Other characters use \\uXXXX; invalid UTF-8 uses \\xXX.";
	// Defaults remain because menu_text.stage_scan is optional (read in presentation_menu_text.cpp).
	std::wstring summary(size_t count) const;
	std::wstring progress(size_t file, size_t files, size_t page, size_t pages) const;
};

// menu_text.subs (ROAD#11): Weapon Select's line under each player's label,
// the Boost label then the sub, and each sub's description, which takes the
// tool's place while the sub is chosen. A choice is a SubType index, or
// sub_count for Random.
struct SubMenuText
{
	static constexpr size_t choice_count = sub_count + 1;
	// {handicap} and {sub}, each once: while the row's tool is chosen or it
	// is ready (line), and while its sub is (choosing).
	std::wstring line;
	std::wstring choosing;
	std::array<std::wstring, choice_count> names;
	std::array<std::wstring, choice_count> descriptions;
	// Throws out_of_range for a choice past Random.
	std::wstring label(size_t choice, bool choosing_sub, const std::wstring& handicap) const;
};

struct MenuSetupText
{
	std::wstring choose_team;
	std::wstring confirm_team;
	std::wstring choose_tool;
	std::wstring choose_sub;
	std::wstring ready;
};

struct ArenaGagsText
{
	std::wstring cloud_marquee;
	std::wstring slot_sixteen;
	std::wstring sun_label;
	std::wstring ctrl_z_sign;
	std::wstring drafts_label;
	std::wstring untitled_bar;
};

// Fixed roles select display text; navigation and accepted inputs remain code.
struct MenuText
{
	std::wstring brand;
	std::wstring solo_practice_hint;
	// Untimed practice's pause rows, with one {tool} or {sub} token.
	std::wstring practice_tool;
	std::wstring practice_sub;
	MenuTitleText title;
	std::wstring home_subtitle;
	std::wstring learn_start, learn_controls, learn_finish, learn_next;
    std::wstring quick_title, quick_body, quick_start, quick_customise;
	std::wstring display_trial_countdown;
	std::wstring options_palette_timing;
	MenuHelpText help;
	KeyboardKeysMenuText keyboard_jump;
	PadButtonsMenuText pad_buttons;
	ProfilesMenuText profiles;
	GraphicsMenuText graphics;
	MenuStatusText status;
	MenuValueText values;
	MenuConfirmationText confirmations;
	MenuEndText end;
	MenuResultsText results;
	MenuStageText stage;
	// menu_text.stage_names: each shipped stage's title by manifest id, in
	// the run's language. The base text equals the level file's display_name
	// (validate_stage_names, check_stage_names_agree); a user stage is never
	// in it and keeps its own display_name.
	std::map<std::string, std::wstring, std::less<>> stage_names;
	StageScanMenuText stage_scan;
	MenuRecordText records;
	MenuLabelText labels;
	MenuConnectionText connection;
	MenuStickReadoutsText stick_readouts;
	HudLabels hud;
	SubMenuText subs;
	MenuSetupText setup;
	MenuCountdownText countdown;
	ArenaGagsText arena_gags;
	// The in-match controls reminder and the control-label words (controls_copy.h).
	ControlsCopy controls;
	std::array<std::wstring, static_cast<size_t>(MenuHeading::count)> headings;
	std::array<std::wstring, static_cast<size_t>(MenuPrompt::count)> prompts;
	std::array<std::wstring, static_cast<size_t>(MenuItem::count)> items;
	const std::wstring& heading(MenuHeading heading) const;
	const std::wstring& prompt(MenuPrompt prompt) const;
	const std::wstring& item(MenuItem item) const;
	std::wstring display_countdown(int seconds) const;
	// Integer volume and rounded effective-deadzone values share the 0-100 domain.
	std::wstring setting_percentage(int value) const;
	// A per-pad switch that follows the shared one, showing what it resolves to.
	std::wstring setting_shared(bool value) const;
	// Positive finite seconds retain the Mode row's float division and default
	// stream precision, including scientific notation and minutes underflowing to 0.
	std::wstring setting_duration(float seconds, bool use_default) const;
	std::wstring quick_body_text(float duration_seconds) const;
	// Window presets and live fullscreen sizes share the positive int domain.
	std::wstring setting_resolution(int width, int height) const;
	const std::wstring& series_stage_value(SeriesStageRule rule) const;
	const std::wstring& variant_value(MatchVariant variant) const;
	// Stage summary domains follow the existing choices: best-of 3/5, and
	// one solo player or two through four versus players.
	std::wstring stage_best_of_mode(int best_of) const;
	std::wstring stage_roster(int players) const;
	// Concrete Arena indices are one-based; Random needs at least one eligible stage.
	std::wstring stage_navigation(size_t index, size_t total) const;
	std::wstring stage_random_hint(size_t count) const;
	// The stage_names entry for `id`, or nullptr when it has none.
	const std::wstring* stage_name(std::string_view id) const;
	// What a stage is called on screen: its stage_names entry, or the level's
	// own `authored` display_name (a user stage, a test fixture), widened and
	// checked as drawable with `where` naming it on failure. A user stage's id
	// never equals a shipped one in any case (user_stage_contract::same_name),
	// so the id alone decides.
	std::wstring stage_title(std::string_view id, const std::string& authored,
		const std::string& where) const;
	// -1 is unclaimed, 0-3 are pads and 4 is keyboard/mouse. Roster indices
	// are 0-3 and substitute the canonical badge label, never a device number.
	std::wstring device_label(int slot) const;
	std::wstring roster_label(int roster_index, int slot) const;
	std::wstring bot_label(BotDifficulty difficulty) const;
	std::wstring bot_roster_label(int roster_index, BotDifficulty difficulty) const;
	// Throws invalid_argument outside handicaps::valid.
	std::wstring handicap_label(int level) const;
	// `label` with the worn profile's name; an empty name returns it as is.
	std::wstring worn_profile_label(const std::wstring& label, std::string_view name) const;
	// Player numbers are the visible roster numbers 1-4, never device slots.
	std::wstring pause_title_for_player(int number) const;
	std::wstring practice_tool_label(std::wstring_view tool) const;
	std::wstring practice_sub_label(SubType sub) const;
	// Pad slots are 0-3; rounded percentages are -100 through 100 inclusive.
	std::wstring stick_connection(int pad_slot, bool connected) const;
	std::wstring stick_raw_movement(int value) const;
	std::wstring stick_movement_response(int value) const;
	std::wstring stick_aim_inactive(int raw_x, int raw_y) const;
	std::wstring stick_aim_active(int raw_x, int raw_y, int aim_x, int aim_y) const;
};
