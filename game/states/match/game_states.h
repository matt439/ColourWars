#pragma once

#include "engine/core/state.h"
#include "game/match/session.h"
#include "game/match/match_setup.h"
#include "game/game_data.h"
#include "game/objects/level/level_builder.h"
#include "game/states/match/pause_menu.h"
#include "game/states/match/results_menu.h"
#include "game/states/main_menu/main_menu.h"
#include "game/states/match/end_menu.h"
#include "game/objects/player/player_input.h"
#include "game/objects/level/seat_commands.h"
#include "game/objects/level/seat_input_filter.h"
#include "game/input/input_slots.h"
#include "game/debug/debug_targets.h"
#include "game/states/match/match_suspension.h"
#include "game/states/match/screen_layout_restore.h"
#include "game/states/match/resume_audio.h"
#include "game/states/match/results_audio.h"
#include "game/states/match/match_start.h"
#include "game/states/menu_owner.h"
#include "game/display_awake.h"
#include "game/input/rumble_sink.h"
#include "game/match/round_tape.h"

#include <array>
#include <string_view>

// Stack shapes during a session (docs/architecture.md lists every overlay):
//
//     [GameMenu, MainMenu*Page]
//     [GameMenu, MainMenuOptions, GraphicsSettingsMenu]
//     [GameMenu, MainMenuOptions, ControlsSettingsMenu, <a controls page>]
//     [GameMenu, GameLevel]
//     [GameMenu, GameLevel, PauseMenu*Page | ResultsMenuInitial | EndMenuInitial]
//     [GameMenu, GameLevel, MainMenuWeaponSelect | MainMenuStageSelect]   (between rounds)
//     [GameMenu, GameLevel, PauseMenuInitial, MainMenuOptions, ...]   (same Options pages)
//
// MainMenuHome also opens Play a bot (MainMenuQuickMatch) and How to play.
// GameMenu is alone only during transitions. Its context and settings survive
// matches; menu pages are rebuilt when returning from a match.

class UserStageFolder;

// Owns shared menu state and routes between setup pages and matches. Its
// pages reach its music and the player's stage folder as their MenuOwner.
class GameMenu final : public labrador::State, private MenuOwner
{
public:
	// `user_stages`, when given, is rescanned as Stage Select opens from the
	// main menu (ROAD#16); probes leave it out and keep their stage list.
	explicit GameMenu(GameData* game_data, UserStageFolder* user_stages = nullptr);
	void update(float dt) override;
	void draw(labrador::Renderer& renderer) const override;
	void init() override;
	void on_deactivated() override;

	struct MatchReturn
	{
		EndMenuAction action = EndMenuAction::exit;
		std::array<int, input_slots::pad_count> pad_devices = input_slots::per_pad(-1);
	};

private:
	GameData* game_data_ = nullptr;
	UserStageFolder* user_stages_ = nullptr;
	std::unique_ptr<MenuInput> menu_input_ = nullptr;
	std::unique_ptr<MatchSetup> match_setup_ = nullptr;
	std::unique_ptr<MenuContext> menu_context_ = nullptr;
	std::unique_ptr<ScreenMusic> music_;

	// MenuOwner, for the pages above this frame.
	void update_menu_music(float dt) override;
	void suspend_menu_music() override;
	void cancel_music_fade_out() override;
	void rescan_stages() override;
	const UserStageScan* stage_scan() const override;

	void open_menu(MainMenuScreen screen);

	void start_match(MatchStart start);
	void on_match_ended(const MatchReturn& result);
	GameData* data() const;
};

// A match or series, with a fresh Level for each round. The developer tools
// reach it only through DebugMatchTarget, from hooks at the top of update()
// and around each match step; the menus above it, as their MenuOwner.
class GameLevel final : public labrador::State, private DebugMatchTarget,
	private MenuOwner
{
public:
	GameLevel(GameData* game_data, const MatchSetup& settings,
		MatchStart start = MatchStart::developer);

	// Stops rumble, detaches from the developer tools and restores the
	// screen layout that was active before init().
	~GameLevel() override;

	void update(float dt) override;
	void draw(labrador::Renderer& renderer) const override;
	void init() override;
	// Read-only match/transition status; observing it never advances either clock.
	const Level& level() const;
	const Session& session() const;
	float resume_remaining() const;

	// Stack coverage stops simulation updates; these callbacks suspend and
	// resume the audio that continues independently.
	void on_suspend() override;
	void on_resume() override;

	// Focus and stack coverage are independent reasons to suspend audio.
	// Regaining either resumes only when the other also permits playback.
	void on_activated() override;
	void on_deactivated() override;

private:
	// Levels this screen has built: the first has the whole intro.
	int builds_ = 0;
	GameData* game_data_ = nullptr;
	MatchSetup settings_ = MatchSetup();
	MatchStart start_ = MatchStart::developer;
	Session session_;
	// The sink outlives every policy, including reset/unwind during a rebuild.
	std::unique_ptr<RumbleSink> rumble_sink_;
	std::unique_ptr<Rumble> rumble_;
	std::unique_ptr<Level> level_ = nullptr;
	std::unique_ptr<LevelBuilder> level_builder_ = nullptr;
	std::unique_ptr<PlayerInput> player_input_ = nullptr;
	// Device slots to seats, mouse aim included: the only reader of the
	// mouse for a match's simulation.
	std::unique_ptr<SeatCommandBuilder> seat_commands_ = nullptr;
	std::unique_ptr<MenuInput> menu_input_ = nullptr;

	// The end-of-round instant replay (ROAD#19, game_level_replay.cpp). Each
	// timed round is taped as it is played; Watch Replay on the End menu
	// builds the level again from the tape, runs it silently to its last
	// seconds, plays those and returns to the End menu.
	RoundTape tape_;
	RoundTapeRecorder tape_recorder_{ &this->tape_ };
	// The palette preference the round was built with. Paused Options can
	// save another mid-round and keep the built arena, so the replay rebuilds
	// with this one rather than the save's (HYG#39).
	TeamColourPair round_palette_ = TeamColourPair::blue_orange;
	enum class ReplayPhase { none, preparing, playing };
	ReplayPhase replay_phase_ = ReplayPhase::none;
	std::unique_ptr<RoundTapePlayer> replay_player_;
	int replay_first_ = 0;
	// Time-lapse steps a frame: shared by Debug `replay.timelapse` (no banner,
	// Debug-only stills) and shipping post-match timelapse (REV#48, with the
	// replay banner). Zero is the ordinary Watch Replay; positive plays the
	// whole tape that many steps a frame, silent, in Level's arena view.
	int timelapse_speed_ = 0;
	// Player-facing post-match whole-arena time-lapse (REV#48): plays the
	// round's full tape in ~4 seconds between zoom_out and reveal, skipped on
	// any solo match (player_count() <= 1) and on confirm/back/pause/Space/Enter
	// after a brief 0.35s guard.
	OpeningMode round_opening_ = OpeningMode::off;
	bool series_sound_played_ = false;
	std::unique_ptr<Level> post_match_finished_level_;
	std::vector<PlayerInputData> replay_empty_seats_;
	bool level_suspended_ = false;
	bool post_match_timelapse_ = false;
	bool post_match_timelapse_done_ = false;
	float post_match_timelapse_elapsed_ = 0.0f;
	LevelEndInfo post_match_end_info_{};
	bool post_match_revealed_ = false;
	void start_replay();
	void start_post_match_timelapse();
	void finish_post_match_timelapse(bool skipped);
	// True while a replay owns this update.
	bool update_replay(float dt, const SuspensionGate& gate);
	void step_replay();
	// Back to the End menu over the replay's last frame.
	void finish_replay();
	// Drops any replay and gives the player's volumes back to the sound groups.
	void end_replay();
	bool replay_silenced() const noexcept;
	void sync_audio_groups(bool focused) const;
	// Every suspend of the live round, so the tape has it.
	void suspend_level();

	// One step of the live round: one Level::update on the seat commands built
	// from the slot `inputs`, through the shipping tape recorder, with rumble
	// and background audio kept in step. update() runs it once a frame; in
	// Debug, the director's clock may run it 0..4 times and hand it a
	// developer seat filter (bots, record, play), which the recorder forwards.
	// `seats` is always null in Release.
	void step_match(const std::vector<SlotInput>& inputs, float dt,
		SeatInputFilter* seats);
	// The level's seat commands for slot `inputs`, its layout refreshed first
	// so a resized window's cameras are the ones the mouse aims through.
	SeatCommands seat_commands(const std::vector<SlotInput>& inputs);

	// Coverage, the pause menu, the count-in and focus: every reason the
	// live round is suspended, and what each callback may do about it.
	MatchSuspension suspension_;
	// The window's focus and the debug director's clock and background
	// policy, read once per callback (and again after a developer hook).
	SuspensionGate gate() const;
	std::unique_ptr<ResumeAudio> resume_audio_;
	std::unique_ptr<ResultsAudio> results_audio_;
	// Counts in a live round, ducking its music; `gate` is the caller's.
	void begin_resume_countdown(const SuspensionGate& gate);
	// Per device slot: a Start or Escape press that began over the intro. Its
	// release never opens pause, even when it comes after GO.
	std::array<bool, input_slots::count> pause_over_intro_{};

	// Shared context for menus above the match; settings_ outlives those pages.
	std::unique_ptr<MenuContext> menu_context_ = nullptr;

	// Made by init(), in this order; the destructor ends them in reverse
	// after stopping rumble: detach from the developer tools, then put the
	// layout back. A screen that never initialised does neither.
	std::optional<ScreenLayoutRestore> layout_restore_;
	std::optional<DebugMatchAttachment> debug_attachment_;

	// Sets the layout before building a level, including every restart. The
	// one build path: between destroying the old level and building the new
	// one it lets the debug director apply reloaded content and adopt a queued
	// plan, and once the level exists, re-apply its overlays and cheats
	// (no-ops in Release).
	void build_and_enter_level();
	// The level's pad devices and the profile each pad wears (REV#35): after
	// a build, and every update, since the pause page may hand a seat to a
	// returning pad and Paused Options may change what a pad wears.
	void sync_level_pads();
	// By pad slot, the name of the profile it wears now; empty for none.
	std::array<std::string_view, input_slots::pad_count> worn_profile_names() const;

	void update_music(float dt, const SuspensionGate& gate);
	// MenuOwner: a page above the match ticks the match's music. GameLevel
	// lends no suspend and no stage folder.
	void update_menu_music(float dt) override;
	void stop_rumble() noexcept;
	// Publishes the rumble session for `gate`, the caller's current one.
	void sync_rumble(const SuspensionGate& gate);
	void drain_rumble(float dt, const SuspensionGate& gate);

	// DebugMatchTarget adapters, for the developer tools only
	// (game_level_dev_tools.cpp): DebugMatchView, DebugMatchControl and
	// DebugMatchEdits, in that order.
	const MatchSetup& debug_settings() const override;
	bool debug_level_finished() const override;
	const Level* debug_level() const override;
	std::vector<std::string> debug_status() const override;
	std::vector<LevelStation> debug_stations() const override;
	MatchPaint debug_paint() const override;
	bool debug_countdown_over() const override;
	bool debug_perf_ready() const override;
	std::vector<labrador::RectangleF> debug_screen_obstacles() const override;
	bool debug_round_taped() const override;
	bool debug_timelapse_armed() const override;
	bool debug_timelapse_running() const override;

	void debug_rebuild(const MatchSetup& plan, bool reset_session) override;
	void debug_adopt(const MatchSetup& plan, bool reset_session) override;
	void debug_leave() override;
	void debug_sync_audio() override;
	void debug_apply_gap(const RoundTape::Gap& gap) override;
	void debug_background_changed() override;
	void debug_arm_timelapse(int speed) override;

	void debug_set_overlays(const LevelOverlays& overlays) override;
	void debug_set_player_text(bool showing) override;
	void debug_set_cheats(bool damage_immune, bool infinite_ammo) override;
	bool debug_place(int seat, const labrador::Vector2F& top_left) override;
	bool debug_respawn(int seat) override;
	bool debug_kill(int seat) override;
	void debug_set_seat_labels(const std::vector<std::wstring>& labels) override;

	void open_pause_menu(int player_num);
	void on_pause_menu_closed(const PauseMenuAction& action);
	void open_results_menu();
	void open_results_menu_with(const LevelEndInfo& result, bool revealed);
	bool save_finished_arena();
	void open_end_menu();
	void on_end_menu_closed(const EndMenuAction& action);

	void leave_match(EndMenuAction action);

	// Returns the input slot of a participant requesting pause, or -1.
	// Unclaimed devices cannot open the pause menu.
	int check_for_pause_input(
		const std::vector<SlotInput>& player_inputs) const;
	GameData* data() const;

	// Last member: acquire after earlier members and clear on member unwind.
	// Pause/focus/round changes keep this same GameLevel owner alive.
	DisplayAwake display_awake_;
};
