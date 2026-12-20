#include "game/pch.h"
#include "game/states/main_menu/menu_paint_backdrop.h"
#include "game/states/menu_panel.h"
#include "game/config/presentation/menu_geometry.h"
#include "game/objects/terrain/crude_drawing.h"
#include <array>
#include <cmath>

using namespace labrador;

MenuPaintBackdrop::MenuPaintBackdrop(const RectangleF& paper_rect, float footer_y,
	const MenuStyle* style, const MenuPaperArtPresentation* art,
	const PlaySettings* settings, RenderResources* resources) :
	UiTexture("menu_paint_backdrop", style->sprite_sheet, style->fill_frame,
		menu_geometry::design_area(), resources),
	paper_rect_(paper_rect), footer_y_(footer_y), art_(art), settings_(settings),
	resources_(resources)
{
	try
	{
		this->painter_sheet_ = resources->resolve_sprite_sheet("painter");
		const SpriteSheet* ps = resources->sprite_sheet(this->painter_sheet_);
		this->run_strip_ = ps->resolve_animation_strip("run");
		this->run_paint_strip_ = ps->resolve_animation_strip("run_paint");
		this->has_painter_ = true;
	}
	catch (const std::exception&) { this->has_painter_ = false; }
	try
	{
		this->weapon_sheet_ = resources->resolve_sprite_sheet("weapon_paint");
		const SpriteSheet* ws = resources->sprite_sheet(this->weapon_sheet_);
		this->sprayer_frame_ = ws->resolve_sprite_frame("sprayer");
		this->sprayer_paint_frame_ = ws->resolve_sprite_frame("sprayer_paint");
		this->bucket_frame_ = ws->resolve_sprite_frame("bucket");
		this->bucket_paint_frame_ = ws->resolve_sprite_frame("bucket_paint");
		this->has_weapons_ = true;
	}
	catch (const std::exception&) { this->has_weapons_ = false; }
	this->build_static_quads();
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

	const Colour ink = CrudeDrawing::premultiplied(this->art_->ink);
	const Colour blue = CrudeDrawing::premultiplied(menu_accent_blue);
	const Colour orange = CrudeDrawing::premultiplied(menu_accent_orange);
	const Colour gold = CrudeDrawing::premultiplied(Colour(1.000f, 0.761f, 0.039f, 1.0f));
	const Colour azure = CrudeDrawing::premultiplied(Colour(0.118f, 0.565f, 1.000f, 1.0f));
	const auto draw_dot = [&](float cx, float cy, float r, const Colour& premul)
	{
		const float inset = std::max(2.0f, r * 0.30f);
		sheet->draw(list, px, RectangleF(cx - r, cy - (r - inset), r * 2.0f, (r - inset) * 2.0f), premul);
		sheet->draw(list, px, RectangleF(cx - (r - inset), cy - r, (r - inset) * 2.0f, r * 2.0f), premul);
	};

	// 4. Lively animated box-head painters + arcing paint blobs (respects reduce_effects).
	const bool reduced = this->settings_ != nullptr && this->settings_->reduce_effects;
	const float t = reduced ? 0.0f : this->time_;
	const float bob_l = reduced ? 0.0f : std::abs(std::sin(t * 5.2f)) * 14.0f;
	const float bob_r = reduced ? 0.0f : std::abs(std::sin(t * 5.2f + 1.4f)) * 14.0f;

	// Arcing chunky paint blobs fired into the upper margin space.
	for (int i = 0; i < 4; ++i)
	{
		const float phase = std::fmod(t * 0.95f + static_cast<float>(i) * 0.25f, 1.0f);
		const float lx = 215.0f + (reduced ? static_cast<float>(i) * 18.0f : phase * 68.0f);
		const float ly = 640.0f - (reduced ? static_cast<float>(i) * 42.0f : phase * 220.0f - phase * phase * 110.0f);
		const float br = 11.0f - phase * 4.0f;
		draw_dot(lx, ly, br + 3.0f, ink);
		draw_dot(lx, ly, br, i % 2 == 0 ? blue : azure);

		const float rx = 1705.0f - (reduced ? static_cast<float>(i) * 18.0f : phase * 68.0f);
		const float ry = 635.0f - (reduced ? static_cast<float>(i) * 40.0f : phase * 210.0f - phase * phase * 105.0f);
		draw_dot(rx, ry, br + 3.0f, ink);
		draw_dot(rx, ry, br, i % 2 == 0 ? orange : gold);
	}

	if (this->has_painter_)
	{
		const SpriteSheet* ps = this->resources_->sprite_sheet(this->painter_sheet_);
		const AnimationStrip& body_strip = ps->animation_strip(this->run_strip_);
		const AnimationStrip& paint_strip = ps->animation_strip(this->run_paint_strip_);
		if (body_strip.frame_count() > 0 && paint_strip.frame_count() > 0)
		{
			const int frame_l = reduced ? 0 : static_cast<int>(t * 10.0f) % body_strip.frame_count();
			const int frame_r = reduced ? 1 % body_strip.frame_count() :
				(static_cast<int>(t * 10.0f) + 2) % body_strip.frame_count();
			const int paint_l = frame_l % paint_strip.frame_count();
			const int paint_r = frame_r % paint_strip.frame_count();

			const RectangleF left_rect(96.0f, 594.0f - bob_l, 92.0f, 162.0f);
			ps->draw(list, body_strip.frame_rect(frame_l), left_rect, Colour::white,
				0.0f, Vector2F::zero, SpriteFlip::none, 0.0f);
			ps->draw(list, paint_strip.frame_rect(paint_l), left_rect, blue,
				0.0f, Vector2F::zero, SpriteFlip::none, 0.0f);

			const RectangleF right_rect(1732.0f, 594.0f - bob_r, 92.0f, 162.0f);
			ps->draw(list, body_strip.frame_rect(frame_r), right_rect, Colour::white,
				0.0f, Vector2F::zero, SpriteFlip::horizontal, 0.0f);
			ps->draw(list, paint_strip.frame_rect(paint_r), right_rect, orange,
				0.0f, Vector2F::zero, SpriteFlip::horizontal, 0.0f);
		}

		if (this->has_weapons_)
		{
			const SpriteSheet* ws = this->resources_->sprite_sheet(this->weapon_sheet_);
			const RectangleF gun_l(158.0f, 654.0f - bob_l, 96.0f, 44.0f);
			ws->draw(list, this->sprayer_frame_, gun_l, Colour::white, -0.35f,
				Vector2F::zero, SpriteFlip::none, 0.0f);
			ws->draw(list, this->sprayer_paint_frame_, gun_l, blue, -0.35f,
				Vector2F::zero, SpriteFlip::none, 0.0f);

			const RectangleF gun_r(1666.0f, 646.0f - bob_r, 82.0f, 78.0f);
			ws->draw(list, this->bucket_frame_, gun_r, Colour::white, 0.25f,
				Vector2F::zero, SpriteFlip::horizontal, 0.0f);
			ws->draw(list, this->bucket_paint_frame_, gun_r, orange, 0.25f,
				Vector2F::zero, SpriteFlip::horizontal, 0.0f);
		}
	}
}

void MenuPaintBackdrop::build_static_quads()
{
	this->static_quads_.reserve(640);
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
	const auto splat = [&](const Vector2F& center, float r, const Colour& col)
	{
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
			// Hanging drip tail.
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

	const RectangleF area = menu_geometry::design_area();
	const Colour ink = this->art_->ink;
	const Colour blue = menu_accent_blue;
	const Colour orange = menu_accent_orange;
	const Colour gold(1.000f, 0.761f, 0.039f, 1.0f);
	const Colour pink(1.000f, 0.000f, 0.498f, 1.0f);
	const Colour purple(0.482f, 0.122f, 0.635f, 1.0f);
	const Colour forest(0.149f, 0.600f, 0.000f, 1.0f);
	const Colour azure(0.118f, 0.565f, 1.000f, 1.0f);

	// 1. Subtle MS-Paint drafting grid across outer canvas margins.
	const Colour grid(0.0f, 0.0f, 0.0f, 0.055f);
	for (float gx = 48.0f; gx < area.width; gx += 48.0f)
	{
		if (gx > this->paper_rect_.x && gx < this->paper_rect_.right()) { continue; }
		fill(RectangleF(gx, 0.0f, 2.0f, this->footer_y_), grid);
	}
	for (float gy = 48.0f; gy < this->footer_y_; gy += 48.0f)
	{
		fill(RectangleF(0.0f, gy, this->paper_rect_.x, 2.0f), grid);
		fill(RectangleF(this->paper_rect_.right(), gy,
			area.width - this->paper_rect_.right(), 2.0f), grid);
	}

	// 2. Bold MS-Paint splatter clusters in the left and right margins.
	splat(Vector2F(132.0f, 165.0f), 64.0f, blue);
	splat(Vector2F(228.0f, 345.0f), 40.0f, gold);
	splat(Vector2F(96.0f, 470.0f), 48.0f, pink);
	splat(Vector2F(1785.0f, 175.0f), 66.0f, orange);
	splat(Vector2F(1688.0f, 360.0f), 42.0f, purple);
	splat(Vector2F(1822.0f, 495.0f), 46.0f, azure);

	// 3. Chunky dripping painted ledges holding animated box-head painters.
	const auto draw_ledge = [&](float x, float y, float w, const Colour& col)
	{
		fill(RectangleF(x - 4.0f, y - 4.0f, w + 8.0f, 40.0f), ink);
		fill(RectangleF(x, y, w, 32.0f), Colour(0.78f, 0.77f, 0.73f, 1.0f));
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
	draw_ledge(36.0f, 756.0f, 228.0f, blue);
	draw_ledge(1656.0f, 756.0f, 228.0f, orange);

	// 5. Vibrant floating MS-Paint 16-swatch palette dock (right margin,
	// above the footer scrim so all 15 swatches + vacant dashed Slot 16 pop!)
	// and matching Paint.exe mini colour-mixer tray (left margin).
	{
		const std::array<Colour, 15> swatches{ {
			ink, Colour(0.45f, 0.46f, 0.50f, 1.0f), Colour(0.88f, 0.12f, 0.10f, 1.0f),
			orange, gold, forest, azure, blue, purple, pink,
			Colour(0.95f, 0.95f, 0.93f, 1.0f), Colour(0.72f, 0.72f, 0.68f, 1.0f),
			Colour(0.98f, 0.44f, 0.54f, 1.0f), Colour(0.46f, 0.93f, 0.84f, 1.0f),
			Colour(0.68f, 0.52f, 0.92f, 1.0f)
		} };
		const float sw = 22.0f;
		const float gap = 5.0f;
		const float tray_w = 8.0f * sw + 7.0f * gap + 18.0f;
		const float tray_h = 2.0f * sw + gap + 18.0f;
		const float tray_x = 1656.0f;
		const float tray_y = 852.0f;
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
				fill(RectangleF(sx, sy, sw, sw), Colour(0.96f, 0.96f, 0.93f, 1.0f));
				for (float d = 0.0f; d < sw; d += 6.0f)
				{
					fill(RectangleF(sx + d, sy, 3.0f, 2.0f), ink);
					fill(RectangleF(sx + d, sy + sw - 2.0f, 3.0f, 2.0f), ink);
					fill(RectangleF(sx, sy + d, 2.0f, 3.0f), ink);
					fill(RectangleF(sx + sw - 2.0f, sy + d, 2.0f, 3.0f), ink);
				}
			}
		}
		// Matching Paint.exe active-colour foreground/background swatch dock on the left margin.
		const float lx = 36.0f;
		const float ly = 852.0f;
		fill(RectangleF(lx + 5.0f, ly + 5.0f, tray_w, tray_h), this->art_->shade);
		fill(RectangleF(lx, ly, tray_w, tray_h), ink);
		fill(RectangleF(lx + 3.0f, ly + 3.0f, tray_w - 6.0f, tray_h - 6.0f), this->art_->paper);
		fill(RectangleF(lx + 40.0f, ly + 26.0f, 34.0f, 34.0f), ink);
		fill(RectangleF(lx + 43.0f, ly + 29.0f, 28.0f, 28.0f), orange);
		fill(RectangleF(lx + 18.0f, ly + 12.0f, 34.0f, 34.0f), ink);
		fill(RectangleF(lx + 21.0f, ly + 15.0f, 28.0f, 28.0f), blue);
		for (int s = 0; s < 4; ++s)
		{
			const float r = 4.0f + static_cast<float>(s) * 2.8f;
			const float cx = lx + 104.0f + static_cast<float>(s) * 32.0f;
			const float cy = ly + tray_h * 0.5f;
			blob(Vector2F(cx, cy), Vector2F(r + 2.0f), 8.0f, ink);
			blob(Vector2F(cx, cy), Vector2F(r), 8.0f, s % 2 == 0 ? blue : orange);
		}
	}

	// Classic dark footer backing under prompt_bar so prompt text pops cleanly.
	const float bar_h = area.height - this->footer_y_;
	fill(RectangleF(0.0f, this->footer_y_, area.width, bar_h), Colour(0.145f, 0.160f, 0.195f, 1.0f));
	fill(RectangleF(0.0f, this->footer_y_, area.width, 4.0f), ink);
}

MenuPaperPaintTrim::MenuPaperPaintTrim(const RectangleF& paper_rect, const MenuStyle* style,
	const MenuPaperArtPresentation* art, RenderResources* resources) :
	UiTexture("menu_paper_trim", style->sprite_sheet, style->fill_frame, paper_rect, resources),
	paper_rect_(paper_rect), art_(art)
{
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
	const Colour blue = menu_accent_blue;
	const Colour orange = menu_accent_orange;

	const RectangleF face(this->paper_rect_.x, this->paper_rect_.y,
		this->paper_rect_.width - shadow, this->paper_rect_.height - shadow);
	const float bx = face.x + pen;
	const float by = face.y + pen;
	const float bw = face.width - pen * 2.0f;
	const float bh = 18.0f;

	// Split Blue | Orange MS-Paint header ribbon along the top of the paper card.
	fill(RectangleF(bx, by, bw * 0.5f, bh), blue);
	fill(RectangleF(bx + bw * 0.5f, by, bw * 0.5f, bh), orange);
	fill(RectangleF(bx + bw * 0.5f - pen * 0.5f, by, pen, bh), ink);
	fill(RectangleF(bx, by + bh, bw, pen), ink);

	// Corner drips strictly inside the outer corners (clear of wordmark & headings).
	struct CornerDrip { float offset; float w; float len; bool right; };
	constexpr std::array<CornerDrip, 8> drips{ {
		{ 34.0f, 14.0f, 52.0f, false }, { 64.0f, 10.0f, 28.0f, false },
		{ 98.0f, 15.0f, 64.0f, false }, { 134.0f, 10.0f, 34.0f, false },
		{ 134.0f, 11.0f, 30.0f, true }, { 98.0f, 15.0f, 62.0f, true },
		{ 64.0f, 10.0f, 34.0f, true },  { 34.0f, 14.0f, 50.0f, true },
	} };
	for (const CornerDrip& d : drips)
	{
		const float cx = d.right ? (bx + bw - d.offset) : (bx + d.offset);
		const Colour col = d.right ? orange : blue;
		draw_menu_paint_drip(fill, cx, by + bh, d.w, d.len, 3.0f, ink, col);
	}

	// Classic MS-Paint white square resize handles on the 4 corners of the paper card.
	const float hs = 12.0f;
	for (const Vector2F& corner : {
		Vector2F(face.x, face.y), Vector2F(face.right(), face.y),
		Vector2F(face.x, face.bottom()), Vector2F(face.right(), face.bottom()) })
	{
		fill(RectangleF(corner.x - hs * 0.5f, corner.y - hs * 0.5f, hs, hs), ink);
		fill(RectangleF(corner.x - hs * 0.5f + 2.0f, corner.y - hs * 0.5f + 2.0f,
			hs - 4.0f, hs - 4.0f), Colour::white);
	}
}
