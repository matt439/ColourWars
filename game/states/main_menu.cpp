#include "game/pch.h"
#include "game/states/main_menu.h"
#include "game/states/match_start.h"
#include "game/states/end_menu.h"
#include "game/objects/crude_drawing.h"
#include <array>
#include <cmath>

using namespace labrador;

namespace
{
	// Vivid MS-Paint canvas decoration framing Title and Home: chunky
	// keylined splatters, animated box-head painters on dripping paint ledges
	// in the side margins, and a dark Paint.exe status bar + 16-swatch palette
	// tray along the bottom so prompt_bar text stays razor-sharp.
	class MenuPaintBackdrop final : public UiTexture
	{
	public:
		MenuPaintBackdrop(const RectangleF& paper_rect, float footer_y,
			const MenuStyle* style, const MenuPaperArtPresentation* art,
			const PlaySettings* settings, RenderResources* resources, bool is_title) :
			UiTexture("menu_paint_backdrop", style->sprite_sheet, style->fill_frame,
				menu_geometry::design_area(), resources),
			paper_rect_(paper_rect), footer_y_(footer_y), art_(art), settings_(settings),
			resources_(resources), is_title_(is_title)
		{
			try
			{
				this->painter_sheet_ = resources->resolve_sprite_sheet("painter");
				const SpriteSheet* ps = resources->sprite_sheet(this->painter_sheet_);
				this->run_strip_ = ps->resolve_animation_strip("run");
				this->run_paint_strip_ = ps->resolve_animation_strip("run_paint");
				this->has_painter_ = true;
			}
			catch (...) { this->has_painter_ = false; }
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
			catch (...) { this->has_weapons_ = false; }
			this->build_static_quads();
		}

		void set_time(float seconds) noexcept { this->time_ = seconds; }

		void draw(DrawList& list) const override
		{
			if (this->hidden()) { return; }
			const SpriteSheet* sheet = this->sprite_sheet();
			const SpriteSheet::frame_handle px = this->frame();
			for (const CachedQuad& q : this->static_quads_)
			{
				sheet->draw(list, px, q.rect, q.colour);
			}

			const Colour ink = CrudeDrawing::premultiplied(this->art_->ink);
			const Colour blue = CrudeDrawing::premultiplied(Colour(0.024f, 0.204f, 0.800f, 1.0f));
			const Colour orange = CrudeDrawing::premultiplied(Colour(1.000f, 0.498f, 0.000f, 1.0f));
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
				const int frame_l = reduced ? 0 : static_cast<int>(t * 10.0f) % std::max(1, body_strip.frame_count());
				const int frame_r = reduced ? 1 % std::max(1, body_strip.frame_count()) :
					(static_cast<int>(t * 10.0f) + 2) % std::max(1, body_strip.frame_count());

				const RectangleF left_rect(96.0f, 594.0f - bob_l, 92.0f, 162.0f);
				ps->draw(list, body_strip.frame_rect(frame_l), left_rect, Colour::white,
					0.0f, Vector2F::zero, SpriteFlip::none, 0.0f);
				ps->draw(list, paint_strip.frame_rect(frame_l), left_rect, blue,
					0.0f, Vector2F::zero, SpriteFlip::none, 0.0f);

				const RectangleF right_rect(1732.0f, 594.0f - bob_r, 92.0f, 162.0f);
				ps->draw(list, body_strip.frame_rect(frame_r), right_rect, Colour::white,
					0.0f, Vector2F::zero, SpriteFlip::horizontal, 0.0f);
				ps->draw(list, paint_strip.frame_rect(frame_r), right_rect, orange,
					0.0f, Vector2F::zero, SpriteFlip::horizontal, 0.0f);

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
			(void)this->is_title_;
		}

	private:
		struct CachedQuad
		{
			RectangleF rect;
			Colour colour;
		};

		void build_static_quads()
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
			const Colour blue(0.024f, 0.204f, 0.800f, 1.0f);
			const Colour orange(1.000f, 0.498f, 0.000f, 1.0f);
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

		RectangleF paper_rect_;
		float footer_y_ = 960.0f;
		const MenuPaperArtPresentation* art_ = nullptr;
		const PlaySettings* settings_ = nullptr;
		RenderResources* resources_ = nullptr;
		bool is_title_ = false;
		float time_ = 0.0f;
		std::vector<CachedQuad> static_quads_;

		bool has_painter_ = false;
		RenderResources::SpriteSheetHandle painter_sheet_;
		SpriteSheet::strip_handle run_strip_;
		SpriteSheet::strip_handle run_paint_strip_;

		bool has_weapons_ = false;
		RenderResources::SpriteSheetHandle weapon_sheet_;
		SpriteSheet::frame_handle sprayer_frame_;
		SpriteSheet::frame_handle sprayer_paint_frame_;
		SpriteSheet::frame_handle bucket_frame_;
		SpriteSheet::frame_handle bucket_paint_frame_;
	};

	// Celebratory Paint.exe top paint bar & corner drips hugging the central
	// paper card edges (kept strictly clear of all Title and Home copy).
	class MenuPaperPaintTrim final : public UiTexture
	{
	public:
		MenuPaperPaintTrim(const RectangleF& paper_rect, const MenuStyle* style,
			const MenuPaperArtPresentation* art, RenderResources* resources, bool is_title) :
			UiTexture("menu_paper_trim", style->sprite_sheet, style->fill_frame, paper_rect, resources),
			paper_rect_(paper_rect), art_(art), is_title_(is_title)
		{
		}

		void draw(DrawList& list) const override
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
			const Colour blue(0.024f, 0.204f, 0.800f, 1.0f);
			const Colour orange(1.000f, 0.498f, 0.000f, 1.0f);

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
				const float top = by + bh;
				const float stem_w = std::max(5.0f, d.w - 3.0f);
				fill(RectangleF(cx - stem_w * 0.5f - 2.0f, top, stem_w + 4.0f, d.len - d.w + 4.0f), ink);
				fill(RectangleF(cx - d.w * 0.5f - 2.0f, top + d.len - d.w + 2.0f, d.w + 4.0f, d.w - 2.0f), ink);
				fill(RectangleF(cx - d.w * 0.5f, top + d.len - d.w, d.w, d.w + 2.0f), ink);
				fill(RectangleF(cx - stem_w * 0.5f, top - 3.0f, stem_w, d.len - d.w + 5.0f), col);
				fill(RectangleF(cx - d.w * 0.5f, top + d.len - d.w + 2.0f, d.w, d.w - 2.0f), col);
				fill(RectangleF(cx - d.w * 0.5f + 2.0f, top + d.len - d.w, std::max(2.0f, d.w - 4.0f), d.w), col);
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
			(void)this->is_title_;
		}

	private:
		RectangleF paper_rect_;
		const MenuPaperArtPresentation* art_ = nullptr;
		bool is_title_ = false;
	};
}

MainMenuPage::MainMenuPage(MenuContext* context) :
	MenuPage(context)
{
}

bool MainMenuPage::debug_start_match(const MatchSetup& plan)
{
	this->menu_context()->cancel_music_exit();
	*this->level_settings() = plan;
	this->context()->pop(MatchStart::developer);
	return true;
}

const MainMenuPresentation& MainMenuPage::look() const
{
	return this->presentation().main_menu();
}

RosterSetupPage::RosterSetupPage(MenuContext* context, std::optional<Session> between_rounds,
	bool replay) :
	MainMenuPage(context), between_rounds_(std::move(between_rounds)),
	replay_(between_rounds_.has_value() && replay)
{
	const MainMenuPresentation& look = this->look();

	this->error_sound_ = this->resolve_sound(look.error_sound);
	this->ready_sound_ = this->resolve_sound(look.ready_sound);
	this->unready_sound_ = this->resolve_wave(look.unready_sound.name);
}

bool RosterSetupPage::debug_start_match(const MatchSetup& plan)
{
	if (this->between_rounds_) { return false; }
	return MainMenuPage::debug_start_match(plan);
}

bool RosterSetupPage::debug_dismiss(bool leaving_match)
{
	if (!this->between_rounds_)
	{
		return MenuPage::debug_dismiss(leaving_match);
	}
	this->menu_context()->cancel_music_exit();
	this->context()->pop(leaving_match ? EndMenuAction::exit : EndMenuAction::restart);
	return true;
}

const std::optional<Session>& RosterSetupPage::between_rounds() const
{
	return this->between_rounds_;
}

bool RosterSetupPage::round_replay() const
{
	return this->replay_;
}

void RosterSetupPage::return_to_round_menu()
{
	this->context()->transition_to(std::make_unique<EndMenuInitial>(
		this->menu_context(), *this->between_rounds_, this->replay_));
}

int RosterSetupPage::player_count() const
{
	return this->level_settings()->
		player_count();
}

void RosterSetupPage::set_player_prompts(MenuPrompt prompts)
{
	this->player_prompts_ = prompts;
	this->set_prompts(prompts);
}

int RosterSetupPage::next_host_row(int row, Direction direction, bool joining) const
{
	if (direction != Direction::up && direction != Direction::down) { return row; }
	const int step = direction == Direction::up ? -1 : 1;
	const auto& players = this->level_settings()->player_settings();
	for (int candidate = row + step; candidate >= 0 && candidate < this->player_count(); candidate += step)
	{
		const auto& seat = players[static_cast<size_t>(candidate)];
		if (joining ? candidate > 0 && (seat.controller == PlayerController::bot || seat.num < 0) :
			candidate == 0 || seat.controller == PlayerController::bot)
		{
			return candidate;
		}
	}
	return row;
}

void RosterSetupPage::route_host_setup_input(std::vector<ProcessedMenuInput>& inputs, int& row)
{
	if (inputs.empty() || this->level_settings()->bot_count() == 0) { return; }
	const ProcessedMenuInput host = inputs[0];
	inputs[0] = { Direction::none, MenuInputAction::none, host.connected };
	if (host.action == MenuInputAction::none &&
		(host.direction == Direction::up || host.direction == Direction::down))
	{
		const int next = this->next_host_row(row, host.direction, false);
		if (next != row) { this->play_wave(this->direction_sound_); row = next; }
		return;
	}
	inputs[static_cast<size_t>(row)] = host;
}

std::unique_ptr<UiTexture> RosterSetupPage::make_host_cursor() const
{
	const MenuStyle& style = this->menu_style();
	return std::make_unique<UiTexture>("host_row", style.sprite_sheet, style.fill_frame,
		RectangleF(0.0f, 0.0f, style.rule_height, style.rule_height), this->render_resources(),
		CrudeDrawing::premultiplied(this->look().art.focus_ink));
}

void RosterSetupPage::place_host_cursor(UiTexture& cursor, const UiWidget& row) const
{
	const RectangleF bounds = row.bounds();
	const MenuStyle& style = this->menu_style();
	// An underline identifies the host's row independently of readiness tint.
	cursor.set_position(Vector2F(bounds.x, bounds.bottom() + style.rule_height));
	cursor.set_size(Vector2F(bounds.width, style.rule_height));
}

bool RosterSetupPage::wait_for_players(
	const std::vector<ProcessedMenuInput>& inputs)
{
	// Focus loss can temporarily hide every pad. It does not change the roster.
	if (!this->context()->active())
	{
		this->reset_menu_motion();
		return true;
	}
	const bool missing = std::any_of(inputs.begin(), inputs.end(),
		[](const ProcessedMenuInput& input) { return !input.connected; });
	if (missing != this->waiting_for_players_)
	{
		this->waiting_for_players_ = missing;
		if (missing)
		{
			this->set_prompts(MenuPrompt::missing_player);
		}
		else
		{
			this->set_prompts(this->player_prompts_);
		}
	}
	if (missing)
	{
		this->reset_menu_motion();
		// Any available device may recover a setup whose owner disconnected.
		for (const ProcessedMenuInput& input : this->menu_inputs())
		{
			if (input.action == MenuInputAction::back)
			{
				this->play_wave(this->cancel_sound_);
				// Between rounds the roster is the series': keep it.
				if (this->between_rounds_)
				{
					this->return_to_round_menu();
				}
				else
				{
					this->go_to(MainMenuScreen::player_count);
				}
				break;
			}
		}
	}
	return missing;
}

#pragma region MainMenuTitle

bool title_shows_no_controller(const std::vector<ProcessedMenuInput>& inputs)
{
	return std::none_of(inputs.begin(), inputs.end(),
		[](const ProcessedMenuInput& input) { return input.connected; });
}

MainMenuTitle::MainMenuTitle(MenuContext* context) :
	MainMenuPage(context)
{

}

void MainMenuTitle::update_page(float dt)
{
	if (dt > 0.0f && std::isfinite(dt) && !this->settings_session()->play_settings().reduce_effects)
	{
		this->anim_time_ += dt;
		if (auto* art = dynamic_cast<MenuPaintBackdrop*>(this->backdrop_art_.get()))
		{
			art->set_time(this->anim_time_);
		}
	}
	const std::vector<ProcessedMenuInput> inputs = this->menu_inputs();
	if (this->context()->active())
	{
		this->no_pad_->set_hidden(!title_shows_no_controller(inputs));
	}
	if (std::any_of(inputs.begin(), inputs.end(),
		[](const ProcessedMenuInput& input) { return input.action == MenuInputAction::proceed; }))
	{
		this->play_wave(this->confirm_sound_);
		this->go_to(MainMenuScreen::home);
	}
}
void MainMenuTitle::init()
{
	this->set_prompts(MenuPrompt::title);
	const MainMenuPresentation& look = this->look();
	const MenuStyle& style = this->menu_style();
	this->focus_.set_style({ look.art.focus_ink, look.art.ink, look.art.disabled_ink });

	this->background_ = std::make_unique<UiTexture>("background",
		style.sprite_sheet, style.fill_frame, menu_geometry::design_area(),
		this->render_resources(), look.title_background_colour);
	this->title_ = std::make_unique<UiText>("title", this->text().title.wordmark,
		look.title_font, Vector2F(0.0f, look.title_y), this->render_resources(), look.art.ink);
	this->subtitle_ = std::make_unique<UiText>("subtitle", this->text().title.subtitle,
		style.detail_font, Vector2F(0.0f, look.title_subtitle_y), this->render_resources(), look.art.ink);
	this->start_ = std::make_unique<UiText>("start", this->text().title.start,
		style.item_font, Vector2F(0.0f, look.title_start_y), this->render_resources(), look.art.focus_ink);
	this->no_pad_ = std::make_unique<UiText>("no_pad", this->text().title.no_controller,
		style.item_font, Vector2F(0.0f, look.title_no_pad_y), this->render_resources(), look.art.ink, true);
	this->build_id_ = std::make_unique<UiText>("build_id", this->text().title.build_label(),
		this->presentation().prompt_bar().font, Vector2F(0.0f, look.build_id_y),
		this->render_resources(), look.art.ink);

	// Fit the real font metrics, keeping the authored vertical rhythm.
	for (UiText* text : { this->title_.get(), this->subtitle_.get(), this->start_.get(),
		this->no_pad_.get(), this->build_id_.get() })
	{
		text->set_position(Vector2F(menu_geometry::centred_x(text->bounds().width), text->bounds().y));
	}
	this->focus_.add(this->start_.get());
	const RectangleF paper_rect = menu_geometry::footer_paper(look.title_box_size, style.footer_y);
	this->backdrop_art_ = std::make_unique<MenuPaintBackdrop>(paper_rect, style.footer_y,
		&style, &look.art, &this->settings_session()->play_settings(),
		this->render_resources(), true);
	this->paper_ = std::make_unique<MenuPaperArtwork>(
		paper_rect,
		this->render_resources(), &style, &look.art, &this->focus_, this->start_.get(),
		&this->focus_motion_, &this->settings_session()->play_settings());
	this->paper_drips_ = std::make_unique<MenuPaperPaintTrim>(paper_rect, &style, &look.art,
		this->render_resources(), true);

	this->texture_container_ = std::make_unique<UiContainer>("texture_container");
	this->texture_container_->add_child(this->background_.get());
	this->texture_container_->add_child(this->backdrop_art_.get());
	this->texture_container_->add_child(this->paper_.get());
	this->texture_container_->add_child(this->paper_drips_.get());
	this->text_container_ = std::make_unique<UiContainer>("text_container");
	this->text_container_->add_child(this->title_.get());
	this->text_container_->add_child(this->subtitle_.get());
	this->text_container_->add_child(this->start_.get());
	this->text_container_->add_child(this->no_pad_.get());
	this->text_container_->add_child(this->build_id_.get());
}

#pragma endregion MainMenuTitle

#pragma region MainMenuHome

MainMenuHome::MainMenuHome(MenuContext* context, InitialFocus initial_focus) :
	MainMenuPage(context), initial_focus_(initial_focus)
{

}

void MainMenuHome::update_page(float dt)
{
	if (dt > 0.0f && std::isfinite(dt) && !this->settings_session()->play_settings().reduce_effects)
	{
		this->anim_time_ += dt;
		if (auto* art = dynamic_cast<MenuPaintBackdrop*>(this->backdrop_art_.get()))
		{
			art->set_time(this->anim_time_);
		}
	}
	// Read focus for each device so later inputs see earlier navigation
	// from the same frame.
	for (const ProcessedMenuInput& input : this->menu_inputs())
	{
		if (input.action == MenuInputAction::back)
		{
			this->play_wave(this->cancel_sound_);
			this->go_to(MainMenuScreen::title);
			return;
		}
		if (input.action == MenuInputAction::proceed)
		{
			// Stop after one activation: every action here leaves the page.
			if (this->activate_focus() == Activation::ran)
			{
				return;
			}
		}
		else if (this->focus_.move(0, input.direction))
		{
			this->play_wave(this->direction_sound_);
		}
	}
}
void MainMenuHome::init()
{
	const MainMenuPresentation& look = this->look();
	const MenuStyle& style = this->menu_style();
	this->set_widget_position(look.home_position);
	this->set_widget_spacing(look.home_spacing);
	this->set_prompts(MenuPrompt::select_back);
	this->focus_.set_style({ look.art.focus_ink, look.art.ink, look.art.disabled_ink });

	this->background_ = std::make_unique<UiTexture>("background",
		style.sprite_sheet, style.fill_frame, menu_geometry::design_area(),
		this->render_resources(), CrudeDrawing::premultiplied(look.home_background_colour));
	this->heading_ = std::make_unique<UiText>("heading", this->text().heading(MenuHeading::home),
		style.heading_font, this->calculate_widget_position(0, 0), this->render_resources(), look.art.ink);
	this->subtitle_ = std::make_unique<UiText>("subtitle", this->text().home_subtitle,
		style.detail_font, look.home_subtitle_position, this->render_resources(), look.art.ink);
	this->play_ = std::make_unique<UiText>("play", this->text().item(MenuItem::play), style.item_font,
		this->calculate_widget_position(0, 2), this->render_resources(), look.art.focus_ink);
	this->learn_ = std::make_unique<UiText>("how_to_play", this->text().item(MenuItem::how_to_play), style.item_font,
        look.home_help_position, this->render_resources(), look.art.ink);
    this->quick_ = std::make_unique<UiText>("quick-match", this->text().quick_title, style.detail_font,
        look.home_quick_position, this->render_resources(), look.art.ink);
    this->options_ = std::make_unique<UiText>("options", this->text().item(MenuItem::options), style.item_font,
		this->calculate_widget_position(0, 3), this->render_resources(), look.art.ink);
	this->credits_ = std::make_unique<UiText>("credits", this->text().item(MenuItem::credits), style.item_font,
		this->calculate_widget_position(0, 4), this->render_resources(), look.art.ink);
	this->exit_ = std::make_unique<UiText>("exit", this->text().item(MenuItem::exit), style.item_font,
		this->calculate_widget_position(0, 5), this->render_resources(), look.art.ink);
	const RectangleF paper_rect = menu_geometry::footer_paper(look.home_box_size, style.footer_y);
	this->backdrop_art_ = std::make_unique<MenuPaintBackdrop>(paper_rect, style.footer_y,
		&style, &look.art, &this->settings_session()->play_settings(),
		this->render_resources(), false);
	this->paper_ = std::make_unique<MenuPaperArtwork>(
		paper_rect,
		this->render_resources(), &style, &look.art, &this->focus_, nullptr,
		&this->focus_motion_, &this->settings_session()->play_settings());
	this->paper_drips_ = std::make_unique<MenuPaperPaintTrim>(paper_rect, &style, &look.art,
		this->render_resources(), false);

	this->texture_container_ = std::make_unique<UiContainer>("texture_container");
	this->texture_container_->add_child(this->background_.get());
	this->texture_container_->add_child(this->backdrop_art_.get());
	this->texture_container_->add_child(this->paper_.get());
	this->texture_container_->add_child(this->paper_drips_.get());
	this->text_container_ = std::make_unique<UiContainer>("text_container");
	this->text_container_->add_child(this->heading_.get());
	this->text_container_->add_child(this->subtitle_.get());
	this->text_container_->add_child(this->play_.get());
	this->text_container_->add_child(this->learn_.get());
    this->text_container_->add_child(this->quick_.get());
	this->text_container_->add_child(this->options_.get());
	this->text_container_->add_child(this->credits_.get());
	this->text_container_->add_child(this->exit_.get());

	// Navigation uses widget bounds in design space, not declaration order.
	this->focus_.add(this->play_.get(), [this]
		{
			this->play_wave(this->confirm_sound_);
			this->go_to(MainMenuScreen::mode_select);
		});
	this->focus_.add(this->learn_.get(), [this]
        { this->play_wave(this->confirm_sound_); this->go_to(MainMenuScreen::how_to_play); });
    this->focus_.add(this->quick_.get(), [this]
		{
			this->play_wave(this->confirm_sound_);
			this->go_to(MainMenuScreen::quick_match);
		});
    this->focus_.add(this->options_.get(), [this]
		{
			this->play_wave(this->confirm_sound_);
			this->go_to(MainMenuScreen::options);
		});
	this->focus_.add(this->credits_.get(), [this]
		{
			this->play_wave(this->confirm_sound_);
			this->go_to(MainMenuScreen::credits);
		});
	this->focus_.add(this->exit_.get(), [this]
		{
			this->play_wave(this->confirm_sound_);
			this->context()->push(std::make_unique<MainMenuExitConfirmation>(this->menu_context()));
		});

	// Child pages return to their entry row; fresh entry and Mode return use Play.
	switch (this->initial_focus_)
	{
	case InitialFocus::how_to_play:
        this->focus_.set_focused(0, this->learn_.get());
        break;
	case InitialFocus::quick_match:
		this->focus_.set_focused(0, this->quick_.get());
		break;
	case InitialFocus::options:
		this->focus_.set_focused(0, this->options_.get());
		break;
	case InitialFocus::credits:
		this->focus_.set_focused(0, this->credits_.get());
		break;
	case InitialFocus::play:
		break;
	}
}

#pragma endregion MainMenuHome
