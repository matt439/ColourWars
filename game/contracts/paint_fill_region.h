#pragma once

#include <cstddef>
#include <vector>

// Authored/local face identity; a rigid pose may change its world normal.
enum class PaintSurfaceFace { top, bottom, left, right };

// One target face painted when a fill activates.
struct PaintFillTarget
{
    std::size_t object = 0;
    PaintSurfaceFace face = PaintSurfaceFace::top;
};

// Indices refer to the level's collision array, in its authored order.
struct PaintFillRegion
{
    std::size_t trigger_object = 0;
    std::vector<PaintSurfaceFace> trigger_faces;
    std::size_t target_object = 0;
    PaintSurfaceFace target_face = PaintSurfaceFace::top;
    // Every target face in authored order (always non-empty; front matches target_object/target_face).
    std::vector<PaintFillTarget> targets;
    // Remaining match seconds at which the fill unlocks (0 = unlocked from match start).
    float unlock_time_remaining = 0.0f;
    // Optional per-stage cooldown override in live match seconds (0 = use tuning.paint.fill.cooldown).
    float cooldown = 0.0f;
};
