#include "game/pch.h"

// Presentation validation for Stage Select. The phase functions in
// presentation_validation.cpp call these in diagnostic order; the count-aware
// checks run later, from validate_stage_counts (presentation_validation_catalog.cpp).
#include "game/config/presentation/presentation_validation.h"
#include "game/config/drawable_text.h"
#include "game/config/presentation/menu_geometry.h"
#include "game/match/match_rules.h"

#include <cmath>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace labrador;
using namespace presentation_read;
using menu_consts::design_resolution;

// Phase 2: the Random name, the briefing's status and summary rows and the
// stage records. Leaves the briefing panel and its rows in the geometry.
void Presentation::Validation::validate_stage_select_briefing(StageGeometry& geometry) const
{
	const MainMenuPresentation& main = this->presentation.main_menu_;
	const MenuValueText& values = this->presentation.menu_text_.values;
	const std::string random_name_key = "menu_text.values.random";
	const Vector2F random_name_size = fixed_menu_size(random_name_key, values.random, this->presentation.menu_.item_font);
	const StageSelectPresentation& stage = main.stage_select;
	const Vector2F name_shadow = this->presentation.menu_.item_shadow_offset;
	const float name_bottom = stage.preview_position.y - this->presentation.menu_.rule_height;
	if (!std::isfinite(name_shadow.x) || !std::isfinite(name_shadow.y) ||
		!std::isfinite(stage.preview_size.x) || stage.preview_size.x <= 0.0f ||
		!std::isfinite(name_bottom) || name_bottom <= 0.0f)
	{
		throw std::runtime_error(this->presentation.source_path_ + ": " + random_name_key +
			" must have a finite shadow, positive preview width and positive name area.");
	}
	const RectangleF random_name_union = RectangleF::union_of(RectangleF(Vector2F::zero, random_name_size),
		RectangleF(name_shadow, random_name_size));
	if (!finite_rectangle(random_name_union))
	{
		throw std::runtime_error(this->presentation.source_path_ + ": " + random_name_key +
			" must have finite positive stage-name bounds including its shadow.");
	}
	// Match the stage page's width-only fit, including signed shadow offsets.
	const float random_name_scale = std::min(1.0f, stage.preview_size.x / random_name_union.width);
	const Vector2F fitted_name_size = random_name_size * random_name_scale;
	const RectangleF fitted_random_name = RectangleF::union_of(RectangleF(stage.name_position, fitted_name_size),
		RectangleF(stage.name_position + name_shadow * random_name_scale, fitted_name_size));
	if (!std::isfinite(random_name_scale) || random_name_scale <= 0.0f || !finite_rectangle(fitted_random_name) ||
		!RectangleF(0.0f, 0.0f, design_resolution.x, name_bottom).contains(fitted_random_name))
	{
		throw std::runtime_error(this->presentation.source_path_ + ": " + random_name_key +
			" must fit its stage-name design area above the preview edge including its scaled shadow.");
	}
	const RectangleF stage_briefing(stage.briefing.position, stage.briefing.size);
	const Vector2F stage_info = stage.briefing.position + stage.briefing_padding;
	const Vector2F stage_status_position = stage_info + stage.briefing.spacing * 6.0f;
	const float stage_hint_top = (stage_info + stage.briefing.spacing * 7.0f).y;
	const auto check_stage_status = [&](const char* role, const std::wstring& text) -> RectangleF
	{
		const std::string key = std::string("menu_text.stage.") + role;
		const Vector2F size = fixed_menu_size(key, text, this->presentation.menu_.detail_font);
		const Vector2F shadow = this->presentation.menu_.detail_shadow_offset;
		const RectangleF bounds = RectangleF::union_of(RectangleF(stage_status_position, size),
			RectangleF(stage_status_position + shadow, size));
		// Status text keeps its unscaled font. Padding locates its origin;
		// unlike the following hint, it has no inset-width fitting rule.
		if (!finite_rectangle(stage_briefing) ||
			!std::isfinite(stage_hint_top) || !std::isfinite(shadow.x) || !std::isfinite(shadow.y) ||
			!finite_rectangle(bounds) || !stage_briefing.contains(bounds) ||
			!menu_geometry::design_area().contains(bounds) || bounds.bottom() > stage_hint_top)
		{
			throw std::runtime_error(this->presentation.source_path_ + ": " + key +
				" must fit unscaled inside the briefing panel and design area before the authored hint row origin, including its shadow.");
		}
		return bounds;
	};
	// The page grows its briefing card around every row it draws; the
	// expanded card is checked after the summaries' (validate_generated_values).
	std::vector<std::pair<const char*, RectangleF>> briefing_rows;
	briefing_rows.emplace_back("browse_status", check_stage_status("browse_status", this->presentation.menu_text_.stage.browse_status));
	briefing_rows.emplace_back("locked_status", check_stage_status("locked_status", this->presentation.menu_text_.stage.locked_status));
	briefing_rows.emplace_back("briefing_label", check_stage_briefing(stage_briefing, stage_info, "briefing_label", this->presentation.menu_text_.stage.briefing_label, this->presentation.menu_.brand_font, 0.0f, 1.0f));
	briefing_rows.emplace_back("goal", check_stage_briefing(stage_briefing, stage_info, "goal", this->presentation.menu_text_.stage.goal, this->presentation.menu_.brand_font, 3.0f, 4.0f));
	briefing_rows.emplace_back("solo_objective", check_stage_briefing(stage_briefing, stage_info, "solo_objective", this->presentation.menu_text_.stage.solo_objective, this->presentation.menu_.brand_font, 4.0f, 6.0f));
	briefing_rows.emplace_back("versus_objective", check_stage_briefing(stage_briefing, stage_info, "versus_objective", this->presentation.menu_text_.stage.versus_objective, this->presentation.menu_.brand_font, 4.0f, 6.0f));
	briefing_rows.emplace_back("solo_mode", check_stage_briefing(stage_briefing, stage_info, "solo_mode", this->presentation.menu_text_.stage.solo_mode, this->presentation.menu_.detail_font, 1.0f, 2.0f));
	briefing_rows.emplace_back("single_match_mode", check_stage_briefing(stage_briefing, stage_info, "single_match_mode", this->presentation.menu_text_.stage.single_match_mode, this->presentation.menu_.detail_font, 1.0f, 2.0f));
	// Stage records share the navigation row, right-aligned to the preview,
	// and the page shrinks a line to the room beside the arena counter. Every
	// copy variant (best solo/versus and played-only) must draw in its font and
	// stay below the preview edge and above the footer, including signed shadows.
	// Paper containment runs in Phase 8 (validate_stage_summaries) to preserve
	// existing diagnostic ordering.
	const RectangleF record_preview(stage.preview_position, stage.preview_size);
	const float preview_bottom = record_preview.bottom() + this->presentation.menu_.rule_height;
	const Vector2F record_shadow = this->presentation.menu_.detail_shadow_offset;
	drawable_text::check_font_can_draw(&render, stage.record_font, L"0123456789.%",
		this->presentation.source_path_ + ": main_menu.stage_select.record_font");
	const std::array<std::wstring, 3> record_lines{
		this->presentation.menu_text_.records.best_line(false, L"100.0%", 99),
		this->presentation.menu_text_.records.best_line(true, L"100.0%", 99),
		this->presentation.menu_text_.records.played_line(99)
	};
	for (const std::wstring& line : record_lines)
	{
		const Vector2F size = fixed_menu_size("menu_text.records", line, stage.record_font);
		const RectangleF record_bounds = RectangleF::union_of(
			RectangleF(Vector2F(0.0f, stage.record_y), size),
			RectangleF(Vector2F(record_shadow.x, stage.record_y + record_shadow.y), size));
		if (!std::isfinite(record_shadow.x) || !std::isfinite(record_shadow.y) ||
			!std::isfinite(this->presentation.menu_.footer_y) || !finite_rectangle(record_bounds) ||
			record_bounds.top() < preview_bottom ||
			record_bounds.bottom() > this->presentation.menu_.footer_y)
		{
			throw std::runtime_error(this->presentation.source_path_ +
				": main_menu.stage_select.record_y and record_font must place menu_text.records "
				"below the preview edge and above the footer, including its shadow.");
		}
	}
	// The Random mark is drawn unscaled and centred on the preview with the
	// title shadow, so it must draw in its font and its shadow union must fit
	// the preview; the page repeats the containment check when it shows it.
	const std::string mark_key = "menu_text.stage.random_mark";
	const Vector2F mark_size = fixed_menu_size(mark_key, this->presentation.menu_text_.stage.random_mark,
		main.announcement_font);
	const RectangleF mark = RectangleF::union_of(RectangleF(Vector2F::zero, mark_size),
		RectangleF(this->presentation.menu_.title_shadow_offset, mark_size));
	if (!std::isfinite(mark.width) || !std::isfinite(mark.height) ||
		!(mark.width <= stage.preview_size.x) || !(mark.height <= stage.preview_size.y))
	{
		throw std::runtime_error(this->presentation.source_path_ + ": " + mark_key +
			" must fit unscaled inside main_menu.stage_select.preview_size, including its title shadow.");
	}
	geometry.stage_briefing = stage_briefing;
	geometry.stage_info = stage_info;
	geometry.briefing_rows = std::move(briefing_rows);
}

// Phase 2: the Random counter and the hint rows, which join the briefing rows.
void Presentation::Validation::validate_stage_select_navigation(StageGeometry& geometry) const
{
	const MainMenuPresentation& main = this->presentation.main_menu_;
	const StageSelectPresentation& stage = main.stage_select;
	const RectangleF& stage_briefing = geometry.stage_briefing;
	std::vector<std::pair<const char*, RectangleF>>& briefing_rows = geometry.briefing_rows;
	const std::string navigation_key = "menu_text.stage.random_navigation";
	const Vector2F navigation_size = fixed_menu_size(navigation_key, this->presentation.menu_text_.stage.random_navigation,
		this->presentation.menu_.detail_font);
	const Vector2F stage_detail_shadow = this->presentation.menu_.detail_shadow_offset;
	const RectangleF navigation_bounds = RectangleF::union_of(RectangleF(stage.navigation_position, navigation_size),
		RectangleF(stage.navigation_position + stage_detail_shadow, navigation_size));
	RectangleF preview_edge(stage.preview_position, stage.preview_size);
	preview_edge.inflate(this->presentation.menu_.rule_height);
	if (!std::isfinite(stage_detail_shadow.x) || !std::isfinite(stage_detail_shadow.y) ||
		!std::isfinite(this->presentation.menu_.footer_y) || !finite_rectangle(navigation_bounds) ||
		!finite_rectangle(preview_edge) || !finite_rectangle(stage_briefing) ||
		!menu_geometry::design_area().contains(navigation_bounds) ||
		navigation_bounds.bottom() > this->presentation.menu_.footer_y ||
		overlaps(navigation_bounds, preview_edge) ||
		overlaps(navigation_bounds, stage_briefing))
	{
		throw std::runtime_error(this->presentation.source_path_ + ": " + navigation_key +
			" must fit unscaled inside the design area before the footer without overlapping the preview edge or briefing panel, including its shadow.");
	}
	const auto check_stage_hint = [&](const char* role, const std::wstring& text) -> RectangleF
	{
		return check_stage_hint_fit(this->presentation, this->render, stage_briefing,
			std::string("menu_text.stage.") + role, text);
	};
	briefing_rows.emplace_back("locked_hint", check_stage_hint("locked_hint", this->presentation.menu_text_.stage.locked_hint));
	briefing_rows.emplace_back("browse_hint", check_stage_hint("browse_hint", this->presentation.menu_text_.stage.browse_hint));
	briefing_rows.emplace_back("user_hint", check_stage_hint("user_hint", this->presentation.menu_text_.stage.user_hint));
	geometry.random_navigation = navigation_bounds;
	geometry.preview_edge = preview_edge;
}

// Phase 5: Stage Select's heading and the loser's-pick headings.
void Presentation::Validation::validate_stage_heading() const
{
	const MainMenuPresentation& main = this->presentation.main_menu_;
	const RectangleF stage_inside = menu_geometry::paper_interior(
		menu_geometry::footer_paper(main.stage_box_size, this->presentation.menu_.footer_y),
		menu_geometry::setup_art(main));
	const std::wstring& stage_heading_words = this->presentation.menu_text_.heading(MenuHeading::arena);
	// Loser's pick (ROAD#20) puts the picking team's heading in its place.
	const auto check_stage_heading = [&](const std::string& key, const std::wstring& words)
	{
		drawable_text::check_font_can_draw(&render, this->presentation.menu_.heading_font, words, this->presentation.source_path_ + ": " + key);
		const Vector2F stage_heading_size = render.measure_text(render.resolve_sprite_font(this->presentation.menu_.heading_font),
			words);
		const RectangleF stage_heading = RectangleF::union_of(
			RectangleF(this->presentation.menu_.layout.position, stage_heading_size),
			RectangleF(this->presentation.menu_.layout.position + this->presentation.menu_.heading_shadow_offset, stage_heading_size));
		if (!finite_rectangle(stage_heading) || !stage_inside.contains(stage_heading))
		{
			throw std::runtime_error(this->presentation.source_path_ + ": " + key +
				" must fit main_menu.stage_box_size including its retained shadow bounds.");
		}
	};
	check_stage_heading("menu_text.headings.arena", stage_heading_words);
	check_stage_heading("menu_text.stage.team_a_picks", this->presentation.menu_text_.stage.team_a_picks);
	check_stage_heading("menu_text.stage.team_b_picks", this->presentation.menu_text_.stage.team_b_picks);
}

// Phase 8: the briefing summaries, the card every row grows and the Random
// counter on the Stage paper.
void Presentation::Validation::validate_stage_summaries(const StageGeometry& stage_geometry) const
{
	const MainMenuPresentation& main = this->presentation.main_menu_;
	const auto& stage_briefing = stage_geometry.stage_briefing;
	const auto& stage_info = stage_geometry.stage_info;
	// The page draws one card around every row it shows at once, so the rows
	// are also checked together, each alternative included, for the preview.
	RectangleF shown_together = stage_geometry.briefing_rows.front().second;
	for (const int best_of : best_of_choices)
	{
		if (best_of == 1) { continue; }
		shown_together = RectangleF::union_of(shown_together, check_stage_summary(stage_briefing, stage_info, "best_of_mode", this->presentation.menu_text_.stage_best_of_mode(best_of), this->presentation.menu_.detail_font, 1.0f, 2.0f));
	}
	for (int players = 1; players <= max_players; ++players)
	{
		shown_together = RectangleF::union_of(shown_together, check_stage_summary(stage_briefing, stage_info, players == 1 ? "solo_roster" : "versus_roster", this->presentation.menu_text_.stage_roster(players),
			this->presentation.menu_.brand_font, 2.0f, 3.0f));
	}
	// The summaries' rules for the other rows. The numbered counter's paper
	// rule holds for the static Random one; Random hides the stage record, so
	// it needs no record room.
	const RectangleF stage_inside = menu_geometry::paper_interior(
		menu_geometry::footer_paper(main.stage_box_size, this->presentation.menu_.footer_y),
		menu_geometry::setup_art(main));
	// menu_text (stage_navigation_checks.cpp) explicitly allows values.random
	// up to the [0, design_resolution.x] x [0, preview_top] design-area edges;
	// MainMenuStageSelect::check_paper_geometry checks page-paper containment.
	if (!finite_rectangle(stage_inside) || !finite_rectangle(stage_geometry.preview_edge) ||
		!stage_inside.contains(stage_geometry.preview_edge))
	{
		throw std::runtime_error(this->presentation.source_path_ +
			": main_menu.stage_select preview edge must fit inside the Stage paper.");
	}
	if (!finite_rectangle(stage_inside) || !stage_inside.contains(stage_geometry.random_navigation))
	{
		throw std::runtime_error(this->presentation.source_path_ +
			": menu_text.stage.random_navigation must fit unscaled inside the Stage paper, including its shadow.");
	}
	for (const auto& [role, bounds] : stage_geometry.briefing_rows)
	{
		check_briefing_card(stage_briefing, std::string("menu_text.stage.") + role, bounds);
		shown_together = RectangleF::union_of(shown_together, bounds);
	}
	// Each row fits the Stage paper alone, so only the preview can refuse the
	// whole card: a row widening it and another deepening it can together
	// reach a preview sitting diagonally from the briefing.
	check_briefing_card(stage_briefing, "menu_text.stage briefing rows shown together", shown_together);
	const StageSelectPresentation& stage = main.stage_select;
	const Vector2F record_shadow = this->presentation.menu_.detail_shadow_offset;
	const std::array<std::wstring, 3> record_lines{
		this->presentation.menu_text_.records.best_line(false, L"100.0%", 99),
		this->presentation.menu_text_.records.best_line(true, L"100.0%", 99),
		this->presentation.menu_text_.records.played_line(99)
	};
	for (const std::wstring& line : record_lines)
	{
		const Vector2F size = fixed_menu_size("menu_text.records", line, stage.record_font);
		const RectangleF record_bounds = RectangleF::union_of(
			RectangleF(Vector2F(0.0f, stage.record_y), size),
			RectangleF(Vector2F(record_shadow.x, stage.record_y + record_shadow.y), size));
		if (!finite_rectangle(stage_inside) || !finite_rectangle(record_bounds) ||
			record_bounds.top() < stage_inside.top() ||
			record_bounds.bottom() > stage_inside.bottom())
		{
			throw std::runtime_error(this->presentation.source_path_ +
				": main_menu.stage_select.record_y and record_font must place menu_text.records "
				"inside the Stage paper below the preview edge, including its shadow.");
		}
	}
	// Only glyph coverage is independent of the stage catalog. Count-aware
	// geometry is checked after the actual total and eligibility are known.
	std::ignore = fixed_menu_size("menu_text.stage.numbered_navigation",
		this->presentation.menu_text_.stage_navigation(1, 1) + L"0123456789", this->presentation.menu_.detail_font);
	std::ignore = fixed_menu_size("menu_text.stage.random_hint",
		this->presentation.menu_text_.stage_random_hint(1) + L"0123456789", this->presentation.menu_.brand_font);
}

labrador::RectangleF Presentation::Validation::stage_briefing_rows_bounds(
	const Presentation& presentation, const labrador::RenderResources& render,
	const labrador::RectangleF& stage_briefing)
{
	const StageSelectPresentation& stage = presentation.main_menu_.stage_select;
	const Vector2F stage_info = stage.briefing.position + stage.briefing_padding;
	const Vector2F status_pos = stage_info + stage.briefing.spacing * 6.0f;
	const Vector2F detail_shadow = presentation.menu_.detail_shadow_offset;
	bool has_bounds = false;
	RectangleF combined;
	const auto include = [&](const RectangleF& bounds)
	{
		combined = has_bounds ? RectangleF::union_of(combined, bounds) : bounds;
		has_bounds = true;
	};
	const auto measure_with_shadow = [&](const Vector2F& pos, const std::wstring& text,
		const std::string& font)
	{
		const Vector2F size = render.measure_text(render.resolve_sprite_font(font), text);
		include(RectangleF::union_of(RectangleF(pos, size), RectangleF(pos + detail_shadow, size)));
	};
	const auto measure_line = [&](float line, const std::wstring& text, const std::string& font)
	{
		measure_with_shadow(stage_info + stage.briefing.spacing * line, text, font);
	};
	const MenuStageText& copy = presentation.menu_text_.stage;
	measure_with_shadow(status_pos, copy.browse_status, presentation.menu_.detail_font);
	measure_with_shadow(status_pos, copy.locked_status, presentation.menu_.detail_font);
	measure_line(0.0f, copy.briefing_label, presentation.menu_.brand_font);
	measure_line(3.0f, copy.goal, presentation.menu_.brand_font);
	measure_line(4.0f, copy.solo_objective, presentation.menu_.brand_font);
	measure_line(4.0f, copy.versus_objective, presentation.menu_.brand_font);
	measure_line(1.0f, copy.solo_mode, presentation.menu_.detail_font);
	measure_line(1.0f, copy.single_match_mode, presentation.menu_.detail_font);
	for (const int best_of : best_of_choices)
	{
		if (best_of == 1) { continue; }
		measure_line(1.0f, presentation.menu_text_.stage_best_of_mode(best_of), presentation.menu_.detail_font);
	}
	for (int players = 1; players <= max_players; ++players)
	{
		measure_line(2.0f, presentation.menu_text_.stage_roster(players), presentation.menu_.brand_font);
	}
	include(check_stage_hint_fit(presentation, render, stage_briefing, "menu_text.stage.locked_hint", copy.locked_hint));
	include(check_stage_hint_fit(presentation, render, stage_briefing, "menu_text.stage.browse_hint", copy.browse_hint));
	include(check_stage_hint_fit(presentation, render, stage_briefing, "menu_text.stage.user_hint", copy.user_hint));
	return combined;
}
