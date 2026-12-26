#include "game/pch.h"
#include "game/states/settings/keyboard_key_capture.h"

using namespace labrador;

namespace
{
	bool control_pressed(const DesktopControl& control, const KeyboardState& now, const KeyboardState& before,
		const MouseState& mouse_now, const MouseState& mouse_before)
	{
		return control.button != MouseButton::none ? pressed(mouse_now, mouse_before, control.button) :
			pressed(now, before, control.key);
	}

	bool control_released(const DesktopControl& control, const KeyboardState& now, const KeyboardState& before,
		const MouseState& mouse_now, const MouseState& mouse_before)
	{
		return control.button != MouseButton::none ? released(mouse_now, mouse_before, control.button) :
			released(now, before, control.key);
	}
	bool is_pause_clear_key(KeyboardAction action, const DesktopControl& control)
	{
		return action == KeyboardAction::pause && control.button == MouseButton::none &&
			(control.key == Key::backspace || control.key == Key::del);
	}
}

void KeyboardKeyCapture::reset(const InputBindings& pending, KeyboardAction action)
{
	this->pending_ = pending;
	this->action_ = action;
	this->reset();
}

void KeyboardKeyCapture::reset()
{
	this->phase_ = Phase::waiting_neutral;
	this->rejection_ = Rejection::none;
	this->candidate_ = {};
	this->clear_key_ = Key::none;
	this->result_.reset();
	this->focus_cancelled_ = false;
}

std::optional<Key> KeyboardKeyCapture::result() const
{
	if (!this->result_ || this->result_->key == Key::none) { return std::nullopt; }
	return this->result_->key;
}

void KeyboardKeyCapture::focus_lost()
{
	this->reset();
	this->focus_cancelled_ = true;
}

void KeyboardKeyCapture::reject(Rejection reason)
{
	this->phase_ = Phase::waiting_neutral;
	this->rejection_ = reason;
	this->candidate_ = {};
	this->clear_key_ = Key::none;
}

void KeyboardKeyCapture::update(const KeyboardState& now,
	const KeyboardState& before, bool cancel_requested)
{
	// An unfocused mouse contributes no buttons.
	this->update(now, before, MouseState{}, MouseState{}, cancel_requested);
}

void KeyboardKeyCapture::update(const KeyboardState& now, const KeyboardState& before,
	const MouseState& mouse_now, const MouseState& mouse_before, bool cancel_requested)
{
	if (this->phase_ == Phase::complete || this->phase_ == Phase::cancelled) { return; }
	// Focus loss is not a release. The first focused frame cannot establish a
	// fresh gesture either; require a subsequent observed neutral frame.
	if (!now.focused)
	{
		this->focus_lost();
		return;
	}
	if (!before.focused)
	{
		this->phase_ = Phase::waiting_neutral;
		this->candidate_ = {};
		this->clear_key_ = Key::none;
		return;
	}

	int down_count = 0;
	DesktopControl sole;
	bool key_edge = false;
	for (unsigned int value = 1; value < static_cast<unsigned int>(Key::count); ++value)
	{
		const Key key = static_cast<Key>(value);
		if (now.is_down(key)) { ++down_count; sole = { key, MouseButton::none }; }
		if (pressed(now, before, key) || released(now, before, key)) { key_edge = true; }
	}
	int click_count = 0;
	DesktopControl sole_click;
	bool subframe_click = false;
	if (this->accepts_mouse() && mouse_now.focused)
	{
		const bool same_epoch = mouse_before.focused && mouse_now.button_epoch == mouse_before.button_epoch;
		for (unsigned int value = 1; value < static_cast<unsigned int>(MouseButton::count); ++value)
		{
			const MouseButton button = static_cast<MouseButton>(value);
			if (mouse_now.is_down(button)) { ++down_count; sole = { Key::none, button }; }
			if (same_epoch)
			{
				const bool p = pressed(mouse_now, mouse_before, button);
				const bool r = released(mouse_now, mouse_before, button);
				if (p && r)
				{
					subframe_click = true;
					++click_count;
					sole_click = { Key::none, button };
				}
			}
		}
	}

	if (cancel_requested || pressed(now, before, Key::escape))
	{
		this->phase_ = Phase::cancelling;
		this->candidate_ = {};
		this->clear_key_ = Key::none;
	}
	if (this->phase_ == Phase::cancelling)
	{
		if (down_count == 0 && !subframe_click) { this->phase_ = Phase::cancelled; }
		return;
	}
	if (this->phase_ == Phase::waiting_neutral)
	{
		if (down_count == 0 && !subframe_click) { this->phase_ = Phase::ready; }
		return;
	}
	if (this->phase_ == Phase::holding)
	{
		const DesktopControl held_control = this->clear_key_ != Key::none ?
			DesktopControl{ this->clear_key_, MouseButton::none } : this->candidate_;
		if (held_control.button != MouseButton::none &&
			(!mouse_now.focused || mouse_now.button_epoch != mouse_before.button_epoch))
		{
			this->focus_lost();
			return;
		}
		if (down_count == 1 && sole == held_control && click_count == 0) { return; }
		if (down_count == 0 && click_count == 0 &&
			control_released(held_control, now, before, mouse_now, mouse_before))
		{
			this->result_ = this->candidate_;
			this->clear_key_ = Key::none;
			this->phase_ = Phase::complete;
			return;
		}
		this->reject(Rejection::ambiguous);
		return;
	}
	if (down_count == 0)
	{
		if (click_count == 0) { return; }
		if (click_count != 1 || key_edge)
		{
			this->reject(Rejection::ambiguous);
			return;
		}
		this->focus_cancelled_ = false;
		if (!keyboard_control_supported(this->action_, sole_click))
		{
			this->reject(Rejection::unsupported);
			return;
		}
		if (keyboard_control_conflict(this->pending_, this->action_, sole_click))
		{
			this->reject(Rejection::conflict);
			return;
		}
		this->candidate_ = sole_click;
		this->result_ = sole_click;
		this->rejection_ = Rejection::none;
		this->phase_ = Phase::complete;
		return;
	}
	if (down_count != 1 || click_count != 0)
	{
		this->reject(Rejection::ambiguous);
		return;
	}
	if (!control_pressed(sole, now, before, mouse_now, mouse_before))
	{
		// A held control whose press this capture did not observe is entry input.
		this->phase_ = Phase::waiting_neutral;
		return;
	}
	this->focus_cancelled_ = false;
	if (is_pause_clear_key(this->action_, sole))
	{
		this->candidate_ = {};
		this->clear_key_ = sole.key;
		this->rejection_ = Rejection::none;
		this->phase_ = Phase::holding;
		return;
	}
	if (!keyboard_control_supported(this->action_, sole))
	{
		this->reject(Rejection::unsupported);
		return;
	}
	if (keyboard_control_conflict(this->pending_, this->action_, sole))
	{
		this->reject(Rejection::conflict);
		return;
	}
	this->candidate_ = sole;
	this->clear_key_ = Key::none;
	this->rejection_ = Rejection::none;
	this->phase_ = Phase::holding;
}
