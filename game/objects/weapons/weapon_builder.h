#pragma once

#include "game/objects/weapons/weapon.h"

class WeaponBuilder
{
public:
	WeaponBuilder() = default;

	// Sprayer and mister use RelativeVelocityWeapon directly. Sniper, bucket and
	// umbrella override firing sound/behaviour; roller overrides aim and tint.
	// player_num is the projectile's paint owner, not necessarily a device slot.
	static std::unique_ptr<Weapon> build_weapon(
		const GameTuning* tuning,
		PlayerTeam team,
		int player_num,
		int sound_index,
		const labrador::Colour& team_colour,
		WeaponType type,
		const labrador::Vector2F& player_center,
		labrador::RenderResources* render_resources,
		const labrador::AudioResources* audio_resources,
		const PlaySettings* preferences,
		const ToolMotionPresentation* motion = nullptr,
		const WeaponFeedbackPresentation* feedback = nullptr);
};
