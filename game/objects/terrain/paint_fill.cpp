#include "game/pch.h"
#include "game/objects/terrain/paint_fill.h"
#include "game/objects/terrain/team_signage.h"
#include "game/contracts/team_gate_contract.h"
#include "game/objects/terrain/structure_paintable.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

PaintFill::PaintFill(StructurePaintable& trigger, std::vector<PaintSurfaceFace> trigger_faces,
    StructurePaintable& target, PaintSurfaceFace target_face, float qualifying_share, float cooldown) :
    PaintFill(trigger, std::move(trigger_faces), std::vector<TargetBinding>{ { &target, target_face } },
        qualifying_share, cooldown, 0.0f)
{
}

PaintFill::PaintFill(StructurePaintable& trigger, std::vector<PaintSurfaceFace> trigger_faces,
    std::vector<TargetBinding> targets, float qualifying_share, float cooldown,
    float unlock_time_remaining) :
    trigger_(trigger), trigger_faces_(std::move(trigger_faces)), targets_(std::move(targets)),
    qualifying_share_(qualifying_share), cooldown_(cooldown),
    unlock_time_remaining_(unlock_time_remaining),
    unlocked_(unlock_time_remaining <= 0.0f),
    active_contact_since_unlock_(unlock_time_remaining <= 0.0f)
{
    team_gate_contract::validate_open_share(qualifying_share);
    if (targets_.empty())
    { throw std::invalid_argument("paint_fill needs at least one target"); }
    if (trigger.mover())
    { throw std::invalid_argument("paint_fill structures must be static"); }
    for (const TargetBinding& target : targets_)
    {
        if (target.surface == nullptr)
        { throw std::invalid_argument("paint_fill target surface is null"); }
        if (target.surface->mover())
        { throw std::invalid_argument("paint_fill structures must be static"); }
    }
    if (!std::isfinite(cooldown) || cooldown <= 0.0f)
    { throw std::invalid_argument("paint_fill cooldown must be positive"); }
    if (!std::isfinite(unlock_time_remaining) || unlock_time_remaining < 0.0f)
    { throw std::invalid_argument("paint_fill unlock_time_remaining must be non-negative"); }
    trigger_geometry_ = trigger_tiles();
    target_groups_.reserve(targets_.size());
    for (std::size_t index = 0; index < targets_.size(); ++index)
    {
        const TargetBinding& target = targets_[index];
        for (std::size_t prev = 0; prev < index; ++prev)
        {
            if (targets_[prev].surface == target.surface && targets_[prev].face == target.face)
            { throw std::invalid_argument("paint_fill targets must be distinct"); }
        }
        std::vector<PaintSurfaceSample> face_tiles;
        target.surface->append_paint_surfaces(face_tiles);
        std::erase_if(face_tiles, [face = target.face](const auto& tile) { return tile.face != face; });
        if (face_tiles.empty())
        { throw std::invalid_argument("paint_fill trigger and target need scoring tiles"); }
        target_geometry_.insert(target_geometry_.end(), face_tiles.begin(), face_tiles.end());
        target_groups_.push_back({ target.surface->bounds(), std::move(face_tiles) });
    }
    if (trigger_faces_.empty() || target_geometry_.empty())
    { throw std::invalid_argument("paint_fill trigger and target need scoring tiles"); }
    for (const auto face : trigger_faces_)
    {
        if (std::count(trigger_faces_.begin(), trigger_faces_.end(), face) != 1)
        { throw std::invalid_argument("paint_fill faces must be distinct"); }
        for (const TargetBinding& target : targets_)
        {
            if (&trigger == target.surface && face == target.face)
            { throw std::invalid_argument("paint_fill faces must be distinct"); }
        }
        if (std::none_of(trigger_geometry_.begin(), trigger_geometry_.end(),
            [face](const auto& tile) { return tile.face == face; }))
        { throw std::invalid_argument("paint_fill trigger face has no scoring tiles"); }
    }
    for (const auto& tile : trigger_geometry_)
    {
        total_ += tile.scored_area;
        if (tile.team == PlayerTeam::a) { area_a_ += tile.scored_area; }
        if (tile.team == PlayerTeam::b) { area_b_ += tile.scored_area; }
    }
    leader_ = qualifying_leader();
    trigger_.set_paint_contact_observer([this](PaintSurfaceFace face, PlayerTeam before,
        PlayerTeam after, int owner, float area) { contact(face, before, after, owner, area); });
}

PaintFill::~PaintFill()
{
    trigger_.set_paint_contact_observer({});
}

labrador::RectangleF PaintFill::trigger_bounds() const { return trigger_.bounds(); }

std::vector<PaintSurfaceSample> PaintFill::trigger_tiles() const
{
    std::vector<PaintSurfaceSample> samples;
    trigger_.append_paint_surfaces(samples);
    std::erase_if(samples, [this](const auto& tile) {
        return std::find(trigger_faces_.begin(), trigger_faces_.end(), tile.face) == trigger_faces_.end();
    });
    return samples;
}

std::vector<PaintSurfaceSample> PaintFill::target_tiles() const
{
    std::vector<PaintSurfaceSample> all;
    for (const TargetBinding& target : targets_)
    {
        std::vector<PaintSurfaceSample> samples;
        target.surface->append_paint_surfaces(samples);
        std::erase_if(samples, [face = target.face](const auto& tile) { return tile.face != face; });
        all.insert(all.end(), samples.begin(), samples.end());
    }
    return all;
}

bool PaintFill::has_unowned_target_tile(PlayerTeam viewer) const
{
    std::vector<PaintSurfaceSample> samples;
    for (const TargetBinding& target : targets_)
    {
        samples.clear();
        target.surface->append_paint_surfaces(samples);
        for (const PaintSurfaceSample& tile : samples)
        {
            if (tile.face == target.face && tile.team != viewer)
            {
                return true;
            }
        }
    }
    return false;
}

float PaintFill::trigger_area(PlayerTeam team) const
{
    if (team == PlayerTeam::a) { return static_cast<float>(area_a_); }
    if (team == PlayerTeam::b) { return static_cast<float>(area_b_); }
    return static_cast<float>(total_ - area_a_ - area_b_);
}

PlayerTeam PaintFill::qualifying_leader() const
{
    return team_signage::team_for_leader(team_gate_contract::leader(
        static_cast<float>(area_a_), static_cast<float>(area_b_),
        static_cast<float>(total_), qualifying_share_));
}

void PaintFill::contact(PaintSurfaceFace face, PlayerTeam before, PlayerTeam after, int owner, float area)
{
    if (std::find(trigger_faces_.begin(), trigger_faces_.end(), face) == trigger_faces_.end()) { return; }
    if (before != after)
    {
        const double delta = static_cast<double>(area);
        if (before == PlayerTeam::a) { area_a_ -= delta; }
        if (before == PlayerTeam::b) { area_b_ -= delta; }
        if (after == PlayerTeam::a) { area_a_ += delta; }
        if (after == PlayerTeam::b) { area_b_ += delta; }
    }
    const PlayerTeam next = qualifying_leader();
    const bool first_post_unlock = unlocked_ && !active_contact_since_unlock_;
    // Only a qualifying contact from the leading team unlocks a pre-painted
    // trigger after 0:30, so an enemy shot cannot burst the swatch for them.
    if (first_post_unlock && next != PlayerTeam::none && next == after)
    {
        active_contact_since_unlock_ = true;
        pending_owner_ = owner;
    }
    if (next != leader_)
    {
        pending_owner_ = next != PlayerTeam::none && next == after ? owner : -1;
        leader_ = next;
    }
}

PaintFill::Events PaintFill::settle(float live_dt, float match_time_remaining)
{
    Events events{};
    if (!(live_dt > 0.0f)) { return events; }
    if (!unlocked_)
    {
        if (match_time_remaining >= 0.0f && match_time_remaining <= unlock_time_remaining_)
        {
            unlocked_ = true;
            unlock_age_ = 0.0f;
            events.unlocked = true;
        }
        return events;
    }
    unlock_age_ += live_dt;
    cooldown_remaining_ = std::max(0.0, cooldown_remaining_ - live_dt);
    if (last_team_ != PlayerTeam::none) { fill_age_ += live_dt; }
    if (cooldown_remaining_ > 0.0 || !active_contact_since_unlock_ ||
        leader_ == PlayerTeam::none || leader_ == last_team_) { return events; }

    changed_tiles_.clear();
    changed_groups_.clear();
    changed_groups_.reserve(targets_.size());
    for (const TargetBinding& target : targets_)
    {
        std::vector<PaintSurfaceSample> changed;
        target.surface->append_paint_surfaces(changed);
        std::erase_if(changed, [this, face = target.face](const auto& tile) {
            return tile.face != face || tile.team == leader_;
        });
        target.surface->fill_paint_face(target.face, leader_, pending_owner_);
        for (auto& tile : changed)
        {
            tile.team = leader_;
            tile.paint_owner = pending_owner_;
        }
        changed_tiles_.insert(changed_tiles_.end(), changed.begin(), changed.end());
        if (!changed.empty()) { changed_groups_.push_back(std::move(changed)); }
    }
    last_team_ = leader_;
    cooldown_remaining_ = cooldown_;
    fill_age_ = 0.0f;
    events.burst = true;
    return events;
}
