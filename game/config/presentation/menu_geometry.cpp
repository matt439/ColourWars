#include "game/pch.h"
#include "game/config/presentation/menu_geometry.h"

#include <algorithm>

using namespace labrador;
using menu_consts::design_resolution;

RectangleF menu_geometry::design_area()
{
	return RectangleF(Vector2F::zero, design_resolution);
}

float menu_geometry::fit_scale(float size, float available)
{
	return size > 0.0f && available > 0.0f && size > available ? available / size : 1.0f;
}

float menu_geometry::fit_scale(const Vector2F& size, const Vector2F& available)
{
	return std::min(fit_scale(size.x, available.x), fit_scale(size.y, available.y));
}

float menu_geometry::centred(float size, float extent)
{
	return (extent - size) / 2.0f;
}

float menu_geometry::centred_x(float width)
{
	return centred(width, design_resolution.x);
}

RectangleF menu_geometry::footer_paper(const Vector2F& box, float footer_y)
{
	return RectangleF((Vector2F(design_resolution.x, footer_y) - box) / 2.0f, box);
}

RectangleF menu_geometry::screen_paper(const Vector2F& box)
{
	return RectangleF((design_resolution - box) / 2.0f, box);
}

MenuPaperArtPresentation menu_geometry::results_action_art(const ResultsMenuPresentation& look)
{
	MenuPaperArtPresentation action_art = look.art;
	// The two compact action cards sit in the Results paper's bottom band.
	action_art.focus_padding.y = std::min(action_art.focus_padding.y, 12.0f);
	return action_art;
}

RectangleF menu_geometry::results_action(const ResultsMenuPresentation& look,
	const Vector2F& text_size, bool save_action)
{
	const RectangleF paper = screen_paper(look.box_size);
	const float centre = paper.x + paper.width * (save_action ? 0.75f : 0.25f);
	return RectangleF(centre - text_size.x / 2.0f, look.proceed_y + results_action_art(look).focus_padding.y,
		text_size.x, text_size.y);
}

RectangleF menu_geometry::paper_interior(const RectangleF& paper, const MenuPaperArtPresentation& art)
{
	const float edge = art.keyline_width * 3.0f;
	return RectangleF(paper.position() + Vector2F(edge),
		paper.size() - Vector2F(edge * 2.0f + art.shadow_offset));
}

float menu_geometry::paper_text_right(const RectangleF& paper, const MenuPaperArtPresentation& art)
{
	return paper.right() - art.shadow_offset - art.focus_padding.x;
}

RectangleF menu_geometry::footer_band(const MenuStyle& style)
{
	return RectangleF(0.0f, style.footer_y,
		design_resolution.x, design_resolution.y - style.footer_y);
}

RectangleF menu_geometry::footer_rule(const MenuStyle& style)
{
	return RectangleF(style.brand_position.x, style.footer_y,
		design_resolution.x - style.brand_position.x * 2.0f, style.rule_height);
}

Vector2F menu_geometry::mode_heading_position(const MenuStyle& style, const MainMenuPresentation& main)
{
	const MenuPaperArtPresentation art = setup_art(main);
	const RectangleF inside = paper_interior(footer_paper(main.setup_box_size, style.footer_y), art);
	return { style.layout.position.x, inside.y + art.focus_padding.y };
}

MenuPaperArtPresentation menu_geometry::setup_art(const MainMenuPresentation& main)
{
	MenuPaperArtPresentation art = main.art;
	art.focus_padding = main.setup_focus_padding;
	art.shadow_offset = main.setup_shadow_offset;
	return art;
}

MenuPaperArtPresentation menu_geometry::display_art(const PauseMenuPresentation& pause,
	const MainMenuPresentation& main)
{
	MenuPaperArtPresentation art = pause.art;
	art.focus_padding = main.setup_focus_padding;
	art.shadow_offset = main.setup_shadow_offset;
	return art;
}

float menu_geometry::settings_action_width(const ControlsSettingsPresentation& look, float x)
{
	return look.controls_position.x - look.art.focus_padding.x * 2.0f - look.art.shadow_offset - x;
}

Vector2F menu_geometry::quick_match_body_area(const RectangleF& paper,
	const MainMenuPresentation& main)
{
	return { paper_text_right(paper, main.art) - main.quick_body_position.x,
		main.quick_start_position.y - main.art.focus_padding.y - main.quick_body_position.y };
}

RectangleF menu_geometry::results_fill_box(const ResultsMenuPresentation& look)
{
	return RectangleF(Vector2F(centred_x(look.fill_box_size.x),
		screen_paper(look.box_size).y + look.fill_box_y_offset), look.fill_box_size);
}
