#include "game/pch.h"
#include "game/objects/terrain/paint_fill_draw.h"
#include "game/config/presentation/presentation_match.h"
#include "game/objects/terrain/paint_fill.h"
#include "game/objects/terrain/paper_card.h"
#include <cmath>

using namespace labrador;

namespace
{
    bool horizontal(PaintSurfaceFace face)
    {
        return face == PaintSurfaceFace::top || face == PaintSurfaceFace::bottom;
    }

    RectangleF tile_bounds(const PaintSurfaceSample& tile)
    {
        // The fill contract admits only fixed, axis-aligned faces.
        return { tile.corners[0], tile.corners[2] - tile.corners[0] };
    }

    // One mark for each exposed run, broken wherever another surface covers a
    // gap. Adjacent scoring tiles are already ordered along their shared face.
    template<class DrawRun>
    void for_each_run(const std::vector<PaintSurfaceSample>& tiles, DrawRun draw)
    {
        if (tiles.empty()) { return; }
        PaintSurfaceFace face = tiles.front().face;
        RectangleF run = tile_bounds(tiles.front());
        for (std::size_t index = 1; index < tiles.size(); ++index)
        {
            const PaintSurfaceSample& tile = tiles[index];
            const RectangleF box = tile_bounds(tile);
            const bool adjacent = horizontal(face) ?
                std::fabs(box.x - run.right()) <= 1e-3f :
                std::fabs(box.y - run.bottom()) <= 1e-3f;
            if (face == tile.face && adjacent)
            {
                run = RectangleF::union_of(run, box);
                continue;
            }
            draw(run, face);
            run = box;
            face = tile.face;
        }
        draw(run, face);
    }

    RectangleF marker(const RectangleF& run, PaintSurfaceFace face, const RectangleF& body,
        float size, bool shared_opposite = false)
    {
        const bool across = horizontal(face);
        const bool leading = face == PaintSurfaceFace::top || face == PaintSurfaceFace::left;
        const float raw_inside = across ? (leading ? body.bottom() - run.bottom() : run.top() - body.top()) :
            (leading ? body.right() - run.right() : run.left() - body.left());
        const float inside = shared_opposite ? raw_inside * 0.5f : raw_inside;
        size = std::min({ size, across ? run.width : run.height, inside });
        if (size <= 0.0f) { return RectangleF::zero; }
        const float x = across ? run.center().x - size / 2.0f : (leading ? run.right() : run.left() - size);
        const float y = across ? (leading ? run.bottom() : run.top() - size) : run.center().y - size / 2.0f;
        return { x, y, size, size };
    }
}

void draw_paint_fill(DrawList& list, const PaintFill& fill,
    const PaperCard& paper, const PaintFillPresentation& look, bool reduce_effects)
{
    const SpriteSheet* sheet = paper.sheet();
    const auto rect = [&](const RectangleF& box, const Colour& colour)
    {
        sheet->draw(list, paper.fill(), box, colour);
    };
    const bool unlocked = fill.unlocked();
    const auto draw_dashed = [&](const std::vector<PaintSurfaceSample>& tiles)
    {
        // Dormant Act-3 Flood-Fill Swatch: crisp Paint.exe dashed selection
        // marquee preview along trigger and target runs until 0:30 unlocks it.
        for_each_run(tiles, [&](const RectangleF& run, PaintSurfaceFace face)
        {
            const bool across = horizontal(face);
            const float low = across ? run.left() : run.top();
            const float high = across ? run.right() : run.bottom();
            const float dash = 14.0f;
            const float stroke = 3.0f;
            int step = 0;
            for (float cursor = low; cursor < high; cursor += dash, ++step)
            {
                const float span = std::min(dash, high - cursor);
                const Colour& colour = (step % 2 == 0) ? look.ink : look.paper;
                if (across)
                {
                    const float y = face == PaintSurfaceFace::top ? run.top() - stroke : run.bottom();
                    rect({ cursor, y, span, stroke }, colour);
                }
                else
                {
                    const float x = face == PaintSurfaceFace::left ? run.left() - stroke : run.right();
                    rect({ x, cursor, stroke, span }, colour);
                }
            }
        });
    };
    const auto draw_unlock_highlight = [&](const std::vector<PaintSurfaceSample>& tiles)
    {
        // Crisp Paint.exe highlight frame for the first 1.5s after Act-3 unlock.
        if (!unlocked || fill.unlock_time_remaining() <= 0.0f || fill.unlock_age() >= 1.5f) { return; }
        const bool pulse_paper = !reduce_effects &&
            static_cast<int>(fill.unlock_age() * 8.0f) % 2 == 1;
        const Colour& outer = pulse_paper ? look.paper : look.ink;
        const Colour& inner = pulse_paper ? look.ink : look.paper;
        for_each_run(tiles, [&](const RectangleF& run, PaintSurfaceFace face)
        {
            const bool across = horizontal(face);
            const float stroke = 5.0f;
            if (across)
            {
                const float y = face == PaintSurfaceFace::top ? run.top() - stroke - 2.0f : run.bottom() + 2.0f;
                rect({ run.left(), y, run.width, stroke }, outer);
                rect({ run.left() + 2.0f, y + 1.5f, std::max(0.0f, run.width - 4.0f), 2.0f }, inner);
            }
            else
            {
                const float x = face == PaintSurfaceFace::left ? run.left() - stroke - 2.0f : run.right() + 2.0f;
                rect({ x, run.top(), stroke, run.height }, outer);
                rect({ x + 1.5f, run.top() + 2.0f, 2.0f, std::max(0.0f, run.height - 4.0f) }, inner);
            }
        });
    };
    const auto draw_marks = [&](const std::vector<PaintSurfaceSample>& tiles, const RectangleF& body)
    {
        bool has_face[4] = {};
        for (const PaintSurfaceSample& tile : tiles)
        {
            has_face[static_cast<std::size_t>(tile.face)] = true;
        }
        const auto opposite_present = [&](PaintSurfaceFace face)
        {
            switch (face)
            {
            case PaintSurfaceFace::top: return has_face[static_cast<std::size_t>(PaintSurfaceFace::bottom)];
            case PaintSurfaceFace::bottom: return has_face[static_cast<std::size_t>(PaintSurfaceFace::top)];
            case PaintSurfaceFace::left: return has_face[static_cast<std::size_t>(PaintSurfaceFace::right)];
            case PaintSurfaceFace::right: return has_face[static_cast<std::size_t>(PaintSurfaceFace::left)];
            }
            return false;
        };
        for_each_run(tiles, [&](const RectangleF& run, PaintSurfaceFace face)
        {
            const RectangleF box = marker(run, face, body, look.mark_size, opposite_present(face));
            if (box.width <= 0.0f) { return; }
            const float cell = box.width / 9.0f;
            const auto glyph = [&](int x, int y, int w, int h, const Colour& colour)
            {
                rect({ box.x + static_cast<float>(x) * cell, box.y + static_cast<float>(y) * cell,
                    static_cast<float>(w) * cell, static_cast<float>(h) * cell }, colour);
            };
            rect(box, look.ink);
            glyph(1, 1, 7, 7, look.paper);
            if (!unlocked)
            {
                // Closed Paint.exe padlock while dormant before the Act-3 unlock.
                glyph(3, 2, 3, 1, look.ink);
                glyph(3, 3, 1, 1, look.ink);
                glyph(5, 3, 1, 1, look.ink);
                glyph(2, 4, 5, 3, look.ink);
                glyph(4, 5, 1, 1, look.paper);
                return;
            }
            // A poured drop over an open tray. During cooldown a horizontal
            // lid closes the tray. Both states read in ink on paper.
            glyph(4, 2, 1, 1, look.ink);
            glyph(3, 3, 3, 2, look.ink);
            glyph(2, 6, 5, 1, look.ink);
            if (fill.cooldown_remaining() > 0.0) { glyph(2, 5, 5, 1, look.ink); }
            else { glyph(2, 5, 1, 1, look.ink); glyph(6, 5, 1, 1, look.ink); }
        });
    };
    if (!unlocked)
    {
        draw_dashed(fill.trigger_geometry());
        for (const PaintFill::TargetGroup& group : fill.target_groups())
        {
            draw_dashed(group.tiles);
        }
    }
    else
    {
        draw_unlock_highlight(fill.trigger_geometry());
        for (const PaintFill::TargetGroup& group : fill.target_groups())
        {
            draw_unlock_highlight(group.tiles);
        }
    }
    draw_marks(fill.trigger_geometry(), fill.trigger_bounds());
    for (const PaintFill::TargetGroup& group : fill.target_groups())
    {
        draw_marks(group.tiles, group.bounds);
    }

    if (fill.changed_groups().empty() || fill.fill_age() >= look.sweep_seconds) { return; }
    for (const auto& changed : fill.changed_groups())
    {
        if (changed.empty()) { continue; }
        const bool across = horizontal(changed.front().face);
        const RectangleF first = tile_bounds(changed.front()), last = tile_bounds(changed.back());
        const float start = across ? first.left() : first.top();
        const float end = across ? last.right() : last.bottom();
        const float depth = across ? first.height : first.width;
        const float head = start + (end - start) * (fill.fill_age() / look.sweep_seconds);
        for_each_run(changed, [&](const RectangleF& run, PaintSurfaceFace)
        {
            // Reduced effects holds the completed stroke stationary for the same
            // beat. No pulse travels over friendly or buried tiles in either mode.
            const float low = across ? run.left() : run.top();
            const float high = across ? run.right() : run.bottom();
            const float left = reduce_effects ? low : std::max(low, head - depth * 0.5f);
            const float right = reduce_effects ? high : std::min(high, head + depth * 0.5f);
            if (right <= left) { return; }
            const float length = right - left;
            const float pen = depth * 0.5f;
            const RectangleF stroke = across ? RectangleF(left, run.center().y - pen / 2.0f, length, pen) :
                RectangleF(run.center().x - pen / 2.0f, left, pen, length);
            rect(stroke, look.ink);
            rect(across ? RectangleF(stroke.x, stroke.y, length, pen / 2.0f) :
                RectangleF(stroke.x, stroke.y, pen / 2.0f, length), look.paper);
        });
    }
}
