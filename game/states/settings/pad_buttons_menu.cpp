#include "game/pch.h"
#include "game/states/settings/pad_buttons_menu.h"
#include "game/input/controls_text.h"
#include <algorithm>

using namespace labrador;

PadButtonsMenu::PadButtonsMenu(MenuContext* context, int opening_slot) : SettingsPanelPage(context, opening_slot) {}

void PadButtonsMenu::init()
{
	this->selection_ = this->settings_session()->input_bindings();
	this->slot_ = this->initial_pad_slot();
	const ControlsSettingsPresentation& look = this->panel_look();
	const MenuStyle style = this->panel_style();
	this->init_panel_focus();
	this->set_prompts(MenuPrompt::sticks);
	this->build_panel(style);
	const auto& copy = this->text().pad_buttons;
	this->add_text("heading", copy.heading, style.heading_font, look.heading_position);
	const Vector2F value_limit(
		menu_geometry::settings_action_width(look, this->calculate_widget_position(1, 0).x),
		look.layout.spacing.y - look.art.focus_padding.y * 2.0f);
	const auto row = [&](const char* name, const std::wstring& label, int index, OptionRow::Adjust adjust)
	{
		return std::make_unique<OptionRow>(name, label, this->calculate_widget_position(0, index),
			this->calculate_widget_position(1, index), style, look.art.ink, this->render_resources(),
			std::move(adjust), &look.art, value_limit);
	};
	this->pad_ = row("pad", this->text().item(MenuItem::pad), 0, [this](Direction direction)
	{
		const int next = std::clamp(this->slot_ + (direction == Direction::right ? 1 : -1),
			0, input_slots::pad_count - 1);
		if (next == this->slot_) { return; }
		this->slot_ = next;
		this->refresh_values();
	});
	const std::array<const char*, entry_count> names{ "jump", "jump_alternate", "shoot",
		"shoot_alternate", "pause", "pause_alternate", "sub" };
	for (size_t entry = 0; entry < entry_count; ++entry)
	{
		this->entries_[entry] = row(names[entry], copy.row(entry), static_cast<int>(entry + 1),
			[this, entry](Direction direction) { this->choose(entry, direction); });
	}
	this->text_container_->add_child(this->pad_.get());
	this->focus_.add(this->pad_.get());
	for (const auto& option : this->entries_)
	{
		this->text_container_->add_child(option.get());
		this->focus_.add(option.get());
	}
	const auto action = [&](const char* name, const std::wstring& label, int index, Button::Action activate)
	{
		const Vector2F position = this->calculate_widget_position(0, index);
		UiText* widget = this->add_text(name, label, style.item_font, position);
		fit_text(*widget, RectangleF(position, Vector2F(
			menu_geometry::settings_action_width(look, position.x),
			look.layout.spacing.y - look.art.focus_padding.y * 2.0f)));
		this->focus_.add(widget, std::move(activate));
	};
	const int last = static_cast<int>(entry_count) + 1;
	action("reset", copy.reset, last, [this] { this->reset_pending(); });
	action("apply", this->text().item(MenuItem::apply), last + 1, [this] { this->apply_settings(); });
	action("back", this->text().item(MenuItem::back), last + 2, [this] { this->pop_page(); });
	this->help_ = this->add_text("help", copy.help, look.help_font, look.controls_position);
	fit_text(*this->help_, RectangleF(look.controls_position, look.controls_size));
	this->status_ = this->add_text("status", L"", look.help_font, this->status_limit_.position());
	this->refresh_values();
	this->set_status(copy.pending_status);
}

void PadButtonsMenu::refresh_values()
{
	for (int slot = 0; slot < input_slots::pad_count; ++slot)
	{
		if (!this->edited_[slot]) { this->selection_.pads[slot] = this->settings_session()->input_bindings().pads[slot]; }
	}
	// A pad wearing a profile edits the profile, so the row names it.
	this->pad_->set_value(this->text().worn_profile_label(this->text().device_label(this->slot_),
		this->settings_session()->worn_profile_name(this->slot_)));
	const PadProfile& profile = this->pending_profile();
	for (size_t entry = 0; entry < entry_count; ++entry)
	{
		const PadEntry at = pad_entry(entry);
		const PadActionChoice& choice = profile[at.action];
		this->entries_[entry]->set_value(controls_text::pad_label(this->text().controls.labels,
			at.alternate ? choice.alternate : choice.primary));
	}
}

void PadButtonsMenu::choose(size_t entry, Direction direction)
{
	const PadAction action = pad_entry(entry).action;
	const bool alternate = pad_entry(entry).alternate;
	PadProfile& profile = this->selection_.pads[this->slot_];
	PadControl& current = alternate ? profile[action].alternate : profile[action].primary;
	// Primaries cycle the eleven controls; alternates also offer None first.
	std::vector<PadControl> choices;
	if (alternate) { choices.push_back(PadControl::none); }
	for (const PadControl control : pad_controls()) { choices.push_back(control); }
	const int step = direction == Direction::right ? 1 : -1;
	int index = static_cast<int>(std::distance(choices.begin(), std::find(choices.begin(), choices.end(), current)));
	bool skipped = false;
	for (index += step; index >= 0 && index < static_cast<int>(choices.size()); index += step)
	{
		if (!pad_control_conflict(profile, action, alternate, choices[static_cast<size_t>(index)])) { break; }
		skipped = true;
	}
	if (index >= 0 && index < static_cast<int>(choices.size()))
	{
		current = choices[static_cast<size_t>(index)];
		this->edited_[this->slot_] = true;
		this->refresh_values();
		this->set_status(skipped ? this->text().pad_buttons.conflict_status : this->text().pad_buttons.pending_status, skipped);
	}
	else if (skipped)
	{
		this->set_status(this->text().pad_buttons.conflict_status, true);
	}
}

void PadButtonsMenu::reset_pending()
{
	this->selection_.pads[this->slot_] = PadProfile{};
	this->edited_[this->slot_] = true;
	this->refresh_values();
	this->set_status(this->text().pad_buttons.pending_status);
	this->play_wave(this->confirm_sound_);
}

void PadButtonsMenu::apply_settings()
{
	InputBindings applied = this->settings_session()->input_bindings();
	for (int slot = 0; slot < input_slots::pad_count; ++slot)
	{
		if (this->edited_[slot]) { applied.pads[slot] = this->selection_.pads[slot]; }
	}
	const bool saved = this->settings_session()->set_input_bindings_and_save(applied);
	if (saved) { this->edited_.fill(false); }
	this->refresh_values();
	this->play_wave(this->confirm_sound_);
	this->set_status(saved ? this->text().pad_buttons.saved_status : this->text().status.active_save_failed, !saved);
}

void PadButtonsMenu::update_page(float /*dt*/)
{
	this->refresh_values();
	const std::vector<ProcessedMenuInput> inputs = this->owner_inputs();
	for (const ProcessedMenuInput& input : inputs)
	{
		if (input.action == MenuInputAction::back) { this->pop_page(); return; }
		if (input.action == MenuInputAction::proceed)
		{
			if (this->activate_focus() == Activation::ran) { return; }
		}
		else if (input.direction == Direction::left || input.direction == Direction::right)
		{
			if (this->adjust_focused_option(input.direction) != nullptr)
			{
				this->play_wave(this->direction_sound_);
			}
		}
		else if (this->focus_.move(0, input.direction)) { this->play_wave(this->direction_sound_); }
	}
}
