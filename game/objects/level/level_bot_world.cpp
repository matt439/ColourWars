#include "game/pch.h"
#include "game/objects/level/level_bot_world.h"
#include "game/objects/terrain/collider.h"
#include "game/objects/terrain/collision_object_type.h"
#include "game/objects/level/level_structures.h"
#include "game/objects/player/player.h"
#include "game/objects/terrain/paint_fill.h"
#include "game/objects/projectiles/projectile_planted.h"
#include "game/objects/terrain/fixed_slab_geometry.h"
#include "game/objects/terrain/structure.h"
#include "game/objects/terrain/team_gate_structure_paintable.h"
#include "game/objects/weapons/weapon.h"
#include "engine/math/intersects.h"
#include "engine/math/segment.h"
#include "engine/math/triangle.h"
#include "engine/scene/scene.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

using namespace labrador;

namespace
{
    bool passable_gate(const CollisionObject* object, PlayerTeam team)
    {
        if (team == PlayerTeam::none) { return false; }
        const Structure* structure = Collider::of(*object).structure();
        return structure != nullptr && structure->passable_for(team);
    }

    bool blocks_sight(const CollisionObject* object, const Segment& sight,
        PlayerTeam team, bool projectile_sight)
    {
        const CollisionObjectType type = to_collision_type(object->tag());
        if (!is_structure(type) || object->shape() == nullptr || passable_gate(object, team))
        {
            return false;
        }
        if (is_structure_ramp(type))
        {
            if (projectile_sight) { return false; }
            if (object->shape()->shape_type() == ShapeType::triangle)
            {
                return triangle_segment_intersect(
                    static_cast<const Triangle&>(*object->shape()), sight);
            }
            return rectangle_segment_intersect(object->shape()->bounding_box(), sight);
        }
        const Structure* structure = Collider::of(*object).structure();
        if (structure != nullptr && structure->slab_geometry() != nullptr)
        {
            return segment_rectangle_rotated_intersect(sight, structure->slab_geometry()->shape());
        }
        return rectangle_segment_intersect(object->shape()->bounding_box(), sight);
    }
}

LevelBotWorld::LevelBotWorld(const Scene& scene, const std::vector<Player*>& players,
    const LevelStructures& structures, const std::vector<Projectile*>& projectiles,
    const PaintFill* fill, const float* timer, bool practice) :
    fill_(fill), timer_(timer), practice_(practice),
    scene_(scene), players_(players), structures_(structures), projectiles_(projectiles)
{
}

int LevelBotWorld::participant_count() const
{
    return static_cast<int>(this->players_.size());
}

BotBody LevelBotWorld::body(int participant) const
{
    const Player& player = *this->players_.at(static_cast<std::size_t>(participant));
    const Weapon& weapon = player.primary_weapon();
    const PlayerMoveState move = player.move_state();
    const PlayerPaintUnderfootState underfoot = player.paint_underfoot_state();
    BotBody body;
    body.center = player.center();
    body.velocity = player.velocity();
    body.team = player.team();
    body.alive = player.can_act();
    body.health = player.health();
    body.grounded = supported(move);
    body.on_platform = move == PlayerMoveState::on_drop_down_ground;
    body.facing_right = player.facing_right();
    body.ammo = player.weapon_ammo();
    body.handicap = player.handicap();
    body.underfoot_enabled = underfoot.enabled;
    body.underfoot_team = player.upcoming_underfoot_team();
    body.weapon = weapon.type();
    body.canopy_broken = body.weapon == WeaponType::umbrella && weapon.canopy_state().recovery_remaining > 0.0f;
    const WeaponReadiness readiness = weapon.readiness();
    body.tool_ready = readiness == WeaponReadiness::ready;
    body.tool_empty = readiness == WeaponReadiness::empty;
    body.muzzle_reach = Vector2F::distance(weapon.nozzle_pos(), player.center());
    if (const SubWeapon* sub = player.sub_weapon())
    {
        body.sub = sub->type();
        body.sub_ready = sub->ready(weapon);
    }
    return body;
}

std::vector<PlayerTeam> LevelBotWorld::gate_permissions() const
{
    const auto gates = this->structures_.team_gates();
    std::vector<PlayerTeam> permissions;
    permissions.reserve(gates.size());
    for (const TeamGateStructurePaintable* gate : gates) { permissions.push_back(gate->open_for()); }
    return permissions;
}

std::optional<BotFillObservation> LevelBotWorld::visible_fill(PlayerTeam viewer,
    const std::function<bool(Vector2F)>& sees) const
{
    if (!this->fill_ || !this->fill_->unlocked() || viewer == PlayerTeam::none) { return std::nullopt; }
    // Skip per-tile visibility raycasts when our team already holds the fill.
    if (this->fill_->last_team() == viewer ||
        (this->fill_->leader() == viewer && !this->fill_->needs_trigger_tap()))
    {
        return std::nullopt;
    }
    const auto& targets = this->fill_->target_tiles();
    if (std::none_of(targets.begin(), targets.end(),
        [viewer](const PaintSurfaceSample& tile) { return tile.team != viewer; }))
    {
        return std::nullopt;
    }
    const auto visible_tiles = [&](const std::vector<PaintSurfaceSample>& tiles)
    {
        std::vector<BotFillTile> visible;
        for (const PaintSurfaceSample& tile : tiles)
        {
            // Sight ends just outside the scored edge so its own solid does not occlude it.
            const Vector2F first = tile.corners[0];
            const Vector2F last = tile.corners[2];
            Vector2F point = (first + last) * 0.5f;
            switch (tile.face)
            {
            case PaintSurfaceFace::left: point.x = first.x - 0.1f; break;
            case PaintSurfaceFace::right: point.x = last.x + 0.1f; break;
            case PaintSurfaceFace::top: point.y = first.y - 0.1f; break;
            case PaintSurfaceFace::bottom: point.y = last.y + 0.1f; break;
            }
            if (sees(point)) { visible.push_back({ point, tile.team }); }
        }
        return visible;
    };
    BotFillObservation observed{};
    observed.trigger_tiles = visible_tiles(this->fill_->trigger_tiles());
    if (observed.trigger_tiles.empty()) { return std::nullopt; }
    observed.target_tiles = visible_tiles(this->fill_->target_tiles());
    observed.leader = this->fill_->leader();
    observed.last_team = this->fill_->last_team();
    observed.ready = this->fill_->cooldown_remaining() <= 0.0f;
    observed.needs_trigger_tap = this->fill_->needs_trigger_tap();
    observed.own_trigger_share = this->fill_->trigger_area(viewer) / this->fill_->trigger_total();
    return observed;
}

float LevelBotWorld::match_time_remaining() const
{
    return this->practice_ || this->timer_ == nullptr ? -1.0f : *this->timer_;
}

std::optional<Vector2F> LevelBotWorld::active_fill_beacon(PlayerTeam viewer) const
{
    if (this->fill_ == nullptr || viewer == PlayerTeam::none ||
        !(this->fill_->unlock_time_remaining() > 0.0f) || !this->fill_->unlocked())
    {
        return std::nullopt;
    }
    if (this->fill_->last_team() == viewer ||
        (this->fill_->leader() == viewer && !this->fill_->needs_trigger_tap()) ||
        this->fill_->cooldown_remaining() > 3.0)
    {
        return std::nullopt;
    }
    const auto& targets = this->fill_->target_tiles();
    if (std::none_of(targets.begin(), targets.end(),
        [viewer](const PaintSurfaceSample& tile) { return tile.team != viewer; }))
    {
        return std::nullopt;
    }
    return this->fill_->trigger_bounds().center();
}

std::vector<PaintSurfaceSample> LevelBotWorld::paint_surfaces() const
{
    std::vector<PaintSurfaceSample> samples;
    std::size_t source_index = 0;
    for (const CollisionObject* object : this->scene_.collision_objects())
    {
        const PaintableObject* paintable = Collider::of(*object).paintable();
        if (paintable == nullptr)
        {
            if (to_collision_type(object->tag()) == CollisionObjectType::structure_paintable)
            {
                throw std::runtime_error("Object tagged STRUCTURE_PAINTABLE is not a PaintableObject");
            }
            continue;
        }
        paintable->append_paint_surfaces(samples, source_index++);
    }
    return samples;
}

std::vector<RectangleF> LevelBotWorld::obstacles(PlayerTeam permitted) const
{
    std::vector<RectangleF> bounds;
    for (const CollisionObject* object : this->structures_.projectile_targets())
    {
        if (is_structure(to_collision_type(object->tag())) && object->shape() != nullptr &&
            !passable_gate(object, permitted))
        { bounds.push_back(object->shape()->bounding_box()); }
    }
    return bounds;
}

std::vector<MatchBotSupport> LevelBotWorld::supports(PlayerTeam permitted) const
{
    std::vector<MatchBotSupport> supports;
    // The target list is fixed for the match, so a position in it is a stable
    // identity even for a support that moves.
    std::uint32_t id = 0;
    for (const CollisionObject* object : this->structures_.projectile_targets())
    {
        ++id;
        const Structure* structure = Collider::of(*object).structure();
        if (structure != nullptr && structure->flat() && object->shape() != nullptr &&
            !passable_gate(object, permitted))
        {
            supports.push_back({ object->shape()->bounding_box(),
                structure->jump_through(), structure->paintable() != nullptr, id,
                structure->mover() != nullptr });
        }
    }
    return supports;
}

std::vector<MatchBotRamp> LevelBotWorld::ramps() const
{
    std::vector<MatchBotRamp> ramps;
    for (const CollisionObject* object : this->structures_.projectile_targets())
    {
        const CollisionObjectType type = to_collision_type(object->tag());
        if (is_structure_ramp(type) && object->shape() != nullptr)
        {
            ramps.push_back({ object->shape()->bounding_box(),
                type == CollisionObjectType::structure_ramp_right });
        }
    }
    return ramps;
}

std::optional<PlayerTeam> LevelBotWorld::top_paint_team(Vector2F foot, PlayerTeam permitted) const
{
    // Player::gameplay_support_team's flat rule, at a point the body has not
    // reached: the support tops level with the feet, agreeing or none.
    bool supported = false;
    PlayerTeam answer = PlayerTeam::none;
    for (const CollisionObject* object : this->structures_.projectile_targets())
    {
        const Structure* structure = Collider::of(*object).structure();
        if (structure == nullptr || !structure->flat() || object->shape() == nullptr ||
            passable_gate(object, permitted)) { continue; }
        const RectangleF bounds = object->shape()->bounding_box();
        if (!(foot.x >= bounds.left() && foot.x < bounds.right()) ||
            std::fabs(foot.y - bounds.top()) >= 0.5f) { continue; }
        supported = true;
        const PlayerTeam team = structure->top_paint_team(foot.x);
        if (team == PlayerTeam::none) { continue; }
        if (answer != PlayerTeam::none && answer != team) { return PlayerTeam::none; }
        answer = team;
    }
    if (!supported) { return std::nullopt; }
    return answer;
}

std::vector<BotPlantedSub> LevelBotWorld::planted_subs() const
{
    std::vector<BotPlantedSub> planted;
    for (const Projectile* projectile : this->projectiles_)
    {
        const ProjectilePlanted* sub = projectile->planted_sub();
        if (sub == nullptr) { continue; }
        planted.push_back({ sub->bounds(), sub->team(), sub->sub_type() });
    }
    return planted;
}

bool LevelBotWorld::line_of_sight(Vector2F from, Vector2F to) const
{
    if (!std::isfinite(from.x) || !std::isfinite(from.y) ||
        !std::isfinite(to.x) || !std::isfinite(to.y)) { return false; }
    const Segment sight(from, to);
    for (const CollisionObject* object : this->structures_.projectile_targets())
    {
        if (blocks_sight(object, sight, PlayerTeam::none, true)) { return false; }
    }
    return true;
}

bool LevelBotWorld::traversal_line_of_sight(Vector2F from, Vector2F to, PlayerTeam team) const
{
    if (!std::isfinite(from.x) || !std::isfinite(from.y) ||
        !std::isfinite(to.x) || !std::isfinite(to.y)) { return false; }
    const Segment sight(from, to);
    for (const CollisionObject* object : this->structures_.projectile_targets())
    {
        if (blocks_sight(object, sight, team, false)) { return false; }
    }
    return true;
}
