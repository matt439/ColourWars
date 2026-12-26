#include "game/pch.h"
#include "game/states/match/game_states.h"
#include "game/config/crt_trial.h"
#include "engine/core/file_path.h"
#include "game/directory_consts.h"
#include "game/save/last_match_setup.h"
#include "game/save/png_capture.h"
#include "game/match/series_stage_rule.h"
#include "game/config/stage_loading.h"
using namespace labrador;

GameMenu::GameMenu(GameData* game_data, UserStageFolder* user_stages) :
	game_data_(game_data), user_stages_(user_stages)
{

}

GameData* GameMenu::data() const
{
	return this->game_data_;
}

void GameMenu::init()
{
	this->menu_input_ = std::make_unique<MenuInput>(this->data()->gamepads(),
		this->data()->keyboard(), this->data()->tuning(), this->data()->mouse());
	this->match_setup_ = std::make_unique<MatchSetup>();
	if (const auto& remembered = this->data()->save()->last_match_setup(); remembered)
	{
		*this->match_setup_ = remembered->restore(*this->data()->stages());
	}
	this->menu_context_ = std::make_unique<MenuContext>(this->data(),
		this->menu_input_.get(), this->match_setup_.get(), static_cast<MenuOwner*>(this));

	this->open_menu(MainMenuScreen::title);
}

// GameMenu owns shared setup state; pages and matches above it handle each frame.
void GameMenu::update(float /*dt*/)
{

}

void GameMenu::draw(Renderer& renderer) const
{
	crt_trial::clear(renderer, this->data()->crt_runtime());
}

void GameMenu::open_menu(MainMenuScreen screen)
{
	const Presentation& look = *this->data()->presentation();
	this->music_ = std::make_unique<ScreenMusic>(look.menu().sound_bank,
		this->data()->audio_resources(), &this->data()->settings_session()->play_settings(),
		look.main_menu().music, look.music_mix(), true);
	if (!this->context()->active()) { this->music_->suspend(); }
	this->menu_input_->reset_actions();
	// The frame retains provenance while pages replace each other during setup.
	this->context()->push<MatchStart>(make_main_menu_page(this->menu_context_.get(), screen),
		[this](const MatchStart& start) { this->start_match(start); });
}

void GameMenu::start_match(MatchStart start)
{
	// Release resolved bank handles before a queued content reload can replace it.
	this->menu_context_->cancel_music_exit();
	this->music_.reset();
	// Keep the menu context and its settings alive beneath the match.
	this->context()->push<MatchReturn>(
		std::make_unique<GameLevel>(this->data(), *this->match_setup_, start),
		[this](const MatchReturn& result) { this->on_match_ended(result); });
}

void GameMenu::on_deactivated()
{
	if (this->music_) { this->music_->suspend(); }
}

void GameMenu::update_menu_music(float dt)
{
	if (!this->music_ || !this->context()->active()) { return; }
	// Only a normal page tick restores playback. Focus returning underneath a
	// developer overlay must not resume a track whose page is still covered.
	if (dt > 0.0f && std::isfinite(dt)) { this->music_->resume(); }
	if (this->menu_context_->music_exit_pending()) { this->music_->fade_out(); }
	this->music_->update(dt);
	if (this->menu_context_->music_exit_pending() && this->music_->finished())
	{
		this->menu_context_->complete_music_exit();
	}
}

void GameMenu::suspend_menu_music()
{
	if (this->music_) { this->music_->suspend(); }
}

void GameMenu::cancel_music_fade_out()
{
	if (this->music_) { this->music_->cancel_fade_out(); }
}

// Only this frame lends the rescan: a match's frame has none, so the stage
// list holds still under a running match or series.
void GameMenu::rescan_stages()
{
	if (this->user_stages_ != nullptr) { this->user_stages_->rescan(); }
}

const UserStageScan* GameMenu::stage_scan() const
{
	return this->user_stages_ != nullptr ? &this->user_stages_->latest_scan() : nullptr;
}

void GameMenu::on_match_ended(const MatchReturn& result)
{
	const auto apply_reclaimed_devices = [&]
	{
		(void)this->match_setup_->set_pad_devices(result.pad_devices);
	};
	switch (result.action)
	{
	case EndMenuAction::change_teams:
		apply_reclaimed_devices();
		this->open_menu(MainMenuScreen::team_select);
		break;
	case EndMenuAction::change_weapons:
		apply_reclaimed_devices();
		this->open_menu(MainMenuScreen::weapon_select);
		break;
	case EndMenuAction::change_level:
		apply_reclaimed_devices();
		this->open_menu(MainMenuScreen::stage_select);
		break;
	case EndMenuAction::exit:
		this->open_menu(MainMenuScreen::home);
		break;
	case EndMenuAction::restart:
	case EndMenuAction::play_chosen_stage:
		// GameLevel normally handles restart without leaving the match.
		this->start_match(MatchStart::developer);
		break;
	case EndMenuAction::watch_replay:
		// GameLevel plays it without leaving the match; never returned here.
		this->open_menu(MainMenuScreen::home);
		break;
	}
}

GameLevel::GameLevel(GameData* game_data, const MatchSetup& settings, MatchStart start) :
	game_data_(game_data), settings_(settings), start_(start),
	session_(session_rounds(settings)),
	rumble_sink_(game_data != nullptr && game_data->gamepads() != nullptr ?
		make_rumble_sink(*game_data->gamepads()) : nullptr)
{
	if (this->rumble_sink_ == nullptr) { throw std::runtime_error("Rumble sink needs the application's gamepads."); }
}

GameLevel::~GameLevel()
{
	// Stop before detaching callbacks or tearing down the Level. The borrowed
	// sink remains alive through this reset and through member unwind.
	this->rumble_.reset();
	if (this->level_ != nullptr) { this->level_->clear_rumble_events(); }
	// Detach debug hooks while level_ is still alive (stop_recording reads debug_level()).
	this->debug_attachment_.reset();
	// Tear down both levels before end_replay() restores sound-group volumes.
	this->post_match_finished_level_.reset();
	this->level_.reset();
	this->end_replay();
	this->layout_restore_.reset();
}

GameData* GameLevel::data() const
{
	return this->game_data_;
}

SuspensionGate GameLevel::gate() const
{
	const DebugDirector& debug = this->data()->debug();
	return { this->context()->active(), debug.match_audio_paused(),
		debug.background_updates_allowed() };
}

void GameLevel::init()
{
	// Restore this layout on every exit through the destructor.
	this->layout_restore_.emplace(*this->data()->viewport_manager());

	this->player_input_ = std::make_unique<PlayerInput>(
		this->data()->gamepads(),
		this->data()->keyboard(),
		this->data()->mouse(),
		this->data()->tuning(), &this->data()->settings_session()->play_settings(),
		&this->data()->settings_session()->input_bindings());
	this->seat_commands_ = std::make_unique<SeatCommandBuilder>(
		this->data()->mouse(), this->data()->viewport_manager());

	this->menu_input_ = std::make_unique<MenuInput>(
		this->data()->gamepads(),
		this->data()->keyboard(), this->data()->tuning(), this->data()->mouse());

	this->menu_context_ = std::make_unique<MenuContext>(this->data(),
		this->menu_input_.get(), &this->settings_, static_cast<MenuOwner*>(this));

	this->level_builder_ = std::make_unique<LevelBuilder>(
		this->data()->viewport_manager(),
		this->data()->render_resources(),
		this->data()->audio_resources(),
		&this->data()->settings_session()->play_settings(),
		this->data()->level_infos(),
		this->data()->tuning(),
		this->data()->presentation(),
		this->data()->resolution_manager(),
		this->data()->thread_pool(),
		this->data()->partitioner(),
		&this->data()->settings_session()->input_bindings(), this->data()->crt_runtime());

	// Content reloaded from the menus is swapped in by the first build.
	this->debug_attachment_.emplace(this->data()->debug(), static_cast<DebugMatchTarget&>(*this));
	this->build_and_enter_level();
	// Remember only a normally confirmed setup, after its first complete build.
	// Later restarts/series rounds use build_and_enter_level without this write.
	const std::vector<SeatSetup>& seats = this->settings_.player_settings();
	if (this->start_ == MatchStart::menu && !this->data()->debug().drives_any_seat())
	{
		// Each worn profile keeps the Boost its seat started with (ROAD#21).
		std::array<int, input_slots::pad_count> boosts = input_slots::per_pad(-1);
		for (const SeatSetup& seat : seats)
		{
			if (seat.controller == PlayerController::human && input_slots::is_pad(seat.num))
			{
				boosts[static_cast<size_t>(seat.num)] = seat.handicap;
			}
		}
		std::ignore = this->data()->settings_session()->remember_profile_boosts_and_save(boosts);
		std::ignore = this->data()->save()->remember_match_setup_and_save(
			LastMatchSetup::capture(this->settings_));
		// This synchronous save is part of entering the match, not elapsed play.
		this->data()->application()->reset_elapsed_time();
	}
}

// LevelBuilder needs the match layout before it builds split-screen dividers.
void GameLevel::build_and_enter_level()
{
	this->data()->debug().sync_background_audio(this->context()->active());
	// No count-in, focus hold or background run crosses into the new level.
	this->suspension_.reset();
	this->rumble_.reset();
	if (this->level_ != nullptr) { this->level_->clear_rumble_events(); }
	this->menu_context_->cancel_music_exit();
	// Stop the old coda before a content reload can replace its bank.
	this->results_audio_.reset();
	this->resume_audio_.reset();
	// Destroy the old level first: its destructor stops music in the shared bank
	// and would otherwise stop the new level's track.
	this->post_match_finished_level_.reset();
	this->level_.reset();
	this->end_replay();
	// Every build - first, restart from a menu, or a debug rebuild - applies
	// content `reload` validated and consumes a queued debug restart; a menu
	// restart also adopts a queued debug plan, so settings_ may change here.
	this->data()->debug().before_level_build(*this);
	// Each round draws its own seed from the running rand() sequence, and its
	// tape keeps it so it can build the same level again (ROAD#19). The build
	// draws only from the MatchRandom made from it (HYG#39). The developer
	// tools may fix it: `seed n`, or the seed a replay was recorded with.
	// Two sequenced draws: the order of an expression's operands is unspecified.
	const unsigned int high = static_cast<unsigned int>(std::rand());
	const unsigned int low = static_cast<unsigned int>(std::rand());
	const MatchRandom random(this->data()->debug().round_seed((high << 15) ^ low));
	// A reload may replace the authored profile. No old pulse or pending event
	// crosses the round boundary; the sink belongs to the containing screen.
	this->rumble_ = std::make_unique<Rumble>(*this->rumble_sink_, this->data()->tuning()->rumble());
	// Panes belong to humans; scoring, spawns and the session use participants.
	this->settings_.set_screen_layout(layout_for_humans(this->settings_.human_count()));
	this->data()->viewport_manager()->
		set_layout(this->settings_.screen_layout());
	// round_opening is the rule; the developer tools may choose otherwise,
	// except for solo, which never has an opening.
	const bool solo = this->settings_.player_count() == 1;
	const OpeningMode chosen = round_opening(solo, this->builds_);
	const OpeningMode opening = solo ? chosen : this->data()->debug().opening_mode(chosen);
	this->round_opening_ = opening;
	this->post_match_timelapse_ = false;
	this->post_match_timelapse_done_ = false;
	this->post_match_timelapse_elapsed_ = 0.0f;
	this->post_match_end_info_ = {};
	this->post_match_revealed_ = false;
	++this->builds_;
	// Untimed practice is what the menus' solo practice reaches on a stage
	// with lessons; a developer start keeps the timed course for testing.
	// A practice session has no replay and can run indefinitely. Clearing here
	// also drops a previous timed round's inputs and suspend/resume gaps.
	this->tape_.clear();
	this->round_palette_ = this->data()->save()->team_palette();
	this->level_ = this->level_builder_->build_level(this->settings_,
		this->round_palette_, opening, random, this->start_ == MatchStart::menu);
	this->player_input_->release_toggles();
	if (!this->level_->practice()) { this->tape_.start(random.seed(), this->settings_); }
	this->data()->debug().after_level_build(*this);
	this->level_->set_keyboard(this->data()->keyboard());
	this->sync_level_pads();
	this->menu_context_->reset_connection_audio();
	this->resume_audio_ = std::make_unique<ResumeAudio>(this->data()->audio_resources(),
		*this->data()->presentation());
	this->series_sound_played_ = false;
	this->level_suspended_ = false;
	if (!this->context()->active()) { this->on_deactivated(); }
	// The build hooks may have changed the director's gate.
	this->sync_rumble(this->gate());

	// Discard loading time so fixed-step updates do not advance the new match
	// to catch up with the time spent building it.
	this->data()->application()->reset_elapsed_time();
}

void GameLevel::sync_level_pads()
{
	this->level_->set_pad_devices(this->settings_.pad_devices());
	this->level_->set_profile_names(this->worn_profile_names());
}

std::array<std::string_view, input_slots::pad_count> GameLevel::worn_profile_names() const
{
	std::array<std::string_view, input_slots::pad_count> names;
	for (int slot = 0; slot < input_slots::pad_count; ++slot)
	{
		names[static_cast<size_t>(slot)] = this->data()->settings_session()->worn_profile_name(slot);
	}
	return names;
}

// Activation reaches covered states too. Returning to a paused window must
// leave the match's voices paused until the menu is also closed.
void GameLevel::on_activated()
{
	const SuspensionGate gate = this->gate();
	if (this->replay_phase_ != ReplayPhase::none)
	{
		this->sync_audio_groups(true);
		if (!gate.clock_paused && !this->replay_silenced())
		{
			this->level_->resume();
		}
		this->sync_rumble(gate);
		return;
	}
	this->sync_audio_groups(true);
	this->suspension_.regain_focus();
	this->level_->clear_rumble_events();
	// Results and End cover this state, but their shared coda follows focus.
	if (this->results_audio_ && !gate.clock_paused)
	{
		this->results_audio_->resume();
	}
	if (this->suspension_.music_ducked() && !gate.clock_paused)
	{
		this->level_->resume_music();
	}
	if (!this->suspension_.covered())
	{
		if (this->suspension_.take_focus_interruption()) { this->begin_resume_countdown(gate); }
		this->level_->emphasise_players();
	}
	if (this->suspension_.audio_may_play(gate))
	{
		this->level_suspended_ = false;
		this->level_->resume();
	}
	this->sync_rumble(gate);
}

void GameLevel::on_deactivated()
{
	const SuspensionGate gate = this->gate();
	// A toggle-fire pad stops on focus loss and needs a fresh press on return.
	this->player_input_->release_toggles();
	if (this->replay_phase_ != ReplayPhase::none)
	{
		// A replay has no pause to come back to; it waits, silent, for focus.
		this->data()->debug().sync_background_audio(false);
		this->stop_rumble();
		this->level_->pause_audio();
		return;
	}
	this->data()->debug().sync_background_audio(false);
	this->stop_rumble();
	if (this->results_audio_) { this->results_audio_->suspend(); }
	if (this->suspension_.lose_focus(gate, this->level_->state() == LevelState::active))
	{
		this->resume_audio_->stop();
		this->level_->pause_audio();
		return;
	}
	this->resume_audio_->stop();
	if (this->level_suspended_ || this->suspension_.covered())
	{
		this->level_->pause_audio();
		return;
	}
	this->suspend_level();
	this->data()->debug().match_suspended(*this);
}

void GameLevel::update(float dt)
{
	SuspensionGate gate = this->gate();
	this->sync_audio_groups(gate.focused);
	this->sync_rumble(gate);
	// Check current focus because a state created in the background has not
	// received a deactivation callback.
	if (!gate.focused)
	{
		this->debug_background_changed();
		if (!this->suspension_.may_run_unfocused(gate)) { return; }
	}
	// An instant replay owns the screen: no console, pause or seat checks.
	if (this->update_replay(dt, gate)) { return; }

	// Console and debug-menu keys, a pending screenshot, F-key binds and
	// queued debug requests, applied while no Level::update is on the call
	// stack. Inert in Release.
	if (this->data()->debug().before_match_update(*this, dt, gate.focused))
	{
		// StateContext defers destruction until this update returns. A hook
		// that just opened an overlay or rebuilt must publish its new gate now.
		this->sync_rumble(this->gate());
		return;
	}
	// The debug hook may have rebuilt the round or changed a driver or the
	// gate: a script can disable its own background mode there.
	gate = this->gate();
	this->data()->debug().sync_background_audio(gate.focused);
	if (!gate.focused && !gate.background_allowed) { return; }
	// Motor time follows this real-time update once, not its 0..4 sim steps.
	this->sync_rumble(gate);
	if (dt > 0.0f && std::isfinite(dt)) { this->rumble_->update(dt); }
	// This clock is outside the debug director's 0..4 simulation steps.
	this->update_music(dt, gate);

	if (this->level_->state() == LevelState::finished)
	{
		this->open_results_menu();
		return;
	}

	std::vector<SlotInput> player_inputs;
	if (gate.focused)
	{
		player_inputs = this->player_input_->player_inputs(this->settings_.pad_devices());
	}
	else
	{
		// A toggle-fire pad stops firing too, and does not resume on return.
		this->player_input_->release_toggles();
		// Neutral physical baseline, then the normal seat filter supplies bots
		// or replay input. Pad presence is checked below, once focused again.
		player_inputs.resize(input_slots::count);
		for (int slot = 0; slot < input_slots::count; ++slot)
		{
			player_inputs[static_cast<size_t>(slot)].connected =
				input_slots::is_keyboard_and_mouse(slot) ||
				this->data()->gamepads()->connected(this->settings_.device_slot(slot));
		}
	}
	// A pad's Back and Start edges consumed by the debug-menu chord reach
	// neither the pause check nor the players' F1 overlay. Inert in Release.
	this->data()->debug().filter_match_inputs(player_inputs);
	// Over the intro or reveal, Start skips instead of opening pause, and that
	// press cannot open pause even if it is released right afterward.
	latch_intro_pause(this->level_->intro_playing() || this->level_->reveal_playing(),
		player_inputs, this->pause_over_intro_);
	this->suspension_.countdown().filter_inputs(player_inputs);

	// Check current presence, not just a disconnect edge: focus loss can hide
	// the edge, and no participant may lose match time while reconnecting.
	// A seat a Debug bot or replay drives never waits for its pad. Only a
	// focused update can tell: the engine reads every pad disconnected while
	// the window is inactive, so a Debug background match checks on return.
	const int missing_slot = gate.focused ? disconnected_player_slot(this->settings_,
		*this->data()->gamepads(), this->data()->debug()) : -1;
	// The pause page may have handed a seat to a returning pad (ROAD#4).
	this->sync_level_pads();
	if (dt > 0.0f && gate.focused)
	{
		this->menu_context_->update_connection_audio();
	}
	if (missing_slot != -1)
	{
		this->open_pause_menu(missing_slot);
		return;
	}

	const int pause_menu_player = this->check_for_pause_input(player_inputs);
	if (pause_menu_player != -1)
	{
		this->open_pause_menu(pause_menu_player);
		return;
	}

	if (this->suspension_.counting_in())
	{
		// A Shoot press during the count is dropped like a Sub press: a latch
		// it started would stay held behind the count's release gate.
		this->player_input_->release_toggles();
		// Enabling background work never consumes a manual/focus resume gate.
		if (!gate.focused) { return; }
		// Do not enter the debug clock, seat filters or Level at all: every
		// simulation timer and cosmetic stays at its completed pre-pause tick.
		if (this->suspension_.countdown().advance(dt))
		{
			this->resume_audio_->stop();
			const SeatCommands resumed = this->seat_commands(player_inputs);
			this->tape_.record_resume(resumed.seats);
			this->level_->prepare_resume(resumed.seats);
			this->data()->debug().match_resumed(*this, resumed.seats);
			this->level_->emphasise_players();
			if (this->suspension_.audio_may_play(gate))
			{
				this->level_suspended_ = false;
				this->level_->resume();
			}
		}
		else if (dt > 0.0f)
		{
			this->resume_audio_->update(this->suspension_.countdown().remaining());
		}
		// Even a long final tick is entirely count-in time, never catch-up play.
		return;
	}

	// One match step, or the debug clock's 0..4 fixed-dt steps with any
	// developer seat filter. Release runs exactly one, with none.
	DebugDirector& debug = this->data()->debug();
	const int steps = debug.match_steps(player_inputs, dt);
	for (int run = 0; run < steps; ++run)
	{
		MatchStep step{ &player_inputs, nullptr };
		if (!debug.before_match_step(*this, run, step)) { break; }
		const LevelState before_state = this->level_->state();
		this->step_match(*step.inputs, dt, step.seats);
		if (!debug.after_match_step(*this)) { break; }
		// Automatically play the 4-second whole-arena turf-war time-lapse when
		// zoom_out hands off to overview on timed multi-player matches.
		if (before_state == LevelState::zoom_out &&
			this->level_->state() == LevelState::overview &&
			!this->post_match_timelapse_done_ &&
			!this->level_->practice() &&
			this->settings_.player_count() > 1 &&
			!this->data()->settings_session()->play_settings().reduce_effects &&
			this->tape_.playable() &&
			this->timelapse_speed_ == 0 &&
			debug.allow_post_match_timelapse())
		{
			this->post_match_timelapse_done_ = true;
			this->post_match_end_info_ = this->level_->level_end_info();
			this->post_match_revealed_ = this->level_->revealed();
			this->start_post_match_timelapse();
			break;
		}
	}
	debug.end_match_steps(*this, steps);
}

void GameLevel::step_match(const std::vector<SlotInput>& inputs, float dt,
	SeatInputFilter* seats)
{
	const SuspensionGate gate = this->gate();
	this->data()->debug().sync_background_audio(gate.focused);
	this->sync_rumble(gate);
	// The recorder always forwards the Debug filter; timed rounds also tape
	// each step's final input. Untimed practice keeps no shipping tape.
	this->tape_recorder_.prepare(seats, dt);
	const SeatCommands commands = this->seat_commands(inputs);
	if (commands.skip_intro)
	{
		this->level_->request_intro_skip();
		this->level_->request_reveal_skip();
	}
	if (gate.focused && this->level_->reveal_playing() &&
		this->data()->debug().allow_reveal_skip())
	{
		if (this->data()->keyboard()->pressed(Key::space) ||
			this->data()->keyboard()->pressed(Key::enter))
		{
			this->level_->request_reveal_skip();
		}
		else
		{
			for (const ProcessedMenuInput& input : this->menu_input_->menu_inputs())
			{
				if (input.action == MenuInputAction::proceed || input.action == MenuInputAction::pause)
				{
					this->level_->request_reveal_skip();
					break;
				}
			}
		}
	}
	const auto alive_before = [&]
	{
		std::array<bool, max_players> alive{};
		for (int i = 0; i < this->level_->player_count() && i < max_players; ++i)
		{
			alive[static_cast<std::size_t>(i)] = this->level_->player(i).state() != PlayerState::dead;
		}
		return alive;
	}();
	this->level_->update(commands.seats, dt, &this->tape_recorder_);
	for (int i = 0; i < this->level_->player_count() && i < max_players; ++i)
	{
		const Player& participant = this->level_->player(i);
		if (alive_before[static_cast<std::size_t>(i)] && participant.state() == PlayerState::dead &&
			!this->level_->is_bot(i))
		{
			this->player_input_->release_toggle(participant.player_num());
		}
	}
	if (!gate.focused) { this->level_->pause_audio(); }
	this->drain_rumble(dt, gate);
}

SeatCommands GameLevel::seat_commands(const std::vector<SlotInput>& inputs)
{
	this->level_->refresh_layout();
	return this->seat_commands_->build(*this->level_, inputs);
}

void GameLevel::draw(Renderer& renderer) const
{
	// The perf overlay's frame starts here. Inert in Release.
	this->data()->debug().begin_match_draw();
	// The cursor marker follows the pointer as this frame shows it.
	const labrador::Mouse& mouse = *this->data()->mouse();
	std::optional<labrador::Vector2F> pointer;
	if (mouse.focused())
	{
		pointer = labrador::Vector2F(static_cast<float>(mouse.state().position.x),
			static_cast<float>(mouse.state().position.y));
	}
	this->level_->set_pointer(pointer);
	// A covered match does not update, but its window can still resize. Prepare
	// its presentation on this thread before Scene::draw starts any workers.
	this->level_->refresh_layout();
	this->level_->set_debug_frame_time(this->data()->debug().frame_time_ms());
	this->level_->draw(renderer);
	if (this->suspension_.counting_in())
	{
		this->level_->draw_resume_countdown(renderer, this->suspension_.countdown().remaining());
	}
	if (this->replay_phase_ != ReplayPhase::none &&
		(this->timelapse_speed_ == 0 || this->post_match_timelapse_))
	{
		this->level_->draw_replay_banner(renderer);
	}
	this->data()->debug().draw_status(renderer);
}

void GameLevel::update_menu_music(float dt)
{
	this->update_music(dt, this->gate());
}

void GameLevel::update_music(float dt, const SuspensionGate& gate)
{
	if (dt < 0.0f || !std::isfinite(dt) || !gate.focused) { return; }
	if (gate.clock_paused)
	{
		// A replay can finish with the developer clock paused. Results/End are
		// still interactive: leaving their suspended coda must not wait on a
		// frozen ramp. Only a normal page drives this context, never its cover.
		if (this->menu_context_->music_exit_pending())
		{
			this->results_audio_.reset();
			this->menu_context_->complete_music_exit();
		}
		return;
	}
	// A developer overlay can cover Results/End without uncovering GameLevel
	// when it closes. Their next normal page tick restores the existing coda.
	if (this->results_audio_)
	{
		if (dt > 0.0f) { this->results_audio_->resume(); }
		if (this->menu_context_->music_exit_pending()) { this->results_audio_->fade_out(); }
		this->results_audio_->update(dt);
	}
	if (this->menu_context_->music_exit_pending() &&
		(!this->results_audio_ || this->results_audio_->finished()))
	{
		this->menu_context_->complete_music_exit();
		return;
	}
	if (this->suspension_.music_ducked())
	{
		// Also recover the quiet voice after a developer clock pause is lifted
		// while a gameplay pause or its count-in still covers simulation.
		this->level_->set_music_ducked(true);
		this->level_->resume_music();
	}
	this->level_->update_music(dt);
}

void GameLevel::on_suspend()
{
	const SuspensionGate gate = this->gate();
	this->suspension_.cover();
	this->stop_rumble();
	this->resume_audio_->stop();
	// Gameplay voices stop here; normal pause retains only quiet arena music.
	this->suspend_level();
	if (this->suspension_.ducked_music_plays(gate))
	{
		this->level_->set_music_ducked(true);
		this->level_->resume_music();
	}
	this->data()->debug().match_suspended(*this);
}

void GameLevel::on_resume()
{
	const SuspensionGate gate = this->gate();
	this->suspension_.uncover();
	if (!gate.focused) { this->debug_background_changed(); }
	this->level_->clear_rumble_events();
	// StateContext uncovers us before delivering the menu's result. Only its
	// Resume result may start a count-in; Restart and Quit take other paths.
	if (this->suspension_.pause_menu_open()) { this->sync_rumble(gate); return; }
	if (this->suspension_.take_focus_interruption()) { this->begin_resume_countdown(gate); }
	this->level_->emphasise_players();
	if (this->suspension_.audio_may_play(gate))
	{
		this->level_suspended_ = false;
		this->level_->resume();
	}
	this->sync_rumble(gate);
}

void GameLevel::open_pause_menu(int player_num)
{
	this->suspension_.open_pause_menu();
	this->stop_rumble();
	this->player_input_->release_toggles();
	this->menu_input_->reset_actions();
	this->context()->push<PauseMenuAction>(
		std::make_unique<PauseMenuInitial>(this->menu_context_.get(),
			player_num, true, this->level_->practice()),
		[this](const PauseMenuAction& action)
		{
			this->on_pause_menu_closed(action);
		});
}

void GameLevel::on_pause_menu_closed(const PauseMenuAction& action)
{
	this->suspension_.close_pause_menu();
	switch (action)
	{
	case PauseMenuAction::resume:
	{
		const SuspensionGate gate = this->gate();
		this->begin_resume_countdown(gate);
		if (this->suspension_.audio_may_play(gate))
		{
			this->level_suspended_ = false;
			this->level_->resume();
		}
		break;
	}
	case PauseMenuAction::restart:
		this->build_and_enter_level();
		break;
	case PauseMenuAction::quit:
		this->leave_match(EndMenuAction::exit);
		break;
	case PauseMenuAction::change_loadout:
	{
		// The page wrote the choice into settings_. The rebuild cleans the
		// paint; a living player keeps their place and goes straight to GO.
		const std::optional<labrador::Vector2F> place = this->level_->loadout_change_place();
		this->build_and_enter_level();
		this->level_->enter_after_loadout_change(place);
		break;
	}
	}
}

void GameLevel::begin_resume_countdown(const SuspensionGate& gate)
{
	this->stop_rumble();
	if (!this->suspension_.begin_count_in(this->level_->state() == LevelState::active,
		this->data()->presentation()->pause_menu().resume_countdown)) { return; }
	this->resume_audio_->stop();
	this->suspend_level();
	this->level_->emphasise_players();
	this->level_->set_music_ducked(true);
	if (gate.focused && !gate.clock_paused)
	{
		this->level_->resume_music();
	}
}

const Level& GameLevel::level() const { return *this->level_; }
const Session& GameLevel::session() const { return this->session_; }
float GameLevel::resume_remaining() const { return this->suspension_.countdown().remaining(); }

void GameLevel::open_results_menu()
{
	this->open_results_menu_with(this->level_->level_end_info(), this->level_->revealed());
}

void GameLevel::open_results_menu_with(const LevelEndInfo& result, bool revealed)
{
	this->stop_rumble();
	this->session_.finish_round(result);
	// Every finished round counts toward its stage's record, unless a Debug
	// bot or replay played a seat (never in Release).
	RecordOutcome record;
	if (!this->data()->debug().drives_any_seat())
	{
		record = this->data()->save()->record_result_and_save(this->settings_.stage(), result);
	}
	this->results_audio_ = std::make_unique<ResultsAudio>(this->data()->audio_resources(),
		&this->data()->settings_session()->play_settings(), *this->data()->presentation());
	const SuspensionGate gate = this->gate();
	if (gate.clock_paused || !gate.focused) { this->results_audio_->suspend(); }
	this->player_input_->release_toggles();
	this->menu_input_->reset_actions();
	this->context()->push(
		std::make_unique<ResultsMenuInitial>(this->menu_context_.get(),
			result, this->session_, revealed, record,
			[this] { return this->save_finished_arena(); }),
		[this]() { this->open_end_menu(); });
}

bool GameLevel::save_finished_arena()
{
	Application& application = *this->data()->application();
	bool saved = false;
	try
	{
		// Draw the finished arena by itself, outside the menu stack.
		this->level_->refresh_layout();
		const ScreenCapture image = capture_frame(*application.renderer(),
			[this](Renderer& renderer) { this->level_->draw_arena(renderer); });
		const std::string name = "colourwars-arena-" +
			capture_file_timestamp(std::chrono::system_clock::now()) + "-" +
			std::to_string(GetCurrentProcessId()) + ".png";
		const std::filesystem::path output =
			path_from_utf8(directory_consts::screenshot_directory()) / name;
		std::string error;
		saved = write_png(output, image, error, PngWriteMode::new_file);
		if (!saved) { std::fprintf(stderr, "Arena capture: %s\n", error.c_str()); }
	}
	catch (const std::exception& error)
	{
		std::fprintf(stderr, "Arena capture: %s\n", error.what());
	}
	application.reset_elapsed_time();
	return saved;
}

void GameLevel::open_end_menu()
{
	const bool play_series_sound = this->session_.is_series() && this->session_.complete() &&
		!this->series_sound_played_;
	if (play_series_sound) { this->series_sound_played_ = true; }
	this->context()->push<EndMenuAction>(
		std::make_unique<EndMenuInitial>(this->menu_context_.get(), this->session_,
			offers_watch_replay(this->tape_, *this->level_), play_series_sound),
		[this](const EndMenuAction& action)
		{
			this->on_end_menu_closed(action);
		});
}

void GameLevel::on_end_menu_closed(const EndMenuAction& action)
{
	if (action == EndMenuAction::watch_replay)
	{
		this->start_replay();
		return;
	}
	if (action == EndMenuAction::restart || action == EndMenuAction::play_chosen_stage)
	{
		// Decided on the finished round, before the ledger moves on.
		this->settings_.set_stage(series_next_stage(this->settings_, *this->data()->stages(),
			this->session_, action == EndMenuAction::play_chosen_stage));
		this->session_ = next_session(this->session_, session_rounds(this->settings_));
		this->build_and_enter_level();
		return;
	}

	// The persistent GameMenu opens the requested setup page.
	this->leave_match(action);
}

void GameLevel::leave_match(EndMenuAction action)
{
	this->stop_rumble();
	if (this->replay_phase_ != ReplayPhase::none && this->level_ != nullptr)
	{
		this->level_->pause_audio();
	}
	this->post_match_finished_level_.reset();
	this->menu_context_->cancel_music_exit();
	this->context()->pop(GameMenu::MatchReturn{ action, this->settings_.pad_devices() });
}

int GameLevel::check_for_pause_input(
	const std::vector<SlotInput>& player_inputs) const
{
	for (int i = 0; i < static_cast<int>(player_inputs.size()); i++)
	{
		if (player_inputs[i].toggle_pause_menu &&
			match_owns_input_slot(this->settings_, i))
		{
			return i;
		}
	}
	return -1;
}
