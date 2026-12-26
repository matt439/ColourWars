#pragma once

#include "game/config/play_settings.h"
#include "engine/input/gamepad.h"
#include <cmath>

struct StickResponse
{
	float movement = 0.0f;
	labrador::Vector2F aim = labrador::Vector2F::zero;
};

// Shared by gameplay and the live settings preview. Movement uses horizontal
// travel; aiming uses a radial cutoff and preserves the stick's direction.
inline StickResponse stick_response(const labrador::Vector2F& left,
	const labrador::Vector2F& right, float authored_movement,
	const PlaySettings& preferences, int slot)
{
	const float move_dz = preferences.movement_deadzone(slot, authored_movement);
	const float aim_dz = preferences.aim_deadzone(slot);
	const float movement = (std::isfinite(left.x) && std::isfinite(move_dz))
		? labrador::apply_deadzone(left.x, move_dz) : 0.0f;
	const labrador::Vector2F aim = (std::isfinite(right.x) && std::isfinite(right.y) &&
		std::isfinite(aim_dz)) ? labrador::apply_deadzone(right, aim_dz) : labrador::Vector2F::zero;
	return {
		std::isfinite(movement) ? movement : 0.0f,
		(std::isfinite(aim.x) && std::isfinite(aim.y)) ? aim : labrador::Vector2F::zero
	};
}
