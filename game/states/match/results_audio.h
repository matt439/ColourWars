#pragma once

#include "game/states/screen_music.h"

class Presentation;

// Looping results music voice. GameLevel owns it across both results pages so
// moving to the rematch menu preserves playback without restarting it.
class ResultsAudio : public ScreenMusic
{
public:
	ResultsAudio(const labrador::AudioResources* resources, const PlaySettings* preferences,
		const Presentation& presentation);
};
