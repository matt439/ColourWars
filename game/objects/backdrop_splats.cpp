#include "game/pch.h"
#include "game/objects/backdrop_splats.h"
#include "game/objects/primitive_frame.h"
#include <algorithm>
#include <cmath>

using namespace labrador;

namespace
{
	std::uint32_t splat_hash(std::uint32_t seed, std::uint32_t salt) noexcept
	{
		std::uint32_t x = seed ^ (salt * 0x9E3779B1u + 0x85EBCA77u);
		x ^= x >> 16;
		x *= 0x7FEB352Du;
		x ^= x >> 15;
		x *= 0x846CA68Bu;
		x ^= x >> 16;
		return x;
	}

	float unit_float(std::uint32_t h) noexcept
	{
		return static_cast<float>(h & 0xFFFFu) / 65535.0f;
	}

	// Keep backdrop splats vivid and unmistakable while slightly softer than
	// foreground character paint so players pop cleanly in front of them.
	Colour backdrop_tint(const Colour& team) noexcept
	{
		constexpr float lift = 0.26f;
		constexpr float alpha = 0.84f;
		return CrudeDrawing::premultiplied(Colour(
			team.r + (1.0f - team.r) * lift,
			team.g + (1.0f - team.g) * lift,
			team.b + (1.0f - team.b) * lift,
			alpha));
	}

	const Colour splat_ink = CrudeDrawing::premultiplied(Colour(0.14f, 0.16f, 0.20f, 0.58f));
	constexpr float splat_pen = 2.0f;
}

BackdropSplats::BackdropSplats(const RectangleF& world_bounds,
	RenderResources* render_resources) :
	CrudeDrawing(primitive_frame::sheet, primitive_frame::pixel, render_resources),
	world_bounds_(world_bounds)
{
}

void BackdropSplats::stamp(const Vector2F& world_pos, const Colour& team_colour,
	float radius, std::uint32_t seed)
{
	if (!(radius > 0.0f) || !std::isfinite(world_pos.x) || !std::isfinite(world_pos.y))
	{
		return;
	}
	this->splats_[this->head_] = Splat{ world_pos, team_colour, radius, seed };
	this->head_ = (this->head_ + 1) % max_splats;
	if (this->count_ < max_splats) { ++this->count_; }

	const float reach_x = radius * 2.25f + splat_pen;
	const float reach_up = radius * 2.1f + splat_pen;
	const float reach_down = radius * 2.65f + splat_pen;
	const RectangleF extent(world_pos.x - reach_x, world_pos.y - reach_up,
		reach_x * 2.0f, reach_up + reach_down);
	this->active_bounds_ = this->count_ == 1
		? extent
		: RectangleF::union_of(this->active_bounds_, extent);
}

void BackdropSplats::clear() noexcept
{
	this->head_ = 0;
	this->count_ = 0;
	this->active_bounds_ = RectangleF::zero;
}

void BackdropSplats::update(float /*dt*/)
{
}

void BackdropSplats::draw(DrawList& draw_list) const
{
	if (this->count_ == 0) { return; }
	draw_list.set_filter(TextureFilter::point);
	// Draw oldest to newest so recent eliminations layer naturally on top.
	const std::size_t oldest = this->count_ < max_splats ? 0 : this->head_;
	for (std::size_t i = 0; i < this->count_; ++i)
	{
		const Splat& splat = this->splats_[(oldest + i) % max_splats];
		this->draw_splat(draw_list, splat);
	}
}

void BackdropSplats::draw_splat(DrawList& draw_list, const Splat& splat) const
{
	const float r = splat.radius;
	const float step = std::max(3.5f, r * 0.08f);
	const float pen = splat_pen;
	const Colour fill_colour = backdrop_tint(splat.colour);
	const Colour shine_colour = premultiplied(Colour(
		splat.colour.r + (1.0f - splat.colour.r) * 0.55f,
		splat.colour.g + (1.0f - splat.colour.g) * 0.55f,
		splat.colour.b + (1.0f - splat.colour.b) * 0.55f,
		0.72f));

	struct Lobe
	{
		Vector2F pos;
		Vector2F rad;
	};
	// 3 overlapping chunky core lobes for an organic hand-splashed silhouette.
	std::array<Lobe, 3> cores{};
	cores[0] = { splat.center, Vector2F(r * 0.78f, r * 0.68f) };
	for (std::size_t i = 1; i < cores.size(); ++i)
	{
		const std::uint32_t h1 = splat_hash(splat.seed, static_cast<std::uint32_t>(i * 3 + 1));
		const std::uint32_t h2 = splat_hash(splat.seed, static_cast<std::uint32_t>(i * 3 + 2));
		const float angle = unit_float(h1) * 2.0f * pi;
		const float dist = r * (0.28f + unit_float(h2) * 0.25f);
		const float rx = r * (0.38f + unit_float(h1 >> 16) * 0.24f);
		const float ry = r * (0.34f + unit_float(h2 >> 16) * 0.22f);
		cores[i] = { splat.center + Vector2F(std::cos(angle) * dist, std::sin(angle) * dist),
			Vector2F(rx, ry) };
	}

	// 8 radial satellite splash droplets around the core.
	constexpr std::size_t drop_count = 8;
	std::array<Lobe, drop_count> drops{};
	for (std::size_t i = 0; i < drop_count; ++i)
	{
		const std::uint32_t h1 = splat_hash(splat.seed, 100u + static_cast<std::uint32_t>(i) * 2u);
		const std::uint32_t h2 = splat_hash(splat.seed, 101u + static_cast<std::uint32_t>(i) * 2u);
		const float base_angle = (static_cast<float>(i) / static_cast<float>(drop_count)) * 2.0f * pi;
		const float angle = base_angle + (unit_float(h1) - 0.5f) * 0.55f;
		const float dist = r * (0.95f + unit_float(h2) * 0.95f);
		const float dr = r * (0.11f + unit_float(h1 >> 16) * 0.16f);
		drops[i] = { splat.center + Vector2F(std::cos(angle) * dist, std::sin(angle) * dist),
			Vector2F(dr * (0.85f + unit_float(h2 >> 16) * 0.35f), dr) };
	}

	// 3 chunky MS-Paint drips running downward off the core splatter.
	struct Drip
	{
		float x = 0.0f;
		float top = 0.0f;
		float w = 0.0f;
		float len = 0.0f;
	};
	constexpr std::size_t drip_count = 3;
	std::array<Drip, drip_count> drips{};
	for (std::size_t i = 0; i < drip_count; ++i)
	{
		const std::uint32_t h1 = splat_hash(splat.seed, 200u + static_cast<std::uint32_t>(i) * 2u);
		const std::uint32_t h2 = splat_hash(splat.seed, 201u + static_cast<std::uint32_t>(i) * 2u);
		const float slot = (static_cast<float>(i) - 1.0f) * r * 0.42f;
		const float jitter = (unit_float(h1) - 0.5f) * r * 0.24f;
		const float w = std::max(7.0f, r * (0.12f + unit_float(h1 >> 16) * 0.08f));
		const float len = r * (0.65f + unit_float(h2) * 0.95f);
		drips[i] = { splat.center.x + slot + jitter, splat.center.y + r * 0.32f, w, len };
	}

	const auto draw_mass = [&](const Colour& col, float pad)
	{
		for (const Lobe& lobe : cores)
		{
			this->blob(draw_list, lobe.pos, lobe.rad + Vector2F(pad), step, col);
		}
		for (const Drip& d : drips)
		{
			const float stem_w = std::max(4.0f, d.w - 2.0f) + pad * 2.0f;
			const float bulb_r = d.w * 0.62f + pad;
			this->fill(draw_list, RectangleF(d.x - stem_w * 0.5f, d.top, stem_w, d.len), col);
			this->blob(draw_list, Vector2F(d.x, d.top + d.len), Vector2F(bulb_r, bulb_r * 1.15f),
				std::max(2.5f, step * 0.7f), col);
		}
		for (const Lobe& drop : drops)
		{
			this->blob(draw_list, drop.pos, drop.rad + Vector2F(pad),
				std::max(2.5f, step * 0.75f), col);
		}
	};

	// Keyline first, then solid team-paint fill so all parts fuse cleanly.
	draw_mass(splat_ink, pen);
	draw_mass(fill_colour, 0.0f);

	// Subtle glossy Paint.exe highlight crescent inside the upper-left core.
	const float glint_r = r * 0.16f;
	this->blob(draw_list, splat.center + Vector2F(-r * 0.26f, -r * 0.22f),
		Vector2F(glint_r * 1.2f, glint_r * 0.75f), std::max(2.0f, step * 0.6f), shine_colour);
}

RectangleF BackdropSplats::bounds() const
{
	return this->world_bounds_;
}

RectangleF BackdropSplats::cull_bounds(float units_per_pixel) const
{
	if (this->count_ == 0) { return RectangleF::zero; }
	RectangleF result = this->active_bounds_;
	result.inflate(units_per_pixel);
	return result;
}
