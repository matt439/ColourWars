#include "game/pch.h"
#include "game/objects/terrain/structure_paintable.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

using namespace labrador;

namespace
{
	RectangleF clipped(const RectangleF& rectangle, const RectangleF& limit)
	{
		const float x = std::max(rectangle.left(), limit.left());
		const float y = std::max(rectangle.top(), limit.top());
		const float right = std::min(rectangle.right(), limit.right());
		const float bottom = std::min(rectangle.bottom(), limit.bottom());
		if (!(right > x && bottom > y)) { return RectangleF::zero; }
		return RectangleF(x, y, right - x, bottom - y);
	}

	// Deterministic world-space integer hash for lumpy Paint.exe coat & drips.
	std::uint32_t mix_u32(int a, int b) noexcept
	{
		std::uint32_t x = static_cast<std::uint32_t>(a) * 0x9E3779B1u ^
			(static_cast<std::uint32_t>(b) * 0x85EBCA77u + 0xC2B2AE3Du);
		x ^= x >> 15;
		x *= 0x2C1B3C6Du;
		x ^= x >> 12;
		x *= 0x297A2D39u;
		x ^= x >> 15;
		return x;
	}

	Colour paint_highlight(const Colour& tint, float amount) noexcept
	{
		return Colour(
			tint.r + (1.0f - tint.r) * amount,
			tint.g + (1.0f - tint.g) * amount,
			tint.b + (1.0f - tint.b) * amount,
			1.0f);
	}

	constexpr float top_bulge_max = 8.5f;
	constexpr float side_bulge_max = 5.5f;
	constexpr float drip_length_min = 16.0f;
	constexpr float drip_length_max = 48.0f;
	constexpr float overhang_pen = 2.0f;

	template <typename FillFn>
	void draw_top_overhang_and_drips(const FillFn& fill,
		const RectangleF& first_bounds, const RectangleF& last_bounds,
		const Colour& team_col, const Colour& shine)
	{
		const float pen = overhang_pen;
		const float run_left = first_bounds.left();
		const float run_right = last_bounds.right();
		const float surface_top = first_bounds.top();
		const float surface_bottom = first_bounds.bottom();
		const int y_key = static_cast<int>(std::floor(surface_top));

		// 1. Lumpy black-keylined top coat bulging 6-8u above the painted top strip.
		constexpr float cell_width = 22.0f;
		const int first_cell = static_cast<int>(std::floor(run_left / cell_width));
		const int last_cell = static_cast<int>(std::floor((run_right - 0.01f) / cell_width));
		const auto cell_bulge = [&](int cell) -> float
		{
			const std::uint32_t h = mix_u32(cell, y_key);
			return 5.8f + static_cast<float>(h % 6u) * 0.54f; // 5.8u .. 8.5u
		};
		// Pass A: stepped black keyline around the entire contiguous run.
		for (int cell = first_cell; cell <= last_cell; ++cell)
		{
			const float lx = std::max(run_left, static_cast<float>(cell) * cell_width);
			const float rx = std::min(run_right, static_cast<float>(cell + 1) * cell_width);
			const float lw = rx - lx;
			if (!(lw > 0.0f)) { continue; }
			const float h = cell_bulge(cell);
			fill(RectangleF(lx, surface_top - h - pen, lw, h + pen), Colour::black);
			fill(RectangleF(lx - pen, surface_top - h, lw + pen * 2.0f, h + 1.0f), Colour::black);
		}
		// Pass B: continuous vivid team-colour fill fusing lumps into the top strip.
		for (int cell = first_cell; cell <= last_cell; ++cell)
		{
			const float lx = std::max(run_left, static_cast<float>(cell) * cell_width);
			const float rx = std::min(run_right, static_cast<float>(cell + 1) * cell_width);
			const float lw = rx - lx;
			if (!(lw > 0.0f)) { continue; }
			const float h = cell_bulge(cell);
			fill(RectangleF(lx, surface_top - h, lw, h + 3.0f), team_col);
			if (h >= 6.8f && lw >= 10.0f)
			{
				fill(RectangleF(lx + 3.0f, surface_top - h + 2.0f, lw - 6.0f, 2.0f), shine);
			}
		}

		// 2. Persistent hanging paint drips (16-48u long) below painted horizontal ledges/floors.
		constexpr float drip_pitch = 30.0f;
		const int first_slot = static_cast<int>(std::floor(run_left / drip_pitch));
		const int last_slot = static_cast<int>(std::floor((run_right - 0.01f) / drip_pitch));
		for (int slot = first_slot; slot <= last_slot; ++slot)
		{
			const std::uint32_t h = mix_u32(slot, y_key ^ 0x51F15E3u);
			if ((h & 0xFu) >= 10u) { continue; }
			const float jitter = static_cast<float>((h >> 4) % 13u) - 6.0f;
			const float cx = (static_cast<float>(slot) + 0.5f) * drip_pitch + jitter;
			const float w = 7.0f + static_cast<float>((h >> 8) % 5u) * 1.4f;
			const float len = drip_length_min + static_cast<float>((h >> 12) % 33u);
			const float bulb_w = w + 2.0f;
			if (cx - bulb_w * 0.5f - pen < run_left + 1.0f ||
				cx + bulb_w * 0.5f + pen > run_right - 1.0f)
			{
				continue;
			}
			const float stem_w = std::max(4.5f, w - 2.0f);
			const float neck_w = std::min(w + 5.0f, (run_right - run_left) - 2.0f);
			const float neck_left = std::clamp(cx - neck_w * 0.5f, run_left, run_right - neck_w);
			const float bulb_h = std::min(len * 0.45f, w + 2.0f);
			const float bulb_top = surface_bottom + len - bulb_h;
			const float stem_h = std::max(0.0f, bulb_top - surface_bottom + 2.0f);

			// Black keyline silhouette (neck + stem + stepped teardrop bulb).
			fill(RectangleF(neck_left - pen, surface_bottom, neck_w + pen * 2.0f, 5.0f + pen), Colour::black);
			fill(RectangleF(cx - stem_w * 0.5f - pen, surface_bottom,
				stem_w + pen * 2.0f, stem_h + pen), Colour::black);
			fill(RectangleF(cx - bulb_w * 0.5f - pen, bulb_top + pen,
				bulb_w + pen * 2.0f, std::max(2.0f, bulb_h - pen)), Colour::black);
			fill(RectangleF(cx - bulb_w * 0.5f, bulb_top,
				bulb_w, bulb_h + pen), Colour::black);

			// Vivid team-colour fill bridging cleanly across the strip's bottom edge.
			fill(RectangleF(neck_left, surface_bottom - 3.0f, neck_w, 8.0f), team_col);
			fill(RectangleF(cx - stem_w * 0.5f, surface_bottom - 2.0f,
				stem_w, stem_h + 4.0f), team_col);
			fill(RectangleF(cx - bulb_w * 0.5f, bulb_top + pen,
				bulb_w, std::max(2.0f, bulb_h - pen)), team_col);
			fill(RectangleF(cx - bulb_w * 0.5f + pen, bulb_top,
				std::max(2.0f, bulb_w - pen * 2.0f), bulb_h), team_col);

			// Crisp enamel shine glint on the droplet bulb.
			fill(RectangleF(cx - bulb_w * 0.5f + 2.0f, bulb_top + 2.0f,
				2.0f, std::max(2.0f, bulb_h * 0.45f)), shine);
		}
	}

	template <typename FillFn>
	void draw_bottom_overhang(const FillFn& fill,
		const RectangleF& first_bounds, const RectangleF& last_bounds,
		int strip_seed, const Colour& team_col)
	{
		// Chunky underside overhang along painted ceilings.
		const float pen = overhang_pen;
		const float run_left = first_bounds.left();
		const float run_right = last_bounds.right();
		const float surface_bottom = first_bounds.bottom();
		constexpr float cell_width = 24.0f;
		const int first_cell = static_cast<int>(std::floor(run_left / cell_width));
		const int last_cell = static_cast<int>(std::floor((run_right - 0.01f) / cell_width));
		for (int cell = first_cell; cell <= last_cell; ++cell)
		{
			const float lx = std::max(run_left, static_cast<float>(cell) * cell_width);
			const float rx = std::min(run_right, static_cast<float>(cell + 1) * cell_width);
			const float lw = rx - lx;
			if (!(lw > 0.0f)) { continue; }
			const float h = 3.5f + static_cast<float>(mix_u32(cell, strip_seed) % 5u) * 0.5f;
			fill(RectangleF(lx, surface_bottom, lw, h + pen), Colour::black);
			fill(RectangleF(lx - pen, surface_bottom - 1.0f, lw + pen * 2.0f, h + 1.0f), Colour::black);
		}
		for (int cell = first_cell; cell <= last_cell; ++cell)
		{
			const float lx = std::max(run_left, static_cast<float>(cell) * cell_width);
			const float rx = std::min(run_right, static_cast<float>(cell + 1) * cell_width);
			const float lw = rx - lx;
			if (!(lw > 0.0f)) { continue; }
			const float h = 3.5f + static_cast<float>(mix_u32(cell, strip_seed) % 5u) * 0.5f;
			fill(RectangleF(lx, surface_bottom - 2.0f, lw, h + 2.0f), team_col);
		}
	}

	template <typename FillFn>
	void draw_side_overhang(const FillFn& fill,
		const RectangleF& first_bounds, const RectangleF& last_bounds,
		bool leading, int strip_seed, const Colour& team_col)
	{
		// Chunky vertical coat bulge outward on painted walls for Reveal legibility.
		const float pen = overhang_pen;
		const float run_top = first_bounds.top();
		const float run_bottom = last_bounds.bottom();
		const float edge_x = leading ? first_bounds.left() : first_bounds.right();
		constexpr float cell_height = 24.0f;
		const int first_cell = static_cast<int>(std::floor(run_top / cell_height));
		const int last_cell = static_cast<int>(std::floor((run_bottom - 0.01f) / cell_height));
		for (int cell = first_cell; cell <= last_cell; ++cell)
		{
			const float ty = std::max(run_top, static_cast<float>(cell) * cell_height);
			const float by = std::min(run_bottom, static_cast<float>(cell + 1) * cell_height);
			const float lh = by - ty;
			if (!(lh > 0.0f)) { continue; }
			const float w = 3.5f + static_cast<float>(mix_u32(cell, strip_seed) % 5u) * 0.5f;
			const float kx = leading ? edge_x - w - pen : edge_x;
			const float sx = leading ? edge_x - w : edge_x - 1.0f;
			fill(RectangleF(kx, ty, w + pen, lh), Colour::black);
			fill(RectangleF(sx, ty - pen, w + 1.0f, lh + pen * 2.0f), Colour::black);
		}
		for (int cell = first_cell; cell <= last_cell; ++cell)
		{
			const float ty = std::max(run_top, static_cast<float>(cell) * cell_height);
			const float by = std::min(run_bottom, static_cast<float>(cell + 1) * cell_height);
			const float lh = by - ty;
			if (!(lh > 0.0f)) { continue; }
			const float w = 3.5f + static_cast<float>(mix_u32(cell, strip_seed) % 5u) * 0.5f;
			const float fx = leading ? edge_x - w : edge_x - 2.0f;
			fill(RectangleF(fx, ty, w + 2.0f, lh), team_col);
		}
	}
}

void StructurePaintable::draw(DrawList& draw_list) const
{
	Structure::draw(draw_list);
	this->draw_paint(draw_list);
}

void StructurePaintable::draw_miniature(DrawList& draw_list) const
{
	Structure::draw_miniature(draw_list);
	this->draw_paint(draw_list);
}

void StructurePaintable::draw_paint(DrawList& draw_list) const
{
	// Use the actual exposed scoring strips: material and collision tags cannot
	// tell whether a one-way support or an individual face accepts paint.
	// Prime every strip first, so neutral sides never overwrite owned corners.
	for (const PaintStrip& strip : this->paint_strips_)
	{
		const RectangleF first = this->paint_tiles_[static_cast<size_t>(strip.begin)].bounds();
		const RectangleF last = this->paint_tiles_[static_cast<size_t>(strip.begin + strip.count - 1)].bounds();
		const RectangleF band = clipped(RectangleF::union_of(first, last), this->rectangle());
		const float depth = strip.along_x ? band.height : band.width;
		const float edge = std::min(this->paint_->edge_width, depth / 2.0f);
		this->render_resources()->sprite_sheet(this->runoff_sheet_)->draw(
			draw_list, this->runoff_frame_, band, Colour::white);
		const RectangleF inner = strip.along_x
			? RectangleF(band.x, strip.leading ? band.bottom() - edge : band.top(), band.width, edge)
			: RectangleF(strip.leading ? band.right() - edge : band.left(), band.y, edge, band.height);
		this->render_resources()->sprite_sheet(this->runoff_sheet_)->draw(
			draw_list, this->runoff_frame_, inner, Colour::black);
	}
	for (const auto& paint_tile : this->paint_tiles_)
	{
		paint_tile.draw_surface(draw_list, this->rectangle());
	}
	this->draw_paint_overhang(draw_list);
	if (this->active_splashes_)
	{
		for (const auto& paint_tile : this->paint_tiles_)
		{
			paint_tile.draw_splash(draw_list);
		}
	}
	if (this->preferences_ == nullptr || !this->preferences_->reduce_effects)
	{
		for (const PaintStrip& strip : this->paint_strips_)
		{
			this->draw_runoff(draw_list, strip);
		}
	}
}

void StructurePaintable::draw_paint_overhang(DrawList& draw_list) const
{
	// Purely cosmetic MS-Paint coat: lumpy black-keylined bulge along painted
	// strips and deterministic hanging paint drips below painted horizontal
	// floors and ledges. Never alters collision or scoring geometry.
	const SpriteSheet* sheet = this->render_resources()->sprite_sheet(this->runoff_sheet_);
	const auto fill = [&](const RectangleF& rect, const Colour& colour)
	{
		if (!(rect.width > 0.0f && rect.height > 0.0f)) { return; }
		sheet->draw(draw_list, this->runoff_frame_, rect, colour);
	};

	for (const PaintStrip& strip : this->paint_strips_)
	{
		const int strip_seed = static_cast<int>(std::floor(strip.origin)) ^
			(strip.along_x ? 0x1357 : 0x2468) ^ (strip.leading ? 0x55AA : 0xAA55);
		int index = 0;
		while (index < strip.count)
		{
			const PlayerTeam team = this->paint_tiles_[
				static_cast<size_t>(strip.begin + index)].team();
			if (team == PlayerTeam::none)
			{
				++index;
				continue;
			}
			const int run_start = index;
			while (index < strip.count &&
				this->paint_tiles_[static_cast<size_t>(strip.begin + index)].team() == team)
			{
				++index;
			}
			const RectangleF first_bounds = clipped(this->paint_tiles_[
				static_cast<size_t>(strip.begin + run_start)].bounds(), this->rectangle());
			const RectangleF last_bounds = clipped(this->paint_tiles_[
				static_cast<size_t>(strip.begin + index - 1)].bounds(), this->rectangle());
			if (!(first_bounds.width > 0.0f && first_bounds.height > 0.0f &&
				last_bounds.width > 0.0f && last_bounds.height > 0.0f))
			{
				continue;
			}
			const Colour team_col = this->team_colours_.team_colour(team);
			if (strip.top)
			{
				draw_top_overhang_and_drips(fill, first_bounds, last_bounds,
					team_col, paint_highlight(team_col, 0.42f));
			}
			else if (strip.along_x)
			{
				draw_bottom_overhang(fill, first_bounds, last_bounds, strip_seed, team_col);
			}
			else
			{
				draw_side_overhang(fill, first_bounds, last_bounds, strip.leading, strip_seed, team_col);
			}
		}
	}
}

void StructurePaintable::recompute_cull_bounds()
{
	RectangleF result = Structure::bounds();
	for (const PaintTile& tile : this->paint_tiles_)
	{
		result = RectangleF::union_of(result, tile.visual_bounds());
	}
	for (const PaintStrip& strip : this->paint_strips_)
	{
		bool painted = false;
		for (int i = 0; i < strip.count; ++i)
		{
			if (this->paint_tiles_[static_cast<size_t>(strip.begin + i)].team() != PlayerTeam::none)
			{
				painted = true;
				break;
			}
		}
		if (!painted) { continue; }
		const RectangleF first = this->paint_tiles_[static_cast<size_t>(strip.begin)].bounds();
		const RectangleF last = this->paint_tiles_[static_cast<size_t>(strip.begin + strip.count - 1)].bounds();
		RectangleF extent = RectangleF::union_of(first, last);
		if (strip.top)
		{
			const float up = top_bulge_max + overhang_pen;
			const float down = drip_length_max + overhang_pen;
			extent = RectangleF(extent.x - overhang_pen, extent.y - up,
				extent.width + overhang_pen * 2.0f, extent.height + up + down);
		}
		else if (strip.along_x)
		{
			const float down = side_bulge_max + overhang_pen;
			extent = RectangleF(extent.x - overhang_pen, extent.y,
				extent.width + overhang_pen * 2.0f, extent.height + down);
		}
		else
		{
			const float out = side_bulge_max + overhang_pen;
			extent = RectangleF(strip.leading ? extent.x - out : extent.x,
				extent.y - overhang_pen, extent.width + out, extent.height + overhang_pen * 2.0f);
		}
		result = RectangleF::union_of(result, extent);
	}
	this->cached_cull_bounds_ = result;
}

RectangleF StructurePaintable::cull_bounds(float units_per_pixel) const
{
	RectangleF result = this->cached_cull_bounds_;
	// Cardinally rotated impact edges can cover a final quantized view pixel.
	result.inflate(units_per_pixel);
	return result;
}

std::optional<PaintRunoffVisual> StructurePaintable::runoff_visual(
	const PaintStrip& strip) const
{
	const Runoff& state = strip.runoff;
	const PaintRunoffTuning& look = this->paint_->runoff;
	if (strip.along_x || state.team == PlayerTeam::none ||
		!(look.duration > 0.0f) || state.age >= look.delay + look.duration)
	{
		return std::nullopt;
	}
	const PaintTile& source = this->paint_tiles_[
		static_cast<size_t>(strip.begin + state.source_tile)];
	if (source.team() != state.team) { return std::nullopt; }

	const RectangleF source_bounds = source.bounds();
	// Only inspect tiles the bounded phrase can actually reach. Exposed strips
	// already end at obstacles; current ownership may end the corridor sooner.
	const float travel_end = std::min(state.limit_y, state.source_y + look.distance);
	float bottom = std::min(source_bounds.bottom(), travel_end);
	for (int index = state.source_tile + 1; index < strip.count && bottom < travel_end; ++index)
	{
		const PaintTile& tile = this->paint_tiles_[static_cast<size_t>(strip.begin + index)];
		if (tile.team() != state.team) { break; }
		bottom = std::min(tile.bounds().bottom(), travel_end);
	}
	const float colour_depth = std::max(0.0f, this->paint_->thickness - this->paint_->edge_width);
	const RectangleF band(strip.leading ? source_bounds.left() :
		source_bounds.right() - colour_depth, source_bounds.top(),
		colour_depth, bottom - source_bounds.top());
	const float progress = std::clamp((state.age - look.delay) / look.duration, 0.0f, 1.0f);
	const float head = state.source_y + look.distance * progress * progress;
	if (!(head < bottom && band.width > 0.0f && band.height > 0.0f))
	{
		return std::nullopt;
	}
	PaintRunoffVisual visual{ state.team, state.age, state.source_y, head, band };
	if (state.age < look.delay) { return visual; }

	const float x = strip.leading ? band.left() + look.face_inset :
		band.right() - look.face_inset - look.width;
	visual.bead = clipped(RectangleF(x, head - look.bead_height,
		look.width, look.bead_height), band);
	const float trail_top = std::max(state.source_y,
		head - look.bead_height - look.trail_length);
	visual.trail = clipped(RectangleF(x + (look.width - look.trail_width) / 2.0f,
		trail_top, look.trail_width, std::max(0.0f, head - look.bead_height / 2.0f - trail_top)), band);
	return visual;
}

std::vector<PaintRunoffVisual> StructurePaintable::runoff_visuals() const
{
	std::vector<PaintRunoffVisual> visuals;
	for (const PaintStrip& strip : this->paint_strips_)
	{
		if (const auto visual = this->runoff_visual(strip)) { visuals.push_back(*visual); }
	}
	return visuals;
}

void StructurePaintable::draw_runoff(DrawList& draw_list, const PaintStrip& strip) const
{
	const auto visual = this->runoff_visual(strip);
	if (!visual || !(visual->bead.width > 0.0f)) { return; }
	const PaintRunoffTuning& look = this->paint_->runoff;
	const Colour tint = this->team_colours_.team_colour(visual->team);
	const Colour shade(tint.r * (1.0f - look.shade), tint.g * (1.0f - look.shade),
		tint.b * (1.0f - look.shade), 1.0f);
	const Colour highlight(tint.r + (1.0f - tint.r) * look.highlight,
		tint.g + (1.0f - tint.g) * look.highlight,
		tint.b + (1.0f - tint.b) * look.highlight, 1.0f);
	const auto fill = [&](const RectangleF& rectangle, const Colour& colour)
	{
		const RectangleF box = clipped(rectangle, visual->owned_band);
		if (!(box.width > 0.0f && box.height > 0.0f)) { return; }
		this->render_resources()->sprite_sheet(this->runoff_sheet_)->draw(
			draw_list, this->runoff_frame_, box, colour);
	};
	fill(visual->trail, shade);
	const float x = visual->bead.x;
	const float y = visual->head_y - look.bead_height;
	const float pen = look.keyline_width;
	// Two crossing rectangles leave the coarse corners open. Every piece is
	// clipped before submission; neither this bead nor its trail places paint.
	fill(RectangleF(x + pen, y, look.width - pen * 2.0f, look.bead_height), Colour::black);
	fill(RectangleF(x, y + pen, look.width, look.bead_height - pen * 2.0f), Colour::black);
	fill(RectangleF(x + pen, y + pen, look.width - pen * 2.0f,
		look.bead_height - pen * 2.0f), shade);
	fill(RectangleF(x + pen, y + pen, std::min(pen, look.width - pen * 2.0f), std::min(pen * 2.0f,
		look.bead_height - pen * 2.0f)), highlight);
}
