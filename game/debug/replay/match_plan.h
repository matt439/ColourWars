#pragma once

#include "game/objects/level/stage.h"
#include "game/input/input_slots.h"
#include "game/match/match_setup.h"
#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// A partial match request built by console statements and launch arguments.
// Only the request is stored: device claims and random choices are resolved
// when the plan is applied, after the pads have been polled.
struct MatchRequest
{
	struct WeaponChoice
	{
		int seat = -1; // 0-based; -1 means every seat
		std::string weapon; // a weapon name or "random"
	};

	// `seat <n> team|bot|human|boost|sub [value]`: what the shipping setup
	// chooses per seat. A shipping bot is the seat's controller, unlike a
	// Debug behaviour (`bot`), which only drives a seat's input.
	struct SeatChoice
	{
		enum class Field { team, bot, human, boost, sub };
		int seat = 0; // 0-based
		Field field = Field::team;
		std::string value; // a, b; easy, normal, hard; 0-2; a sub or random; empty for human
	};

	std::optional<std::string> stage; // a stage key, or random/next/prev
	std::optional<int> players;
	std::vector<WeaponChoice> weapons;
	std::vector<SeatChoice> seats;
	bool restart = false;

	// Settings to build verbatim (`play`): the planner claims no device and
	// draws nothing at random. `stage` is set beside it, so every gate that
	// waits for a queued stage starts the match from the menus too.
	std::optional<MatchSetup> exact;
	std::string exact_label;

	bool empty() const;
	std::string describe() const;
	// The request with `restart` cleared: what the debug menu shows as queued,
	// what a drop reports and what a menu's own restart still has to apply.
	MatchRequest without_restart() const;
};

struct MatchPlan
{
	bool ok = false;
	std::string error;
	MatchSetup settings;

	// A new roster, stage or best-of starts a new session; a restart does not.
	bool reset_session = false;
};

// Turns a request into complete MatchSetup. Pure: it takes the stage
// list, which pads are connected and a random source as values, so the
// acceptance case can drive it without a window or a pad.
class MatchPlanner
{
public:
	using ConnectedPads = std::array<bool, input_slots::pad_count>;
	using Random = std::function<unsigned int()>;

	explicit MatchPlanner(const StageList* stages);

	// `current` is the running match's settings, or nullptr when starting a
	// match from the menus (one keyboard/mouse player on the first stage).
	MatchPlan resolve(const MatchSetup* current, const MatchRequest& request,
		const ConnectedPads& pads, const Random& random) const;

	// Human seats take connected pads in slot order, then keyboard/mouse;
	// humans left over are idle dummies (-1), which get neutral input and are
	// never reported as a disconnected pad. With no pad, seat 0 is
	// keyboard/mouse. Shipping bots keep their seats and take no device, and
	// the layout gives a pane to each human. Teams alternate a, b by seat.
	static void assign_devices(MatchSetup& settings, int players,
		const ConnectedPads& pads);
	// assign_devices without the count or the teams: claims devices for the
	// roster's humans and sets the layout.
	static void claim_devices(MatchSetup& settings, const ConnectedPads& pads);

	// Weapon names accepted by "weapon": the six primaries and random.
	static std::vector<std::string> weapon_names();
	static bool weapon_from_name(const std::string& name, WeaponType& weapon);
	static const char* weapon_name(WeaponType weapon);

	// Words accepted by "seat": the fields, then every field's values.
	static std::vector<std::string> seat_fields();
	static std::vector<std::string> seat_values();
	// Parses `field [value]` as typed; an empty error means it is valid.
	static std::string parse_seat_choice(const std::string& field, const std::string& value,
		MatchRequest::SeatChoice& choice);
	static const char* seat_field_name(MatchRequest::SeatChoice::Field field);

	// Validates a stage word now, so a typo fails when typed.
	bool is_stage_word(const std::string& word) const;
	std::vector<std::string> stage_words() const;

private:
	const StageList* stages_ = nullptr;
};
