#include "game/pch.h"
#include "game/states/match/results_accent_artwork.h"
#include "game/states/menu_panel.h"
#include "game/objects/terrain/crude_drawing.h"
#include <array>

using namespace labrador;

ResultsAccentArtwork::ResultsAccentArtwork(const RectangleF& card_box,
	const RectangleF& mark_a, const RectangleF& mark_b,
	const RectangleF& plate_a, const RectangleF& plate_b,
	const RectangleF& winner_bounds,
	const RectangleF& heading_bounds,
	const RectangleF& fill_box,
	const LevelEndInfo& end_info,
	const MenuStyle* style, const MenuPaperArtPresentation* art,
	RenderResources* resources) :
	UiTexture("results_accents", style->sprite_sheet, style->fill_frame, card_box, resources),
	card_box_(card_box), mark_a_(mark_a), mark_b_(mark_b),
	plate_a_(plate_a), plate_b_(plate_b), winner_bounds_(winner_bounds),
	heading_bounds_(heading_bounds), fill_box_(fill_box),
	end_info_(end_info), art_(art)
{
}

void ResultsAccentArtwork::draw(DrawList& list) const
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
	const Colour paper = this->art_->paper;
	const Colour col_a = this->end_info_.team_colours.team_a;
	const Colour col_b = this->end_info_.team_colours.team_b;
	const PlayerTeam winner = this->end_info_.winning_team();
	const bool solo = this->end_info_.one_team_only();
	const bool header_team_a = winner == PlayerTeam::a || (solo && this->end_info_.team_a_played);
	const bool header_team_b = winner == PlayerTeam::b || (solo && this->end_info_.team_b_played);

	// 1. Celebratory Paint.exe header stripe + drips along the top of the card,
	// kept clear of the heading bounds.
	const RectangleF face(this->card_box_.x, this->card_box_.y,
		this->card_box_.width - shadow, this->card_box_.height - shadow);
	const float stripe_x = face.x + pen;
	const float stripe_y = face.y + pen;
	const float stripe_w = face.width - pen * 2.0f;
	const float max_stripe_h = this->heading_bounds_.height > 0.0f ?
		std::max(0.0f, this->heading_bounds_.y - stripe_y - pen) : 20.0f;
	const float stripe_h = std::min(20.0f, max_stripe_h);
	if (stripe_h > 0.0f)
	{
		const auto draw_header_band = [&](float x, float w, const Colour& col)
		{
			fill(RectangleF(x, stripe_y, w, stripe_h), col);
			if (stripe_h >= 5.0f)
			{
				// Crisp specular shine along upper edge.
				const Colour shine(col.r + (1.0f - col.r) * 0.4f,
					col.g + (1.0f - col.g) * 0.4f, col.b + (1.0f - col.b) * 0.4f, 1.0f);
				fill(RectangleF(x + 8.0f, stripe_y + std::min(3.0f, stripe_h * 0.25f),
					std::max(0.0f, w - 16.0f), std::min(3.0f, std::max(1.0f, stripe_h - 4.0f))), shine);
			}
		};
		if (header_team_a)
		{
			draw_header_band(stripe_x, stripe_w, col_a);
		}
		else if (header_team_b)
		{
			draw_header_band(stripe_x, stripe_w, col_b);
		}
		else
		{
			draw_header_band(stripe_x, stripe_w * 0.5f, col_a);
			draw_header_band(stripe_x + stripe_w * 0.5f, stripe_w * 0.5f, col_b);
			fill(RectangleF(stripe_x + stripe_w * 0.5f - pen * 0.5f, stripe_y, pen, stripe_h), ink);
		}
		fill(RectangleF(stripe_x, stripe_y + stripe_h, stripe_w, pen), ink);

		// Playful Paint.exe drips hanging from the header stripe near the outer corners
		// (skipped when they would intersect a wide localized or high-round heading).
		struct HeaderDrip { float frac; float w; float len; bool right_half; };
		constexpr std::array<HeaderDrip, 8> drips{ {
			{ 0.04f, 12.0f, 30.0f, false }, { 0.08f, 9.0f, 18.0f, false },
			{ 0.14f, 13.0f, 38.0f, false }, { 0.20f, 9.0f, 20.0f, false },
			{ 0.80f, 10.0f, 22.0f, true },  { 0.86f, 13.0f, 40.0f, true },
			{ 0.92f, 9.0f, 19.0f, true },   { 0.96f, 11.0f, 28.0f, true },
		} };
		for (const HeaderDrip& d : drips)
		{
			const float cx = stripe_x + stripe_w * d.frac;
			const RectangleF drip_box(cx - d.w * 0.5f - 2.0f, stripe_y + stripe_h,
				d.w + 4.0f, d.len + 2.0f);
			if (this->heading_bounds_.width > 0.0f && this->heading_bounds_.height > 0.0f)
			{
				RectangleF heading_guard = this->heading_bounds_;
				heading_guard.inflate(Vector2F(4.0f, 4.0f));
				if (drip_box.intersects(heading_guard)) { continue; }
			}
			const Colour col = header_team_a ? col_a :
				header_team_b ? col_b : (d.right_half ? col_b : col_a);
			draw_menu_paint_drip(fill, cx, stripe_y + stripe_h,
				d.w, d.len, 2.0f, ink, col);
		}
	}

	// 2. Bold keylined colour swatch chips framing the A and B labels
	// (sized around the glyph bounds and clamped clear of the score bar).
	const auto draw_team_chip = [&](const RectangleF& label_bounds, const Colour& col, bool is_left)
	{
		if (!(label_bounds.width > 0.0f && label_bounds.height > 0.0f)) { return; }
		const float base = std::max({ label_bounds.width, label_bounds.height, 44.0f });
		const float pad = 2.0f;
		float band_w = 5.0f;
		float side = base + 2.0f * (pad + 2.0f + band_w + pen);
		const Vector2F center = label_bounds.center();
		if (this->fill_box_.width > 0.0f && this->fill_box_.height > 0.0f)
		{
			const float left_limit = is_left ? (face.x + pen) : this->fill_box_.right();
			const float right_limit = is_left ? (this->fill_box_.x - 4.0f) : (face.right() - pen - 4.0f);
			const float max_half_x = std::min(center.x - left_limit, right_limit - center.x);
			const float max_half_y = std::min(center.y - (face.y + pen), face.bottom() - pen - 4.0f - center.y);
			const float max_side = std::min(max_half_x, max_half_y) * 2.0f;
			if (max_side > 0.0f && side > max_side)
			{
				side = max_side;
				band_w = std::clamp((side - base - 2.0f * (pen + 2.0f)) * 0.5f, 2.0f, band_w);
			}
		}
		const RectangleF outer(center.x - side * 0.5f, center.y - side * 0.5f, side, side);
		fill(RectangleF(outer.x + 4.0f, outer.y + 4.0f, outer.width, outer.height), this->art_->shade);
		fill(outer, ink);
		RectangleF band = outer;
		band.inflate(-pen);
		fill(band, col);
		RectangleF inner = band;
		inner.inflate(-band_w);
		if (inner.width > 0.0f && inner.height > 0.0f)
		{
			fill(inner, ink);
			inner.inflate(-2.0f);
			if (inner.width > 0.0f && inner.height > 0.0f)
			{
				fill(inner, paper);
			}
		}
	};
	if (this->end_info_.team_a_played) { draw_team_chip(this->mark_a_, col_a, true); }
	if (this->end_info_.team_b_played) { draw_team_chip(this->mark_b_, col_b, false); }

	// 3. Vivid team-colour ribbons tucked cleanly below percentage text and inside the winner banner.
	if (!this->details_shown_) { return; }
	const auto draw_plate_ribbon = [&](const RectangleF& plate, const Colour& col)
	{
		if (!(plate.width > 0.0f && plate.height > 0.0f)) { return; }
		const float rx = plate.x + pen * 2.5f;
		const float rw = std::max(0.0f, plate.width - shadow - pen * 5.0f);
		const float text_bottom = plate.bottom() - this->art_->focus_padding.y;
		const float inner_bottom = plate.bottom() - shadow - pen;
		const float room = inner_bottom - text_bottom;
		if (room >= 3.0f && rw > 0.0f)
		{
			const float colour_h = std::min(4.0f, room - 2.0f);
			const float ink_h = 1.0f;
			const float ry = inner_bottom - colour_h;
			fill(RectangleF(rx, ry - ink_h, rw, ink_h), ink);
			fill(RectangleF(rx, ry, rw, colour_h), col);
		}
	};
	if (this->end_info_.team_a_played) { draw_plate_ribbon(this->plate_a_, col_a); }
	if (this->end_info_.team_b_played) { draw_plate_ribbon(this->plate_b_, col_b); }

	if (this->winner_bounds_.width > 0.0f && this->winner_bounds_.height > 0.0f)
	{
		RectangleF pill = this->winner_bounds_;
		pill.inflate(Vector2F(36.0f, 12.0f));
		const float min_x = face.x + pen;
		const float max_x = face.right() - pen - 5.0f;
		const float min_y = std::max(face.y + pen,
			this->heading_bounds_.height > 0.0f ? this->heading_bounds_.bottom() : face.y + pen);
		const float max_y = face.bottom() - pen - 5.0f;
		if (max_x > min_x && max_y > min_y)
		{
			const float x0 = std::clamp(pill.x, min_x, max_x);
			const float y0 = std::clamp(pill.y, min_y, max_y);
			const float x1 = std::clamp(pill.right(), x0, max_x);
			const float y1 = std::clamp(pill.bottom(), y0, max_y);
			pill = RectangleF(x0, y0, x1 - x0, y1 - y0);
		}
		if (pill.width > pen * 2.0f && pill.height > pen * 2.0f)
		{
			const Colour solo_col = this->end_info_.team_a_played ? col_a : col_b;
			const Colour left_tab = winner == PlayerTeam::a ? col_a :
				winner == PlayerTeam::b ? col_b :
				(solo ? solo_col : col_a);
			const Colour right_tab = winner == PlayerTeam::a ? col_a :
				winner == PlayerTeam::b ? col_b :
				(solo ? solo_col : col_b);
			fill(RectangleF(pill.x + 5.0f, pill.y + 5.0f, pill.width, pill.height), this->art_->shade);
			fill(pill, ink);
			RectangleF inside = pill;
			inside.inflate(-pen);
			fill(inside, paper);
			// Coloured swatch tabs on both sides of the winner headline pill.
			const float tab_w = 14.0f;
			if (inside.width > (tab_w + 3.0f) * 2.0f)
			{
				fill(RectangleF(inside.x, inside.y, tab_w, inside.height), left_tab);
				fill(RectangleF(inside.x + tab_w, inside.y, 3.0f, inside.height), ink);
				fill(RectangleF(inside.right() - tab_w, inside.y, tab_w, inside.height), right_tab);
				fill(RectangleF(inside.right() - tab_w - 3.0f, inside.y, 3.0f, inside.height), ink);
			}
		}
	}
}
