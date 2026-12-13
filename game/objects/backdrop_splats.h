#pragma once

#include "engine/math/rectanglef.h"
#include "engine/math/vector2f.h"
#include "engine/render/colour.h"
#include "engine/core/game_object.h"
#include "game/objects/crude_drawing.h"
#include <array>
#include <cstddef>
#include <cstdint>

namespace labrador
{
	class DrawList;
	class RenderResources;
}

// Permanent non-scoring team-coloured MS-Paint splatter decals stamped onto
// the arena backdrop behind structures and players on eliminations and heavy
// Bucket/Grenade impacts. Purely cosmetic, bounded by a fixed ring buffer so
// frame cost stays constant and cleared whenever a match resets.
class BackdropSplats final : public labrador::GameObject, private CrudeDrawing
{
public:
	static constexpr std::size_t max_splats = 120;

	BackdropSplats(const labrador::RectangleF& world_bounds,
		labrador::RenderResources* render_resources);

	void stamp(const labrador::Vector2F& world_pos, const labrador::Colour& team_colour,
		float radius, std::uint32_t seed);
	void clear() noexcept;
	std::size_t count() const noexcept { return this->count_; }

	void update(float dt) override;
	void draw(labrador::DrawList& draw_list) const override;
	labrador::RectangleF bounds() const override;
	labrador::RectangleF cull_bounds(float units_per_pixel) const override;

private:
	struct Splat
	{
		labrador::Vector2F center = labrador::Vector2F::zero;
		labrador::Colour colour = labrador::Colour::white;
		float radius = 0.0f;
		std::uint32_t seed = 0;
	};

	void draw_splat(labrador::DrawList& draw_list, const Splat& splat) const;

	labrador::RectangleF world_bounds_ = labrador::RectangleF::zero;
	labrador::RectangleF active_bounds_ = labrador::RectangleF::zero;
	std::array<Splat, max_splats> splats_{};
	std::size_t head_ = 0;
	std::size_t count_ = 0;
};
