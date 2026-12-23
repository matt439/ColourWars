#pragma once

#include "engine/render/render_resources.h"
#include "engine/render/sprite_sheet.h"
#include "engine/ui/widget.h"
#include "game/config/play_settings.h"
#include "game/config/presentation/presentation_menu.h"
#include <cstddef>
#include <vector>

struct PlayerAnimationTuning;
struct TeamPalettePresentation;

// Vivid MS-Paint canvas decoration framing Title and Home: chunky
// keylined splatters and animated box-head painters on dripping paint ledges
// in the side margins. Colours and sprite assets come from Presentation and
// GameTuning; props are omitted whenever the margins or footer leave too little room.
class MenuPaintBackdrop final : public labrador::UiTexture
{
public:
	MenuPaintBackdrop(const labrador::RectangleF& paper_rect, float footer_y,
		const MenuStyle* style, const MenuPaperArtPresentation* art,
		const TeamPalettePresentation* team_palette,
		const PlayerAnimationTuning* painter_run,
		const WeaponSelectArtworkPresentation* weapon_art,
		const PlaySettings* settings, labrador::RenderResources* resources);

	void set_time(double seconds) noexcept;
	double time() const noexcept { return this->time_; }
	bool shows_left_painter() const noexcept { return this->show_left_painter_; }
	bool shows_right_painter() const noexcept { return this->show_right_painter_; }
	std::size_t static_quad_count() const noexcept { return this->static_quads_.size(); }
	bool static_quads_clear_of(const labrador::RectangleF& area) const noexcept;
	static int animation_frame(double seconds, int frame_count, int offset = 0) noexcept;

	void draw(labrador::DrawList& list) const override;

private:
	struct CachedQuad
	{
		labrador::RectangleF rect;
		labrador::Colour colour;
	};

	void build_static_quads(const MenuPaperArtPresentation& art,
		const TeamPalettePresentation& team_palette);

	labrador::RectangleF paper_rect_;
	float footer_y_ = 960.0f;
	labrador::Colour ink_;
	const PlaySettings* settings_ = nullptr;
	labrador::RenderResources* resources_ = nullptr;
	double time_ = 0.0;
	std::vector<CachedQuad> static_quads_;

	labrador::Colour accent_a_;
	labrador::Colour accent_b_;
	labrador::Colour accent_gold_;
	labrador::Colour accent_azure_;

	bool show_left_painter_ = false;
	bool show_right_painter_ = false;
	float left_ledge_x_ = 0.0f;
	float right_ledge_x_ = 0.0f;
	float ledge_y_ = 0.0f;

	labrador::RenderResources::SpriteSheetHandle painter_sheet_;
	labrador::SpriteSheet::strip_handle run_strip_;
	labrador::SpriteSheet::strip_handle run_paint_strip_;

	labrador::RenderResources::SpriteSheetHandle weapon_sheet_;
	labrador::SpriteSheet::frame_handle sprayer_frame_;
	labrador::SpriteSheet::frame_handle sprayer_paint_frame_;
	labrador::SpriteSheet::frame_handle bucket_frame_;
	labrador::SpriteSheet::frame_handle bucket_paint_frame_;
};

// Celebratory Paint.exe top paint bar & corner drips hugging the central
// paper card edges (clamped/omitted whenever they would touch page copy).
class MenuPaperPaintTrim final : public labrador::UiTexture
{
public:
	MenuPaperPaintTrim(const labrador::RectangleF& paper_rect, const MenuStyle* style,
		const MenuPaperArtPresentation* art, const TeamPalettePresentation* team_palette,
		const labrador::RectangleF& content_bounds, labrador::RenderResources* resources);

	void draw(labrador::DrawList& list) const override;

private:
	labrador::RectangleF paper_rect_;
	labrador::RectangleF content_bounds_;
	const MenuPaperArtPresentation* art_ = nullptr;
	labrador::Colour accent_a_;
	labrador::Colour accent_b_;
};
