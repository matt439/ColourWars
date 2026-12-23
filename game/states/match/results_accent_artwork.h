#pragma once

#include "engine/render/render_resources.h"
#include "engine/ui/widget.h"
#include "game/config/presentation/presentation_menu.h"
#include "game/objects/level/level_end_info.h"

// Vivid MS-Paint team-colour accents on the Results card: a dripping
// winner header stripe, keylined colour swatch chips framing A/B, and
// team-colour ribbons anchoring the percentage plates and winner line.
class ResultsAccentArtwork final : public labrador::UiTexture
{
public:
	ResultsAccentArtwork(const labrador::RectangleF& card_box,
		const labrador::RectangleF& mark_a, const labrador::RectangleF& mark_b,
		const labrador::RectangleF& plate_a, const labrador::RectangleF& plate_b,
		const labrador::RectangleF& winner_bounds,
		const labrador::RectangleF& heading_bounds,
		const labrador::RectangleF& fill_box,
		const LevelEndInfo& end_info,
		const MenuStyle* style, const MenuPaperArtPresentation* art,
		labrador::RenderResources* resources);

	void set_details_shown(bool shown) noexcept { this->details_shown_ = shown; }
	void draw(labrador::DrawList& list) const override;

private:
	labrador::RectangleF card_box_;
	labrador::RectangleF mark_a_;
	labrador::RectangleF mark_b_;
	labrador::RectangleF plate_a_;
	labrador::RectangleF plate_b_;
	labrador::RectangleF winner_bounds_;
	labrador::RectangleF heading_bounds_;
	labrador::RectangleF fill_box_;
	LevelEndInfo end_info_;
	const MenuPaperArtPresentation* art_ = nullptr;
	bool details_shown_ = false;
};
