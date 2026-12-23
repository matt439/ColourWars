#pragma once

#include "engine/math/rectanglef.h"
#include "engine/math/vector2f.h"
#include "engine/render/colour.h"

#include <array>
#include <optional>

namespace labrador
{
	class DrawList;
	class ResolutionManager;
}
struct CursorMarkerPresentation;
class Presentation;
class PaperCard;

// POL#39: one of the cursor marquee's three nested frames, in window pixels.
// Drawn as four edges `width` thick just inside `box`.
struct CursorMarkerFrame
{
	labrador::RectangleF box;
	float width = 0.0f;
	labrador::Colour colour;
};

// POL#39's marquee around the mouse pointer (HYG#40): where the focused
// pointer is, whether the marquee shows there and how it is drawn. It borrows
// the presentation and the resolution manager from the owning Level's
// services and reads hud.cursor_marker and the window through them on every
// call, so a `tune` or a resize shows at once. `CursorMarkerOverlay::frames`
// computes the frames; `Level::cursor_marker_frames` forwards to it.
class CursorMarkerOverlay
{
public:
	CursorMarkerOverlay(const Presentation* presentation,
		const labrador::ResolutionManager* resolution_manager);

	static std::array<CursorMarkerFrame, 3> frames(
		const CursorMarkerPresentation& look, const labrador::Vector2F& at, float window_height);

	// See Level::set_pointer.
	void set_pointer(std::optional<labrador::Vector2F> window_point);
	// Enabled, the pointer focused inside the window, and
	// `keyboard_and_mouse_seat`: a human seat uses keyboard/mouse.
	bool visible(bool keyboard_and_mouse_seat) const;
	// The frames at the pointer through the paper card's sheet and fill.
	// Only while visible: it reads the pointer unchecked.
	void draw(labrador::DrawList& draw_list, const PaperCard& paper) const;

private:
	const Presentation* presentation_ = nullptr;
	const labrador::ResolutionManager* resolution_manager_ = nullptr;
	std::optional<labrador::Vector2F> pointer_;
};
