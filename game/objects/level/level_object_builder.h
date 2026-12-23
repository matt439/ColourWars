#pragma once

#include "game/config/play_settings.h"

#include "engine/assets/json.h"
#include "engine/collision/collision_object.h"
#include <cstdint>
#include <memory>
#include <string>
#include "game/objects/terrain/structure_paintable.h"
#include "engine/render/visual.h"
#include "engine/render/viewport_manager.h"

struct ArenaGagsText;
struct GatePermissionPresentation;
struct FerryDirectionPresentation;
class FixedSlabPaintable;
class LevelLoadedInfo;

class LevelObjectBuilder
{
public:
	// Borrowed paint tuning must outlive the built objects. It sets tile granularity.
	LevelObjectBuilder(labrador::RenderResources* render_resources,
		const PlaySettings* preferences,
		const PaintTuning* paint,
		const GatePermissionPresentation* gate_cue = nullptr,
		const FerryDirectionPresentation* ferry_cue = nullptr,
		const ArenaGagsText* arena_gags = nullptr,
		std::string arena_caption_font = {});

	// `hand` is the match's person (MatchRandom::hand): which of the drawing's
	// slips they made. 0, the house hand, is what previews and validation draw.
	std::vector<std::unique_ptr<labrador::CollisionObject>>
		build_collision_objects(const labrador::JsonValue& json,
			const TeamColour& team_colours, std::uint64_t hand = 0) const;

	std::vector<std::unique_ptr<labrador::GameObject>>
		build_non_collision_objects(const labrador::JsonValue& json) const;

	// Build non-collision scenery plus any authored arena backdrop layers
	// (shared by LevelBuilder, StagePreview and startup validation).
	std::vector<std::unique_ptr<labrador::GameObject>>
		build_scenery(const LevelLoadedInfo& level) const;

	// The airbrush speckle under every exposed underside of a flat structure
	// that wears a material. Scene draws plain objects before collision
	// objects, so these land under all terrain and paint.
	std::vector<std::unique_ptr<labrador::GameObject>>
		build_shadows(const labrador::JsonValue& collision_objects) const;

	// Borrow only the real collision owners that will enter the Scene. Their
	// pointees outlive these shadows; moving anchors never cast a static shadow.
	std::vector<std::unique_ptr<labrador::GameObject>>
		build_moving_shadows(const labrador::JsonValue& collision_objects,
			const std::vector<std::unique_ptr<labrador::CollisionObject>>& objects) const;

	std::vector<std::unique_ptr<labrador::GameObject>>
		build_viewport_dividers(const labrador::ViewportManager* viewport_manager) const;

	// Run the actual construction path before a stage becomes playable. Each
	// temporary object is discarded immediately; no scene or sounds are run.
	void validate_objects(const labrador::JsonValue& collision_objects,
		const labrador::JsonValue& non_collision_objects) const;
	void validate_objects(const LevelLoadedInfo& level) const;

	struct RampTriangle
	{
		float corner_x = 0.0f;
		float corner_y = 0.0f;
		float horiz_x = 0.0f;
		float vert_y = 0.0f;
		labrador::RectangleF box = labrador::RectangleF::zero;
	};

private:
	const PaintTuning* paint_ = nullptr;
	const GatePermissionPresentation* gate_cue_ = nullptr;
	const FerryDirectionPresentation* ferry_cue_ = nullptr;
	const ArenaGagsText* arena_gags_ = nullptr;
	std::string arena_caption_font_;
	labrador::RenderResources* render_resources_ = nullptr;
	const PlaySettings* preferences_ = nullptr;

	// What every object in a stage needs from the others: the flat rectangles
	// that bury paint, the flat rectangles and exact ramp triangles that bury
	// outlines/shadows (a ramp's legs bury adjacent faces without clipping
	// across its empty air half), the diagonal slabs, the stage's mirror line,
	// and whose hand drew it.
	struct StageContext
	{
		std::vector<labrador::RectangleF> flat;
		std::vector<labrador::RectangleF> solid;
		std::vector<RampTriangle> ramps;
		std::vector<PaintPolygon> slabs;
		float mirror_x = 0.0f;
		std::uint64_t hand = 0;
	};
	static StageContext stage_context(const labrador::JsonValue& collision_objects);

	std::unique_ptr<labrador::CollisionObject>
		build_collision_object(const labrador::JsonValue& json,
			const TeamColour& team_colours,
			const StageContext& context) const;
	// A FixedSlabPaintable record, built by its own type for its shadow too.
	std::unique_ptr<FixedSlabPaintable>
		build_fixed_slab(const labrador::JsonValue& json,
			const TeamColour& team_colours,
			const StageContext& context) const;

	std::unique_ptr<labrador::GameObject>
		build_non_collision_object(const labrador::JsonValue& json) const;
};
