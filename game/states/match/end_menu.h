#pragma once

#include "game/states/match/end_menu_action.h"
#include "game/match/session.h"
#include "engine/ui/widget.h"
#include "game/states/menu_page.h"

class EndMenuPage : public MenuPage
{
public:
	explicit EndMenuPage(MenuContext* context);
	~EndMenuPage() override = default;
	void init() override = 0;
	void update_page(float dt) override = 0;
	// Continue (the match's build adopts the queued plan and, like the
	// page's own primary action, moves the series on) or exit to the main menu.
	bool debug_dismiss(bool leaving_match) override;
protected:
	const EndMenuPresentation& look() const;

	// Closes this menu and returns the selected action to the match.
	void finish(EndMenuAction action) const;

};

class EndMenuInitial final : public EndMenuPage
{
public:
	// `replay`: the round can be watched again, so Watch Replay is offered
	// under the continuation and the setup actions move down a row.
	explicit EndMenuInitial(MenuContext* context, const Session& session = Session(),
		bool replay = false, bool play_series_sound = true);
	void init() override;
	void update_page(float dt) override;
	// Toward an armed time-lapse: chooses Watch Replay when it is offered.
	bool debug_watch_replay() override;
private:
	Session session_;
	bool replay_ = false;
	bool play_series_sound_ = true;
	std::unique_ptr<labrador::UiTexture> box_ = nullptr;
	std::unique_ptr<labrador::UiText> heading_ = nullptr;
	std::unique_ptr<labrador::UiText> change_teams_ = nullptr;
	std::unique_ptr<labrador::UiText> change_weapons_ = nullptr;
	std::unique_ptr<labrador::UiText> change_level_ = nullptr;
	std::unique_ptr<labrador::UiText> restart_ = nullptr;
	std::unique_ptr<labrador::UiText> watch_replay_ = nullptr;
	std::unique_ptr<labrador::UiText> exit_ = nullptr;
};
