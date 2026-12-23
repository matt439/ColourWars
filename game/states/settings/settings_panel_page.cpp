#include "game/pch.h"
#include "game/states/settings/settings_panel_page.h"
#include "game/objects/terrain/crude_drawing.h"
#include <algorithm>

using namespace labrador;

SettingsPanelPage::SettingsPanelPage(MenuContext* context, int opening_slot) :
	MenuPage(context), opening_slot_(opening_slot)
{
}

bool SettingsPanelPage::debug_dismiss(bool /*leaving_match*/)
{
	this->pop_page();
	return true;
}

const ControlsSettingsPresentation& SettingsPanelPage::panel_look() const
{
	return this->presentation().controls_settings();
}

int SettingsPanelPage::opening_slot() const
{
	return this->opening_slot_;
}

ProcessedMenuInput SettingsPanelPage::opening_slot_input(
	const std::vector<ProcessedMenuInput>& inputs) const
{
	return menu_input_for_owner(inputs, this->opening_slot_, *this->level_settings());
}

std::vector<ProcessedMenuInput> SettingsPanelPage::owner_inputs() const
{
	std::vector<ProcessedMenuInput> inputs = this->menu_inputs();
	if (this->opening_slot_ >= 0)
	{
		return { this->opening_slot_input(inputs) };
	}
	return inputs;
}

int SettingsPanelPage::paused_device_slot(int slot) const
{
	if (!input_slots::is_pad(slot))
	{
		return -1;
	}
	if (this->opening_slot_ < 0)
	{
		return slot;
	}
	const MatchSetup& setup = *this->level_settings();
	if (setup.player_index_for_slot(slot) != -1)
	{
		return setup.device_slot(slot);
	}
	return setup.player_index_for_device(slot) == -1 ? slot : -1;
}

int SettingsPanelPage::initial_pad_slot() const
{
	if (input_slots::is_pad(this->opening_slot_))
	{
		return this->opening_slot_;
	}
	const Gamepads& pads = *this->data()->gamepads();
	if (this->opening_slot_ >= 0)
	{
		const MatchSetup& setup = *this->level_settings();
		for (int slot = 0; slot < input_slots::pad_count; ++slot)
		{
			if (setup.player_index_for_slot(slot) != -1 && pads.connected(setup.device_slot(slot)))
			{
				return slot;
			}
		}
	}
	for (int slot = 0; slot < input_slots::pad_count; ++slot)
	{
		const int device = this->paused_device_slot(slot);
		if (device >= 0 && pads.connected(device))
		{
			return slot;
		}
	}
	return 0;
}

MenuStyle SettingsPanelPage::panel_style() const
{
	MenuStyle style = this->menu_style();
	style.item_font = this->panel_look().item_font;
	return style;
}

void SettingsPanelPage::init_panel_focus()
{
	const ControlsSettingsPresentation& look = this->panel_look();
	this->focus_.set_style({ look.art.focus_ink, look.art.ink, look.art.disabled_ink });
}

void SettingsPanelPage::build_panel(const MenuStyle& style)
{
	const ControlsSettingsPresentation& look = this->panel_look();
	this->set_widget_position(look.layout.position);
	this->set_widget_spacing(look.layout.spacing);
	this->background_ = std::make_unique<UiTexture>("background", style.sprite_sheet, style.fill_frame,
		menu_geometry::design_area(), this->render_resources(),
		CrudeDrawing::premultiplied(this->presentation().main_menu().home_background_colour));
	this->paper_ = std::make_unique<MenuPaperArtwork>(menu_geometry::footer_paper(look.box_size, style.footer_y),
		this->render_resources(), &style, &look.art, &this->focus_, nullptr,
		&this->focus_motion_, &this->settings_session()->play_settings());
	this->status_limit_ = this->status_limit(style);
	this->texture_container_ = std::make_unique<UiContainer>("textures");
	this->texture_container_->add_child(this->background_.get());
	this->texture_container_->add_child(this->paper_.get());
	this->text_container_ = std::make_unique<UiContainer>("text");
}

const OptionRow* SettingsPanelPage::adjust_focused_option(Direction direction, const OptionRow* skip)
{
	const auto* row = dynamic_cast<const OptionRow*>(this->focus_.focused(0));
	if (row == nullptr || row == skip || !this->focus_.enabled(row))
	{
		return nullptr;
	}
	const std::wstring before(row->value());
	row->adjust(direction);
	if (row->value() == before)
	{
		return nullptr;
	}
	this->press_focus();
	return row;
}

void SettingsPanelPage::set_status(const std::wstring& value, bool warning)
{
	this->status_->set_text(value);
	this->status_->set_colour(warning ? this->presentation().main_menu().options_warning_colour :
		this->panel_look().art.focus_ink);
	fit_text(*this->status_, this->status_limit_);
}

UiText* SettingsPanelPage::add_text(const char* name, const std::wstring& value,
	const std::string& font, const Vector2F& position)
{
	return this->add_text(name, value, font, position, this->panel_look().art.ink);
}

UiText* SettingsPanelPage::add_text(const char* name, const std::wstring& value,
	const std::string& font, const Vector2F& position, const Colour& colour)
{
	this->text_widgets_.push_back(std::make_unique<UiText>(name, value, font, position,
		this->render_resources(), colour));
	UiText* widget = this->text_widgets_.back().get();
	this->text_container_->add_child(widget);
	return widget;
}

void SettingsPanelPage::fit_text(UiText& widget, const RectangleF& available)
{
	widget.set_scale(1.0f);
	widget.set_scale(menu_geometry::fit_scale(widget.bounds().size(), available.size()));
}

RectangleF SettingsPanelPage::status_limit(const MenuStyle& style) const
{
	const ControlsSettingsPresentation& look = this->panel_look();
	return RectangleF(look.status_position, Vector2F(
		menu_geometry::paper_text_right(this->paper_->rectangle(), look.art) - look.status_position.x,
		style.footer_y - look.status_position.y));
}
