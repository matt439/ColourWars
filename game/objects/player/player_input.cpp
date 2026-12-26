#include "game/pch.h"
#include "game/objects/player/player_input.h"
#include "game/input/input_slots.h"
#include "game/objects/player/stick_response.h"

using namespace labrador;

namespace
{
	bool same_snapshot(const GamepadState& a, const GamepadState& b)
	{
		return a.connected == b.connected && a.buttons == b.buttons &&
			a.left_stick == b.left_stick && a.right_stick == b.right_stick &&
			a.left_trigger == b.left_trigger && a.right_trigger == b.right_trigger;
	}
}

PlayerInput::PlayerInput(const Gamepads* gamepads, const Keyboard* keyboard,
	const Mouse* mouse, const GameTuning* tuning, const PlaySettings* preferences,
	const InputBindings* input_bindings) :
	gamepads_(gamepads), keyboard_(keyboard), mouse_(mouse), tuning_(tuning), preferences_(preferences),
	input_bindings_(input_bindings)
{
	if (this->gamepads_ == nullptr || this->keyboard_ == nullptr ||
		this->mouse_ == nullptr || this->tuning_ == nullptr ||
		this->preferences_ == nullptr || this->input_bindings_ == nullptr)
	{
		throw std::invalid_argument("PlayerInput requires non-null input, tuning, settings, and bindings");
	}
	this->keyboard_bindings_ = effective_action_bindings(*this->input_bindings_);
	this->keyboard_choices_ = *this->input_bindings_;
	this->pad_profiles_ = this->input_bindings_->pads;
	for (int slot = 0; slot < input_slots::pad_count; ++slot)
	{
		this->pad_bindings_[slot] = effective_action_bindings(*this->input_bindings_, slot);
	}
}

const ActionBindings& PlayerInput::effective_bindings()
{
	if (!same_keyboard(this->keyboard_choices_, *this->input_bindings_))
	{
		this->keyboard_bindings_ = effective_action_bindings(*this->input_bindings_);
		this->keyboard_choices_ = *this->input_bindings_;
	}
	return this->keyboard_bindings_;
}

const ActionBindings& PlayerInput::effective_pad_bindings(int slot)
{
	if (this->pad_profiles_[slot] != this->input_bindings_->pads[slot])
	{
		this->pad_bindings_[slot] = effective_action_bindings(*this->input_bindings_, slot);
		this->pad_profiles_[slot] = this->input_bindings_->pads[slot];
	}
	return this->pad_bindings_[slot];
}

SlotInput PlayerInput::pad_input(const Gamepads& gamepads, int device, int slot)
{
	const GamepadState& pad = gamepads.state(device);
	const GamepadState& before = gamepads.previous_state(device);
	const ActionBindings& bindings = this->effective_pad_bindings(slot);
	const auto action = [&](GameAction name)
	{
		return game_action(bindings, name, pad, before, this->tuning_->input());
	};

	SlotInput result;
	result.connected = true;

	// Jump uses this slot's chosen controls (A / LT by default). Suppress press
	// edges on reconnect: the previous state is neutral, so an already-held
	// button would otherwise look newly pressed. Preserve the held state.
	const ActionSample jump = action(GameAction::jump);
	result.jump_held = jump.held;
	result.jump_pressed = !gamepads.just_connected(device) && jump.pressed;
	// Toggle fire (REV#31): each Shoot press flips the latch, so firing
	// needs no held control. A reconnect neither presses nor keeps it.
	const ActionSample shoot = action(GameAction::shoot);
	FireToggle& toggle = this->fire_toggles_[static_cast<std::size_t>(slot)];
	const bool toggles = this->preferences_->toggle_fire_enabled(slot);
	if (!toggles || gamepads.just_connected(device)) { toggle = {}; toggle.device = device; }
	else
	{
		if (toggle.device != device) { toggle = {}; toggle.device = device; }
		if (!shoot.pressed) { toggle.flipped = false; }
		else if (!toggle.flipped || !same_snapshot(toggle.now, pad) || !same_snapshot(toggle.before, before))
		{
			toggle = { device, !toggle.firing, true, pad, before };
		}
	}
	result.primary_shoot = toggles ? toggle.firing : shoot.held;
	// Like jump, a button already held across a reconnect throws nothing.
	result.sub_pressed = !gamepads.just_connected(device) && action(GameAction::sub).pressed;

	// Open menus on release so the opening button is no longer held.
	// MenuInput arming also handles other buttons held during the transition.
	const ActionSample pause = action(GameAction::pause);
	result.toggle_pause_menu = pause.released;
	result.pause_held = pause.held;
	result.toggle_debug = action(GameAction::debug).released;
	result.skip_intro = action(GameAction::skip_intro).released;

	const StickResponse response = stick_response(pad.left_stick, pad.right_stick,
		this->tuning_->input().movement_deadzone, *this->preferences_, slot);
	result.x_movement = response.movement;

	// Map the downward stick threshold to a device-independent drop action.
	result.drop_through = pad.left_stick.y >
		this->tuning_->player().drop_down_analog_threshold;

	// Apply a radial deadzone, then verify finiteness before normalizing
	// (guards NaN, Inf, and underflowing subnormals).
	if (!std::isfinite(response.aim.x) || !std::isfinite(response.aim.y))
	{
		result.shoot_direction_requested = false;
	}
	else
	{
		const Vector2F aim = response.aim.normalized();
		result.shoot_direction_requested = std::isfinite(aim.x) && std::isfinite(aim.y) &&
			aim != Vector2F::zero;
		if (result.shoot_direction_requested)
		{
			result.shoot_direction = aim;
			result.shoot_angle = aim.angle();
		}
	}

	result.left_analog_stick = pad.left_stick;
	result.right_analog_stick = pad.right_stick;

	return result;
}

SlotInput PlayerInput::keyboard_and_mouse_input(const Keyboard& keyboard,
	const Mouse& mouse)
{
	const ActionBindings& bindings = this->effective_bindings();
	const auto action = [&](GameAction name)
	{
		return game_action(bindings, name, keyboard.state(), keyboard.previous_state(),
			mouse.state(), mouse.previous_state());
	};
	SlotInput result;
	result.connected = true;

	// Opposing movement keys cancel.
	const float left = action(GameAction::move_left).held ? 1.0f : 0.0f;
	const float right = action(GameAction::move_right).held ? 1.0f : 0.0f;
	result.x_movement = right - left;

	const ActionSample jump = action(GameAction::jump);
	result.jump_held = jump.held;
	result.jump_pressed = jump.pressed;
	result.primary_shoot = action(GameAction::shoot).held;
	result.sub_pressed = action(GameAction::sub).pressed;

	// Dropping is a held request, checked when the player is on a pass-through platform.
	result.drop_through = action(GameAction::drop).held;

	// Match the pad's release edges so the opening key is no longer held.
	const ActionSample pause = action(GameAction::pause);
	result.toggle_pause_menu = pause.released;
	result.pause_held = pause.held;
	result.toggle_debug = action(GameAction::debug).released;
	result.skip_intro = action(GameAction::skip_intro).released;

	// SeatCommandBuilder fills mouse aim after converting the player centre to
	// screen coordinates.

	// Leave raw stick positions zero; the debug overlay should not invent stick input.

	return result;
}

std::vector<SlotInput> PlayerInput::player_inputs()
{
	std::array<int, input_slots::pad_count> own{};
	for (int slot = 0; slot < input_slots::pad_count; ++slot) { own[slot] = slot; }
	return this->player_inputs(own);
}

void PlayerInput::release_toggles()
{
	this->fire_toggles_.fill(FireToggle{});
}

void PlayerInput::release_toggle(int slot)
{
	if (input_slots::is_pad(slot))
	{
		this->fire_toggles_[static_cast<std::size_t>(slot)] = FireToggle{};
	}
}

std::vector<SlotInput> PlayerInput::player_inputs(
	const std::array<int, input_slots::pad_count>& devices)
{
	this->input_bindings_->validate();
	std::vector<SlotInput> result(input_slots::count);
	for (int slot = 0; slot < input_slots::pad_count; ++slot)
	{
		const int device = input_slots::is_pad(devices[slot]) ? devices[slot] : slot;
		if (this->gamepads_->connected(device))
		{
			result[slot] = this->pad_input(*this->gamepads_, device, slot);
		}
		else { this->fire_toggles_[static_cast<std::size_t>(slot)] = FireToggle{}; }
	}

	// Always expose the keyboard/mouse slot, independent of recent activity.
	result[input_slots::keyboard_and_mouse] =
		this->keyboard_and_mouse_input(*this->keyboard_, *this->mouse_);

	return result;
}
