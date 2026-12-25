#pragma once

namespace crt_trial { class Runtime; }

#include "game/config/play_settings.h"
#include "game/config/presentation/presentation_match.h"

#include "game/objects/team_colour.h"
#include "game/objects/player/player.h"
#include "engine/render/resolution_manager.h"
#include "engine/render/viewport_manager.h"
#include "game/objects/hud/debug_text.h"
#include "game/objects/player/player_camera.h"
#include "game/objects/level/interface_gameplay.h"
#include "game/objects/level/level_end_info.h"
#include "game/objects/paintable_object.h"
#include "engine/render/render_resources.h"
#include "engine/scene/scene.h"
#include "engine/render/colour.h"
#include "engine/render/camera.h"
#include "game/objects/level/level_overlays.h"
#include "game/objects/level/level_station.h"
#include "game/objects/level/level_inputs.h"
#include "game/objects/level/level_structures.h"
#include "game/objects/terrain/paper_card.h"
#include "game/objects/level/practice_lessons.h"
#include "game/objects/hud/cursor_marker_overlay.h"
#include "engine/ui/widget.h"
#include "game/config/tuning.h"
#include "game/objects/level/seat_input_filter.h"
#include "game/objects/weapons/paint_audio.h"
#include "game/carried/sound_bank_object.h"
#include "game/objects/weapons/idle_drip.h"
#include "game/objects/weapons/blocked_shot_feedback.h"
#include "game/objects/hud/teammate_marker.h"
#include "game/match/match_setup.h"
#include "game/objects/level/level_state.h"
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace labrador
{
	class Keyboard;
}

class MatchBotDriver;
class BotWorld;
class LevelBotWorld;
class TeammateMarkers;
class PlayerIdentityHud;
class MatchAudio;
class CountdownCards;
class MatchOpening;
struct OpeningClock;
class Presentation;
struct MatchBotSupport;
struct MatchBotRamp;

// One paint match: countdown, clock, cameras, HUDs and music.
// Scene owns and steps the objects; Level keeps borrowed player pointers
// and supplies the views and game-specific overlays. Its MatchAudio owns the
// match's voices: the level's own and every player's, paused, resumed and
// stopped together.
class TeamGateStructurePaintable;

class Level : public colourwars::SoundBankObject
{
public:
	// The records are in level_inputs.h; LevelBuilder fills them.
	Level(LevelWorld world, const LevelServices& services, LevelStage stage, LevelMatch match);

	// Stop the match's voices: the level's and the player weapon/redraw loops.
	~Level();

	Level(const Level&) = delete;
	Level& operator=(const Level&) = delete;

	// Hard-pause level audio. GameLevel may resume just the ducked arena music
	// under normal pause menus. Weapon loops retain their playback position.
	// A suspend also resets every player's jump input, so a jump held across
	// the menu is not taken as a new press.
	void suspend();
	// What suspend does to the players, without pausing a voice: an instant
	// replay repeats a round's suspends where they happened (game/match/round_tape.h).
	void interrupt_players();
	void resume();
	// The top state supplies one active real-time tick, even under pause pages.
	// Simulation, replay steps and drawing never advance these music ramps.
	void update_music(float dt);
	void set_music_ducked(bool ducked);
	void resume_music();
	// Complete the count-in without a simulation tick. Neutral jump input
	// rearms the next press; old fire loops must not return before a new shot.
	// `seats` is one command per participant, as update takes them.
	void prepare_resume(const std::vector<PlayerInputData>& seats);
	// Pauses the same voices without touching any player: for a frozen
	// simulation that no menu covers (the Debug clock's pause).
	void pause_audio();

	// `commands` holds one command per participant, in roster order: device
	// slots already mapped and keyboard/mouse aim resolved (SeatCommandBuilder).
	// A participant past its end gets neutral input. The shipping bots then
	// drive their seats unless `seats` replaces bot inputs; `seats`, when given,
	// sees and may replace every participant's input last. GameLevel passes
	// the shipping recorder in both builds, optionally wrapping a Debug filter;
	// instant replay supplies a tape player instead.
	void update(const std::vector<PlayerInputData>& commands, float dt,
		SeatInputFilter* seats = nullptr);
	// Skip the intro on the next update, as A, B or Start does: honoured only
	// by an update that steps (dt > 0) while the opening or its countdown plays,
	// and dropped at the end of that update either way.
	void request_intro_skip();
	// Skip the post-match zoom-out or reveal after its brief safety guard.
	void request_reveal_skip();
	// Start directly at step 0 of live play while retaining MatchOpening so a
	// post-match whole-arena time-lapse can flow seamlessly into the reveal.
	void start_for_timelapse();
	// Enter the post-match reveal immediately using the round's counted coverage.
	void enter_reveal_now(const LevelEndInfo& end_info);
	// Mark the level finished immediately (e.g., when a post-match time-lapse is skipped).
	void finish_immediately();
	// Feedback intents, retaining each Player's stable input slot. Drain once after
	// a completed tick, including blocked bot/replay/keyboard events; this never
	// changes simulation/RNG state. A lifecycle stop may explicitly discard them.
	std::vector<SlotRumbleEvents> take_rumble_events();
	void clear_rumble_events() noexcept;

	// Refresh size-dependent presentation before rendering, even when a menu
	// covers the match. Called on the main thread, before render workers start.
	void refresh_layout();
	// Snapshot the shell's measured interval on the main thread, before view
	// workers start. Drawing reads this value and never advances its clock.
	void set_debug_frame_time(double frame_ms);

	// Read-only rendering; scene objects and overlays may be drawn concurrently.
	void draw(labrador::Renderer& renderer) const;
	// Shared paper signal over the frozen panes; this never advances the world.
	void draw_resume_countdown(labrador::Renderer& renderer, float remaining) const;
	// The card that says the panes are an instant replay, not the live round.
	void draw_replay_banner(labrador::Renderer& renderer) const;

	LevelState state() const;
	// Skip the countdown to GO!, for a practice rebuild that keeps the
	// player's place. Call before the first update.
	void start_without_countdown();
	// The practice loadout rebuild (POL#19, ROAD#48). Read from the old level: where
	// the human stands if alive; a dead player has no place and keeps the spawn.
	std::optional<labrador::Vector2F> loadout_change_place() const;
	// Called on the rebuilt level before its first update: straight to GO,
	// with the human back at `place` when there is one.
	void enter_after_loadout_change(const std::optional<labrador::Vector2F>& place);
	// Untimed solo practice (POL#19): the level was built with lessons, so its
	// clock never runs out and the HUD shows no clock. The player leaves
	// through the pause menu.
	bool practice() const;
	// The lesson whose area holds the human's centre during live play, as of
	// the last update, in the order the builder supplied them; -1 for none.
	int active_lesson() const;
	int lesson_count() const;
	const LevelLesson& lesson(int index) const;
	// The shown lesson's card in window pixels, else none.
	labrador::RectangleF lesson_card_bounds() const;
	// The countdown is over and the players move.
	bool match_started() const;
	// The intro is on screen: A, B or Start skips it rather than pausing.
	bool intro_playing() const;
	// The post-match zoom-out or reveal is on screen: confirm/Start/Space skips it.
	bool reveal_playing() const;
	// The match ends on the person's monitor, which shows the winner and the
	// coverage; the results page keeps the team bars, headline, contributions
	// and artwork visible after the reveal (plus Save arena PNG / Watch Replay).
	bool revealed() const;

	// Read-only participants for developer status; the index is the stable
	// roster seat, independent of physical slot and human pane.
	int player_count() const;
	const Player& player(int participant) const;
	// Participant indices are stable roster seats; views contain only humans.
	int view_count() const;
	int participant_for_view(int view) const;
	int view_for_participant(int participant) const;
	bool is_bot(int participant) const;
	BotDifficulty bot_difficulty(int participant) const;
	std::wstring_view bot_identity(int participant) const;
	// The world as the shipping bots query it (game/ai/bot_world.h). The
	// bot_* queries below forward to it.
	const BotWorld& bot_world() const;
	const PaintFill* paint_fill() const { return paint_fill_.get(); }
	// Conservative traversal bounds. A permitted team's open gates are neither
	// obstacles nor standing supports; none retains all structural bounds.
	std::vector<labrador::RectangleF> bot_obstacles(PlayerTeam team = PlayerTeam::none) const;
	std::vector<MatchBotSupport> bot_supports(PlayerTeam team = PlayerTeam::none) const;
	std::vector<MatchBotRamp> bot_ramps() const;
	// Projectile cover includes every gate, even one the bot can walk through.
	bool bot_line_of_sight(labrador::Vector2F from, labrador::Vector2F to) const;
	// Candidate route visibility only; the policy separately sweeps its body.
	bool bot_traversal_line_of_sight(labrador::Vector2F from, labrador::Vector2F to, PlayerTeam team) const;
	// Cosmetic camera by participant; player(index).camera() remains the stable aim/follow camera.
	labrador::Camera view_camera(int participant) const;
	// Null for tools without an idle drip. Index follows player(participant).
	const IdleDrip* idle_drip(int participant) const;
	// A local cue only during live play; frozen pause draws preserve its state.
	bool aim_marker_visible(int participant) const;
	bool player_identity_visible(int participant) const;
	float player_identity_emphasis(int participant) const;
	labrador::RectangleF player_identity_bounds(int participant) const;
	// The pane's HUD identity line: seat, team, then the device or bot label
	// (B1). Empty for an invalid participant.
	std::wstring_view player_identity_text(int participant) const;
	// The same badge as seen by the pad in viewer_slot: a bot's badge in a
	// human pane follows that pane's Reduce effects, not the bot's.
	float player_identity_emphasis_for(int participant, int viewer_slot) const;
	labrador::RectangleF player_identity_bounds_for(int participant, int viewer_slot) const;
	// ROAD#18: one marker per living teammate (human or bot) whose body is
	// outside human pane `view`'s camera, during live play only, in that pane's
	// HUD pixels and roster order. Empty for an invalid pane. Opacity follows
	// the time each has been out of view and the pane pad's Reduce effects.
	std::vector<TeammateMarkerPlacement> teammate_markers(int view) const;
	// Reacquire one's own figure after a covering menu or focus loss.
	void emphasise_players();
	const BlockedShotFeedback& blocked_shot_feedback() const;
	// POL#39: the marquee around the mouse pointer. Shown while enabled, the
	// mouse is focused inside the window and a human seat uses keyboard/mouse.
	bool cursor_marker_visible() const;
	// Where the focused mouse pointer is, in window pixels, or none while the
	// mouse is unfocused. The shell sets it before each draw; none until then.
	void set_pointer(std::optional<labrador::Vector2F> window_point);
	// Its frames (outer ink, paper rim, inner ink) centred on window pixel
	// `at` in a window `window_height` lines tall, rounded to whole pixels.
	static std::array<CursorMarkerFrame, 3> cursor_marker_frames(
		const CursorMarkerPresentation& look, const labrador::Vector2F& at, float window_height);

	LevelEndInfo level_end_info() const;
	// Exact scoring tiles in Scene paintable-role order, then per-source tile
	// order. Faces overlap independently at corners; do not union their areas.
	// Source indices are snapshot-local, not authored object names or replay IDs.
	std::vector<PaintSurfaceSample> paint_surfaces() const;
    bool has_horizontal_motion() const;
    std::vector<HorizontalStructureState> horizontal_structure_states() const;
    // The stage's team gates in Scene order, settled once a step.
    std::span<const TeamGateStructurePaintable* const> team_gates() const;

	// Developer tools and shipping setup/replay adapters, called between world
	// updates. Shipping code sets pad mappings and replay also restores cheats.
	void set_overlays(const LevelOverlays& overlays);
	void set_players_showing_debug(bool showing);
	void set_player_cheats(bool damage_immune, bool infinite_ammo);
	// At rest at `top_left`, respawning first if dead; the weapon and the
	// cameras follow at once, so the move shows even while the clock is
	// paused. False: no such participant.
	bool place_player(int participant, const labrador::Vector2F& top_left);
	bool respawn_player(int participant);
	// Dies on the next world update, at the spawn's redraw. False: no such participant.
	bool kill_player(int participant);
	// By participant: an optional identity-label override ("Bot: paint"). Empty
	// entries keep the shipping bot difficulty label or human device name.
	void set_seat_labels(std::vector<std::wstring> labels);
	// The pad each pad input slot reads (MatchSetup::pad_devices), so
	// a HUD names the pad a reclaimed seat now uses. Rebuilds only on change.
	void set_pad_devices(const std::array<int, input_slots::pad_count>& devices);
	// Supplies the live keyboard so in-match reminders reflect layout labels.
	void set_keyboard(const labrador::Keyboard* keyboard);
	// By pad identity slot: the name of the player profile that pad wears,
	// empty for a bare pad (REV#35). A human pad seat's HUD identity box
	// shows it as its last line. Rebuilds only on change.
	void set_profile_names(const std::array<std::string_view, input_slots::pad_count>& names);
	// The countdown's opening cards in window pixels while they are drawn,
	// else none: what a developer panel must not cover.
	std::vector<labrador::RectangleF> opening_cards() const;
	std::wstring_view stage_entry_name() const;
	labrador::RectangleF stage_entry_bounds() const;
	// What a pane's HUD shows of its player's sub (ROAD#11): ready while a
	// living player's press would release it; the cost tick outside Endless.
	SubHudCue sub_hud_cue(const Player& player) const;
	labrador::RectangleF stage_entry_text_bounds() const;
	std::wstring_view keyboard_controls_text() const;
	labrador::RectangleF keyboard_controls_text_bounds() const;
	labrador::RectangleF keyboard_controls_card_bounds() const;
	std::wstring_view gamepad_controls_text() const;
	labrador::RectangleF gamepad_controls_text_bounds() const;
	labrador::RectangleF gamepad_controls_card_bounds() const;
	// overlay.stations as the scene holds it: one UiText per station, in
	// LevelLoadedInfo::stations() order, made the first time the overlay is
	// turned on and only hidden after that. None until then, so none in Release.
	int station_label_count() const;
	const labrador::UiText& station_label(int index) const;
	// Between updates, adds a shot made outside a weapon and admits it now,
	// as the station labels are, so the next update moves, drains and retires
	// it like any other. For probes that place a shot by hand; a shot added to
	// the scene directly is one this Level never walks. Throws
	// std::invalid_argument for null.
	Projectile* admit_projectile(std::unique_ptr<Projectile> projectile);

	// The Debug time-lapse (`replay.timelapse`, docs/debug-console.md): while
	// on, drawing uses one fullscreen view through the
	// stage's authored overview camera, the one the results overview ends
	// on, with no pane HUD, divider or card. Off restores the panes. Changes
	// only what is drawn, never the simulation.
	void set_arena_view(bool on);
	bool arena_view() const;
	// Draw only the arena, temporarily replacing the views for this draw.
	// The caller refreshes the layout before capture.
	void draw_arena(labrador::Renderer& renderer);
	// The views Scene draws, as the last refresh_layout or update left them.
	int scene_view_count() const;
	const labrador::Scene::View& scene_view(int index) const;
	// The overview camera framed for the current window.
	const labrador::Camera& overview_camera() const;

	// ROAD#44's contact tally: how the round shots retired so far left play,
	// in flight (counted as end_tick retires them) and at launch (stopped by
	// cover at the muzzle: each player's, and grenade drops' here).
	const ShotRetirements& flight_retirements() const { return this->flight_retirements_; }
	ShotRetirements launch_retirements() const;

	// Counts for the perf overlay, as of the last update.
	int projectile_count() const;
	int collision_object_count() const;

private:
	std::unique_ptr<PaintAudio> paint_audio_;
	std::unique_ptr<BlockedShotFeedback> blocked_shot_feedback_;
	// The badges, the bot labels and the HUD identity texts, with what they
	// are built from; created empty before the roster loop.
	std::unique_ptr<PlayerIdentityHud> identity_;
	// The edge chips for teammates out of a pane's view, and their fade ages.
	std::unique_ptr<TeammateMarkers> teammate_markers_;
    std::unique_ptr<labrador::Scene> scene_ = nullptr;
    std::unique_ptr<PaintFill> paint_fill_;
    // The movers, their supports, the team gates and the projectile targets,
    // borrowed from scene_ when build_opening_frame admits the builder's objects.
    LevelStructures structures_;
    using HorizontalFrame = LevelStructures::Frame;

	// Borrowed from scene_. Players are never retired: death leads to respawn,
	// so these pointers remain valid for the match.
	// The vector index is the participant's stable roster seat, independent of
	// their human view or physical input slot (player_num()).
	std::vector<Player*> players_;
	std::vector<SeatSetup> roster_;
	std::vector<int> view_participants_;
	std::vector<int> participant_views_;
	// Borrows scene_, players_, structures_ and projectiles_; never null after construction.
	std::unique_ptr<LevelBotWorld> bot_world_;
	std::unique_ptr<MatchBotDriver> bot_driver_;
	// Scene-owned cosmetics, advanced after final player contacts and muzzle repair.
	std::vector<IdleDrip*> idle_drips_;
	// Reused scratch buffer for per-tick participant inputs.
	std::vector<PlayerInputData> input_buffer_;
	// Borrowed from scene_: the admitted shots in scene order, and those added
	// this tick, which end_tick() admits after them. retire_projectiles() drops
	// what the coming end_tick() retires, so neither holds a dead pointer.
	std::vector<Projectile*> projectiles_;
	std::vector<Projectile*> pending_projectiles_;
	ShotRetirements flight_retirements_;
	ShotRetirements drop_launch_retirements_;
	// The admitted shots that took hits (takes_hits) as this tick's travel
	// began, in scene order: what each swept shot can be spent on. Populated
	// in resolve_projectile_movement(), retained through update_players,
	// burst_projectiles and dispatch_combat_events for launch-obstruction
	// sweeps, and cleared before end_scene_tick() can free any shot.
	std::vector<Projectile*> breakables_;
	// Open canopy holders for this tick's flight and muzzle sweeps.
	std::vector<Player*> canopy_holders_;

	// What overlay.stations names: the authored stations, then the spawns.
	std::vector<LevelStation> stations_;
	// Borrowed from scene_, one per stations_ entry once shown. The scene
	// never retires an object that is not a collision object, so these live
	// for the match; hiding them is UiText::set_hidden, which keeps their
	// words, box and colour.
	std::vector<labrador::UiText*> station_labels_;

	// Screen-space dividers owned outside Scene and drawn by each pane's overlay.
	std::vector<std::unique_ptr<labrador::GameObject>> viewport_dividers_;

	const PlaySettings* preferences_ = nullptr;
    const crt_trial::Runtime* crt_runtime_ = nullptr;

	// The match's voices, in the one list pause, resume and teardown walk
	// (its own, then each player's), the arena music, the match cues and the
	// opening's room tone and story voices. Declared after scene_, so it is
	// destroyed first; ~Level stops it in its body before any member goes.
	std::unique_ptr<MatchAudio> audio_;
	// The displayed positive second most recently sounded; zero means none yet.
	float last_ten_second_ = 0.0f;

	// Simulation and rendering have independent clocks; both snapshots have
	// identical layout in Debug and Release and are read-only during fan-out.
	float simulation_dt_ = 0.0f;
	double debug_frame_ms_ = 0.0;

	// Cached once per tick for all debug overlays.
	int projectile_count_ = 0;

	// The countdown, resume and replay cards, the stage title and the
	// controls reminders; the stage title is made in the constructor, the rest
	// by build_opening_frame.
	std::unique_ptr<CountdownCards> cards_;
	const Presentation* presentation_ = nullptr;
	labrador::RenderResources* render_resources_ = nullptr;
	// The overlay sheet's fill frame and the window-space card scale.
	PaperCard paper_;

	PlayerCamera player_camera_;

	std::unique_ptr<InterfaceGameplay> interface_gameplay_ = nullptr;
	std::unique_ptr<DebugText> debug_text_ = nullptr;
	LevelOverlays overlays_{};

	// Borrowed shell services; both outlive every level.
	const labrador::ResolutionManager* resolution_manager_ = nullptr;
	const labrador::ViewportManager* viewport_manager_ = nullptr;

	// The marquee at the mouse pointer and where set_pointer last put it.
	CursorMarkerOverlay cursor_marker_;
	// See request_intro_skip / request_reveal_skip.
	bool intro_skip_requested_ = false;
	bool reveal_skip_requested_ = false;
	float post_match_elapsed_ = 0.0f;

	// Practice lessons and their cards; empty unless this is practice.
	PracticeLessons lessons_;

	// Initialized from match tuning in the constructor.
	float timer_ = 0.0f;
	float initial_duration_ = 0.0f;
	bool hurry_up_triggered_ = false;
	float start_timer_ = 0.0f;
	bool countdown_started_ = false;
	float zoom_out_timer_ = 0.0f;
	float overview_timer_ = 0.0f;
	// Staggers the ending music sting after time_up so the two cues stay distinct.
	bool end_sting_pending_ = false;
	float end_sting_delay_ = 0.0f;
	// Pure attacker-paint burst strip resolved from GameTuning (REV#50).
	labrador::RenderResources::SheetStrip elimination_burst_strip_;
	std::uint32_t elimination_burst_seq_ = 0;
	BackdropSplats* backdrop_splats_ = nullptr;
	std::uint32_t backdrop_splat_seq_ = 0;

	class GrenadeBurstAudio final : public colourwars::SoundBankObject
	{
	public:
		GrenadeBurstAudio() = default;
		GrenadeBurstAudio(const std::string& bank, const labrador::AudioResources* audio,
			const std::string& wave_name);
		void play(int owner, float volume);
	private:
		labrador::SoundBank::WaveHandle wave_;
		std::uint32_t pitch_counter_ = 0;
	};
	GrenadeBurstAudio grenade_burst_audio_;

	labrador::Camera zoom_out_camera_ = labrador::Camera::default_camera;

	TeamColour team_colours_ = TeamColour();

	// Borrowed, never null: match durations, countdown presentation and sounds.
	const GameTuning* tuning_ = nullptr;

	labrador::RectangleF camera_bounds_ = labrador::RectangleF::zero;

	// Authored world bounds survive a resize; the cameras are refitted whenever
	// the actual screen size changes, including during the results overview.
	labrador::RectangleF zoom_out_start_bounds_;
	labrador::RectangleF zoom_out_finish_bounds_;
	labrador::Vector2F layout_size_ = labrador::Vector2F::zero;
	labrador::Camera zoom_out_start_camera_ = labrador::Camera::default_camera;
	labrador::Camera zoom_out_finish_camera_ = labrador::Camera::default_camera;
	// set_arena_view; on during PNG export, post-match CRT time-lapse, and Debug time-lapse.
	bool arena_view_ = false;

	LevelState state_ = LevelState::start_countdown;

	// The countdown plays in the picture and ends by pushing through the glass.
	bool intro_countdown_ = false;
	bool glass_in_started_ = false;
	// The opening and the reveal: the monitor, the person, the cursor, the
	// figures' acting and their beats. Null when the match has no intro.
	// Level keeps the state, the flags above and every timer, hands them to
	// it as an OpeningClock, and applies each transition it returns.
	std::unique_ptr<MatchOpening> opening_;

	// What the opening reads of the match this moment (level_intro.cpp).
	OpeningClock opening_clock() const;
	bool intro_showing() const;
	bool reveal_showing() const;
	bool skip_requested() const;
	// Applies the opening's skip: straight to the split-screen countdown.
	void skip_intro();

	// Advance the match state; update() refreshes views after every path returns.
	void update_state(const std::vector<PlayerInputData>& commands,
		float dt, SeatInputFilter* seats, const HorizontalFrame* horizontal = nullptr);
	bool update_state_countdown(float dt);
	void update_state_active(const std::vector<PlayerInputData>& commands,
		float dt, SeatInputFilter* seats, const HorizontalFrame* horizontal);
	void update_state_zoom_out(float dt);
	void update_state_overview(float dt);

	void update_level_logic(const std::vector<PlayerInputData>& commands,
		float dt, SeatInputFilter* seats, const HorizontalFrame* horizontal = nullptr);

	// Give each participant its command, then let the bot driver and `seats`
	// (if any) replace it per participant.
	void apply_player_inputs(
		const std::vector<PlayerInputData>& commands, SeatInputFilter* seats);

	// Update player cameras and submit projectiles produced by their weapons.
	void update_players(float dt);
	// Admits the drops of every grenade (Projectile::take_burst) that retired
	// this tick, after contacts settle and before the shot list follows the scene.
	void burst_projectiles();
	// Routes shooter-side hit/kill confirmation and spawns attacker-coloured
	// elimination paint bursts when a fatal hit eliminates a player.
	void dispatch_combat_events();
	// Each enemy roller whose one-step volume this tick reaches a projectile
	// that takes hits (a planted sprinkler or wall) is spent on it. Swept shots
	// met those in resolve_projectile_movement(), along their path.
	void strike_breakables();
	// Drain a launch-obstructed grenade/ball event into audio and backdrop splats.
	void handle_launch_burst(const LaunchBurstEvent& event);
	// Each shot's swept travel against the targets and this tick's breakables_.
	void resolve_projectile_movement();
	// Every scene end_tick() in Level goes through end_scene_tick(), which keeps
	// projectiles_ in step: retire_projectiles() first prunes it to the shots
	// the end_tick() keeps and appends this tick's, and check_projectiles()
	// then throws std::logic_error, in Debug only, unless it is the scene's
	// projectiles in scene order and, once admitted, the projectile targets
	// are the scene's other collision objects with their cached answers.
	void end_scene_tick();
	void retire_projectiles();
	void check_projectiles() const;
	void refresh_player_cameras();

	// After collision resolution, align each weapon with its corrected player position.
	void update_players_after_resolve();
	void update_idle_drips(float dt);

	// One pane per human during the match, one fullscreen view afterward.
	// Refresh after updates and after resize, before render workers start.
	void refresh_views();

	// The HUD, the dividers and the debug text, over one pane.
	// Runs on the worker that owns that view.
	void draw_player_overlay(int view_index, labrador::DrawList& list) const;
	// Whether the match shows identity badges: its countdown and live play.
	bool identity_showing() const;
	// Makes the labels on first use, then applies overlays_.stations and the
	// current presentation (so tune is live). Main thread, between updates.
	void refresh_station_labels();

	// The countdown's number, and its cards while it counts: the beat's age
	// from the match clock, drawn by cards_.
	void draw_countdown_text(labrador::DrawList& draw_list) const;

	float zoom_out_camera_ratio() const;

	void stop_player_sounds();
	void stop_live_play_effects();

	int count_projectiles() const;

	// Build countdown text and cameras before the first frame is drawn.
	void build_opening_frame();
};
