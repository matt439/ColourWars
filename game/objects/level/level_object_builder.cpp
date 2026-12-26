#include "game/pch.h"
#include "game/objects/level/level_object_builder.h"
#include "game/objects/level/level_loaded_info.h"
#include "game/objects/terrain/arena_backdrop.h"
#include "game/carried/removed_members.h"
#include "engine/math/triangle.h"
#include "game/objects/terrain/airbrush_shadow.h"
#include "game/objects/terrain/drifting_visual.h"
#include "game/contracts/horizontal_motion_contract.h"
#include "game/objects/terrain/translating_structure_paintable.h"
#include "game/objects/terrain/team_gate_structure_paintable.h"
#include "game/contracts/team_gate_contract.h"
#include "game/contracts/level_format.h"
#include "game/objects/terrain/fixed_slab_paintable.h"
#include "game/objects/terrain/fixed_slab_shadow.h"
#include "game/objects/terrain/primitive_frame.h"
#include "game/objects/terrain/translated_airbrush_shadow.h"
#include "game/contracts/paint_face_geometry.h"
#include "game/contracts/fixed_slab_paint_geometry.h"
#include "engine/collision/narrow_phase.h"
#include "engine/render/visual.h"
#include <cmath>
#include <initializer_list>
#include <optional>

using namespace labrador;
namespace key = level_format::key;
namespace object_type = level_format::object_type;

namespace
{
	// The viewport manager's divider rectangles are the primitive texel in black.
	const Colour divider_colour = Colour::black;

	class ViewportDivider final : public GameObject, public TextureObject
	{
	public:
		ViewportDivider(const ViewportManager* viewport_manager, size_t index,
			RenderResources* render_resources) :
			TextureObject(primitive_frame::sheet, primitive_frame::pixel,
				render_resources, divider_colour),
			viewport_manager_(viewport_manager), index_(index)
		{
		}

		void update(float /*dt*/) override {}

		void draw(DrawList& draw_list) const override
		{
			this->TextureObject::draw(draw_list, this->bounds());
		}

		RectangleF bounds() const override
		{
			// The layout stays fixed for a match; its pixel dimensions do not.
			return this->viewport_manager_->viewport_dividers().at(this->index_);
		}

	private:
		const ViewportManager* viewport_manager_;
		size_t index_;
	};

	bool is_hex_rgb(const std::string& text)
	{
		return text.length() == 6 &&
			text.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos;
	}

	// A CSS name or RRGGBB, and grey: nothing in the picture has been coloured
	// yet, so team hues never appear in the scenery (docs/backstory.md).
	Colour colour_of(const JsonValue& json)
	{
		const std::string name = json.string(key::colour);
		const std::optional<Colour> named = colour_from_name(name);
		if (!named && !is_hex_rgb(name))
		{
			throw std::runtime_error(json.where() +
				": '" + name + "' is not a colour name or RRGGBB");
		}
		const Colour colour = named ? *named : Colour(name);
		if (colour.r != colour.g || colour.g != colour.b)
		{
			throw std::runtime_error(json.where() + ": '" + name +
				"' is not a grey; the picture is grey until a colour is saved");
		}
		return colour;
	}

	// Accept both rectangle encodings; report the object and expected keys
	// if neither is supplied.
	RectangleF checked_rectangle(const JsonValue& json,
		const RectangleF& rectangle)
	{
		if (!std::isfinite(rectangle.x) || !std::isfinite(rectangle.y) ||
			!std::isfinite(rectangle.width) || !std::isfinite(rectangle.height) ||
			rectangle.width <= 0.0f || rectangle.height <= 0.0f ||
			!std::isfinite(rectangle.right()) || !std::isfinite(rectangle.bottom()) ||
			!(rectangle.right() > rectangle.left()) || !(rectangle.bottom() > rectangle.top()))
		{
			throw std::runtime_error(json.where() +
				" needs finite coordinates and positive width and height");
		}
		try
		{
			level_format::limit::check_object_rectangle(rectangle.x, rectangle.y,
				rectangle.width, rectangle.height);
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(json.where() + " " + error.what());
		}
		return rectangle;
	}

	// A ramp's triangle, validated against the shared upright right-triangle
	// contract and the format's bounding-box limits.
	TriangleRightAxisAligned decode_triangle(const JsonValue& json, bool rise_right)
	{
		const JsonValue triangle_json = json.object(key::triangle);
		const double x1 = triangle_json.number("x1");
		const double y1 = triangle_json.number("y1");
		const double x2 = triangle_json.number("x2");
		const double y2 = triangle_json.number("y2");
		const double x3 = triangle_json.number("x3");
		const double y3 = triangle_json.number("y3");
		try
		{
			level_format::validate_ramp_triangle(x1, y1, x2, y2, x3, y3, rise_right);
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(triangle_json.where() + " " + error.what());
		}
		const TriangleRightAxisAligned triangle(
			static_cast<float>(x1), static_cast<float>(y1),
			static_cast<float>(x2), static_cast<float>(y2),
			static_cast<float>(x3), static_cast<float>(y3));
		const RectangleF box = triangle.bounding_box();
		try
		{
			level_format::limit::check_object_rectangle(box.x, box.y, box.width, box.height);
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(triangle_json.where() + " " + error.what());
		}
		return triangle;
	}

	RectangleF decode_rectangle(const JsonValue& json)
	{
		if (json.has(key::rectangle))
		{
			const JsonValue rectangle = json.object(key::rectangle);
			return checked_rectangle(rectangle, RectangleF(
				rectangle.number("x"),
				rectangle.number("y"),
				rectangle.number("width"),
				rectangle.number("height")));
		}
		if (json.has(key::rectangle_tlbr))
		{
			const JsonValue rectangle = json.object(key::rectangle_tlbr);
			return checked_rectangle(rectangle, colourwars::from_top_left_bottom_right(
				Vector2F(rectangle.number("left"), rectangle.number("top")),
				Vector2F(rectangle.number("right"), rectangle.number("bottom"))));
		}
		throw std::runtime_error(json.where() +
			" has neither a 'rectangle' nor a 'rectangle_tlbr'");
	}

	CollisionObjectType collision_object_type(level_format::Collision collision)
	{
		switch (collision)
		{
		case level_format::Collision::structure: return CollisionObjectType::structure;
		case level_format::Collision::structure_jump_through: return CollisionObjectType::structure_jump_through;
		case level_format::Collision::structure_paintable: return CollisionObjectType::structure_paintable;
		case level_format::Collision::structure_fixed_slab: return CollisionObjectType::structure_fixed_slab;
		case level_format::Collision::structure_ramp_right: return CollisionObjectType::structure_ramp_right;
		case level_format::Collision::structure_ramp_left: return CollisionObjectType::structure_ramp_left;
		}
		throw std::logic_error("level_format::Collision has no CollisionObjectType");
	}

	HorizontalMotionSpec decode_motion(const JsonValue& object, const RectangleF& anchor,
		bool jump_through)
	{
		const JsonValue motion = object.object(key::motion);
		// One axis per mover (ROAD#28, E1): a horizontal mover reads travel_x
		// from its leftmost anchor, a vertical lift travel_y from its topmost.
		const std::string type = motion.string("type");
		if (!horizontal_motion_contract::is_valid_type(type))
		{
			throw std::runtime_error(motion.where() + ": motion type must be 'horizontal' or 'vertical'");
		}
		const bool vertical = type == horizontal_motion_contract::type_vertical;
		for (const char* field : horizontal_motion_contract::refused_fields(vertical))
		{
			if (motion.has(field))
			{
				throw std::runtime_error(motion.where() + ": unsupported motion field '" + field + "'");
			}
		}
		HorizontalMotionSpec result{ anchor, vertical ? 0.0f : motion.number("travel_x"),
			motion.number("period"), motion.number("phase") };
		if (vertical) { result.travel_y = motion.number("travel_y"); }
		// The drive rule is shared with the level editor; only the JSON typing
		// and the message's location are the loader's.
		const auto text = [&motion](const char* key)
		{ return motion.has(key) ? std::optional<std::string>(motion.string(key)) : std::nullopt; };
		try
		{
			const auto drive = horizontal_motion_contract::decode_drive(text("drive"), text("team_a_heads"), vertical);
			result.drive = drive.drive;
			result.team_a_heading = drive.team_a_heading;
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(motion.where() + ": " + error.what());
		}
		try
		{
			HorizontalMotion::validate_spec(result);
			horizontal_motion_contract::validate_collision(contract_spec(result), jump_through);
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(motion.where() + ": " + error.what());
		}
		return result;
	}

	FixedSlabSpec decode_slab(const JsonValue& object)
	{
		for (const char* field : level_format::fixed_slab_refused_keys)
		{
			if (object.has(field))
			{ throw std::runtime_error(object.where() + ": fixed slabs do not support '" + field + "'"); }
		}
		if (object.string(key::material) != std::string(level_format::fixed_slab_material))
		{ throw std::runtime_error(object.where() + ": fixed slabs require the eraser material"); }
		const JsonValue slab = object.object(key::slab);
		for (const char* field : level_format::fixed_slab_refused_slab_keys)
		{
			if (slab.has(field))
			{ throw std::runtime_error(slab.where() + ": unsupported fixed slab field '" + field + "'"); }
		}
		const std::string rise = slab.string("rise");
		if (rise != "left" && rise != "right")
		{ throw std::runtime_error(slab.where() + ": rise must be 'left' or 'right'"); }
		const FixedSlabSpec spec{ { slab.number("x"), slab.number("y") },
			rise == "right" ? FixedSlabRise::right : FixedSlabRise::left };
		try { std::ignore = FixedSlabGeometry(spec); }
		catch (const std::invalid_argument& error)
		{ throw std::runtime_error(slab.where() + ": " + error.what()); }
		return spec;
	}

	// The record's collision tag, which the format must allow on its type.
	CollisionObjectType collision_type_of(const JsonValue& json,
		const std::string& type)
	{
		const std::string name = json.string(key::collision_type);
		const std::optional<level_format::Collision> collision = level_format::collision_named(name);
		if (!collision)
		{
			throw std::runtime_error(json.where() +
				": '" + name + "' is not a collision type");
		}
		if (!level_format::may_carry(type, *collision))
		{
			throw std::runtime_error(json.where() + ": a " + type +
				" may not have collision type '" + name + "'");
		}
		return collision_object_type(*collision);
	}
}

namespace
{
	// Subtract exact ramp-triangle cross-sections so adjacent faces are clipped
	// only where a ramp's solid half touches them, never across its empty air half.
	std::vector<std::pair<float, float>> clip_ramps(
		const std::vector<std::pair<float, float>>& intervals, float edge,
		bool along_x, bool leading, std::span<const LevelObjectBuilder::RampTriangle> ramps)
	{
		auto result = intervals;
		for (const auto& ramp : ramps)
		{
			float covered_low = 0.0f;
			float covered_high = 0.0f;
			if (along_x)
			{
				const bool reaches = leading
					? (edge > ramp.box.top() && edge <= ramp.box.bottom())
					: (edge >= ramp.box.top() && edge < ramp.box.bottom());
				if (!reaches || ramp.corner_y == ramp.vert_y) { continue; }
				const float t = std::clamp((edge - ramp.vert_y) / (ramp.corner_y - ramp.vert_y), 0.0f, 1.0f);
				const float hx = ramp.corner_x + t * (ramp.horiz_x - ramp.corner_x);
				covered_low = std::min(ramp.corner_x, hx);
				covered_high = std::max(ramp.corner_x, hx);
			}
			else
			{
				const bool reaches = leading
					? (edge > ramp.box.left() && edge <= ramp.box.right())
					: (edge >= ramp.box.left() && edge < ramp.box.right());
				if (!reaches || ramp.corner_x == ramp.horiz_x) { continue; }
				const float t = std::clamp((edge - ramp.horiz_x) / (ramp.corner_x - ramp.horiz_x), 0.0f, 1.0f);
				const float hy = ramp.corner_y + t * (ramp.vert_y - ramp.corner_y);
				covered_low = std::min(ramp.corner_y, hy);
				covered_high = std::max(ramp.corner_y, hy);
			}
			if (!(covered_low < covered_high)) { continue; }
			std::vector<std::pair<float, float>> next;
			for (const auto& [begin, end] : result)
			{
				if (covered_high <= begin || covered_low >= end)
				{
					next.emplace_back(begin, end);
					continue;
				}
				if (begin < covered_low) { next.emplace_back(begin, covered_low); }
				if (covered_high < end) { next.emplace_back(covered_high, end); }
			}
			result = std::move(next);
		}
		return result;
	}

	// The faces of `rectangle` nothing in `flat`, `slabs`, or `ramps` covers.
	TerrainFaces exposed_faces(const RectangleF& rectangle, std::span<const RectangleF> flat,
		std::span<const PaintPolygon> slabs = {},
		std::span<const LevelObjectBuilder::RampTriangle> ramps = {})
	{
		std::vector<PaintFaceRectangle> obstacles;
		obstacles.reserve(flat.size());
		for (const RectangleF& other : flat)
		{
			obstacles.push_back({ other.left(), other.top(), other.right(), other.bottom() });
		}
		TerrainFaces faces;
		faces.top = exposed_paint_intervals(rectangle.left(), rectangle.right(),
			rectangle.top(), true, true, obstacles);
		faces.bottom = exposed_paint_intervals(rectangle.left(), rectangle.right(),
			rectangle.bottom(), true, false, obstacles);
		faces.left = exposed_paint_intervals(rectangle.top(), rectangle.bottom(),
			rectangle.left(), false, true, obstacles);
		faces.right = exposed_paint_intervals(rectangle.top(), rectangle.bottom(),
			rectangle.right(), false, false, obstacles);
		if (!slabs.empty())
		{
			faces.top = clip_paint_polygons(faces.top, { 0.0, rectangle.top() }, { 1.0, 0.0 }, slabs);
			faces.bottom = clip_paint_polygons(faces.bottom, { 0.0, rectangle.bottom() }, { 1.0, 0.0 }, slabs);
			faces.left = clip_paint_polygons(faces.left, { rectangle.left(), 0.0 }, { 0.0, 1.0 }, slabs);
			faces.right = clip_paint_polygons(faces.right, { rectangle.right(), 0.0 }, { 0.0, 1.0 }, slabs);
		}
		if (!ramps.empty())
		{
			faces.top = clip_ramps(faces.top, rectangle.top(), true, true, ramps);
			faces.bottom = clip_ramps(faces.bottom, rectangle.bottom(), true, false, ramps);
			faces.left = clip_ramps(faces.left, rectangle.left(), false, true, ramps);
			faces.right = clip_ramps(faces.right, rectangle.right(), false, false, ramps);
		}
		return faces;
	}

	// An optional Tool Props material; absent keeps the stretched frame.
	std::unique_ptr<const TerrainMaterial> material_of(const JsonValue& json,
		CollisionObjectType type, const Shape& shape, std::span<const RectangleF> flat,
		float mirror_x, std::uint64_t hand, RenderResources* render_resources,
		std::span<const PaintPolygon> slabs = {},
		std::span<const LevelObjectBuilder::RampTriangle> ramps = {})
	{
		if (!json.has(key::material))
		{
			return nullptr;
		}
		try
		{
			return TerrainMaterial::make(json.string(key::material), type, shape,
				exposed_faces(shape.bounding_box(), flat, slabs, ramps), mirror_x, render_resources, hand);
		}
		catch (const std::invalid_argument& error)
		{
			throw std::runtime_error(json.where() + ": " + error.what());
		}
	}

	// Platforms, not walls or the stage's foundations.
	constexpr float shadow_caster_limit = 200.0f;

	// The rules every collision record meets before its type is built, and
	// whether it is a team gate.
	bool checked_record_gate(const JsonValue& json)
	{
		if (json.has(key::drift))
		{
			throw std::runtime_error(json.where() + ": drift belongs only on decorative Visual entries");
		}
		const std::string type = json.string(key::type);
		if (json.has(key::motion) && type != object_type::structure_paintable)
		{
			throw std::runtime_error(json.where() + ": motion belongs only on flat StructurePaintable entries");
		}
		// A team gate is read by the shared rule, so the editor refuses exactly
		// the gates refused here.
		bool gate = false;
		if (json.has(key::gate))
		{
			team_gate_contract::Record record;
			record.gate = json.string(key::gate);
			record.structure_paintable = type == object_type::structure_paintable;
			record.moving = json.has(key::motion);
			if (record.structure_paintable)
			{
				record.solid = level_format::collision_named(json.string(key::collision_type)) ==
					level_format::Collision::structure_paintable;
				const JsonValue face = json.object(key::paintable_faces);
				for (const char* name : level_format::paintable_face_names)
				{
					record.any_paintable_face = record.any_paintable_face || face.boolean(name);
				}
			}
			try { gate = team_gate_contract::decode(record); }
			catch (const std::invalid_argument& error)
			{
				throw std::runtime_error(json.where() + ": gate: " + error.what());
			}
		}
		return gate;
	}

	// What a StructurePaintable record adds to the stage's paint length
	// (level_format::limit). A record that cannot be read adds nothing:
	// building it reports what is wrong, in the builder's own order.
	double authored_paint_length(const JsonValue& json)
	{
		try
		{
			if (json.string(key::type) != object_type::structure_paintable) { return 0.0; }
			const RectangleF rectangle = decode_rectangle(json);
			const JsonValue faces = json.object(key::paintable_faces);
			return level_format::limit::paint_length(rectangle.width, rectangle.height,
				faces.boolean(level_format::face::left), faces.boolean(level_format::face::top),
				faces.boolean(level_format::face::right), faces.boolean(level_format::face::bottom));
		}
		catch (const std::exception&)
		{
			return 0.0;
		}
	}
}

LevelObjectBuilder::LevelObjectBuilder(RenderResources* render_resources,
	const PlaySettings* preferences,
	const PaintTuning* paint, const GatePermissionPresentation* gate_cue,
	const FerryDirectionPresentation* ferry_cue,
	const ArenaGagsText* arena_gags, std::string arena_caption_font) :
	paint_(paint), gate_cue_(gate_cue), ferry_cue_(ferry_cue),
	arena_gags_(arena_gags), arena_caption_font_(std::move(arena_caption_font)),
	render_resources_(render_resources)
{
	this->preferences_ = preferences;

}

std::unique_ptr<CollisionObject>
	LevelObjectBuilder::build_collision_object(const JsonValue& json,
		const TeamColour& team_colours,
		const StageContext& context) const
{
	const bool gate = checked_record_gate(json);
	const std::string type = json.string(key::type);
	if (type == object_type::fixed_slab_paintable)
	{
		return this->build_fixed_slab(json, team_colours, context);
	}
	if (type == object_type::structure)
	{
		const CollisionObjectType collision_type = collision_type_of(json, type);

		const RectangleF rectangle = decode_rectangle(json);

		return std::make_unique<Structure>(
			json.string(key::sheet_name),
			json.string(key::frame_name),
			rectangle,
			std::make_unique<RectangleF>(rectangle),
			this->render_resources_,
			collision_type,
			colour_of(json),
			0.0f,
			Vector2F::zero,
			SpriteFlip::none,
			0.0f,
			material_of(json, collision_type, rectangle, context.solid, context.mirror_x, context.hand,
				this->render_resources_, context.slabs, context.ramps));
	}
	if (type == object_type::structure_paintable)
	{
		const CollisionObjectType collision_type = collision_type_of(json, type);

		const RectangleF rectangle = decode_rectangle(json);

		const JsonValue faces_json = json.object(key::paintable_faces);
		PaintableFaces faces;
		faces.left = faces_json.boolean(level_format::face::left);
		faces.top = faces_json.boolean(level_format::face::top);
		faces.right = faces_json.boolean(level_format::face::right);
		faces.bottom = faces_json.boolean(level_format::face::bottom);

		if (json.has(key::motion))
		{
			const HorizontalMotionSpec motion = decode_motion(json, rectangle,
				collision_type == CollisionObjectType::structure_jump_through);
			return std::make_unique<TranslatingStructurePaintable>(
				json.string(key::sheet_name), json.string(key::frame_name), motion,
				this->render_resources_, this->preferences_, this->paint_,
				collision_type, team_colours, faces, colour_of(json), Vector2F::zero,
				SpriteFlip::none, 0.0f,
				material_of(json, collision_type, rectangle, {}, context.mirror_x, context.hand,
					this->render_resources_), this->ferry_cue_);
		}

		if (gate)
		{
			try
			{
				return std::make_unique<TeamGateStructurePaintable>(
					json.string(key::sheet_name), json.string(key::frame_name), rectangle,
					this->render_resources_, this->preferences_, this->paint_,
					team_colours, faces, context.flat, colour_of(json),
					material_of(json, collision_type, rectangle, context.solid, context.mirror_x, context.hand,
						this->render_resources_, context.slabs, context.ramps), context.slabs, this->gate_cue_);
			}
			catch (const std::invalid_argument& error)
			{
				throw std::runtime_error(json.where() + ": gate: " + error.what());
			}
		}

		return std::make_unique<StructurePaintable>(
			json.string(key::sheet_name),
			json.string(key::frame_name),
			rectangle,
			std::make_unique<RectangleF>(rectangle),
			this->render_resources_,
			this->preferences_,
			this->paint_,
			collision_type,
			team_colours,
			faces,
			context.flat,
			colour_of(json),
			0.0f,
			Vector2F::zero,
			SpriteFlip::none,
			0.0f,
			material_of(json, collision_type, rectangle, context.solid, context.mirror_x, context.hand,
				this->render_resources_, context.slabs, context.ramps), context.slabs);
	}
	if (type == object_type::structure_ramp)
	{
		const CollisionObjectType collision_type = collision_type_of(json, type);

		const TriangleRightAxisAligned triangle = decode_triangle(
			json, collision_type == CollisionObjectType::structure_ramp_right);

		// The sheet's ramp frame is right-handed; mirror it for left-handed collision geometry.
		const SpriteFlip flip =
			collision_type == CollisionObjectType::structure_ramp_left
			? SpriteFlip::horizontal
			: SpriteFlip::none;

		return std::make_unique<Structure>(
			json.string(key::sheet_name),
			json.string(key::frame_name),
			triangle.bounding_box(),
			std::make_unique<TriangleRightAxisAligned>(triangle),
			this->render_resources_,
			collision_type,
			colour_of(json),
			0.0f,
			Vector2F::zero,
			flip,
			0.0f,
			material_of(json, collision_type, triangle, context.solid, context.mirror_x, context.hand,
				this->render_resources_, context.slabs, context.ramps));
	}

	throw std::runtime_error(json.where() +
		": '" + type + "' is not a collision object type");
}

std::unique_ptr<GameObject>
	LevelObjectBuilder::build_non_collision_object(const JsonValue& json) const
{
	if (json.has(key::motion))
	{
		throw std::runtime_error(json.where() + ": motion belongs only on flat StructurePaintable entries");
	}
	if (json.has(key::gate))
	{
		throw std::runtime_error(json.where() + ": gate: gate belongs only on a StructurePaintable");
	}
	const std::string type = json.string(key::type);
	if (type == object_type::visual)
	{
		if (json.has(key::drift))
		{
			const JsonValue drift = json.object(key::drift);
			try
			{
				return std::make_unique<DriftingVisual>(json.string(key::sheet_name),
					json.string(key::frame_name), decode_rectangle(json), this->render_resources_,
					this->preferences_, colour_of(json), drift.number("distance"),
					drift.number("period"), drift.number("phase"));
			}
			catch (const std::invalid_argument& error)
			{
				throw std::runtime_error(drift.where() + ": " + error.what());
			}
		}
		return std::make_unique<Visual>(
			json.string(key::sheet_name),
			json.string(key::frame_name),
			decode_rectangle(json),
			this->render_resources_,
			colour_of(json));
	}

	throw std::runtime_error(json.where() +
		": '" + type + "' is not a non-collision object type");
}

LevelObjectBuilder::StageContext
	LevelObjectBuilder::stage_context(const JsonValue& json)
{
	// Only flat structures block paint. Ramps deliberately let projectiles pass
	// through, and decorative art must not remove reachable scoring surface.
	// The same rectangles decide which edges of the terrain are outlined.
	StageContext context;
	float left = 0.0f;
	float right = 0.0f;
	for (size_t index = 0; index < json.size(); ++index)
	{
		const JsonValue object = json.at(index);
		const std::string type = object.string(key::type);
		// A moving anchor must not permanently bury a static scoring face or outline.
		// Its complete travel/standing envelope is checked by Level admission.
		if (object.has(key::motion)) { continue; }
		if (type == object_type::structure || type == object_type::structure_paintable)
		{
			const RectangleF rectangle = decode_rectangle(object);
			left = context.flat.empty() ? rectangle.left() : std::min(left, rectangle.left());
			right = context.flat.empty() ? rectangle.right() : std::max(right, rectangle.right());
			context.flat.push_back(rectangle);
			context.solid.push_back(rectangle);
		}
		else if (type == object_type::structure_ramp)
		{
			const TriangleRightAxisAligned triangle = decode_triangle(
				object, collision_type_of(object, type) == CollisionObjectType::structure_ramp_right);
			int corner_index = -1;
			for (int i = 0; i < 3; ++i)
			{
				const Vector2F p = triangle.points[i];
				const Vector2F u = triangle.points[(i + 1) % 3];
				const Vector2F v = triangle.points[(i + 2) % 3];
				const bool u_vert = u.x == p.x;
				const bool u_horiz = u.y == p.y;
				const bool v_vert = v.x == p.x;
				const bool v_horiz = v.y == p.y;
				if ((u_vert && v_horiz) || (u_horiz && v_vert))
				{
					corner_index = i;
					break;
				}
			}
			if (corner_index >= 0)
			{
				const Vector2F corner = triangle.points[corner_index];
				const Vector2F a = triangle.points[(corner_index + 1) % 3];
				const Vector2F b = triangle.points[(corner_index + 2) % 3];
				const bool a_horiz = std::abs(a.y - corner.y) <= std::abs(a.x - corner.x);
				const Vector2F horiz = a_horiz ? a : b;
				const Vector2F vert = a_horiz ? b : a;
				context.ramps.push_back(RampTriangle{
					corner.x, corner.y, horiz.x, vert.y, triangle.bounding_box() });
			}
		}
		else if (type == object_type::fixed_slab_paintable)
		{
			const FixedSlabGeometry geometry(decode_slab(object));
			PaintPolygon polygon;
			for (std::size_t corner = 0; corner < polygon.size(); ++corner)
			{
				const Vector2F point = geometry.shape().points()[corner];
				polygon[corner] = { point.x, point.y };
			}
			const FixedSlabSpec& spec = geometry.spec();
			const float dy = spec.rise == FixedSlabRise::right ? -slab_rise : slab_rise;
			const Vector2F inward = geometry.inward_normal();
			context.slabs.push_back(canonical_slab_paint_polygon(polygon,
				{ spec.top_left.x, spec.top_left.y }, { spec.top_left.x + slab_span, spec.top_left.y + dy },
				{ inward.x, inward.y }));
		}
	}
	context.mirror_x = (left + right) / 2.0f;
	return context;
}

std::unique_ptr<FixedSlabPaintable>
	LevelObjectBuilder::build_fixed_slab(const JsonValue& json,
		const TeamColour& team_colours, const StageContext& context) const
{
	const std::string type = json.string(key::type);
	std::ignore = collision_type_of(json, type);
	const FixedSlabSpec spec = decode_slab(json);
	const JsonValue face = json.object(key::paintable_faces);
	const PaintableFaces faces{ face.boolean(level_format::face::left), face.boolean(level_format::face::top),
		face.boolean(level_format::face::right), face.boolean(level_format::face::bottom) };
	return std::make_unique<FixedSlabPaintable>(spec, this->render_resources_,
		this->paint_, team_colours, faces, context.flat);
}

namespace
{
	void check_fixed_slab_overlaps(const JsonValue& json,
		const std::vector<std::unique_ptr<CollisionObject>>& collision_objects)
	{
		// This bounded shape supports clipping against existing flat terrain.
		// Intersecting slabs need a separate shared-boundary/credit contract.
		const auto is_slab = [](const CollisionObject& object)
		{
			const Structure* structure = Collider::of(object).structure();
			return structure != nullptr && structure->slab_geometry() != nullptr;
		};
		for (size_t index = 0; index < collision_objects.size(); ++index)
		{
			const CollisionObject& slab = *collision_objects[index];
			if (!is_slab(slab)) { continue; }
			for (size_t previous = 0; previous < index; ++previous)
			{
				const CollisionObject& other = *collision_objects[previous];
				if (is_slab(other) && narrow_phase(*slab.shape(), *other.shape()))
				{ throw std::runtime_error(json.at(index).where() + ": intersecting fixed slabs are unsupported"); }
			}
		}
	}
}

std::vector<std::unique_ptr<CollisionObject>>
	LevelObjectBuilder::build_collision_objects(const JsonValue& json,
		const TeamColour& team_colours, std::uint64_t hand) const
{
	StageContext context = stage_context(json);
	context.hand = hand;
	std::vector<std::unique_ptr<CollisionObject>> collision_objects;
	collision_objects.reserve(json.size());
	for (size_t index = 0; index < json.size(); ++index)
	{
		collision_objects.push_back(
			build_collision_object(json.at(index), team_colours, context));
	}
	check_fixed_slab_overlaps(json, collision_objects);
	return collision_objects;
}

std::vector<std::unique_ptr<GameObject>>
	LevelObjectBuilder::build_shadows(const JsonValue& json) const
{
	const StageContext context = stage_context(json);
	std::vector<std::unique_ptr<GameObject>> shadows;
	for (size_t index = 0; index < json.size(); ++index)
	{
		const JsonValue object = json.at(index);
		const std::string type = object.string(key::type);
		if (object.has(key::motion)) { continue; }
		if (type == object_type::fixed_slab_paintable)
		{
			std::ignore = checked_record_gate(object);
			const auto slab = this->build_fixed_slab(object, TeamColour{}, context);
			shadows.push_back(std::make_unique<FixedSlabShadow>(slab->geometry(), slab->exposed_bottom(), this->render_resources_));
			continue;
		}
		if (!object.has(key::material) || (type != object_type::structure && type != object_type::structure_paintable))
		{
			continue;
		}
		const RectangleF rectangle = decode_rectangle(object);
		if (!(rectangle.width > rectangle.height && rectangle.height < shadow_caster_limit))
		{
			continue;
		}
		std::vector<PaintFaceRectangle> obstacles;
		for (const RectangleF& other : context.solid)
		{
			obstacles.push_back({ other.left(), other.top(), other.right(), other.bottom() });
		}
		const auto exposed = exposed_paint_intervals(rectangle.left(),
			rectangle.right(), rectangle.bottom(), true, false, obstacles);
		auto intervals = context.slabs.empty() ? exposed : clip_paint_polygons(exposed,
			{ 0.0, rectangle.bottom() }, { 1.0, 0.0 }, context.slabs);
		if (!context.ramps.empty())
		{
			intervals = clip_ramps(intervals, rectangle.bottom(), true, false, context.ramps);
		}
		for (const auto& [low, high] : intervals)
		{
			shadows.push_back(std::make_unique<AirbrushShadow>(
				low, high, rectangle.bottom(), this->render_resources_));
		}
	}
	return shadows;
}

std::vector<std::unique_ptr<GameObject>>
	LevelObjectBuilder::build_moving_shadows(const JsonValue& json,
		const std::vector<std::unique_ptr<CollisionObject>>& objects) const
{
	if (json.size() != objects.size())
	{
		throw std::invalid_argument("Moving shadows require the same constructed collision objects.");
	}
	std::vector<std::unique_ptr<GameObject>> shadows;
	for (size_t index = 0; index < objects.size(); ++index)
	{
		const Structure* structure = Collider::of(*objects[index]).structure();
		const TranslatingStructurePaintable* mover = structure != nullptr ? structure->mover() : nullptr;
		if (mover == nullptr || !json.at(index).has(key::material)) { continue; }
		const RectangleF anchor = mover->motion_state().spec.anchor;
		if (anchor.width > anchor.height && anchor.height < shadow_caster_limit)
		{
			try { shadows.push_back(std::make_unique<TranslatedAirbrushShadow>(*mover, this->render_resources_)); }
			catch (const std::exception& error)
			{
				throw std::runtime_error(json.at(index).where() + ": motion shadow: " + error.what());
			}
		}
	}
	return shadows;
}

std::vector<std::unique_ptr<GameObject>>
	LevelObjectBuilder::build_non_collision_objects(const JsonValue& json) const
{
	std::vector<std::unique_ptr<GameObject>> non_collision_objects;
	non_collision_objects.reserve(json.size());
	for (size_t index = 0; index < json.size(); ++index)
	{
		non_collision_objects.push_back(
			build_non_collision_object(json.at(index)));
	}
	return non_collision_objects;
}

std::vector<std::unique_ptr<GameObject>>
	LevelObjectBuilder::build_scenery(const LevelLoadedInfo& level) const
{
	const JsonValue non_collision_json = level.non_collision_objects_json();
	std::vector<std::unique_ptr<GameObject>> scenery =
		this->build_non_collision_objects(non_collision_json);
	if (level.backdrop() == level_format::ArenaBackdrop::crossfeed_canvas)
	{
		std::optional<size_t> paper_sky_index;
		CrossfeedGagAnchors anchors;
		for (size_t index = 0; index < non_collision_json.size(); ++index)
		{
			const JsonValue entry = non_collision_json.at(index);
			if (!entry.has(key::name)) { continue; }
			std::string name;
			try { name = entry.string(key::name); }
			catch (const std::runtime_error&) { continue; }
			if (!paper_sky_index && name == "paper_sky")
			{
				paper_sky_index = index;
			}
			else if (name == "cloud_a")
			{
				anchors.cloud_a = decode_rectangle(entry);
			}
			else if (name == "sun")
			{
				anchors.sun = decode_rectangle(entry);
			}
			else if (name == "cf_palette")
			{
				anchors.palette = decode_rectangle(entry);
			}
		}
		const size_t insert_at = paper_sky_index ? (*paper_sky_index + 1) : 0;
		const RectangleF camera_bounds = level.camera_bounds_rectangle();
		scenery.insert(scenery.begin() + static_cast<std::ptrdiff_t>(insert_at),
			std::make_unique<ArenaCanvasLayer>(camera_bounds, this->render_resources_));
		if (this->arena_gags_ != nullptr)
		{
			if (this->arena_caption_font_.empty())
			{
				throw std::invalid_argument("Crossfeed backdrop requires arena_caption_font");
			}
			scenery.push_back(std::make_unique<CrossfeedGagsLayer>(
				camera_bounds, this->arena_gags_, this->arena_caption_font_,
				this->render_resources_, anchors));
		}
	}
	return scenery;
}

void LevelObjectBuilder::validate_objects(const LevelLoadedInfo& level) const
{
	this->validate_objects(level.collision_objects_json(), level.non_collision_objects_json());
	if (level.backdrop() != level_format::ArenaBackdrop::none)
	{
		std::ignore = this->build_scenery(level);
	}
}

void LevelObjectBuilder::validate_objects(const JsonValue& collision_objects,
	const JsonValue& non_collision_objects) const
{
	const TeamColour colours;
	const StageContext context = stage_context(collision_objects);
	// The authored length of every paintable face so far: paint is built as
	// tiles along them, so the format caps the total before a record builds.
	// Retain built owners so moving/slab admission and overlap checks avoid
	// a redundant second build_collision_objects pass.
	bool moving = false;
	std::vector<std::unique_ptr<CollisionObject>> retained;
	retained.reserve(collision_objects.size());
	double paint_length = 0.0;
	for (size_t index = 0; index < collision_objects.size(); ++index)
	{
		const JsonValue object = collision_objects.at(index);
		try
		{
			moving |= object.has(key::motion) ||
				object.string(key::type) == object_type::fixed_slab_paintable;
			paint_length += authored_paint_length(object);
			level_format::limit::check_paint_length(paint_length);
			retained.push_back(build_collision_object(object, colours, context));
		}
		catch (const std::exception& error)
		{
			throw std::runtime_error(object.where() + ": " + error.what());
		}
	}
	for (size_t index = 0; index < non_collision_objects.size(); ++index)
	{
		const JsonValue object = non_collision_objects.at(index);
		try
		{
			build_non_collision_object(object);
		}
		catch (const std::exception& error)
		{
			throw std::runtime_error(object.where() + ": " + error.what());
		}
	}
	build_shadows(collision_objects);
	if (moving)
	{
		check_fixed_slab_overlaps(collision_objects, retained);
		build_moving_shadows(collision_objects, retained);
	}
}

std::vector<std::unique_ptr<GameObject>>
	LevelObjectBuilder::build_viewport_dividers(
		const ViewportManager* viewport_manager) const
{
	std::vector<std::unique_ptr<GameObject>> viewport_dividers;

	const std::vector<RectangleF> viewport_rectangles =
		viewport_manager->viewport_dividers();
	for (size_t index = 0; index < viewport_rectangles.size(); ++index)
	{
		viewport_dividers.push_back(std::make_unique<ViewportDivider>(
			viewport_manager, index, this->render_resources_));
	}

	return viewport_dividers;
}
