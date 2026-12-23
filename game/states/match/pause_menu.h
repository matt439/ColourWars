#pragma once

#include "game/states/match/pause_menu_action.h"
#include "engine/ui/widget.h"
#include "game/states/menu_page.h"
#include "game/objects/level/slot_input.h"
#include "game/input/input_slots.h"
#include "game/objects/sub_type.h"
#include "game/objects/weapon_type.h"

#include <optional>


class DebugDirector;

// Whether an input slot belongs to the match, including keyboard/mouse.
// SeatSetup::num is the device slot; its roster index is the view.
bool match_owns_input_slot(const MatchSetup& settings, int slot);

// A pad the match waits for: a pad slot that is not connected and whose seat
// the developer tools do not drive (a Debug bot or replay; never in Release).
// The one rule behind the missing-pad pause, the pause page's "Controller
// lost" and the restart confirmation's fallback.
bool pad_seat_missing(const MatchSetup& settings, int slot,
	const labrador::Gamepads& gamepads, const DebugDirector& debug);
int disconnected_player_slot(const MatchSetup& settings,
	const labrador::Gamepads& gamepads, const DebugDirector& debug);

// ROAD#4. The pad backend cannot tell a controller that came back in another slot from
// a spare one, so the press is the claim: while the match waits, Start on a
// pad that no seat reads takes the first missing seat in roster order
// (missing_seats has a bit per roster index). Returns that seat's input slot,
// or -1 with the settings unchanged.
int reclaim_missing_seat(MatchSetup& settings,
	const std::vector<ProcessedMenuInput>& inputs, unsigned int missing_seats);

// Over the intro, Start (Escape) skips it rather than pausing. A press that
// begins while the intro plays is latched for its device slot, and its
// release clears toggle_pause_menu however late it comes: a skip held past
// GO, or a Start held while another button skipped, never opens pause.
void latch_intro_pause(bool intro_playing, std::vector<SlotInput>& player_inputs,
	std::array<bool, input_slots::count>& latched);

// The practice Tool row's step: the next of the concrete primaries to the right
// or left, wrapping at each end. Random is a setup choice, not something to
// hold, so it is never offered.
WeaponType practice_tool_after(WeaponType tool, labrador::Direction direction);
SubType practice_sub_after(SubType sub, labrador::Direction direction);


class PauseMenuPage : public MenuPage
{
public:
	// Retains the input slot that opened the menu for its lifetime. A
	// practice page belongs to untimed solo practice (POL#19).
	PauseMenuPage(MenuContext* context, int player_num, bool practice = false);
	~PauseMenuPage() override = default;
	void init() override = 0;
	void update_page(float dt) override = 0;
	// Resume (or quit, to leave the match) through the PauseMenuAction frame.
	bool debug_dismiss(bool leaving_match) override;
protected:
	const PauseMenuPresentation& look() const;

	std::wstring player_number_text() const;

	int pausing_player() const;
	bool practice() const;

	// Returns an action through the pushed frame, including after page transitions.
	void finish(PauseMenuAction action) const;

	// Reads the opening device, or returns neutral input for an invalid slot.
	// If disconnected, accepts another participant; if none are connected,
	// accepts any device. Resume and Restart require all participants reconnected.
	ProcessedMenuInput pausing_player_input(
		const std::vector<ProcessedMenuInput>& inputs) const;

	enum class ConfirmationType
	{
		restart,
		quit
	};

	MenuSound window_open_sound_;
private:
	int pausing_player_ = -1;
	bool practice_ = false;
};


class PauseMenuInitial final : public PauseMenuPage
{
public:
	// Returning from a confirmation keeps the same pause session. Practice
	// adds Tool and Sub rows under Resume. Left/right chooses, and Select
	// rebuilds the course clean with the chosen loadout where the player stands.
	PauseMenuInitial(MenuContext* context, int player_num, bool opening = true,
		bool practice = false);
	void init() override;
	void update_page(float dt) override;
	void on_resume() override;
private:
	bool opening_ = true;
	void refresh_connections();
	void cycle_loadout(labrador::Direction direction);
	WeaponType tool_choice_ = WeaponType::sprayer;
	SubType sub_choice_ = SubType::grenade;
	bool waiting_for_players_ = false;
	// Bit per roster seat whose pad was missing when the texts were last
	// built. Empty until the first build, so that one always happens.
	std::optional<unsigned int> shown_missing_seats_;
	std::unique_ptr<labrador::UiText> connection_status_ = nullptr;
	std::unique_ptr<labrador::UiTexture> box_ = nullptr;
	std::unique_ptr<labrador::UiText> player_num_ = nullptr;
	std::unique_ptr<labrador::UiText> resume_ = nullptr;
	std::unique_ptr<labrador::UiText> restart_ = nullptr;
	std::unique_ptr<labrador::UiText> quit_ = nullptr;
	std::unique_ptr<labrador::UiText> options_ = nullptr;
	std::unique_ptr<labrador::UiText> tool_ = nullptr;
	std::unique_ptr<labrador::UiText> sub_ = nullptr;
};

class PauseMenuConfirmation final : public PauseMenuPage
{
public:
	PauseMenuConfirmation(MenuContext* context, int player_num,
		ConfirmationType type, bool practice = false);
	void init() override;
	void update_page(float dt) override;
private:
	std::unique_ptr<labrador::UiTexture> box_ = nullptr;
	std::unique_ptr<labrador::UiText> player_num_ = nullptr;
	std::unique_ptr<labrador::UiText> question_ = nullptr;
	std::unique_ptr<labrador::UiText> yes_ = nullptr;
	std::unique_ptr<labrador::UiText> no_ = nullptr;
	ConfirmationType type_ = ConfirmationType::restart;
	std::wstring question_text(ConfirmationType type) const;
};
