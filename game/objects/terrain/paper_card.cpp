#include "game/pch.h"
#include "game/objects/terrain/paper_card.h"
#include "game/objects/terrain/crude_drawing.h"
#include "game/config/presentation/presentation.h"
#include "engine/render/renderer.h"
#include "engine/render/resolution_manager.h"
#include <algorithm>

using namespace labrador;

PaperCard::PaperCard(const Presentation* presentation,
	const ResolutionManager* resolution_manager, RenderResources* render_resources) :
	presentation_(presentation),
	resolution_manager_(resolution_manager),
	render_resources_(render_resources)
{
	this->sheet_ = render_resources->resolve_sprite_sheet(
		presentation->hud().sprite_sheet);
	this->fill_ = render_resources->sprite_sheet(this->sheet_)
		->resolve_sprite_frame(presentation->hud().fill_frame);
}

float PaperCard::scale() const
{
	const Vector2F resolution = this->resolution_manager_->resolution_vec();
	const Vector2F reference = this->presentation_->match().reference_size;
	return std::min(resolution.x / reference.x, resolution.y / reference.y);
}

Vector2F PaperCard::resolution() const
{
	return this->resolution_manager_->resolution_vec();
}

const SpriteSheet* PaperCard::sheet() const
{
	return this->render_resources_->sprite_sheet(this->sheet_);
}

void PaperCard::draw(DrawList& draw_list,
	const RectangleF& rectangle, float scale) const
{
	const CountdownArtPresentation& art = this->presentation_->match().countdown_art;
	const SpriteSheet* sheet = this->sheet();
	const float pen = std::max(1.0f, art.keyline_width * scale);
	const float shadow = std::max(1.0f, art.shadow_offset * scale);
	const RectangleF shadow_box(rectangle.position() + Vector2F(shadow, shadow), rectangle.size());
	CrudeDrawing::paper_card([&](const RectangleF& box, const Colour& colour)
	{
		sheet->draw(draw_list, this->fill_, box, CrudeDrawing::premultiplied(colour));
	}, shadow_box, rectangle, pen, art.shade, art.ink, art.paper);
}
