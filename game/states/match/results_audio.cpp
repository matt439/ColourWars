#include "game/pch.h"
#include "game/states/match/results_audio.h"
#include "game/config/presentation/presentation.h"

ResultsAudio::ResultsAudio(const labrador::AudioResources* resources,
	const PlaySettings* preferences, const Presentation& presentation) :
	ScreenMusic(presentation.menu().sound_bank, resources, preferences,
		presentation.results_menu().music, presentation.music_mix(), true)
{
}
