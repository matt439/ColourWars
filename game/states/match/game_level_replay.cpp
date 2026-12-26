#include "game/pch.h"
#include "game/states/match/game_states.h"
#include "game/config/sound_groups.h"
#include <algorithm>
#include <chrono>

using namespace labrador;

// The end-of-round instant replay (ROAD#19). The round's tape (game/match/round_tape.h)
// holds the seed its level was built from and every seat's input on every
// logic step, so the replay is the same round built again: the level is
// rebuilt, its earlier steps run with the screen showing them at speed and
// the sound groups silent, and its last seconds play at the normal rate. Any
// confirm, back or pause press ends it early. Afterwards the End menu opens
// again over the replay's last frame, which is the moment time ran out.
//
// The Debug time-lapse (`replay.timelapse`, docs/debug-console.md; no banner,
// Debug-only stills) and the shipping post-match CRT time-lapse (REV#48; shows
// the replay banner, armed in both Debug and Release) reuse the same replay
// armed with a speed: it plays the whole tape from its first step, that many
// taped steps a frame, silent, in Level's arena view (one camera on the stage's
// overview, no HUD).

namespace
{
	// Wall time the hidden steps may take per frame: a whole round costs
	// tens of milliseconds a second of play in Release, so a long one
	// prepares in about a second while the screen keeps drawing.
	constexpr std::chrono::milliseconds preparation_budget{ 12 };
	constexpr std::chrono::milliseconds timelapse_budget{ 12 };
}

void GameLevel::start_replay()
{
	this->stop_rumble();
	this->menu_context_->cancel_music_exit();
	this->results_audio_.reset();
	this->suspension_.countdown().cancel();
	this->resume_audio_->stop();
	// As build_and_enter_level: the old level's destructor stops the shared
	// bank's music, so it goes before the replay's starts.
	this->post_match_finished_level_.reset();
	this->level_.reset();
	// The hidden steps start voices too; nothing is heard until the shown ones.
	PlaySettings silent = this->data()->settings_session()->play_settings();
	silent.music_volume = 0;
	silent.sfx_volume = 0;
	sound_groups::apply(*this->data()->audio_resources(), silent);

	// The round's own setup: a re-pick page may have changed settings_ and
	// been backed out of.
	const MatchSetup& round = this->tape_.settings();
	this->data()->viewport_manager()->set_layout(round.screen_layout());
	// The tape starts at the first step of play, which needs no intro. The
	// round's seed and palette preference rebuild its colours: the save's
	// may have changed since, as Paused Options keeps a built arena.
	this->level_ = this->level_builder_->build_level(round, this->round_palette_,
		OpeningMode::off, MatchRandom(this->tape_.seed()), this->start_ == MatchStart::menu);
	this->level_->set_keyboard(this->data()->keyboard());
	this->level_->set_pad_devices(round.pad_devices());
	this->level_->set_profile_names(this->worn_profile_names());
	this->level_->set_player_cheats(this->tape_.damage_immune(), this->tape_.infinite_ammo());
	this->level_->start_without_countdown();
	this->replay_player_ = std::make_unique<RoundTapePlayer>(&this->tape_, 0);
	this->replay_first_ = this->timelapse_speed_ > 0 ? 0 :
		this->tape_.step_before_end(this->data()->tuning()->match().replay);
	this->level_->set_arena_view(this->timelapse_speed_ > 0);
	this->replay_phase_ = ReplayPhase::preparing;
	if (this->timelapse_speed_ == 0 && this->replay_first_ == 0 && !this->replay_player_->finished())
	{
		// Leave start_countdown immediately on short rounds so opening cards do not flash.
		this->step_replay();
	}
	this->menu_input_->reset_actions();
	const SuspensionGate gate = this->gate();
	if (!gate.focused || gate.clock_paused) { this->level_->pause_audio(); }
	this->sync_rumble(gate);
	this->data()->application()->reset_elapsed_time();
}

void GameLevel::start_post_match_timelapse()
{
	this->stop_rumble();
	this->menu_context_->cancel_music_exit();
	this->results_audio_.reset();
	this->suspension_.countdown().cancel();
	this->resume_audio_->stop();
	// Preserve the completed level so skipping the timelapse restores its exact
	// final state without discarding finished paint or simulation data.
	if (this->level_ != nullptr)
	{
		this->level_->pause_audio();
		this->post_match_finished_level_ = std::move(this->level_);
	}

	PlaySettings silent = this->data()->settings_session()->play_settings();
	silent.music_volume = 0;
	silent.sfx_volume = 0;
	sound_groups::apply(*this->data()->audio_resources(), silent);

	const MatchSetup& round = this->tape_.settings();
	this->data()->viewport_manager()->set_layout(round.screen_layout());
	// Keep the round's OpeningMode so the CRT reveal seamlessly follows the
	// 4-second whole-arena time-lapse with the exact same persona and arena paint.
	this->level_ = this->level_builder_->build_level(round, this->round_palette_,
		this->round_opening_, MatchRandom(this->tape_.seed()), this->start_ == MatchStart::menu);
	this->level_->set_pad_devices(round.pad_devices());
	this->level_->set_profile_names(this->worn_profile_names());
	this->level_->set_player_cheats(this->tape_.damage_immune(), this->tape_.infinite_ammo());
	this->level_->start_for_timelapse();
	this->level_->set_arena_view(true);

	this->replay_player_ = std::make_unique<RoundTapePlayer>(&this->tape_, 0);
	this->replay_first_ = 0;
	// Target ~4.0 seconds at 60 FPS (240 frames) regardless of match duration.
	this->timelapse_speed_ = std::clamp((this->tape_.steps() + 239) / 240, 1, 64);
	this->post_match_timelapse_ = true;
	this->post_match_timelapse_elapsed_ = 0.0f;
	this->replay_phase_ = ReplayPhase::playing;
	this->menu_input_->reset_actions();
	const SuspensionGate gate = this->gate();
	if (!gate.focused) { this->level_->pause_audio(); }
	this->sync_rumble(gate);
	this->data()->application()->reset_elapsed_time();
}

void GameLevel::finish_post_match_timelapse(bool skipped)
{
	if (skipped)
	{
		// Destroy the timelapse level and silence the restored finished level
		// before end_replay() unmutes sound groups.
		this->level_.reset();
		if (this->post_match_finished_level_ != nullptr)
		{
			this->level_ = std::move(this->post_match_finished_level_);
			this->level_->refresh_layout();
			this->level_->finish_immediately();
		}
		this->end_replay();
		this->menu_input_->reset_actions();
		this->data()->application()->reset_elapsed_time();
		this->open_results_menu_with(this->post_match_end_info_, this->post_match_revealed_);
		return;
	}
	// Destroy the saved round and silence timelapse voices before end_replay()
	// clears arena_view and unmutes sound groups.
	this->post_match_finished_level_.reset();
	if (this->level_ != nullptr)
	{
		this->level_->enter_reveal_now(this->post_match_end_info_);
	}
	this->end_replay();
	this->menu_input_->reset_actions();
	this->data()->application()->reset_elapsed_time();
}

bool GameLevel::update_replay(float dt, const SuspensionGate& gate)
{
	if (this->replay_phase_ == ReplayPhase::none) { return false; }
	this->update_music(dt, gate);
	if (this->post_match_timelapse_ && dt > 0.0f && std::isfinite(dt))
	{
		this->post_match_timelapse_elapsed_ += dt;
	}
	if (gate.focused)
	{
		const bool can_skip = !this->post_match_timelapse_ || this->post_match_timelapse_elapsed_ >= 0.35f;
		bool skip_pressed = false;
		if (can_skip && this->post_match_timelapse_ &&
			(this->data()->keyboard()->pressed(Key::space) ||
				this->data()->keyboard()->pressed(Key::enter)))
		{
			skip_pressed = true;
		}
		for (const ProcessedMenuInput& input : this->menu_input_->menu_inputs())
		{
			if (can_skip && (input.action == MenuInputAction::proceed ||
				input.action == MenuInputAction::back ||
				input.action == MenuInputAction::pause))
			{
				skip_pressed = true;
				break;
			}
		}
		if (skip_pressed)
		{
			if (this->post_match_timelapse_) { this->finish_post_match_timelapse(true); }
			else { this->finish_replay(); }
			return true;
		}
	}
	if (!(dt > 0.0f) || !std::isfinite(dt)) { return true; }

	if (this->replay_phase_ == ReplayPhase::preparing)
	{
		const auto deadline = std::chrono::steady_clock::now() + preparation_budget;
		while (this->replay_player_->step() < this->replay_first_ &&
			std::chrono::steady_clock::now() < deadline)
		{
			this->step_replay();
		}
		if (this->replay_player_->step() >= this->replay_first_)
		{
			this->replay_phase_ = ReplayPhase::playing;
			// A time-lapse stays silent: its steps run many to a frame.
			if (this->timelapse_speed_ == 0)
			{
				const SuspensionGate current_gate = this->gate();
				if (current_gate.focused && !current_gate.clock_paused)
				{
					sound_groups::apply(*this->data()->audio_resources(),
						this->data()->settings_session()->play_settings());
					this->sync_audio_groups(true);
					this->level_->resume();
				}
				else
				{
					this->level_->pause_audio();
				}
				this->level_->emphasise_players();
			}
		}
		// The budget was spent on the replay, not on time the round must catch up.
		this->data()->application()->reset_elapsed_time();
		return true;
	}

	// One taped step per fixed step: the replay runs at the round's own rate.
	// A time-lapse (Debug `replay.timelapse` or shipping post-match) runs its
	// speed's worth; the shipping post-match time-lapse caps each burst to a
	// frame budget and discards catch-up time so StepTimer never spirals.
	const int steps = std::max(1, this->timelapse_speed_);
	if (this->post_match_timelapse_)
	{
		const auto deadline = std::chrono::steady_clock::now() + timelapse_budget;
		bool over_budget = false;
		for (int run = 0; run < steps && !this->replay_player_->finished(); ++run)
		{
			if (run > 0 && std::chrono::steady_clock::now() >= deadline)
			{
				over_budget = true;
				break;
			}
			this->step_replay();
		}
		if (over_budget || std::chrono::steady_clock::now() >= deadline)
		{
			this->data()->application()->reset_elapsed_time();
		}
	}
	else
	{
		for (int run = 0; run < steps && !this->replay_player_->finished(); ++run)
		{
			this->step_replay();
		}
		if (this->timelapse_speed_ > 0)
		{
			this->data()->debug().timelapse_frame(*this, this->replay_player_->step(), this->tape_.steps());
		}
	}
	if (this->replay_player_->finished())
	{
		if (this->post_match_timelapse_) { this->finish_post_match_timelapse(false); }
		else { this->finish_replay(); }
	}
	return true;
}

void GameLevel::step_replay()
{
	const int step = this->replay_player_->step();
	this->tape_.apply_gaps(*this->level_, step);
	// Every seat's input comes from RoundTapePlayer::filter_seats(), so pass a
	// reusable placeholder vector instead of calling seat_commands() (which
	// rebuilds layouts and views needlessly on every fast-forward step).
	const std::size_t seats = this->tape_.settings().player_count();
	if (this->replay_empty_seats_.size() != seats)
	{
		this->replay_empty_seats_.assign(seats, PlayerInputData{});
	}
	this->level_->update(this->replay_empty_seats_, this->tape_.dt(step),
		this->replay_player_.get());
	this->level_->clear_rumble_events();
}

void GameLevel::finish_replay()
{
	this->end_replay();
	// Back to the End menu, with the results' coda again.
	this->results_audio_ = std::make_unique<ResultsAudio>(this->data()->audio_resources(),
		&this->data()->settings_session()->play_settings(), *this->data()->presentation());
	const SuspensionGate gate = this->gate();
	if (gate.clock_paused || !gate.focused)
	{
		this->results_audio_->suspend();
	}
	this->menu_input_->reset_actions();
	this->open_end_menu();
}

void GameLevel::end_replay()
{
	// A time-lapse is armed for one viewing; the next Watch Replay is the
	// shipping one.
	this->timelapse_speed_ = 0;
	this->post_match_timelapse_ = false;
	this->post_match_timelapse_elapsed_ = 0.0f;
	if (this->replay_phase_ == ReplayPhase::none) { return; }
	this->replay_phase_ = ReplayPhase::none;
	this->replay_player_.reset();
	// A build ends a replay with its level already gone.
	if (this->level_ != nullptr) { this->level_->set_arena_view(false); }
	sound_groups::apply(*this->data()->audio_resources(), this->data()->settings_session()->play_settings());
	this->sync_audio_groups(this->gate().focused);
}

bool GameLevel::replay_silenced() const noexcept
{
	return this->replay_phase_ == ReplayPhase::preparing ||
		(this->replay_phase_ != ReplayPhase::none && this->timelapse_speed_ > 0);
}

void GameLevel::sync_audio_groups(bool focused) const
{
	this->data()->debug().sync_background_audio(focused);
	if (this->replay_silenced())
	{
		PlaySettings silent = this->data()->settings_session()->play_settings();
		silent.music_volume = 0;
		silent.sfx_volume = 0;
		sound_groups::apply(*this->data()->audio_resources(), silent);
	}
}

void GameLevel::suspend_level()
{
	if (this->replay_phase_ != ReplayPhase::none)
	{
		// The replay's players keep their jump state, as they did in the round.
		this->level_->pause_audio();
		return;
	}
	this->level_suspended_ = true;
	this->tape_.record_suspend();
	this->level_->suspend();
}
