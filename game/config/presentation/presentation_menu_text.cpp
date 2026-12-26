#include "game/pch.h"
#include "game/config/presentation/presentation_menu_text.h"
#include "game/config/presentation/presentation_read.h"
#include "game/config/content_value.h"
#include "game/build_info.h"
#include "game/input/controls_text.h"

#include "engine/assets/json.h"
#include "engine/render/text_encoding.h"
#include "game/config/drawable_text.h"
#include "game/input/input_slots.h"
#include "game/match/match_rules.h"
#include "game/objects/player/player_badge.h"

#include <array>
#include <cmath>
#include <initializer_list>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Reads presentation.json's menu_text section and formats MenuText and
// MenuResultsText from it: label and stick-readout templates.

using namespace labrador;
using namespace presentation_read;

namespace
{
	std::wstring read_menu_line(const JsonValue& json, const char* key)
	{
		std::wstring text = drawable_text::widen_drawable(json.string(key), json.where() + ": " + key);
		if (text.find_first_not_of(L' ') == std::wstring::npos ||
			text.find_first_of(L"\r\n") != std::wstring::npos)
		{
			throw std::runtime_error(json.where() + ": '" + key + "' must be nonblank and single-line.");
		}
		return text;
	}

	// Whether every LF-separated line, the only line included, has a
	// nonblank character.
	bool every_line_nonblank(std::wstring_view text)
	{
		size_t begin = 0;
		for (;;)
		{
			const size_t end = text.find(L'\n', begin);
			if (text.substr(begin, end == std::wstring_view::npos ? end : end - begin).find_first_not_of(L' ') ==
				std::wstring_view::npos)
			{
				return false;
			}
			if (end == std::wstring_view::npos) { return true; }
			begin = end + 1;
		}
	}

	std::wstring read_menu_block(const JsonValue& json, const char* key)
	{
		std::wstring text = drawable_text::widen_drawable(json.string(key), json.where() + ": " + key);
		if (text.find(L'\r') != std::wstring::npos)
		{
			throw std::runtime_error(json.where() + ": '" + key + "' must use LF for authored line breaks.");
		}
		if (!every_line_nonblank(text))
		{
			throw std::runtime_error(json.where() + ": '" + key + "' must have a nonblank line between each authored LF break.");
		}
		return text;
	}
	std::wstring stick_percent_value(int value)
	{
		if (value < -100 || value > 100)
		{
			throw std::invalid_argument("Stick readout percentages must be between -100 and 100.");
		}
		return std::to_wstring(value);
	}
}

namespace presentation_read
{
	std::wstring format_label_template(const std::wstring& text,
		std::initializer_list<LabelToken> tokens, bool multiline)
	{
		for (const wchar_t character : text)
		{
			if ((character < drawable_text::first_drawable || character > drawable_text::last_drawable) &&
				!(multiline && character == L'\n'))
			{
				throw std::invalid_argument(multiline ?
					"Menu text must use drawable characters and its allowed LF line breaks." :
					"Menu label text must use drawable single-line characters.");
			}
		}
		if (!every_line_nonblank(text))
		{
			throw std::invalid_argument(multiline ?
				"Menu text must have a nonblank line between each authored LF break." :
				"Menu label text must be nonblank and single-line.");
		}
		std::wstring result;
		std::vector<std::wstring_view> used;
		for (size_t at = 0; at < text.size();)
		{
			if (text[at] != L'{')
			{
				if (text[at] == L'}')
				{
					throw std::invalid_argument("Menu text contains an unknown brace.");
				}
				result += text[at++];
				continue;
			}
			const size_t end = text.find(L'}', at);
			const std::wstring_view name = std::wstring_view(text).substr(at,
				end == std::wstring::npos ? end : end - at + 1);
			const auto token = std::find_if(tokens.begin(), tokens.end(),
				[&name](const LabelToken& candidate) { return candidate.name == name; });
			if (token == tokens.end() || std::find(used.begin(), used.end(), name) != used.end())
			{
				throw std::invalid_argument("Menu text requires each declared token exactly once and no other braces.");
			}
			used.push_back(name);
			// Scan only the original template. Inserted words cannot become
			// another token, and nested fragments cannot manufacture one.
			result += token->value;
			at = end + 1;
		}
		if (used.size() != tokens.size())
		{
			throw std::invalid_argument("Menu text requires each declared token exactly once.");
		}
		return result;
	}
	void read_title_quick_and_learn_text(const JsonValue& json, MenuText& text)
	{
		text.brand = read_menu_line(json, "brand");
		text.solo_practice_hint = read_menu_line(json, "solo_practice_hint");
		text.practice_tool = read_menu_line(json, "practice_tool");
		try { std::ignore = format_label_template(text.practice_tool, { { L"{tool}", L"Sprayer" } }); }
		catch (const std::invalid_argument& error)
		{ throw std::runtime_error(json.where() + ": practice_tool: " + error.what()); }
		text.practice_sub = read_menu_line(json, "practice_sub");
		try { std::ignore = format_label_template(text.practice_sub, { { L"{sub}", L"Grenade" } }); }
		catch (const std::invalid_argument& error)
		{ throw std::runtime_error(json.where() + ": practice_sub: " + error.what()); }
		text.options_palette_timing = read_menu_line(json, "options_palette_timing");
		text.display_trial_countdown = read_menu_line(json, "display_trial_countdown");
		try { std::ignore = format_label_template(text.display_trial_countdown, { { L"{seconds}", L"1" } }); }
		catch (const std::invalid_argument& error)
		{ throw std::runtime_error(json.where() + ": display_trial_countdown: " + error.what()); }
		const JsonValue title = json.object("title");
		text.title.wordmark = read_menu_block(title, "wordmark");
		text.title.subtitle = read_menu_line(title, "subtitle");
		text.title.start = read_menu_line(title, "start");
		text.title.no_controller = read_menu_line(title, "no_controller");
		text.title.build = read_menu_line(title, "build");
		try { std::ignore = text.title.build_label(); }
		catch (const std::invalid_argument& error)
		{ throw std::runtime_error(title.where() + ": build: " + error.what()); }
		text.home_subtitle = read_menu_line(json, "home_subtitle");
		const JsonValue quick = json.object("quick_match");
		content_value::require_known_keys(quick, {"title", "body", "start", "customise"});
		text.quick_title = read_menu_line(quick, "title");
		text.quick_body = read_menu_block(quick, "body");
		try
		{
			std::ignore = format_label_template(text.quick_body, { { L"{duration}", L"1" } }, true);
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(quick.where() + ": body: " + error.what());
		}
		text.quick_start = read_menu_line(quick, "start");
		text.quick_customise = read_menu_line(quick, "customise");
		const JsonValue learn = json.object("learn");
		content_value::require_known_keys(learn, {"start", "controls", "finish", "next"});
		text.learn_start = read_menu_block(learn, "start");
		text.learn_controls = read_menu_block(learn, "controls");
		text.learn_finish = read_menu_block(learn, "finish");
		text.learn_next = read_menu_line(learn, "next");
	}

	void read_controls_and_help_text(const JsonValue& json, MenuText& text)
	{
		// The control-label words and the in-match reminder, before the help
		// and the Keys status that format with them. Each template is
		// formatted once with the default controls, so a malformed token is
		// refused at startup rather than at a countdown.
		const JsonValue controls = json.object("controls");
		ControlsCopy& copy = text.controls;
		copy.keyboard_heading = read_menu_line(controls, "keyboard_heading");
		copy.gamepad_heading = read_menu_line(controls, "gamepad_heading");
		copy.keyboard_reminder = read_menu_block(controls, "keyboard_reminder");
		copy.gamepad_reminder = read_menu_block(controls, "gamepad_reminder");
		copy.gamepad_per_pad_reminder = read_menu_block(controls, "gamepad_per_pad_reminder");
		copy.gamepad_pad_line = read_menu_line(controls, "gamepad_pad_line");
		copy.per_pad = read_menu_line(controls, "per_pad");
		const JsonValue control_labels = controls.object("labels");
		for (const auto& field : { std::pair{ "space", &ControlLabels::space }, std::pair{ "escape", &ControlLabels::escape },
			std::pair{ "none", &ControlLabels::none }, std::pair{ "start", &ControlLabels::start },
			std::pair{ "mouse_left", &ControlLabels::mouse_left }, std::pair{ "mouse_right", &ControlLabels::mouse_right },
			std::pair{ "mouse_middle", &ControlLabels::mouse_middle }, std::pair{ "mouse_x1", &ControlLabels::mouse_x1 },
			std::pair{ "mouse_x2", &ControlLabels::mouse_x2 } })
		{ copy.labels.*field.second = read_menu_line(control_labels, field.first); }
		const auto check_controls = [&](const char* key, const auto& format)
		{
			try { std::ignore = format(); }
			catch (const std::invalid_argument& error)
			{ throw std::runtime_error(controls.where() + ": " + key + ": " + error.what()); }
		};
		const InputBindings defaults;
		check_controls("keyboard_reminder", [&] { return controls_text::keyboard_controls_reminder(copy, defaults); });
		const std::array<int, 1> one_pad{ 0 };
		check_controls("gamepad_reminder", [&] { return controls_text::pad_controls_reminder(copy, defaults, one_pad); });
		InputBindings mixed;
		mixed.pads.back()[PadAction::pause] = { PadControl::y, PadControl::none };
		const std::array<int, 2> mixed_pads{ 0, input_slots::pad_count - 1 };
		check_controls("gamepad_per_pad_reminder and gamepad_pad_line",
			[&] { return controls_text::pad_controls_reminder(copy, mixed, mixed_pads); });
		const JsonValue help = json.object("help");
		text.help.controls = read_menu_block(help, "controls");
		try { std::ignore = controls_text::controls_help(copy, text.help.controls, Key::space); }
		catch (const std::invalid_argument& error)
		{ throw std::runtime_error(help.where() + ": controls: " + error.what()); }
		text.help.pad_association = read_menu_block(help, "pad_association");
		text.help.aim_cutoff = read_menu_line(help, "aim_cutoff");
	}

	void read_settings_pages_text(const JsonValue& json, MenuText& text)
	{
		const JsonValue jump = json.object("keyboard_jump");
		KeyboardKeysMenuText& keys = text.keyboard_jump;
		for (const auto& field : { std::pair{ "heading", &KeyboardKeysMenuText::heading },
			std::pair{ "move_left", &KeyboardKeysMenuText::move_left }, std::pair{ "move_right", &KeyboardKeysMenuText::move_right },
			std::pair{ "jump", &KeyboardKeysMenuText::jump }, std::pair{ "drop", &KeyboardKeysMenuText::drop },
			std::pair{ "shoot", &KeyboardKeysMenuText::shoot }, std::pair{ "pause", &KeyboardKeysMenuText::pause },
			std::pair{ "sub", &KeyboardKeysMenuText::sub }, std::pair{ "reset", &KeyboardKeysMenuText::reset },
			std::pair{ "pending_status", &KeyboardKeysMenuText::pending_status }, std::pair{ "saved_status", &KeyboardKeysMenuText::saved_status },
			std::pair{ "capture_wait_neutral", &KeyboardKeysMenuText::capture_wait_neutral }, std::pair{ "capture_ready", &KeyboardKeysMenuText::capture_ready },
			std::pair{ "capture_ready_mouse", &KeyboardKeysMenuText::capture_ready_mouse },
			std::pair{ "capture_release", &KeyboardKeysMenuText::capture_release }, std::pair{ "capture_rejected", &KeyboardKeysMenuText::capture_rejected },
			std::pair{ "capture_conflict", &KeyboardKeysMenuText::capture_conflict }, std::pair{ "capture_cancelled", &KeyboardKeysMenuText::capture_cancelled },
			std::pair{ "debug_collision", &KeyboardKeysMenuText::debug_collision } })
		{ keys.*field.second = read_menu_line(jump, field.first); }
		keys.help = read_menu_block(jump, "help");
		keys.labels = text.controls.labels;
		for (const auto& field : { std::pair{ "capture_release", &KeyboardKeysMenuText::capture_release } })
		{
			try { std::ignore = controls_text::key_line(keys.labels, keys.*field.second, keys.labels.space); }
			catch (const std::invalid_argument& error)
			{ throw std::runtime_error(jump.where() + ": " + field.first + ": " + error.what()); }
		}

		const JsonValue graphics = json.object("graphics");
		content_value::require_known_keys(graphics, { "heading", "help", "pending", "saved", "saved_override", "save_failed",
			"launch_on", "launch_off", "override_on", "override_off" });
		for (const auto& field : { std::pair{ "heading", &GraphicsMenuText::heading },
			std::pair{ "pending", &GraphicsMenuText::pending }, std::pair{ "saved", &GraphicsMenuText::saved },
			std::pair{ "saved_override", &GraphicsMenuText::saved_override },
			std::pair{ "save_failed", &GraphicsMenuText::save_failed }, std::pair{ "launch_on", &GraphicsMenuText::launch_on },
			std::pair{ "launch_off", &GraphicsMenuText::launch_off }, std::pair{ "override_on", &GraphicsMenuText::override_on },
			std::pair{ "override_off", &GraphicsMenuText::override_off } })
		{ text.graphics.*field.second = read_menu_line(graphics, field.first); }
		text.graphics.help = read_menu_block(graphics, "help");
		const JsonValue status = json.object("status");
		const JsonValue pad_buttons = json.object("pad_buttons");
		PadButtonsMenuText& buttons = text.pad_buttons;
		for (const auto& field : { std::pair{ "heading", &PadButtonsMenuText::heading },
			std::pair{ "jump", &PadButtonsMenuText::jump }, std::pair{ "jump_alternate", &PadButtonsMenuText::jump_alternate },
			std::pair{ "shoot", &PadButtonsMenuText::shoot }, std::pair{ "shoot_alternate", &PadButtonsMenuText::shoot_alternate },
			std::pair{ "pause", &PadButtonsMenuText::pause }, std::pair{ "pause_alternate", &PadButtonsMenuText::pause_alternate },
			std::pair{ "sub", &PadButtonsMenuText::sub }, std::pair{ "reset", &PadButtonsMenuText::reset }, std::pair{ "pending_status", &PadButtonsMenuText::pending_status },
			std::pair{ "saved_status", &PadButtonsMenuText::saved_status }, std::pair{ "conflict_status", &PadButtonsMenuText::conflict_status } })
		{ buttons.*field.second = read_menu_line(pad_buttons, field.first); }
		buttons.help = read_menu_block(pad_buttons, "help");
		const JsonValue profiles = json.object("profiles");
		ProfilesMenuText& profile_text = text.profiles;
		for (const auto& field : { std::pair{ "heading", &ProfilesMenuText::heading },
			std::pair{ "profile", &ProfilesMenuText::profile }, std::pair{ "none", &ProfilesMenuText::none },
			std::pair{ "name", &ProfilesMenuText::name }, std::pair{ "boost", &ProfilesMenuText::boost },
			std::pair{ "worn_by", &ProfilesMenuText::worn_by }, std::pair{ "nobody", &ProfilesMenuText::nobody },
			std::pair{ "new_profile", &ProfilesMenuText::new_profile }, std::pair{ "delete_profile", &ProfilesMenuText::delete_profile },
			std::pair{ "idle_status", &ProfilesMenuText::idle_status }, std::pair{ "saved_status", &ProfilesMenuText::saved_status },
			std::pair{ "editing_status", &ProfilesMenuText::editing_status },
			std::pair{ "name_taken_status", &ProfilesMenuText::name_taken_status },
			std::pair{ "full_status", &ProfilesMenuText::full_status },
			std::pair{ "delete_confirm_status", &ProfilesMenuText::delete_confirm_status },
			std::pair{ "deleted_status", &ProfilesMenuText::deleted_status } })
		{ profile_text.*field.second = read_menu_line(profiles, field.first); }
		profile_text.help = read_menu_block(profiles, "help");
		text.status.options_pending = read_menu_line(status, "options_pending");
		text.status.options_saved = read_menu_line(status, "options_saved");
		text.status.options_save_failed = read_menu_line(status, "options_save_failed");
		text.status.controls_pending = read_menu_line(status, "controls_pending");
		text.status.controls_saved = read_menu_line(status, "controls_saved");
		text.status.active_save_failed = read_menu_line(status, "active_save_failed");
		text.status.sticks_pending = read_menu_line(status, "sticks_pending");
		text.status.sticks_saved = read_menu_line(status, "sticks_saved");
		text.status.options_reverted = read_menu_line(status, "options_reverted");
		text.status.options_display_failed = read_menu_line(status, "options_display_failed");
		text.status.options_rollback_failed = read_menu_line(status, "options_rollback_failed");
		text.status.options_open_save_folder_failed = read_menu_line(status, "options_open_save_folder_failed");
		const JsonValue values = json.object("values");
		text.values.on = read_menu_line(values, "on");
		text.values.off = read_menu_line(values, "off");
		text.values.random = read_menu_line(values, "random");
		text.values.percentage = read_menu_line(values, "percentage");
		try
		{
			std::ignore = format_label_template(text.values.percentage, { { L"{value}", L"0" } });
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(values.where() + ": percentage: " + error.what());
		}
		for (const auto& field : { std::pair("duration_minutes", &text.values.duration_minutes),
			std::pair("duration_default", &text.values.duration_default),
			std::pair("shared", &text.values.shared) })
		{
			*field.second = read_menu_line(values, field.first);
			try
			{
				std::ignore = format_label_template(*field.second, { { L"{value}", L"0" } });
			}
			catch (const std::invalid_argument& error)
			{
				throw std::runtime_error(values.where() + ": " + field.first + ": " + error.what());
			}
		}
		text.values.series_stage_same = read_menu_line(values, "series_stage_same");
		text.values.series_stage_rotate = read_menu_line(values, "series_stage_rotate");
		text.values.series_stage_losers_pick = read_menu_line(values, "series_stage_losers_pick");
		text.values.variant_standard = read_menu_line(values, "variant_standard");
		text.values.variant_endless_paint = read_menu_line(values, "variant_endless_paint");
		text.values.resolution = read_menu_line(values, "resolution");
		try
		{
			std::ignore = format_label_template(text.values.resolution,
				{ { L"{width}", L"1" }, { L"{height}", L"1" } });
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(values.where() + ": resolution: " + error.what());
		}
		const JsonValue confirmations = json.object("confirmations");
		text.confirmations.restart = read_menu_line(confirmations, "restart");
		text.confirmations.quit = read_menu_line(confirmations, "quit");
		text.confirmations.exit = read_menu_line(confirmations, "exit");
		text.confirmations.display = read_menu_line(confirmations, "display");
	}

	void read_end_and_results_text(const JsonValue& json, MenuText& text)
	{
		const JsonValue end = json.object("end");
		text.end.match_complete = read_menu_line(end, "match_complete");
		text.end.round_complete = read_menu_line(end, "round_complete");
		text.end.series_complete = read_menu_line(end, "series_complete");
		text.end.rematch = read_menu_line(end, "rematch");
		text.end.play_series_again = read_menu_line(end, "play_series_again");
		text.end.replay_draw = read_menu_line(end, "replay_draw");
		text.end.next_round = read_menu_line(end, "next_round");
		const JsonValue results = json.object("results");
		text.results.single_match_heading = read_menu_line(results, "single_match_heading");
		text.results.proceed = read_menu_line(results, "proceed");
		text.results.continue_action = read_menu_line(results, "continue_action");
		text.results.save_arena = read_menu_line(results, "save_arena");
		text.results.arena_saved = read_menu_line(results, "arena_saved");
		text.results.arena_save_failed = read_menu_line(results, "arena_save_failed");
		text.results.contribution_heading = read_menu_line(results, "contribution_heading");
		text.results.share_basis = read_menu_line(results, "share_basis");
		text.results.empty_share_basis = read_menu_line(results, "empty_share_basis");
		text.results.series_team_a_wins = read_menu_line(results, "series_team_a_wins");
		text.results.series_team_b_wins = read_menu_line(results, "series_team_b_wins");
		text.results.draw_no_win = read_menu_line(results, "draw_no_win");
		text.results.series_continues = read_menu_line(results, "series_continues");
		text.results.series_score = read_menu_line(results, "series_score");
		try
		{
			std::ignore = text.results.score_line(0, 0, 1);
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(results.where() + ": series_score: " + error.what());
		}
		text.results.round_heading = read_menu_line(results, "round_heading");
		try
		{
			std::ignore = text.results.round_title(1);
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(results.where() + ": round_heading: " + error.what());
		}
		text.results.competitive_team_a_wins = read_menu_line(results, "competitive_team_a_wins");
		text.results.competitive_team_b_wins = read_menu_line(results, "competitive_team_b_wins");
		text.results.competitive_draw = read_menu_line(results, "competitive_draw");
		text.results.contribution_team_a = read_menu_line(results, "contribution_team_a");
		text.results.contribution_team_b = read_menu_line(results, "contribution_team_b");
		text.results.award_paint_laid = read_menu_line(results, "award_paint_laid");
		text.results.award_recaptured = read_menu_line(results, "award_recaptured");
		text.results.award_airtime = read_menu_line(results, "award_airtime");
		text.results.award_splats = read_menu_line(results, "award_splats");
		const auto read_results_percentage = [&](const char* key)
		{
			const std::wstring value = read_menu_line(results, key);
			try
			{
				std::ignore = format_label_template(value, { { L"{percentage}", L"0.0%" } });
			}
			catch (const std::invalid_argument& error)
			{
				throw std::runtime_error(results.where() + ": " + key + ": " + error.what());
			}
			return value;
		};
		text.results.solo_coverage = read_results_percentage("solo_coverage");
		text.results.team_a_percentage = read_results_percentage("team_a_percentage");
		text.results.team_b_percentage = read_results_percentage("team_b_percentage");
	}

	void read_stage_and_records_text(const JsonValue& json, MenuText& text)
	{
		const JsonValue stage = json.object("stage");
		text.stage.browse_status = read_menu_line(stage, "browse_status");
		text.stage.locked_status = read_menu_line(stage, "locked_status");
		text.stage.briefing_label = read_menu_line(stage, "briefing_label");
		text.stage.goal = read_menu_line(stage, "goal");
		text.stage.solo_objective = read_menu_block(stage, "solo_objective");
		text.stage.versus_objective = read_menu_block(stage, "versus_objective");
		text.stage.random_navigation = read_menu_line(stage, "random_navigation");
		text.stage.locked_hint = read_menu_block(stage, "locked_hint");
		text.stage.browse_hint = read_menu_block(stage, "browse_hint");
		text.stage.user_hint = read_menu_block(stage, "user_hint");
		text.stage.solo_mode = read_menu_line(stage, "solo_mode");
		text.stage.single_match_mode = read_menu_line(stage, "single_match_mode");
		const auto read_stage_summary = [&](const char* key, const wchar_t* token)
		{
			const std::wstring value = read_menu_line(stage, key);
			try
			{
				std::ignore = format_label_template(value, { { token, L"1" } });
			}
			catch (const std::invalid_argument& error)
			{
				throw std::runtime_error(stage.where() + ": " + key + ": " + error.what());
			}
			return value;
		};
		text.stage.best_of_mode = read_stage_summary("best_of_mode", L"{best_of}");
		text.stage.solo_roster = read_stage_summary("solo_roster", L"{players}");
		text.stage.versus_roster = read_stage_summary("versus_roster", L"{players}");
		text.stage.numbered_navigation = read_menu_line(stage, "numbered_navigation");
		try
		{
			std::ignore = format_label_template(text.stage.numbered_navigation,
				{ { L"{index}", L"1" }, { L"{total}", L"1" } });
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(stage.where() + ": numbered_navigation: " + error.what());
		}
		text.stage.random_hint = read_menu_block(stage, "random_hint");
		try
		{
			std::ignore = format_label_template(text.stage.random_hint, { { L"{count}", L"1" } }, true);
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(stage.where() + ": random_hint: " + error.what());
		}
		text.stage.team_a_picks = read_menu_line(stage, "team_a_picks");
		text.stage.team_b_picks = read_menu_line(stage, "team_b_picks");
		text.stage.random_mark = read_menu_line(stage, "random_mark");
		// Keyed by data, not by a C++ list: which ids are shipped is the
		// manifest's, so validate_stage_names judges the key set once it loads.
		const JsonValue stage_names = json.object("stage_names");
		for (const std::string& id : stage_names.keys())
		{
			if (!id.empty() && id.front() == '_') { continue; }
			if (text.stage_names.contains(id))
			{
				throw std::runtime_error(stage_names.where() + ": '" + id +
					"' appears more than once. Only the first would be read, so name it once.");
			}
			text.stage_names.emplace(id, read_menu_line(stage_names, id.c_str()));
		}
		const JsonValue records = json.object("records");
		const auto read_record = [&](const char* key, std::initializer_list<LabelToken> tokens)
		{
			const std::wstring value = read_menu_line(records, key);
			try { std::ignore = format_label_template(value, tokens); }
			catch (const std::invalid_argument& error)
			{ throw std::runtime_error(records.where() + ": " + key + ": " + error.what()); }
			return value;
		};
		text.records.new_best = read_record("new_best", { { L"{percentage}", L"0.0%" } });
		text.records.stage_best = read_record("stage_best", { { L"{percentage}", L"0.0%" } });
		text.records.best_win = read_record("best_win", { { L"{percentage}", L"0.0%" }, { L"{played}", L"1" } });
		text.records.best_coverage = read_record("best_coverage", { { L"{percentage}", L"0.0%" }, { L"{played}", L"1" } });
		text.records.played = read_record("played", { { L"{count}", L"1" } });
	}

	void read_match_copy_text(const JsonValue& json, MenuText& text)
	{
		const JsonValue hud = json.object("hud");
		text.hud.team_a = read_menu_line(hud, "team_a");
		text.hud.team_b = read_menu_line(hud, "team_b");
		text.hud.health = read_menu_line(hud, "health");
		text.hud.paint = read_menu_line(hud, "paint");
		const JsonValue setup = json.object("setup");
		content_value::require_known_keys(setup, { "choose_team", "confirm_team", "choose_tool", "choose_sub", "ready" });
		text.setup.choose_team = read_menu_line(setup, "choose_team");
		text.setup.confirm_team = read_menu_line(setup, "confirm_team");
		text.setup.choose_tool = read_menu_line(setup, "choose_tool");
		text.setup.choose_sub = read_menu_line(setup, "choose_sub");
		text.setup.ready = read_menu_line(setup, "ready");
		const JsonValue subs = json.object("subs");
		content_value::require_known_keys(subs, { "line", "choosing", "choices" });
		text.subs.line = read_menu_line(subs, "line");
		text.subs.choosing = read_menu_line(subs, "choosing");
		const JsonValue sub_choices = subs.object("choices");
		{
			std::vector<std::string_view> sub_keys(sub_names.begin(), sub_names.end());
			sub_keys.push_back("random");
			for (size_t index = 0; index < sub_keys.size(); ++index)
			{
				const JsonValue choice = sub_choices.object(std::string(sub_keys[index]).c_str());
				content_value::require_known_keys(choice, { "name", "description" });
				text.subs.names[index] = read_menu_line(choice, "name");
				text.subs.descriptions[index] = read_menu_block(choice, "description");
			}
			content_value::require_known_keys(sub_choices, sub_keys);
		}
		for (const bool choosing : { false, true })
		{
			try { std::ignore = text.subs.label(0, choosing, L"Boost: Off"); }
			catch (const std::invalid_argument& error)
			{ throw std::runtime_error(subs.where() + ": " + (choosing ? "choosing" : "line") + ": " + error.what()); }
		}
		const JsonValue countdown = json.object("countdown");
		text.countdown.get_ready = read_menu_line(countdown, "get_ready");
		text.countdown.resuming = read_menu_line(countdown, "resuming");
		text.countdown.replay = read_menu_line(countdown, "replay");
		const JsonValue gags = json.object("arena_gags");
		content_value::require_known_keys(gags, { "cloud_marquee", "slot_sixteen",
			"sun_label", "ctrl_z_sign", "drafts_label", "untitled_bar" });
		text.arena_gags.cloud_marquee = read_menu_line(gags, "cloud_marquee");
		text.arena_gags.slot_sixteen = read_menu_line(gags, "slot_sixteen");
		text.arena_gags.sun_label = read_menu_line(gags, "sun_label");
		text.arena_gags.ctrl_z_sign = read_menu_line(gags, "ctrl_z_sign");
		text.arena_gags.drafts_label = read_menu_line(gags, "drafts_label");
		text.arena_gags.untitled_bar = read_menu_line(gags, "untitled_bar");
		const JsonValue headings = json.object("headings");
		for (size_t index = 0; index < text.headings.size(); ++index)
		{
			text.headings[index] = read_menu_line(headings, menu_heading_keys[index]);
		}
		const JsonValue prompts = json.object("prompts");
		for (size_t index = 0; index < text.prompts.size(); ++index)
		{
			text.prompts[index] = read_menu_line(prompts, menu_prompt_keys[index]);
		}
		const JsonValue items = json.object("items");
		for (size_t index = 0; index < text.items.size(); ++index)
		{
			text.items[index] = read_menu_line(items, menu_item_keys[index]);
		}
	}

	void read_labels_connection_and_scan_text(const JsonValue& json, MenuText& text)
	{
		const JsonValue labels = json.object("labels");
		const auto read_label = [&](const char* key, std::initializer_list<LabelToken> tokens)
		{
			const std::wstring value = read_menu_line(labels, key);
			try
			{
				std::ignore = format_label_template(value, tokens);
			}
			catch (const std::invalid_argument& error)
			{
				throw std::runtime_error(labels.where() + ": " + key + ": " + error.what());
			}
			return value;
		};
		text.labels.pad = read_label("pad", { { L"{pad}", L"1" } });
		text.labels.keyboard_mouse = read_label("keyboard_mouse", {});
		text.labels.waiting = read_label("waiting", {});
		text.labels.roster_row = read_label("roster_row",
			{ { L"{player}", L"P1" }, { L"{device}", L"Pad 1" } });
		text.labels.bot = read_label("bot", { { L"{difficulty}", L"Normal" } });
		text.labels.bot_easy = read_label("bot_easy", {});
		text.labels.bot_normal = read_label("bot_normal", {});
		text.labels.bot_hard = read_label("bot_hard", {});
		text.labels.handicap_none = read_label("handicap_none", {});
		text.labels.handicap_plus_one = read_label("handicap_plus_one", {});
		text.labels.handicap_plus_two = read_label("handicap_plus_two", {});
		text.labels.worn_profile = read_label("worn_profile", { { L"{device}", L"Pad 1" }, { L"{name}", L"ALEX" } });
		const JsonValue connection = json.object("connection");
		text.connection.join_reconnect_suffix = read_menu_line(connection, "join_reconnect_suffix");
		text.connection.join_ready = read_menu_line(connection, "join_ready");
		text.connection.join_waiting = read_menu_line(connection, "join_waiting");
		text.connection.pause_title = read_menu_line(connection, "pause_title");
		text.connection.pause_player_title = read_menu_line(connection, "pause_player_title");
		text.connection.controller_lost = read_menu_line(connection, "controller_lost");
		text.connection.all_connected = read_menu_line(connection, "all_connected");
		text.connection.teams_required = read_menu_line(connection, "teams_required");
		text.connection.team_choice_required = read_menu_line(connection, "team_choice_required");
		try { std::ignore = format_label_template(text.connection.pause_player_title, { { L"{player}", L"1" } }); }
		catch (const std::invalid_argument& error)
		{ throw std::runtime_error(connection.where() + ": pause_player_title: " + error.what()); }
		const JsonValue stick_readouts = json.object("stick_readouts");
		const auto read_stick = [&](const char* key, bool multiline,
			std::initializer_list<LabelToken> tokens)
		{
			const std::wstring value = multiline ? read_menu_block(stick_readouts, key) : read_menu_line(stick_readouts, key);
			try
			{
				std::ignore = format_label_template(value, tokens, multiline);
			}
			catch (const std::invalid_argument& error)
			{
				throw std::runtime_error(stick_readouts.where() + ": " + key + ": " + error.what());
			}
			return value;
		};
		text.stick_readouts.connected = read_stick("connected", false, { { L"{device}", L"" } });
		text.stick_readouts.disconnected = read_stick("disconnected", false, { { L"{device}", L"" } });
		text.stick_readouts.raw_movement = read_stick("raw_movement", false, { { L"{value}", L"" } });
		text.stick_readouts.movement_response = read_stick("movement_response", false, { { L"{value}", L"" } });
		text.stick_readouts.aim_inactive = read_stick("aim_inactive", true,
			{ { L"{raw_x}", L"" }, { L"{raw_y}", L"" } });
		text.stick_readouts.aim_active = read_stick("aim_active", true,
			{ { L"{raw_x}", L"" }, { L"{raw_y}", L"" }, { L"{aim_x}", L"" }, { L"{aim_y}", L"" } });
		if (json.has("stage_scan"))
		{
			const JsonValue scan = json.object("stage_scan");
			content_value::require_known_keys(scan, { "heading", "status", "browse_prompt",
				"details_prompt", "counter", "no_refusals", "unicode_hint" });
			text.stage_scan.heading = read_menu_line(scan, "heading");
			text.stage_scan.status = read_menu_line(scan, "status");
			text.stage_scan.browse_prompt = read_menu_line(scan, "browse_prompt");
			text.stage_scan.details_prompt = read_menu_line(scan, "details_prompt");
			text.stage_scan.counter = read_menu_line(scan, "counter");
			text.stage_scan.no_refusals = read_menu_line(scan, "no_refusals");
			text.stage_scan.unicode_hint = read_menu_line(scan, "unicode_hint");
		}
		try
		{
			std::ignore = text.stage_scan.summary(1);
			std::ignore = text.stage_scan.progress(1, 1, 1, 1);
		}
		catch (const std::invalid_argument& error)
		{ throw std::runtime_error(json.where() + ": stage_scan: " + error.what()); }
	}

	MenuText read_menu_text(const JsonValue& root)
	{
		const JsonValue json = root.object("menu_text");
		// stage_scan is optional, so a misspelt key must fail rather than be skipped.
		content_value::require_known_keys(json, { "brand", "solo_practice_hint", "practice_tool", "practice_sub",
			"quick_match", "learn", "graphics", "options_palette_timing", "title", "home_subtitle", "display_trial_countdown", "help",
			"keyboard_jump", "pad_buttons", "profiles", "status", "values", "confirmations", "end",
			"results", "stage_scan", "stage", "stage_names", "records", "labels", "connection",
			"stick_readouts", "hud", "subs", "setup", "countdown", "arena_gags", "controls", "headings", "prompts", "items" });
		MenuText text;
		read_title_quick_and_learn_text(json, text);
		read_controls_and_help_text(json, text);
		read_settings_pages_text(json, text);
		read_end_and_results_text(json, text);
		read_stage_and_records_text(json, text);
		read_match_copy_text(json, text);
		read_labels_connection_and_scan_text(json, text);
		return text;
	}
}

std::wstring StageScanMenuText::summary(size_t count) const
{
	if (count == 0) { return this->no_refusals; }
	return format_label_template(this->status, { { L"{count}", std::to_wstring(count) } });
}

std::wstring StageScanMenuText::progress(size_t file, size_t files, size_t page, size_t pages) const
{
	if (file == 0 || file > files || page == 0 || page > pages)
	{ throw std::invalid_argument("User-stage progress requires one-based file and page indices."); }
	return format_label_template(this->counter,
		{ { L"{file}", std::to_wstring(file) }, { L"{files}", std::to_wstring(files) },
		  { L"{page}", std::to_wstring(page) }, { L"{pages}", std::to_wstring(pages) } });
}

std::wstring KeyboardKeysMenuText::release_key(std::wstring_view label, const labrador::Keyboard* keyboard) const
{ return controls_text::key_line(this->labels, this->capture_release, label, keyboard); }

std::wstring KeyboardKeysMenuText::release_clear() const
{ return format_label_template(this->capture_release, { { L"{key}", this->labels.none } }); }

const std::wstring& KeyboardKeysMenuText::row(size_t index) const
{
	const std::array<const std::wstring*, 7> rows{ &this->move_left, &this->move_right, &this->jump,
		&this->drop, &this->shoot, &this->pause, &this->sub };
	return *rows.at(index);
}

const std::wstring& PadButtonsMenuText::row(size_t index) const
{
	const std::array<const std::wstring*, 7> rows{ &this->jump, &this->jump_alternate, &this->shoot,
		&this->shoot_alternate, &this->pause, &this->pause_alternate, &this->sub };
	return *rows.at(index);
}

const std::wstring& MenuText::heading(MenuHeading heading) const
{
	return this->headings.at(static_cast<size_t>(heading));
}

const std::wstring& MenuText::prompt(MenuPrompt prompt) const
{
	return this->prompts.at(static_cast<size_t>(prompt));
}

const std::wstring& MenuText::item(MenuItem item) const
{
	return this->items.at(static_cast<size_t>(item));
}

std::wstring MenuTitleText::build_label() const
{
	return format_label_template(this->build, {
		{ L"{version}", labrador::widen(build_info::version) },
		{ L"{revision}", labrador::widen(build_info::game_short_revision) },
		{ L"{configuration}", labrador::widen(build_info::configuration) } });
}

std::wstring MenuText::display_countdown(int seconds) const
{
	if (seconds < 0) { throw std::out_of_range("Display countdown seconds must be nonnegative."); }
	return format_label_template(this->display_trial_countdown, { { L"{seconds}", std::to_wstring(seconds) } });
}

std::wstring SubMenuText::label(size_t choice, bool choosing_sub, const std::wstring& handicap) const
{
	return format_label_template(choosing_sub ? this->choosing : this->line,
		{ { L"{handicap}", handicap }, { L"{sub}", this->names.at(choice) } });
}

std::wstring MenuText::practice_tool_label(std::wstring_view tool) const
{
	return format_label_template(this->practice_tool, { { L"{tool}", std::wstring(tool) } });
}

std::wstring MenuText::practice_sub_label(SubType sub) const
{
	const size_t index = static_cast<size_t>(sub);
	if (index >= sub_count)
	{
		throw std::out_of_range("Practice sub label requires a concrete sub weapon.");
	}
	return format_label_template(this->practice_sub, { { L"{sub}", this->subs.names[index] } });
}

std::wstring MenuText::pause_title_for_player(int number) const
{
	if (!valid_player_count(number))
	{
		throw std::invalid_argument("Pause title requires a player number from " + player_count_range() + ".");
	}
	return format_label_template(this->connection.pause_player_title, { { L"{player}", std::to_wstring(number) } });
}

std::wstring MenuText::device_label(int slot) const
{
	if (input_slots::is_pad(slot))
	{
		return format_label_template(this->labels.pad, { { L"{pad}", std::to_wstring(slot + 1) } });
	}
	if (input_slots::is_keyboard_and_mouse(slot))
	{
		return format_label_template(this->labels.keyboard_mouse, {});
	}
	if (slot == -1)
	{
		return format_label_template(this->labels.waiting, {});
	}
	throw std::invalid_argument("Menu device label requires a slot from -1 to 4.");
}

std::wstring MenuResultsText::solo_coverage_line(const std::wstring& percentage) const
{
	return format_label_template(this->solo_coverage, { { L"{percentage}", percentage } });
}

std::wstring MenuResultsText::team_a_percentage_line(const std::wstring& percentage) const
{
	return format_label_template(this->team_a_percentage, { { L"{percentage}", percentage } });
}

std::wstring MenuResultsText::team_b_percentage_line(const std::wstring& percentage) const
{
	return format_label_template(this->team_b_percentage, { { L"{percentage}", percentage } });
}

std::wstring MenuRecordText::new_best_line(const std::wstring& percentage) const
{
	return format_label_template(this->new_best, { { L"{percentage}", percentage } });
}

std::wstring MenuRecordText::stage_best_line(const std::wstring& percentage) const
{
	return format_label_template(this->stage_best, { { L"{percentage}", percentage } });
}

std::wstring MenuRecordText::played_line(int count) const
{
	return format_label_template(this->played, { { L"{count}", std::to_wstring(count) } });
}

std::wstring MenuRecordText::best_line(bool solo, const std::wstring& percentage, int count) const
{
	return format_label_template(solo ? this->best_coverage : this->best_win,
		{ { L"{percentage}", percentage }, { L"{played}", this->played_line(count) } });
}

const std::wstring& MenuResultsText::award_line(MatchAward award) const
{
	switch (award)
	{
	case MatchAward::paint_laid:
		return this->award_paint_laid;
	case MatchAward::recaptured:
		return this->award_recaptured;
	case MatchAward::airtime:
		return this->award_airtime;
	case MatchAward::splats:
		return this->award_splats;
	}
	throw std::invalid_argument("Unknown results award");
}

std::wstring MenuResultsText::score_line(int team_a_wins, int team_b_wins, int target) const
{
	if (target < 1 || target > 3 || team_a_wins < 0 || team_b_wins < 0 ||
		team_a_wins > target || team_b_wins > target ||
		(team_a_wins == target && team_b_wins == target))
	{
		throw std::invalid_argument("Session score requires a target from 1 to 3, wins from 0 to the target, "
			"and at most one team at the target.");
	}
	return format_label_template(this->series_score,
		{ { L"{team_a_wins}", std::to_wstring(team_a_wins) },
		{ L"{team_b_wins}", std::to_wstring(team_b_wins) },
		{ L"{target}", std::to_wstring(target) } });
}

std::wstring MenuResultsText::round_title(int round) const
{
	if (round <= 0)
	{
		throw std::invalid_argument("Results round heading requires a positive integer round.");
	}
	return format_label_template(this->round_heading, { { L"{round}", std::to_wstring(round) } });
}

std::wstring MenuText::setting_percentage(int value) const
{
	if (value < 0 || value > 100)
	{
		throw std::invalid_argument("Setting percentage requires an integer from 0 to 100.");
	}
	return format_label_template(this->values.percentage, { { L"{value}", std::to_wstring(value) } });
}

std::wstring MenuText::setting_duration(float seconds, bool use_default) const
{
	if (!std::isfinite(seconds) || seconds <= 0.0f)
	{
		throw std::invalid_argument("Setting duration requires positive finite seconds.");
	}
	std::wostringstream number;
	number << seconds / 60.0f;
	const std::wstring minutes = format_label_template(this->values.duration_minutes,
		{ { L"{value}", number.str() } });
	return use_default ? format_label_template(this->values.duration_default,
		{ { L"{value}", minutes } }) : minutes;
}

std::wstring MenuText::quick_body_text(float duration_seconds) const
{
	return format_label_template(this->quick_body,
		{ { L"{duration}", this->setting_duration(duration_seconds, false) } }, true);
}

std::wstring MenuText::setting_shared(bool value) const
{
	return format_label_template(this->values.shared, { { L"{value}", value ? this->values.on : this->values.off } });
}

std::wstring MenuText::setting_resolution(int width, int height) const
{
	if (width <= 0 || height <= 0)
	{
		throw std::invalid_argument("Setting resolution requires positive integer width and height.");
	}
	return format_label_template(this->values.resolution,
		{ { L"{width}", std::to_wstring(width) }, { L"{height}", std::to_wstring(height) } });
}

const std::wstring& MenuText::series_stage_value(SeriesStageRule rule) const
{
	switch (rule)
	{
	case SeriesStageRule::same: return this->values.series_stage_same;
	case SeriesStageRule::rotate: return this->values.series_stage_rotate;
	case SeriesStageRule::losers_pick: return this->values.series_stage_losers_pick;
	}
	throw std::invalid_argument("Unknown series stage rule");
}

const std::wstring& MenuText::variant_value(MatchVariant variant) const
{
	switch (variant)
	{
	case MatchVariant::standard: return this->values.variant_standard;
	case MatchVariant::endless_paint: return this->values.variant_endless_paint;
	}
	throw std::invalid_argument("Unknown match variant");
}

std::wstring MenuText::stage_best_of_mode(int best_of) const
{
	// A single match has its own words (stage.single_match_mode).
	if (!valid_best_of(best_of) || best_of == 1)
	{
		throw std::invalid_argument("Stage best-of mode requires a series length.");
	}
	return format_label_template(this->stage.best_of_mode, { { L"{best_of}", std::to_wstring(best_of) } });
}

std::wstring MenuText::stage_roster(int players) const
{
	if (!valid_player_count(players))
	{
		throw std::invalid_argument("Stage roster requires a player count from " + player_count_range() + ".");
	}
	return format_label_template(players == 1 ? this->stage.solo_roster : this->stage.versus_roster,
		{ { L"{players}", std::to_wstring(players) } });
}

std::wstring MenuText::stage_navigation(size_t index, size_t total) const
{
	if (total == 0 || index == 0 || index > total)
	{
		throw std::invalid_argument("Stage numbered navigation requires 1 <= index <= total and a positive total.");
	}
	return format_label_template(this->stage.numbered_navigation,
		{ { L"{index}", std::to_wstring(index) }, { L"{total}", std::to_wstring(total) } });
}

std::wstring MenuText::stage_random_hint(size_t count) const
{
	if (count == 0)
	{
		throw std::invalid_argument("Stage Random hint requires a positive eligible stage count.");
	}
	return format_label_template(this->stage.random_hint, { { L"{count}", std::to_wstring(count) } }, true);
}

const std::wstring* MenuText::stage_name(std::string_view id) const
{
	const auto found = this->stage_names.find(id);
	return found == this->stage_names.end() ? nullptr : &found->second;
}

std::wstring MenuText::stage_title(std::string_view id, const std::string& authored,
	const std::string& where) const
{
	if (const std::wstring* name = this->stage_name(id)) { return *name; }
	return drawable_text::widen_drawable(authored, where);
}

std::wstring MenuText::roster_label(int roster_index, int slot) const
{
	return format_label_template(this->labels.roster_row,
		{ { L"{player}", PlayerBadge::label(roster_index) }, { L"{device}", this->device_label(slot) } });
}

std::wstring MenuText::bot_label(BotDifficulty difficulty) const
{
	const std::wstring* words = nullptr;
	switch (difficulty)
	{
	case BotDifficulty::easy: words = &this->labels.bot_easy; break;
	case BotDifficulty::normal: words = &this->labels.bot_normal; break;
	case BotDifficulty::hard: words = &this->labels.bot_hard; break;
	default: throw std::invalid_argument("Bot label requires Easy, Normal or Hard difficulty.");
	}
	return format_label_template(this->labels.bot,
		{ { L"{difficulty}", format_label_template(*words, {}) } });
}

std::wstring MenuText::bot_roster_label(int roster_index, BotDifficulty difficulty) const
{
	return format_label_template(this->labels.roster_row,
		{ { L"{player}", PlayerBadge::label(roster_index) }, { L"{device}", this->bot_label(difficulty) } });
}

std::wstring MenuText::handicap_label(int level) const
{
	const std::wstring* words = nullptr;
	switch (level)
	{
	case 0: words = &this->labels.handicap_none; break;
	case 1: words = &this->labels.handicap_plus_one; break;
	case 2: words = &this->labels.handicap_plus_two; break;
	default: throw std::invalid_argument("Handicap label requires none, +1 or +2.");
	}
	static_assert(handicaps::count == 3);
	return format_label_template(*words, {});
}

std::wstring MenuText::worn_profile_label(const std::wstring& label, std::string_view name) const
{
	if (name.empty()) { return label; }
	return format_label_template(this->labels.worn_profile,
		{ { L"{device}", label }, { L"{name}", std::wstring(name.begin(), name.end()) } });
}

std::wstring MenuText::stick_connection(int pad_slot, bool connected) const
{
	if (!input_slots::is_pad(pad_slot))
	{
		throw std::invalid_argument("Stick readout requires a pad slot from 0 to 3.");
	}
	return format_label_template(connected ? this->stick_readouts.connected : this->stick_readouts.disconnected,
		{ { L"{device}", this->device_label(pad_slot) } }, false);
}

std::wstring MenuText::stick_raw_movement(int value) const
{
	return format_label_template(this->stick_readouts.raw_movement, { { L"{value}", stick_percent_value(value) } }, false);
}

std::wstring MenuText::stick_movement_response(int value) const
{
	return format_label_template(this->stick_readouts.movement_response, { { L"{value}", stick_percent_value(value) } }, false);
}

std::wstring MenuText::stick_aim_inactive(int raw_x, int raw_y) const
{
	return format_label_template(this->stick_readouts.aim_inactive,
		{ { L"{raw_x}", stick_percent_value(raw_x) }, { L"{raw_y}", stick_percent_value(raw_y) } }, true);
}

std::wstring MenuText::stick_aim_active(int raw_x, int raw_y, int aim_x, int aim_y) const
{
	return format_label_template(this->stick_readouts.aim_active,
		{ { L"{raw_x}", stick_percent_value(raw_x) }, { L"{raw_y}", stick_percent_value(raw_y) },
		{ L"{aim_x}", stick_percent_value(aim_x) }, { L"{aim_y}", stick_percent_value(aim_y) } }, true);
}
