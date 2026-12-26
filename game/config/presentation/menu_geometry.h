#pragma once

// Menu page geometry as a pure function of the presentation records. The
// pages draw with it, and the presentation reader and validators check the
// same rectangles before any page exists, so a box, an interior or a fitted
// width has one formula. It owns the design size the menus are authored in.
//
// It includes only labrador and the menu records, so the reader and the
// validators in game/config/presentation/ use it without including states/.

#include "engine/math/rectanglef.h"
#include "engine/math/vector2f.h"
#include "game/config/presentation/presentation_menu.h"

#include <algorithm>
#include <cmath>

namespace menu_consts
{
	// Menu geometry stays in these design units; ui_camera() maps it to the window.
	inline const labrador::Vector2F design_resolution = { 1920.0f, 1080.0f };
}

// The value rows of the settings pages, named once for the pages that place
// them, the reader and the validators. Controls opens Sticks, Keyboard Keys,
// Pad Buttons and Profiles from rows 0-3; Apply and Back follow the value rows.
namespace settings_rows
{
	inline constexpr int options_resolution = 0;
	inline constexpr int options_fullscreen = 1;
	inline constexpr int options_vsync = 2;
	inline constexpr int options_team_palette = 3;
	inline constexpr int options_controls = 4;
	inline constexpr int options_graphics = 5;
	inline constexpr int options_restore_defaults = 6;
	inline constexpr int options_apply = 7;
	inline constexpr int options_back = 8;

	inline constexpr int controls_sticks = 0;
	inline constexpr int controls_keyboard = 1;
	inline constexpr int controls_pad_buttons = 2;
	inline constexpr int controls_profiles = 3;
	inline constexpr int controls_music = 4;
	inline constexpr int controls_sfx = 5;
	inline constexpr int controls_view_shake = 6;
	inline constexpr int controls_aim_marker = 7;
	inline constexpr int controls_reduce_effects = 8;
	inline constexpr int controls_apply = 9;
	inline constexpr int controls_back = 10;

	inline constexpr int graphics_crt = 0;
	inline constexpr int graphics_launch = 2;
	inline constexpr int graphics_apply = 4;
	inline constexpr int graphics_back = 5;

	inline constexpr int profiles_profile = 0;
	inline constexpr int profiles_name = 1;
	inline constexpr int profiles_boost = 2;
	inline constexpr int profiles_worn_by = 3;
	inline constexpr int profiles_new = 4;
	inline constexpr int profiles_delete = 5;
	inline constexpr int profiles_back = 6;

	inline constexpr int sticks_pad = 0;
	inline constexpr int sticks_movement = 1;
	inline constexpr int sticks_aim = 2;
	inline constexpr int sticks_rumble = 3;
	inline constexpr int sticks_view_shake = 4;
	inline constexpr int sticks_aim_marker = 5;
	inline constexpr int sticks_reduce_effects = 6;
	inline constexpr int sticks_toggle_fire = 7;
	inline constexpr int sticks_apply = 8;
	inline constexpr int sticks_back = 9;
}

namespace menu_geometry
{
	// The largest papers the reader accepts. Footer papers are at most this
	// wide; the setup pages' wider papers get 40 px a side, the scan page 20.
	inline constexpr float paper_max_width = 1760.0f;
	inline constexpr float setup_paper_max_width = 1840.0f;
	inline constexpr float scan_paper_max_width = 1880.0f;
	// Height a footer paper leaves free above menu_style.chrome.footer_y,
	// split evenly above and below it.
	inline constexpr float paper_footer_margin = 40.0f;
	// Overlay papers (Pause, End, Results) and the y values placed on them.
	inline constexpr float overlay_max_y = 900.0f;
	inline const labrador::Vector2F overlay_paper_max = { 1600.0f, 900.0f };

	// The whole design: backgrounds fill it and the UI camera frames it.
	labrador::RectangleF design_area();

	// The scale, never above 1, that fits size within available, per axis
	// or on both at once. A size or limit that is not positive does not
	// constrain its axis.
	float fit_scale(float size, float available);
	float fit_scale(const labrador::Vector2F& size, const labrador::Vector2F& available);

	// A rectangle whose edges are all finite and whose size is positive.
	inline bool finite_rectangle(const labrador::RectangleF& bounds)
	{
		return std::isfinite(bounds.x) && std::isfinite(bounds.y) &&
			std::isfinite(bounds.width) && std::isfinite(bounds.height) &&
			std::isfinite(bounds.right()) && std::isfinite(bounds.bottom()) &&
			bounds.width > 0.0f && bounds.height > 0.0f;
	}
	// A finite, non-empty rectangle that lies within container: what a page
	// checks its retained widgets against before it draws them on a paper.
	inline bool fits(const labrador::RectangleF& bounds, const labrador::RectangleF& container)
	{
		return finite_rectangle(bounds) && container.contains(bounds);
	}
	// Whether two finite, non-empty rectangles share area; touching edges do not overlap.
	inline bool overlaps(const labrador::RectangleF& first, const labrador::RectangleF& second)
	{
		return finite_rectangle(first) && finite_rectangle(second) &&
			first.x < second.right() && first.right() > second.x &&
			first.y < second.bottom() && first.bottom() > second.y;
	}

	// The x that centres a span of `size` in `extent`, and in the design width.
	float centred(float size, float extent);
	float centred_x(float width);

	// A paper centred above the footer (menu pages), or on the whole design
	// (Exit, Display and the match overlays).
	labrador::RectangleF footer_paper(const labrador::Vector2F& box, float footer_y);
	labrador::RectangleF screen_paper(const labrador::Vector2F& box);

	// The paper's face inside its keyline edge (three keylines) and shade.
	labrador::RectangleF paper_interior(const labrador::RectangleF& paper,
		const MenuPaperArtPresentation& art);
	// The rightmost x text may reach on a paper, clear of shade and focus card.
	float paper_text_right(const labrador::RectangleF& paper, const MenuPaperArtPresentation& art);

	// The chrome every page draws: the footer band below footer_y and its rule.
	labrador::RectangleF footer_band(const MenuStyle& style);
	labrador::RectangleF footer_rule(const MenuStyle& style);

	// The setup pages' paper: the main art with the setup focus card and shade.
	MenuPaperArtPresentation setup_art(const MainMenuPresentation& main);
	// Team status begins after the three choice icons. Weapon status follows
	// the description and aligns with the tool name for a short description.
	inline labrador::Vector2F team_status_position(const labrador::Vector2F& row, const MainMenuPresentation& main)
	{
		return row + labrador::Vector2F(main.team_select.spacing.x * 2.0f +
			main.team_select.size.x * 3.0f + main.setup_focus_padding.x, 0.0f);
	}
	inline labrador::Vector2F weapon_status_position(const labrador::RectangleF& description, float name_y)
	{
		return labrador::Vector2F(description.x, std::max(description.bottom(), name_y));
	}
	// Mode's seven actions use rows 1-7, leaving its heading at the paper top.
	// The shared row origin still controls the actions and the other setup pages.
	labrador::Vector2F mode_heading_position(const MenuStyle& style, const MainMenuPresentation& main);
	// Display confirmation draws the pause record with the setup card and shade.
	MenuPaperArtPresentation display_art(const PauseMenuPresentation& pause,
		const MainMenuPresentation& main);

	// Width an action label starting at x may use before the settings help column.
	float settings_action_width(const ControlsSettingsPresentation& look, float x);

	// The detached stepped focus arrow placed left of a focus card, in keylines.
	inline constexpr float focus_arrow_left_keylines = 7.0f;
	inline constexpr float focus_arrow_width_keylines = 5.0f;
	inline constexpr float focus_arrow_height_keylines = 6.0f;
	inline labrador::RectangleF focus_arrow_bounds(const labrador::RectangleF& card, float keyline_width)
	{
		return labrador::RectangleF(
			card.x - keyline_width * focus_arrow_left_keylines,
			card.center().y - keyline_width * (focus_arrow_height_keylines * 0.5f),
			keyline_width * focus_arrow_width_keylines,
			keyline_width * focus_arrow_height_keylines);
	}

	// Quick Match body text fitting area and minimum readable scale.
	inline constexpr float quick_match_min_scale = 0.85f;
	labrador::Vector2F quick_match_body_area(const labrador::RectangleF& paper,
		const MainMenuPresentation& main);

	// The Results score bar, centred on the design and offset from the paper top.
	labrador::RectangleF results_fill_box(const ResultsMenuPresentation& look);
	MenuPaperArtPresentation results_action_art(const ResultsMenuPresentation& look);
	labrador::RectangleF results_action(const ResultsMenuPresentation& look,
		const labrador::Vector2F& text_size, bool save_action);
}
