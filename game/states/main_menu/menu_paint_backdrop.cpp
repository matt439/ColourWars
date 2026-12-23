#include "game/pch.h"
#include "game/states/main_menu/menu_paint_backdrop.h"
#include "game/states/menu_panel.h"
#include "game/config/presentation/menu_geometry.h"
#include "game/config/presentation/presentation_match.h"
#include "game/config/tuning.h"
#include "game/objects/terrain/crude_drawing.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

using namespace labrador;

namespace
{
	constexpr double two_pi = 6.28318530717958647692;
	constexpr float ledge_width = 228.0f;
	constexpr float ledge_footer_offset = 204.0f;
	constexpr float corner_guard_size = 48.0f;

	bool rect_fits_within(const RectangleF& rect, const RectangleF& container) noexcept
	{
		return rect.left() >= container.left() && rect.right() <= container.right() &&
			rect.top() >= container.top() && rect.bottom() <= container.bottom();
	}

	bool rects_overlap(const RectangleF& a, const RectangleF& b) noexcept
	{
		return a.left() < b.right() && a.right() > b.left() &&
			a.top() < b.bottom() && a.bottom() > b.top();
	}

	Colour blend_colour(const Colour& a, const Colour& b, float t) noexcept
	{
		return Colour(a.r + (b.r - a.r) * t,
			a.g + (b.g - a.g) * t,
			a.b + (b.b - a.b) * t,
			1.0f);
	}
}

MenuPaintBackdrop::MenuPaintBackdrop(const RectangleF& paper_rect, float footer_y,
	const MenuStyle* style, const MenuPaperArtPresentation* art,
	const TeamPalettePresentation* team_palette,
	const PlayerAnimationTuning* painter_run,
	const WeaponSelectArtworkPresentation* weapon_art,
	const PlaySettings* settings, RenderResources* resources) :
	UiTexture("menu_paint_backdrop", style->sprite_sheet, style->fill_frame,
		menu_geometry::design_area(), resources),
	paper_rect_(paper_rect), footer_y_(footer_y), art_(art), settings_(settings),
	resources_(resources)
{
	if (art == nullptr || team_palette == nullptr || painter_run == nullptr ||
		weapon_art == nullptr || resources == nullptr)
	{
		throw std::invalid_argument("MenuPaintBackdrop requires art, palette, painter, weapon and resource data.");
	}
	const TeamColour primary = team_palette->fixed_pair(TeamColourPair::blue_orange).colours;
	const TeamColour purple_gold = team_palette->fixed_pair(TeamColourPair::purple_gold).colours;
	const TeamColour red_azure = team_palette->fixed_pair(TeamColourPair::red_azure).colours;
	this->accent_a_ = primary.team_a;
	this->accent_b_ = primary.team_b;
	this->accent_gold_ = purple_gold.team_b;
	this->accent_azure_ = red_azure.team_b;

	this->painter_sheet_ = resources->resolve_sprite_sheet(painter_run->sheet);
	const SpriteSheet* ps = resources->sprite_sheet(this->painter_sheet_);
	this->run_strip_ = ps->resolve_animation_strip(painter_run->strip);
	this->run_paint_strip_ = ps->resolve_animation_strip(painter_run->paint_strip);

	this->weapon_sheet_ = resources->resolve_sprite_sheet(weapon_art->sheet);
	const SpriteSheet* ws = resources->sprite_sheet(this->weapon_sheet_);
	const WeaponChoicePresentation& sprayer = weapon_art->choice(WeaponType::sprayer);
	const WeaponChoicePresentation& bucket = weapon_art->choice(WeaponType::bucket);
	this->sprayer_frame_ = ws->resolve_sprite_frame(sprayer.frame);
	this->sprayer_paint_frame_ = ws->resolve_sprite_frame(sprayer.paint_frame);
	this->bucket_frame_ = ws->resolve_sprite_frame(bucket.frame);
	this->bucket_paint_frame_ = ws->resolve_sprite_frame(bucket.paint_frame);

	this->build_static_quads(*team_palette);
}

void MenuPaintBackdrop::set_time(double seconds) noexcept
{
	this->time_ = (std::isfinite(seconds) && seconds >= 0.0) ? seconds : 0.0;
}

bool MenuPaintBackdrop::static_quads_clear_of(const RectangleF& area) const noexcept
{
	for (const CachedQuad& q : this->static_quads_)
	{
		if (rects_overlap(q.rect, area)) { return false; }
	}
	return true;
}

int MenuPaintBackdrop::animation_frame(double seconds, int frame_count, int offset) noexcept
{
	if (frame_count <= 0) { return 0; }
	if (!std::isfinite(seconds) || seconds < 0.0) { seconds = 0.0; }
	double step = std::fmod(seconds * 10.0, static_cast<double>(frame_count));
	if (!std::isfinite(step) || step < 0.0) { step = 0.0; }
	const int base = std::clamp(static_cast<int>(std::floor(step)), 0, frame_count - 1);
	return (base + (offset % frame_count) + frame_count) % frame_count;
}

void MenuPaintBackdrop::draw(DrawList& list) const
{
	if (this->hidden()) { return; }
	const SpriteSheet* sheet = this->sprite_sheet();
	const SpriteSheet::frame_handle px = this->frame();
	for (const CachedQuad& q : this->static_quads_)
	{
		sheet->draw(list, px, q.rect, q.colour);
	}

	if (!this->show_left_painter_ && !this->show_right_painter_) { return; }

	const RectangleF area = menu_geometry::design_area();
	const RectangleF left_margin_rect(0.0f, 0.0f, std::max(0.0f, this->paper_rect_.x), this->footer_y_);
	const RectangleF right_margin_rect(this->paper_rect_.right(), 0.0f,
		std::max(0.0f, area.width - this->paper_rect_.right()), this->footer_y_);
	const RectangleF corner_guard(0.0f, 0.0f, corner_guard_size, corner_guard_size);

	const Colour ink = CrudeDrawing::premultiplied(this->art_->ink);
	const Colour primary_a = CrudeDrawing::premultiplied(this->accent_a_);
	const Colour primary_b = CrudeDrawing::premultiplied(this->accent_b_);
	const Colour gold = CrudeDrawing::premultiplied(this->accent_gold_);
	const Colour azure = CrudeDrawing::premultiplied(this->accent_azure_);
	const auto draw_dot = [&](float cx, float cy, float r, const Colour& premul)
	{
		const float inset = std::max(2.0f, r * 0.30f);
		sheet->draw(list, px, RectangleF(cx - r, cy - (r - inset), r * 2.0f, (r - inset) * 2.0f), premul);
		sheet->draw(list, px, RectangleF(cx - (r - inset), cy - r, (r - inset) * 2.0f, r * 2.0f), premul);
	};

	// Lively animated box-head painters + arcing paint blobs (respects reduce_effects).
	const bool reduced = this->settings_ != nullptr && this->settings_->reduce_effects;
	const double t = (reduced || !std::isfinite(this->time_) || this->time_ < 0.0) ? 0.0 : this->time_;
	const float bob_l = reduced ? 0.0f : static_cast<float>(std::abs(std::sin(std::fmod(t * 5.2, two_pi)))) * 14.0f;
	const float bob_r = reduced ? 0.0f : static_cast<float>(std::abs(std::sin(std::fmod(t * 5.2 + 1.4, two_pi)))) * 14.0f;

	for (int i = 0; i < 4; ++i)
	{
		double raw_phase = std::fmod(t * 0.95 + static_cast<double>(i) * 0.25, 1.0);
		if (!std::isfinite(raw_phase) || raw_phase < 0.0) { raw_phase = 0.0; }
		const float phase = std::clamp(static_cast<float>(raw_phase), 0.0f, 1.0f);
		const float br = 11.0f - phase * 4.0f;
		const float outer = br + 3.0f;
		if (this->show_left_painter_)
		{
			const float lx = this->left_ledge_x_ + 179.0f + (reduced ? static_cast<float>(i) * 18.0f : phase * 68.0f);
			const float ly = this->ledge_y_ - 116.0f - (reduced ? static_cast<float>(i) * 42.0f : phase * 220.0f - phase * phase * 110.0f);
			const RectangleF blob_box(lx - outer, ly - outer, outer * 2.0f, outer * 2.0f);
			if (rect_fits_within(blob_box, left_margin_rect) && !rects_overlap(blob_box, corner_guard))
			{
				draw_dot(lx, ly, outer, ink);
				draw_dot(lx, ly, br, i % 2 == 0 ? primary_a : azure);
			}
		}
		if (this->show_right_painter_)
		{
			const float rx = this->right_ledge_x_ + 49.0f - (reduced ? static_cast<float>(i) * 18.0f : phase * 68.0f);
			const float ry = this->ledge_y_ - 121.0f - (reduced ? static_cast<float>(i) * 40.0f : phase * 210.0f - phase * phase * 105.0f);
			const RectangleF blob_box(rx - outer, ry - outer, outer * 2.0f, outer * 2.0f);
			if (rect_fits_within(blob_box, right_margin_rect))
			{
				draw_dot(rx, ry, outer, ink);
				draw_dot(rx, ry, br, i % 2 == 0 ? primary_b : gold);
			}
		}
	}

	const SpriteSheet* ps = this->resources_->sprite_sheet(this->painter_sheet_);
	const AnimationStrip& body_strip = ps->animation_strip(this->run_strip_);
	const AnimationStrip& paint_strip = ps->animation_strip(this->run_paint_strip_);
	if (body_strip.frame_count() > 0 && paint_strip.frame_count() > 0)
	{
		const int frame_l = reduced ? 0 : animation_frame(t, body_strip.frame_count(), 0);
		const int frame_r = reduced ? (1 % body_strip.frame_count()) :
			animation_frame(t, body_strip.frame_count(), 2);
		const int paint_l = frame_l % paint_strip.frame_count();
		const int paint_r = frame_r % paint_strip.frame_count();

		if (this->show_left_painter_)
		{
			const RectangleF left_rect(this->left_ledge_x_ + 60.0f, this->ledge_y_ - 162.0f - bob_l, 92.0f, 162.0f);
			ps->draw(list, body_strip.frame_rect(frame_l), left_rect, Colour::white,
				0.0f, Vector2F::zero, SpriteFlip::none, 0.0f);
			ps->draw(list, paint_strip.frame_rect(paint_l), left_rect, primary_a,
				0.0f, Vector2F::zero, SpriteFlip::none, 0.0f);
		}
		if (this->show_right_painter_)
		{
			const RectangleF right_rect(this->right_ledge_x_ + 76.0f, this->ledge_y_ - 162.0f - bob_r, 92.0f, 162.0f);
			ps->draw(list, body_strip.frame_rect(frame_r), right_rect, Colour::white,
				0.0f, Vector2F::zero, SpriteFlip::horizontal, 0.0f);
			ps->draw(list, paint_strip.frame_rect(paint_r), right_rect, primary_b,
				0.0f, Vector2F::zero, SpriteFlip::horizontal, 0.0f);
		}
	}

	const SpriteSheet* ws = this->resources_->sprite_sheet(this->weapon_sheet_);
	if (this->show_left_painter_)
	{
		const RectangleF gun_l(this->left_ledge_x_ + 122.0f, this->ledge_y_ - 102.0f - bob_l, 96.0f, 44.0f);
		ws->draw(list, this->sprayer_frame_, gun_l, Colour::white, -0.35f,
			Vector2F::zero, SpriteFlip::none, 0.0f);
		ws->draw(list, this->sprayer_paint_frame_, gun_l, primary_a, -0.35f,
			Vector2F::zero, SpriteFlip::none, 0.0f);
	}
	if (this->show_right_painter_)
	{
		const RectangleF gun_r(this->right_ledge_x_ + 10.0f, this->ledge_y_ - 110.0f - bob_r, 82.0f, 78.0f);
		ws->draw(list, this->bucket_frame_, gun_r, Colour::white, 0.25f,
			Vector2F::zero, SpriteFlip::horizontal, 0.0f);
		ws->draw(list, this->bucket_paint_frame_, gun_r, primary_b, 0.25f,
			Vector2F::zero, SpriteFlip::horizontal, 0.0f);
	}
}

void MenuPaintBackdrop::build_static_quads(const TeamPalettePresentation& team_palette)
{
	this->static_quads_.reserve(640);
	const RectangleF area = menu_geometry::design_area();
	const float left_margin = std::max(0.0f, this->paper_rect_.x);
	const float right_edge = this->paper_rect_.right();
	const float right_margin = std::max(0.0f, area.width - right_edge);
	const float usable_h = std::max(0.0f, this->footer_y_);
	const RectangleF left_margin_rect(0.0f, 0.0f, left_margin, usable_h);
	const RectangleF right_margin_rect(right_edge, 0.0f, right_margin, usable_h);
	const RectangleF corner_guard(0.0f, 0.0f, corner_guard_size, corner_guard_size);

	const auto fill = [&](const RectangleF& rect, const Colour& colour)
	{
		if (!(rect.width > 0.0f && rect.height > 0.0f)) { return; }
		this->static_quads_.push_back({ rect, CrudeDrawing::premultiplied(colour) });
	};
	const auto blob = [&](const Vector2F& center, const Vector2F& rad, float step, const Colour& colour)
	{
		if (rad.y <= 16.0f)
		{
			const float ix = std::max(2.0f, rad.x * 0.30f);
			const float iy = std::max(2.0f, rad.y * 0.30f);
			fill(RectangleF(center.x - rad.x, center.y - (rad.y - iy), rad.x * 2.0f, (rad.y - iy) * 2.0f), colour);
			fill(RectangleF(center.x - (rad.x - ix), center.y - rad.y, (rad.x - ix) * 2.0f, rad.y * 2.0f), colour);
			return;
		}
		const int bands = std::clamp(static_cast<int>(std::ceil(rad.y / step)), 2, 5);
		const float band_h = rad.y / static_cast<float>(bands);
		for (int band = -bands; band < bands; ++band)
		{
			const float y = (static_cast<float>(band) + 0.5f) * band_h;
			const float ratio = y / rad.y;
			if (ratio * ratio >= 1.0f) { continue; }
			const float half = rad.x * std::sqrt(1.0f - ratio * ratio);
			fill(RectangleF(center.x - half, center.y - static_cast<float>(band + 1) * band_h,
				half * 2.0f, band_h + 0.5f), colour);
		}
	};
	const auto splat_in = [&](const RectangleF& margin, const Vector2F& center, float r, const Colour& col)
	{
		const float reach_x = r * 1.50f + 4.0f;
		const float reach_top = r * 1.50f + 4.0f;
		const float reach_bottom = r * 1.70f + 4.0f;
		const RectangleF bounds(center.x - reach_x, center.y - reach_top,
			reach_x * 2.0f, reach_top + reach_bottom);
		if (!rect_fits_within(bounds, margin) || rects_overlap(bounds, corner_guard)) { return; }
		const float step = std::max(10.0f, r * 0.20f);
		const Colour ink = this->art_->ink;
		const Colour shine(col.r + (1.0f - col.r) * 0.42f,
			col.g + (1.0f - col.g) * 0.42f, col.b + (1.0f - col.b) * 0.42f, 1.0f);
		const std::array<Vector2F, 6> sats{ {
			{ -1.15f, -0.55f }, { 1.12f, -0.45f }, { -0.82f, 1.05f },
			{ 0.95f, 0.85f }, { 0.18f, -1.22f }, { -1.25f, 0.35f }
		} };
		const auto mass = [&](const Colour& tint, float pad)
		{
			blob(center, Vector2F(r * 0.88f + pad, r * 0.78f + pad), step, tint);
			blob(center + Vector2F(r * 0.32f, -r * 0.24f), Vector2F(r * 0.48f + pad, r * 0.42f + pad), step, tint);
			blob(center + Vector2F(-r * 0.34f, r * 0.22f), Vector2F(r * 0.42f + pad, r * 0.46f + pad), step, tint);
			const float dw = std::max(8.0f, r * 0.20f) + pad * 2.0f;
			fill(RectangleF(center.x - dw * 0.5f, center.y + r * 0.4f, dw, r * 0.95f), tint);
			blob(center + Vector2F(0.0f, r * 1.35f), Vector2F(dw * 0.62f, dw * 0.68f), step, tint);
			for (std::size_t i = 0; i < sats.size(); ++i)
			{
				const float sr = r * (0.14f + 0.04f * static_cast<float>(i % 3)) + pad;
				blob(center + sats[i] * r, Vector2F(sr, sr), step, tint);
			}
		};
		mass(ink, 4.0f);
		mass(col, 0.0f);
		blob(center + Vector2F(-r * 0.28f, -r * 0.22f), Vector2F(r * 0.18f, r * 0.11f), step, shine);
	};

	const Colour ink = this->art_->ink;
	const Colour primary_a = this->accent_a_;
	const Colour primary_b = this->accent_b_;
	const Colour gold = this->accent_gold_;
	const Colour azure = this->accent_azure_;
	const TeamColour purple_gold = team_palette.fixed_pair(TeamColourPair::purple_gold).colours;
	const TeamColour red_azure = team_palette.fixed_pair(TeamColourPair::red_azure).colours;
	const TeamColour pink_green = team_palette.fixed_pair(TeamColourPair::pink_green).colours;
	const TeamColour magenta_forest = team_palette.fixed_pair(TeamColourPair::magenta_forest).colours;
	const Colour pink = pink_green.team_a;
	const Colour purple = purple_gold.team_a;
	const Colour red = red_azure.team_a;
	const Colour green = pink_green.team_b;
	const Colour magenta = magenta_forest.team_a;
	const Colour forest = magenta_forest.team_b;

	// 1. Subtle MS-Paint drafting grid across outer canvas margins (leaving the
	// top-left 48x48 corner untouched for MenuPage alpha checks).
	const Colour grid(0.0f, 0.0f, 0.0f, 0.055f);
	for (float gx = 48.0f; gx + 2.0f <= left_margin; gx += 48.0f)
	{
		fill(RectangleF(gx, 0.0f, 2.0f, usable_h), grid);
	}
	for (float gx = std::ceil(right_edge / 48.0f) * 48.0f; gx + 2.0f <= area.width; gx += 48.0f)
	{
		if (gx < right_edge) { continue; }
		fill(RectangleF(gx, 0.0f, 2.0f, usable_h), grid);
	}
	for (float gy = 48.0f; gy + 2.0f <= usable_h; gy += 48.0f)
	{
		fill(RectangleF(0.0f, gy, left_margin, 2.0f), grid);
		fill(RectangleF(right_edge, gy, right_margin, 2.0f), grid);
	}

	// 2. Bold MS-Paint splatter clusters in the left and right margins, omitted
	// whenever paper_rect_ or footer_y_ leaves insufficient room.
	const float left_mid = left_margin * 0.5f;
	const float right_mid = right_edge + right_margin * 0.5f;
	splat_in(left_margin_rect, Vector2F(left_mid - 18.0f, usable_h - 795.0f), 64.0f, primary_a);
	splat_in(left_margin_rect, Vector2F(left_mid + 78.0f, usable_h - 615.0f), 40.0f, gold);
	splat_in(left_margin_rect, Vector2F(left_mid - 54.0f, usable_h - 490.0f), 48.0f, pink);
	splat_in(right_margin_rect, Vector2F(right_mid + 15.0f, usable_h - 785.0f), 66.0f, primary_b);
	splat_in(right_margin_rect, Vector2F(right_mid - 82.0f, usable_h - 600.0f), 42.0f, purple);
	splat_in(right_margin_rect, Vector2F(right_mid + 52.0f, usable_h - 465.0f), 46.0f, azure);

	// 3. Chunky dripping painted ledges holding animated box-head painters.
	this->ledge_y_ = usable_h - ledge_footer_offset;
	this->left_ledge_x_ = (left_margin - ledge_width) * 0.5f;
	this->right_ledge_x_ = right_edge + (right_margin - ledge_width) * 0.5f;
	this->show_left_painter_ = left_margin >= ledge_width + 48.0f &&
		this->ledge_y_ >= 220.0f && this->ledge_y_ + 68.0f <= usable_h;
	this->show_right_painter_ = right_margin >= ledge_width + 48.0f &&
		this->ledge_y_ >= 220.0f && this->ledge_y_ + 68.0f <= usable_h;
	const Colour ledge_body = blend_colour(this->art_->focus_fill, this->art_->disabled_ink, 0.14f);
	const auto draw_ledge = [&](float x, float y, float w, const Colour& col)
	{
		fill(RectangleF(x - 4.0f, y - 4.0f, w + 8.0f, 40.0f), ink);
		fill(RectangleF(x, y, w, 32.0f), ledge_body);
		fill(RectangleF(x - 4.0f, y - 14.0f, w + 8.0f, 22.0f), ink);
		fill(RectangleF(x, y - 10.0f, w, 20.0f), col);
		constexpr std::array<std::pair<float, float>, 4> ldrips{ {
			{ 0.16f, 44.0f }, { 0.42f, 28.0f }, { 0.68f, 54.0f }, { 0.86f, 32.0f }
		} };
		for (const auto& [frac, len] : ldrips)
		{
			const float cx = x + w * frac;
			fill(RectangleF(cx - 7.0f, y + 10.0f, 14.0f, len + 4.0f), ink);
			fill(RectangleF(cx - 5.0f, y + 6.0f, 10.0f, len + 4.0f), col);
		}
	};
	if (this->show_left_painter_)
	{
		draw_ledge(this->left_ledge_x_, this->ledge_y_, ledge_width, primary_a);
	}
	if (this->show_right_painter_)
	{
		draw_ledge(this->right_ledge_x_, this->ledge_y_, ledge_width, primary_b);
	}

	// 4. Floating MS-Paint 16-swatch palette dock (right margin) and matching
	// active-colour foreground/background swatch dock (left margin).
	const float sw = 22.0f;
	const float gap = 5.0f;
	const float tray_w = 8.0f * sw + 7.0f * gap + 18.0f;
	const float tray_h = 2.0f * sw + gap + 18.0f;
	const float tray_y = usable_h - 108.0f;
	const bool right_tray_fits = right_margin >= tray_w + 16.0f &&
		tray_y >= (this->show_right_painter_ ? this->ledge_y_ + 72.0f : corner_guard_size) &&
		tray_y + tray_h + 5.0f <= usable_h;
	const bool left_tray_fits = left_margin >= tray_w + 16.0f &&
		tray_y >= (this->show_left_painter_ ? this->ledge_y_ + 72.0f : corner_guard_size) &&
		tray_y + tray_h + 5.0f <= usable_h;

	if (right_tray_fits)
	{
		const std::array<Colour, 15> swatches{ {
			ink, this->art_->disabled_ink, red,
			primary_b, gold, forest, azure, primary_a, purple, pink,
			this->art_->paper, this->art_->focus_fill,
			green, magenta, blend_colour(purple, this->art_->paper, 0.45f)
		} };
		const float tray_x = right_edge + std::round((right_margin - tray_w) * 0.5f);
		const Colour vacant_fill = blend_colour(this->art_->paper, Colour::white, 0.6f);
		fill(RectangleF(tray_x + 5.0f, tray_y + 5.0f, tray_w, tray_h), this->art_->shade);
		fill(RectangleF(tray_x, tray_y, tray_w, tray_h), ink);
		fill(RectangleF(tray_x + 3.0f, tray_y + 3.0f, tray_w - 6.0f, tray_h - 6.0f), this->art_->paper);
		for (int i = 0; i < 16; ++i)
		{
			const float sx = tray_x + 9.0f + static_cast<float>(i % 8) * (sw + gap);
			const float sy = tray_y + 9.0f + static_cast<float>(i / 8) * (sw + gap);
			if (i < 15)
			{
				fill(RectangleF(sx - 2.0f, sy - 2.0f, sw + 4.0f, sw + 4.0f), ink);
				fill(RectangleF(sx, sy, sw, sw), swatches[static_cast<std::size_t>(i)]);
			}
			else
			{
				fill(RectangleF(sx, sy, sw, sw), vacant_fill);
				for (float d = 0.0f; d < sw; d += 6.0f)
				{
					fill(RectangleF(sx + d, sy, 3.0f, 2.0f), ink);
					fill(RectangleF(sx + d, sy + sw - 2.0f, 3.0f, 2.0f), ink);
					fill(RectangleF(sx, sy + d, 2.0f, 3.0f), ink);
					fill(RectangleF(sx + sw - 2.0f, sy + d, 2.0f, 3.0f), ink);
				}
			}
		}
	}
	if (left_tray_fits)
	{
		const float lx = std::round((left_margin - tray_w) * 0.5f);
		fill(RectangleF(lx + 5.0f, tray_y + 5.0f, tray_w, tray_h), this->art_->shade);
		fill(RectangleF(lx, tray_y, tray_w, tray_h), ink);
		fill(RectangleF(lx + 3.0f, tray_y + 3.0f, tray_w - 6.0f, tray_h - 6.0f), this->art_->paper);
		fill(RectangleF(lx + 40.0f, tray_y + 26.0f, 34.0f, 34.0f), ink);
		fill(RectangleF(lx + 43.0f, tray_y + 29.0f, 28.0f, 28.0f), primary_b);
		fill(RectangleF(lx + 18.0f, tray_y + 12.0f, 34.0f, 34.0f), ink);
		fill(RectangleF(lx + 21.0f, tray_y + 15.0f, 28.0f, 28.0f), primary_a);
		for (int s = 0; s < 4; ++s)
		{
			const float r = 4.0f + static_cast<float>(s) * 2.8f;
			const float cx = lx + 104.0f + static_cast<float>(s) * 32.0f;
			const float cy = tray_y + tray_h * 0.5f;
			blob(Vector2F(cx, cy), Vector2F(r + 2.0f), 8.0f, ink);
			blob(Vector2F(cx, cy), Vector2F(r), 8.0f, s % 2 == 0 ? primary_a : primary_b);
		}
	}
}

MenuPaperPaintTrim::MenuPaperPaintTrim(const RectangleF& paper_rect, const MenuStyle* style,
	const MenuPaperArtPresentation* art, const TeamPalettePresentation* team_palette,
	const RectangleF& content_bounds, RenderResources* resources) :
	UiTexture("menu_paper_trim", style->sprite_sheet, style->fill_frame, paper_rect, resources),
	paper_rect_(paper_rect), content_bounds_(content_bounds), art_(art)
{
	if (art == nullptr || team_palette == nullptr)
	{
		throw std::invalid_argument("MenuPaperPaintTrim requires art and team palette data.");
	}
	const TeamColour primary = team_palette->fixed_pair(TeamColourPair::blue_orange).colours;
	this->accent_a_ = primary.team_a;
	this->accent_b_ = primary.team_b;
}

void MenuPaperPaintTrim::draw(DrawList& list) const
{
	if (this->hidden()) { return; }
	const SpriteSheet* sheet = this->sprite_sheet();
	const SpriteSheet::frame_handle px = this->frame();
	const auto fill = [&](const RectangleF& rect, const Colour& colour)
	{
		if (!(rect.width > 0.0f && rect.height > 0.0f)) { return; }
		sheet->draw(list, px, rect, CrudeDrawing::premultiplied(colour));
	};
	const float pen = this->art_->keyline_width;
	const float shadow = this->art_->shadow_offset;
	const Colour ink = this->art_->ink;

	const RectangleF face(this->paper_rect_.x, this->paper_rect_.y,
		this->paper_rect_.width - shadow, this->paper_rect_.height - shadow);
	const float bx = face.x + pen;
	const float by = face.y + pen;
	const float bw = face.width - pen * 2.0f;
	const float content_limit = this->content_bounds_.width > 0.0f && this->content_bounds_.height > 0.0f
		? (this->content_bounds_.y - 4.0f) : (face.bottom() - pen);
	const float bh = std::min(18.0f, std::max(0.0f,
		std::min(face.bottom() - pen, content_limit) - by - pen));

	if (bw > 0.0f && bh >= 4.0f)
	{
		// Split team A | team B MS-Paint header ribbon along the top of the paper card.
		fill(RectangleF(bx, by, bw * 0.5f, bh), this->accent_a_);
		fill(RectangleF(bx + bw * 0.5f, by, bw * 0.5f, bh), this->accent_b_);
		fill(RectangleF(bx + bw * 0.5f - pen * 0.5f, by, pen, bh), ink);
		fill(RectangleF(bx, by + bh, bw, pen), ink);

		// Corner drips strictly inside the outer corners and clear of page copy.
		struct CornerDrip { float offset; float w; float len; bool right; };
		constexpr std::array<CornerDrip, 8> drips{ {
			{ 34.0f, 14.0f, 52.0f, false }, { 64.0f, 10.0f, 28.0f, false },
			{ 98.0f, 15.0f, 64.0f, false }, { 134.0f, 10.0f, 34.0f, false },
			{ 134.0f, 11.0f, 30.0f, true }, { 98.0f, 15.0f, 62.0f, true },
			{ 64.0f, 10.0f, 34.0f, true },  { 34.0f, 14.0f, 50.0f, true },
		} };
		RectangleF guarded_content = this->content_bounds_;
		if (guarded_content.width > 0.0f && guarded_content.height > 0.0f)
		{
			guarded_content.inflate(Vector2F(4.0f, 4.0f));
		}
		const float mid_x = bx + bw * 0.5f;
		for (const CornerDrip& d : drips)
		{
			const float cx = d.right ? (bx + bw - d.offset) : (bx + d.offset);
			const RectangleF drip_rect(cx - d.w * 0.5f - 2.0f, by + bh,
				d.w + 4.0f, d.len + 4.0f);
			const bool own_half = d.right ? (drip_rect.left() > mid_x && drip_rect.right() <= bx + bw)
				: (drip_rect.left() >= bx && drip_rect.right() < mid_x);
			if (!own_half || drip_rect.bottom() > face.bottom() - pen) { continue; }
			if (guarded_content.width > 0.0f && guarded_content.height > 0.0f &&
				rects_overlap(drip_rect, guarded_content))
			{
				continue;
			}
			const Colour col = d.right ? this->accent_b_ : this->accent_a_;
			draw_menu_paint_drip(fill, cx, by + bh, d.w, d.len, 3.0f, ink, col);
		}
	}

	// Classic MS-Paint white square resize handles on the 4 corners of the paper card.
	const float hs = 12.0f;
	if (face.width > hs && face.height > hs)
	{
		for (const Vector2F& corner : {
			Vector2F(face.x, face.y), Vector2F(face.right(), face.y),
			Vector2F(face.x, face.bottom()), Vector2F(face.right(), face.bottom()) })
		{
			fill(RectangleF(corner.x - hs * 0.5f, corner.y - hs * 0.5f, hs, hs), ink);
			fill(RectangleF(corner.x - hs * 0.5f + 2.0f, corner.y - hs * 0.5f + 2.0f,
				hs - 4.0f, hs - 4.0f), Colour::white);
		}
	}
}
