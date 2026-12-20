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
	const LevelEndInfo& end_info,
	const MenuStyle* style, const MenuPaperArtPresentation* art,
	RenderResources* resources) :
	UiTexture("results_accents", style->sprite_sheet, style->fill_frame, card_box, resources),
	card_box_(card_box), mark_a_(mark_a), mark_b_(mark_b),
	plate_a_(plate_a), plate_b_(plate_b), winner_bounds_(winner_bounds),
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

	// 1. Celebratory Paint.exe header stripe + drips along the top of the card.
	const RectangleF face(this->card_box_.x, this->card_box_.y,
		this->card_box_.width - shadow, this->card_box_.height - shadow);
	const float stripe_x = face.x + pen;
	const float stripe_y = face.y + pen;
	const float stripe_w = face.width - pen * 2.0f;
	const float stripe_h = 20.0f;
	const auto draw_header_band = [&](float x, float w, const Colour& col)
	{
		fill(RectangleF(x, stripe_y, w, stripe_h), col);
		// Crisp specular shine along upper edge.
		const Colour shine(col.r + (1.0f - col.r) * 0.4f,
			col.g + (1.0f - col.g) * 0.4f, col.b + (1.0f - col.b) * 0.4f, 1.0f);
		fill(RectangleF(x + 8.0f, stripe_y + 3.0f, std::max(0.0f, w - 16.0f), 3.0f), shine);
	};
	if (winner == PlayerTeam::a)
	{
		draw_header_band(stripe_x, stripe_w, col_a);
	}
	else if (winner == PlayerTeam::b)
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
	// (kept well clear of the centred heading text).
	struct HeaderDrip { float frac; float w; float len; bool right_half; };
	constexpr std::array<HeaderDrip, 8> drips{ {
		{ 0.04f, 12.0f, 30.0f, false }, { 0.08f, 9.0f, 18.0f, false },
		{ 0.14f, 13.0f, 38.0f, false }, { 0.20f, 9.0f, 20.0f, false },
		{ 0.80f, 10.0f, 22.0f, true },  { 0.86f, 13.0f, 40.0f, true },
		{ 0.92f, 9.0f, 19.0f, true },   { 0.96f, 11.0f, 28.0f, true },
	} };
	for (const HeaderDrip& d : drips)
	{
		const Colour col = winner == PlayerTeam::a ? col_a :
			winner == PlayerTeam::b ? col_b : (d.right_half ? col_b : col_a);
		draw_menu_paint_drip(fill, stripe_x + stripe_w * d.frac, stripe_y + stripe_h,
			d.w, d.len, 2.0f, ink, col);
	}

	// 2. Bold keylined colour swatch chips framing the A and B labels
	// (generous inner paper pad keeps ink letter contrast WCAG-safe for every palette).
	const auto draw_team_chip = [&](const RectangleF& label_bounds, const Colour& col)
	{
		const float side = std::max({ label_bounds.width, label_bounds.height, 44.0f }) + 20.0f;
		const Vector2F center = label_bounds.center();
		const RectangleF outer(center.x - side * 0.5f, center.y - side * 0.5f, side, side);
		fill(RectangleF(outer.x + 4.0f, outer.y + 4.0f, outer.width, outer.height), this->art_->shade);
		fill(outer, ink);
		RectangleF band = outer;
		band.inflate(-pen);
		fill(band, col);
		RectangleF inner = band;
		inner.inflate(-6.0f);
		fill(inner, ink);
		inner.inflate(-2.0f);
		fill(inner, paper);
	};
	if (this->end_info_.team_a_played) { draw_team_chip(this->mark_a_, col_a); }
	if (this->end_info_.team_b_played) { draw_team_chip(this->mark_b_, col_b); }

	// 3. Vivid team-colour ribbons tucked cleanly inside the percentage plates and winner banner.
	if (!this->details_shown_) { return; }
	const auto draw_plate_ribbon = [&](const RectangleF& plate, const Colour& col)
	{
		const float rx = plate.x + pen * 2.5f;
		const float rw = std::max(0.0f, plate.width - shadow - pen * 5.0f);
		const float ry = plate.y + plate.height - shadow - pen - 11.0f;
		fill(RectangleF(rx, ry - 2.0f, rw, 2.0f), ink);
		fill(RectangleF(rx, ry, rw, 6.0f), col);
	};
	if (this->end_info_.team_a_played) { draw_plate_ribbon(this->plate_a_, col_a); }
	if (this->end_info_.team_b_played) { draw_plate_ribbon(this->plate_b_, col_b); }

	if (this->winner_bounds_.width > 0.0f && this->winner_bounds_.height > 0.0f)
	{
		RectangleF pill = this->winner_bounds_;
		pill.inflate(Vector2F(36.0f, 12.0f));
		const Colour solo_col = this->end_info_.team_a_played ? col_a : col_b;
		const Colour left_tab = winner == PlayerTeam::a ? col_a :
			winner == PlayerTeam::b ? col_b :
			(this->end_info_.one_team_only() ? solo_col : col_a);
		const Colour right_tab = winner == PlayerTeam::a ? col_a :
			winner == PlayerTeam::b ? col_b :
			(this->end_info_.one_team_only() ? solo_col : col_b);
		fill(RectangleF(pill.x + 5.0f, pill.y + 5.0f, pill.width, pill.height), this->art_->shade);
		fill(pill, ink);
		RectangleF inside = pill;
		inside.inflate(-pen);
		fill(inside, paper);
		// Coloured swatch tabs on both sides of the winner headline pill.
		const float tab_w = 14.0f;
		fill(RectangleF(inside.x, inside.y, tab_w, inside.height), left_tab);
		fill(RectangleF(inside.x + tab_w, inside.y, 3.0f, inside.height), ink);
		fill(RectangleF(inside.right() - tab_w, inside.y, tab_w, inside.height), right_tab);
		fill(RectangleF(inside.right() - tab_w - 3.0f, inside.y, 3.0f, inside.height), ink);
	}
}
