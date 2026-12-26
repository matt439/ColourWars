#include "game/pch.h"
#include "game/states/screen_music.h"
#include "game/config/sound_groups.h"

namespace
{
	labrador::MusicStream* try_resolve_music(const labrador::AudioResources* resources, const std::string& name)
	{
		if (resources == nullptr || name.empty()) { return nullptr; }
		try { return resources->music(name); }
		catch (const std::out_of_range&) { return nullptr; }
	}
}

ScreenMusic::ScreenMusic(const std::string& bank, const labrador::AudioResources* resources,
	const PlaySettings* preferences, const PresentationSound& music,
	const MusicMixPresentation& mix, bool loop) :
	colourwars::SoundBankObject(bank, resources), preferences_(preferences), music_(music), mix_(mix),
	stream_(try_resolve_music(resources, music.name)),
	loop_(loop)
{
	if (this->stream_ == nullptr)
	{
		this->effect_ = this->resolve_effect(this->music_.name);
	}
	this->play_voice(loop, 0.0f);
	this->envelope_.fade_to(1.0f, this->mix_.fade_in);
}

ScreenMusic::~ScreenMusic()
{
	this->stop_voice();
}

bool ScreenMusic::voice_audible() const
{
	return this->stream_ != nullptr ? this->stream_->audible() : this->sound_bank()->audible();
}

labrador::SoundState ScreenMusic::voice_state() const
{
	return this->stream_ != nullptr ? this->stream_->state() : this->effect_state(this->effect_);
}

void ScreenMusic::play_voice(bool loop, float volume)
{
	if (this->stream_ != nullptr) { this->stream_->play(loop, volume); return; }
	this->play_effect(this->effect_, loop, volume);
}

void ScreenMusic::stop_voice()
{
	if (this->stream_ != nullptr) { this->stream_->stop(); return; }
	this->stop_effect(this->effect_, true);
}

void ScreenMusic::apply_gain()
{
	const float level = this->music_.volume * this->envelope_.gain();
	if (this->stream_ != nullptr) { this->stream_->set_volume(level); return; }
	this->set_effect_volume(this->effect_, level);
}

void ScreenMusic::update(float dt)
{
	if (dt < 0.0f || !std::isfinite(dt)) { return; }
	if (dt > 0.0f && this->restart_lost_loop()) { return; }
	if (this->voice_state() != labrador::SoundState::playing) { return; }
	this->envelope_.advance(dt);
	this->apply_gain();
	if (this->leaving_ && this->finished()) { this->stop_voice(); }
}

// A looping, staying voice is only stopped by something outside this owner:
// device recovery stops persistent voices without an event (ROAD#36). Play it
// again from silence and fade in. A one-shot coda, an exit and a silent bank
// keep the stopped voice; a paused (suspended) one is not stopped.
bool ScreenMusic::restart_lost_loop()
{
	if (!this->loop_ || this->leaving_ || !this->voice_audible() ||
		this->voice_state() != labrador::SoundState::stopped) { return false; }
	this->envelope_ = MusicEnvelope();
	this->envelope_.fade_to(1.0f, this->mix_.fade_in);
	this->play_voice(true, 0.0f);
	return true;
}

void ScreenMusic::suspend()
{
	if (this->stream_ != nullptr) { this->stream_->pause(); return; }
	this->pause_effect(this->effect_);
}

void ScreenMusic::resume()
{
	this->apply_gain();
	// A naturally finished one-shot and a completed exit stay finished.
	if (this->voice_state() == labrador::SoundState::paused)
	{
		if (this->stream_ != nullptr) { this->stream_->resume(); return; }
		this->resume_effect(this->effect_);
	}
}

void ScreenMusic::fade_out()
{
	this->leaving_ = true;
	this->envelope_.fade_to(0.0f, this->mix_.fade_out);
	if (this->finished()) { this->stop_voice(); }
}

void ScreenMusic::cancel_fade_out()
{
	if (!this->leaving_) { return; }
	this->leaving_ = false;
	this->envelope_.fade_to(1.0f, this->mix_.fade_in);
}

bool ScreenMusic::finished() const
{
	return this->voice_state() == labrador::SoundState::stopped ||
		(this->leaving_ && (this->envelope_.gain() == 0.0f ||
			sound_groups::muted() ||
			this->music_.volume * this->preferences_->music_gain() == 0.0f));
}
