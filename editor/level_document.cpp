#include "editor/level_document.h"
#include "editor/level_document_impl.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "editor/content_catalog.h"
#include "editor/level_json.h"
#include "editor/path_text.h"
#include "editor/prepared_file.h"
#include "editor/motion_authoring.h"
#include "editor/slab_authoring.h"
#include "editor/new_level_template.h"
#include "game/contracts/level_format.h"
#include <rapidjson/pointer.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <fstream>
#include <limits>
#include <set>
#include <string_view>
#include <system_error>
#include <utility>

namespace colourwars_editor
{
    using namespace level_json;
    using namespace level_document_detail;

    namespace
    {
        constexpr std::array<const char*, 4> bounds_labels = {
            "Out of bounds", "Camera bounds", "Zoom start", "Zoom finish" };
        // One list label per level_format bounds key, in its order.
        static_assert(bounds_labels.size() == level_format::bounds_keys.size());
    }

    namespace level_document_detail
    {
        Json& entry_json(Document& document, const Entry& entry)
        {
            switch (entry.kind)
            {
            case EntryKind::level:
                return document;
            case EntryKind::bounds:
                if (entry.index >= bounds_names.size())
                {
                    fail("The selected bounds no longer exist.");
                }
                return member(member(document, key::level_bounds), bounds_names[entry.index]);
            default:
                break;
            }
            Json* values = nullptr;
            if (entry.kind == EntryKind::spawn_a || entry.kind == EntryKind::spawn_b)
            {
                values = &member(member(document, key::spawn_locations),
                    entry.kind == EntryKind::spawn_a ? key::team_a : key::team_b);
            }
            else if (entry.kind == EntryKind::station)
            {
                if (!document.HasMember(key::stations)) { fail("The selected entry no longer exists."); }
                values = &member(document, key::stations);
            }
            else
            {
                values = &member(document,
                    entry.kind == EntryKind::collision ? key::collision_objects : key::non_collision_objects);
            }
            if (!values->IsArray() || entry.index >= values->Size())
            {
                fail("The selected entry no longer exists.");
            }
            return (*values)[static_cast<rapidjson::SizeType>(entry.index)];
        }

        Json& entry_array(Document& document, EntryKind kind)
        {
            if (kind == EntryKind::spawn_a || kind == EntryKind::spawn_b)
            {
                return member(member(document, key::spawn_locations),
                    kind == EntryKind::spawn_a ? key::team_a : key::team_b);
            }
            if (kind == EntryKind::station)
            {
                // A level without stations gains the optional array on its first.
                if (!document.HasMember(key::stations))
                {
                    document.AddMember(rapidjson::StringRef(key::stations), Json(rapidjson::kArrayType), document.GetAllocator());
                }
                return member(document, key::stations);
            }
            if (kind == EntryKind::collision || kind == EntryKind::decoration)
            {
                return member(document,
                    kind == EntryKind::collision ? key::collision_objects : key::non_collision_objects);
            }
            fail("Level metadata and bounds cannot be duplicated or deleted.");
        }

        Entry labelled(const std::vector<Entry>& entries, const Entry& added)
        {
            for (const Entry& entry : entries)
            {
                if (same_entry(entry, added)) { return entry; }
            }
            return added;
        }

        void set_number(Json& object, const char* name, double value)
        {
            Json& target = member(object, name);
            if (!target.IsNumber() || target.GetDouble() != value) { target.SetDouble(value); }
        }
    }

    namespace
    {
        Json rectangle_json(const Rect& rectangle, Allocator& allocator)
        {
            Json value(rapidjson::kObjectType);
            value.AddMember("x", rectangle.x, allocator);
            value.AddMember("y", rectangle.y, allocator);
            value.AddMember("width", rectangle.width, allocator);
            value.AddMember("height", rectangle.height, allocator);
            return value;
        }

        void write_rectangle(Json& object, const Rect& rectangle)
        {
            set_number(object, "x", rectangle.x);
            set_number(object, "y", rectangle.y);
            set_number(object, "width", rectangle.width);
            set_number(object, "height", rectangle.height);
        }
    }

    namespace level_document_detail
    {
        bool matches_saved_source(std::istream& input, std::string_view baseline)
        {
            constexpr const char* read_error = "Could not read the complete saved level file. "
                "Use Save As to preserve your edits in another file.";
            std::array<char, 8 * 1024> chunk;
            while (!baseline.empty())
            {
                const std::size_t size = (std::min)(baseline.size(), chunk.size());
                input.read(chunk.data(), static_cast<std::streamsize>(size));
                if (input.bad()) { fail(read_error); }
                if (!input || std::string_view(chunk.data(), size) != baseline.substr(0, size))
                { return false; }
                baseline.remove_prefix(size);
            }
            const bool has_trailing_byte = input.get() != std::char_traits<char>::eof();
            if (input.bad()) { fail(read_error); }
            return !has_trailing_byte && input.eof();
        }

        void move_shape(Json& object, const Rect& rectangle)
        {
            if (string(object, key::type) == object_type::fixed_slab_paintable)
            { move_slab(object, rectangle); return; }
            if (string(object, key::type) == object_type::structure_ramp)
            {
                const Rect old = object_rectangle(object);
                Json& triangle = member(object, key::triangle);
                for (int index = 1; index <= 3; ++index)
                {
                    const std::string x = "x" + std::to_string(index);
                    const std::string y = "y" + std::to_string(index);
                    set_number(triangle, x.c_str(), rectangle.x +
                        (number(triangle, x.c_str()) - old.x) / old.width * rectangle.width);
                    set_number(triangle, y.c_str(), rectangle.y +
                        (number(triangle, y.c_str()) - old.y) / old.height * rectangle.height);
                }
            }
            else if (object.HasMember(key::rectangle)) { write_rectangle(object[key::rectangle], rectangle); }
            else
            {
                Json& value = member(object, key::rectangle_tlbr);
                set_number(value, "left", rectangle.x);
                set_number(value, "top", rectangle.y);
                set_number(value, "right", rectangle.x + rectangle.width);
                set_number(value, "bottom", rectangle.y + rectangle.height);
            }
        }
    }

    namespace
    {
        std::string escaped_key(std::string_view key)
        {
            std::string result;
            for (char character : key)
            {
                if (character == '~') { result += "~0"; }
                else if (character == '/') { result += "~1"; }
                else { result += character; }
            }
            return result;
        }

        void append_properties(const Json& value, const std::string& prefix,
            std::vector<Property>& properties)
        {
            for (auto it = value.MemberBegin(); it != value.MemberEnd(); ++it)
            {
                const std::string name(it->name.GetString(), it->name.GetStringLength());
                // Keep an empty first token distinct from an absolute root field.
                const std::string path = prefix.empty() && name.empty() ? "/" : prefix + escaped_key(name);
                if (it->value.IsObject()) { append_properties(it->value, path + "/", properties); }
                else if (it->value.IsString())
                {
                    properties.push_back({ path, path,
                        std::string(it->value.GetString(), it->value.GetStringLength()), false, false });
                }
                else if (it->value.IsNumber() || it->value.IsBool())
                {
                    std::string text = json_text(it->value);
                    text.pop_back();
                    properties.push_back({ path, path, text, it->value.IsNumber(), it->value.IsBool() });
                }
            }
        }

        std::string object_label(const Json& object, std::size_t index)
        {
            if (object.HasMember(key::name) && object[key::name].IsString())
            {
                return string(object, key::name);
            }
            return string(object, key::type) + " " + std::to_string(index + 1);
        }

        bool is_point(EntryKind kind)
        {
            return kind == EntryKind::spawn_a || kind == EntryKind::spawn_b || kind == EntryKind::station;
        }

        // The first of base, base_2, base_3, ... (base_1, base_2, ... when
        // numbered) that no station in the document already uses.
        std::string unused_station_name(const Document& document, const std::string& base, bool numbered)
        {
            std::vector<std::string> names;
            if (document.HasMember(key::stations) && document[key::stations].IsArray())
            {
                for (const Json& station : document[key::stations].GetArray())
                {
                    if (station.IsObject() && station.HasMember(key::name) && station[key::name].IsString())
                    {
                        names.emplace_back(station[key::name].GetString(), station[key::name].GetStringLength());
                    }
                }
            }
            for (std::size_t number = 1;; ++number)
            {
                std::string name = numbered || number > 1 ? base + "_" + std::to_string(number) : base;
                if (std::find(names.begin(), names.end(), name) == names.end()) { return name; }
            }
        }

        std::filesystem::path save_target(const std::filesystem::path& path)
        {
            return std::filesystem::absolute(path).lexically_normal().make_preferred();
        }

        bool same_save_target(const std::filesystem::path& path,
            const std::filesystem::path& baseline)
        {
            const std::filesystem::path target = save_target(path);
            if (CompareStringOrdinal(target.c_str(), -1, baseline.c_str(), -1, TRUE) == CSTR_EQUAL)
            { return true; }
            std::error_code error;
            return std::filesystem::equivalent(target, baseline, error) && !error;
        }

        void check_saved_source(const std::filesystem::path& path, const std::string& baseline)
        {
            std::ifstream input(path, std::ios::binary);
            if (!input)
            {
                fail("Could not read the saved level file. It may have been removed or opened exclusively. "
                    "Use Save As to preserve your edits in another file.");
            }
            if (!matches_saved_source(input, baseline))
            {
                fail("The level file has changed outside this editor since it was loaded or saved. "
                    "Use Save As to preserve your edits in another file.");
            }
        }
    }

    LevelDocument::LevelDocument() : LevelDocument(std::filesystem::path{}) {}
    LevelDocument::LevelDocument(const std::filesystem::path& motion_tuning) : impl_(std::make_unique<Impl>())
    {
        impl_->motion_tuning = motion_tuning;
        create();
    }
    LevelDocument::~LevelDocument() = default;

    void LevelDocument::create()
    {
        // The template's _comment describes the template file, not the new level.
        Document document = parse(new_level_template);
        document.RemoveMember("_comment");
        if (!document.HasMember(key::format))
        {
            document.AddMember(rapidjson::StringRef(key::format), level_format::current, document.GetAllocator());
        }
        validate_document(document, impl_->motion_tuning);
        auto next = std::make_unique<Impl>();
        next->motion_tuning = impl_->motion_tuning;
        next->history.push_back(json_text(document));
        next->document.Swap(document);
        impl_.swap(next);
    }

    void LevelDocument::load(const std::filesystem::path& path)
    {
        const std::string source = "Level file '" + path_text(path) + "': ";
        std::ifstream input(path, std::ios::binary);
        if (!input) { fail(source + "Could not open the level file."); }
        // Stop at the format's file limit, which the game applies at load.
        std::string text;
        char chunk[64 * 1024];
        while (input.read(chunk, sizeof(chunk)) || input.gcount() > 0)
        {
            text.append(chunk, static_cast<std::size_t>(input.gcount()));
            try { level_format::limit::check_file_bytes(text.size()); }
            catch (const std::invalid_argument& error) { fail(source + "The file " + error.what() + "."); }
        }
        if (input.bad()) { fail(source + "Could not read the complete level file."); }
        // The nesting limit, before the parser recurses through the text.
        try { level_format::limit::check_nesting(text); }
        catch (const std::invalid_argument& error) { fail(source + "The file " + error.what() + "."); }
        Document document;
        try
        {
            document = parse(text);
            validate_document(document, impl_->motion_tuning);
        }
        catch (const std::exception& error) { fail(source + error.what()); }
        auto next = std::make_unique<Impl>();
        next->motion_tuning = impl_->motion_tuning;
        next->path = path;
        next->source_path = save_target(path);
        next->source_bytes = text;
        next->saved = json_text(document);
        next->history.push_back(next->saved);
        next->document.Swap(document);
        impl_.swap(next);
    }

    void LevelDocument::save(const std::filesystem::path& path)
    {
        validate_document(impl_->document, impl_->motion_tuning);
        if (path.empty()) { fail("Choose a level file before saving."); }
        if (std::filesystem::exists(path) && !std::filesystem::is_regular_file(path))
        {
            fail("The save destination is not a regular file.");
        }
        const bool replacing_source = !impl_->path.empty() && same_save_target(path, impl_->source_path);
        if (replacing_source) { check_saved_source(path, impl_->source_bytes); }
        // Allocate document-state updates before committing any filesystem change.
        // Saving upgrades a legacy file, but a failed write must leave even
        // its omitted format field and undo/redo history untouched.
        Document saved_document;
        saved_document.CopyFrom(impl_->document, saved_document.GetAllocator());
        if (!saved_document.HasMember(key::format))
        {
            saved_document.AddMember(rapidjson::StringRef(key::format), level_format::current, saved_document.GetAllocator());
        }
        std::filesystem::path saved_path = path;
        std::filesystem::path source_path = save_target(path);
        std::string saved_text = json_text(saved_document);
        // The game would refuse the file at load; refuse before writing it.
        try
        {
            level_format::limit::check_file_bytes(saved_text.size());
            level_format::limit::check_nesting(saved_text);
        }
        catch (const std::invalid_argument& error) { fail(std::string("The saved level ") + error.what() + "."); }
        std::string source_bytes = saved_text;
        // Only the current snapshot changes; the rest of the history is not
        // copied (HYG#97).
        std::string saved_snapshot = saved_text;
        // A sibling temporary guarantees a same-volume rename, and its unique
        // name keeps two editor processes saving at once apart.
        PreparedFile temporary(path, "editor", ".tmp", saved_text);
        // Another writer may have changed the destination while the temporary
        // was written. Refuse before replacement, retaining both authors' work.
        if (replacing_source) { check_saved_source(path, impl_->source_bytes); }
        temporary.replace(path);
        impl_->document.Swap(saved_document);
        impl_->history[impl_->history_index].swap(saved_snapshot);
        impl_->path.swap(saved_path);
        impl_->saved.swap(saved_text);
        impl_->source_path.swap(source_path);
        impl_->source_bytes.swap(source_bytes);
    }

    std::vector<Entry> LevelDocument::entries() const
    {
        const Document& document = impl_->document;
        std::vector<Entry> result{ { EntryKind::level, 0, "Level settings" } };
        for (std::size_t index = 0; index < bounds_names.size(); ++index)
        {
            result.push_back({ EntryKind::bounds, index, bounds_labels[index] });
        }
        for (const auto& [kind, name] : {
            std::pair{ EntryKind::spawn_a, key::team_a }, std::pair{ EntryKind::spawn_b, key::team_b } })
        {
            const Json& points = array(member(document, key::spawn_locations), name);
            for (rapidjson::SizeType index = 0; index < points.Size(); ++index)
            {
                result.push_back({ kind, index, std::string(kind == EntryKind::spawn_a ? "Team A spawn " :
                    "Team B spawn ") + std::to_string(index + 1) });
            }
        }
        if (document.HasMember(key::stations))
        {
            const Json& stations = array(document, key::stations);
            for (rapidjson::SizeType index = 0; index < stations.Size(); ++index)
            {
                result.push_back({ EntryKind::station, index, "Station " + string(stations[index], key::name) });
            }
        }
        for (const auto& [kind, name] : { std::pair{ EntryKind::collision, key::collision_objects },
            std::pair{ EntryKind::decoration, key::non_collision_objects } })
        {
            const Json& objects = array(document, name);
            for (rapidjson::SizeType index = 0; index < objects.Size(); ++index)
            {
                result.push_back({ kind, index, object_label(objects[index], index) });
            }
        }
        return result;
    }

    Rect LevelDocument::rectangle(const Entry& entry) const
    {
        const Json& value = entry_json(impl_->document, entry);
        if (entry.kind == EntryKind::level)
        {
            return plain_rectangle(member(member(value, key::level_bounds), key::camera_bounds));
        }
        if (entry.kind == EntryKind::bounds) { return plain_rectangle(value); }
        if (is_point(entry.kind))
        {
            const MotionPlayerSize player = impl_->marker_size();
            return { number(value, "x"), number(value, "y"), player.width, player.height };
        }
        return object_rectangle(value);
    }

    void LevelDocument::set_rectangle(const Entry& entry, const Rect& rectangle)
    {
        check_rectangle(rectangle);
        impl_->mutate([&](Document& document)
        {
            Json& value = entry_json(document, entry);
            if (entry.kind == EntryKind::level) { fail("Select a bounds rectangle to change the level bounds."); }
            if (entry.kind == EntryKind::bounds) { write_rectangle(value, rectangle); }
            else if (is_point(entry.kind))
            {
                // A station's lesson area stays put; the shared rule refuses a
                // move that leaves it.
                set_number(value, "x", rectangle.x);
                set_number(value, "y", rectangle.y);
            }
            else { move_shape(value, rectangle); }
        });
    }

    void LevelDocument::move_group(const std::vector<Entry>& entries, double dx, double dy)
    {
        if (entries.empty() || (dx == 0.0 && dy == 0.0)) { return; }
        impl_->mutate([&](Document& document)
        {
            std::set<std::pair<EntryKind, std::size_t>> visited;
            for (const Entry& entry : entries)
            {
                if (!visited.emplace(entry.kind, entry.index).second) { continue; }
                if (entry.kind == EntryKind::level || entry.kind == EntryKind::bounds)
                    fail("Select objects, spawns or stations for a group move.");
                Rect moved = rectangle(entry);
                moved.x += dx;
                moved.y += dy;
                check_rectangle(moved);
                Json& object = entry_json(document, entry);
                if (is_point(entry.kind))
                {
                    set_number(object, "x", moved.x);
                    set_number(object, "y", moved.y);
                }
                else { move_shape(object, moved); }
            }
        });
    }

    void LevelDocument::align_origin(const Entry& entry, int grid)
    {
        if (grid <= 0) { fail("Grid spacing must be positive."); }
        if (entry.kind == EntryKind::level) { fail("Select geometry before aligning its origin."); }
        const Json& value = entry_json(impl_->document, entry);
        const bool fixed_slab = entry.kind == EntryKind::collision && string(value, key::type) == object_type::fixed_slab_paintable;
        Rect aligned;
        if (fixed_slab)
        {
            const Json& origin = member(value, key::slab);
            aligned.x = number(origin, "x"); aligned.y = number(origin, "y");
        }
        else { aligned = rectangle(entry); }
        const double x = std::round(aligned.x / grid) * grid;
        const double y = std::round(aligned.y / grid) * grid;
        if (x == aligned.x && y == aligned.y) { return; }
        aligned.x = x; aligned.y = y;
        impl_->mutate([&](Document& document)
        {
            Json& object = entry_json(document, entry);
            if (fixed_slab)
            {
                Json& origin = member(object, key::slab);
                set_number(origin, "x", x); set_number(origin, "y", y);
            }
            else if (entry.kind == EntryKind::bounds) { write_rectangle(object, aligned); }
            else if (is_point(entry.kind))
            {
                set_number(object, "x", x); set_number(object, "y", y);
            }
            else { move_shape(object, aligned); }
        });
    }

    std::optional<MotionGuide> LevelDocument::motion_guide(const Entry& entry,
        const std::optional<Rect>& preview) const
    {
        if (entry.kind != EntryKind::collision) { return std::nullopt; }
        const Json& object = entry_json(impl_->document, entry);
        if (!object.HasMember(key::motion)) { return std::nullopt; }
        return object_motion_guide(object, load_motion_player_size(impl_->motion_tuning), preview);
    }

    std::optional<PaintPolygon> LevelDocument::slab_guide(const Entry& entry,
        const std::optional<Rect>& preview) const
    {
        if (entry.kind != EntryKind::collision) { return std::nullopt; }
        const Json& object = entry_json(impl_->document, entry);
        if (string(object, key::type) != object_type::fixed_slab_paintable) { return std::nullopt; }
        if (!preview) { return decode_slab(object).corners; }
        Document candidate;
        candidate.CopyFrom(object, candidate.GetAllocator());
        move_slab(candidate, *preview);
        return decode_slab(candidate).corners;
    }

    std::vector<Property> LevelDocument::properties(const Entry& entry) const
    {
        const Json& value = entry_json(impl_->document, entry);
        std::vector<Property> result;
        if (entry.kind == EntryKind::level)
        {
            // Bounds and object arrays have their own canvas selections.
            Document metadata;
            metadata.CopyFrom(value, metadata.GetAllocator());
            metadata.RemoveMember(key::level_bounds);
            metadata.RemoveMember(key::spawn_locations);
            metadata.RemoveMember(key::collision_objects);
            metadata.RemoveMember(key::non_collision_objects);
            // Show the runtime default without changing the source document
            // (pinned by scripts/probes/level_editor/field_checks.cpp).
            if (!metadata.HasMember(key::include_in_random))
            {
                metadata.AddMember(rapidjson::StringRef(key::include_in_random), true, metadata.GetAllocator());
            }
            const bool has_backdrop = metadata.HasMember(key::backdrop);
            append_properties(metadata, "", result);
            if (!has_backdrop)
            {
                result.push_back({ key::backdrop, "backdrop (crossfeed_canvas)", "", false, false });
            }
        }
        else if (entry.kind == EntryKind::station)
        {
            // The lesson block is preserved as written, with no controls.
            Document fields;
            fields.CopyFrom(value, fields.GetAllocator());
            fields.RemoveMember(key::lesson);
            append_properties(fields, "", result);
            for (Property& property : result)
            {
                if (property.path == key::name) { property.label = "name (a-z, 0-9 and _; unique)"; }
            }
        }
        else { append_properties(value, "", result); }
        if (entry.kind == EntryKind::collision && value.HasMember(key::motion))
        {
            const Json& motion = value[key::motion];
            // A lift heads up or down (ROAD#28); a horizontal mover right or left.
            const bool lift = motion.IsObject() && motion.HasMember("type") && motion["type"].IsString() &&
                string(motion, "type") == "vertical";
            for (Property& property : result)
            {
                if (property.path == "motion/type") { property.label = "motion/type (read-only)"; }
                else if (property.path == "motion/travel_x") { property.label = "motion/travel_x (world units)"; }
                else if (property.path == "motion/travel_y")
                { property.label = "motion/travel_y (world units down from the top anchor)"; }
                else if (property.path == "motion/period") { property.label = "motion/period (round-trip seconds)"; }
                else if (property.path == "motion/phase") { property.label = "motion/phase (cycles [0,1))"; }
                else if (property.path == "motion/drive") { property.label = "motion/drive (cycle or paint)"; }
                else if (property.path == "motion/team_a_heads")
                { property.label = lift ? "motion/team_a_heads (up or down)" : "motion/team_a_heads (right or left)"; }
            }
            const bool paint = motion.IsObject() && motion.HasMember("drive") && motion["drive"].IsString() &&
                string(motion, "drive") == "paint";
            if (paint)
            {
                for (Property& property : result)
                {
                    if (property.path == "motion/phase")
                    {
                        property.label = lift ? "motion/phase (paint: 0 top to 0.5 bottom)"
                            : "motion/phase (paint: 0 left end to 0.5 right end)";
                    }
                }
            }
            // An absent drive is the runtime's cycle; show it so the drive can
            // be switched without hand-editing the file.
            if (motion.IsObject() && !motion.HasMember("drive"))
            { result.push_back({ "motion/drive", "motion/drive (cycle or paint)", "cycle", false, false }); }
        }
        if (entry.kind == EntryKind::collision && value.HasMember(key::gate))
        {
            for (Property& property : result)
            {
                if (property.path == key::gate) { property.label = "gate (paint: open to the team holding more of it)"; }
            }
        }
        if (entry.kind == EntryKind::collision && value.HasMember(key::collision_type) &&
            value[key::collision_type].IsString())
        {
            // material is optional and open-ended in the inspector's string edit,
            // so name the values this collision tag accepts; an empty value is the
            // legacy stretched draw and applying one adds the field.
            const std::string allowed = level_format::allowed_materials(string(value, key::collision_type));
            const auto existing = std::find_if(result.begin(), result.end(),
                [](const Property& property) { return property.path == key::material; });
            if (existing != result.end()) { existing->label = "material (" +
                (string(value, key::type) == object_type::fixed_slab_paintable ?
                std::string(level_format::fixed_slab_material) : allowed) + ")"; }
            else if (!allowed.empty())
            {
                result.push_back({ key::material, "material (" + allowed + ")", "", false, false });
            }
        }
        return result;
    }

    void LevelDocument::set_property(const Entry& entry, const std::string& path,
        const std::string& value)
    {
        impl_->mutate([&](Document& document)
        {
            Json& object = entry_json(document, entry);
            const std::string pointer_text = path.starts_with('/') ? path : "/" + path;
            const rapidjson::Pointer pointer(pointer_text.data(), pointer_text.size());
            if (!pointer.IsValid()) { fail("Invalid property path."); }
            if (entry.kind == EntryKind::station &&
                (pointer_text == "/lesson" || pointer_text.starts_with("/lesson/")))
            {
                fail("A station's lesson is kept as written; edit it in the level file.");
            }
            Json* target = pointer.Get(object);
            if (target == nullptr && entry.kind == EntryKind::level &&
                pointer_text == "/include_in_random")
            {
                if (value != "true" && value != "false") { fail("Use true or false for this property."); }
                object.AddMember(rapidjson::StringRef(key::include_in_random), value == "true", document.GetAllocator());
                return;
            }
            if (entry.kind == EntryKind::level && pointer_text == "/backdrop")
            {
                if (value.empty()) { object.RemoveMember(key::backdrop); return; }
                if (target == nullptr)
                {
                    object.AddMember(rapidjson::StringRef(key::backdrop),
                        Json(value.data(), static_cast<rapidjson::SizeType>(value.size()), document.GetAllocator()),
                        document.GetAllocator());
                    return;
                }
            }
            if (pointer_text == "/gate" && entry.kind == EntryKind::collision && value.empty())
            {
                // Clearing the gate leaves an ordinary paintable block.
                object.RemoveMember(key::gate);
                return;
            }
            if (pointer_text == "/material" && entry.kind == EntryKind::collision)
            {
                // Clearing the material returns the object to the legacy draw.
                if (value.empty()) { object.RemoveMember(key::material); return; }
                if (target == nullptr)
                {
                    object.AddMember(rapidjson::StringRef(key::material),
                        Json(value.data(), static_cast<rapidjson::SizeType>(value.size()), document.GetAllocator()),
                        document.GetAllocator());
                    return;
                }
            }
            if (entry.kind == EntryKind::collision && object.HasMember(key::motion) && object[key::motion].IsObject() &&
                (pointer_text == "/motion/drive" || pointer_text == "/motion/team_a_heads"))
            {
                // A drive switch carries its heading with it: paint gains team A
                // heading right (a lift, up) unless it already has one, and cycle (or a
                // cleared drive, which is the cycle default) sheds it. Anything
                // else is written as typed and the shared drive rule refuses it.
                Json& motion = object[key::motion];
                Allocator& allocator = document.GetAllocator();
                const auto put = [&](const char* key, const std::string& text)
                {
                    if (motion.HasMember(key)) { motion.RemoveMember(key); }
                    motion.AddMember(Json(key, allocator),
                        Json(text.data(), static_cast<rapidjson::SizeType>(text.size()), allocator), allocator);
                };
                if (pointer_text == "/motion/team_a_heads")
                {
                    if (value.empty()) { motion.RemoveMember("team_a_heads"); }
                    else if (target != nullptr && target->IsString())
                    { target->SetString(value.data(), static_cast<rapidjson::SizeType>(value.size()), allocator); }
                    else { put("team_a_heads", value); }
                    return;
                }
                if (value.empty() || (value == "cycle" && target == nullptr))
                {
                    motion.RemoveMember("drive");
                    motion.RemoveMember("team_a_heads");
                    return;
                }
                if (target != nullptr && target->IsString())
                { target->SetString(value.data(), static_cast<rapidjson::SizeType>(value.size()), allocator); }
                else { put("drive", value); }
                if (value == "cycle") { motion.RemoveMember("team_a_heads"); }
                if (value == "paint" && !motion.HasMember("team_a_heads"))
                {
                    const bool lift = motion.HasMember("type") && motion["type"].IsString() &&
                        string(motion, "type") == "vertical";
                    put("team_a_heads", horizontal_motion_contract::heading_name(lift, lift ? -1 : 1));
                }
                return;
            }
            if (target == nullptr) { fail("The selected property no longer exists."); }
            if (target->IsString())
            {
                target->SetString(value.data(), static_cast<rapidjson::SizeType>(value.size()),
                    document.GetAllocator());
            }
            else if (target->IsBool())
            {
                if (value != "true" && value != "false") { fail("Use true or false for this property."); }
                target->SetBool(value == "true");
            }
            else if (target->IsNumber())
            {
                try { level_format::limit::check_nesting(value); }
                catch (const std::invalid_argument& error) { fail(error.what()); }
                Document parsed = parse(value);
                if (!parsed.IsNumber() || !std::isfinite(parsed.GetDouble()))
                {
                    fail("This property needs a finite number.");
                }
                target->CopyFrom(parsed, document.GetAllocator());
            }
            else { fail("Only text, numbers and true/false properties can be edited here."); }
        });
    }

    Entry LevelDocument::add_object(const std::string& type, const Rect& rectangle)
    {
        check_rectangle(rectangle);
        Entry added;
        impl_->mutate([&](Document& document)
        {
            Allocator& allocator = document.GetAllocator();
            Json value(rapidjson::kObjectType);
            if (type == "SpawnA" || type == "SpawnB")
            {
                added.kind = type == "SpawnA" ? EntryKind::spawn_a : EntryKind::spawn_b;
                value.AddMember("x", rectangle.x, allocator);
                value.AddMember("y", rectangle.y, allocator);
            }
            else if (type == "Station")
            {
                added.kind = EntryKind::station;
                const std::string name = unused_station_name(document, "station", true);
                value.AddMember(rapidjson::StringRef(key::name), Json(name.data(), static_cast<rapidjson::SizeType>(name.size()), allocator),
                    allocator);
                value.AddMember("x", rectangle.x, allocator);
                value.AddMember("y", rectangle.y, allocator);
            }
            else if (type == "FixedSlabRight" || type == "FixedSlabLeft")
            {
                // The palette position is the left top-edge endpoint. Width
                // and height are deliberately not authored for this fixed shape.
                added.kind = EntryKind::collision;
                value.AddMember(rapidjson::StringRef(key::name), Json(type.c_str(), allocator), allocator);
                value.AddMember(rapidjson::StringRef(key::type), rapidjson::StringRef(object_type::fixed_slab_paintable), allocator);
                value.AddMember(rapidjson::StringRef(key::collision_type), rapidjson::StringRef(
                    level_format::collision_name(level_format::Collision::structure_fixed_slab)), allocator);
                value.AddMember(rapidjson::StringRef(key::material), rapidjson::StringRef(level_format::fixed_slab_material), allocator);
                Json slab(rapidjson::kObjectType);
                slab.AddMember("x", rectangle.x, allocator); slab.AddMember("y", rectangle.y, allocator);
                slab.AddMember("rise", Json(type == "FixedSlabRight" ? "right" : "left", allocator), allocator);
                value.AddMember(rapidjson::StringRef(key::slab), slab, allocator);
                Json faces(rapidjson::kObjectType);
                for (const char* face : level_format::paintable_face_names)
                    faces.AddMember(Json(face, allocator), Json(true), allocator);
                value.AddMember(rapidjson::StringRef(key::paintable_faces), faces, allocator);
            }
            else
            {
                const bool visual = type == object_type::visual;
                const bool ramp_right = type == "StructureRampRight";
                const bool ramp_left = type == "StructureRampLeft";
                const bool lift = type == "VerticalLift";
                const bool moving = type == "MovingPaintable" || type == "MovingJumpThrough" || lift;
                const bool gate = type == "TeamGate";
                const bool paintable = type == object_type::structure_paintable || moving || gate;
                const bool jump = type == "StructureJumpThrough" || type == "MovingJumpThrough";
                if (!visual && !ramp_right && !ramp_left && !paintable && !jump && type != object_type::structure)
                {
                    fail("Unknown object palette entry: " + type);
                }
                added.kind = visual ? EntryKind::decoration : EntryKind::collision;
                const char* record_type = visual ? object_type::visual : (ramp_left || ramp_right ?
                    object_type::structure_ramp : (paintable ? object_type::structure_paintable : object_type::structure));
                value.AddMember(rapidjson::StringRef(key::name), Json(type.c_str(), allocator), allocator);
                value.AddMember(rapidjson::StringRef(key::type), Json(record_type, allocator), allocator);
                value.AddMember(rapidjson::StringRef(key::sheet_name), "sprite_sheet_1", allocator);
                value.AddMember(rapidjson::StringRef(key::frame_name), Json(ramp_left || ramp_right ? "ramp_right_200_100" :
                    "square_white_4", allocator), allocator);
                value.AddMember(rapidjson::StringRef(key::colour), Json(visual ? "WHITE" : (paintable ? "GAINSBORO" :
                    (jump ? "A0A0A0" : "808080")), allocator), allocator);
                if (ramp_left || ramp_right)
                {
                    Json triangle(rapidjson::kObjectType);
                    triangle.AddMember("x1", ramp_right ? rectangle.x : rectangle.x + rectangle.width, allocator);
                    triangle.AddMember("y1", rectangle.y + rectangle.height, allocator);
                    triangle.AddMember("x2", ramp_right ? rectangle.x + rectangle.width : rectangle.x, allocator);
                    triangle.AddMember("y2", rectangle.y + rectangle.height, allocator);
                    triangle.AddMember("x3", ramp_right ? rectangle.x + rectangle.width : rectangle.x, allocator);
                    triangle.AddMember("y3", rectangle.y, allocator);
                    value.AddMember(rapidjson::StringRef(key::triangle), triangle, allocator);
                }
                else { value.AddMember(rapidjson::StringRef(key::rectangle), rectangle_json(rectangle, allocator), allocator); }
                if (!visual)
                {
                    using level_format::Collision;
                    const char* collision = level_format::collision_name(ramp_right ? Collision::structure_ramp_right :
                        (ramp_left ? Collision::structure_ramp_left : (jump ? Collision::structure_jump_through :
                            (paintable ? Collision::structure_paintable : Collision::structure))));
                    value.AddMember(rapidjson::StringRef(key::collision_type), Json(collision, allocator), allocator);
                    // Each kind starts drawn as its usual terrain-atlas material.
                    namespace material_name = level_format::material_name;
                    const char* material = ramp_left || ramp_right ? material_name::set_square :
                        (jump ? material_name::ruler : (gate ? material_name::eraser :
                            (paintable ? material_name::pencil : material_name::ground)));
                    value.AddMember(rapidjson::StringRef(key::material), Json(material, allocator), allocator);
                }
                if (paintable)
                {
                    Json faces(rapidjson::kObjectType);
                    for (const char* face : level_format::paintable_face_names)
                    {
                        faces.AddMember(Json(face, allocator),
                            Json(!gate || std::string_view(face) != level_format::face::bottom), allocator);
                    }
                    value.AddMember(rapidjson::StringRef(key::paintable_faces), faces, allocator);
                }
                if (gate) { value.AddMember(rapidjson::StringRef(key::gate), "paint", allocator); }
                if (moving)
                {
                    // A lift starts at the slice's provisional storey: 320 up
                    // and down over a 4 s round trip, 160 units/s (ROAD#28).
                    Json motion(rapidjson::kObjectType);
                    motion.AddMember("type", Json(lift ? "vertical" : "horizontal", allocator), allocator);
                    motion.AddMember(Json(lift ? "travel_y" : "travel_x", allocator), Json(lift ? 320.0 : 120.0), allocator);
                    motion.AddMember("period", lift ? 4.0 : 6.4, allocator);
                    motion.AddMember("phase", 0.0, allocator);
                    value.AddMember(rapidjson::StringRef(key::motion), motion, allocator);
                }
            }
            Json& objects = entry_array(document, added.kind);
            added.index = objects.Size();
            objects.PushBack(value, allocator);
        });
        return labelled(entries(), added);
    }

    Entry LevelDocument::duplicate(const Entry& entry)
    {
        Entry added = entry;
        impl_->mutate([&](Document& document)
        {
            Json& objects = entry_array(document, entry.kind);
            Json value;
            value.CopyFrom(entry_json(document, entry), document.GetAllocator());
            if (entry.kind == EntryKind::collision || entry.kind == EntryKind::decoration)
            {
                Rect rectangle = this->rectangle(entry);
                if (value.HasMember(key::motion))
                {
                    // A copy retains its travel/phase and moves down by the
                    // whole source path plus standing corridor (and, for a
                    // lift, the clear room beneath its lowest pose), not +50
                    // into the original sweep. Final validation checks all
                    // other geometry and bounds before publishing the copy.
                    const auto source = decode_motion(value);
                    const auto player = load_motion_player_size(impl_->motion_tuning);
                    const auto source_path = horizontal_motion_contract::path(source);
                    const double clear = source.vertical() ?
                        horizontal_motion_contract::column(source_path, player.width, player.height).bottom :
                        source_path.bottom;
                    // A lift's copy keeps its whole column below the source's.
                    const auto top_of = [&](const horizontal_motion_contract::Spec& spec)
                    {
                        const auto path = horizontal_motion_contract::path(spec);
                        return spec.vertical() ? horizontal_motion_contract::column(path, player.width, player.height).top :
                            horizontal_motion_contract::standing(path, player.width, player.height).top;
                    };
                    auto copy = source;
                    if (source.vertical())
                    {
                        copy.anchor.y = static_cast<float>(static_cast<double>(copy.anchor.y) +
                            (source_path.bottom - source_path.top) + player.height);
                    }
                    else { copy.anchor.y += copy.anchor.height + player.height; }
                    for (int adjustment = 0; adjustment < 4; ++adjustment)
                    {
                        const double top = top_of(copy);
                        if (top >= clear) { break; }
                        copy.anchor.y = std::nextafter(static_cast<float>(static_cast<double>(copy.anchor.y) +
                            clear - top), std::numeric_limits<float>::infinity());
                    }
                    rectangle.y = copy.anchor.y;
                }
                else if (string(value, key::type) == object_type::fixed_slab_paintable)
                {
                    // A 50/50 offset leaves mirrored 24-normal-thick slabs
                    // overlapped. Put this fixed shape below its whole body;
                    // validation still refuses a collision with another slab.
                    rectangle.x += 50.0; rectangle.y += rectangle.height + 50.0;
                }
                else { rectangle.x += 50.0; rectangle.y += 50.0; }
                move_shape(value, rectangle);
                if (value.HasMember(key::name) && value[key::name].IsString())
                {
                    const std::string name = string(value, key::name) + " copy";
                    value[key::name].SetString(name.data(), static_cast<rapidjson::SizeType>(name.size()),
                        document.GetAllocator());
                    added.label = name;
                }
            }
            else if (entry.kind == EntryKind::station)
            {
                // Station names must stay typeable and unique, so the copy
                // takes _copy rather than " copy". Its lesson stays with the
                // original; a copy would repeat its words over another area.
                set_number(value, "x", number(value, "x") + 50.0);
                set_number(value, "y", number(value, "y") + 50.0);
                value.RemoveMember(key::lesson);
                const std::string name = unused_station_name(document, string(value, key::name) + "_copy", false);
                value[key::name].SetString(name.data(), static_cast<rapidjson::SizeType>(name.size()),
                    document.GetAllocator());
            }
            added.index = objects.Size();
            objects.PushBack(value, document.GetAllocator());
        });
        return labelled(entries(), added);
    }

    namespace
    {
        // ED#27: the clipboard names the list an object came from, so a paste
        // lands in the same list of another document.
        constexpr std::array<std::pair<EntryKind, const char*>, 5> clipboard_lists = { {
            { EntryKind::collision, key::collision_objects }, { EntryKind::decoration, key::non_collision_objects },
            { EntryKind::spawn_a, key::team_a }, { EntryKind::spawn_b, key::team_b }, { EntryKind::station, key::stations } } };
        constexpr const char* clipboard_marker = "colourwars_level_object";
    }

    std::string LevelDocument::copy_text(const Entry& entry) const
    {
        const auto list = std::find_if(clipboard_lists.begin(), clipboard_lists.end(),
            [&](const auto& candidate) { return candidate.first == entry.kind; });
        if (list == clipboard_lists.end())
        { fail("Select an object, spawn or station to copy; level settings and bounds are not copied."); }
        // entry_json needs a mutable document; copy rather than cast away const.
        Document work;
        work.CopyFrom(impl_->document, work.GetAllocator());
        Document clip(rapidjson::kObjectType);
        clip.AddMember(rapidjson::StringRef(clipboard_marker), 1, clip.GetAllocator());
        clip.AddMember("list", rapidjson::StringRef(list->second), clip.GetAllocator());
        Json copied;
        copied.CopyFrom(entry_json(work, entry), clip.GetAllocator());
        clip.AddMember("object", copied, clip.GetAllocator());
        return json_text(clip);
    }

    Entry LevelDocument::paste_text(std::string_view text)
    {
        Document clip;
        try
        {
            level_format::limit::check_file_bytes(text.size());
            level_format::limit::check_nesting(text);
            clip = parse(text);
        }
        catch (const std::exception& error)
        { fail(std::string("The clipboard does not hold a copied level object. ") + error.what()); }
        if (!clip.IsObject() || !clip.HasMember(clipboard_marker) || !clip[clipboard_marker].IsInt() ||
            clip[clipboard_marker].GetInt() != 1 || !clip.HasMember("list") || !clip["list"].IsString() ||
            !clip.HasMember("object") || !clip["object"].IsObject())
        {
            fail("The clipboard does not hold a level object copied by this editor "
                "(it needs colourwars_level_object 1, a list and an object).");
        }
        const std::string list(clip["list"].GetString(), clip["list"].GetStringLength());
        const auto found = std::find_if(clipboard_lists.begin(), clipboard_lists.end(),
            [&](const auto& candidate) { return list == candidate.second; });
        if (found == clipboard_lists.end()) { fail("The clipboard names an unknown level list '" + list + "'."); }
        Entry added{ found->first, 0, {} };
        impl_->mutate([&](Document& document)
        {
            Allocator& allocator = document.GetAllocator();
            Json value;
            value.CopyFrom(clip["object"], allocator);
            if (added.kind == EntryKind::station && value.HasMember(key::name) && value[key::name].IsString())
            {
                // A pasted station keeps its name and lesson unless that name
                // is taken here; then it is renamed as a duplicate would be
                // and its lesson stays with the station already named so.
                const std::string name = string(value, key::name);
                if (unused_station_name(document, name, false) != name)
                {
                    const std::string renamed = unused_station_name(document, name + "_copy", false);
                    value[key::name].SetString(renamed.data(), static_cast<rapidjson::SizeType>(renamed.size()), allocator);
                    value.RemoveMember(key::lesson);
                }
            }
            Json& objects = entry_array(document, added.kind);
            added.index = objects.Size();
            objects.PushBack(value, allocator);
        });
        return labelled(entries(), added);
    }

    void LevelDocument::erase(const Entry& entry)
    {
        impl_->mutate([&](Document& document)
        {
            entry_json(document, entry);
            Json& objects = entry_array(document, entry.kind);
            objects.Erase(objects.Begin() + static_cast<std::ptrdiff_t>(entry.index));
            // The array is optional; deleting the last station leaves none.
            if (entry.kind == EntryKind::station && objects.Empty()) { document.RemoveMember(key::stations); }
        });
    }

    bool LevelDocument::undo()
    {
        if (!can_undo()) { return false; }
        Document previous = parse(impl_->history[impl_->history_index - 1]);
        validate_document(previous, impl_->motion_tuning);
        impl_->document.Swap(previous);
        --impl_->history_index;
        return true;
    }

    bool LevelDocument::redo()
    {
        if (!can_redo()) { return false; }
        Document next = parse(impl_->history[impl_->history_index + 1]);
        validate_document(next, impl_->motion_tuning);
        impl_->document.Swap(next);
        ++impl_->history_index;
        return true;
    }

    bool LevelDocument::can_undo() const { return impl_->history_index > 0; }
    bool LevelDocument::can_redo() const { return impl_->history_index + 1 < impl_->history.size(); }
    bool LevelDocument::dirty() const { return impl_->history[impl_->history_index] != impl_->saved; }
    const std::filesystem::path& LevelDocument::path() const { return impl_->path; }
    std::string LevelDocument::serialize() const { return json_text(impl_->document); }

    std::string LevelDocument::display_name() const
    {
        const Document& document = impl_->document;
        if (!document.IsObject()) return {};
        const auto member = document.FindMember(key::display_name);
        if (member == document.MemberEnd() || !member->value.IsString()) return {};
        return { member->value.GetString(), member->value.GetStringLength() };
    }

    std::vector<std::string> LevelDocument::validate() const
    {
        try { validate_document(impl_->document, impl_->motion_tuning); }
        catch (const std::exception& error) { return { error.what() }; }
        return {};
    }

    std::vector<std::string> LevelDocument::unresolved_resources(const ContentCatalog& catalog) const
    {
        // The names LevelLoadedInfo::validate_content and LevelObjectBuilder resolve
        // at startup. A file the catalog could not read leaves its names unchecked.
        std::vector<std::string> result;
        if (!catalog.manifest_read) { return result; }
        const auto sheet_of = [&](const std::string& sheet) { return catalog.sprite_frames.find(sheet); };
        try
        {
            const Document& document = impl_->document;
            // Match LevelLoadedInfo's legacy icon_frame validation. Stage Select
            // draws a live preview, but the metadata must still name a real frame.
            const std::string icon = string(document, key::icon_frame);
            const auto icons = sheet_of("sprite_sheet_1");
            if (icons == catalog.sprite_frames.end())
            {
                result.push_back("icon_frame: manifest.json has no sprite sheet sprite_sheet_1.");
            }
            else if (icons->second && !icons->second->contains(icon))
            {
                result.push_back("icon_frame '" + icon + "' is not a frame in sprite_sheet_1.");
            }
            const Json& sound = member(document, key::sound);
            const std::string bank_name = string(sound, key::sound_bank_name);
            const auto bank = catalog.sound_effects.find(bank_name);
            if (bank == catalog.sound_effects.end())
            {
                result.push_back("sound_bank_name '" + bank_name + "' is not a sound bank in manifest.json.");
            }
            else if (bank->second)
            {
                for (const char* field : { key::music_name, key::end_sting_name })
                {
                    if (!sound.HasMember(field)) { continue; }
                    const std::string effect = string(sound, field);
                    const bool is_music_stream = std::string_view(field) == key::music_name &&
                        catalog.music_streams.contains(effect);
                    if (!is_music_stream && !bank->second->contains(effect))
                    {
                        result.push_back(std::string(field) + " '" + effect +
                            "' is not an effect in sound bank " + bank_name + ".");
                    }
                }
            }
            for (const char* list : { key::collision_objects, key::non_collision_objects })
            {
                const Json& objects = array(document, list);
                for (rapidjson::SizeType index = 0; index < objects.Size(); ++index)
                {
                    const Json& object = objects[index];
                    const std::string where = object_label(object, index) + ": ";
                    if (string(object, key::type) == object_type::fixed_slab_paintable)
                    {
                        const auto terrain = sheet_of("terrain");
                        if (terrain == catalog.sprite_frames.end())
                            result.push_back(where + "fixed slab material needs sprite sheet terrain.");
                        else if (terrain->second && !terrain->second->contains("swatch_eraser_fill"))
                            result.push_back(where + "fixed slab material needs terrain frame swatch_eraser_fill.");
                        continue;
                    }
                    const std::string sheet = string(object, key::sheet_name);
                    const std::string frame = string(object, key::frame_name);
                    const auto frames = sheet_of(sheet);
                    if (frames == catalog.sprite_frames.end())
                    {
                        result.push_back(where + "sheet_name '" + sheet + "' is not a sprite sheet in manifest.json.");
                    }
                    else if (frames->second && !frames->second->contains(frame))
                    {
                        result.push_back(where + "frame_name '" + frame + "' is not a frame in sprite sheet " +
                            sheet + ".");
                    }
                }
            }
        }
        // A structural error is validate()'s to report, not a resource name.
        catch (const std::exception&) { return result; }
        return result;
    }
}
