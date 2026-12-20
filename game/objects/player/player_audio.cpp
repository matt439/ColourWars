#include "game/pch.h"
#include "game/objects/player/player.h"

using namespace labrador;

void Player::set_paint_audio(PaintAudio* audio)
{
	this->paint_audio_ = audio;
}

void Player::stop_sounds()
{
	this->primary_->stop_sounds();
	this->stop_redraw_sound();
}

void Player::stop_tool_sounds()
{
	this->primary_->stop_sounds();
}

void Player::add_voices(MatchVoices& voices)
{
	this->primary_->add_voices(voices);
	voices.add(this->redraw_voice_);
}

Player::RedrawVoice::RedrawVoice(const Player* owner,
	const std::string& sound_bank_name, const AudioResources* audio_resources,
	const std::string& effect_name) :
	MatchVoice(sound_bank_name, audio_resources, effect_name),
	owner_(owner)
{
}

bool Player::RedrawVoice::playing() const
{
	return this->playing_;
}

void Player::RedrawVoice::start(float volume)
{
	this->play(true, volume);
	this->playing_ = true;
}

void Player::RedrawVoice::pause()
{
	if (this->playing_ && !this->paused_)
	{
		MatchVoice::pause();
		this->paused_ = true;
	}
}

void Player::RedrawVoice::resume()
{
	if (this->playing_)
	{
		if (!this->owner_->redrawing())
		{
			this->stop();
			return;
		}
		if (this->paused_)
		{
			MatchVoice::resume();
			this->paused_ = false;
		}
	}
}

void Player::RedrawVoice::stop()
{
	if (this->playing_)
	{
		MatchVoice::stop();
		this->playing_ = false;
		this->paused_ = false;
	}
}

bool Player::redrawing() const
{
	return this->state_ == PlayerState::dead && !this->drawn_whole() &&
		this->respawn_redraw_.drawing(this->respawn_progress());
}

float Player::redraw_volume() const
{
	return this->player_tuning().redraw_sounds[this->redraw_index_].volume;
}

void Player::update_redraw_sound(float dt)
{
	// Drawing can be culled or repeated for several views; only a progressing
	// simulation tick starts the pen, and a long tick never catches up a replay.
	if (dt <= 0.0f)
	{
		return;
	}
	if (!this->redrawing())
	{
		this->stop_redraw_sound();
		return;
	}
	if (!this->redraw_voice_.playing())
	{
		this->redraw_voice_.start(this->redraw_volume());
	}
	else
	{
		this->redraw_voice_.set_volume(this->redraw_volume());
	}
}

void Player::stop_redraw_sound()
{
	this->redraw_voice_.stop();
}
