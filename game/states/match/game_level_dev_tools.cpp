#include "game/pch.h"
#include "game/states/match/game_states.h"

using namespace labrador;

// GameLevel's DebugMatchTarget adapters, which serve only the developer
// tools. The match step they wrap is GameLevel::step_match (game_states.cpp).

const MatchSetup& GameLevel::debug_settings() const
{
	return this->settings_;
}

void GameLevel::debug_rebuild(const MatchSetup& plan, bool reset_session)
{
	this->start_ = MatchStart::developer;
	this->settings_ = plan;
	if (reset_session)
	{
		this->session_ = Session(session_rounds(plan));
	}
	this->build_and_enter_level();
}

void GameLevel::debug_adopt(const MatchSetup& plan, bool reset_session)
{
	this->start_ = MatchStart::developer;
	this->settings_ = plan;
	if (reset_session)
	{
		this->session_ = Session(session_rounds(plan));
	}
}

void GameLevel::debug_leave()
{
	this->leave_match(EndMenuAction::exit);
}

const Level* GameLevel::debug_level() const
{
	return this->level_.get();
}

bool GameLevel::debug_level_finished() const
{
	return this->level_->state() == LevelState::finished;
}

bool GameLevel::debug_round_taped() const
{
	// Recording or recorded, and not spoiled; practice keeps no tape.
	return this->replay_phase_ == ReplayPhase::none && !this->level_->practice() &&
		(this->tape_.started() || this->tape_.playable());
}

bool GameLevel::debug_timelapse_armed() const
{
	return this->timelapse_speed_ > 0 && !this->post_match_timelapse_;
}

bool GameLevel::debug_timelapse_running() const
{
	return this->replay_phase_ != ReplayPhase::none && this->timelapse_speed_ > 0 &&
		!this->post_match_timelapse_;
}

void GameLevel::debug_arm_timelapse(int speed)
{
	this->timelapse_speed_ = std::max(0, speed);
}

void GameLevel::debug_apply_gap(const RoundTape::Gap& gap)
{
	RoundTape::apply_gap(*this->level_, gap);
}

void GameLevel::debug_sync_audio()
{
	const SuspensionGate gate = this->gate();
	this->sync_audio_groups(gate.focused);
	this->sync_rumble(gate);
	if (this->results_audio_)
	{
		if (gate.focused && !gate.clock_paused)
		{
			this->results_audio_->resume();
		}
		else { this->results_audio_->suspend(); }
	}
	if (this->replay_phase_ != ReplayPhase::none)
	{
		if (gate.focused && !gate.clock_paused && !this->replay_silenced())
		{
			this->level_->resume();
		}
		else
		{
			this->level_->pause_audio();
		}
		return;
	}
	if (this->suspension_.audio_may_play(gate))
	{
		this->level_suspended_ = false;
		this->level_->resume();
	}
	else if (this->suspension_.suspends_level(gate))
	{
		if (this->level_suspended_ || this->suspension_.covered())
		{
			this->level_->pause_audio();
		}
		else
		{
			this->suspend_level();
			this->data()->debug().match_suspended(*this);
		}
	}
	else
	{
		// Only the debug clock is paused: no menu or focus loss, so the players
		// keep their jump state and a paused or stepped match (a replay among
		// them) plays out as it would have run.
		this->level_->pause_audio();
	}
}

void GameLevel::debug_background_changed()
{
	const SuspensionGate gate = this->gate();
	if (this->level_ == nullptr || gate.focused) { return; }
	this->data()->debug().sync_background_audio(false);
	this->stop_rumble();
	if (this->results_audio_) { this->results_audio_->suspend(); }
	if (this->resume_audio_) { this->resume_audio_->stop(); }
	switch (this->suspension_.background_changed(gate, this->level_->state() == LevelState::active))
	{
	case MatchSuspension::BackgroundChange::continuing:
		this->level_->pause_audio();
		break;
	case MatchSuspension::BackgroundChange::stopped:
		this->suspend_level();
		this->data()->debug().match_suspended(*this);
		break;
	case MatchSuspension::BackgroundChange::none:
		break;
	}
}

std::vector<std::string> GameLevel::debug_status() const
{
	std::vector<std::string> lines;
	for (int participant = 0; participant < this->level_->player_count(); ++participant)
	{
		const Player& player = this->level_->player(participant);
		const labrador::Vector2F centre = player.center();
		char position[64] = {};
		std::snprintf(position, sizeof(position), "at (%.0f, %.0f) ",
			static_cast<double>(centre.x), static_cast<double>(centre.y));
		lines.push_back(position + player.player_move_state_string() +
			(player.state() == PlayerState::dead ? " dead" : ""));
	}
	return lines;
}

void GameLevel::debug_set_overlays(const LevelOverlays& overlays)
{
	this->level_->set_overlays(overlays);
}

void GameLevel::debug_set_player_text(bool showing)
{
	this->level_->set_players_showing_debug(showing);
}

void GameLevel::debug_set_cheats(bool damage_immune, bool infinite_ammo)
{
	this->tape_.set_cheats(damage_immune, infinite_ammo);
	this->level_->set_player_cheats(damage_immune, infinite_ammo);
}

std::vector<LevelStation> GameLevel::debug_stations() const
{
	return this->data()->level_infos()->get(this->settings_.stage())->stations();
}

// A player moved between steps is a round the tape cannot build again.
bool GameLevel::debug_place(int seat, const labrador::Vector2F& top_left)
{
	const bool placed = this->level_->place_player(seat, top_left);
	if (placed) { this->tape_.spoil(); }
	return placed;
}

bool GameLevel::debug_respawn(int seat)
{
	const bool respawned = this->level_->respawn_player(seat);
	if (respawned) { this->tape_.spoil(); }
	return respawned;
}

bool GameLevel::debug_kill(int seat)
{
	const bool killed = this->level_->kill_player(seat);
	if (killed) { this->tape_.spoil(); }
	return killed;
}

MatchPaint GameLevel::debug_paint() const
{
	const LevelEndInfo info = this->level_->level_end_info();
	MatchPaint paint;
	paint.team_a = info.team_a_area;
	paint.team_b = info.team_b_area;
	paint.total = info.total_area;
	// Convert roster positions to the same owners used by their projectiles.
	for (const SeatSetup& player : this->settings_.player_settings())
	{
		const int owner = paint_owners::index(player.num, static_cast<int>(paint.seats.size()));
		paint.seats.push_back(owner >= 0 ? info.player_areas.at(static_cast<size_t>(owner)) : 0.0f);
	}
	return paint;
}

bool GameLevel::debug_countdown_over() const
{
	return this->level_->match_started();
}

bool GameLevel::debug_perf_ready() const
{
	// A typed capture closes its developer console before sampling. The
	// director checks focus/clock/coverage; this answers the gameplay gates.
	return this->level_->state() == LevelState::active && this->suspension_.live();
}

void GameLevel::debug_set_seat_labels(const std::vector<std::wstring>& labels)
{
	if (this->level_ != nullptr)
	{
		this->level_->set_seat_labels(labels);
	}
}

std::vector<labrador::RectangleF> GameLevel::debug_screen_obstacles() const
{
	return this->level_ != nullptr ? this->level_->opening_cards() :
		std::vector<labrador::RectangleF>();
}
