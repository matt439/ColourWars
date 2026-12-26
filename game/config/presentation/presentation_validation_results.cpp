#include "game/pch.h"

// Presentation validation for the Results page. The phase functions in
// presentation_validation.cpp call these in diagnostic order.
#include "game/config/presentation/presentation_validation.h"
#include "game/config/drawable_text.h"
#include "game/config/presentation/menu_geometry.h"

#include <array>
#include <cmath>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>

using namespace labrador;
using namespace presentation_read;
using namespace presentation_validation;

// Phase 2: the Results panel and its record lines. Leaves the panel, the score
// bar's edges and the contribution heading in the geometry.
void Presentation::Validation::validate_results_records(StageGeometry& geometry) const
{
	const ResultsMenuPresentation& results = this->presentation.results_menu_;
	const RectangleF results_panel = menu_geometry::screen_paper(results.box_size);
	const RectangleF results_fill = menu_geometry::results_fill_box(results);
	const float results_fill_right = results_fill.right();
	const float results_fill_bottom = results_fill.bottom();
	const RectangleF contribution_heading(results.contribution_position, fixed_menu_size(
		"menu_text.results.contribution_heading", this->presentation.menu_text_.results.contribution_heading,
		results.contribution_font));
	const MenuRecordText& records = this->presentation.menu_text_.records;
	for (const std::wstring& line : { records.new_best_line(L"100.0%"), records.stage_best_line(L"100.0%") })
	{
		const Vector2F size = fixed_menu_size("menu_text.records", line, results.contribution_font);
		const RectangleF bounds(Vector2F(results_fill_right - size.x, results.record_y), size);
		if (!results_panel.contains(bounds) || bounds.y < results_fill_bottom ||
			bounds.bottom() > results.proceed_y || bounds.x <= contribution_heading.right())
		{
			throw std::runtime_error(this->presentation.source_path_ +
				": results_menu.record_y and menu_text.records must fit the panel below the score bar, "
				"above the prompt and to the right of the contribution heading.");
		}
	}
	if (!finite_rectangle(contribution_heading) || !results_panel.contains(contribution_heading) ||
		contribution_heading.y < results_fill_bottom || contribution_heading.bottom() > results.proceed_y)
	{
		throw std::runtime_error(this->presentation.source_path_ +
			": results_menu.contribution_position and menu_text.results.contribution_heading "
			"must fit the Results panel below the score bar and above the prompt.");
	}
	geometry.results_panel = results_panel;
	geometry.results_fill_right = results_fill_right;
	geometry.results_fill_bottom = results_fill_bottom;
	geometry.contribution_heading = contribution_heading;
}

// Phase 7: every contribution row and award line.
void Presentation::Validation::validate_results_contributions(const StageGeometry& stage_geometry) const
{
	const ResultsMenuPresentation& results = this->presentation.results_menu_;
	const auto& results_panel = stage_geometry.results_panel;
	const auto& results_fill_right = stage_geometry.results_fill_right;
	const auto& contribution_heading = stage_geometry.contribution_heading;
	const std::string results_key = "menu_text.labels.roster_row at Results";
	const Font& contribution_font = *render.font(render.resolve_sprite_font(results.contribution_font));
	std::ignore = label_size(results_key, L"0123456789.%", results.contribution_font);
	struct PercentageSuffix
	{
		std::wstring words;
		std::array<const Glyph*, 6> glyphs = {};
	};
	std::array<PercentageSuffix, 1001> percentages;
	for (size_t tenth = 0; tenth < percentages.size(); ++tenth)
	{
		PercentageSuffix& suffix = percentages[tenth];
		// These are the legal one-decimal outputs, not rounded float samples:
		// LevelEndInfo's formatter truncates std::to_wstring at one decimal.
		suffix.words = std::to_wstring(tenth / 10) + L"." + std::to_wstring(tenth % 10) + L"%";
		for (size_t character = 0; character < suffix.words.size(); ++character)
		{
			suffix.glyphs[character] = &contribution_font.drawn(static_cast<char32_t>(suffix.words[character]));
		}
	}
	LabelRows results_rows;
	for (int player = 0; player < max_players; ++player)
	{
		const Vector2F position = results.contribution_position + Vector2F(0.0f,
			results.contribution_spacing * static_cast<float>(player + 1));
		for (int slot = 0; slot < (player == 0 ? input_slots::count : label_choices); ++slot)
		{
			const std::string key = label_key(slot) + " at Results";
			RectangleF envelope;
			bool first = true;
			for (const std::wstring* team : { &this->presentation.menu_text_.results.contribution_team_a,
				&this->presentation.menu_text_.results.contribution_team_b })
			{
				const std::string team_key = key + " with menu_text.results." +
					(team == &this->presentation.menu_text_.results.contribution_team_a ? "contribution_team_a" : "contribution_team_b");
				const std::string where = this->presentation.source_path_ + ": " + team_key;
				const std::wstring prefix = label_words(player, slot) + *team;
				std::ignore = label_size(team_key, prefix, results.contribution_font);
				LabelPen prefix_pen;
				append_label_text(prefix_pen, contribution_font, prefix, where);
				for (const PercentageSuffix& suffix : percentages)
				{
					// Walk each fixed prefix once, then append each cached suffix in
					// Font's sequential FLOAT order. Regrouped sums would change
					// rounding for some finite bearings at an inclusive fit edge.
					LabelPen pen = prefix_pen;
					for (size_t character = 0; character < suffix.words.size(); ++character)
					{
						append_label_glyph(pen, *suffix.glyphs[character], suffix.words[character],
							contribution_font.line_spacing(), where);
					}
					// Results explicitly uses zero shadow. Include each actual badge
					// position: shorter lines can put its top above a taller line's.
					const RectangleF text(position, pen.extent);
					const RectangleF row = RectangleF::union_of(text, this->presentation.player_identity_.ui_badge_before(text));
					check_label_bounds(team_key, row, results_panel);
					envelope = first ? row : RectangleF::union_of(envelope, row);
					first = false;
				}
			}
			results_rows[static_cast<size_t>(player)][static_cast<size_t>(slot)] = envelope;
		}
	}
	check_roster_rows(results_rows, contribution_heading.bottom(), results.proceed_y,
		"Results with menu_text.results.contribution_team_a and menu_text.results.contribution_team_b");
	// An award sits at the right of a contribution row, right-aligned to the
	// score bar. The page leaves out one that would meet its own row's text,
	// so the rows above stay the only bound on how long a label may be.
	for (const auto& [award, key] : { std::pair{ MatchAward::paint_laid, "award_paint_laid" },
		std::pair{ MatchAward::recaptured, "award_recaptured" },
		std::pair{ MatchAward::airtime, "award_airtime" },
		std::pair{ MatchAward::splats, "award_splats" } })
	{
		const std::string award_key = std::string("menu_text.results.") + key;
		const Vector2F size = fixed_menu_size(award_key,
			this->presentation.menu_text_.results.award_line(award), results.contribution_font);
		for (int player = 0; player < max_players; ++player)
		{
			const RectangleF bounds(Vector2F(results_fill_right - size.x,
				results.contribution_position.y +
					results.contribution_spacing * static_cast<float>(player + 1)), size);
			if (!std::isfinite(bounds.x) || !std::isfinite(bounds.y) ||
				!results_panel.contains(bounds) || bounds.bottom() > results.proceed_y)
			{
				throw std::runtime_error(this->presentation.source_path_ + ": " + award_key +
					" must fit the Results panel at the end of every contribution row, above the prompt.");
			}
		}
	}
}

// Phase 9: Results' headings, Session lines and percentages.
void Presentation::Validation::validate_results_lines(const StageGeometry& stage_geometry) const
{
	const ResultsMenuPresentation& results = this->presentation.results_menu_;
	const auto& results_panel = stage_geometry.results_panel;
	// Competitive single matches have no series ledger. Reserve that authored
    // band for the new caption without changing historical winner ink bounds.
    const float score_basis_top = results.session_result_y;
    float score_basis_bottom=menu_geometry::results_fill_box(results).y;
	// Results uses zero-offset transparent text shadows. Center the actual
	// unscaled text bounds on the full-height paper, as its widgets do.
	const auto check_results_centered = [&](const char* role, const std::wstring& text,
		const std::string& font, float y)
	{
		const std::string key = std::string("menu_text.results.") + role;
		const Vector2F size = fixed_menu_size(key, text, font);
		const RectangleF bounds(menu_geometry::centred_x(size.x), y, size.x, size.y);
		if (!std::isfinite(bounds.x) || !std::isfinite(bounds.y) || !results_panel.contains(bounds))
		{
			throw std::runtime_error(this->presentation.source_path_ + ": " + key +
				" must fit unscaled inside the Results paper.");
		}
	};
	check_results_centered("single_match_heading",
		this->presentation.menu_text_.results.single_match_heading,
		this->presentation.menu_.heading_font, results.heading_y);
	check_results_centered("proceed", this->presentation.menu_text_.results.proceed,
		this->presentation.menu_.detail_font, results.proceed_y);
	const MenuResultsText& actions = this->presentation.menu_text_.results;
	for (const auto& field : { std::pair("continue_action", &actions.continue_action),
		std::pair("save_arena", &actions.save_arena), std::pair("arena_saved", &actions.arena_saved),
		std::pair("arena_save_failed", &actions.arena_save_failed) })
	{
		const std::string key = std::string("menu_text.results.") + field.first;
		const Vector2F size = fixed_menu_size(key, *field.second, this->presentation.menu_.detail_font);
		const bool save_action = field.second != &actions.continue_action;
		RectangleF bounds = menu_geometry::results_action(results, size, save_action);
		bounds.inflate(menu_geometry::results_action_art(results).focus_padding);
		const float arrow = menu_geometry::focus_arrow_left_keylines * results.art.keyline_width;
		bounds.x -= arrow;
		bounds.width += arrow;
		const RectangleF column(
			save_action ? results_panel.center().x : results_panel.x + results.art.shadow_offset,
			results.proceed_y, results_panel.width / 2.0f - results.art.shadow_offset,
			results_panel.bottom() - results.art.shadow_offset - results.proceed_y);
		if (!menu_geometry::fits(bounds, column))
		{
			throw std::runtime_error(this->presentation.source_path_ + ": " + key +
				" must fit its half of the Results action row with its focus card and arrow.");
		}
	}
	// menu_text explicitly requires per-role full-paper containment without
	// cross-row or cross-plate collision rejection; read_results_menu already
	// enforces origin y ordering.
	for (const auto& [role, text] : {
		std::pair("series_team_a_wins", &this->presentation.menu_text_.results.series_team_a_wins),
		std::pair("series_team_b_wins", &this->presentation.menu_text_.results.series_team_b_wins),
		std::pair("draw_no_win", &this->presentation.menu_text_.results.draw_no_win),
		std::pair("series_continues", &this->presentation.menu_text_.results.series_continues) })
	{
		check_results_centered(role, *text,
			this->presentation.menu_.detail_font, results.session_result_y);
	}
	// Measure every reachable ledger, including single-match Sessions.
	// Session completion prevents both teams reaching the target.
	try
	{
		for (int target = 1; target <= 3; ++target)
		{
			for (int team_a_wins = 0; team_a_wins <= target; ++team_a_wins)
			{
				for (int team_b_wins = 0; team_b_wins <= target; ++team_b_wins)
				{
					if (team_a_wins == target && team_b_wins == target) { continue; }
					check_results_centered("series_score",
						this->presentation.menu_text_.results.score_line(team_a_wins, team_b_wins, target),
						this->presentation.menu_.detail_font, results.session_score_y);
				}
			}
		}
	}
	catch (const std::invalid_argument& error)
	{
		throw std::runtime_error(this->presentation.source_path_ + ": menu_text.results.series_score: " + error.what());
	}
	const std::string round_key = "menu_text.results.round_heading";
	std::wstring round_literals;
	try
	{
		round_literals = format_label_template(this->presentation.menu_text_.results.round_heading, { { L"{round}", L"" } });
	}
	catch (const std::invalid_argument& error)
	{
		throw std::runtime_error(this->presentation.source_path_ + ": " + round_key + ": " + error.what());
	}
	const std::string round_where = this->presentation.source_path_ + ": " + round_key;
	drawable_text::check_font_can_draw(&render, this->presentation.menu_.heading_font,
		round_literals + L"0123456789", round_where);
	const Font& round_font = *render.font(render.resolve_sprite_font(this->presentation.menu_.heading_font));
	const Vector2F round_size = round_heading_size(round_font, this->presentation.menu_text_.results.round_heading, round_where);
	const RectangleF round_bounds(menu_geometry::centred_x(round_size.x), results.heading_y, round_size.x, round_size.y);
	if (!std::isfinite(round_bounds.x) || !std::isfinite(round_bounds.y) || !results_panel.contains(round_bounds))
	{
		throw std::runtime_error(round_where + " must fit unscaled inside the Results paper for every positive int round.");
	}
	for (const auto& [role, text] : {
		std::pair("competitive_team_a_wins", &this->presentation.menu_text_.results.competitive_team_a_wins),
		std::pair("competitive_team_b_wins", &this->presentation.menu_text_.results.competitive_team_b_wins),
		std::pair("competitive_draw", &this->presentation.menu_text_.results.competitive_draw) })
	{
		check_results_centered(role, *text,
			this->presentation.menu_.item_font, results.winner_y);
	}
	// These are reference rendering outputs, not a restriction on the public
	// float arithmetic or percentage_text's spellings. Wrappers accept the
	// caller's already-rendered value without parsing or sanitizing it.
	for (const auto& field : { std::pair("solo_coverage", &this->presentation.menu_text_.results.solo_coverage),
		std::pair("team_a_percentage", &this->presentation.menu_text_.results.team_a_percentage),
		std::pair("team_b_percentage", &this->presentation.menu_text_.results.team_b_percentage) })
	{
		try
		{
			std::ignore = format_label_template(*field.second, { { L"{percentage}", L"" } });
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(this->presentation.source_path_ + ": menu_text.results." + field.first + ": " + error.what());
		}
	}
	const Vector2F results_fill_position = menu_geometry::results_fill_box(results).position();
	const Vector2F percentage_a_position = results_fill_position + results.team_fill_border;
	const Vector2F percentage_b_top_right = results_fill_position + Vector2F(results.fill_box_size.x, 0.0f) +
		Vector2F(-results.team_fill_border.x, results.team_fill_border.y);
	const auto check_results_percentage = [&](const char* role, const std::wstring& text, bool right_aligned)
	{
		const std::string key = std::string("menu_text.results.") + role;
		const Vector2F size = fixed_menu_size(key, text, this->presentation.menu_.detail_font);
		const Vector2F position = right_aligned ?
			Vector2F(percentage_b_top_right.x - size.x, percentage_b_top_right.y) : percentage_a_position;
		RectangleF plate(position, size);
		// MenuPaperArtwork draws its face and shade within the supplied bounds.
		// Match the widgets' single padding inflation and zero text shadow.
		plate.inflate(results.art.focus_padding);
        score_basis_bottom=std::min(score_basis_bottom,plate.y);
		if (!finite_rectangle(plate) || !results_panel.contains(plate))
		{
			throw std::runtime_error(this->presentation.source_path_ + ": " + key +
				" must fit unscaled inside the Results paper including its percentage plate padding.");
		}
	};
	for (int tenth = 0; tenth <= 1000; ++tenth)
	{
		const std::wstring percentage = std::to_wstring(tenth / 10) + L"." + std::to_wstring(tenth % 10) + L"%";
		check_results_centered("solo_coverage",
			this->presentation.menu_text_.results.solo_coverage_line(percentage),
			this->presentation.menu_.item_font, results.winner_y);
		const std::wstring team_a = this->presentation.menu_text_.results.team_a_percentage_line(percentage);
		const std::wstring team_b = this->presentation.menu_text_.results.team_b_percentage_line(percentage);
		check_results_percentage("team_a_percentage", team_a, false);
		check_results_percentage("team_b_percentage", team_b, true);
		// The monitor has its own font. Check the complete reference strings;
		// RevealArt keeps its existing runtime width/height fit and outline.
		std::ignore = fixed_menu_size("menu_text.results.team_a_percentage at monitor", team_a,
			this->presentation.opening_.percent_font);
		std::ignore = fixed_menu_size("menu_text.results.team_b_percentage at monitor", team_b,
			this->presentation.opening_.percent_font);
	}
	const RectangleF fill_box = menu_geometry::results_fill_box(results);
	const float mark_y = fill_box.y + (fill_box.height - results.team_mark_size.y) / 2.0f;
	const RectangleF team_a_mark_box(Vector2F(
		fill_box.x - results.team_mark_gap - results.team_mark_size.x, mark_y), results.team_mark_size);
	const RectangleF team_b_mark_box(Vector2F(
		fill_box.right() + results.team_mark_gap, mark_y), results.team_mark_size);
	const Vector2F mark_a_size = fixed_menu_size("results_menu.team_mark A", L"A", this->presentation.menu_.item_font);
	const Vector2F mark_b_size = fixed_menu_size("results_menu.team_mark B", L"B", this->presentation.menu_.item_font);
	const RectangleF mark_a_bounds(team_a_mark_box.center() - mark_a_size / 2.0f, mark_a_size);
	const RectangleF mark_b_bounds(team_b_mark_box.center() - mark_b_size / 2.0f, mark_b_size);
	if (!finite_rectangle(team_a_mark_box) || !finite_rectangle(team_b_mark_box) ||
		!results_panel.contains(team_a_mark_box) || !results_panel.contains(team_b_mark_box) ||
		!results_panel.contains(mark_a_bounds) || !results_panel.contains(mark_b_bounds))
	{
		throw std::runtime_error(this->presentation.source_path_ +
			": results_menu team A/B marks must fit inside the Results panel.");
	}
    for(const auto& field : {std::pair("share_basis", &this->presentation.menu_text_.results.share_basis),
        std::pair("empty_share_basis", &this->presentation.menu_text_.results.empty_share_basis)})
    {
        const std::string key=std::string("menu_text.results.")+field.first;
        const Vector2F size=fixed_menu_size(key,*field.second,results.contribution_font);
        const RectangleF bounds(menu_geometry::centred_x(size.x),results.score_basis_y,size.x,size.y);
        if(!finite_rectangle(bounds) || !results_panel.contains(bounds) || bounds.y<score_basis_top ||
            bounds.bottom()>std::min({score_basis_bottom,results.contribution_position.y,results.record_y}))
            throw std::runtime_error(this->presentation.source_path_+": "+key+
                " at results_menu.score_basis_y must fit unscaled in the reserved single-match ledger band above the score bar/percentage plates and contributions/records; caption="+
                std::to_string(bounds.y)+".."+std::to_string(bounds.bottom())+", permitted="+std::to_string(score_basis_top)+".."+
                std::to_string(std::min({score_basis_bottom,results.contribution_position.y,results.record_y})));
    }

}
