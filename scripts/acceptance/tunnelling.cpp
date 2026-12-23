#include "game/pch.h"
#include "game/contracts/simulation.h"
#include "game/config/tunnelling_limits.h"
#include "game/objects/level/level_loaded_info.h"
#include "game/objects/level/level_object_builder.h"
#include "game/objects/projectiles/projectile_builder.h"
#include "game/objects/terrain/structure.h"
#include "scripts/acceptance/support/sprite_sheet.h"
#include "engine/collision/tunnelling.h"
#include "scripts/acceptance/support/json_fixture.h"
#include "scripts/acceptance/support/probe.h"
#include "scripts/acceptance/support/stage_catalog.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

using namespace labrador;

// The engine's anti-tunnelling bound, evaluated by the game against the real
// tuning and every shipped stage, and the one place it says "unsafe" and the
// game is right to ignore it: a swept projectile.
namespace
{
	using acceptance::require;

	struct World
	{
		RenderResources render;
		AudioResources audio;
		PlaySettings preferences;

		explicit World(const std::filesystem::path& content)
		{
			for (const char* sheet : { "sprite_sheet_1", "paint_fx", "terrain" })
			{
				render.add_sprite_sheet(sheet, acceptance::read_cpu_sprite_sheet(
					(content / "textures" / (std::string(sheet) + ".json")).string().c_str(),
					TextureHandle{}));
			}
			audio.add_sound_bank("paint_exe", SoundBank::silent());
		}

		LevelObjectBuilder builder(const GameTuning& tuning)
		{
			return LevelObjectBuilder(&render, &preferences, &tuning.paint());
		}
	};

	// Copies of the authored tuning with one edit, written beside this case.
	struct Fixtures : acceptance::JsonVariants
	{
		Fixtures(const std::filesystem::path& content, const std::filesystem::path& folder) :
			acceptance::JsonVariants(content / "tuning.json", L"tunnelling-tuning", folder) {}

		// A fixture file of its own, beside the tuning variants.
		std::filesystem::path write_text(const std::string& name, const std::string& text) const
		{
			const auto path = this->folder() / name;
			acceptance::write_text(path, text);
			return path;
		}

		template<class Edit>
		GameTuning load(Edit edit)
		{
			return GameTuning(write(edit).string().c_str());
		}
	};

	// The message from check_stage_tunnelling, or empty when it passes.
	std::string rejection(const GameTuning& tuning, const LevelObjectBuilder& builder,
		const JsonValue& objects, float seconds_per_step = simulation::seconds_per_step)
	{
		try
		{
			check_stage_tunnelling(tuning, builder, objects, seconds_per_step);
		}
		catch (const std::runtime_error& error)
		{
			return error.what();
		}
		return {};
	}

	bool mentions(const std::string& message, std::initializer_list<const char*> parts)
	{
		return std::all_of(parts.begin(), parts.end(),
			[&](const char* part) { return message.find(part) != std::string::npos; });
	}

	void check_shipped(World& world, const std::filesystem::path& content)
	{
		const GameTuning tuning((content / "tuning.json").string().c_str());
		const LevelObjectBuilder builder = world.builder(tuning);
		const PlayerTuning& player = tuning.player();
		// The farthest step Player::update can take: x_initial_velocity is
		// unclamped on the first step of input, drop_down_velocity is added
		// after the y clamp, and paint underfoot (on as shipped) scales the
		// horizontal pair by the friendly speed factor.
		const float boost = player.paint_underfoot.enabled ? player.paint_underfoot.own_speed_multiplier : 1.0f;
		const Vector2F travel = Vector2F(
			std::max(player.max_velocity.x, std::abs(player.x_initial_velocity)) * boost,
			player.max_velocity.y + std::abs(player.drop_down_velocity)) * simulation::seconds_per_step;
		for (const acceptance::ManifestEntry& level : acceptance::manifest_level_paths(content))
		{
			const LevelLoadedInfo info(labrador::path_to_utf8(level.path).c_str());
			info.validate();
			const JsonValue objects = info.collision_objects_json();
			const std::string failure = rejection(tuning, builder, objects);
			require(failure.empty(), "A shipped stage failed the tunnelling bound: " + failure);

			float thinnest_width = std::numeric_limits<float>::max();
			float thinnest_height = std::numeric_limits<float>::max();
			for (const auto& object : builder.build_collision_objects(objects, TeamColour{}))
			{
				const RectangleF box = object->shape()->bounding_box();
				thinnest_width = std::min(thinnest_width, box.width);
				thinnest_height = std::min(thinnest_height, box.height);
			}
			std::cout << level.path.filename().string() << ": " << objects.size()
				<< " collision objects; thinnest " << thinnest_width << " wide, "
				<< thinnest_height << " high; player travels " << travel.x << " x "
				<< travel.y << " per step against bounds of "
				<< max_safe_displacement(player.size.x, thinnest_width) << " x "
				<< max_safe_displacement(player.size.y, thinnest_height) << "\n";
		}
	}

	void check_rejections(World& world, const std::filesystem::path& content,
		Fixtures& fixtures)
	{
		const auto course = (content / "levels/movement_course.json").string();
		const LevelLoadedInfo info(course.c_str());
		const JsonValue objects = info.collision_objects_json();

		const GameTuning falling = fixtures.load([](rapidjson::Document& d)
			{ d["player"]["max_velocity"]["y"].SetFloat(1.0e5f); });
		const std::string vertical = rejection(falling, world.builder(falling), objects);
		require(mentions(vertical, { "movement_course.json", "collision_objects", "a player",
			"vertically", "height", "max_safe_displacement", "player.max_velocity.y" }),
			"A player fast enough to fall through a floor was not rejected with its object, "
			"axis and key: " + vertical);

		const GameTuning running = fixtures.load([](rapidjson::Document& d)
			{ d["player"]["max_velocity"]["x"].SetFloat(1.0e5f); });
		const std::string horizontal = rejection(running, world.builder(running), objects);
		require(mentions(horizontal, { "movement_course.json", "horizontally", "width",
			"player.max_velocity.x" }),
			"A player fast enough to run through a wall was not rejected: " + horizontal);

		// The two speeds Player::update sets past its clamp count too.
		const GameTuning starting = fixtures.load([](rapidjson::Document& d)
			{ d["player"]["x_initial_velocity"].SetFloat(1.0e5f); });
		const std::string first_step = rejection(starting, world.builder(starting), objects);
		require(mentions(first_step, { "horizontally", "player.x_initial_velocity" }),
			"A first step of input fast enough to cross a wall was not rejected: " + first_step);

		const GameTuning dropping = fixtures.load([](rapidjson::Document& d)
			{ d["player"]["drop_down_velocity"].SetFloat(1.0e5f); });
		const std::string drop = rejection(dropping, world.builder(dropping), objects);
		require(mentions(drop, { "vertically", "player.drop_down_velocity" }),
			"A drop-through fast enough to cross a floor was not rejected: " + drop);

		// A non-positive extent or cap would make the bound meaningless; the
		// tuning reader refuses one at load, before any stage is checked.
		for (const char* field : { "size", "max_velocity" })
		{
			const auto path = fixtures.write([field](rapidjson::Document& d)
				{ d["player"][field]["y"].SetFloat(0.0f); });
			bool refused = false;
			try { const GameTuning invalid(path.string().c_str()); }
			catch (const std::runtime_error& error)
			{
				refused = mentions(error.what(), { "player", field });
			}
			require(refused, std::string("A zero player.") + field + ".y loaded");
		}

		// The engine's boundary is unsafe: touching endpoints are no contact.
		// A half-second step makes the travel exact: 120 + 10 is the bound.
		// The drop-through speed is zeroed so max_velocity.y alone is the travel.
		const auto slab = fixtures.write_text("tunnelling-slab.json", R"({ "collision_objects": [
			{ "type": "Structure", "collision_type": "STRUCTURE",
			  "sheet_name": "sprite_sheet_1", "frame_name": "square_white_4", "colour": "808080",
			  "rectangle": { "x": 0, "y": 0, "width": 1000, "height": 10 } } ] })");
		const JsonDocument slab_document = read_json_file(slab.string().c_str());
		const JsonValue slab_objects = slab_document.root().array("collision_objects");
		require(fixtures.load([](rapidjson::Document&) {}).player().size.y == 120.0f,
			"The boundary fixture assumes the authored 120-unit player height");
		for (const float speed : { 259.0f, 260.0f })
		{
			const GameTuning edge = fixtures.load([speed](rapidjson::Document& d)
				{
					d["player"]["max_velocity"]["y"].SetFloat(speed);
					d["player"]["drop_down_velocity"].SetFloat(0.0f);
				});
			const std::string message = rejection(edge, world.builder(edge), slab_objects, 0.5f);
			require(speed == 260.0f ? mentions(message, { "vertically", "is 130," }) : message.empty(),
				"The stage check disagreed with labrador::can_tunnel at its boundary: " + message);
		}
		// A sloped fixed slab uses its axis-aligned cross-section (~53.67 x 26.83),
		// not its rotated bounding box (~170.73 x 101.47).
		const auto fixed_slab = fixtures.write_text("tunnelling-fixed-slab.json", R"({ "collision_objects": [
			{ "name": "sloped", "type": "FixedSlabPaintable", "collision_type": "STRUCTURE_FIXED_SLAB",
			  "material": "eraser", "slab": { "x": 1240.0, "y": 880.0, "rise": "right" },
			  "paintable_faces": { "left": true, "top": true, "right": true, "bottom": true } } ] })");
		const JsonDocument fixed_slab_document = read_json_file(fixed_slab.string().c_str());
		const JsonValue fixed_slab_objects = fixed_slab_document.root().array("collision_objects");
		require(fixtures.load([](rapidjson::Document&) {}).player().size.x == 52.0f,
			"The fixed-slab fixture assumes the authored 52-unit player width");
		for (const float speed : { 290.0f, 300.0f })
		{
			const GameTuning slab_y = fixtures.load([speed](rapidjson::Document& d)
				{
					d["player"]["max_velocity"]["y"].SetFloat(speed);
					d["player"]["drop_down_velocity"].SetFloat(0.0f);
					d["player"]["paint_underfoot"]["enabled"].SetBool(false);
					d["player"]["max_velocity"]["x"].SetFloat(100.0f);
					d["player"]["x_initial_velocity"].SetFloat(1.0f);
				});
			const std::string message = rejection(slab_y, world.builder(slab_y), fixed_slab_objects, 0.5f);
			require(speed == 300.0f ? mentions(message, { "vertically", "height" }) : message.empty(),
				"The fixed-slab vertical tunnelling bound disagreed with its cross-section: " + message);
		}
		for (const float speed : { 205.0f, 215.0f })
		{
			const GameTuning slab_x = fixtures.load([speed](rapidjson::Document& d)
				{
					d["player"]["max_velocity"]["x"].SetFloat(speed);
					d["player"]["x_initial_velocity"].SetFloat(1.0f);
					d["player"]["drop_down_velocity"].SetFloat(0.0f);
					d["player"]["paint_underfoot"]["enabled"].SetBool(false);
					d["player"]["max_velocity"]["y"].SetFloat(100.0f);
				});
			const std::string message = rejection(slab_x, world.builder(slab_x), fixed_slab_objects, 0.5f);
			require(speed == 215.0f ? mentions(message, { "horizontally", "width" }) : message.empty(),
				"The fixed-slab horizontal tunnelling bound disagreed with its cross-section: " + message);
		}
		std::cout << "Rejected: falling, running, a first step and a drop-through past the "
			"course's geometry, a zero size or cap at load, a step landing exactly on "
			"the engine's boundary, and speeds crossing a sloped fixed slab's cross-section.\n";
	}

	// The row this case closes said "the sniper's 2000 u/s already exceeds
	// it". By the engine's arithmetic a jet at the projectile cap is unsafe
	// against a thin slab; it is exempt because Projectile::resolve_sweep tests
	// its trajectory, and this is that trajectory.
	void check_swept_exemption(World& world, const std::filesystem::path& content)
	{
		const GameTuning tuning((content / "tuning.json").string().c_str());
		const ProjectileTuning& jet = tuning.projectile(ProjectileType::jet);
		const float speed = jet.max_velocity.x;
		const RectangleF slab(0.0f, 0.0f, 10.0f, 100.0f);
		require(is_swept(ProjectileType::jet) && !is_swept(ProjectileType::rolling),
			"The swept exemption no longer matches the kinds the sweep serves");
		require(can_tunnel(speed * simulation::seconds_per_step, jet.details.col_rect_size.x, slab.width),
			"The demonstration needs a jet the endpoint test alone could lose");

		auto cover = std::make_unique<Structure>("sprite_sheet_1", "square_white_4", slab,
			std::make_unique<RectangleF>(slab), &world.render, CollisionObjectType::structure);
		CollisionObject* targets[]{ cover.get() };
		auto shots = ProjectileBuilder(&tuning, &world.render).build_projectiles({ -40.0f, 50.0f },
			{ speed, 0.0f }, PlayerTeam::a, 0, Colour::blue, ProjectileType::jet, &world.render);
		Projectile& shot = *shots.at(0);
		shot.update(simulation::seconds_per_step);
		require(shot.shape()->bounding_box().left() > slab.right(),
			"The jet's endpoint should already be past the slab, as the bound predicts");
		shot.resolve_movement_contacts(targets);
		const auto contact = shot.take_blocked_contact();
		require(shot.for_deletion() && contact.has_value() &&
			std::abs(contact->position.x) < 0.001f,
			"The swept jet passed through a slab the engine's bound calls unsafe");
		std::cout << "Swept: a jet at " << speed << " u/s travels " << speed * simulation::seconds_per_step
			<< " per step past a 10-unit slab (bound " << max_safe_displacement(
				jet.details.col_rect_size.x, slab.width) << ") and still stops on its face.\n";
	}
}

int main(int argc, char** argv)
{
	return acceptance::run_probe("tunnelling", [&]
	{
		require(argc == 2, "Usage: tunnelling.exe <game/content directory>");
		const std::filesystem::path content = argv[1];
		World world(content);
		Fixtures fixtures(content,
			std::filesystem::absolute(argv[0]).parent_path() / "tunnelling-fixtures");
		check_shipped(world, content);
		check_rejections(world, content, fixtures);
		check_swept_exemption(world, content);
		std::cout << "PASS tunnelling: shipped stages within the engine's bound, "
			"rejections at load and per stage, and the swept projectile exemption.\n";
		return 0;
	});
}
