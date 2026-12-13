#include "game/pch.h"
#include "game/states/menu_panel.h"
#include "game/states/results_menu.h"
#include "game/carried/ui_text_drop_shadow.h"
#include "game/states/player_label.h"
#include "game/objects/crude_drawing.h"
#include <array>

using namespace labrador;

namespace
{
	// Vivid MS-Paint team-colour accents on the Results card: a dripping
	// winner header stripe, keylined colour swatch chips framing A/B, and
	// team-colour ribbons anchoring the percentage plates and winner line.
	class ResultsAccentArtwork final : public UiTexture
	{
	public:
		ResultsAccentArtwork(const RectangleF& card_box,
			const RectangleF& mark_a, const RectangleF& mark_b,
			const RectangleF& plate_a, const RectangleF& plate_b,
			const RectangleF& winner_bounds,
			const LevelEndInfo& end_info,
			const MenuStyle* style, const MenuPaperArtPresentation* art,
			RenderResources* resources) :
			UiTexture("results_accents", style->sprite_sheet, style->fill_frame, card_box, resources),
			card_box_(card_box), mark_a_(mark_a), mark_b_(mark_b),
			plate_a_(plate_a), plate_b_(plate_b), winner_bounds_(winner_bounds),
			end_info_(end_info), art_(art)
		{
		}

		void set_details_shown(bool shown) noexcept { this->details_shown_ = shown; }

		void draw(DrawList& list) const override
		{
			if (this->hidden()) { return; }
			const SpriteSheet* sheet = this->sprite_sheet();
			const SpriteSheet::frame_handle px = this->frame();
			const auto fill = [&](const RectangleF& rect, const Colour& colour)
			{
				if (!(rect.width > 0.0f && rect.height > 0.0f)) { return; }
				sheet->draw(list, px, rect, CrudeDrawing::premultiplied(colour));
			};
			const float pen = this->art_->keyline_width;
			const float shadow = this->art_->shadow_offset;
			const Colour ink = this->art_->ink;
			const Colour paper = this->art_->paper;
			const Colour col_a = this->end_info_.team_colours.team_a;
			const Colour col_b = this->end_info_.team_colours.team_b;
			const PlayerTeam winner = this->end_info_.winning_team();

			// 1. Celebratory Paint.exe header stripe + drips along the top of the card.
			const RectangleF face(this->card_box_.x, this->card_box_.y,
				this->card_box_.width - shadow, this->card_box_.height - shadow);
			const float stripe_x = face.x + pen;
			const float stripe_y = face.y + pen;
			const float stripe_w = face.width - pen * 2.0f;
			const float stripe_h = 20.0f;
			const auto draw_header_band = [&](float x, float w, const Colour& col)
			{
				fill(RectangleF(x, stripe_y, w, stripe_h), col);
				// Crisp specular shine along upper edge.
				const Colour shine(col.r + (1.0f - col.r) * 0.4f,
					col.g + (1.0f - col.g) * 0.4f, col.b + (1.0f - col.b) * 0.4f, 1.0f);
				fill(RectangleF(x + 8.0f, stripe_y + 3.0f, std::max(0.0f, w - 16.0f), 3.0f), shine);
			};
			if (winner == PlayerTeam::a)
			{
				draw_header_band(stripe_x, stripe_w, col_a);
			}
			else if (winner == PlayerTeam::b)
			{
				draw_header_band(stripe_x, stripe_w, col_b);
			}
			else
			{
				draw_header_band(stripe_x, stripe_w * 0.5f, col_a);
				draw_header_band(stripe_x + stripe_w * 0.5f, stripe_w * 0.5f, col_b);
				fill(RectangleF(stripe_x + stripe_w * 0.5f - pen * 0.5f, stripe_y, pen, stripe_h), ink);
			}
			fill(RectangleF(stripe_x, stripe_y + stripe_h, stripe_w, pen), ink);

			// Playful Paint.exe drips hanging from the header stripe near the outer corners
			// (kept well clear of the centred heading text).
			struct HeaderDrip { float frac; float w; float len; bool right_half; };
			constexpr std::array<HeaderDrip, 8> drips{ {
				{ 0.04f, 12.0f, 30.0f, false }, { 0.08f, 9.0f, 18.0f, false },
				{ 0.14f, 13.0f, 38.0f, false }, { 0.20f, 9.0f, 20.0f, false },
				{ 0.80f, 10.0f, 22.0f, true },  { 0.86f, 13.0f, 40.0f, true },
				{ 0.92f, 9.0f, 19.0f, true },   { 0.96f, 11.0f, 28.0f, true },
			} };
			for (const HeaderDrip& d : drips)
			{
				const Colour col = winner == PlayerTeam::a ? col_a :
					winner == PlayerTeam::b ? col_b : (d.right_half ? col_b : col_a);
				const float cx = stripe_x + stripe_w * d.frac;
				const float top = stripe_y + stripe_h;
				const float stem_w = std::max(5.0f, d.w - 2.0f);
				const float bulb_h = d.w;
				const float bulb_top = top + d.len - bulb_h;
				fill(RectangleF(cx - stem_w * 0.5f - 2.0f, top, stem_w + 4.0f, d.len - bulb_h + 4.0f), ink);
				fill(RectangleF(cx - d.w * 0.5f - 2.0f, bulb_top + 2.0f, d.w + 4.0f, bulb_h - 2.0f), ink);
				fill(RectangleF(cx - d.w * 0.5f, bulb_top, d.w, bulb_h + 2.0f), ink);
				fill(RectangleF(cx - stem_w * 0.5f, top - 3.0f, stem_w, d.len - bulb_h + 5.0f), col);
				fill(RectangleF(cx - d.w * 0.5f, bulb_top + 2.0f, d.w, bulb_h - 2.0f), col);
				fill(RectangleF(cx - d.w * 0.5f + 2.0f, bulb_top, std::max(2.0f, d.w - 4.0f), bulb_h), col);
			}

			// 2. Bold keylined colour swatch chips framing the A and B labels
			// (generous inner paper pad keeps ink letter contrast WCAG-safe for every palette).
			const auto draw_team_chip = [&](const RectangleF& label_bounds, const Colour& col)
			{
				const float side = std::max({ label_bounds.width, label_bounds.height, 44.0f }) + 20.0f;
				const Vector2F center = label_bounds.center();
				const RectangleF outer(center.x - side * 0.5f, center.y - side * 0.5f, side, side);
				fill(RectangleF(outer.x + 4.0f, outer.y + 4.0f, outer.width, outer.height), this->art_->shade);
				fill(outer, ink);
				RectangleF band = outer;
				band.inflate(-pen);
				fill(band, col);
				RectangleF inner = band;
				inner.inflate(-6.0f);
				fill(inner, ink);
				inner.inflate(-2.0f);
				fill(inner, paper);
			};
			if (this->end_info_.team_a_played) { draw_team_chip(this->mark_a_, col_a); }
			if (this->end_info_.team_b_played) { draw_team_chip(this->mark_b_, col_b); }

			// 3. Vivid team-colour ribbons tucked cleanly inside the percentage plates and winner banner.
			if (!this->details_shown_) { return; }
			const auto draw_plate_ribbon = [&](const RectangleF& plate, const Colour& col)
			{
				const float rx = plate.x + pen * 2.5f;
				const float rw = std::max(0.0f, plate.width - shadow - pen * 5.0f);
				const float ry = plate.y + plate.height - shadow - pen - 11.0f;
				fill(RectangleF(rx, ry - 2.0f, rw, 2.0f), ink);
				fill(RectangleF(rx, ry, rw, 6.0f), col);
			};
			if (this->end_info_.team_a_played) { draw_plate_ribbon(this->plate_a_, col_a); }
			if (this->end_info_.team_b_played) { draw_plate_ribbon(this->plate_b_, col_b); }

			if (this->winner_bounds_.width > 0.0f && this->winner_bounds_.height > 0.0f)
			{
				RectangleF pill = this->winner_bounds_;
				pill.inflate(Vector2F(36.0f, 12.0f));
				const Colour banner_col = winner == PlayerTeam::a ? col_a :
					winner == PlayerTeam::b ? col_b : this->art_->focus_fill;
				fill(RectangleF(pill.x + 5.0f, pill.y + 5.0f, pill.width, pill.height), this->art_->shade);
				fill(pill, ink);
				RectangleF inside = pill;
				inside.inflate(-pen);
				fill(inside, paper);
				// Coloured swatch tabs on both sides of the winner headline pill.
				const float tab_w = 14.0f;
				fill(RectangleF(inside.x, inside.y, tab_w, inside.height), banner_col);
				fill(RectangleF(inside.x + tab_w, inside.y, 3.0f, inside.height), ink);
				fill(RectangleF(inside.right() - tab_w, inside.y, tab_w, inside.height),
					winner == PlayerTeam::none ? col_b : banner_col);
				fill(RectangleF(inside.right() - tab_w - 3.0f, inside.y, 3.0f, inside.height), ink);
			}
		}

	private:
		RectangleF card_box_;
		RectangleF mark_a_;
		RectangleF mark_b_;
		RectangleF plate_a_;
		RectangleF plate_b_;
		RectangleF winner_bounds_;
		LevelEndInfo end_info_;
		const MenuPaperArtPresentation* art_ = nullptr;
		bool details_shown_ = false;
	};
}

ResultsMenuPage::ResultsMenuPage(MenuContext* context,
	const LevelEndInfo& end_info) :
	MenuPage(context),
	level_end_info_(end_info)
{
	this->winner_sound_ = this->resolve_wave(end_info.winning_team() == PlayerTeam::none
		? this->look().draw_sound.name : this->look().winner_sound.name);
	this->fill_sound_ = this->resolve_effect(this->look().fill_sound.name);
}

const ResultsMenuPresentation& ResultsMenuPage::look() const
{
	return this->presentation().results_menu();
}

const LevelEndInfo& ResultsMenuPage::level_end_info() const
{
	return this->level_end_info_;
}

ResultsMenuInitial::ResultsMenuInitial(MenuContext* context,
	const LevelEndInfo& end_info, const Session& session, bool revealed,
	const RecordOutcome& record, std::function<bool()> save_arena) :
	ResultsMenuPage(context, end_info), session_(session), revealed_(revealed),
	record_(record), save_arena_(std::move(save_arena))
{

}

std::wstring ResultsMenuInitial::record_text(const RecordOutcome& record,
	const MenuRecordText& text)
{
	if (!record.recorded)
	{
		return std::wstring();
	}
	if (record.new_best && record.best)
	{
		return text.new_best_line(percentage_text(*record.best));
	}
	if (record.best)
	{
		return text.stage_best_line(percentage_text(*record.best));
	}
	return std::wstring();
}

bool ResultsMenuInitial::debug_dismiss(bool /*leaving_match*/)
{
	// The fill loop stops on its own only once the reveal completes.
	this->stop_effect(this->fill_sound_, true);
	this->context()->pop();
	return true;
}

bool ResultsMenuInitial::debug_watch_replay()
{
	return this->debug_dismiss(false);
}

void ResultsMenuInitial::update_page(float dt)
{
	const ResultsMenuPresentation& look = this->look();

	std::vector<ProcessedMenuInput> menu_inputs = this->menu_inputs();
	

	if (this->delay_timer_ < look.team_fill_delay)
	{
		this->delay_timer_ += dt;
	}
	else
	{		
		this->update_fill_box();
		if (this->fill_timer_ >= look.team_fill_time)
		{
			if (!this->winner_sound_played_)
			{
				this->winner_sound_played_ = true;
				this->stop_effect(this->fill_sound_, true);
				this->play_wave(this->winner_sound_,
					this->level_end_info().winning_team() == PlayerTeam::none
						? look.draw_sound.volume : look.winner_sound.volume);
			}
			// Reveal percentages only for teams that participated.
			if (this->level_end_info().team_a_played)
			{
				this->team_a_percentage_panel_->set_hidden(false);
				this->team_a_percentage_->set_hidden(false);
			}
			if (this->level_end_info().team_b_played)
			{
				this->team_b_percentage_panel_->set_hidden(false);
				this->team_b_percentage_->set_hidden(false);
			}
			// Keep the winner headline visible with colour accents even after the reveal.
			this->winner_->set_hidden(false);
			if (auto* accents = dynamic_cast<ResultsAccentArtwork*>(this->accent_art_.get()))
			{
				accents->set_details_shown(true);
			}
			for (const std::unique_ptr<colourwars::UiTextDropShadow>& detail : this->details_)
			{
				detail->set_hidden(false);
			}
			for (const auto& badge : this->player_badges_)
			{
				badge->set_hidden(false);
			}
			
			if (this->show_results_timer_ >= look.show_results_delay)
			{
				this->update_actions(menu_inputs);
			}
			this->show_results_timer_ += dt;
		}
		this->fill_timer_ += dt;
	}
}

void ResultsMenuInitial::init()
{
	const MenuStyle& style = this->menu_style();
	const ResultsMenuPresentation& look = this->look();
	this->action_art_ = menu_geometry::results_action_art(look);

	const LevelEndInfo& end_info = this->level_end_info();

	const auto center_text = [](colourwars::UiTextDropShadow& text, float y)
	{
		text.set_position(Vector2F(menu_geometry::centred_x(text.bounds().width), y));
	};

	this->heading_ = std::make_unique<colourwars::UiTextDropShadow>(
		"title",
		this->session_.is_series() ? this->text().results.round_title(this->session_.round()) :
			this->text().results.single_match_heading,
		style.heading_font,
		Vector2F::zero,
		this->render_resources(),
		look.art.ink,
		Colour(),
		Vector2F::zero);
	center_text(*this->heading_, look.heading_y);

	this->fill_box_ = std::make_unique<UiTexture>(
		"fill_box",
		style.sprite_sheet,
		style.fill_frame,
		menu_geometry::results_fill_box(look),
		this->render_resources(),
		look.art.ink);
	const Vector2F fill_box_position = this->fill_box_->rectangle().position();
	this->fill_track_ = std::make_unique<UiTexture>(
		"fill_track", style.sprite_sheet, style.fill_frame,
		RectangleF(fill_box_position + Vector2F(look.art.keyline_width),
			look.fill_box_size - Vector2F(look.art.keyline_width * 2.0f)),
		this->render_resources(), look.track_colour);

	this->team_a_fill_ = std::make_unique<UiTexture>(
		"team_a_fill",
		style.sprite_sheet,
		style.fill_frame,
		RectangleF(Vector2F::zero,
			Vector2F(0.0f, look.team_fill_size.y)),
		this->render_resources(),
		this->level_end_info().team_colours.team_a);
	this->team_a_fill_->set_position(this->fill_box_->rectangle().position() +
		look.team_fill_border);

	this->team_b_fill_ = std::make_unique<UiTexture>(
		"team_b_fill",
		style.sprite_sheet,
		style.fill_frame,
		RectangleF(Vector2F::zero,
			Vector2F(0.0f, look.team_fill_size.y)),
		this->render_resources(),
		this->level_end_info().team_colours.team_b);

	this->team_a_percentage_ = std::make_unique<colourwars::UiTextDropShadow>(
		"team_a_percentage",
		end_info.team_a_percentage_string(this->text().results),
		style.detail_font,
		this->team_a_fill_->rectangle().position(),
		this->render_resources(),
		look.art.ink,
		Colour(),
		Vector2F::zero,
		true);

	this->team_b_percentage_ = std::make_unique<colourwars::UiTextDropShadow>(
		"team_b_percentage",
		end_info.team_b_percentage_string(this->text().results),
		style.detail_font,
		Vector2F::zero,
		this->render_resources(),
		look.art.ink,
		Colour(),
		Vector2F::zero,
		true);
	this->team_b_percentage_->set_position(Vector2F(
		this->calculate_team_b_fill_top_right_position().x -
			this->team_b_percentage_->bounds().width,
		this->calculate_team_b_fill_top_right_position().y));

	// Keep the score readable over every team palette, including yellow.
	// Reveal these plates with the numbers so the fill animation stays visible.
	RectangleF team_a_percentage_panel = this->team_a_percentage_->bounds();
	team_a_percentage_panel.inflate(look.art.focus_padding);
	this->team_a_percentage_panel_ = std::make_unique<MenuPaperArtwork>(
		team_a_percentage_panel, this->render_resources(), &style, &look.art, nullptr);
	this->team_a_percentage_panel_->set_hidden(true);
	RectangleF team_b_percentage_panel = this->team_b_percentage_->bounds();
	team_b_percentage_panel.inflate(look.art.focus_padding);
	this->team_b_percentage_panel_ = std::make_unique<MenuPaperArtwork>(
		team_b_percentage_panel, this->render_resources(), &style, &look.art, nullptr);
	this->team_b_percentage_panel_->set_hidden(true);

	this->winner_ = std::make_unique<colourwars::UiTextDropShadow>(
		"winner",
		end_info.winning_team_string(this->text().results),
		style.item_font,
		Vector2F::zero,
		this->render_resources(),
		look.art.ink,
		Colour(),
		Vector2F::zero,
		true);
	center_text(*this->winner_, look.winner_y);

	this->proceed_ = std::make_unique<colourwars::UiTextDropShadow>(
		"proceed",
		this->save_arena_ ? this->text().results.continue_action : this->text().results.proceed,
		style.detail_font,
		Vector2F::zero,
		this->render_resources(),
		look.art.ink,
		Colour(),
		Vector2F::zero,
		true);
	if (this->save_arena_)
	{
		this->set_prompts(MenuPrompt::select);
		this->focus_.set_style({ look.art.focus_ink, look.art.ink });
		this->proceed_->set_position(menu_geometry::results_action(
			look, this->proceed_->bounds().size(), false).position());
		this->save_arena_action_ = std::make_unique<colourwars::UiTextDropShadow>("save_arena",
			this->text().results.save_arena, style.detail_font, Vector2F::zero,
			this->render_resources(), look.art.ink, Colour(), Vector2F::zero, true);
		this->save_arena_action_->set_position(menu_geometry::results_action(
			look, this->save_arena_action_->bounds().size(), true).position());
		this->focus_.add(this->proceed_.get(), [this] { this->continue_to_end(); });
		this->focus_.add(this->save_arena_action_.get(), [this] { this->save_arena(); });
	}
	else
	{
		center_text(*this->proceed_, look.proceed_y);
	}
	this->box_ = std::make_unique<MenuPaperArtwork>(menu_geometry::screen_paper(look.box_size),
		this->render_resources(), &style, &look.art, &this->focus_,
		this->save_arena_ ? this->proceed_.get() : nullptr, &this->focus_motion_,
		this->save_arena_ ? &this->settings_session()->play_settings() : nullptr,
		&this->action_art_);

	// Fixed A/B marks label the bars throughout the fill animation.
	const RectangleF fill_box_rect = this->fill_box_->rectangle();
	const float mark_y = fill_box_rect.position().y +
		(fill_box_rect.height - look.team_mark_size.y) / 2.0f;

	const RectangleF team_a_mark_box(Vector2F(
			fill_box_rect.position().x - look.team_mark_gap -
				look.team_mark_size.x,
			mark_y), look.team_mark_size);
	this->team_a_mark_ = std::make_unique<colourwars::UiTextDropShadow>(
		"team_a_mark", L"A", style.item_font, Vector2F::zero,
		this->render_resources(), look.art.ink,
		Colour(), Vector2F::zero);
	this->team_a_mark_->set_position(team_a_mark_box.center() -
		this->team_a_mark_->bounds().center());

	const RectangleF team_b_mark_box(Vector2F(
			fill_box_rect.position().x + fill_box_rect.width +
				look.team_mark_gap,
			mark_y), look.team_mark_size);
	this->team_b_mark_ = std::make_unique<colourwars::UiTextDropShadow>(
		"team_b_mark", L"B", style.item_font, Vector2F::zero,
		this->render_resources(), look.art.ink,
		Colour(), Vector2F::zero);
	this->team_b_mark_->set_position(team_b_mark_box.center() -
		this->team_b_mark_->bounds().center());

	// Hide bars and marks for absent teams, regardless of animated width.
	this->team_a_fill_->set_hidden(!end_info.team_a_played);
	this->team_b_fill_->set_hidden(!end_info.team_b_played);
	this->team_a_mark_->set_hidden(!end_info.team_a_played);
	this->team_b_mark_->set_hidden(!end_info.team_b_played);

	this->accent_art_ = std::make_unique<ResultsAccentArtwork>(
		this->box_->rectangle(), this->team_a_mark_->bounds(), this->team_b_mark_->bounds(),
		team_a_percentage_panel, team_b_percentage_panel, this->winner_->bounds(),
		end_info, &style, &look.art, this->render_resources());

	this->texture_container_ = std::make_unique<UiContainer>(
		"texture_container");
	this->texture_container_->add_child(this->box_.get());
	this->texture_container_->add_child(this->fill_box_.get());
	this->texture_container_->add_child(this->fill_track_.get());
	this->texture_container_->add_child(this->team_a_fill_.get());
	this->texture_container_->add_child(this->team_b_fill_.get());
	this->texture_container_->add_child(this->team_a_percentage_panel_.get());
	this->texture_container_->add_child(this->team_b_percentage_panel_.get());
	this->texture_container_->add_child(this->accent_art_.get());

	this->text_container_ = std::make_unique<UiContainer>(
		"text_container");
	this->text_container_->add_child(this->heading_.get());
	this->text_container_->add_child(this->team_a_mark_.get());
	this->text_container_->add_child(this->team_b_mark_.get());
	this->text_container_->add_child(this->team_a_percentage_.get());
	this->text_container_->add_child(this->team_b_percentage_.get());
	this->text_container_->add_child(this->winner_.get());
	this->text_container_->add_child(this->proceed_.get());
	if (this->save_arena_action_ != nullptr)
	{
		this->text_container_->add_child(this->save_arena_action_.get());
	}

	const auto add_detail = [this, &look](const std::wstring& text,
		const Vector2F& position, const std::string& font)
		{
			this->details_.push_back(std::make_unique<colourwars::UiTextDropShadow>(
				"detail_" + std::to_string(this->details_.size()), text, font,
				position, this->render_resources(), look.art.ink,
				Colour(), Vector2F::zero, true));
			this->text_container_->add_child(this->details_.back().get());
			return this->details_.back().get();
		};
    if (!end_info.one_team_only() && !this->session_.is_series())
    {
        // Team plates divide painted surface; contribution rows divide the
        // entire arena. Explain that distinction without changing either score.
        const bool empty = end_info.team_a_area == 0.0f && end_info.team_b_area == 0.0f;
        center_text(*add_detail(empty ? this->text().results.empty_share_basis :
            this->text().results.share_basis, Vector2F::zero, look.contribution_font), look.score_basis_y);
    }
	if (this->session_.is_series())
	{
		center_text(*add_detail(this->session_.score_string(this->text().results), Vector2F::zero, style.detail_font),
			look.session_score_y);
		center_text(*add_detail(this->session_.result_string(this->text().results), Vector2F::zero, style.detail_font),
			look.session_result_y);
	}
	add_detail(this->text().results.contribution_heading,
		look.contribution_position, look.contribution_font);
	const std::vector<SeatSetup> players =
		this->level_settings()->player_settings();
	std::vector<int> owners;
	for (size_t i = 0; i < players.size(); ++i)
	{
		owners.push_back(paint_owners::index(players[i].num, static_cast<int>(i)));
	}
	// Each award sits at the right of its player's contribution row, aligned
	// to the score bar like the record line, and is revealed with the details.
	// A row long enough to reach it keeps its text and goes without.
	const std::vector<std::optional<MatchAward>> awards = end_info.awards(owners);
	std::vector<std::unique_ptr<colourwars::UiTextDropShadow>> award_lines(players.size());
	std::vector<const colourwars::UiTextDropShadow*> rows;
	for (size_t i = 0; i < awards.size() && i < award_lines.size(); ++i)
	{
		if (!awards[i].has_value())
		{
			continue;
		}
		award_lines[i] = std::make_unique<colourwars::UiTextDropShadow>("award_" + std::to_string(i + 1),
			this->text().results.award_line(*awards[i]), look.contribution_font, Vector2F::zero,
			this->render_resources(), look.art.ink, Colour(), Vector2F::zero, true);
		award_lines[i]->set_position(Vector2F(this->fill_box_->rectangle().right() -
			award_lines[i]->bounds().width, look.contribution_position.y +
				look.contribution_spacing * static_cast<float>(i + 1)));
	}
	for (size_t i = 0; i < players.size(); ++i)
	{
		const SeatSetup& player = players[i];
		const std::wstring numbers =
			(player.team == PlayerTeam::a ? this->text().results.contribution_team_a :
				this->text().results.contribution_team_b) +
			end_info.player_percentage_string(owners[i]);
		colourwars::UiTextDropShadow* row = add_detail(worn_player_label(*this->level_settings(),
			static_cast<int>(i), this->text(), *this->settings_session()) + numbers,
			look.contribution_position + Vector2F(0.0f,
				look.contribution_spacing * static_cast<float>(i + 1)), look.contribution_font);
		// A worn profile's name shows only while the row still ends before
		// its award, or before the score bar's right edge when it has none;
		// a longer row falls back to the plain label, which startup
		// validation fits (REV#35).
		const float limit = award_lines[i] != nullptr ? award_lines[i]->bounds().left() :
			this->fill_box_->rectangle().right();
		if (row->bounds().right() >= limit)
		{
			row->set_text(player_label(*this->level_settings(), static_cast<int>(i), this->text()) + numbers);
		}
		this->player_badges_.push_back(std::make_unique<UiPlayerBadge>(
			"player_badge_" + std::to_string(i + 1),
			UiPlayerBadge::before(row->bounds(), this->presentation().player_identity()),
			static_cast<int>(i), &this->presentation().player_identity(), this->render_resources(), true));
		this->texture_container_->add_child(this->player_badges_.back().get());
		rows.push_back(row);
	}
	for (size_t i = 0; i < award_lines.size(); ++i)
	{
		if (award_lines[i] == nullptr || award_lines[i]->bounds().left() <= rows[i]->bounds().right())
		{
			continue;
		}
		this->details_.push_back(std::move(award_lines[i]));
		this->text_container_->add_child(this->details_.back().get());
	}
	// The stage record sits on the contribution heading's row, right-aligned
	// to the score bar, and is revealed with the other details.
	const std::wstring record = record_text(this->record_, this->text().records);
	if (!record.empty())
	{
		colourwars::UiTextDropShadow* line = add_detail(record, Vector2F::zero, look.contribution_font);
		line->set_position(Vector2F(this->fill_box_->rectangle().right() -
			line->bounds().width, look.record_y));
	}

	if (this->revealed_)
	{
		// The reveal already showed the arena; keep the vivid team-coloured
		// bars, colour swatch chips and winner accents immediately visible at
		// full strength instead of stripping Results down to monochrome.
		this->delay_timer_ = look.team_fill_delay;
		this->fill_timer_ = look.team_fill_time;
		this->update_fill_box();
		return;
	}
	this->play_effect(this->fill_sound_, true, look.fill_sound.volume);
}


void ResultsMenuInitial::update_fill_box() const
{
	this->team_a_fill_->set_width(this->fill_width(this->level_end_info().team_a_ratio()));
	this->team_b_fill_->set_width(this->fill_width(this->level_end_info().team_b_ratio()));
	const Vector2F top_right = this->calculate_team_b_fill_top_right_position();
	this->team_b_fill_->set_position(
		Vector2F(top_right.x - this->team_b_fill_->rectangle().width, top_right.y));
}

float ResultsMenuInitial::fill_time_ratio() const
{
	const ResultsMenuPresentation& look = this->look();

	return this->fill_timer_ / look.team_fill_time;
}

float ResultsMenuInitial::fill_width(float ratio) const
{
	return std::min(this->fill_time_ratio(), 1.0f) * (this->look().team_fill_size.x * ratio);
}

Vector2F ResultsMenuInitial::calculate_team_b_fill_top_right_position() const
{
	const ResultsMenuPresentation& look = this->look();

	Vector2F team_b_top_right_position = this->fill_box_->rectangle().position() +
		Vector2F(this->fill_box_->rectangle().width, 0.0f) +
			Vector2F(-look.team_fill_border.x,
				look.team_fill_border.y);
	return team_b_top_right_position;
}

bool ResultsMenuInitial::continue_pressed(const std::vector<ProcessedMenuInput>& menu_input)
{
	return std::any_of(menu_input.begin(), menu_input.end(),
		[](const ProcessedMenuInput& input) { return input.action == MenuInputAction::proceed; });
}

void ResultsMenuInitial::continue_to_end()
{
	this->play_wave(this->confirm_sound_);
	this->context()->pop();
}

void ResultsMenuInitial::save_arena()
{
	const bool saved = this->save_arena_();
	const MenuResultsText& copy = this->text().results;
	this->save_arena_action_->set_text(saved ? copy.arena_saved : copy.arena_save_failed);
	this->save_arena_action_->set_position(menu_geometry::results_action(
		this->look(), this->save_arena_action_->bounds().size(), true).position());
	this->play_wave(saved ? this->confirm_sound_ : this->cancel_sound_);
	if (saved)
	{
		this->focus_.set_focused(0, this->proceed_.get());
		this->focus_.set_enabled(this->save_arena_action_.get(), false);
	}
}

void ResultsMenuInitial::update_actions(const std::vector<ProcessedMenuInput>& inputs)
{
	this->proceed_->set_hidden(false);
	if (this->save_arena_action_ == nullptr)
	{
		if (continue_pressed(inputs)) { this->continue_to_end(); }
		return;
	}

	this->save_arena_action_->set_hidden(false);
	for (const ProcessedMenuInput& input : inputs)
	{
		if (input.action == MenuInputAction::proceed && this->activate_focus() == Activation::ran)
		{
			return;
		}
		if (this->focus_.move(0, input.direction, false))
		{
			this->play_wave(this->direction_sound_);
		}
	}
}
