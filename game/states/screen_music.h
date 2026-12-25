#pragma once

#include "game/carried/sound_bank_object.h"
#include "game/objects/music_envelope.h"
#include "game/config/play_settings.h"
#include "game/config/presentation/presentation_match.h"
#include "game/config/presentation/presentation_menu.h"

// One screen owner's music voice. Page navigation borrows its clock instead
// of replaying the shared bank instance; an exit waits for silence.
class ScreenMusic : public colourwars::SoundBankObject
{
public:
	ScreenMusic(const std::string& bank, const labrador::AudioResources* resources,
		const PlaySettings* preferences, const PresentationSound& music,
		const MusicMixPresentation& mix, bool loop);
	~ScreenMusic();
	// Owns a playing effect: both copies would stop the same voice.
	ScreenMusic(const ScreenMusic&) = delete;
	ScreenMusic& operator=(const ScreenMusic&) = delete;
	void update(float dt);
	void suspend();
	void resume();
	void fade_out();
	void cancel_fade_out();
	bool finished() const;
private:
	const PlaySettings* preferences_ = nullptr;
	PresentationSound music_;
	MusicMixPresentation mix_;
	labrador::MusicStream* stream_ = nullptr;
	labrador::SoundBank::EffectHandle effect_;
	MusicEnvelope envelope_;
	bool loop_ = false;
	bool leaving_ = false;
	void apply_gain();
	bool restart_lost_loop();
	bool voice_audible() const;
	labrador::SoundState voice_state() const;
	void play_voice(bool loop, float volume);
	void stop_voice();
};
