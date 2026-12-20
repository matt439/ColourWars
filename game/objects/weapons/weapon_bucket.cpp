#include "game/pch.h"
#include "game/objects/weapons/weapon_bucket.h"

using namespace labrador;

WeaponBucket::WeaponBucket(const GameTuning* tuning,
    PlayerTeam team,
    int player_num,
    int sound_index,
    const Colour& team_colour,
    WeaponType type,
    const Vector2F& player_center,
    RenderResources* render_resources,
    const AudioResources* audio_resources,
    const PlaySettings* preferences,
    const Colour& color,
    float rotation,
    const Vector2F& origin,
    SpriteFlip flip,
    float layer_depth) :
    RelativeVelocityWeapon(tuning,
        team, player_num, sound_index, team_colour, type, player_center,
        render_resources, audio_resources, preferences, color, rotation, origin, flip, layer_depth)
{

}
void WeaponBucket::handle_shoot_sound(bool fired_this_update, bool /*shooting_this_update*/)
{
    this->play_one_shot(fired_this_update);
}
