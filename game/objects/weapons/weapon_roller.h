#pragma once

#include "game/config/play_settings.h"

#include "game/objects/weapons/weapon.h"
#include "engine/render/colour.h"

class WeaponRoller final : public Weapon
{
public:
	WeaponRoller(const GameTuning* tuning,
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

	void update_ground_contact(bool supported, bool established_support,
		float dt) override;
	// The roller lays paint where it rolls; it has no aim to mark.
	bool has_aim_marker() const override { return false; }
	// Its aim is a fixed downward tilt; a sub leaves at that tilt mirrored
	// upward, forward of the facing.
	labrador::Vector2F throw_direction(bool facing_right) const override;

protected:
	// Ground contact, rather than input, turns the sleeve, lifts it in the
	// air and compresses it on landing.
	void advance_travel_motion(bool supported, bool established_support,
		float signed_distance, float dt) override;
	ToolMotionPose motion_pose() const override;

private:
	labrador::SoundBank::WaveHandle lift_sound_;
	labrador::SoundBank::WaveHandle settle_sound_;
	bool had_ground_support_ = false;

	void update_movement_and_rotation(PlayerInputData input,
		const labrador::Vector2F& player_center,
		bool player_facing_right) override;

	// The sleeve takes the team colour only while it is laying paint.
	labrador::Colour paint_colour() const override;
};
