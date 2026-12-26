#pragma once

#include <array>
#include <string>
#include <optional>
#include <vector>
#include "game/objects/weapon_type.h"
#include "game/match/seat_setup.h"
#include "engine/render/screen_layout.h"
#include "game/input/input_slots.h"
#include "game/match/series_stage_rule.h"
#include "game/match/match_rules.h"
#include "game/contracts/match_variant.h"

// The roster is empty until a player count is chosen, then contains 1 to
// max_players seats (game/match/match_rules.h).
// Human seats are unclaimed (-1) or hold a unique valid device slot. Bots have
// no device and carry their own difficulty. P1 is always the human setup host.
// Only roster operations mutate assignments; snapshots cannot alter the roster.
// The menu assembles it and the level, its bots and the round tape read it; its
// one menu word, the seat label, is player_label in game/states/player_label.h.
class MatchSetup
{
public:
	MatchSetup() = default;
	int best_of() const;
	void set_best_of(int best_of);
	std::optional<float> duration() const;
	// No override uses match.duration from tuning, including live Debug tuning.
	void set_duration(std::optional<float> seconds);
	MatchVariant variant() const;
	void set_variant(MatchVariant variant);
	// Which stage a series' later rounds play; Same unless chosen (ROAD#20).
	SeriesStageRule series_stage_rule() const;
	void set_series_stage_rule(SeriesStageRule rule);
	const std::vector<SeatSetup>& player_settings() const;
	// Preserves retained seats and defaults newly added seats to unclaimed.
	// Rejects counts outside 1-4 without changing the roster or its count.
	void set_player_count(int player_count);
	int player_count() const;
	int human_count() const;
	int bot_count() const;
	// Replacing a human with a bot releases its device. P1 cannot become a bot.
	// Updating an existing bot changes only difficulty; team/weapon stay intact.
	void set_player_bot(int player_index, BotDifficulty difficulty);
	// Replacing a bot leaves an unclaimed human. Existing human claims stay put.
	void set_player_human(int player_index);
	// Registry key for the chosen manifest or accepted user stage; empty until selection.
	void set_stage(const std::string& stage);
	const std::string& stage() const;
	labrador::ScreenLayout screen_layout() const;
	void set_screen_layout(labrador::ScreenLayout screen_layout);

	// Indexed access rejects seats outside the selected roster.
	void set_player_team(int player_index, PlayerTeam team);
	PlayerTeam player_team(int player_index) const;
	// A complete multiplayer roster gets balanced random teams. Changes only
	// team assignments; solo, empty and partly joined rosters are left alone.
	bool shuffle_teams();
	void set_player_weapon(int player_index, WeaponType weapon);
	WeaponType player_weapon(int player_index) const;
	// Throws std::invalid_argument for SubType::count.
	void set_player_sub(int player_index, SubType sub);
	SubType player_sub(int player_index) const;
	// Rejects levels outside handicaps::valid without changing the seat.
	void set_player_handicap(int player_index, int handicap);
	int player_handicap(int player_index) const;

	// Player one chooses the count; everyone else explicitly claims an empty
	// human seat. A disconnected device retains its seat until setup is cancelled.
	// Beginning claims resets human devices while retaining bot choices.
	void begin_input_claims(int initiating_slot);
	bool claim_input_slot(int slot);
	bool release_input_slot(int slot);
	// Bots occupy their seats without claiming a device; all humans must claim.
	bool input_roster_complete() const;
	int player_index_for_slot(int slot) const;

	// A human's stable input slot (SeatSetup::num) keys its preferences
	// and paint credit; bots have no slot and use participant-based paint credit.
	// Roster order identifies participants and their results, independently of
	// human panes. A pad reads device_slot(num), normally num unless a controller
	// returned in another slot and reclaimed the seat (ROAD#4). Claim operations
	// reset device mappings; move_to_device changes only the pad being read.
	int device_slot(int slot) const;
	// device_slot for every pad slot, for readers indexed by input slot.
	std::array<int, input_slots::pad_count> pad_devices() const;
	// The seat whose input arrives on this device, or -1. A seat that moved
	// no longer answers for the slot it left.
	int player_index_for_device(int device) const;
	// Move a human pad seat onto a pad no seat reads. Returns false and
	// changes nothing otherwise; moving back to its own slot is allowed.
	bool move_to_device(int slot, int device);
	// Atomically apply a full pad-device mapping (e.g. reclaimed devices
	// returning from a match). Succeeds without partial writes even on swaps
	// or chained reclaims; returns false if active human pad seats collide or
	// reference an invalid device.
	bool set_pad_devices(const std::array<int, input_slots::pad_count>& devices);

private:
	void reset_devices();

	std::vector<SeatSetup> player_settings_;
	// Per pad input slot, the pad that now drives it; -1 is the slot itself.
	std::array<int, input_slots::pad_count> devices_ = input_slots::per_pad(-1);
	int best_of_ = 1;
	std::optional<float> duration_;
	MatchVariant variant_ = MatchVariant::standard;
	SeriesStageRule series_stage_rule_ = default_series_stage_rule;
	std::string stage_;
	labrador::ScreenLayout screen_layout_ = labrador::ScreenLayout::one_player;
};

// The best-of a Session for this setup plays: solo is always a single match,
// whatever series length the Mode page last held.
int session_rounds(const MatchSetup& settings);
