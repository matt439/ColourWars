#include "game/pch.h"
#include "game/config/presentation/presentation.h"
#include "game/config/presentation/menu_geometry.h"
#include "game/config/tuning.h"
#include "game/objects/level/level_loaded_info.h"
#include "game/objects/level/level_object_builder.h"
#include "game/objects/terrain/arena_backdrop.h"
#include "game/states/main_menu/menu_paint_backdrop.h"
#include "game/states/menu_panel.h"
#include "game/carried/ui_text_drop_shadow.h"
#include "scripts/acceptance/support/sprite_sheet.h"
#include "engine/audio/audio_resources.h"
#include "engine/render/sprite_font_file.h"
#include "scripts/acceptance/support/content_world.h"
#include "scripts/acceptance/support/json_fixture.h"
#include "scripts/acceptance/support/probe.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

using namespace labrador;

namespace
{
    using acceptance::require;

    using acceptance::read_document;
    using acceptance::write_document;

    void short_weapon_descriptions(rapidjson::Document& document)
    {
        // Heading-edge fixtures move the shared origin. Keep unrelated weapon
        // prose inside its own paper without changing the heading or row geometry.
        auto& descriptions = document["main_menu"]["weapon_descriptions"];
        for (auto member = descriptions.MemberBegin(); member != descriptions.MemberEnd(); ++member)
        {
            member->value.SetString("Fit");
        }
        // The subs' descriptions take the same place while a sub is chosen (ROAD#11).
        auto& subs = document["menu_text"]["subs"]["choices"];
        for (auto member = subs.MemberBegin(); member != subs.MemberEnd(); ++member)
        {
            member->value["description"].SetString("Fit");
        }
    }

    void short_worn_join_rows(rapidjson::Document& d)
    {
        // So are Join's rows for a pad wearing the widest profile name, which
        // would otherwise own the moved origin's right edge.
        d["menu_text"]["connection"]["join_reconnect_suffix"].SetString(" R");
        d["menu_text"]["labels"]["worn_profile"].SetString("{device}{name}");
    }

    using World = acceptance::ContentWorld;

    struct Variants : acceptance::JsonVariants
    {
        Variants(const std::filesystem::path& content, const std::filesystem::path& folder) :
            acceptance::JsonVariants(content / "presentation.json", L"menu-presentation", folder) {}

        template<class Edit>
        Presentation load(Edit edit)
        {
            const auto path = write(edit);
            return Presentation(path.string().c_str());
        }

        template<class Edit>
        void rejects(const char* owner, const char* field, Edit edit, World* resources = nullptr)
        {
            const auto path = write(edit);
            bool contextual = false;
            std::string diagnostic = "accepted without exception";
            try
            {
                const Presentation invalid(path.string().c_str());
                if (resources != nullptr) { invalid.validate_resources(resources->render, resources->audio); }
            }
            catch (const std::runtime_error& error)
            {
                const std::string message = error.what();
                diagnostic = message;
                contextual = message.find(path.filename().string()) != std::string::npos &&
                    message.find(owner) != std::string::npos && message.find(field) != std::string::npos;
            }
            require(contextual, std::string("Invalid ") + owner + '.' + field +
                " did not identify its source file and field: " + diagnostic);
        }
    };

    void check_defaults(const Presentation& look)
    {
        const MenuStyle& menu = look.menu();
        require(menu.layout.position == Vector2F(150.0f, 150.0f) &&
            menu.layout.size == Vector2F(300.0f, 75.0f) &&
            menu.layout.spacing == Vector2F(250.0f, 150.0f) &&
            menu.sprite_sheet == "sprite_sheet_1" && menu.fill_frame == "pixel",
            "Authored menu defaults changed the previous base layout or fill artwork");
        const auto& main = look.main_menu();
        require(main.setup_box_size == Vector2F(1760.0f, 920.0f) && main.setup_focus_padding == Vector2F(28.0f, 7.0f) &&
            main.setup_shadow_offset == 2.0f &&
            (Vector2F(1920.0f, menu.footer_y) - main.setup_box_size) / 2.0f == Vector2F(80.0f, 20.0f),
            "Authored setup paper changed its reviewed size or placement above the shared footer");
        require(main.team_box_size == Vector2F(1840.0f, 920.0f) &&
            main.team_warning_position == Vector2F(150.0f, 860.0f) &&
            main.team_select.spacing == Vector2F(250.0f, 125.0f) && main.team_select.size == Vector2F(50.0f, 50.0f),
            "Authored Team paper changed its reviewed warning or existing selection geometry");
        require(main.weapon_box_size == Vector2F(1840.0f, 920.0f) &&
            main.weapon_select.spacing == Vector2F(250.0f, 125.0f) && main.weapon_select.size == Vector2F(120.0f, 64.0f) &&
            main.weapon_description_colour == main.art.ink,
            "Authored Weapon paper changed its reviewed ink or existing selection geometry");
        require(main.stage_box_size == Vector2F(1840.0f, 920.0f) &&
            main.stage_select.selected_ink == main.art.focus_ink && main.stage_select.unselected == main.art.ink &&
            main.stage_select.selected == menu.highlight,
            "Authored Stage paper changed its reviewed ink or selected preview accent");
        require(main.team_select_sheet == "sprite_sheet_1" &&
            main.team_select_frames == std::array<std::string, 3>{ "team_select_a", "team_select_center", "team_select_b" } &&
            main.team_select_selected_frames == std::array<std::string, 3>{ "team_select_a_selected",
                "team_select_center_selected", "team_select_b_selected" },
            "Authored team assets changed their A/centre/B order or readiness defaults");
    }

    void check_quick_review(Variants& variants, World& world)
    {
        for(const char* body : {"No duration", "{duration} and {duration}"})
            variants.rejects("quick_match","body",[body](rapidjson::Document& d) {
                d["menu_text"]["quick_match"]["body"].SetString(body,d.GetAllocator()); });
        variants.rejects("quick_match","body",[](rapidjson::Document& d) {
            std::string long_body(2000,'W'); long_body+="{duration}";
            d["menu_text"]["quick_match"]["body"].SetString(long_body.c_str(),d.GetAllocator()); },&world);
        for(const char* key : {"heading_position","body_position","start_position","customise_position","back_position"})
        {
            variants.rejects("quick_match",key,[key](rapidjson::Document& d) { d["main_menu"]["quick_match"].RemoveMember(key); });
            variants.rejects("quick_match",key,[key](rapidjson::Document& d) { d["main_menu"]["quick_match"][key]["x"].SetDouble(1e100); });
        }
        variants.rejects("home_quick_position","overlaps",[](rapidjson::Document& d) {
            d["main_menu"]["home_quick_position"]["y"].SetFloat(420); }, &world);
        variants.rejects("quick_match","customise_position",[](rapidjson::Document& d) {
            d["main_menu"]["quick_match"]["customise_position"]["y"].SetFloat(650); }, &world);
        variants.rejects("quick_match","body_position",[](rapidjson::Document& d) {
            d["main_menu"]["quick_match"]["body_position"]["y"].SetFloat(649); }, &world);
        // Literal authored paper right edge (1840) and padding (28), with
        // independently measured Back glyphs: inclusive edge then 0.25 outside.
        const auto defaults=variants.load([](rapidjson::Document&){});
        const float width=world.render.measure_text(world.render.resolve_sprite_font(defaults.menu().item_font),
            defaults.menu_text().item(MenuItem::back)).x;
        const auto at=[width](float extra) { return [width,extra](rapidjson::Document& d) {
            d["main_menu"]["quick_match"]["back_position"]["x"].SetFloat(1840.0f-28.0f-width+extra); }; };
        variants.load(at(0)).validate_resources(world.render,world.audio);
        variants.rejects("quick_match","back_position",at(0.25f),&world);
        // F021: placeholder-only quick_match.body strips cleanly to empty literal.
        variants.load([](rapidjson::Document& d) {
            d["menu_text"]["quick_match"]["body"].SetString("{duration}", d.GetAllocator());
        }).validate_resources(world.render, world.audio);
        // F022: Graphics heading must clear both the help column and row 0 focus card.
        const auto& controls = defaults.controls_settings();
        const auto heading_font = world.render.resolve_sprite_font(defaults.menu().heading_font);
        std::string wide_heading = "W";
        while (world.render.measure_text(heading_font, std::wstring(wide_heading.begin(), wide_heading.end())).x <=
            controls.controls_position.x - controls.heading_position.x)
        {
            wide_heading.push_back('W');
        }
        variants.rejects("graphics.heading", "controls column", [&wide_heading](rapidjson::Document& d) {
            d["menu_text"]["graphics"]["heading"].SetString(wide_heading.c_str(), d.GetAllocator());
        }, &world);
        const float heading_height = world.render.measure_text(
            heading_font, defaults.menu_text().graphics.heading).y;
        const float overlap_y = controls.layout.position.y - controls.art.focus_padding.y - heading_height + 1.0f;
        variants.rejects("graphics.heading", "first focus card", [overlap_y](rapidjson::Document& d) {
            d["controls_settings"]["heading_position"]["y"].SetFloat(overlap_y);
        }, &world);
    }

    void check_score_basis(Variants& variants, World& world)
    {
        variants.rejects("results_menu","score_basis_y",[](rapidjson::Document& d){d["results_menu"].RemoveMember("score_basis_y");});
        for(const char* key:{"share_basis","empty_share_basis"})
        {
            variants.rejects("results",key,[key](rapidjson::Document& d){d["menu_text"]["results"].RemoveMember(key);});
            variants.rejects("results",key,[key](rapidjson::Document& d){
                d["menu_text"]["results"][key].SetString(std::string(500,'W').c_str(),d.GetAllocator());},&world);
        }
        for(float y:{255.0f,404.75f,490.0f,635.0f})
            variants.rejects("results_menu","score_basis_y",[y](rapidjson::Document& d){d["results_menu"]["score_basis_y"].SetFloat(y);},&world);
        const auto defaults=variants.load([](rapidjson::Document&){});
        const auto font=world.render.resolve_sprite_font(defaults.results_menu().contribution_font);
        const float height=std::max(world.render.measure_text(font,defaults.menu_text().results.share_basis).y,
            world.render.measure_text(font,defaults.menu_text().results.empty_share_basis).y);
        // Shipped percentage plate top: panel110 + fill offset380 + border10 - padding18 = 482.
        const auto at=[height](float extra){return [height,extra](rapidjson::Document& d){
            d["results_menu"]["score_basis_y"].SetFloat(482.0f-height+extra);};};
        variants.load(at(0)).validate_resources(world.render,world.audio);
        variants.rejects("results_menu","score_basis_y",at(0.25f),&world);
    }

    void check_gate_permission(Variants& variants)
    {
        const auto reversed = variants.load([](rapidjson::Document& d)
        {
            d["gate_permission"]["ink"].SetString("FFFFFF");
            d["gate_permission"]["paper"].SetString("000000");
            d["gate_permission"]["inset"].SetFloat(0.0f);
        });
        require(reversed.gate_permission().ink == Colour::white &&
            reversed.gate_permission().paper == Colour::black &&
            reversed.gate_permission().inset == 0.0f,
            "Gate permission rejected an opaque high-contrast reversed palette or zero inset");
        for (const char* key : { "ink", "paper", "size", "inset", "keyline_width" })
        {
            variants.rejects("gate_permission", key, [key](rapidjson::Document& d)
                { d["gate_permission"].RemoveMember(key); });
            variants.rejects("gate_permission", key, [key](rapidjson::Document& d)
                { d["gate_permission"][key].SetNull(); });
        }
        for (const char* key : { "inset", "keyline_width" })
        {
            variants.rejects("gate_permission", key, [key](rapidjson::Document& d)
                { d["gate_permission"][key].SetFloat(-1.0f); });
            variants.rejects("gate_permission", key, [key](rapidjson::Document& d)
                { d["gate_permission"][key].SetDouble(1e100); });
        }
        variants.rejects("gate_permission", "keyline_width", [](rapidjson::Document& d)
            { d["gate_permission"]["keyline_width"].SetFloat(0.0f); });
        variants.rejects("gate_permission", "keyline_width", [](rapidjson::Document& d)
        {
            auto& cue = d["gate_permission"];
            cue["keyline_width"].SetFloat(cue["size"]["x"].GetFloat() / 4.0f);
        });
        for (const char* axis : { "x", "y" })
        {
            variants.rejects("gate_permission", "size", [axis](rapidjson::Document& d)
                { d["gate_permission"]["size"][axis].SetFloat(0.0f); });
            variants.rejects("gate_permission", "size", [axis](rapidjson::Document& d)
                { d["gate_permission"]["size"][axis].SetDouble(1e100); });
        }
        for (const char* key : { "ink", "paper" })
        {
            variants.rejects("gate_permission", key, [key](rapidjson::Document& d)
                { d["gate_permission"][key].SetString("FFFFFF80"); });
        }
        variants.rejects("gate_permission", "ink", [](rapidjson::Document& d)
        {
            d["gate_permission"]["ink"].SetString("FFFFFF");
            d["gate_permission"]["paper"].SetString("FFFFFF");
        });
        variants.rejects("gate_permission", "paper", [](rapidjson::Document& d)
        {
            d["gate_permission"]["ink"].SetString("303030");
            d["gate_permission"]["paper"].SetString("505050");
        });
    }

    void check_ferry_direction(Variants& variants)
    {
        const auto reversed = variants.load([](rapidjson::Document& d)
        {
            d["ferry_direction"]["ink"].SetString("FFFFFF");
            d["ferry_direction"]["paper"].SetString("000000");
            d["ferry_direction"]["gap"].SetFloat(0.0f);
        });
        require(reversed.ferry_direction().ink == Colour::white &&
            reversed.ferry_direction().paper == Colour::black && reversed.ferry_direction().gap == 0.0f,
            "Ferry direction rejected reversed opaque high-contrast colours or a zero gap");
        for (const char* key : { "ink", "paper", "size", "gap", "keyline_width", "lift_width" })
        {
            variants.rejects("ferry_direction", key, [key](rapidjson::Document& d)
                { d["ferry_direction"].RemoveMember(key); });
            variants.rejects("ferry_direction", key, [key](rapidjson::Document& d)
                { d["ferry_direction"][key].SetNull(); });
        }
        for (const char* key : { "gap", "keyline_width", "lift_width" })
        {
            variants.rejects("ferry_direction", key, [key](rapidjson::Document& d)
                { d["ferry_direction"][key].SetFloat(-1.0f); });
            variants.rejects("ferry_direction", key, [key](rapidjson::Document& d)
                { d["ferry_direction"][key].SetDouble(1e100); });
        }
        variants.rejects("ferry_direction", "keyline_width", [](rapidjson::Document& d)
            { d["ferry_direction"]["keyline_width"].SetFloat(0.0f); });
        variants.rejects("ferry_direction", "lift_width", [](rapidjson::Document& d)
            { d["ferry_direction"]["lift_width"].SetFloat(0.0f); });
        variants.rejects("ferry_direction", "keyline_width", [](rapidjson::Document& d)
        {
            auto& cue = d["ferry_direction"];
            cue["keyline_width"].SetFloat(cue["size"]["y"].GetFloat() / 4.0f);
        });
        for (const char* axis : { "x", "y" })
        {
            variants.rejects("ferry_direction", "size", [axis](rapidjson::Document& d)
                { d["ferry_direction"]["size"][axis].SetFloat(0.0f); });
            variants.rejects("ferry_direction", "size", [axis](rapidjson::Document& d)
                { d["ferry_direction"]["size"][axis].SetDouble(1e100); });
        }
        for (const char* key : { "ink", "paper" })
        {
            variants.rejects("ferry_direction", key, [key](rapidjson::Document& d)
                { d["ferry_direction"][key].SetString("FFFFFF80"); });
        }
        variants.rejects("ferry_direction", "ink", [](rapidjson::Document& d)
        {
            d["ferry_direction"]["ink"].SetString("FFFFFF");
            d["ferry_direction"]["paper"].SetString("FFFFFF");
        });
        variants.rejects("ferry_direction", "paper", [](rapidjson::Document& d)
        {
            d["ferry_direction"]["ink"].SetString("303030");
            d["ferry_direction"]["paper"].SetString("505050");
        });
    }

    void check_camera_options(Variants& variants)
    {
        struct Field
        {
            const char* name;
            float CameraPresentation::* member;
            float candidate;
        };
        const std::array<Field, 3> fields{{
            { "minimum_world_width", &CameraPresentation::minimum_world_width, 1280.0f },
            { "horizontal_lead_seconds", &CameraPresentation::horizontal_lead_seconds, 0.25f },
            { "horizontal_lead_max_distance", &CameraPresentation::horizontal_lead_max_distance, 200.0f }
        }};
        const auto candidate = [&](rapidjson::Document& d)
        {
            auto& camera = d["camera"];
            for (const Field& field : fields)
            {
                camera.RemoveMember(field.name);
                camera.AddMember(rapidjson::StringRef(field.name), field.candidate, d.GetAllocator());
            }
        };
        const auto missing = variants.load([&](rapidjson::Document& d)
        {
            for (const Field& field : fields) { d["camera"].RemoveMember(field.name); }
        });
        const auto zero = variants.load([&](rapidjson::Document& d)
        {
            candidate(d);
            for (const Field& field : fields) { d["camera"][field.name].SetFloat(0.0f); }
        });
        const auto custom = variants.load(candidate);
        for (const Field& field : fields)
        {
            require(missing.camera().*field.member == 0.0f && zero.camera().*field.member == 0.0f,
                std::string("Optional camera.") + field.name + " did not accept missing or explicit zero");
            require(custom.camera().*field.member == field.candidate,
                std::string("Custom camera.") + field.name + " was not loaded exactly");
            const auto omitted = variants.load([&](rapidjson::Document& d)
            {
                candidate(d);
                d["camera"].RemoveMember(field.name);
            });
            for (const Field& other : fields)
            {
                const float expected = other.member == field.member ? 0.0f : other.candidate;
                require(omitted.camera().*other.member == expected,
                    std::string("Omitting camera.") + field.name + " changed an independent camera option");
            }
            for (const double invalid : { -0.01, 1e100 })
            {
                variants.rejects("camera", field.name, [&](rapidjson::Document& d)
                {
                    candidate(d);
                    d["camera"][field.name].SetDouble(invalid);
                });
            }
            variants.rejects("camera", field.name, [&](rapidjson::Document& d)
                { candidate(d); d["camera"][field.name].SetBool(true); });
            variants.rejects("camera", field.name, [&](rapidjson::Document& d)
                { candidate(d); d["camera"][field.name].SetString("0.25"); });
            variants.rejects("camera", field.name, [&](rapidjson::Document& d)
                { candidate(d); d["camera"][field.name].SetNull(); });
            variants.rejects("camera", field.name, [&](rapidjson::Document& d)
                { candidate(d); d["camera"][field.name].SetArray(); });
        }
    }

    void check_practice_row_spacing(Variants& variants)
    {
        // Optional: a file from before the key keeps the old 0.8 share of the
        // Pause spacing; when present it must be positive and is read exactly.
        const auto missing = variants.load([](rapidjson::Document& d)
            { d["pause_menu"].RemoveMember("practice_row_spacing"); });
        require(missing.pause_menu().practice_row_spacing == missing.pause_menu().layout.spacing.y * 0.8f,
            "A presentation without pause_menu.practice_row_spacing lost the 0.8 share of the Pause spacing");
        const auto custom = variants.load([](rapidjson::Document& d)
            { d["pause_menu"]["practice_row_spacing"].SetFloat(100.0f); });
        require(custom.pause_menu().practice_row_spacing == 100.0f,
            "Custom pause_menu.practice_row_spacing was not loaded exactly");
        for (const double invalid : { 0.0, -1.0, 1e100 })
        {
            variants.rejects("pause_menu", "practice_row_spacing", [invalid](rapidjson::Document& d)
                { d["pause_menu"]["practice_row_spacing"].SetDouble(invalid); });
        }
        variants.rejects("pause_menu", "practice_row_spacing", [](rapidjson::Document& d)
            { d["pause_menu"]["practice_row_spacing"].SetString("96"); });
        std::cout << "PASS pause_menu.practice_row_spacing: optional 0.8 fallback, exact custom value, "
            "non-positive and non-number refusals\n";
    }

    void check_figure_cross_checks(Variants& variants)
    {
        // The constructor's cross-checks name where in the file they look.
        variants.rejects("respawn_redraw: canvas_size", "figure.canvas_size", [](rapidjson::Document& d)
            { d["respawn_redraw"]["canvas_size"]["x"].SetFloat(72.0f); });
        const auto slip = [](rapidjson::Document& d, const char* id) -> rapidjson::Value&
        {
            for (auto& entry : d["figure"]["slips"]["list"].GetArray())
            {
                if (std::string(entry["id"].GetString()) == id) { return entry["strokes"][0]; }
            }
            throw std::runtime_error(std::string("figure.slips has no slip '") + id + "'");
        };
        variants.rejects("figure.slips: slip 'back_ear_overshoot'", "existing respawn_redraw stroke",
            [&](rapidjson::Document& d) { slip(d, "back_ear_overshoot")["stroke"].SetInt(999); });
        variants.rejects("figure.slips: slip 'back_ear_overshoot'", "keep the pen on the canvas",
            [&](rapidjson::Document& d) { slip(d, "back_ear_overshoot")["points"][0]["x"].SetFloat(200.0f); });
        // front_ear_low and front_ear_tall both replace stroke 4; only their
        // exclusive pair keeps one person from drawing both.
        variants.rejects("figure.slips: 'front_ear_low' and 'front_ear_tall'", "both change respawn stroke 4",
            [](rapidjson::Document& d)
            {
                auto& pairs = d["figure"]["slips"]["exclusive"];
                for (auto pair = pairs.Begin(); pair != pairs.End(); ++pair)
                {
                    if (std::string((*pair)[0].GetString()) == "front_ear_low" &&
                        std::string((*pair)[1].GetString()) == "front_ear_tall")
                    {
                        pairs.Erase(pair);
                        return;
                    }
                }
                throw std::runtime_error("figure.slips lost the front_ear_low/front_ear_tall exclusive pair");
            });
        std::cout << "PASS figure cross-checks: respawn canvas and slip refusals name their position in the file\n";
    }

    void check_unknown_keys(Variants& variants)
    {
        // Each object with an optional member refuses a key its reader does not
        // read, so a misspelt optional key stops the load instead of falling
        // back. A '_' comment key is still accepted.
        const auto slip = [](rapidjson::Document& d, const char* id, rapidjson::SizeType edit) -> rapidjson::Value&
        {
            for (auto& entry : d["figure"]["slips"]["list"].GetArray())
            {
                if (std::string(entry["id"].GetString()) == id) { return entry["strokes"][edit]; }
            }
            throw std::runtime_error(std::string("figure.slips has no slip '") + id + "'");
        };
        struct Site
        {
            const char* owner;
            std::function<rapidjson::Value& (rapidjson::Document&)> object;
        };
        const std::vector<Site> sites{
            { "camera", [](rapidjson::Document& d) -> rapidjson::Value& { return d["camera"]; } },
            { "main_menu", [](rapidjson::Document& d) -> rapidjson::Value& { return d["main_menu"]; } },
            { "menu_text", [](rapidjson::Document& d) -> rapidjson::Value& { return d["menu_text"]; } },
            { "pause_menu", [](rapidjson::Document& d) -> rapidjson::Value& { return d["pause_menu"]; } },
            { "main_menu.stage_scan", [](rapidjson::Document& d) -> rapidjson::Value&
                { return d["main_menu"]["stage_scan"]; } },
            { "menu_text.stage_scan", [](rapidjson::Document& d) -> rapidjson::Value&
                { return d["menu_text"]["stage_scan"]; } },
            { "strokes", [slip](rapidjson::Document& d) -> rapidjson::Value&
                { return slip(d, "smirk_line_overshoot", 0); } },
            { "strokes", [slip](rapidjson::Document& d) -> rapidjson::Value&
                { return slip(d, "smirk_line_overshoot", 1); } },
            { "strokes", [slip](rapidjson::Document& d) -> rapidjson::Value&
                { return slip(d, "front_ear_short", 0); } },
            { "match.controls_text", [](rapidjson::Document& d) -> rapidjson::Value&
                { return d["match"]["controls_text"]; } },
            { "shadow_offset", [](rapidjson::Document& d) -> rapidjson::Value&
                { return d["match"]["controls_text"]["shadow_offset"]; } },
        };
        for (const Site& site : sites)
        {
            variants.rejects(site.owner, "misspelt_optional_key", [&](rapidjson::Document& d)
                { site.object(d).AddMember("misspelt_optional_key", true, d.GetAllocator()); });
            variants.load([&](rapidjson::Document& d)
                { site.object(d).AddMember("_reviewer_note", "kept", d.GetAllocator()); });
        }
        // The key that chooses a slip edit, misspelt, is refused rather than
        // read as a replacement.
        variants.rejects("strokes", "remvoe", [&](rapidjson::Document& d)
        {
            auto& edit = slip(d, "front_ear_short", 0);
            edit.RemoveMember("remove");
            edit.AddMember("remvoe", true, d.GetAllocator());
        });
        std::cout << "PASS unknown keys: camera, main_menu, menu_text, pause_menu, both stage_scan blocks, "
            "slip stroke edits and match.controls_text refuse a misspelt key and accept a comment key\n";
    }

    void check_layout(Variants& variants, World& world)
    {
        const auto custom = variants.load([](rapidjson::Document& d)
        {
            auto& layout = d["menu_style"]["layout"];
            layout["position"]["x"].SetInt(150); layout["position"]["y"].SetInt(120);
            layout["size"]["x"].SetInt(450); layout["size"]["y"].SetInt(90);
            layout["spacing"]["x"].SetInt(510); layout["spacing"]["y"].SetInt(180);
        });
        custom.validate_resources(world.render, world.audio);
        require(custom.menu().layout.position == Vector2F(150.0f, 120.0f) &&
            custom.menu().layout.size == Vector2F(450.0f, 90.0f) &&
            custom.menu().layout.spacing == Vector2F(510.0f, 180.0f), "Custom base menu layout was not loaded exactly");
        const auto boundary = variants.load([](rapidjson::Document& d)
        {
            auto& layout = d["menu_style"]["layout"];
            layout["position"]["x"].SetInt(0); layout["position"]["y"].SetInt(0);
            layout["size"]["x"].SetInt(1920); layout["size"]["y"].SetInt(1080);
            layout["spacing"]["x"].SetInt(1920); layout["spacing"]["y"].SetInt(1080);
        });
        require(boundary.menu().layout.size == Vector2F(1920.0f, 1080.0f) &&
            boundary.menu().layout.spacing == Vector2F(1920.0f, 1080.0f), "Inclusive base layout limits were rejected");
        const auto one_item = variants.load([](rapidjson::Document& d)
        {
            d["menu_style"]["layout"]["spacing"]["x"].SetInt(0);
            d["menu_style"]["layout"]["spacing"]["y"].SetInt(0);
        });
        require(one_item.menu().layout.spacing == Vector2F::zero, "A one-item base layout cannot use zero spacing");
        variants.rejects("menu_style", "layout", [](rapidjson::Document& d) { d["menu_style"].RemoveMember("layout"); });
        for (const char* section : { "position", "size", "spacing" })
        {
            variants.rejects("menu_style", "layout", [section](rapidjson::Document& d)
                { d["menu_style"]["layout"].RemoveMember(section); });
            variants.rejects("menu_style", "layout", [section](rapidjson::Document& d)
                { d["menu_style"]["layout"][section].SetArray(); });
            for (const char* axis : { "x", "y" })
            {
                variants.rejects("menu_style", "layout", [section, axis](rapidjson::Document& d)
                    { d["menu_style"]["layout"][section].RemoveMember(axis); });
                variants.rejects("menu_style", "layout", [section, axis](rapidjson::Document& d)
                    { d["menu_style"]["layout"][section][axis].SetBool(true); });
                variants.rejects("menu_style", "layout", [section, axis](rapidjson::Document& d)
                    { d["menu_style"]["layout"][section][axis].SetDouble(1e100); });
                variants.rejects("menu_style", "layout", [section, axis](rapidjson::Document& d)
                    { d["menu_style"]["layout"][section][axis].SetDouble(-0.01); });
            }
        }
        for (const char* axis : { "x", "y" })
        {
            variants.rejects("menu_style", "size", [axis](rapidjson::Document& d)
                { d["menu_style"]["layout"]["size"][axis].SetInt(0); });
            const int limit = std::string(axis) == "x" ? 1920 : 1080;
            variants.rejects("menu_style", "position", [axis, limit](rapidjson::Document& d)
                { d["menu_style"]["layout"]["position"][axis].SetInt(limit); });
            variants.rejects("menu_style", "spacing", [axis, limit](rapidjson::Document& d)
                { d["menu_style"]["layout"]["spacing"][axis].SetInt(limit + 1); });
        }
        // Credits fits its body into the face right of its origin, clear of the
        // shade and focus padding: 1840 - 8 - 28 = 1804 for the shipped paper,
        // inside the 1820 the reader's interior allows the origin.
        const auto credits_at = [](float x)
        {
            return [x](rapidjson::Document& d) { d["main_menu"]["credits"]["position"]["x"].SetFloat(x); };
        };
        variants.load(credits_at(1803.75f)).validate_resources(world.render, world.audio);
        variants.rejects("main_menu.credits", "text", credits_at(1804.0f), &world);
    }
}

#include "scripts/acceptance/menu_presentation/setup_checks.h"
#include "scripts/acceptance/menu_presentation/paper_checks.h"

namespace
{
    std::unique_ptr<SpriteSheet> sparse_sheet(std::initializer_list<const char*> names)
    {
        NameTable<SpriteFrame> frames("sprite frame");
        for (const char* name : names) { frames.add(name, SpriteFrame(RectangleI(0, 0, 4, 4))); }
        return std::make_unique<SpriteSheet>(TextureHandle{}, std::move(frames), NameTable<AnimationStrip>("animation strip"));
    }

    void check_assets(Variants& variants, World& world)
    {
        world.render.add_sprite_sheet("authored_menu_fill", sparse_sheet({ "authored_fill" }));
        world.render.add_sprite_sheet("authored_team_choices", sparse_sheet({ "choice_a", "choice_center", "choice_b",
            "ready_a", "ready_center", "ready_b" }));
        const auto custom = variants.load([](rapidjson::Document& d)
        {
            d["menu_style"]["sprite_sheet"].SetString("authored_menu_fill");
            d["menu_style"]["fill_frame"].SetString("authored_fill");
            auto& team = d["main_menu"]["team_select"];
            team["sheet"].SetString("authored_team_choices");
            team["frames"]["a"].SetString("choice_a"); team["frames"]["center"].SetString("choice_center");
            team["frames"]["b"].SetString("choice_b");
            team["selected_frames"]["a"].SetString("ready_a"); team["selected_frames"]["center"].SetString("ready_center");
            team["selected_frames"]["b"].SetString("ready_b");
        });
        custom.validate_resources(world.render, world.audio);
        require(custom.menu().sprite_sheet == "authored_menu_fill" && custom.menu().fill_frame == "authored_fill" &&
            custom.main_menu().team_select_sheet == "authored_team_choices" &&
            custom.main_menu().team_select_frames == std::array<std::string, 3>{ "choice_a", "choice_center", "choice_b" } &&
            custom.main_menu().team_select_selected_frames == std::array<std::string, 3>{ "ready_a", "ready_center", "ready_b" },
            "Custom menu/team artwork names or role ordering were lost");

        // There is no legacy atlas or 'pixel' frame in this resource bag. Real
        // paper construction must resolve both authored names successfully.
        RenderResources sparse;
        sparse.add_sprite_sheet("authored_menu_fill", sparse_sheet({ "authored_fill" }));
        const FocusGroup focus;
        const RectangleF rectangle(100.0f, 120.0f, 800.0f, 600.0f);
        MenuPaperArtwork paper(rectangle, &sparse, &custom.menu(), &custom.main_menu().art, &focus);
        require(paper.bounds() == rectangle, "Authored paper construction changed its panel geometry");
        paper.set_hidden(true);
        DrawList no_device;
        paper.draw(no_device); // Hidden artwork may never touch a renderer.

        const auto string_field = [&](const char* owner, const char* key, auto container)
        {
            variants.rejects(owner, key, [&](rapidjson::Document& d) { container(d).RemoveMember(key); });
            variants.rejects(owner, key, [&](rapidjson::Document& d) { container(d)[key].SetString(""); });
            variants.rejects(owner, key, [&](rapidjson::Document& d) { container(d)[key].SetInt(7); });
            variants.rejects(owner, key, [&](rapidjson::Document& d) { container(d)[key].SetNull(); });
            variants.rejects(owner, key, [&](rapidjson::Document& d)
                { container(d)[key].SetString("nul\0identifier", 14, d.GetAllocator()); });
            const char* resource_key = std::string(key) == "sprite_sheet" ? "fill_frame" :
                (std::string(key) == "sheet" ? "frames.a" : key);
            variants.rejects(owner, resource_key, [&](rapidjson::Document& d)
                { container(d)[key].SetString("missing_menu_asset"); }, &world);
        };
        for (const char* key : { "sprite_sheet", "fill_frame" })
        {
            string_field("menu_style", key, [](rapidjson::Document& d) -> rapidjson::Value& { return d["menu_style"]; });
        }
        string_field("main_menu.team_select", "sheet", [](rapidjson::Document& d) -> rapidjson::Value&
            { return d["main_menu"]["team_select"]; });
        for (const char* group : { "frames", "selected_frames" })
        {
            variants.rejects("main_menu.team_select", group, [group](rapidjson::Document& d)
                { d["main_menu"]["team_select"].RemoveMember(group); });
            for (const char* role : { "a", "center", "b" })
            {
                string_field("main_menu.team_select", role, [group](rapidjson::Document& d) -> rapidjson::Value&
                    { return d["main_menu"]["team_select"][group]; });
            }
        }
    }

    void replace_builtin_pixel_references(rapidjson::Value& value, rapidjson::Document::AllocatorType& allocator)
    {
        if (value.IsObject())
        {
            // Other atlases also own a frame called pixel (notably painter's
            // redraw pen). Only references to the removed atlas may change.
            const bool builtin_sheet = value.HasMember("sprite_sheet") && value["sprite_sheet"].IsString() &&
                std::string(value["sprite_sheet"].GetString()) == "sprite_sheet_1";
            for (auto member = value.MemberBegin(); member != value.MemberEnd(); ++member)
            {
                if (builtin_sheet && member->value.IsString() &&
                    std::string(member->value.GetString(), member->value.GetStringLength()) == "pixel")
                {
                    member->value.SetString("square_white_4", allocator);
                }
                else { replace_builtin_pixel_references(member->value, allocator); }
            }
        }
        else if (value.IsArray())
        {
            for (auto& item : value.GetArray()) { replace_builtin_pixel_references(item, allocator); }
        }
    }

    void check_wave6_regressions(Variants& variants, World& world,
        const Presentation& defaults, const std::filesystem::path& content)
    {
        // F011: arena_gags is required, and arena_caption_font is checked separately from debug_overlay.font.
        variants.rejects("menu_text", "arena_gags", [](rapidjson::Document& d)
        {
            d["menu_text"].RemoveMember("arena_gags");
        });
        variants.rejects("match", "arena_caption_font", [](rapidjson::Document& d)
        {
            d["match"]["arena_caption_font"].SetString("missing_arena_caption_font");
        }, &world);
        {
            SpriteFontFile font = read_sprite_font_file((content / "fonts/courier_prime_bold_16.spritefont").string());
            std::erase_if(font.glyphs, [](const Glyph& glyph) { return glyph.character == U'^'; });
            auto limited = std::make_unique<Font>(TextureHandle{}, font.glyphs, font.line_spacing);
            world.render.add_font("wave6_arena_caption_limited", std::move(limited));
            // Changing match.arena_caption_font to a font missing '^' must fail menu_text.arena_gags
            // even while debug_overlay.font stays courier_prime_bold_16.
            variants.rejects("menu_text.arena_gags", "cloud_marquee", [](rapidjson::Document& d)
            {
                d["match"]["arena_caption_font"].SetString("wave6_arena_caption_limited");
            }, &world);
        }
        // F011: LevelObjectBuilder::build_scenery places ArenaCanvasLayer after paper_sky
        // and CrossfeedGagsLayer at the end for crossfeed.json.
        {
            const GameTuning tuning((content / "tuning.json").string().c_str());
            const PlaySettings preferences;
            const LevelObjectBuilder builder(&world.render, &preferences, &tuning.paint(),
                &defaults.gate_permission(), &defaults.ferry_direction(),
                &defaults.menu_text().arena_gags, defaults.match().arena_caption_font);
            const LevelLoadedInfo crossfeed((content / "levels/crossfeed.json").string().c_str());
            const auto scenery = builder.build_scenery(crossfeed);
            require(scenery.size() == crossfeed.non_collision_objects_json().size() + 2 &&
                dynamic_cast<const ArenaCanvasLayer*>(scenery[1].get()) != nullptr &&
                dynamic_cast<const CrossfeedGagsLayer*>(scenery.back().get()) != nullptr,
                "Crossfeed build_scenery must place ArenaCanvasLayer after paper_sky and CrossfeedGagsLayer last");
            builder.validate_objects(crossfeed);
        }

        // F045: Stage Select record_y must stay inside stage_inside (not merely above footer_y)
        // with signed shadows and played-only line checked.
        variants.rejects("main_menu.stage_select", "record_y", [](rapidjson::Document& d)
        {
            d["main_menu"]["stage_select"]["record_y"].SetFloat(920.0f);
        }, &world);
        variants.rejects("main_menu.stage_select", "record_y", [](rapidjson::Document& d)
        {
            // Preview bottom (330+500=830) + rule (2) = 832; record_y=835 + shadow.y=-10 => 825 < 832.
            d["main_menu"]["stage_select"]["record_y"].SetFloat(835.0f);
            d["menu_style"]["shadow"]["detail_offset"]["y"].SetFloat(-10.0f);
        }, &world);
        variants.rejects("menu_text.records", "wave6_arena_caption_limited", [](rapidjson::Document& d)
        {
            d["main_menu"]["stage_select"]["record_font"].SetString("wave6_arena_caption_limited");
            d["menu_text"]["records"]["played"].SetString("{count} ^ PLAYED");
        }, &world);

        // F013 + F046 + F068: MenuPaintBackdrop asset validation, time clamping/wrapping,
        // and margin/footer containment.
        const GameTuning tuning((content / "tuning.json").string().c_str());
        const PlaySettings preferences;
        const MenuStyle& style = defaults.menu();
        const MainMenuPresentation& main = defaults.main_menu();
        const RectangleF shipped_paper = menu_geometry::footer_paper(main.title_box_size, style.footer_y);
        MenuPaintBackdrop backdrop(shipped_paper, style.footer_y, &style, &main.art,
            &defaults.team_palette(), &tuning.player().running, &main.weapon_select_art,
            &preferences, &world.render);
        require(backdrop.shows_left_painter() && backdrop.shows_right_painter() &&
            backdrop.static_quads_clear_of(shipped_paper) &&
            backdrop.static_quads_clear_of(menu_geometry::footer_band(style)) &&
            backdrop.static_quads_clear_of(RectangleF(0.0f, 0.0f, 48.0f, 48.0f)),
            "Shipped MenuPaintBackdrop must show both margin painters without overlapping paper, footer or corner guard");

        // Wide paper or short footer suppresses margin props and keeps static quads clear.
        const RectangleF wide_paper(80.0f, 20.0f, 1760.0f, 920.0f);
        MenuPaintBackdrop wide_backdrop(wide_paper, style.footer_y, &style, &main.art,
            &defaults.team_palette(), &tuning.player().running, &main.weapon_select_art,
            &preferences, &world.render);
        require(!wide_backdrop.shows_left_painter() && !wide_backdrop.shows_right_painter() &&
            wide_backdrop.static_quads_clear_of(wide_paper) &&
            wide_backdrop.static_quads_clear_of(menu_geometry::footer_band(style)),
            "Wide-paper MenuPaintBackdrop must omit painters and keep quads out of paper and footer");

        const float short_footer = 300.0f;
        const RectangleF short_paper = menu_geometry::footer_paper(Vector2F(1320.0f, 260.0f), short_footer);
        MenuPaintBackdrop short_backdrop(short_paper, short_footer, &style, &main.art,
            &defaults.team_palette(), &tuning.player().running, &main.weapon_select_art,
            &preferences, &world.render);
        require(!short_backdrop.shows_left_painter() && !short_backdrop.shows_right_painter() &&
            short_backdrop.static_quads_clear_of(short_paper) &&
            short_backdrop.static_quads_clear_of(RectangleF(0.0f, short_footer, 1920.0f, 1080.0f - short_footer)),
            "Short-footer MenuPaintBackdrop must omit painters and keep quads out of paper and footer");

        // F046: set_time and animation_frame stay finite and in range.
        for (const double bad_time : { -5.0, std::numeric_limits<double>::quiet_NaN(),
            std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity() })
        {
            backdrop.set_time(bad_time);
            require(backdrop.time() == 0.0, "MenuPaintBackdrop::set_time must clamp negative/non-finite times to 0");
        }
        for (const double sample_time : { -10.0, 0.0, 0.25, 1e30,
            std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity() })
        {
            for (const int offset : { -3, 0, 2, 11 })
            {
                const int frame = MenuPaintBackdrop::animation_frame(sample_time, 6, offset);
                require(frame >= 0 && frame < 6, "MenuPaintBackdrop::animation_frame escaped [0, count)");
            }
        }
        require(MenuPaintBackdrop::animation_frame(0.25, 6, 0) == 2 &&
            MenuPaintBackdrop::animation_frame(0.25, 6, 2) == 4 &&
            MenuPaintBackdrop::animation_frame(0.0, 0, 2) == 0,
            "MenuPaintBackdrop::animation_frame changed normal progression or zero-count guard");

        // F068: missing painter strip or weapon frame throws loudly instead of swallowing.
        PlayerAnimationTuning bad_run = tuning.player().running;
        bad_run.strip = "missing_backdrop_strip";
        bool painter_threw = false;
        try
        {
            MenuPaintBackdrop missing(shipped_paper, style.footer_y, &style, &main.art,
                &defaults.team_palette(), &bad_run, &main.weapon_select_art,
                &preferences, &world.render);
        }
        catch (const std::exception&) { painter_threw = true; }
        require(painter_threw, "MenuPaintBackdrop silently swallowed a missing painter strip");

        WeaponSelectArtworkPresentation bad_weapons = main.weapon_select_art;
        bad_weapons.choices[static_cast<size_t>(WeaponType::sprayer)].frame = "missing_backdrop_weapon";
        bool weapon_threw = false;
        try
        {
            MenuPaintBackdrop missing(shipped_paper, style.footer_y, &style, &main.art,
                &defaults.team_palette(), &tuning.player().running, &bad_weapons,
                &preferences, &world.render);
        }
        catch (const std::exception&) { weapon_threw = true; }
        require(weapon_threw, "MenuPaintBackdrop silently swallowed a missing weapon frame");
    }

    void check_required_primitive(Variants& variants, World& world, const std::filesystem::path& content)
    {
        auto sheet = read_document(content / "textures/sprite_sheet_1.json");
        auto& frames = sheet["sprite_frames"];
        bool removed = false;
        for (auto frame = frames.Begin(); frame != frames.End(); ++frame)
        {
            if (std::string((*frame)["name"].GetString()) == "pixel")
            {
                frames.Erase(frame);
                removed = true;
                break;
            }
        }
        require(removed, "Required primitive regression fixture has no authored pixel frame");
        const auto path = variants.folder() / "sheet-without-pixel.json";
        write_document(sheet, path);
        world.render.add_sprite_sheet("sprite_sheet_1", acceptance::read_cpu_sprite_sheet(
            path.string().c_str(), TextureHandle{}, content / "textures/sprite_sheet_1.json"));
        // Point data-owned sprite_sheet_1 pixel references at a substitute,
        // including the custom menu atlas, so only the explicit guard for
        // non-menu C++ primitive users can catch the missing built-in frame.
        variants.rejects("built-in primitive frame", "pixel", [](rapidjson::Document& d)
        {
            replace_builtin_pixel_references(d, d.GetAllocator());
            d["menu_style"]["sprite_sheet"].SetString("authored_menu_fill");
            d["menu_style"]["fill_frame"].SetString("authored_fill");
        }, &world);
    }
}

int main(int argc, char** argv)
{
    return acceptance::run_probe("menu presentation", [&]
    {
        require(argc == 2, "Usage: menu_presentation.exe <staged content directory>");
        const std::filesystem::path content(argv[1]);
        Variants variants(content, std::filesystem::absolute(argv[0]).parent_path() / "menu-presentation-fixtures");
        World world(content);
        const Presentation defaults((content / "presentation.json").string().c_str());
        check_defaults(defaults);
        defaults.validate_resources(world.render, world.audio);
        check_quick_review(variants, world);
        check_score_basis(variants, world);
        check_camera_options(variants);
        check_practice_row_spacing(variants);
        check_figure_cross_checks(variants);
        check_unknown_keys(variants);
        check_gate_permission(variants);
        check_ferry_direction(variants);
        check_layout(variants, world);
        check_setup_panel(variants, world);
        check_setup_geometry(variants, world);
        check_team_paper(variants, world);
        check_weapon_paper(variants, world);
        check_stage_paper(variants, world);
        check_assets(variants, world);
        check_wave6_regressions(variants, world, defaults, content);
        // practice_sub_label must refuse the SubType::count sentinel (F102).
        {
            bool threw = false;
            try { static_cast<void>(defaults.menu_text().practice_sub_label(SubType::count)); }
            catch (const std::out_of_range&) { threw = true; }
            require(threw, "MenuText::practice_sub_label accepted SubType::count sentinel");
        }
        check_required_primitive(variants, world, content);
        std::cout << "PASS menu presentation: unchanged defaults, optional camera framing, authored base layout/artwork, contextual rejection, "
            "sparse paper construction and retained built-in primitive validation.\n";
        return 0;
    });
}
