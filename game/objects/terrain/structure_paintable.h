#pragma once

#include "game/config/play_settings.h"

#include "game/objects/paintable_object.h"
#include "game/objects/terrain/structure.h"
#include "game/objects/terrain/paint_tile.h"
#include "game/objects/team_colour.h"
#include "engine/render/colour.h"
#include "game/config/tuning.h"
#include "game/contracts/paint_polygon_geometry.h"
#include <functional>
#include <span>
#include <optional>
#include <vector>


// Faces on which the structure generates paint tiles.
struct PaintableFaces
{
	bool left = false;
	bool top = false;
	bool right = false;
	bool bottom = false;
};

// Read-only geometry for the short cosmetic phrase, including its waiting phase.
// The two drawn rectangles are clipped to owned_band, never scoring geometry.
struct PaintRunoffVisual
{
	PlayerTeam team = PlayerTeam::none;
	float age = 0.0f;
	float source_y = 0.0f;
	float head_y = 0.0f;
	labrador::RectangleF owned_band = labrador::RectangleF::zero;
	labrador::RectangleF trail = labrador::RectangleF::zero;
	labrador::RectangleF bead = labrador::RectangleF::zero;
};

class Projectile;

class StructurePaintable : public Structure, public PaintableObject
{
public:
	StructurePaintable() = delete;
	// Clip authored faces against flat terrain while constructing the tiles.
	// The obstacle span is consumed immediately and is not retained.
	StructurePaintable(const std::string& sheet_name,
		const std::string& frame_name,
		const labrador::RectangleF& sprite_rectangle,
		std::unique_ptr<labrador::Shape> collision_shape,
		labrador::RenderResources* render_resources,
		const PlaySettings* preferences,
		const PaintTuning* paint,
		CollisionObjectType collision_type,
		const TeamColour& team_colours,
		const PaintableFaces& faces,
		std::span<const labrador::RectangleF> paint_obstacles = {},
		const labrador::Colour& color = labrador::Colour::white,
		float rotation = 0.0f,
		const labrador::Vector2F& origin = labrador::Vector2F::zero,
		labrador::SpriteFlip flip = labrador::SpriteFlip::none,
		float layer_depth = 0.0f,
		std::unique_ptr<const TerrainMaterial> material = nullptr,
		std::span<const PaintPolygon> paint_polygons = {});
	// Its tiles borrow splash_clips_, so it stays where it was built.
	StructurePaintable(const StructurePaintable&) = delete;
	StructurePaintable& operator=(const StructurePaintable&) = delete;

	void update(float dt) override;
	void draw(labrador::DrawList& draw_list) const override;
	void draw_miniature(labrador::DrawList& draw_list) const override;
	// Surface splashes affect rendering extent, never layout/contact geometry.
	labrador::RectangleF cull_bounds(float units_per_pixel) const override;
	// Players are ignored; only projectiles paint the surface.
	void on_projectile_contact(Projectile& other,
		const labrador::Vector2F& normal, float penetration) override;

	PaintableObject* paintable() override { return this; }
	const PaintableObject* paintable() const override { return this; }
	PaintTotal paint_total() const override;
	// Ordinary projectile contacts report each painted tile in scoring-tile order.
	using PaintContactObserver = std::function<void(PaintSurfaceFace, PlayerTeam before,
		PlayerTeam after, int owner, float scored_area)>;
	void set_paint_contact_observer(PaintContactObserver observer);
	void fill_paint_face(PaintSurfaceFace face, PlayerTeam team, int owner);
	void append_paint_surfaces(std::vector<PaintSurfaceSample>& samples,
		std::size_t source_index = 0) const override;
	// Ownership directly under a confirmed top-support contact. Tile intervals
	// are half open, so a seam has one answer; side/bottom paint never counts.
	PlayerTeam top_paint_team(float x) const override;
	std::optional<labrador::Colour> top_paint_colour(float x) const override;
	bool holds_flat_top_paint() const override { return true; }
	virtual std::vector<PaintRunoffVisual> runoff_visuals() const;

protected:
	// The palette the tiles were built with, for a subclass's own cues.
	const TeamColour& team_colours() const { return this->team_colours_; }
	// Compare published translated tile edges directly: float translation is
	// not generally invertible at binade boundaries.
	PlayerTeam top_paint_team_translated(float world_x, float offset_x) const;
	void paint_from_projectile(Projectile& projectile,
		const labrador::RectangleF& splash);

private:
	void paint_from_projectile(Projectile& projectile,
		const labrador::RectangleF& splash, PlayerTeam team);
	void draw_paint(labrador::DrawList& draw_list) const;
	void draw_paint_overhang(labrador::DrawList& draw_list) const;
	std::vector<PaintTile> paint_tiles_ = std::vector<PaintTile>();
	PaintCredit credit_;
	PaintContactObserver paint_contact_observer_;
	TeamColour team_colours_ = TeamColour();
	PaintableFaces faces_ = PaintableFaces();
	// Borrowed, and outlives the level: main() owns it.
	const PaintTuning* paint_ = nullptr;
	const PlaySettings* preferences_ = nullptr;
	// Resolved once from paint_ and lent to every tile.
	PaintSplashClips splash_clips_;
	labrador::RenderResources::SpriteSheetHandle runoff_sheet_;
	labrador::SpriteSheet::frame_handle runoff_frame_;

	struct Runoff
	{
		PlayerTeam team = PlayerTeam::none;
		int source_tile = 0;
		float source_y = 0.0f;
		float age = 0.0f;
		float limit_y = 0.0f;
	};

	// One contiguous strip of equal-size tiles. origin is the leading edge of
	// tile begin; pitch is tile length along the strip. along_x selects x for
	// top/bottom faces or y for left/right faces.
	struct PaintStrip
	{
		int begin = 0;
		int count = 0;
		float origin = 0.0f;
		float pitch = 1.0f;
		float end = 0.0f;
		bool along_x = true;
		bool top = false;
		bool leading = true;
		Runoff runoff;
		PaintSurfaceFace face() const
		{
			return this->along_x ? (this->leading ? PaintSurfaceFace::top : PaintSurfaceFace::bottom)
				: (this->leading ? PaintSurfaceFace::left : PaintSurfaceFace::right);
		}
	};

	// A covered face can split into several exposed strips.
	std::vector<PaintStrip> paint_strips_ = std::vector<PaintStrip>();
	std::optional<PaintRunoffVisual> runoff_visual(const PaintStrip& strip) const;
	void draw_runoff(labrador::DrawList& draw_list, const PaintStrip& strip) const;

	// Build tiles and record the strips used by on_contact for candidate lookup.
	std::vector<PaintTile> generate_paint_tiles(
		std::span<const labrador::RectangleF> paint_obstacles,
		std::span<const PaintPolygon> paint_polygons);

	bool active_splashes_ = false;
	mutable labrador::RectangleF cached_cull_bounds_ = labrador::RectangleF::zero;
	mutable bool cull_bounds_dirty_ = true;
};
