#include "game/pch.h"
#include "game/objects/level/level.h"
#include "game/objects/weapons/blocked_shot_feedback.h"
#include "game/objects/opening/countdown_cards.h"
#include "game/objects/weapons/idle_drip.h"
#include "game/objects/level/match_audio.h"
#include "game/objects/opening/match_opening.h"

using namespace labrador;

// What Level keeps of the opening and the reveal (HYG#40): the state the
// story reads, the skip request and the forwarders. MatchOpening
// (match_opening.cpp) owns the monitor, the person, the beats and the
// figures' acting; Level builds it in level.cpp, adds its views in
// refresh_views and draws it in level_draw.cpp.

OpeningClock Level::opening_clock() const
{
	OpeningClock clock;
	clock.state = this->state_;
	clock.intro_countdown = this->intro_countdown_;
	clock.start_timer = this->start_timer_;
	clock.zoom_ratio = this->zoom_out_camera_ratio();
	return clock;
}

bool Level::intro_showing() const
{
	return MatchOpening::intro_showing(this->opening_clock());
}

bool Level::intro_playing() const
{
	return this->intro_showing();
}

bool Level::reveal_playing() const
{
	return this->state_ == LevelState::zoom_out || this->state_ == LevelState::overview;
}

void Level::start_for_timelapse()
{
	if (this->opening_ != nullptr)
	{
		this->opening_->restore_colours(this->players_);
	}
	this->state_ = LevelState::start_countdown;
	this->intro_countdown_ = false;
	this->countdown_started_ = false;
	this->start_timer_ = 0.0f;
	this->cards_->set_label(L"GO!");
}

void Level::enter_reveal_now(const LevelEndInfo& end_info)
{
	this->state_ = LevelState::overview;
	this->zoom_out_timer_ = 0.0f;
	this->overview_timer_ = this->tuning_->match().overview;
	this->post_match_elapsed_ = 0.0f;
	this->end_sting_pending_ = false;
	this->zoom_out_camera_ = this->zoom_out_finish_camera_;
	this->audio_->stop_arena();
	this->audio_->set_room_tone(false);
	this->audio_->time_up_sound().stop();
	this->audio_->zoom_out_sound().stop();
	this->audio_->countdown_sound().stop();
	this->audio_->go_sound().stop();
	this->audio_->last_ten_sound().stop();
	this->stop_player_sounds();
	for (Player* player : this->players_)
	{
		player->reset_tool_motion();
	}
	if (this->opening_ != nullptr)
	{
		this->opening_->start_reveal(end_info);
	}
	this->refresh_views();
}

void Level::finish_immediately()
{
	this->end_sting_pending_ = false;
	this->audio_->stop_arena();
	this->audio_->set_room_tone(false);
	this->audio_->time_up_sound().stop();
	this->audio_->zoom_out_sound().stop();
	this->audio_->countdown_sound().stop();
	this->audio_->go_sound().stop();
	this->audio_->last_ten_sound().stop();
	this->stop_player_sounds();
	this->blocked_shot_feedback_->clear();
	for (Player* player : this->players_)
	{
		player->reset_tool_motion();
	}
	for (IdleDrip* drip : this->idle_drips_)
	{
		if (drip != nullptr) { drip->clear(); }
	}
	if (this->opening_ != nullptr)
	{
		this->opening_->skip_reveal(this->players_);
	}
	this->state_ = LevelState::finished;
}

bool Level::skip_requested() const
{
	// Anyone in the match: SeatCommandBuilder reads each participant's slot.
	return this->intro_skip_requested_;
}

void Level::skip_intro()
{
	this->opening_->skip(this->players_);
	// Straight to the split-screen countdown, from its start if it had not begun.
	this->state_ = LevelState::start_countdown;
	this->intro_countdown_ = false;
}

bool Level::revealed() const
{
	return this->opening_ != nullptr;
}

bool Level::reveal_showing() const
{
	return this->opening_ != nullptr && MatchOpening::reveal_showing(this->opening_clock());
}
