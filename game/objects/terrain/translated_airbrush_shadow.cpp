#include "game/pch.h"
#include "game/objects/terrain/translated_airbrush_shadow.h"
#include "game/objects/terrain/translating_structure_paintable.h"
#include "game/objects/terrain/translated_draw_scope.h"
#include "game/objects/terrain/terrain_material.h"
#include <cmath>
#include <limits>
#include <stdexcept>

using namespace labrador;

float TranslatedAirbrushShadow::checked_left(const TranslatingStructurePaintable& source,
    RenderResources* resources)
{
    if (resources == nullptr) { throw std::invalid_argument("A translated shadow needs render resources."); }
    const RectangleF rectangle = source.motion_state().spec.anchor;
    const SpriteSheet* sheet = resources->sprite_sheet(resources->resolve_sprite_sheet(TerrainMaterial::sheet_name));
    AirbrushShadow::check_span(AirbrushShadow::tiles(*sheet), rectangle.left(), rectangle.right());
    return rectangle.left();
}
TranslatedAirbrushShadow::TranslatedAirbrushShadow(const TranslatingStructurePaintable& source,
    RenderResources* render_resources) :
    source_(source),
    anchor_(checked_left(source, render_resources), source.motion_state().spec.anchor.right(),
        source.motion_state().spec.anchor.bottom(), render_resources)
{
}
void TranslatedAirbrushShadow::update(float /*dt*/)
{
}
void TranslatedAirbrushShadow::draw(DrawList& list) const
{
    const TranslatedDrawScope camera(list, this->source_.translation());
    this->anchor_.draw(list);
}
RectangleF TranslatedAirbrushShadow::bounds() const
{
    RectangleF result = this->anchor_.bounds();
    // The shadow rides with its mover on either axis.
    const Vector2F offset = this->source_.translation();
    if (offset.x != 0.0f || offset.y != 0.0f) { result.offset(offset); }
    return result;
}
RectangleF TranslatedAirbrushShadow::cull_bounds(float units_per_pixel) const
{
    RectangleF result = this->anchor_.cull_bounds(units_per_pixel);
    const Vector2F offset = this->source_.translation();
    if (offset.x != 0.0f || offset.y != 0.0f) { result.offset(offset); }
    return result;
}
