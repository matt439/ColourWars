#pragma once

#include "game/contracts/paint_face_geometry.h"
#include "game/contracts/paint_polygon_geometry.h"
#include <cmath>
#include <limits>
#include <stdexcept>

// The fixed slab's one footprint: its top runs slab_span to the right and
// slab_rise up or down, and the slab is slab_thickness deep along its inward
// normal. The game's FixedSlabGeometry and the editor's slab helpers read
// these; canonical_slab_paint_polygon accepts no other footprint.
inline constexpr float slab_span = 160.0f;
inline constexpr float slab_rise = 80.0f;
inline constexpr float slab_thickness = 24.0f;
inline constexpr float slab_coordinate_limit = 65536.0f;

inline PaintPolygon slab_paint_corners(float x0, float y0, float x1, float y1, float nx, float ny)
{
    return { PaintPoint{ x0, y0 }, PaintPoint{ x1, y1 },
        PaintPoint{ x1 + nx * slab_thickness, y1 + ny * slab_thickness },
        PaintPoint{ x0 + nx * slab_thickness, y0 + ny * slab_thickness } };
}

inline void check_fixed_slab_endpoint(float x, float y, bool rises_right)
{
    if (!std::isfinite(x) || !std::isfinite(y) ||
        std::abs(x) > slab_coordinate_limit || std::abs(y) > slab_coordinate_limit)
    {
        throw std::invalid_argument("Fixed slab requires a finite endpoint within +/-65536.");
    }
    const float dy = rises_right ? -slab_rise : slab_rise;
    const float x1 = x + slab_span;
    const float y1 = y + dy;
    // At coordinates too large to retain this footprint the rounded box
    // could be narrower, flatter or degenerate despite finite input.
    if (!std::isfinite(x1) || !std::isfinite(y1) ||
        std::abs(x1) > slab_coordinate_limit || std::abs(y1) > slab_coordinate_limit ||
        x1 - x != slab_span || y1 - y != dy)
    {
        throw std::invalid_argument("Fixed slab endpoint precision cannot represent its fixed footprint.");
    }
}

inline PaintPolygon authored_slab_paint_polygon(float x, float y, bool rises_right)
{
    check_fixed_slab_endpoint(x, y, rises_right);
    const float dy = rises_right ? -slab_rise : slab_rise;
    const float length = std::hypot(slab_span, dy);
    const float nx = -dy / length, ny = slab_span / length;
    const float norm = std::sqrt(nx * nx + ny * ny);
    return slab_paint_corners(x, y, x + slab_span, y + dy, nx / norm, ny / norm);
}

// The authored top endpoints own static face adjacency. Reconstructing an OBB
// from its centre/normalized axes can move these joins by a few float ULPs and
// invent a paintable sliver. Correct only that known reconstruction here: no
// obstacle coordinate is rounded, and the actual collider/drawn tile pose stays
// unchanged. Four coordinate ULPs bound the centre/axis multiply-add sequence;
// a different footprint or larger correction is an error, not an area waiver.
inline PaintPolygon canonical_slab_paint_polygon(const PaintPolygon& represented,
    PaintPoint authored_start, PaintPoint authored_end, PaintPoint inward)
{
    const auto as_float = [](double value)
    {
        const float result = static_cast<float>(value);
        if (!std::isfinite(result)) { throw std::invalid_argument("Fixed slab paint coordinates must be finite"); }
        return result;
    };
    const float x0 = as_float(authored_start.x), y0 = as_float(authored_start.y);
    const float x1 = as_float(authored_end.x), y1 = as_float(authored_end.y);
    const float nx = as_float(inward.x), ny = as_float(inward.y);
    if (x1 - x0 != slab_span || std::abs(y1 - y0) != slab_rise || !(ny > 0.0f))
    { throw std::invalid_argument("Fixed slab paint requires the selected authored footprint and inward axis"); }
    const PaintPolygon result = slab_paint_corners(x0, y0, x1, y1, nx, ny);
    for (std::size_t index = 0; index < result.size(); ++index)
    {
        const auto checked = [&](double actual, double canonical)
        {
            (void)as_float(actual);
            const float new_value = as_float(canonical);
            const float scale = std::max(slab_span, std::abs(new_value));
            const float ulp = std::nextafter(scale, std::numeric_limits<float>::infinity()) - scale;
            if (!std::isfinite(ulp) || std::abs(actual - canonical) > 4.0 * ulp)
            { throw std::invalid_argument("Fixed slab paint reconstruction exceeds four coordinate ULPs"); }
        };
        checked(represented[index].x, result[index].x);
        checked(represented[index].y, result[index].y);
    }
    return result;
}

// Exposed intervals are measured in the unchanged local face units. Use the
// canonical authored adjacency polygon for clipping in both runtime/editor.
inline std::vector<std::pair<float, float>> exposed_slab_paint_edge(const PaintPolygon& polygon,
    float extent, bool along_x, bool leading, std::span<const PaintFaceRectangle> obstacles)
{
    if (!std::isfinite(extent) || !(extent > 0.0f))
    { throw std::invalid_argument("A fixed slab requires a finite positive paint edge extent"); }
    const std::size_t begin_index = along_x ? (leading ? 0u : 3u) : (leading ? 0u : 1u);
    const std::size_t end_index = along_x ? (leading ? 1u : 2u) : (leading ? 3u : 2u);
    const PaintPoint start = polygon[begin_index], finish = polygon[end_index];
    const PaintPoint direction{ (finish.x - start.x) / extent, (finish.y - start.y) / extent };
    const PaintPoint top{ polygon[1].x - polygon[0].x, polygon[1].y - polygon[0].y };
    const PaintPoint normal{ polygon[3].x - polygon[0].x, polygon[3].y - polygon[0].y };
    const double sign = leading ? -1.0 : 1.0;
    const PaintPoint outside = along_x ? PaintPoint{ normal.x * sign, normal.y * sign }
        : PaintPoint{ top.x * sign, top.y * sign };
    std::vector<std::pair<double, double>> covered;
    for (const auto& obstacle : obstacles)
    {
        if (!std::isfinite(obstacle.left) || !std::isfinite(obstacle.right) ||
            !std::isfinite(obstacle.top) || !std::isfinite(obstacle.bottom) ||
            !(obstacle.right > obstacle.left && obstacle.bottom > obstacle.top))
        { throw std::invalid_argument("A fixed slab needs finite positive paint obstacles"); }
        double first = 0.0, last = extent;
        const auto clip_axis = [&](double origin, double rate, double low, double high)
        {
            if (rate == 0.0) { return origin >= low && origin <= high; }
            double a = (low - origin) / rate, b = (high - origin) / rate;
            if (a > b) { std::swap(a, b); }
            first = std::max(first, a); last = std::min(last, b);
            return first < last;
        };
        if (!clip_axis(start.x, direction.x, obstacle.left, obstacle.right) ||
            !clip_axis(start.y, direction.y, obstacle.top, obstacle.bottom) ||
            !(first < last)) { continue; }
        const double middle = first + (last - first) / 2.0;
        const auto enters = [](double point, double low, double high, double outward)
        {
            return (point > low && point < high) ||
                (point == low && outward > 0.0) || (point == high && outward < 0.0);
        };
        if (enters(start.x + direction.x * middle, obstacle.left, obstacle.right, outside.x) &&
            enters(start.y + direction.y * middle, obstacle.top, obstacle.bottom, outside.y))
        { covered.emplace_back(first, last); }
    }
    std::sort(covered.begin(), covered.end());
    std::vector<std::pair<float, float>> result;
    double cursor = 0.0;
    for (const auto& interval : covered)
    {
        const float begin = static_cast<float>(cursor);
        const float end = static_cast<float>(interval.first);
        if (begin < end) { result.emplace_back(begin, end); }
        cursor = std::max(cursor, interval.second);
    }
    const float tail_begin = static_cast<float>(cursor);
    if (tail_begin < extent) { result.emplace_back(tail_begin, extent); }
    return result;
}
