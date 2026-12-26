#include "game/pch.h"
#include "game/states/menu_panel.h"
#include "game/states/match/results_accent_artwork.h"
#include "game/states/match/results_menu.h"
#include "engine/render/colour.h"
#include "game/carried/ui_text_drop_shadow.h"
#include "game/states/player_label.h"

using namespace labrador;

namespace
{
	void center_results_text(colourwars::UiTextDropShadow& text, float y)
	{
		text.set_position(Vector2F(menu_geometry::centred_x(text.bounds().width), y));
	}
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

ResultsMenuInitial::~ResultsMenuInitial()
{
	this->stop_fill_sound();
}

bool ResultsMenuInitial::fill_sound_should_play() const
{
	return !this->revealed_ && !this->winner_sound_played_ &&
		!this->covered_ && this->context()->active();
}

void ResultsMenuInitial::start_fill_sound()
{
	if (!this->fill_sound_playing_ && this->fill_sound_should_play())
	{
		this->play_effect(this->fill_sound_, true, this->look().fill_sound.volume);
		this->fill_sound_playing_ = true;
	}
}

void ResultsMenuInitial::stop_fill_sound()
{
	if (this->fill_sound_playing_)
	{
		this->stop_effect(this->fill_sound_, true);
		this->fill_sound_playing_ = false;
	}
}

void ResultsMenuInitial::on_suspend()
{
	ResultsMenuPage::on_suspend();
	this->covered_ = true;
	this->stop_fill_sound();
}

void ResultsMenuInitial::on_resume()
{
	ResultsMenuPage::on_resume();
	this->covered_ = false;
	this->start_fill_sound();
}

void ResultsMenuInitial::on_deactivated()
{
	ResultsMenuPage::on_deactivated();
	this->stop_fill_sound();
}

void ResultsMenuInitial::on_activated()
{
	ResultsMenuPage::on_activated();
	this->start_fill_sound();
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
	this->stop_fill_sound();
	this->context()->pop();
	return true;
}

bool ResultsMenuInitial::debug_watch_replay()
{
	return this->debug_dismiss(false);
}

void ResultsMenuInitial::update_page(float dt)
{
	if (!this->context()->active()) { return; }
	this->start_fill_sound();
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
				this->stop_fill_sound();
				this->play_wave(this->winner_sound_,
					this->level_end_info().winning_team() == PlayerTeam::none
						? look.draw_sound.volume : look.winner_sound.volume);
			}
			this->reveal_details();

			if (this->show_results_timer_ >= look.show_results_delay)
			{
				this->update_actions(menu_inputs);
			}
			this->show_results_timer_ += dt;
		}
		this->fill_timer_ += dt;
	}
}

void ResultsMenuInitial::build_score_bars(const MenuStyle& style,
	const ResultsMenuPresentation& look, const LevelEndInfo& end_info)
{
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
}

void ResultsMenuInitial::build_actions_and_paper(const MenuStyle& style,
	const ResultsMenuPresentation& look)
{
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
		// Explicit disabled ink blended from validated theme ink/paper instead of default dim_gray.
		const Colour disabled_ink(
			labrador::lerp(look.art.paper.r, look.art.ink.r, 0.45f),
			labrador::lerp(look.art.paper.g, look.art.ink.g, 0.45f),
			labrador::lerp(look.art.paper.b, look.art.ink.b, 0.45f),
			look.art.ink.a);
		this->focus_.set_style({ look.art.focus_ink, look.art.ink, disabled_ink });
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
		center_results_text(*this->proceed_, look.proceed_y);
	}
	this->box_ = std::make_unique<MenuPaperArtwork>(menu_geometry::screen_paper(look.box_size),
		this->render_resources(), &style, &look.art, &this->focus_,
		this->save_arena_ ? this->proceed_.get() : nullptr, &this->focus_motion_,
		this->save_arena_ ? &this->settings_session()->play_settings() : nullptr,
		&this->action_art_);
}

void ResultsMenuInitial::build_marks_and_containers(const MenuStyle& style,
	const ResultsMenuPresentation& look, const LevelEndInfo& end_info)
{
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

	RectangleF team_a_percentage_panel = this->team_a_percentage_->bounds();
	team_a_percentage_panel.inflate(look.art.focus_padding);
	RectangleF team_b_percentage_panel = this->team_b_percentage_->bounds();
	team_b_percentage_panel.inflate(look.art.focus_padding);
	this->accent_art_ = std::make_unique<ResultsAccentArtwork>(
		this->box_->rectangle(), this->team_a_mark_->bounds(), this->team_b_mark_->bounds(),
		team_a_percentage_panel, team_b_percentage_panel, this->winner_->bounds(),
		this->heading_->bounds(), this->fill_box_->rectangle(),
		end_info, &style, &look.art, this->render_resources());

	this->texture_container_ = std::make_unique<UiContainer>("texture_container");
	this->texture_container_->add_child(this->box_.get());
	this->texture_container_->add_child(this->fill_box_.get());
	this->texture_container_->add_child(this->fill_track_.get());
	this->texture_container_->add_child(this->team_a_fill_.get());
	this->texture_container_->add_child(this->team_b_fill_.get());
	this->texture_container_->add_child(this->team_a_percentage_panel_.get());
	this->texture_container_->add_child(this->team_b_percentage_panel_.get());
	this->texture_container_->add_child(this->accent_art_.get());

	this->text_container_ = std::make_unique<UiContainer>("text_container");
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
}

void ResultsMenuInitial::build_details_and_records(const MenuStyle& style,
	const ResultsMenuPresentation& look, const LevelEndInfo& end_info)
{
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
		center_results_text(*add_detail(empty ? this->text().results.empty_share_basis :
			this->text().results.share_basis, Vector2F::zero, look.contribution_font), look.score_basis_y);
	}
	if (this->session_.is_series())
	{
		center_results_text(*add_detail(this->session_.score_string(this->text().results), Vector2F::zero, style.detail_font),
			look.session_score_y);
		center_results_text(*add_detail(this->session_.result_string(this->text().results), Vector2F::zero, style.detail_font),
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
}

void ResultsMenuInitial::init()
{
	const MenuStyle& style = this->menu_style();
	const ResultsMenuPresentation& look = this->look();
	this->action_art_ = menu_geometry::results_action_art(look);

	const LevelEndInfo& end_info = this->level_end_info();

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
	center_results_text(*this->heading_, look.heading_y);

	this->build_score_bars(style, look, end_info);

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
	center_results_text(*this->winner_, look.winner_y);

	this->build_actions_and_paper(style, look);
	this->build_marks_and_containers(style, look, end_info);
	this->build_details_and_records(style, look, end_info);

	if (this->revealed_)
	{
		// The reveal already showed the arena; keep the vivid team-coloured
		// bars, colour swatch chips and winner accents immediately visible at
		// full strength instead of stripping Results down to monochrome.
		this->delay_timer_ = look.team_fill_delay;
		this->fill_timer_ = look.team_fill_time;
		this->update_fill_box();
		this->reveal_details();
		return;
	}
	this->start_fill_sound();
}

void ResultsMenuInitial::reveal_details()
{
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
			if (!this->save_arena_action_->hidden() &&
				!this->focus_.enabled(this->save_arena_action_.get()) &&
				this->focus_.focused(0) == this->save_arena_action_.get())
			{
				this->focus_.set_focused(0, this->proceed_.get());
			}
			return;
		}
		if (this->focus_.move(0, input.direction, false))
		{
			this->play_wave(this->direction_sound_);
		}
	}
}
