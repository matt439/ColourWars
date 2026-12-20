#include "game/pch.h"
#include "game/objects/level/practice_lessons.h"
#include "game/objects/terrain/paper_card.h"
#include "game/objects/player/player.h"
#include "game/config/presentation/presentation.h"
#include "game/config/drawable_text.h"
#include "engine/math/intersects.h"
#include "engine/render/renderer.h"
#include <algorithm>
#include <string>

using namespace labrador;

PracticeLessons::PracticeLessons(std::vector<LevelLesson> lessons,
	const Presentation* presentation, RenderResources* render_resources) :
	presentation_(presentation),
	lessons_(std::move(lessons))
{
	// The card is the controls reminder's: the menu's detail heading over the
	// match's controls text, so a lesson reads like the reminder it extends.
	const MenuStyle& menu = this->presentation_->menu();
	const CountdownArtPresentation& paper_art = this->presentation_->match().countdown_art;
	const ControlsTextPresentation& look = this->presentation_->match().controls_text;
	for (const LevelLesson& lesson : this->lessons_)
	{
		const std::string where = "the lesson at station '" + lesson.station + "'";
		LessonCard card;
		card.title = std::make_unique<colourwars::TextDropShadow>(
			drawable_text::widen_drawable(lesson.title, where + ": title"),
			menu.detail_font, Vector2F::zero, render_resources,
			paper_art.ink, paper_art.paper, menu.detail_shadow_offset);
		card.text = std::make_unique<colourwars::TextDropShadow>(
			drawable_text::widen_drawable(lesson.text, where + ": text"),
			look.font, Vector2F::zero, render_resources,
			look.colour, look.shadow_colour, look.shadow_offset);
		this->cards_.push_back(std::move(card));
	}
}

const LevelLesson& PracticeLessons::lesson(int index) const
{
	return this->lessons_.at(static_cast<size_t>(index));
}

const RectangleF& PracticeLessons::card(int index) const
{
	return this->cards_.at(static_cast<size_t>(index)).card;
}

void PracticeLessons::centre(const PaperCard& paper)
{
	const Vector2F resolution = paper.resolution();
	if (this->cards_.empty() || !(resolution.x > 0.0f) || !(resolution.y > 0.0f))
	{
		return;
	}
	const MatchPresentation& look = this->presentation_->match();
	const Vector2F heading_shadow = this->presentation_->menu().detail_shadow_offset;
	const Vector2F text_shadow = look.controls_text.shadow_offset;
	const float scale = paper.scale();
	const Vector2F margin = look.controls_margin * scale;
	const Vector2F padding = look.controls_padding * scale;
	for (LessonCard& lesson : this->cards_)
	{
		const RectangleF title = RectangleF::union_of(
			lesson.title->text_bounds_at(Vector2F::zero, 1.0f),
			lesson.title->text_bounds_at(heading_shadow, 1.0f));
		const RectangleF text = RectangleF::union_of(
			lesson.text->text_bounds_at(Vector2F::zero, 1.0f),
			lesson.text->text_bounds_at(text_shadow, 1.0f));
		const float content_width = std::max(title.width, text.width);
		const float room = resolution.x - margin.x * 2.0f - padding.x * 2.0f;
		const float text_scale = content_width > 0.0f && room > 0.0f ?
			std::min(scale, room / content_width) : scale;
		const Vector2F size(content_width * text_scale + padding.x * 2.0f,
			(title.height + text.height) * text_scale + padding.y * 3.0f);
		lesson.card = RectangleF(Vector2F((resolution.x - size.x) / 2.0f,
			resolution.y - margin.y - size.y), size);
		lesson.title->set_scale(text_scale);
		lesson.title->set_shadow_scale(text_scale);
		lesson.title->set_shadow_offset(heading_shadow * text_scale);
		lesson.title->set_position(lesson.card.position() + padding -
			title.position() * text_scale);
		lesson.text->set_scale(text_scale);
		lesson.text->set_shadow_scale(text_scale);
		lesson.text->set_shadow_offset(text_shadow * text_scale);
		lesson.text->set_position(lesson.card.position() +
			Vector2F(padding.x, padding.y * 2.0f + title.height * text_scale) -
			text.position() * text_scale);
	}
}

void PracticeLessons::update(const Player& focus)
{
	this->active_ = -1;
	if (focus.state() != PlayerState::alive) { return; }
	const Vector2F centre = focus.center();
	for (size_t index = 0; index < this->lessons_.size(); ++index)
	{
		if (rectangle_point_intersect(this->lessons_[index].area, centre))
		{
			this->active_ = static_cast<int>(index);
			return;
		}
	}
}

void PracticeLessons::draw(DrawList& draw_list, const PaperCard& paper) const
{
	const LessonCard& lesson = this->cards_.at(static_cast<size_t>(this->active_));
	draw_list.set_filter(TextureFilter::point);
	paper.draw(draw_list, lesson.card, paper.scale());
	draw_list.set_filter(TextureFilter::linear);
	lesson.title->draw(draw_list);
	lesson.text->draw(draw_list);
	draw_list.set_filter(TextureFilter::point);
}
