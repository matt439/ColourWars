#pragma once

#include <optional>
#include <string>
#include <vector>
#include "engine/render/screen_layout.h"
#include "game/objects/player_team.h"
#include "game/objects/level/stage.h"
#include "game/objects/sub_type.h"
#include "game/objects/weapon_type.h"
#include "game/match/player_control.h"
#include "game/save/save_section.h"
#include "game/match/series_stage_rule.h"
#include "game/contracts/match_variant.h"

class MatchSetup;

// A seat's resolved choices, without a device claim or confirmation state.
struct LastMatchPlayer
{
	PlayerTeam team = PlayerTeam::none;
	WeaponType weapon = WeaponType::sprayer;
	PlayerController controller = PlayerController::human;
	// Only bots have a difficulty; human entries use the canonical Normal value.
	BotDifficulty difficulty = BotDifficulty::normal;
	// handicaps::valid, humans and bots alike; 0 is none.
	int handicap = 0;
	// The resolved sub (ROAD#11): Weapon Select's Random is drawn before capture.
	SubType sub = SubType::grenade;
};

// Preferences from one normally started match, independent of its progress.
// The players array is also the player count. An absent Save section, rather
// than an empty setup, represents a user who has not remembered a match yet.
struct LastMatchSetup
{
	std::vector<LastMatchPlayer> players;
	std::string stage;
	labrador::ScreenLayout layout = labrador::ScreenLayout::one_player;
	std::optional<float> duration;
	int best_of = 1;
	// Kept for single matches too, so the Mode page shows what was last chosen.
	SeriesStageRule stage_rule = default_series_stage_rule;
	MatchVariant variant = MatchVariant::standard;

	// Rejects unresolved or invalid choices; input claims are neither required
	// nor copied. The caller establishes that this was a normal user start.
	static LastMatchSetup capture(const MatchSetup& settings);
	// Returns fresh, unclaimed human seats and retains device-less bot seats.
	// A removed stage uses the first registered
	// stage, including arenas excluded from Random. An empty list is invalid.
	MatchSetup restore(const StageList& stages) const;
	// Repairs recoverable saved fields without randomness. Counts outside 1-4
	// cannot form a setup and throw invalid_argument. An empty stage is left for
	// restore(), which has the current catalogue needed to choose a fallback.
	LastMatchSetup normalised() const;
	// For new captures and writes: require resolved choices, not field recovery.
	void validate() const;
};

// "last_match": { "players": [ { "team": "a", "weapon": "sprayer",
// "controller": "human", "difficulty": "normal", "handicap": 1, "sub": "wall" } ],
// "stage": "...", "layout": "one_player", "best_of": 1, "duration": ...,
// "stage_rule": "rotate", "variant": "endless_paint" }.
// Default duration is represented by omitting duration. Invalid whole sections
// or counts reset to absent; recoverable fields are normalised independently.
// Legacy seats without controller/difficulty are human/Normal. Handicap is
// written only when a seat has one; absent or invalid is none. The series
// stage rule (save version 5) is written only when it is not the default,
// Rotate; absent or unknown is Rotate, so Same is written explicitly. P1 is human,
// and the layout follows the number of humans rather than all participants.
// The variant (save version 7) is omitted for Standard; absent, malformed or
// unknown is Standard, preserving the way older saved matches played. A
// seat's sub (save version 8) is omitted for the grenade; absent or unknown is
// the grenade, the sub every match had before it could be chosen.
class LastMatchSetupSection final : public SaveSection
{
public:
	const char* key() const override { return "last_match"; }
	void reset(SaveData& data) const override;
	void read(const labrador::JsonValue& root, SaveData& data) const override;
	void write(SaveWriter& writer, const SaveData& data) const override;
};
