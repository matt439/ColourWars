#pragma once

#include "game/objects/level/level_end_info.h"
#include "game/match/session.h"
#include "game/save/match_records.h"
#include "game/states/menu_page.h"
#include "game/states/ui_player_badge.h"
#include "game/carried/ui_text_drop_shadow.h"
#include <functional>


class ResultsMenuPage : public MenuPage
{
public:
	// Copies the final scores so the results stay fixed.
	ResultsMenuPage(MenuContext* context, const LevelEndInfo& end_info);
	~ResultsMenuPage() override = default;
	void init() override = 0;
	void update_page(float dt) override = 0;
protected:
	const ResultsMenuPresentation& look() const;

	const LevelEndInfo& level_end_info() const;

	// The fill sound loops until the score reveal completes.
	labrador::SoundBank::WaveHandle winner_sound_;
	labrador::SoundBank::EffectHandle fill_sound_;
private:
	LevelEndInfo level_end_info_ = LevelEndInfo();
};

class ResultsMenuInitial final : public ResultsMenuPage
{
public:
	// `revealed`: the match already showed the winner and the coverage on
	// the person's monitor, so this page skips the fill animation and fill
	// loop and shows the full team bars, swatch chips, winner headline,
	// accents, percentages and details immediately.
	// `record`: what this result did to the stage's record; the default
	// (nothing recorded) shows no record line.
	ResultsMenuInitial(MenuContext* context, const LevelEndInfo& end_info,
		const Session& session = Session(), bool revealed = false,
		const RecordOutcome& record = RecordOutcome(), std::function<bool()> save_arena = {});
	~ResultsMenuInitial() override;
	// The record line's text, or empty when the page shows none.
	static std::wstring record_text(const RecordOutcome& record, const MenuRecordText& text);
	void init() override;
	void update_page(float dt) override;
	void on_suspend() override;
	void on_resume() override;
	void on_deactivated() override;
	void on_activated() override;
	// Proceeds as a confirm would; the match then opens the end menu.
	bool debug_dismiss(bool leaving_match) override;
	// Toward an armed time-lapse: closes as debug_dismiss does.
	bool debug_watch_replay() override;
private:
	bool shows_focus_backing() const override { return false; }
	bool fill_sound_should_play() const;
	void start_fill_sound();
	void stop_fill_sound();
	Session session_;
	bool revealed_ = false;
	bool covered_ = false;
	bool fill_sound_playing_ = false;
	RecordOutcome record_;
	std::function<bool()> save_arena_;
	MenuPaperArtPresentation action_art_;
	std::vector<std::unique_ptr<colourwars::UiTextDropShadow>> details_;
	std::vector<std::unique_ptr<UiPlayerBadge>> player_badges_;
	std::unique_ptr<labrador::UiTexture> box_ = nullptr;
	std::unique_ptr<labrador::UiTexture> accent_art_ = nullptr;
	std::unique_ptr<colourwars::UiTextDropShadow> heading_ = nullptr;
	std::unique_ptr<labrador::UiTexture> fill_box_ = nullptr;
	std::unique_ptr<labrador::UiTexture> fill_track_ = nullptr;
	std::unique_ptr<labrador::UiTexture> team_a_fill_ = nullptr;
	std::unique_ptr<labrador::UiTexture> team_b_fill_ = nullptr;

	// A/B marks identify the bars without relying on colour.
	std::unique_ptr<colourwars::UiTextDropShadow> team_a_mark_ = nullptr;
	std::unique_ptr<colourwars::UiTextDropShadow> team_b_mark_ = nullptr;
	std::unique_ptr<labrador::UiTexture> team_a_percentage_panel_ = nullptr;
	std::unique_ptr<labrador::UiTexture> team_b_percentage_panel_ = nullptr;
	std::unique_ptr<colourwars::UiTextDropShadow> team_a_percentage_ = nullptr;
	std::unique_ptr<colourwars::UiTextDropShadow> team_b_percentage_ = nullptr;
	std::unique_ptr<colourwars::UiTextDropShadow> winner_ = nullptr;
	std::unique_ptr<colourwars::UiTextDropShadow> proceed_ = nullptr;
	std::unique_ptr<colourwars::UiTextDropShadow> save_arena_action_;
	bool winner_sound_played_ = false;
	float delay_timer_ = 0.0f;
	float fill_timer_ = 0.0f;
	float show_results_timer_ = 0.0f;
	float fill_time_ratio() const;
	labrador::Vector2F calculate_team_b_fill_top_right_position() const;
	static bool continue_pressed(const std::vector<ProcessedMenuInput>& menu_input);
	void continue_to_end();
	void save_arena();
	void update_actions(const std::vector<ProcessedMenuInput>& inputs);
	void reveal_details();
	void build_score_bars(const MenuStyle& style, const ResultsMenuPresentation& look,
		const LevelEndInfo& end_info);
	void build_actions_and_paper(const MenuStyle& style, const ResultsMenuPresentation& look);
	void build_marks_and_containers(const MenuStyle& style, const ResultsMenuPresentation& look,
		const LevelEndInfo& end_info);
	void build_details_and_records(const MenuStyle& style, const ResultsMenuPresentation& look,
		const LevelEndInfo& end_info);
	// Grows both score bars with the fill clock, team B's from the right.
	void update_fill_box() const;
	// A bar's width at the fill clock for a team's share of the paint.
	float fill_width(float ratio) const;
};
