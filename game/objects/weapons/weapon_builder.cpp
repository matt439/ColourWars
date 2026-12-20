#include "game/pch.h"
#include "game/objects/weapons/weapon_builder.h"
#include "game/objects/weapons/weapon_bucket.h"
#include "game/objects/weapons/weapon_roller.h"
#include "game/objects/weapons/weapon_sniper.h"
#include "game/objects/weapons/weapon_umbrella.h"

using namespace labrador;

std::unique_ptr<Weapon> WeaponBuilder::build_weapon(
    const GameTuning* tuning,
    PlayerTeam team,
    int player_num,
    int sound_index,
    const Colour& team_colour,
    WeaponType type,
    const Vector2F& player_center,
    RenderResources* render_resources,
    const AudioResources* audio_resources,
    const PlaySettings* preferences,
    const ToolMotionPresentation* motion,
    const WeaponFeedbackPresentation* feedback)
{
    std::unique_ptr<Weapon> weapon;
    switch (type)
    {
    case WeaponType::sprayer:
    case WeaponType::mister:
        weapon = std::make_unique<RelativeVelocityWeapon>(
            tuning, team, player_num, sound_index, team_colour, type, player_center,
            render_resources, audio_resources, preferences);
        break;
    case WeaponType::sniper:
        weapon = std::make_unique<WeaponSniper>(tuning, team, player_num, sound_index,
            team_colour, type, player_center,
            render_resources, audio_resources, preferences);
        break;
    case WeaponType::roller:
        weapon = std::make_unique<WeaponRoller>(tuning, team, player_num, sound_index,
            team_colour, type, player_center,
            render_resources, audio_resources, preferences);
        break;
    case WeaponType::umbrella:
        weapon = std::make_unique<WeaponUmbrella>(tuning, team, player_num, sound_index,
            team_colour, type, player_center, render_resources, audio_resources, preferences);
        break;
    case WeaponType::bucket:
        weapon = std::make_unique<WeaponBucket>(tuning, team, player_num, sound_index,
            team_colour, type, player_center,
            render_resources, audio_resources, preferences);
        break;
    default:
        throw std::runtime_error("Weapon type " +
            std::to_string(static_cast<int>(type)) +
            " has no builder: only the " + std::to_string(tuned_weapon_count) +
            " tuned weapons a player can pick have one, and this is not one of them.");
    }
    weapon->set_motion_presentation(motion);
    weapon->set_feedback_presentation(feedback);
    return weapon;
}
