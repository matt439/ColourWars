#pragma once

#include "engine/math/rectanglef.h"
#include "engine/render/render_resources.h"
#include "engine/core/game_object.h"
#include "game/objects/terrain/crude_drawing.h"
#include <optional>
#include <string>

struct ArenaGagsText;

namespace labrador
{
	class DrawList;
}

// Crisp warm MS-Paint paper canvas (#F2F2EC) with subtle drafting margin
// lines placed right over Crossfeed's paper_sky so black-keylined box-heads,
// background props and dripping team paint pop with high figure-ground contrast
// without washing out white character faces.
class ArenaCanvasLayer final : public labrador::GameObject, private CrudeDrawing
{
public:
	ArenaCanvasLayer(const labrador::RectangleF& canvas_bounds,
		labrador::RenderResources* render_resources);

	void update(float dt) override;
	void draw(labrador::DrawList& draw_list) const override;
	labrador::RectangleF bounds() const override;

private:
	labrador::RectangleF bounds_ = labrador::RectangleF::zero;
};

struct CrossfeedGagAnchors
{
	std::optional<labrador::RectangleF> cloud_a;
	std::optional<labrador::RectangleF> sun;
	std::optional<labrador::RectangleF> palette;
};

// Deadpan MS-Paint style-board backdrop gags (POL#35) for Crossfeed:
// dashed selection marquee & resize handles around the cloud and palette,
// Slot 16 palette strip, Sun notice, CTRL+Z wooden signboard, grey sketch
// drafts and UNTITLED.BMP corner stamp. All player-facing strings are read
// from presentation.json (menu_text.arena_gags).
class CrossfeedGagsLayer final : public labrador::GameObject, private CrudeDrawing
{
public:
	CrossfeedGagsLayer(const labrador::RectangleF& canvas_bounds,
		const ArenaGagsText* gags, const std::string& font_name,
		labrador::RenderResources* render_resources,
		CrossfeedGagAnchors anchors = {});

	void update(float dt) override;
	void draw(labrador::DrawList& draw_list) const override;
	labrador::RectangleF bounds() const override;

private:
	void draw_dashed_marquee(labrador::DrawList& draw_list,
		const labrador::RectangleF& rect, bool handles) const;
	void draw_caption(labrador::DrawList& draw_list, const std::wstring& text,
		const labrador::Vector2F& pos, float scale, const labrador::Colour& colour) const;

	labrador::RectangleF bounds_ = labrador::RectangleF::zero;
	const ArenaGagsText* gags_ = nullptr;
	CrossfeedGagAnchors anchors_;
	labrador::FontHandle font_;
	labrador::Vector2F cloud_marquee_size_ = labrador::Vector2F::zero;
	labrador::Vector2F sun_label_size_ = labrador::Vector2F::zero;
	labrador::Vector2F ctrl_z_size_ = labrador::Vector2F::zero;
	labrador::Vector2F drafts_size_ = labrador::Vector2F::zero;
	labrador::Vector2F untitled_size_ = labrador::Vector2F::zero;
};
