#include "editor/json_parse.h"
#include "editor/level_json.h"
#include "editor/motion_authoring.h"
#include "editor/slab_authoring.h"
#include "game/contracts/drawable_text_contract.h"
#include "game/contracts/station_contract.h"
#include "game/contracts/team_gate_contract.h"
#include "game/config/paint_fill_json.h"

#include <rapidjson/error/en.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace colourwars_editor
{
    namespace level_json
    {
        [[noreturn]] void fail(const std::string& text)
        {
            throw std::runtime_error(text);
        }

        const Json& member(const Json& object, const char* name)
        {
            if (!object.IsObject() || !object.HasMember(name))
            {
                fail(std::string("Missing required field: ") + name);
            }
            return object[name];
        }

        Json& member(Json& object, const char* name)
        {
            return const_cast<Json&>(member(static_cast<const Json&>(object), name));
        }

        double number(const Json& object, const char* name)
        {
            const Json& value = member(object, name);
            if (!value.IsNumber() || !std::isfinite(value.GetDouble()) ||
                std::abs(value.GetDouble()) > static_cast<double>(std::numeric_limits<float>::max()))
            {
                fail(std::string(name) + " must be a finite game coordinate or number.");
            }
            return value.GetDouble();
        }

        std::string string(const Json& object, const char* name)
        {
            const Json& value = member(object, name);
            if (!value.IsString())
            {
                fail(std::string(name) + " must be text.");
            }
            return std::string(value.GetString(), value.GetStringLength());
        }

        const Json& array(const Json& object, const char* name)
        {
            const Json& value = member(object, name);
            if (!value.IsArray())
            {
                fail(std::string(name) + " must be an array.");
            }
            return value;
        }

        void check_rectangle(const Rect& rectangle)
        {
            for (double value : { rectangle.x, rectangle.y, rectangle.width, rectangle.height,
                rectangle.x + rectangle.width, rectangle.y + rectangle.height })
            {
                if (!std::isfinite(value) || std::abs(value) >
                    static_cast<double>(std::numeric_limits<float>::max()))
                {
                    fail("Rectangle coordinates must be finite game numbers.");
                }
            }
            if (rectangle.width <= 0.0 || rectangle.height <= 0.0 ||
                static_cast<float>(rectangle.width) <= 0.0f ||
                static_cast<float>(rectangle.height) <= 0.0f)
            {
                fail("Rectangle width and height must be positive.");
            }
        }

        Rect plain_rectangle(const Json& value)
        {
            const Rect result{ number(value, "x"), number(value, "y"),
                number(value, "width"), number(value, "height") };
            check_rectangle(result);
            return result;
        }

        Rect object_rectangle(const Json& value)
        {
            if (string(value, key::type) == object_type::fixed_slab_paintable) { return decode_slab(value).bounds(); }
            if (string(value, key::type) == object_type::structure_ramp)
            {
                const Json& triangle = member(value, key::triangle);
                const std::array<double, 3> xs{ number(triangle, "x1"),
                    number(triangle, "x2"), number(triangle, "x3") };
                const std::array<double, 3> ys{ number(triangle, "y1"),
                    number(triangle, "y2"), number(triangle, "y3") };
                const auto [left, right] = std::minmax_element(xs.begin(), xs.end());
                const auto [top, bottom] = std::minmax_element(ys.begin(), ys.end());
                return { *left, *top, *right - *left, *bottom - *top };
            }
            if (value.HasMember(key::rectangle))
            {
                return plain_rectangle(value[key::rectangle]);
            }
            const Json& rectangle = member(value, key::rectangle_tlbr);
            const float left = static_cast<float>(number(rectangle, "left"));
            const float top = static_cast<float>(number(rectangle, "top"));
            const float right = static_cast<float>(number(rectangle, "right"));
            const float bottom = static_cast<float>(number(rectangle, "bottom"));
            const Rect result{ left, top, right - left, bottom - top };
            check_rectangle(result);
            return result;
        }
    }

    namespace
    {
        using namespace level_json;

        // UTF-8 for the code points below U+10000 the drawable-text contract names.
        std::string utf8(char32_t code_point)
        {
            std::string result;
            if (code_point < 0x80) { result += static_cast<char>(code_point); }
            else if (code_point < 0x800)
            {
                result += static_cast<char>(0xC0 | (code_point >> 6));
                result += static_cast<char>(0x80 | (code_point & 0x3F));
            }
            else
            {
                result += static_cast<char>(0xE0 | (code_point >> 12));
                result += static_cast<char>(0x80 | ((code_point >> 6) & 0x3F));
                result += static_cast<char>(0x80 | (code_point & 0x3F));
            }
            return result;
        }

        void validate_no_duplicate_keys(const Json& value, const std::string& where)
        {
            if (value.IsObject())
            {
                std::unordered_set<std::string_view> keys;
                keys.reserve(value.MemberCount());
                for (auto it = value.MemberBegin(); it != value.MemberEnd(); ++it)
                {
                    const std::string_view key(it->name.GetString(), it->name.GetStringLength());
                    if (!keys.insert(key).second)
                    {
                        fail(where + " repeats the JSON key '" + std::string(key) + "'.");
                    }
                    validate_no_duplicate_keys(it->value, where + "." + std::string(key));
                }
            }
            else if (value.IsArray())
            {
                for (rapidjson::SizeType index = 0; index < value.Size(); ++index)
                {
                    validate_no_duplicate_keys(value[index], where + "[" + std::to_string(index) + "]");
                }
            }
        }

        void reject_nul(const std::string& value, const char* label)
        {
            if (value.find('\0') != std::string::npos)
            {
                fail(std::string(label) + " must not contain a NUL character.");
            }
        }

        void validate_display_name(std::string_view name)
        {
            // The game's drawable-text rule: its fonts cover printable ASCII,
            // display names must be nonblank and single-line (no CR/LF), and
            // it normalizes the contract's punctuation and spaces before
            // requesting font glyphs.
            static const std::vector<std::string> punctuation = []
            {
                std::vector<std::string> result;
                for (const drawable_text_contract::Transliteration& entry : drawable_text_contract::transliterations)
                { result.push_back(utf8(entry.code_point)); }
                return result;
            }();
            if (name.empty()) { fail("The level needs a display name."); }
            if (!drawable_text_contract::is_single_line_nonblank(name))
            {
                fail("The display name must be nonblank and single-line.");
            }
            while (!name.empty())
            {
                const char32_t first = static_cast<unsigned char>(name.front());
                if (first >= drawable_text_contract::first_drawable && first <= drawable_text_contract::last_drawable)
                { name.remove_prefix(1); continue; }
                const auto match = std::find_if(punctuation.begin(), punctuation.end(),
                    [name](const std::string& candidate) { return name.starts_with(candidate); });
                if (match == punctuation.end())
                {
                    fail("The stage name contains a character the game's fonts cannot draw; use printable ASCII letters.");
                }
                name.remove_prefix(match->size());
            }
        }

        // Optional. Absent keeps the legacy stretched sheet/frame draw.
        void validate_material(const Json& object, const std::string& collision_type)
        {
            if (!object.HasMember(key::material)) { return; }
            const std::string name = string(object, key::material);
            const level_format::Material* match = level_format::material_named(name);
            if (match == nullptr)
            {
                std::string names;
                for (std::size_t index = 0; index < level_format::materials.size(); ++index)
                {
                    if (index > 0) { names += index + 1 == level_format::materials.size() ? " or " : ", "; }
                    names += level_format::materials[index].name;
                }
                fail("Unknown material '" + name + "': use " + names + ".");
            }
            const std::optional<level_format::Collision> collision = level_format::collision_named(collision_type);
            if (!collision || !level_format::sits_on(*match, *collision))
            {
                const std::string allowed = level_format::allowed_materials(collision_type);
                fail("Material '" + name + "' does not fit " + collision_type + " collision; " +
                    (allowed.empty() ? std::string("") : "use " + allowed + " or ") +
                    "remove the material.");
            }
        }

        void validate_drift(const Json& object, bool collision)
        {
            if (!object.HasMember(key::drift)) { return; }
            if (collision) { fail("Only decorative Visual entries may drift."); }
            const Json& drift = object[key::drift];
            if (!drift.IsObject()) { fail("drift must be an object."); }
            const float distance = static_cast<float>(number(drift, "distance"));
            const float period = static_cast<float>(number(drift, "period"));
            const float phase = static_cast<float>(number(drift, "phase"));
            if (!level_format::drift::valid_distance(distance))
            {
                fail("drift.distance must be greater than zero and at most 256 world units.");
            }
            if (!level_format::drift::valid_period(period))
            {
                fail("drift.period must be between 1 and 3600 seconds.");
            }
            if (!level_format::drift::valid_phase(phase))
            {
                fail("drift.phase must be at least zero and less than one cycle.");
            }
        }

        // The startup check in game/config/content_validation.cpp: no spawn body may
        // overlap a gate, which could close on it.
        void validate_gate_spawns(const Document& document, const std::filesystem::path& tuning)
        {
            const Json& objects = array(document, key::collision_objects);
            bool any = false;
            for (const Json& object : objects.GetArray()) { any = any || object.HasMember(key::gate); }
            if (!any) { return; }
            const MotionPlayerSize player = load_motion_player_size(tuning);
            const Json& spawns = member(document, key::spawn_locations);
            for (rapidjson::SizeType index = 0; index < objects.Size(); ++index)
            {
                const Json& object = objects[index];
                if (!object.HasMember(key::gate)) { continue; }
                const Rect box = object_rectangle(object);
                const team_gate_contract::Rectangle gate{ static_cast<float>(box.x), static_cast<float>(box.y),
                    static_cast<float>(box.width), static_cast<float>(box.height) };
                for (const char* team : { key::team_a, key::team_b })
                {
                    for (const Json& point : array(spawns, team).GetArray())
                    {
                        try
                        {
                            team_gate_contract::require_clear_of_spawn(gate, { static_cast<float>(number(point, "x")),
                                static_cast<float>(number(point, "y")), player.width, player.height });
                        }
                        catch (const std::invalid_argument& error)
                        {
                            std::string name = "collision_objects[" + std::to_string(index) + "]";
                            if (object.HasMember(key::name) && object[key::name].IsString())
                            { name += " ('" + string(object, key::name) + "')"; }
                            fail(name + ": gate: " + error.what());
                        }
                    }
                }
            }
        }

        // The game's own station rules (LevelLoadedInfo::validate_stations), so
        // a bounds or station edit the game would refuse at load is refused
        // here, in its words. Lesson words are only checked for emptiness: the
        // game alone owns the fonts that decide what can be drawn.
        void validate_stations(const Document& document, const Rect& arena)
        {
            if (!document.HasMember(key::stations)) { return; }
            const Json& stations = array(document, key::stations);
            const auto contract_rectangle = [](const Rect& rectangle)
                {
                    return station_contract::Rectangle{ static_cast<float>(rectangle.x),
                        static_cast<float>(rectangle.y), static_cast<float>(rectangle.width),
                        static_cast<float>(rectangle.height) };
                };
            const station_contract::Rectangle out_of_bounds = contract_rectangle(arena);
            const station_contract::Rectangle camera = contract_rectangle(
                plain_rectangle(member(member(document, key::level_bounds), key::camera_bounds)));
            std::unordered_set<std::string> seen;
            for (rapidjson::SizeType index = 0; index < stations.Size(); ++index)
            {
                const Json& station = stations[index];
                std::string where = "stations[" + std::to_string(index) + "]";
                if (!station.IsObject()) { fail(where + " must be a JSON object."); }
                const std::string name = string(station, key::name);
                if (!name.empty()) { where += " ('" + name + "')"; }
                const station_contract::Point point{ static_cast<float>(number(station, "x")),
                    static_cast<float>(number(station, "y")) };
                try
                {
                    station_contract::validate_name(name, seen);
                    station_contract::validate_position(name, point, out_of_bounds);
                }
                catch (const std::invalid_argument& error) { fail(where + " " + error.what()); }
                if (!station.HasMember(key::lesson)) { continue; }
                const Json& lesson = member(station, key::lesson);
                try
                {
                    // Read as numbers, not plain_rectangle, so a flat area gets the game's words.
                    const Json& area = member(lesson, "area");
                    station_contract::validate_lesson_area(name, point,
                        { static_cast<float>(number(area, "x")), static_cast<float>(number(area, "y")),
                            static_cast<float>(number(area, "width")), static_cast<float>(number(area, "height")) },
                        camera);
                }
                catch (const std::invalid_argument& error) { fail(where + ".lesson.area " + error.what()); }
                for (const char* key : { "title", "text" })
                {
                    try { station_contract::validate_lesson_words(string(lesson, key)); }
                    catch (const std::invalid_argument& error)
                    {
                        fail(where + ".lesson." + key + " " + error.what());
                    }
                }
            }
        }

        // The format's table of which tags an object type may carry.
        bool carries(const std::string& type, const std::string& collision_type)
        {
            const std::optional<level_format::Collision> collision = level_format::collision_named(collision_type);
            return collision && level_format::may_carry(type, *collision);
        }

        // The format's size limits, on the game's float values so both refuse
        // the same rectangle; `what` names it in the message.
        void check_limits(const Rect& rectangle, const std::string& what, bool bounds)
        {
            const double x = static_cast<float>(rectangle.x), y = static_cast<float>(rectangle.y);
            const double width = static_cast<float>(rectangle.width), height = static_cast<float>(rectangle.height);
            try
            {
                if (bounds) { level_format::limit::check_bounds_rectangle(x, y, width, height); }
                else { level_format::limit::check_object_rectangle(x, y, width, height); }
            }
            catch (const std::invalid_argument& error) { fail(what + " " + error.what() + "."); }
        }

        // A rectangle, ramp or decoration: usable, and inside the limits.
        Rect checked_object_rectangle(const Json& object)
        {
            const Rect rectangle = object_rectangle(object);
            check_rectangle(rectangle);
            check_limits(rectangle, "An object's rectangle", false);
            return rectangle;
        }

        void validate_object(const Json& object, bool collision)
        {
            if (!object.IsObject())
            {
                fail("Every level object must be a JSON object.");
            }
            const std::string type = string(object, key::type);
            if (object.HasMember(key::gate))
            {
                // The game's own rule, so the editor refuses exactly the gates
                // the game refuses at load, in its words.
                team_gate_contract::Record record;
                if (!object[key::gate].IsString()) { fail("gate: gate must be 'paint'"); }
                record.gate = string(object, key::gate);
                record.structure_paintable = collision && type == object_type::structure_paintable;
                record.moving = object.HasMember(key::motion);
                if (record.structure_paintable)
                {
                    record.solid = level_format::collision_named(string(object, key::collision_type)) ==
                        level_format::Collision::structure_paintable;
                    const Json& faces = member(object, key::paintable_faces);
                    for (const char* face : level_format::paintable_face_names)
                    {
                        const Json& value = member(faces, face);
                        record.any_paintable_face = record.any_paintable_face || (value.IsBool() && value.GetBool());
                    }
                }
                try { team_gate_contract::decode(record); }
                catch (const std::invalid_argument& error) { fail(std::string("gate: ") + error.what()); }
            }
            if (type == object_type::fixed_slab_paintable)
            {
                if (!collision) { fail("A fixed slab is collision geometry, not decoration."); }
                validate_slab(object);
                return;
            }
            if (object.HasMember(key::motion))
            {
                try { decode_motion(object); }
                catch (const std::exception& error) { fail(std::string("motion: ") + error.what()); }
            }
            if (string(object, key::sheet_name).empty() || string(object, key::frame_name).empty())
            {
                fail("Sprite sheet and frame names must not be empty.");
            }
            if (!level_format::is_scenery_grey(string(object, key::colour)))
            {
                fail("Scenery is grey: use a grey colour name such as GAINSBORO, or RRGGBB with three equal pairs.");
            }
            validate_drift(object, collision);
            if (!collision)
            {
                if (type != object_type::visual)
                {
                    fail("Decoration entries must use type Visual.");
                }
                checked_object_rectangle(object);
                return;
            }
            const std::string collision_type = string(object, key::collision_type);
            if (type == object_type::structure_ramp)
            {
                if (!carries(type, collision_type))
                {
                    fail("A ramp needs STRUCTURE_RAMP_RIGHT or STRUCTURE_RAMP_LEFT collision.");
                }
                checked_object_rectangle(object);
                const Json& triangle = member(object, key::triangle);
                const bool right = level_format::collision_named(collision_type) ==
                    level_format::Collision::structure_ramp_right;
                try
                {
                    level_format::validate_ramp_triangle(
                        static_cast<float>(number(triangle, "x1")),
                        static_cast<float>(number(triangle, "y1")),
                        static_cast<float>(number(triangle, "x2")),
                        static_cast<float>(number(triangle, "y2")),
                        static_cast<float>(number(triangle, "x3")),
                        static_cast<float>(number(triangle, "y3")), right);
                }
                catch (const std::invalid_argument& error)
                {
                    fail(error.what());
                }
                validate_material(object, collision_type);
                return;
            }
            if (type == object_type::structure)
            {
                if (!carries(type, collision_type))
                {
                    fail("A Structure needs STRUCTURE or STRUCTURE_JUMP_THROUGH collision.");
                }
            }
            else if (type == object_type::structure_paintable)
            {
                if (!carries(type, collision_type))
                {
                    fail("A paintable structure needs STRUCTURE_PAINTABLE or STRUCTURE_JUMP_THROUGH collision.");
                }
                const Json& faces = member(object, key::paintable_faces);
                for (const char* face : level_format::paintable_face_names)
                {
                    if (!member(faces, face).IsBool())
                    {
                        fail(std::string("Paintable face ") + face + " must be true or false.");
                    }
                }
            }
            else { fail("Unknown collision object type: " + type); }
            validate_material(object, collision_type);
            checked_object_rectangle(object);
        }
    }

    namespace level_json
    {
        void validate_document(const Document& document, const std::filesystem::path& motion_tuning)
        {
            if (!document.IsObject()) { fail("A level must be a JSON object."); }
            // Missing format is legacy version 1. Reject newer or malformed
            // versions before interpreting any fields in their vocabulary.
            if (document.HasMember(key::format))
            {
                const Json& format = document[key::format];
                if (!format.IsInt())
                {
                    fail("format must be an integer; supported level format is " +
                        std::to_string(level_format::current) + ".");
                }
                if (format.GetInt() != level_format::current)
                {
                    fail("Unsupported level format " + std::to_string(format.GetInt()) +
                        "; supported format is " + std::to_string(level_format::current) + ".");
                }
            }
            validate_no_duplicate_keys(document, "level");
            validate_display_name(string(document, key::display_name));
            if (document.HasMember(key::include_in_random) && !document[key::include_in_random].IsBool())
            {
                fail("include_in_random must be true or false.");
            }
            if (document.HasMember(key::backdrop))
            {
                const std::string backdrop = string(document, key::backdrop);
                if (!level_format::backdrop_named(backdrop))
                {
                    fail("Unknown backdrop '" + backdrop + "'; use crossfeed_canvas or remove the field.");
                }
            }
            // Leave embedded-NUL resource names to ContentCatalog's unresolved
            // warning (metadata_checks.h pins that escaped-warning path).
            if (string(document, key::icon_frame).empty()) { fail("The level needs an icon frame."); }
            const Json& sound = member(document, key::sound);
            const std::string sound_bank = string(sound, key::sound_bank_name);
            if (sound_bank.empty()) { fail("The level needs a sound bank."); }
            reject_nul(sound_bank, "sound_bank_name");
            // Music is optional as a pair; a stage with neither is silent.
            const bool named = sound.HasMember(key::music_name);
            if (named != sound.HasMember(key::music_volume))
            {
                fail("Music name and music volume come together, or neither for a silent stage.");
            }
            if (named)
            {
                const std::string music = string(sound, key::music_name);
                if (music.empty()) { fail("The music name must not be empty."); }
                reject_nul(music, "music_name");
            }
            if (named && (number(sound, key::music_volume) < 0.0 || number(sound, key::music_volume) > 1.0))
            {
                fail("music_volume must be 0..1.");
            }
            const bool sting = sound.HasMember(key::end_sting_name);
            if (sting != sound.HasMember(key::end_sting_volume))
            {
                fail("end_sting_name and end_sting_volume come together, or neither.");
            }
            if (sting)
            {
                const std::string end_sting = string(sound, key::end_sting_name);
                if (end_sting.empty()) { fail("end_sting_name must not be empty."); }
                reject_nul(end_sting, "end_sting_name");
            }
            if (sting && (number(sound, key::end_sting_volume) < 0.0 || number(sound, key::end_sting_volume) > 1.0))
            {
                fail("end_sting_volume must be 0..1.");
            }
            const Json& bounds = member(document, key::level_bounds);
            for (const char* name : bounds_names) { check_limits(plain_rectangle(member(bounds, name)), name, true); }
            const Rect arena = plain_rectangle(member(bounds, key::out_of_bounds));
            const float arena_x = static_cast<float>(arena.x);
            const float arena_y = static_cast<float>(arena.y);
            const float arena_w = static_cast<float>(arena.width);
            const float arena_h = static_cast<float>(arena.height);
            const Json& spawns = member(document, key::spawn_locations);
            for (const char* team : { key::team_a, key::team_b })
            {
                const Json& points = array(spawns, team);
                if (points.Size() < level_format::min_team_spawns) { fail(std::string(team) + " needs at least four spawn points."); }
                for (const Json& point : points.GetArray())
                {
                    const float x = static_cast<float>(number(point, "x"));
                    const float y = static_cast<float>(number(point, "y"));
                    if (x < arena_x || x > arena_x + arena_w ||
                        y < arena_y || y > arena_y + arena_h)
                    {
                        fail(std::string(team) + " has a spawn outside the out-of-bounds rectangle.");
                    }
                    // The opening previews each team's colour over its own half.
                    if (!level_format::on_own_half(std::string(team) == key::team_a, x, arena_x, arena_w))
                    {
                        fail("Team A spawns on the left half of the stage and team B on the right.");
                    }
                }
            }
            // The format's limits on each array's length and on the stage's
            // paint, by the rule the game applies at load.
            for (const char* name : { key::collision_objects, key::non_collision_objects })
            {
                try { level_format::limit::check_object_count(array(document, name).Size()); }
                catch (const std::invalid_argument& error) { fail(std::string(name) + " " + error.what() + "."); }
            }
            double paint_length = 0.0;
            for (const Json& object : array(document, key::collision_objects).GetArray())
            {
                validate_object(object, true);
                if (string(object, key::type) != object_type::structure_paintable) { continue; }
                const Rect rectangle = object_rectangle(object);
                const Json& faces = member(object, key::paintable_faces);
                paint_length += level_format::limit::paint_length(static_cast<float>(rectangle.width),
                    static_cast<float>(rectangle.height), faces[level_format::face::left].GetBool(),
                    faces[level_format::face::top].GetBool(), faces[level_format::face::right].GetBool(),
                    faces[level_format::face::bottom].GetBool());
                try { level_format::limit::check_paint_length(paint_length); }
                catch (const std::invalid_argument& error) { fail(std::string("A paintable structure ") + error.what() + "."); }
            }
            for (const Json& object : array(document, key::non_collision_objects).GetArray())
            {
                validate_object(object, false);
            }
            validate_slab_pairs(document);
            validate_motion_geometry(document, motion_tuning);
            try { (void)paint_fill_json::decode(document); }
            catch (const std::exception& error) { fail(error.what()); }
            validate_gate_spawns(document, motion_tuning);
            validate_stations(document, arena);
        }

        Document parse(std::string_view text)
        {
            return parse_json_strict<std::runtime_error>(text, "Invalid JSON");
        }

        std::string json_text(const Json& value)
        {
            rapidjson::StringBuffer buffer;
            rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
            writer.SetIndent(' ', 4);
            if (!value.Accept(writer)) { fail("The document cannot be serialized as JSON."); }
            return std::string(buffer.GetString(), buffer.GetSize()) + "\n";
        }
    }
}
