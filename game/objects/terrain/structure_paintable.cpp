#include "game/pch.h"
#include "game/objects/terrain/structure_paintable.h"
#include "game/objects/projectiles/projectile.h"
#include "game/contracts/level_format.h"
#include "game/contracts/paint_face_geometry.h"

using namespace labrador;

namespace
{
	const PaintTuning* checked_paint(const PaintTuning* paint)
	{
		if (paint == nullptr) { throw std::invalid_argument("A paintable structure needs paint tuning."); }
		return paint;
	}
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
		paint_(checked_paint(paint)),
		preferences_(preferences),
		splash_clips_(PaintSplashClips::resolve(*paint, *render_resources)),
		runoff_sheet_(render_resources->resolve_sprite_sheet(paint->sheet)),
		runoff_frame_(render_resources->sprite_sheet(this->runoff_sheet_)->resolve_sprite_frame(paint->frame))
{
	this->paint_tiles_ = this->generate_paint_tiles(paint_obstacles, paint_polygons);
	this->recompute_cull_bounds();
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
		this->recompute_cull_bounds();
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
	bool changed = false;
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
			changed = true;
		}
	}
	if (changed) { this->recompute_cull_bounds(); }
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
		if (strip.count <= 0 || !(strip.pitch > 0.0f)) { continue; }
		const float low = strip.along_x ? splash.left() : splash.top();
		const float high = strip.along_x ? splash.right() : splash.bottom();
		const RectangleF last_tile = this->paint_tiles_[
			static_cast<size_t>(strip.begin + strip.count - 1)].bounds();
		const float strip_end = std::max(strip.end,
			strip.along_x ? last_tile.right() : last_tile.bottom());
		if (high <= strip.origin || low >= strip_end) { continue; }

		// Pad the candidate range at tile seams, then clamp it to the face.
		// Branch before dividing so a narrow sliver strip never overflows int.
		int first = 0;
		if (low > strip.origin)
		{
			first = low >= strip.end ? strip.count - 1 :
				std::max(0, static_cast<int>(std::floor((low - strip.origin) / strip.pitch)) - 1);
		}
		int last = strip.count - 1;
		if (high < strip.end)
		{
			last = std::min(strip.count - 1,
				static_cast<int>(std::ceil((std::max(high, strip.origin) - strip.origin) / strip.pitch)) + 1);
		}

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
			this->cached_cull_bounds_ = RectangleF::union_of(
				this->cached_cull_bounds_, paint_tile.visual_bounds());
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
			this->active_splashes_ = true;
			const RectangleF first_bounds = this->paint_tiles_[static_cast<size_t>(strip.begin)].bounds();
			const RectangleF last_bounds = this->paint_tiles_[
				static_cast<size_t>(strip.begin + strip.count - 1)].bounds();
			RectangleF extent = RectangleF::union_of(first_bounds, last_bounds);
			extent.inflate(48.0f + 2.0f);
			this->cached_cull_bounds_ = RectangleF::union_of(this->cached_cull_bounds_, extent);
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
				const float center_y = splash.center().y;
				const int raw_source = center_y <= strip.origin ? 0 :
					center_y >= strip.end ? strip.count - 1 :
					static_cast<int>(std::floor((center_y - strip.origin) / strip.pitch));
				const int source = std::clamp(raw_source, first_painted, last_painted);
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
