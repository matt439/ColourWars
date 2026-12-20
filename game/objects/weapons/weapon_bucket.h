#pragma once

#include "game/objects/weapons/weapon.h"
#include "engine/render/colour.h"

class WeaponBucket final : public RelativeVelocityWeapon
{
public:
	WeaponBucket(const GameTuning* tuning,
		PlayerTeam team,
		int player_num,
		int sound_index,
		const labrador::Colour& team_colour,
		WeaponType type,
		const labrador::Vector2F& player_center,
		labrador::RenderResources* render_resources,
		const labrador::AudioResources* audio_resources,
		const PlaySettings* preferences,
		const labrador::Colour& color = labrador::Colour::white,
		float rotation = 0.0f,
		const labrador::Vector2F& origin = labrador::Vector2F::zero,
		labrador::SpriteFlip flip = labrador::SpriteFlip::none,
		float layer_depth = 0.0f);

protected:
	void handle_shoot_sound(bool fired_this_update, bool shooting_this_update) override;
};
