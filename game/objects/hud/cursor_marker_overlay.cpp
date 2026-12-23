#include "game/pch.h"
#include "game/objects/hud/cursor_marker_overlay.h"
#include "game/objects/terrain/paper_card.h"
#include "game/objects/terrain/crude_drawing.h"
#include "game/config/presentation/presentation.h"
#include "engine/render/renderer.h"
#include "engine/render/resolution_manager.h"
#include <algorithm>
#include <cmath>

using namespace labrador;

std::array<CursorMarkerFrame, 3> CursorMarkerOverlay::frames(
	const CursorMarkerPresentation& look, const Vector2F& at, float window_height)
{
	// Whole pixels keep the marquee's edges crisp while the pointer moves.
	const float scale = window_height / CursorMarkerPresentation::reference_lines;
	const float ink = std::max(1.0f, std::round(look.ink_width * scale));
	const float paper = std::max(1.0f, std::round(look.paper_width * scale));
	const float half = std::round(look.size * scale * 0.5f);
	const auto frame = [&](float inset, float width, const Colour& colour)
	{
		return CursorMarkerFrame{ RectangleF(at.x - half + inset, at.y - half + inset,
			(half - inset) * 2.0f, (half - inset) * 2.0f), width, colour };
	};
	// Ink outside and inside the paper rim reads on pale and dark ground alike.
	return { frame(0.0f, ink, look.ink), frame(ink, paper, look.paper), frame(ink + paper, ink, look.ink) };
}

CursorMarkerOverlay::CursorMarkerOverlay(const Presentation* presentation,
	const ResolutionManager* resolution_manager) :
	presentation_(presentation),
	resolution_manager_(resolution_manager)
{
}

void CursorMarkerOverlay::set_pointer(std::optional<Vector2F> window_point)
{
	this->pointer_ = window_point;
}

bool CursorMarkerOverlay::visible(bool keyboard_and_mouse_seat) const
{
	if (!this->presentation_->hud().cursor_marker.enabled || !this->pointer_)
	{
		return false;
	}
	const Vector2F size = this->resolution_manager_->resolution_vec();
	const Vector2F at = *this->pointer_;
	if (at.x < 0.0f || at.y < 0.0f || at.x >= size.x || at.y >= size.y) { return false; }
	return keyboard_and_mouse_seat;
}

void CursorMarkerOverlay::draw(DrawList& list, const PaperCard& paper) const
{
	const Vector2F at = *this->pointer_;
	const SpriteSheet* sheet = paper.sheet();
	list.set_filter(TextureFilter::point);
	for (const CursorMarkerFrame& frame : CursorMarkerOverlay::frames(this->presentation_->hud().cursor_marker,
		at, this->resolution_manager_->resolution_vec().y))
	{
		const RectangleF& box = frame.box;
		const float width = frame.width;
		if (box.width <= 0.0f || box.height <= 0.0f || !(width > 0.0f) || !std::isfinite(width))
		{
			continue;
		}
		const Colour tint = CrudeDrawing::premultiplied(frame.colour);
		if (width * 2.0f >= box.height)
		{
			sheet->draw(list, paper.fill(), box, tint);
			continue;
		}
		sheet->draw(list, paper.fill(), RectangleF(box.x, box.y, box.width, width), tint);
		sheet->draw(list, paper.fill(), RectangleF(box.x, box.bottom() - width, box.width, width), tint);
		const float inner_height = box.height - width * 2.0f;
		if (inner_height > 0.0f)
		{
			const float side_width = std::min(width, box.width);
			sheet->draw(list, paper.fill(), RectangleF(box.x, box.y + width, side_width, inner_height), tint);
			sheet->draw(list, paper.fill(), RectangleF(box.right() - side_width, box.y + width, side_width, inner_height), tint);
		}
	}
}
