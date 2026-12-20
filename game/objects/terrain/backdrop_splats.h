#pragma once

#include "engine/math/rectanglef.h"
#include "engine/math/vector2f.h"
#include "engine/render/colour.h"
#include "engine/core/game_object.h"
#include "game/objects/terrain/crude_drawing.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace labrador
{
	class DrawList;
	class RenderResources;
}

// Permanent non-scoring team-coloured MS-Paint splatter decals stamped onto
// the arena backdrop behind structures and players on eliminations and heavy
// Bucket/Grenade impacts. Purely cosmetic, bounded by a fixed ring buffer so
// frame cost stays constant; a fresh instance is created per Level.
class BackdropSplats final : public labrador::GameObject, private CrudeDrawing
{
public:
	static constexpr std::size_t max_splats = 120;

	BackdropSplats(const labrador::RectangleF& world_bounds,
		labrador::RenderResources* render_resources);

	void stamp(const labrador::Vector2F& world_pos, const labrador::Colour& team_colour,
		float radius, std::uint32_t seed);

	void update(float dt) override;
	void draw(labrador::DrawList& draw_list) const override;
	labrador::RectangleF bounds() const override;
	labrador::RectangleF cull_bounds(float units_per_pixel) const override;

private:
	struct Quad
	{
		labrador::RectangleF rect = labrador::RectangleF::zero;
		labrador::Colour colour = labrador::Colour::white;
	};

	struct Splat
	{
		std::vector<Quad> quads;
		labrador::RectangleF bounds = labrador::RectangleF::zero;
	};

	void recompute_active_bounds() noexcept;

	labrador::RectangleF world_bounds_ = labrador::RectangleF::zero;
	labrador::RectangleF active_bounds_ = labrador::RectangleF::zero;
	std::array<Splat, max_splats> splats_{};
	std::size_t head_ = 0;
	std::size_t count_ = 0;
};
