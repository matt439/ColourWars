#pragma once

#include "engine/render/render_resources.h"
#include "engine/render/sprite_sheet.h"
#include "engine/ui/widget.h"
#include "game/config/play_settings.h"
#include "game/config/presentation/presentation_menu.h"
#include <vector>

// Vivid MS-Paint canvas decoration framing Title and Home: chunky
// keylined splatters, animated box-head painters on dripping paint ledges
// in the side margins, and a dark Paint.exe status bar + 16-swatch palette
// tray along the bottom so prompt_bar text stays razor-sharp.
class MenuPaintBackdrop final : public labrador::UiTexture
{
public:
	MenuPaintBackdrop(const labrador::RectangleF& paper_rect, float footer_y,
		const MenuStyle* style, const MenuPaperArtPresentation* art,
		const PlaySettings* settings, labrador::RenderResources* resources);

	void set_time(float seconds) noexcept { this->time_ = seconds; }
	void draw(labrador::DrawList& list) const override;

private:
	struct CachedQuad
	{
		labrador::RectangleF rect;
		labrador::Colour colour;
	};

	void build_static_quads();

	labrador::RectangleF paper_rect_;
	float footer_y_ = 960.0f;
	const MenuPaperArtPresentation* art_ = nullptr;
	const PlaySettings* settings_ = nullptr;
	labrador::RenderResources* resources_ = nullptr;
	float time_ = 0.0f;
	std::vector<CachedQuad> static_quads_;

	bool has_painter_ = false;
	labrador::RenderResources::SpriteSheetHandle painter_sheet_;
	labrador::SpriteSheet::strip_handle run_strip_;
	labrador::SpriteSheet::strip_handle run_paint_strip_;

	bool has_weapons_ = false;
	labrador::RenderResources::SpriteSheetHandle weapon_sheet_;
	labrador::SpriteSheet::frame_handle sprayer_frame_;
	labrador::SpriteSheet::frame_handle sprayer_paint_frame_;
	labrador::SpriteSheet::frame_handle bucket_frame_;
	labrador::SpriteSheet::frame_handle bucket_paint_frame_;
};

// Celebratory Paint.exe top paint bar & corner drips hugging the central
// paper card edges (kept strictly clear of all Title and Home copy).
class MenuPaperPaintTrim final : public labrador::UiTexture
{
public:
	MenuPaperPaintTrim(const labrador::RectangleF& paper_rect, const MenuStyle* style,
		const MenuPaperArtPresentation* art, labrador::RenderResources* resources);

	void draw(labrador::DrawList& list) const override;

private:
	labrador::RectangleF paper_rect_;
	const MenuPaperArtPresentation* art_ = nullptr;
};
