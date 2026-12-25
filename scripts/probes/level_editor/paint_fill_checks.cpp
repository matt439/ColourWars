#include "game/config/paint_fill_json.h"
#include "scripts/probes/level_editor/fixtures.h"
#include "scripts/acceptance/support/paint_fill_variants.h"

#include <iostream>

namespace level_editor_acceptance
{
    void check_paint_fill(const fs::path& repo, const fs::path& scratch)
    {
        const fs::path levels = repo / "game/content/levels";
        const fs::path source = levels / "turbulence_fill_trial.json";
        const fs::path copy = scratch / "authored-fill.json";
        const fs::path tuning = repo / "game/content/tuning.json";
        const std::string original = read_text(source);
        LevelDocument document(tuning);
        document.load(source);
        const Entry baffle = named(document, EntryKind::collision, "centre_baffle");
        reject_without_change(document, [&] { document.erase(baffle); }, "Erasing a referenced fill object succeeded");
        reject_without_change(document, [&] { document.set_property(baffle, "paintable_faces/left", "false"); },
            "Disabling one of the two authored trigger faces succeeded");
        document.save(copy);
        LevelDocument reopened(tuning);
        reopened.load(copy);
        require(parse(reopened.serialize()) == parse(original) && !reopened.dirty(),
            "The Fill Trial changed across save and reopen");
        acceptance::check_invalid_paint_fill(levels, scratch, [&](const fs::path& path, const auto&, bool)
        {
            refuses_file(reopened, path, "paint_fill", "The editor accepted an invalid paint fill");
            require(reopened.path() == copy && !reopened.dirty() && !reopened.can_undo(),
                "A refused fill file changed the open document or its history");
        });
        // A left face can receive paint from a left face on another object.
        auto split = parse(original);
        split["paint_fill"]["target"]["object"].SetString("crossover_a");
        split["paint_fill"]["target"]["face"].SetString("left");
        const fs::path split_path = scratch / "fill-two-objects.json";
        write_text(split_path, encode(split));
        reopened.load(split_path);
        require(reopened.validate().empty() && parse(reopened.serialize()) == split,
            "A distinct target object with a trigger's face name did not open");
        // C25 / F020 / F061: duplicate "name" keys on a collision object (in either order)
        // are now rejected by general duplicate-key validation before paint_fill runs.
        const std::string needle = "\"name\": \"centre_baffle\"";
        const std::size_t name_at = original.find(needle);
        require(name_at != std::string::npos, "Fill Trial must contain centre_baffle name field");
        for (const auto& [file_name, replacement] : {
            std::pair{ "fill-dup-name-first.json", "\"name\": \"centre_baffle\", \"name\": \"other\"" },
            std::pair{ "fill-dup-name-second.json", "\"name\": \"other\", \"name\": \"centre_baffle\"" } })
        {
            std::string raw = original;
            raw.replace(name_at, needle.size(), replacement);
            const fs::path dup_path = scratch / file_name;
            write_text(dup_path, raw);
            refuses_file(reopened, dup_path, "repeats the JSON key 'name'",
                (std::string("The editor accepted duplicate collision object name keys in ") + file_name).c_str());
        }
        auto far_slab = parse(original);
        rapidjson::Value slab_object(rapidjson::kObjectType);
        auto& alloc = far_slab.GetAllocator();
        slab_object.AddMember("name", "far_slab", alloc);
        slab_object.AddMember("type", "FixedSlabPaintable", alloc);
        slab_object.AddMember("collision_type", "STRUCTURE_FIXED_SLAB", alloc);
        slab_object.AddMember("material", "eraser", alloc);
        rapidjson::Value slab_spec(rapidjson::kObjectType);
        slab_spec.AddMember("x", 70000.0, alloc);
        slab_spec.AddMember("y", 400.0, alloc);
        slab_spec.AddMember("rise", "right", alloc);
        slab_object.AddMember("slab", slab_spec, alloc);
        rapidjson::Value faces(rapidjson::kObjectType);
        for (const char* side : { "left", "top", "right", "bottom" }) { faces.AddMember(rapidjson::StringRef(side), true, alloc); }
        slab_object.AddMember("paintable_faces", faces, alloc);
        far_slab["collision_objects"].PushBack(slab_object, alloc);
        const fs::path far_slab_path = scratch / "fill-far-slab.json";
        write_text(far_slab_path, encode(far_slab));
        refuses_file(reopened, far_slab_path, "65536",
            "The editor accepted an out-of-range fixed slab in paint_fill");
        bool decode_refused = false;
        try { (void)paint_fill_json::decode(far_slab); }
        catch (const std::invalid_argument& error)
        {
            const std::string what = error.what();
            decode_refused = what.find("paint_fill") != std::string::npos &&
                what.find("65536") != std::string::npos;
        }
        require(decode_refused, "Standalone paint_fill_json::decode accepted an out-of-range fixed slab");
        std::cout << "PASS Fill Trial round trip, referenced-object edits and malformed fill regions\n";
    }
}
