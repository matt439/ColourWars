#pragma once

#include <cstdint>

#include "game/config/play_settings.h"

#include "game/objects/player/player.h"
#include "game/match/match_setup.h"
#include "game/objects/level/level_loaded_info.h"
#include "game/objects/team_colour.h"
#include "game/objects/weapons/weapon_builder.h"
#include "engine/render/viewport_manager.h"

class Presentation;

class PlayerBuilder
{
public:
	// `tuning` is borrowed and outlives every player this makes.
	PlayerBuilder(const GameTuning* tuning, const Presentation* presentation);

	// Return participants in roster order. Only humans consume panes, in their
	// roster order; input slots are the independent SeatSetup::num. `hand` is
	// the match's (MatchRandom::hand): every figure carries that person's
	// slips. 0, the house hand, draws the authored figure.
	std::vector<std::unique_ptr<Player>> build_players(
		const MatchSetup& settings,
		const LevelLoadedInfo* load_info,
		TeamColour team_colours,
		labrador::RenderResources* render_resources,
		const labrador::AudioResources* audio_resources,
		const PlaySettings* preferences,
		const labrador::ViewportManager* viewport_manager,
		std::uint64_t hand = 0) const;
private:
	const GameTuning* tuning_ = nullptr;
	const Presentation* presentation_ = nullptr;

	std::unique_ptr<WeaponBuilder> weapon_builder_ = nullptr;
};
