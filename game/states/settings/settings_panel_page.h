#pragma once

#include "engine/ui/widget.h"
#include "game/states/menu_page.h"
#include "game/states/menu_panel.h"
#include "game/states/option_row.h"
#include "game/input/input_slots.h"
#include "engine/render/colour.h"
#include "engine/math/shape.h"
#include "engine/math/vector2f.h"

#include <memory>
#include <string>
#include <vector>

// A settings panel: Graphics and Controls / audio (each pushed above Options),
// and the four child pages Controls / audio opens (Pad sticks, Keyboard keys,
// Pad buttons, Profiles). Paused matches reach all of them via Pause -> Options.
// Each is pushed with no result, so its only way out is MenuPage::pop_page(),
// as for Back; leaving one never resumes a paused match. A non-negative opening
// slot is the pause owner's input slot; -1 allows the main menu's any-device
// navigation. All six draw on the same paper card from controls_settings.
class SettingsPanelPage : public MenuPage
{
public:
	SettingsPanelPage(MenuContext* context, int opening_slot);
	~SettingsPanelPage() override = default;
	void init() override = 0;
	bool covers_screen() const override { return true; }
	// Closes like Back.
	bool debug_dismiss(bool leaving_match) override;
protected:
	void update_page(float dt) override = 0;
	// The paper draws its own focus card.
	bool shows_focus_backing() const override { return false; }

	const ControlsSettingsPresentation& panel_look() const;

	// The input slot that opened the page, or -1 for any device.
	int opening_slot() const;
	// The opening slot's input as menu_input_for_owner reads it.
	ProcessedMenuInput opening_slot_input(const std::vector<ProcessedMenuInput>& inputs) const;
	// Filtered menu inputs: only the opening slot when paused, all devices otherwise.
	std::vector<ProcessedMenuInput> owner_inputs() const;
	// Physical pad device currently driving logical `slot`, or -1 when another
	// paused seat reclaimed that port (so unseated logical slots never alias it).
	int paused_device_slot(int slot) const;
	// Opening pad slot, or first connected participating pad (then unowned) when
	// opened from keyboard/main menu, else slot 0.
	int initial_pad_slot() const;

	// The menu style with the panel's item font.
	MenuStyle panel_style() const;
	// Shared focus ink styling across all six settings panels (including disabled ink).
	void init_panel_focus();
	// Lays widgets out on the panel's grid and builds the full-screen
	// background, the centred paper card and the two widget trees holding them.
	// `style` is panel_style(), with whatever the page changed.
	void build_panel(const MenuStyle& style);
	// Adjusts the focused OptionRow (unless `skip` or disabled); plays focus press
	// and returns the row only when its displayed value changed.
	const OptionRow* adjust_focused_option(labrador::Direction direction, const OptionRow* skip = nullptr);
	// Updates the shared status line using warning or normal focus ink and fits it.
	void set_status(const std::wstring& value, bool warning = false);
	// Adds a text widget owned by this page to the text tree, in the panel's
	// ink unless a colour is given.
	labrador::UiText* add_text(const char* name, const std::wstring& value,
		const std::string& font, const labrador::Vector2F& position);
	labrador::UiText* add_text(const char* name, const std::wstring& value,
		const std::string& font, const labrador::Vector2F& position, const labrador::Colour& colour);
	// Scales `widget` down, never up, to fit `available`.
	static void fit_text(labrador::UiText& widget, const labrador::RectangleF& available);
	// The status line's box: from controls_settings.status_position to the
	// paper's padded right edge and down to the footer.
	labrador::RectangleF status_limit(const MenuStyle& style) const;

	std::unique_ptr<labrador::UiTexture> background_;
	std::unique_ptr<MenuPaperArtwork> paper_;
	std::vector<std::unique_ptr<labrador::UiText>> text_widgets_;
	labrador::UiText* status_ = nullptr;
	labrador::RectangleF status_limit_;
private:
	int opening_slot_ = -1;
};
