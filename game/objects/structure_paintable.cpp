#include "game/pch.h"
#include "game/objects/structure_paintable.h"
#include "game/objects/projectile.h"
#include "game/contracts/level_format.h"
#include "game/contracts/paint_face_geometry.h"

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
}

StructurePaintable::StructurePaintable(
	const std::string& sheet_name,
	const std::string& frame_name,
	const RectangleF& sprite_rectangle,
	std::unique_ptr<Shape> collision_shape,
	RenderResources* render_resources,
	const PlaySettings* preferences,
	const PaintTuning* paint,
	CollisionObjectType collision_type,
	const TeamColour& team_colours,
	const PaintableFaces& faces,
	std::span<const RectangleF> paint_obstacles,
	const Colour& color,
	float rotation,
	const Vector2F& origin,
	SpriteFlip flip,
	float layer_depth,
	std::unique_ptr<const TerrainMaterial> material,
	std::span<const PaintPolygon> paint_polygons) :
	Structure(sheet_name, frame_name, sprite_rectangle,
		std::move(collision_shape),
		render_resources, collision_type, color, rotation, origin,
		flip, layer_depth, std::move(material)),
		team_colours_(team_colours),
		faces_(faces),
		paint_(paint),
		preferences_(preferences),
		splash_clips_(PaintSplashClips::resolve(*paint, *render_resources)),
		runoff_sheet_(render_resources->resolve_sprite_sheet(paint->sheet)),
		runoff_frame_(render_resources->sprite_sheet(this->runoff_sheet_)->resolve_sprite_frame(paint->frame))
{
	this->paint_tiles_ = this->generate_paint_tiles(paint_obstacles, paint_polygons);
}

void StructurePaintable::update(float dt)
{
	bool any_splash = false;
	for (auto& paint_tile : this->paint_tiles_)
	{
		paint_tile.update(dt);
		any_splash |= paint_tile.splash_active();
	}
	if (this->active_splashes_ && !any_splash)
	{
		this->cull_bounds_dirty_ = true;
	}
	this->active_splashes_ = any_splash;
	if (!(dt > 0.0f)) { return; }
	for (PaintStrip& strip : this->paint_strips_)
	{
		if (strip.runoff.team == PlayerTeam::none) { continue; }
		strip.runoff.age += dt;
		if (const auto visual = this->runoff_visual(strip))
		{
			strip.runoff.limit_y = visual->owned_band.bottom();
		}
		else { strip.runoff = {}; }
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
		paint_tile.draw_surface(draw_list);
	}
	this->draw_paint_overhang(draw_list);
	for (const auto& paint_tile : this->paint_tiles_)
	{
		paint_tile.draw_splash(draw_list);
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

	const float pen = overhang_pen;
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
			const RectangleF first_bounds = this->paint_tiles_[
				static_cast<size_t>(strip.begin + run_start)].bounds();
			const RectangleF last_bounds = this->paint_tiles_[
				static_cast<size_t>(strip.begin + index - 1)].bounds();
			const Colour team_col = this->team_colours_.team_colour(team);
			const Colour shine = paint_highlight(team_col, 0.42f);

			if (strip.top)
			{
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
			else if (strip.along_x)
			{
				// Chunky underside overhang along painted ceilings.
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
			else
			{
				// Chunky vertical coat bulge outward on painted walls for Reveal legibility.
				const float run_top = first_bounds.top();
				const float run_bottom = last_bounds.bottom();
				const float edge_x = strip.leading ? first_bounds.left() : first_bounds.right();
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
					const float kx = strip.leading ? edge_x - w - pen : edge_x;
					const float sx = strip.leading ? edge_x - w : edge_x - 1.0f;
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
					const float fx = strip.leading ? edge_x - w : edge_x - 2.0f;
					fill(RectangleF(fx, ty, w + 2.0f, lh), team_col);
				}
			}
		}
	}
}

RectangleF StructurePaintable::cull_bounds(float units_per_pixel) const
{
	if (this->cull_bounds_dirty_)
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
		this->cull_bounds_dirty_ = false;
	}
	RectangleF result = this->cached_cull_bounds_;
	// Cardinally rotated impact edges can cover a final quantized view pixel.
	result.inflate(units_per_pixel);
	return result;
}

void StructurePaintable::on_projectile_contact(Projectile& other,
	const Vector2F& /*normal*/, float /*penetration*/)
{
	this->paint_from_projectile(other, other.shape()->bounding_box());
}

void StructurePaintable::set_paint_contact_observer(PaintContactObserver observer)
{
	this->paint_contact_observer_ = std::move(observer);
}

void StructurePaintable::fill_paint_face(PaintSurfaceFace face, PlayerTeam team, int owner)
{
	if (team == PlayerTeam::none) { return; }
	for (const PaintStrip& strip : this->paint_strips_)
	{
		if (strip.face() != face) { continue; }
		for (int index = strip.begin; index < strip.begin + strip.count; ++index)
		{
			PaintTile& tile = this->paint_tiles_[static_cast<size_t>(index)];
			const PlayerTeam before = tile.team();
			if (before == team) { continue; }
			tile.fill(team, owner);
			this->credit_.add(owner, before, team, tile.area());
			this->cull_bounds_dirty_ = true;
		}
	}
}

void StructurePaintable::paint_from_projectile(Projectile& projectile,
	const RectangleF& splash)
{
	// Only team paint marks a surface; a projectile's layer follows its team.
	const CollisionLayer other_layer = projectile.layer();
	if (other_layer != collision_layers::projectile_team_a &&
		other_layer != collision_layers::projectile_team_b) { return; }
	this->paint_from_projectile(projectile, splash, projectile.team());
}

void StructurePaintable::paint_from_projectile(Projectile& projectile,
	const RectangleF& splash, PlayerTeam team)
{
	bool tile_painted = false;
	bool tile_captured = false;

	// Each face is a strip of equal-size tiles. Use its origin and pitch to
	// select nearby candidates instead of scanning the entire structure.
	for (PaintStrip& strip : this->paint_strips_)
	{
		const float low = strip.along_x ? splash.left() : splash.top();
		const float high = strip.along_x ? splash.right() : splash.bottom();

		// Pad the candidate range at tile seams, then clamp it to the face.
		// The rectangle test below decides which candidates are actually touched.
		int first = static_cast<int>(
			std::floor((low - strip.origin) / strip.pitch)) - 1;
		int last = static_cast<int>(
			std::ceil((high - strip.origin) / strip.pitch)) + 1;

		first = std::max(first, 0);
		last = std::min(last, strip.count - 1);

		int first_painted = -1;
		int last_painted = -1;
		for (int i = first; i <= last; i++)
		{
			PaintTile& paint_tile = this->paint_tiles_[
				static_cast<size_t>(strip.begin + i)];

			// The strip range is conservative; require an actual rectangle overlap.
			if (!paint_tile.bounds().intersects(splash))
			{
				continue;
			}

			const PlayerTeam before = paint_tile.team();
			tile_captured |= before != team;
			paint_tile.paint(team, projectile.player_num(), projectile.projectile_type());
			this->credit_.add(projectile.player_num(), before, team, paint_tile.area());
			if (this->paint_contact_observer_)
			{
				this->paint_contact_observer_(strip.face(), before, team, projectile.player_num(), paint_tile.area());
			}
			tile_painted = true;
			if (first_painted < 0) { first_painted = i; }
			last_painted = i;
		}
		if (first_painted >= 0)
		{
			this->cull_bounds_dirty_ = true;
			this->active_splashes_ = true;
		}
		if (!strip.along_x && first_painted >= 0)
		{
			// Repainting the source retires the old colour immediately. Repeated
			// friendly stream contacts leave a running phrase free to finish.
			if (strip.runoff.team != PlayerTeam::none)
			{
				if (const auto visual = this->runoff_visual(strip))
				{
					strip.runoff.limit_y = visual->owned_band.bottom();
				}
				else { strip.runoff = {}; }
			}
			if (strip.runoff.team == PlayerTeam::none)
			{
				const int source = std::clamp(static_cast<int>(std::floor(
					(splash.center().y - strip.origin) / strip.pitch)),
					first_painted, last_painted);
				const RectangleF source_bounds = this->paint_tiles_[
					static_cast<size_t>(strip.begin + source)].bounds();
				strip.runoff = Runoff{ team, source,
					std::clamp(splash.center().y, source_bounds.top(), source_bounds.bottom()),
					0.0f, strip.end };
				if (const auto visual = this->runoff_visual(strip))
				{
					strip.runoff.limit_y = visual->owned_band.bottom();
				}
				else { strip.runoff = {}; }
			}
		}
	}
	projectile.note_paint_contact(tile_painted, tile_captured);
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

std::vector<PaintTile> StructurePaintable::generate_paint_tiles(
    std::span<const RectangleF> paint_obstacles,
    std::span<const PaintPolygon> paint_polygons)
{
    std::vector<PaintTile> paint_tiles;
    this->paint_strips_.clear();
    const RectangleF rectangle = this->rectangle();
    const PaintTuning& paint = *this->paint_;
    std::vector<PaintFaceRectangle> obstacles;
    for (const RectangleF& obstacle : paint_obstacles)
        obstacles.push_back({obstacle.left(), obstacle.top(), obstacle.right(), obstacle.bottom()});

    const auto append_face = [&](bool enabled, bool along_x, bool leading)
    {
        if (!enabled)
        {
            return;
        }
        const float low = along_x ? rectangle.left() : rectangle.top();
        const float high = along_x ? rectangle.right() : rectangle.bottom();
        const float edge = along_x
            ? (leading ? rectangle.top() : rectangle.bottom())
            : (leading ? rectangle.left() : rectangle.right());
        const auto append_strip = [&](float begin, float end)
        {
            if (begin >= end)
            {
                return;
            }
            const float length = end - begin;
            const float authored_pitch = along_x ? paint.size.x : paint.size.y;
            // The quotient must fit before it is converted: tuning only asks
            // for a positive tile size, and a float past INT_MAX has no int.
            const float wanted = length / authored_pitch;
            if (!(wanted <= static_cast<float>(level_format::limit::max_face_tiles)))
            {
                throw std::invalid_argument("A paintable face of " + std::to_string(length) +
                    " world units needs more than the level format's limit of " +
                    std::to_string(level_format::limit::max_face_tiles) + " paint tiles.");
            }
            const int count = std::max(1, static_cast<int>(wanted));
            const float pitch = length / count;
            this->paint_strips_.push_back(PaintStrip{
                static_cast<int>(paint_tiles.size()), count, begin, pitch, end, along_x,
                along_x && leading, leading, {} });
            for (int i = 0; i < count; ++i)
            {
                // Fit even partial edge tiles to the exposed segment, so
                // rendering, contact lookup and scored area agree exactly.
                const float position = begin + pitch * i;
                const RectangleF tile = along_x
                    ? RectangleF(position, leading ? edge : edge - paint.thickness,
                        pitch, paint.thickness)
                    : RectangleF(leading ? edge : edge - paint.thickness, position,
                        paint.thickness, pitch);
                paint_tiles.emplace_back(tile, this->paint_, &this->splash_clips_,
                    this->render_resources(), this->team_colours_, Colour::white,
                    0.0f, Vector2F::zero, SpriteFlip::none, 0.0f, along_x, leading);
            }
        };

        const auto exposed = exposed_paint_intervals(low, high, edge, along_x, leading, obstacles);
        const auto intervals = paint_polygons.empty() ? exposed : clip_paint_polygons(exposed,
            along_x ? PaintPoint{ 0.0, edge } : PaintPoint{ edge, 0.0 },
            along_x ? PaintPoint{ 1.0, 0.0 } : PaintPoint{ 0.0, 1.0 }, paint_polygons);
        for (const std::pair<float, float>& interval : intervals)
            append_strip(interval.first, interval.second);
    };

    append_face(this->faces_.top, true, true);
    append_face(this->faces_.bottom, true, false);
    append_face(this->faces_.left, false, true);
    append_face(this->faces_.right, false, false);
    return paint_tiles;
}
PlayerTeam StructurePaintable::top_paint_team(float x) const
{
	for (const PaintStrip& strip : this->paint_strips_)
	{
		if (!strip.top || !(x >= strip.origin && x < strip.end))
		{
			continue;
		}
		const int index = std::min(static_cast<int>((x - strip.origin) / strip.pitch),
			strip.count - 1);
		return this->paint_tiles_[static_cast<size_t>(strip.begin + index)].team();
	}
	return PlayerTeam::none;
}

PlayerTeam StructurePaintable::top_paint_team_translated(float world_x, float offset_x) const
{
	for (const PaintStrip& strip : this->paint_strips_)
	{
		if (!strip.top) { continue; }
		for (int index = 0; index < strip.count; ++index)
		{
			const PaintTile& tile = this->paint_tiles_[static_cast<size_t>(strip.begin + index)];
			const RectangleF rectangle = tile.bounds();
			const float left = offset_x == 0.0f ? rectangle.left() : rectangle.left() + offset_x;
			const float right = offset_x == 0.0f ? rectangle.right() : rectangle.right() + offset_x;
			if (world_x >= left && world_x < right) { return tile.team(); }
		}
	}
	return PlayerTeam::none;
}

std::optional<Colour> StructurePaintable::top_paint_colour(float x) const
{
	const PlayerTeam team = this->top_paint_team(x);
	if (team == PlayerTeam::none) { return std::nullopt; }
	return this->team_colours_.team_colour(team);
}

PaintTotal StructurePaintable::paint_total() const
{
	auto total = PaintTotal();
	total.credit = this->credit_;
	for (auto& paint_tile : this->paint_tiles_)
	{
		total.total += paint_tile.area();
		const int owner = paint_tile.player_num();
		if (owner >= 0 && static_cast<size_t>(owner) < total.player_areas.size())
		{
			total.player_areas[owner] += paint_tile.area();
		}

		PlayerTeam team = paint_tile.team();
		switch (team)
		{
		case PlayerTeam::a:
			total.team_a += paint_tile.area();
			break;
		case PlayerTeam::b:
			total.team_b += paint_tile.area();
			break;
		default:
			break;
		}
	}
	return total;
}

void StructurePaintable::append_paint_surfaces(std::vector<PaintSurfaceSample>& samples,
    std::size_t source_index) const
{
    samples.reserve(samples.size() + this->paint_tiles_.size());
    for (const PaintStrip& strip : this->paint_strips_)
    {
        const PaintSurfaceFace face = strip.face();
        for (int index = 0; index < strip.count; ++index)
        {
            const PaintTile& tile = this->paint_tiles_[static_cast<std::size_t>(strip.begin + index)];
            const RectangleF rectangle = tile.bounds();
            PaintSurfaceSample sample;
            sample.corners = { Vector2F(rectangle.left(), rectangle.top()),
                Vector2F(rectangle.right(), rectangle.top()),
                Vector2F(rectangle.right(), rectangle.bottom()),
                Vector2F(rectangle.left(), rectangle.bottom()) };
            sample.face = face;
            sample.team = tile.team();
            sample.paint_owner = tile.player_num();
            sample.scored_area = tile.area();
            sample.source_index = source_index;
            samples.push_back(sample);
        }
    }
}
