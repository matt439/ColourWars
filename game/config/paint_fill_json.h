#pragma once

#include "game/contracts/fixed_slab_paint_geometry.h"
#include "game/contracts/level_format.h"
#include "game/contracts/paint_fill_region.h"
#include <rapidjson/document.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

// The game and standalone editor parse the same authored snapshot. Resolve
// names and face references once against its static scoring geometry.
namespace paint_fill_json
{
    namespace key = level_format::key;
    using Json = rapidjson::Value;

    [[noreturn]] inline void fail(const std::string& why)
    {
        throw std::invalid_argument("paint_fill: " + why);
    }

    inline const Json& member(const Json& object, const char* name)
    {
        if (!object.IsObject() || !object.HasMember(name)) { fail(std::string("missing '") + name + "'"); }
        return object[name];
    }

    // Unknown metadata is preserved. Each field defining the binding has one
    // meaning, even in a DOM which retains duplicate JSON member names.
    inline const Json& binding_member(const Json& object, const char* name)
    {
        const Json& value = member(object, name);
        const std::string_view key_name(name);
        for (const auto& item : object.GetObject())
        {
            if (&item.value != &value && std::string_view(item.name.GetString(), item.name.GetStringLength()) == key_name)
                fail("duplicate field '" + std::string(name) + "'");
        }
        return value;
    }

    inline std::string_view text(const Json& value)
    {
        if (!value.IsString() || !value.GetStringLength()) { fail("expected a non-empty string"); }
        return { value.GetString(), value.GetStringLength() };
    }

    inline float number(const Json& object, const char* name)
    {
        const Json& value = binding_member(object, name);
        if (!value.IsNumber() || !(std::abs(value.GetDouble()) <= static_cast<double>((std::numeric_limits<float>::max)())))
            fail(std::string("invalid coordinate '") + name + "'");
        return static_cast<float>(value.GetDouble());
    }

    inline PaintFaceRectangle rectangle(const Json& object)
    {
        const bool xywh = object.HasMember(key::rectangle);
        const Json& rect = binding_member(object, xywh ? key::rectangle : key::rectangle_tlbr);
        const float x = number(rect, xywh ? "x" : "left"), y = number(rect, xywh ? "y" : "top");
        const float w = xywh ? number(rect, "width") : number(rect, "right") - x;
        const float h = xywh ? number(rect, "height") : number(rect, "bottom") - y;
        if (!(w > 0 && h > 0)) { fail("expected a positive scoring rectangle"); }
        try { level_format::limit::check_object_rectangle(x, y, w, h); }
        catch (const std::invalid_argument& error)
        {
            fail(error.what());
        }
        return { x, y, x + w, y + h };
    }

    inline std::size_t resolve(const Json& objects, const Json& endpoint)
    {
        const auto name = text(binding_member(endpoint, "object"));
        std::optional<std::size_t> match;
        for (rapidjson::SizeType i = 0; i < objects.Size(); ++i)
        {
            const Json& object = objects[i];
            if (!object.IsObject() || !object.HasMember(key::name)) { continue; }
            const Json& value = binding_member(object, key::name);
            if (!value.IsString() || std::string_view(value.GetString(), value.GetStringLength()) != name) { continue; }
            if (match) { fail("ambiguous object '" + std::string(name) + "'"); }
            match = i;
        }
        if (!match) { fail("unknown object '" + std::string(name) + "'"); }
        const Json& object = objects[static_cast<rapidjson::SizeType>(*match)];
        if (text(binding_member(object, key::type)) != level_format::object_type::structure_paintable || object.HasMember(key::motion))
            fail("object '" + std::string(name) + "' must be a fixed StructurePaintable");
        return *match;
    }

    inline std::optional<PaintFillRegion> decode(const Json& root)
    {
        if (!root.IsObject() || !root.HasMember(key::paint_fill)) { return std::nullopt; }
        const Json& declaration = binding_member(root, key::paint_fill);
        const Json& trigger = binding_member(declaration, "trigger");
        const Json& target = binding_member(declaration, "target");
        const Json& objects = binding_member(root, key::collision_objects);
        if (!objects.IsArray()) { fail("collision_objects must be an array"); }
        try { level_format::limit::check_object_count(objects.Size()); }
        catch (const std::invalid_argument& error) { fail(error.what()); }
        const std::size_t primary_target_object = resolve(objects, target);
        PaintFillRegion region{ resolve(objects, trigger), {}, {} };
        std::vector<PaintFaceRectangle> flat;
        std::vector<PaintPolygon> slabs;
        for (const Json& object : objects.GetArray())
        {
            const auto type = text(binding_member(object, key::type));
            if (object.HasMember(key::motion)) { continue; }
            if (type == level_format::object_type::structure || type == level_format::object_type::structure_paintable)
                flat.push_back(rectangle(object));
            else if (type == level_format::object_type::fixed_slab_paintable)
            {
                const Json& slab = binding_member(object, key::slab);
                const auto rise = text(binding_member(slab, "rise"));
                if (rise != "left" && rise != "right") { fail("invalid slab rise"); }
                try
                {
                    slabs.push_back(authored_slab_paint_polygon(number(slab, "x"), number(slab, "y"), rise == "right"));
                }
                catch (const std::invalid_argument& error)
                {
                    fail(error.what());
                }
            }
        }
        struct ScoringFace
        {
            PaintSurfaceFace side;
            float edge;
            std::vector<std::pair<float, float>> intervals;
        };
        const auto face = [&](std::size_t index, const Json& field) -> ScoringFace
        {
            const auto name = text(field);
            const Json& object = objects[static_cast<rapidjson::SizeType>(index)];
            const bool along_x = name == "top" || name == "bottom";
            const bool leading = name == "top" || name == "left";
            if (!along_x && name != "left" && name != "right") { fail("unknown face '" + std::string(name) + "'"); }
            const Json& enabled = binding_member(binding_member(object, key::paintable_faces), std::string(name).c_str());
            if (!enabled.IsBool() || !enabled.GetBool()) { fail("disabled face '" + std::string(name) + "'"); }
            const PaintFaceRectangle rect = rectangle(object);
            const float edge = along_x ? (leading ? rect.top : rect.bottom) : (leading ? rect.left : rect.right);
            const auto intervals = exposed_paint_intervals(along_x ? rect.left : rect.top, along_x ? rect.right : rect.bottom,
                edge, along_x, leading, flat);
            auto exposed = clip_paint_polygons(intervals, along_x ? PaintPoint{ 0, edge } : PaintPoint{ edge, 0 },
                along_x ? PaintPoint{ 1, 0 } : PaintPoint{ 0, 1 }, slabs);
            if (exposed.empty()) { fail("buried or empty face '" + std::string(name) + "'"); }
            const auto side = along_x ? (leading ? PaintSurfaceFace::top : PaintSurfaceFace::bottom)
                : (leading ? PaintSurfaceFace::left : PaintSurfaceFace::right);
            return { side, edge, std::move(exposed) };
        };
        const ScoringFace destination = face(primary_target_object, binding_member(target, "face"));
        region.targets.push_back({ primary_target_object, destination.side });
        std::vector<ScoringFace> destinations;
        destinations.push_back(destination);
        if (declaration.HasMember("extra_targets"))
        {
            const Json& extra = binding_member(declaration, "extra_targets");
            if (!extra.IsArray()) { fail("extra_targets must be an array"); }
            for (const Json& entry : extra.GetArray())
            {
                const std::size_t object_index = resolve(objects, entry);
                const ScoringFace extra_face = face(object_index, binding_member(entry, "face"));
                for (const PaintFillTarget& existing : region.targets)
                {
                    if (existing.object == object_index && existing.face == extra_face.side)
                    { fail("duplicate target face"); }
                }
                region.targets.push_back({ object_index, extra_face.side });
                destinations.push_back(extra_face);
            }
        }
        if (declaration.HasMember(key::unlock_time_remaining))
        {
            const Json& unlock = binding_member(declaration, key::unlock_time_remaining);
            if (!unlock.IsNumber()) { fail("unlock_time_remaining must be a number"); }
            const double value = unlock.GetDouble();
            if (!(value >= 0.0 && value <= 3600.0)) { fail("unlock_time_remaining must be in [0, 3600]"); }
            region.unlock_time_remaining = static_cast<float>(value);
        }
        if (declaration.HasMember("cooldown"))
        {
            const Json& cd = binding_member(declaration, "cooldown");
            if (!cd.IsNumber()) { fail("cooldown must be a number"); }
            const double value = cd.GetDouble();
            const float narrowed = static_cast<float>(value);
            if (!(value > 0.0 && value <= 3600.0 && std::isfinite(narrowed) && narrowed > 0.0f))
            { fail("cooldown must be in (0, 3600]"); }
            region.cooldown = narrowed;
        }
        const Json& faces = binding_member(trigger, "faces");
        if (!faces.IsArray() || faces.Empty() || faces.Size() > 4) { fail("trigger.faces needs one to four distinct faces"); }
        for (const Json& value : faces.GetArray())
        {
            const ScoringFace source = face(region.trigger_object, value);
            if (std::find(region.trigger_faces.begin(), region.trigger_faces.end(), source.side) != region.trigger_faces.end())
                fail("duplicate trigger face");
            // Even distinct records can present the same strip. Only positive
            // exposed length on the same oriented edge is shared paint.
            for (const ScoringFace& dest : destinations)
            {
                if (source.side == dest.side && source.edge == dest.edge)
                {
                    auto target_strip = dest.intervals.begin();
                    for (const auto& strip : source.intervals)
                    {
                        while (target_strip != dest.intervals.end() && target_strip->second <= strip.first) { ++target_strip; }
                        if (target_strip == dest.intervals.end()) { break; }
                        if (target_strip->first < strip.second) { fail("trigger and target faces overlap"); }
                    }
                }
            }
            region.trigger_faces.push_back(source.side);
        }
        return region;
    }
}
