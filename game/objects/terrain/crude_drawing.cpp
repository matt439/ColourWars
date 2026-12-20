#include "game/pch.h"
#include "game/objects/terrain/crude_drawing.h"

using namespace labrador;

namespace
{
    // Bounded cosmetic work whatever the content asks for.
    constexpr int maximum_dabs = 256;
    constexpr int maximum_bands = 256;
}

Colour CrudeDrawing::premultiplied(const Colour& colour)
{
    return Colour(colour.r * colour.a, colour.g * colour.a, colour.b * colour.a, colour.a);
}

CrudeDrawing::CrudeDrawing(const std::string& sheet_name, const std::string& fill_frame,
    RenderResources* render_resources) :
    TextureObject(sheet_name, fill_frame, render_resources)
{
}

void CrudeDrawing::fill(DrawList& draw_list, const RectangleF& rectangle,
    const Colour& colour) const
{
    if (rectangle.width <= 0.0f || rectangle.height <= 0.0f)
    {
        return;
    }
    this->draw_with(draw_list, rectangle, this->frame(), colour, Vector2F::zero,
        SpriteFlip::none, 0.0f);
}

void CrudeDrawing::frame_rectangle(DrawList& draw_list, const RectangleF& rectangle,
    float width, const Colour& colour) const
{
    if (rectangle.width <= 0.0f || rectangle.height <= 0.0f ||
        !(width > 0.0f) || !std::isfinite(width))
    {
        return;
    }
    this->fill(draw_list, RectangleF(rectangle.x, rectangle.y, rectangle.width, width), colour);
    this->fill(draw_list, RectangleF(rectangle.x, rectangle.bottom() - width,
        rectangle.width, width), colour);
    const float inner_height = rectangle.height - width * 2.0f;
    if (inner_height > 0.0f)
    {
        this->fill(draw_list, RectangleF(rectangle.x, rectangle.y + width,
            width, inner_height), colour);
        this->fill(draw_list, RectangleF(rectangle.right() - width, rectangle.y + width,
            width, inner_height), colour);
    }
}

void CrudeDrawing::blob(DrawList& draw_list, const Vector2F& centre,
    const Vector2F& radius, float step, const Colour& colour) const
{
    if (!(step > 0.0f && radius.x > 0.0f && radius.y > 0.0f) ||
        !std::isfinite(step) || !std::isfinite(radius.x) || !std::isfinite(radius.y))
    {
        return;
    }
    this->dome(draw_list, centre, radius, step, colour);
    // The bottom half, mirrored.
    const int bands = std::clamp(static_cast<int>(std::ceil(radius.y / step)), 1, maximum_bands);
    for (int band = 0; band < bands; ++band)
    {
        const float y = (static_cast<float>(band) + 0.5f) * step;
        const float half = radius.x * std::sqrt(std::max(0.0f, 1.0f - (y * y) / (radius.y * radius.y)));
        this->fill(draw_list, RectangleF(centre.x - half, centre.y + band * step,
            half * 2.0f, step), colour);
    }
}

void CrudeDrawing::dome(DrawList& draw_list, const Vector2F& base_centre,
    const Vector2F& radius, float step, const Colour& colour) const
{
    if (!(step > 0.0f && radius.x > 0.0f && radius.y > 0.0f) ||
        !std::isfinite(step) || !std::isfinite(radius.x) || !std::isfinite(radius.y))
    {
        return;
    }
    const int bands = std::clamp(static_cast<int>(std::ceil(radius.y / step)), 1, maximum_bands);
    for (int band = 0; band < bands; ++band)
    {
        const float y = (static_cast<float>(band) + 0.5f) * step;
        const float half = radius.x * std::sqrt(std::max(0.0f, 1.0f - (y * y) / (radius.y * radius.y)));
        this->fill(draw_list, RectangleF(base_centre.x - half,
            base_centre.y - (band + 1) * step, half * 2.0f, step), colour);
    }
}

void CrudeDrawing::ring(DrawList& draw_list, const Vector2F& centre, float radius,
    float width, const Colour& colour) const
{
    if (!(width > 0.0f && radius > 0.0f) || !std::isfinite(width) || !std::isfinite(radius))
    {
        return;
    }
    const int dabs = std::clamp(static_cast<int>(radius * 2.0f * pi / (width * 0.8f)), 8, maximum_dabs);
    for (int dab = 0; dab < dabs; ++dab)
    {
        const float angle = 2.0f * pi * static_cast<float>(dab) / static_cast<float>(dabs);
        const Vector2F at = centre + Vector2F(std::cos(angle), std::sin(angle)) * radius;
        this->fill(draw_list, RectangleF(at - Vector2F(width / 2.0f), Vector2F(width)), colour);
    }
}

void CrudeDrawing::line(DrawList& draw_list, const Vector2F& from, const Vector2F& to,
    float width, const Colour& colour) const
{
    const Vector2F delta = to - from;
    const float length = delta.length();
    if (!std::isfinite(length) || !(width > 0.0f) || !std::isfinite(width))
    {
        return;
    }
    const int dabs = std::clamp(static_cast<int>(length / (width * 0.6f)) + 1, 1, maximum_dabs);
    for (int dab = 0; dab <= dabs; ++dab)
    {
        const Vector2F at = from + delta * (static_cast<float>(dab) / static_cast<float>(dabs));
        this->fill(draw_list, RectangleF(at - Vector2F(width / 2.0f), Vector2F(width)), colour);
    }
}

void CrudeDrawing::paper_card(DrawList& draw_list, const RectangleF& shadow,
    const RectangleF& face, float pen, const Colour& shade, const Colour& ink,
    const Colour& paper) const
{
    paper_card([&](const RectangleF& rectangle, const Colour& colour)
    {
        this->fill(draw_list, rectangle, premultiplied(colour));
    }, shadow, face, pen, shade, ink, paper);
}

void CrudeDrawing::keyed_block(DrawList& draw_list, const Vector2F& center,
    const Vector2F& size, float angle, const Colour& colour, const Colour& keyline,
    float keyline_width, float alpha) const
{
    const RectangleI& source = this->sprite_sheet()->sprite_frame(this->frame()).source_rectangle();
    const Vector2F origin(static_cast<float>(source.width) * 0.5f,
        static_cast<float>(source.height) * 0.5f);
    const float border = keyline_width * 2.0f;
    this->draw_with(draw_list, RectangleF(center, size + Vector2F(border, border)),
        this->frame(), premultiplied(keyline) * alpha, origin, SpriteFlip::none, angle);
    this->draw_with(draw_list, RectangleF(center, size), this->frame(),
        premultiplied(colour) * alpha, origin, SpriteFlip::none, angle);
}
