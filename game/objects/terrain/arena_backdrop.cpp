#include "game/pch.h"
#include "game/objects/terrain/arena_backdrop.h"
#include "game/config/presentation/presentation_menu_text.h"
#include "game/objects/terrain/primitive_frame.h"
#include <algorithm>
#include <array>

using namespace labrador;

namespace
{
	// Crisp warm MS-Paint paper (#F2F2EC): bright enough to make dripping paint
	// and black keylines pop while keeping white (#FFFFFF) box-head faces clear.
	constexpr Colour paint_paper(242.0f / 255.0f, 242.0f / 255.0f, 236.0f / 255.0f, 1.0f);
	constexpr Colour drafting_rule(0.11f, 0.12f, 0.14f, 0.045f);
	constexpr Colour gag_ink(0.16f, 0.17f, 0.20f, 0.88f);
	constexpr Colour gag_muted(0.35f, 0.37f, 0.41f, 0.90f);
	constexpr Colour sketch_grey(0.55f, 0.57f, 0.61f, 0.85f);
	constexpr Colour sign_paper(236.0f / 255.0f, 231.0f / 255.0f, 214.0f / 255.0f, 1.0f);
	constexpr Colour sign_wood(182.0f / 255.0f, 165.0f / 255.0f, 134.0f / 255.0f, 1.0f);
	constexpr Colour sign_shade(0.0f, 0.0f, 0.0f, 0.16f);
}

ArenaCanvasLayer::ArenaCanvasLayer(const RectangleF& canvas_bounds,
	RenderResources* render_resources) :
	CrudeDrawing(primitive_frame::sheet, primitive_frame::pixel, render_resources),
	bounds_(canvas_bounds)
{
}

void ArenaCanvasLayer::update(float /*dt*/)
{
}

void ArenaCanvasLayer::draw(DrawList& draw_list) const
{
	draw_list.set_filter(TextureFilter::point);
	// Warm MS-Paint paper canvas fill.
	this->fill(draw_list, this->bounds_, paint_paper);

	// Clean light-sketch MS-Paint drafting grid behind the artwork.
	const Colour rule = premultiplied(drafting_rule);
	constexpr float spacing = 160.0f;
	for (float x = this->bounds_.x + spacing; x < this->bounds_.right(); x += spacing)
	{
		this->fill(draw_list, RectangleF(x, this->bounds_.y, 2.0f, this->bounds_.height), rule);
	}
	for (float y = this->bounds_.y + spacing; y < this->bounds_.bottom(); y += spacing)
	{
		this->fill(draw_list, RectangleF(this->bounds_.x, y, this->bounds_.width, 2.0f), rule);
	}
	// Subtle MS-Paint canvas edge rule along the top border.
	this->fill(draw_list, RectangleF(this->bounds_.x, this->bounds_.y, this->bounds_.width, 4.0f),
		premultiplied(Colour(0.11f, 0.12f, 0.14f, 0.25f)));
}

RectangleF ArenaCanvasLayer::bounds() const
{
	return this->bounds_;
}

CrossfeedGagsLayer::CrossfeedGagsLayer(const RectangleF& canvas_bounds,
	const ArenaGagsText* gags, const std::string& font_name,
	RenderResources* render_resources, CrossfeedGagAnchors anchors) :
	CrudeDrawing(primitive_frame::sheet, primitive_frame::pixel, render_resources),
	bounds_(canvas_bounds),
	gags_(gags),
	anchors_(anchors),
	font_(render_resources->resolve_sprite_font(font_name))
{
	if (this->gags_ != nullptr)
	{
		const auto measure = [this](const std::wstring& text, float scale) -> Vector2F
		{
			return text.empty() ? Vector2F::zero
				: this->render_resources()->measure_text(this->font_, text) * scale;
		};
		this->cloud_marquee_size_ = measure(this->gags_->cloud_marquee, 1.25f);
		this->sun_label_size_ = measure(this->gags_->sun_label, 1.12f);
		this->ctrl_z_size_ = measure(this->gags_->ctrl_z_sign, 1.2f);
		this->drafts_size_ = measure(this->gags_->drafts_label, 1.2f);
		this->untitled_size_ = measure(this->gags_->untitled_bar, 1.2f);
	}
}

void CrossfeedGagsLayer::update(float /*dt*/)
{
}

void CrossfeedGagsLayer::draw_dashed_marquee(DrawList& draw_list,
	const RectangleF& rect, bool handles) const
{
	const Colour ink = premultiplied(gag_ink);
	constexpr float pen = 2.0f;
	constexpr float dash = 10.0f;
	constexpr float gap = 8.0f;
	const float pitch = dash + gap;

	for (float x = rect.left(); x < rect.right(); x += pitch)
	{
		const float len = std::min(dash, rect.right() - x);
		this->fill(draw_list, RectangleF(x, rect.top(), len, pen), ink);
		this->fill(draw_list, RectangleF(x, rect.bottom() - pen, len, pen), ink);
	}
	for (float y = rect.top(); y < rect.bottom(); y += pitch)
	{
		const float len = std::min(dash, rect.bottom() - y);
		this->fill(draw_list, RectangleF(rect.left(), y, pen, len), ink);
		this->fill(draw_list, RectangleF(rect.right() - pen, y, pen, len), ink);
	}

	if (!handles) { return; }
	// 8 classic MS-Paint square resize handles (corners + edge midpoints).
	constexpr float hs = 9.0f;
	const float mx = rect.center().x;
	const float my = rect.center().y;
	const std::array<Vector2F, 8> points{ {
		{ rect.left(), rect.top() }, { mx, rect.top() }, { rect.right(), rect.top() },
		{ rect.left(), my }, { rect.right(), my },
		{ rect.left(), rect.bottom() }, { mx, rect.bottom() }, { rect.right(), rect.bottom() }
	} };
	for (const Vector2F& pt : points)
	{
		this->fill(draw_list, RectangleF(pt.x - hs * 0.5f, pt.y - hs * 0.5f, hs, hs), ink);
		this->fill(draw_list, RectangleF(pt.x - hs * 0.5f + 2.0f, pt.y - hs * 0.5f + 2.0f,
			hs - 4.0f, hs - 4.0f), Colour::white);
	}
}

void CrossfeedGagsLayer::draw_caption(DrawList& draw_list, const std::wstring& text,
	const Vector2F& pos, float scale, const Colour& colour) const
{
	if (text.empty()) { return; }
	draw_list.draw_text(this->font_, text, pos, premultiplied(colour), scale, 0.0f, Vector2F::zero, 0.0f);
}

void CrossfeedGagsLayer::draw(DrawList& draw_list) const
{
	if (this->gags_ == nullptr) { return; }
	draw_list.set_filter(TextureFilter::point);

	const Colour ink = premultiplied(gag_ink);
	const Colour muted = premultiplied(gag_muted);
	const Colour sketch = premultiplied(sketch_grey);

	const auto inflated = [](RectangleF rect, float pad) -> RectangleF
	{
		rect.inflate(Vector2F(pad, pad));
		return rect;
	};

	// Gag 1: Dashed MS-Paint selection marquee + 8 resize handles around cloud_a.
	if (this->anchors_.cloud_a)
	{
		this->draw_dashed_marquee(draw_list, inflated(*this->anchors_.cloud_a, 8.0f), true);
	}

	// Gag 2: Upper-left-mid MS-Paint 16-swatch greyscale palette with dashed Slot 16
	// + "SLOT 16: VACANT SINCE 1998" (positioned clear of the top-left HUD card).
	constexpr float px = 880.0f;
	constexpr float py = 530.0f;
	constexpr float sw = 20.0f;
	constexpr float gap = 4.0f;
	constexpr float bar_w = 16.0f * sw + 15.0f * gap + 12.0f;
	constexpr float bar_h = sw + 12.0f;
	this->fill(draw_list, RectangleF(px + 4.0f, py + 4.0f, bar_w, bar_h), premultiplied(sign_shade));
	this->fill(draw_list, RectangleF(px, py, bar_w, bar_h), ink);
	this->fill(draw_list, RectangleF(px + 2.0f, py + 2.0f, bar_w - 4.0f, bar_h - 4.0f), sign_paper);
	for (int slot = 0; slot < 16; ++slot)
	{
		const float sx = px + 6.0f + static_cast<float>(slot) * (sw + gap);
		const float sy = py + 6.0f;
		if (slot < 15)
		{
			const float lum = 0.18f + (static_cast<float>(slot) / 14.0f) * 0.66f;
			this->fill(draw_list, RectangleF(sx, sy, sw, sw), ink);
			this->fill(draw_list, RectangleF(sx + 2.0f, sy + 2.0f, sw - 4.0f, sw - 4.0f),
				Colour(lum, lum, lum * 0.98f, 1.0f));
		}
		else
		{
			// Slot 16: vacant dashed box!
			this->draw_dashed_marquee(draw_list, RectangleF(sx, sy, sw, sw), false);
		}
	}

	// Gag 3: Smiling sun with subtle dashed marquee.
	if (this->anchors_.sun)
	{
		this->draw_dashed_marquee(draw_list, inflated(*this->anchors_.sun, 8.0f), false);
	}

	// Gag 4: Hand-drawn Paint.exe wooden signboard behind the central arena
	// ("CTRL+Z (DO NOT SAY IT ALOUD)") auto-sized to its measured caption width.
	const float board_w = std::max(360.0f, this->ctrl_z_size_.x + 48.0f);
	const float board_h = std::max(58.0f, this->ctrl_z_size_.y + 30.0f);
	const RectangleF board(1330.0f - board_w * 0.5f, 766.0f, board_w, board_h);
	// Wooden post running down behind the platforms.
	this->fill(draw_list, RectangleF(board.center().x - 10.0f, board.bottom() - 2.0f, 20.0f, 118.0f), ink);
	this->fill(draw_list, RectangleF(board.center().x - 7.0f, board.bottom(), 14.0f, 112.0f), sign_wood);
	// Stepped paper/wood signboard card.
	this->fill(draw_list, RectangleF(board.x + 5.0f, board.y + 5.0f, board.width, board.height),
		premultiplied(sign_shade));
	this->fill(draw_list, board, ink);
	this->fill(draw_list, RectangleF(board.x + 4.0f, board.y + 4.0f,
		board.width - 8.0f, board.height - 8.0f), sign_paper);
	// Tiny nail dots at the board corners.
	for (const Vector2F& nail : { Vector2F(board.x + 12.0f, board.y + 12.0f),
		Vector2F(board.right() - 16.0f, board.y + 12.0f),
		Vector2F(board.x + 12.0f, board.bottom() - 16.0f),
		Vector2F(board.right() - 16.0f, board.bottom() - 16.0f) })
	{
		this->fill(draw_list, RectangleF(nail.x, nail.y, 4.0f, 4.0f), muted);
	}

	// Gag 5: Three sketchy light-grey box-head draft figures standing in the
	// mid-right sky + "DRAFTS 1-3 (STILL HOPING)".
	{
		const float base_x = 2050.0f;
		const float base_y = 758.0f;
		for (int i = 0; i < 3; ++i)
		{
			const float fx = base_x + static_cast<float>(i) * 58.0f;
			const float fy = base_y + (i == 1 ? -6.0f : 0.0f);
			// Box head.
			this->frame_rectangle(draw_list, RectangleF(fx, fy - 56.0f, 32.0f, 28.0f), 2.5f, sketch);
			// Deadpan square eyes.
			this->fill(draw_list, RectangleF(fx + 8.0f, fy - 46.0f, 4.0f, 5.0f), sketch);
			this->fill(draw_list, RectangleF(fx + 20.0f, fy - 46.0f, 4.0f, 5.0f), sketch);
			// Torso, stick legs & little waiting arms.
			this->frame_rectangle(draw_list, RectangleF(fx + 6.0f, fy - 28.0f, 20.0f, 28.0f), 2.5f, sketch);
			this->fill(draw_list, RectangleF(fx + 9.0f, fy, 3.0f, 18.0f), sketch);
			this->fill(draw_list, RectangleF(fx + 20.0f, fy, 3.0f, 18.0f), sketch);
			this->fill(draw_list, RectangleF(fx - 2.0f, fy - 20.0f, 8.0f, 3.0f), sketch);
			this->fill(draw_list, RectangleF(fx + 26.0f, fy - 20.0f, 8.0f, 3.0f), sketch);
		}
	}

	// Gag 6: Paint.exe file/window badge ("UNTITLED.BMP (NOT SAVED)") positioned
	// in open upper-right sky clear of the HUD, auto-sized to its caption width,
	// plus subtle MS-Paint dashed selection handles around cf_palette.
	const float badge_w = std::max(360.0f, this->untitled_size_.x + 64.0f);
	const float badge_h = std::max(44.0f, this->untitled_size_.y + 18.0f);
	const RectangleF badge(2160.0f, 528.0f, badge_w, badge_h);
	this->fill(draw_list, RectangleF(badge.x + 4.0f, badge.y + 4.0f, badge.width, badge.height),
		premultiplied(sign_shade));
	this->fill(draw_list, badge, ink);
	this->fill(draw_list, RectangleF(badge.x + 3.0f, badge.y + 3.0f,
		badge.width - 6.0f, badge.height - 6.0f), sign_paper);
	// Tiny blue MS-Paint title-bar icon swatch on the left of the badge.
	const float icon_y = badge.center().y - 12.0f;
	this->fill(draw_list, RectangleF(badge.x + 10.0f, icon_y, 24.0f, 24.0f), ink);
	this->fill(draw_list, RectangleF(badge.x + 12.0f, icon_y + 2.0f, 20.0f, 20.0f),
		Colour(0.14f, 0.36f, 0.78f, 1.0f));
	if (this->anchors_.palette)
	{
		this->draw_dashed_marquee(draw_list, inflated(*this->anchors_.palette, 8.0f), true);
	}

	// Batch all caption draws under one linear filter switch.
	draw_list.set_filter(TextureFilter::linear);
	if (this->anchors_.cloud_a)
	{
		this->draw_caption(draw_list, this->gags_->cloud_marquee,
			Vector2F(this->anchors_.cloud_a->center().x - this->cloud_marquee_size_.x * 0.5f,
				this->anchors_.cloud_a->bottom() + 20.0f), 1.25f, gag_ink);
	}
	this->draw_caption(draw_list, this->gags_->slot_sixteen,
		Vector2F(px, py + bar_h + 10.0f), 1.2f, gag_ink);
	if (this->anchors_.sun)
	{
		const float palette_clear_x = this->anchors_.palette
			? (this->anchors_.palette->left() - 30.0f)
			: (this->anchors_.sun->right() + 146.0f);
		this->draw_caption(draw_list, this->gags_->sun_label,
			Vector2F(std::min(this->anchors_.sun->center().x - this->sun_label_size_.x * 0.5f,
				palette_clear_x - this->sun_label_size_.x),
				this->anchors_.sun->bottom() + 18.0f), 1.12f, gag_ink);
	}
	this->draw_caption(draw_list, this->gags_->ctrl_z_sign,
		Vector2F(board.center().x - this->ctrl_z_size_.x * 0.5f,
			board.center().y - this->ctrl_z_size_.y * 0.5f), 1.2f, gag_ink);
	this->draw_caption(draw_list, this->gags_->drafts_label,
		Vector2F(2124.0f - this->drafts_size_.x * 0.5f, 788.0f), 1.2f, gag_muted);
	this->draw_caption(draw_list, this->gags_->untitled_bar,
		Vector2F(badge.x + 46.0f, badge.center().y - this->untitled_size_.y * 0.5f), 1.2f, gag_ink);
	draw_list.set_filter(TextureFilter::point);
}

RectangleF CrossfeedGagsLayer::bounds() const
{
	return this->bounds_;
}
