#pragma once

#include "game/objects/paintable_object.h"
#include "engine/math/rectanglef.h"

class StructurePaintable;

// Observes ordinary trigger paint in contact order. Only settle() can paint
// the receiving face(s), after all contacts for the live step are complete.
class PaintFill
{
public:
    struct TargetBinding
    {
        StructurePaintable* surface = nullptr;
        PaintSurfaceFace face = PaintSurfaceFace::top;
    };

    struct TargetGroup
    {
        labrador::RectangleF bounds;
        std::vector<PaintSurfaceSample> tiles;
    };

    struct Events
    {
        bool unlocked = false;
        bool burst = false;
    };

    PaintFill(StructurePaintable& trigger, std::vector<PaintSurfaceFace> trigger_faces,
        StructurePaintable& target, PaintSurfaceFace target_face,
        float qualifying_share, float cooldown);
    PaintFill(StructurePaintable& trigger, std::vector<PaintSurfaceFace> trigger_faces,
        std::vector<TargetBinding> targets, float qualifying_share, float cooldown,
        float unlock_time_remaining = 0.0f);
    ~PaintFill();
    PaintFill(const PaintFill&) = delete;
    PaintFill& operator=(const PaintFill&) = delete;

    Events settle(float live_dt, float match_time_remaining = -1.0f);
    bool unlocked() const { return unlocked_; }
    float unlock_time_remaining() const { return unlock_time_remaining_; }
    float unlock_age() const { return unlock_age_; }
    PlayerTeam leader() const { return leader_; }
    PlayerTeam last_team() const { return last_team_; }
    int pending_owner() const { return pending_owner_; }
    double cooldown_remaining() const { return cooldown_remaining_; }
    float fill_age() const { return fill_age_; }
    float trigger_total() const { return static_cast<float>(total_); }
    bool needs_trigger_tap() const { return unlocked_ && !active_contact_since_unlock_; }
    float trigger_area(PlayerTeam team) const;
    std::vector<PaintSurfaceSample> trigger_tiles() const;
    std::vector<PaintSurfaceSample> target_tiles() const;
    bool has_unowned_target_tile(PlayerTeam viewer) const;
    labrador::RectangleF trigger_bounds() const;
    const std::vector<PaintSurfaceSample>& trigger_geometry() const { return trigger_geometry_; }
    const std::vector<PaintSurfaceSample>& target_geometry() const { return target_geometry_; }
    const std::vector<TargetGroup>& target_groups() const { return target_groups_; }
    const std::vector<PaintSurfaceSample>& changed_tiles() const { return changed_tiles_; }
    const std::vector<std::vector<PaintSurfaceSample>>& changed_groups() const { return changed_groups_; }

private:
    StructurePaintable& trigger_;
    std::vector<PaintSurfaceFace> trigger_faces_;
    std::vector<TargetBinding> targets_;
    float qualifying_share_;
    float cooldown_;
    float unlock_time_remaining_ = 0.0f;
    bool unlocked_ = true;
    bool active_contact_since_unlock_ = true;
    float unlock_age_ = 0.0f;
    double cooldown_remaining_ = 0.0;
    float fill_age_ = 0.0f;
    double total_ = 0.0;
    double area_a_ = 0.0;
    double area_b_ = 0.0;
    PlayerTeam leader_ = PlayerTeam::none;
    PlayerTeam last_team_ = PlayerTeam::none;
    int pending_owner_ = -1;
    std::vector<PaintSurfaceSample> trigger_geometry_;
    std::vector<PaintSurfaceSample> target_geometry_;
    std::vector<TargetGroup> target_groups_;
    std::vector<PaintSurfaceSample> changed_tiles_;
    std::vector<std::vector<PaintSurfaceSample>> changed_groups_;

    void contact(PaintSurfaceFace face, PlayerTeam before, PlayerTeam after, int owner, float area);
    PlayerTeam qualifying_leader() const;
};
