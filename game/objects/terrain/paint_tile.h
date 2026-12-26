#pragma once

#include "game/objects/player_team.h"
#include "engine/render/texture_object.h"
#include "game/objects/team_colour.h"
#include "engine/core/game_object.h"
#include "game/carried/animation_object.h"
#include "engine/render/colour.h"
#include "engine/render/render_resources.h"
#include "game/config/tuning.h"

#include <array>
#include <optional>

class FixedSlabGeometry;

// PaintTuning's splash clips, resolved once against a RenderResources: the
// clip a tile is built with, and the one each ProjectileType restarts it on.
// Tuning is read before any sheet exists, so these live beside it, not in it.
struct PaintSplashClips
{
	labrador::RenderResources::SheetStrip initial;
	std::array<labrador::RenderResources::SheetStrip,
		static_cast<size_t>(ProjectileType::count)> by_type;

	static PaintSplashClips resolve(const PaintTuning& paint,
		const labrador::RenderResources& render_resources);
};

class PaintTileSplash final : public colourwars::AnimationObject, public labrador::GameObject
{
public:
	PaintTileSplash() = delete;
	PaintTileSplash(
		const labrador::RectangleF& rectangle,
		labrador::RenderResources::SheetStrip clip,
		labrador::RenderResources* render_resources,
		const labrador::Colour& color = labrador::Colour::white,
		float rotation = 0.0f,
		const labrador::Vector2F& origin = labrador::Vector2F::zero,
		labrador::SpriteFlip flip = labrador::SpriteFlip::none,
		float layer_depth = 0.0f);

	void set_rectangle_center(const labrador::Vector2F& center);
	void reset_and_play();
	void reset_and_play(labrador::RenderResources::SheetStrip clip);
	void finish();
	bool active() const;
	void set_colour(const labrador::Colour& colour) override;

	void update(float dt) override;
	void draw(labrador::DrawList& draw_list) const override;

	// Draws with the given tint without storing it. See TextureObject::draw_with.
	void draw_with_colour(labrador::DrawList& draw_list,
		const labrador::Colour& colour) const;
	// Rigid local-frame submission; never changes this shared animation object.
	void draw_with_colour_rigid(labrador::DrawList& draw_list,
		const labrador::Colour& colour, const FixedSlabGeometry& geometry) const;

	labrador::RectangleF bounds() const override;
private:
	labrador::RectangleF rectangle_ = labrador::RectangleF::zero;
	float age_ = 0.0f;
	float frame_time_ = 0.0f;
	int frame_count_ = 0;
	bool active_ = false;
	labrador::RenderResources::SheetStrip rigid_clip_;
	// Reads frame_time_, frame_count_ and the origin from the current clip.
	void read_clip(labrador::RenderResources::SheetStrip clip);
};


// Owned by StructurePaintable, which tests nearby tiles on projectile contact.
// Tiles are not registered separately with Scene.
class PaintTile final : public labrador::TextureObject, public labrador::GameObject
{
public:
	PaintTile() = delete;
	// Borrowed tuning and clips must outlive the tile; they supply the splash
	// size and the splash animations, resolved against render_resources.
	PaintTile(const labrador::RectangleF& rectangle,
		const PaintTuning* paint,
		const PaintSplashClips* splash_clips,
		labrador::RenderResources* render_resources,
		const TeamColour& team_colours,
		const labrador::Colour& color = labrador::Colour::white,
		float rotation = 0.0f,
		const labrador::Vector2F& origin = labrador::Vector2F::zero,
		labrador::SpriteFlip flip = labrador::SpriteFlip::none,
		float layer_depth = 0.0f,
		bool along_x = true, bool leading = true);
	void draw(labrador::DrawList& draw_list) const override;
	// StructurePaintable draws splashes after its surface and overhang passes,
	// while FixedSlabPaintable draws rigid splashes before its merged opaque
	// surface pass (and standalone PaintTile::draw draws splash then surface).
	void draw_splash(labrador::DrawList& draw_list) const;
	void draw_surface(labrador::DrawList& draw_list,
		const std::optional<labrador::RectangleF>& clip = std::nullopt) const;
	void draw_splash_rigid(labrador::DrawList& draw_list,
		const FixedSlabGeometry& geometry) const;
	// A rigid structure may join same-team tiles into one opaque visual base.
	// Wet highlights stay per tile; scoring rectangles and credit never join.
	void draw_surface_base_rigid(labrador::DrawList& draw_list,
		const FixedSlabGeometry& geometry, const labrador::RectangleF& local_band) const;
	void draw_surface_wet_rigid(labrador::DrawList& draw_list,
		const FixedSlabGeometry& geometry) const;
	void update(float dt) override;
	float area() const;
	PlayerTeam team() const;

	// Claims the tile for a team and plays the splash. Credit belongs to the
	// player who captured it from neutral/enemy paint; friendly repaint keeps
	// that owner. The caller has established that the projectile reached it.
	void paint(PlayerTeam team, int player_num,
		ProjectileType type = ProjectileType::spray);
	// A fill uses the structure's sweep instead of a per-tile impact.
	void fill(PlayerTeam team, int player_num);
	int player_num() const;

	labrador::RectangleF bounds() const override;
	// Contact/score bounds remain exact; this includes temporary splash overhang
	// for the owning structure's Scene culling bounds.
	labrador::RectangleF visual_bounds() const;
	bool splash_active() const noexcept { return this->splash_.active(); }
private:
	labrador::RectangleF rectangle_ = labrador::RectangleF::zero;
	PlayerTeam team_ = PlayerTeam::none;
	int player_num_ = -1;
	void claim(PlayerTeam team, int player_num);
	TeamColour team_colours_ = TeamColour();
	const PaintTuning* paint_ = nullptr;
	const PaintSplashClips* splash_clips_ = nullptr;
	float wet_age_ = 0.0f;
	bool along_x_ = true;
	bool leading_ = true;
	PaintTileSplash splash_;
	labrador::RectangleF face_band(float offset, float depth) const;
	// Fresh paint's light band, settling from the face toward the inner edge
	// and fading as it dries; none once dry or when the edge fills the tile.
	struct WetBand
	{
		labrador::RectangleF band;
		labrador::Colour shine;
	};
	std::optional<WetBand> wet_band(const labrador::Colour& tint) const;
	void draw_rectangle_rigid(labrador::DrawList& draw_list,
		const FixedSlabGeometry& geometry, const labrador::RectangleF& local,
		const labrador::Colour& tint) const;
};
