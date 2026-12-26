#include "game/pch.h"
#include "game/objects/opening/countdown_cards.h"
#include "game/objects/terrain/paper_card.h"
#include "game/objects/player/player.h"
#include "game/config/presentation/presentation.h"
#include "game/config/tuning.h"
#include "game/input/controls_text.h"
#include "engine/input/keyboard.h"
#include "engine/render/renderer.h"
#include "engine/render/resolution_manager.h"
#include <algorithm>
#include <cmath>

using namespace labrador;

CountdownCards::CountdownCards(const std::wstring& stage_name, const MatchTuning* match,
	const Presentation* presentation, const ResolutionManager* resolution_manager,
	RenderResources* render_resources, const InputBindings* input_bindings) :
	match_(match),
	presentation_(presentation),
	resolution_manager_(resolution_manager),
	render_resources_(render_resources),
	input_bindings_(input_bindings)
{
	const MenuStyle& menu = presentation->menu();
	const CountdownArtPresentation& paper = presentation->match().countdown_art;
	this->stage_entry_ = std::make_unique<colourwars::TextDropShadow>(stage_name,
		menu.heading_font, Vector2F::zero, render_resources,
		paper.ink, paper.paper, menu.heading_shadow_offset);
}

void CountdownCards::build(const std::vector<Player*>& players, const PaperCard& paper)
{
	RenderResources* render_resources = this->render_resources_;
	// Use the configured countdown for the opening beat.
	const MatchTuning& match = *this->match_;
	const MatchPresentation& controls = this->presentation_->match();
	const ControlsTextPresentation& look = controls.controls_text;
	this->controls_look_ = { controls.reference_size, controls.controls_margin, controls.controls_padding,
		this->presentation_->menu().detail_shadow_offset, look.shadow_offset, controls.controls_gap, look.y };
	this->countdown_label_ = match.countdown > 0.0f ?
		std::to_wstring(static_cast<int>(std::ceil(match.countdown))) : L"GO!";
	this->countdown_art_ = std::make_unique<CountdownArt>(
		&this->presentation_->match(), &this->presentation_->opening(), render_resources);
	const MenuStyle& menu = this->presentation_->menu();
	const MenuCountdownText& headings = this->presentation_->menu_text().countdown;
	this->countdown_heading_ = std::make_unique<colourwars::TextDropShadow>(
		headings.get_ready, menu.detail_font, Vector2F::zero,
		render_resources, this->presentation_->match().countdown_art.ink,
		this->presentation_->match().countdown_art.paper,
		menu.detail_shadow_offset);
	this->resume_heading_ = std::make_unique<colourwars::TextDropShadow>(
		headings.resuming, menu.detail_font, Vector2F::zero, render_resources,
		this->presentation_->match().countdown_art.ink,
		this->presentation_->match().countdown_art.paper, menu.detail_shadow_offset);
	this->replay_heading_ = std::make_unique<colourwars::TextDropShadow>(
		headings.replay, menu.detail_font, Vector2F::zero, render_resources,
		this->presentation_->match().countdown_art.ink,
		this->presentation_->match().countdown_art.paper, menu.detail_shadow_offset);
	this->centre_countdown_text(paper);

	// Keep these reminders synchronized with PlayerInput bindings, showing only
	// the devices in this match. They are shared by all panes, not repeated per player.
	bool anyone_on_keyboard = false;
	bool anyone_on_gamepad = false;
	for (const Player* player : players)
	{
		if (input_slots::is_keyboard_and_mouse(player->player_num()))
		{
			anyone_on_keyboard = true;
		}
		else if (input_slots::is_pad(player->player_num()))
		{
			anyone_on_gamepad = true;
			this->gamepad_slots_.push_back(player->player_num());
		}
	}

	const CountdownArtPresentation& paper_art = this->presentation_->match().countdown_art;
	const auto add_reminder = [this, render_resources, &look, &menu, &paper_art](
		const std::wstring& heading, const std::wstring& text)
	{
		ControlsReminder reminder;
		reminder.heading = std::make_unique<colourwars::TextDropShadow>(
			heading, menu.detail_font, Vector2F::zero, render_resources,
			paper_art.ink, paper_art.paper, menu.detail_shadow_offset);
		reminder.text = std::make_unique<colourwars::TextDropShadow>(
			text, look.font, Vector2F::zero, render_resources,
			look.colour, look.shadow_colour, look.shadow_offset);
		this->controls_reminders_.push_back(std::move(reminder));
	};

	const ControlsCopy& copy = this->presentation_->menu_text().controls;
	if (anyone_on_gamepad)
	{
		const InputBindings bindings = this->input_bindings_ ? *this->input_bindings_ : InputBindings{};
		add_reminder(copy.gamepad_heading, controls_text::pad_controls_reminder(copy, bindings, this->gamepad_slots_));
		this->gamepad_controls_ = this->controls_reminders_.back().text.get();
		this->gamepad_pads_ = bindings.pads;
	}
	if (anyone_on_keyboard)
	{
		this->keyboard_bindings_ = this->input_bindings_ ? *this->input_bindings_ : InputBindings{};
		this->keyboard_label_revision_ = this->keyboard_ != nullptr ? this->keyboard_->label_revision() : 0;
		add_reminder(copy.keyboard_heading,
			controls_text::keyboard_controls_reminder(copy, this->keyboard_bindings_, this->keyboard_));
		this->keyboard_controls_ = this->controls_reminders_.back().text.get();
	}
	this->centre_controls_text();
}

void CountdownCards::set_keyboard(const Keyboard* keyboard)
{
	this->keyboard_ = keyboard;
}

void CountdownCards::refresh_controls()
{
	const ControlsCopy& copy = this->presentation_->menu_text().controls;
	bool changed = false;
	if (this->gamepad_controls_ && this->input_bindings_ && this->gamepad_pads_ != this->input_bindings_->pads)
	{
		this->gamepad_controls_->set_text(controls_text::pad_controls_reminder(copy, *this->input_bindings_, this->gamepad_slots_));
		this->gamepad_pads_ = this->input_bindings_->pads;
		changed = true;
	}
	const uint64_t label_revision = this->keyboard_ != nullptr ? this->keyboard_->label_revision() : 0;
	if (this->keyboard_controls_ && this->input_bindings_ &&
		(!same_keyboard(this->keyboard_bindings_, *this->input_bindings_) ||
			this->keyboard_label_revision_ != label_revision))
	{
		this->keyboard_controls_->set_text(
			controls_text::keyboard_controls_reminder(copy, *this->input_bindings_, this->keyboard_));
		this->keyboard_bindings_ = *this->input_bindings_;
		this->keyboard_label_revision_ = label_revision;
		changed = true;
	}
	if (changed) { this->centre_controls_text(); }
}

std::wstring_view CountdownCards::gamepad_controls_text() const
{ return this->gamepad_controls_ ? std::wstring_view(this->gamepad_controls_->text()) : std::wstring_view{}; }

RectangleF CountdownCards::gamepad_controls_text_bounds() const
{
	for (const ControlsReminder& reminder : this->controls_reminders_)
	{ if (reminder.text.get() == this->gamepad_controls_) { return reminder.text_bounds; } }
	return RectangleF::zero;
}

RectangleF CountdownCards::gamepad_controls_card_bounds() const
{
	for (const ControlsReminder& reminder : this->controls_reminders_)
	{
		if (reminder.text.get() == this->gamepad_controls_)
		{
			const Vector2F resolution = this->resolution_manager_->resolution_vec();
			const Vector2F reference = this->presentation_->match().reference_size;
			const float scale = std::min(resolution.x / reference.x, resolution.y / reference.y);
			const float shadow = std::max(1.0f, this->presentation_->match().countdown_art.shadow_offset * scale);
			return RectangleF(reminder.card.position(), reminder.card.size() + Vector2F(shadow, shadow));
		}
	}
	return RectangleF::zero;
}

std::wstring_view CountdownCards::keyboard_controls_text() const
{ return this->keyboard_controls_ ? std::wstring_view(this->keyboard_controls_->text()) : std::wstring_view{}; }

RectangleF CountdownCards::keyboard_controls_text_bounds() const
{
	for (const ControlsReminder& reminder : this->controls_reminders_)
	{ if (reminder.text.get() == this->keyboard_controls_) { return reminder.text_bounds; } }
	return RectangleF::zero;
}

RectangleF CountdownCards::keyboard_controls_card_bounds() const
{
	for (const ControlsReminder& reminder : this->controls_reminders_)
	{
		if (reminder.text.get() == this->keyboard_controls_)
		{
			const Vector2F resolution = this->resolution_manager_->resolution_vec();
			const Vector2F reference = this->presentation_->match().reference_size;
			const float scale = std::min(resolution.x / reference.x, resolution.y / reference.y);
			const float shadow = std::max(1.0f, this->presentation_->match().countdown_art.shadow_offset * scale);
			return RectangleF(reminder.card.position(), reminder.card.size() + Vector2F(shadow, shadow));
		}
	}
	return RectangleF::zero;
}

void CountdownCards::set_label(const std::wstring& text)
{
	this->countdown_label_ = text;
}

void CountdownCards::centre(const PaperCard& paper)
{
	this->centre_countdown_text(paper);
	this->centre_controls_text();
}

void CountdownCards::centre_countdown_text(const PaperCard& paper)
{
	const Vector2F resolution = this->resolution_manager_->resolution_vec();
	const MatchPresentation& look = this->presentation_->match();
	const MenuStyle& menu = this->presentation_->menu();
	const float scale = paper.scale();
	const Vector2F card_size = look.countdown_size * scale;
	this->countdown_card_ = RectangleF(
		Vector2F((resolution.x - card_size.x) / 2.0f,
			resolution.y * look.countdown_center_y - card_size.y / 2.0f),
		card_size);
	const Vector2F padding = look.controls_padding * scale;
	const float shade = look.countdown_art.shadow_offset * scale;
	const Vector2F face_size = card_size - Vector2F(shade);
	const RectangleF heading_bounds = RectangleF::union_of(
		this->countdown_heading_->text_bounds_at(Vector2F::zero, 1.0f),
		this->countdown_heading_->text_bounds_at(menu.detail_shadow_offset, 1.0f));
	const float heading_fit = heading_bounds.width > 0.0f
		? (face_size.x - padding.x * 2.0f) / heading_bounds.width : scale;
	const float heading_scale = std::max(0.0f, std::min(scale, heading_fit));
	this->countdown_heading_->set_scale(heading_scale);
	this->countdown_heading_->set_shadow_scale(heading_scale);
	this->countdown_heading_->set_shadow_offset(menu.detail_shadow_offset * heading_scale);
	this->countdown_heading_->set_position(Vector2F(
		this->countdown_card_.x + (face_size.x - heading_bounds.width * heading_scale) / 2.0f,
		this->countdown_card_.y + padding.y) - heading_bounds.position() * heading_scale);
	const RectangleF resume_bounds = RectangleF::union_of(
		this->resume_heading_->text_bounds_at(Vector2F::zero, 1.0f),
		this->resume_heading_->text_bounds_at(menu.detail_shadow_offset, 1.0f));
	const float resume_fit = resume_bounds.width > 0.0f
		? (face_size.x - padding.x * 2.0f) / resume_bounds.width : heading_scale;
	const float resume_scale = std::max(0.0f, std::min(heading_scale, resume_fit));
	this->resume_heading_->set_scale(resume_scale);
	this->resume_heading_->set_shadow_scale(resume_scale);
	this->resume_heading_->set_shadow_offset(menu.detail_shadow_offset * resume_scale);
	this->resume_heading_->set_position(Vector2F(
		this->countdown_card_.x + (face_size.x - resume_bounds.width * resume_scale) / 2.0f,
		this->countdown_card_.y + padding.y) - resume_bounds.position() * resume_scale);
	// The replay's card holds only its heading, at the top of the screen,
	// where it covers the least of the round it labels.
	const RectangleF replay_bounds = RectangleF::union_of(
		this->replay_heading_->text_bounds_at(Vector2F::zero, 1.0f),
		this->replay_heading_->text_bounds_at(menu.detail_shadow_offset, 1.0f));
	this->replay_heading_->set_scale(heading_scale);
	this->replay_heading_->set_shadow_scale(heading_scale);
	this->replay_heading_->set_shadow_offset(menu.detail_shadow_offset * heading_scale);
	const Vector2F replay_size = replay_bounds.size() * heading_scale + padding * 2.0f + Vector2F(shade);
	this->replay_card_ = RectangleF(Vector2F((resolution.x - replay_size.x) / 2.0f, padding.y),
		replay_size);
	this->replay_heading_->set_position(this->replay_card_.position() + padding -
		replay_bounds.position() * heading_scale);
	const float number_top = this->countdown_card_.y + padding.y * 2.0f +
		heading_bounds.height * heading_scale;
	this->countdown_number_box_ = RectangleF(
		this->countdown_card_.x + padding.x, number_top,
		face_size.x - padding.x * 2.0f,
		this->countdown_card_.y + face_size.y - padding.y - number_top);
	this->centre_stage_entry(paper);
}

void CountdownCards::centre_stage_entry(const PaperCard& paper)
{
	const MatchPresentation& look = this->presentation_->match();
	const MenuStyle& menu = this->presentation_->menu();
	const Vector2F resolution = this->resolution_manager_->resolution_vec();
	const float scale = paper.scale();
	const Vector2F size = look.stage_entry_size * scale;
	this->stage_entry_card_ = RectangleF(
		(resolution.x - size.x) / 2.0f, look.stage_entry_top * scale, size.x, size.y);
	const Vector2F padding = look.controls_padding * scale;
	const float shade = look.countdown_art.shadow_offset * scale;
	const RectangleF inside(this->stage_entry_card_.position() + padding,
		size - padding * 2.0f - Vector2F(shade));
	const RectangleF bounds = RectangleF::union_of(
		this->stage_entry_->text_bounds_at(Vector2F::zero, 1.0f),
		this->stage_entry_->text_bounds_at(menu.heading_shadow_offset, 1.0f));
	// Fit both dimensions, including a font's side bearings and the shadow.
	// This also handles authored multi-line names without clipping the paper.
	const float text_scale = std::max(0.0f, std::min({ scale,
		inside.width / std::max(bounds.width, 1.0f),
		inside.height / std::max(bounds.height, 1.0f) }));
	this->stage_entry_->set_scale(text_scale);
	this->stage_entry_->set_shadow_scale(text_scale);
	this->stage_entry_->set_shadow_offset(menu.heading_shadow_offset * text_scale);
	this->stage_entry_text_bounds_ = RectangleF(
		inside.center() - bounds.size() * text_scale / 2.0f, bounds.size() * text_scale);
	this->stage_entry_->set_position(this->stage_entry_text_bounds_.position() -
		bounds.position() * text_scale);
}

std::wstring_view CountdownCards::stage_entry_name() const
{
	return this->stage_entry_->text();
}

void CountdownCards::centre_controls_text()
{
	if (this->controls_reminders_.empty())
	{
		return;
	}
	// Fit a pair of equally sized cards from authored measurements on every resize.
	// All positions stay in fullscreen pixel space, independent of split-screen panes.
	const Vector2F resolution = this->resolution_manager_->resolution_vec();
	const ControlsReminderLook& look = this->controls_look_;
	const float scale = std::min(resolution.x / look.reference_size.x, resolution.y / look.reference_size.y);
	const Vector2F margin = look.margin * scale;
	const Vector2F padding = look.padding * scale;
	const float gap = look.gap * scale;
	const float count = static_cast<float>(this->controls_reminders_.size());
	struct MeasuredReminder
	{
		RectangleF heading = RectangleF::zero;
		RectangleF text = RectangleF::zero;
	};
	std::vector<MeasuredReminder> measured;
	measured.reserve(this->controls_reminders_.size());
	float content_width = 0.0f;
	float heading_height = 0.0f;
	float text_height = 0.0f;
	for (const ControlsReminder& reminder : this->controls_reminders_)
	{
		const RectangleF heading = RectangleF::union_of(
			reminder.heading->text_bounds_at(Vector2F::zero, 1.0f),
			reminder.heading->text_bounds_at(look.heading_shadow, 1.0f));
		const RectangleF text = RectangleF::union_of(
			reminder.text->text_bounds_at(Vector2F::zero, 1.0f),
			reminder.text->text_bounds_at(look.text_shadow, 1.0f));
		measured.push_back({ heading, text });
		content_width = std::max({ content_width, heading.width, text.width });
		heading_height = std::max(heading_height, heading.height);
		text_height = std::max(text_height, text.height);
	}
	const float column_width = (resolution.x - margin.x * 2.0f - gap * (count - 1.0f)) / count;
	const float text_fit = content_width > 0.0f
		? (column_width - padding.x * 2.0f) / content_width : scale;
	const float text_scale = std::max(0.0f, std::min(scale, text_fit));
	const Vector2F card_size(content_width * text_scale + padding.x * 2.0f,
		(heading_height + text_height) * text_scale + padding.y * 3.0f);
	const float total_width = card_size.x * count + gap * (count - 1.0f);
	float x = (resolution.x - total_width) / 2.0f;
	for (size_t i = 0; i < this->controls_reminders_.size(); ++i)
	{
		ControlsReminder& reminder = this->controls_reminders_[i];
		const RectangleF& heading = measured[i].heading;
		const RectangleF& text = measured[i].text;
		reminder.card = RectangleF(Vector2F(x,
			std::min(resolution.y * look.y,
				resolution.y - margin.y - card_size.y)), card_size);
		reminder.heading->set_scale(text_scale);
		reminder.heading->set_shadow_scale(text_scale);
		reminder.heading->set_shadow_offset(look.heading_shadow * text_scale);
		reminder.heading->set_position(reminder.card.position() + padding -
			heading.position() * text_scale);
		reminder.text->set_scale(text_scale);
		reminder.text->set_shadow_scale(text_scale);
		reminder.text->set_shadow_offset(look.text_shadow * text_scale);
		const Vector2F text_position = reminder.card.position() +
			Vector2F(padding.x, padding.y * 2.0f + heading_height * text_scale) -
			text.position() * text_scale;
		reminder.text->set_position(text_position);
		reminder.text_bounds = RectangleF::union_of(reminder.text->text_bounds_at(text_position, text_scale),
			reminder.text->text_bounds_at(text_position + look.text_shadow * text_scale, text_scale));
		x += card_size.x + gap;
	}
}

std::vector<RectangleF> CountdownCards::cards() const
{
	const Vector2F resolution = this->resolution_manager_->resolution_vec();
	const Vector2F reference = this->presentation_->match().reference_size;
	const float scale = std::min(resolution.x / reference.x, resolution.y / reference.y);
	const float shadow = std::max(1.0f, this->presentation_->match().countdown_art.shadow_offset * scale);
	std::vector<RectangleF> cards;
	cards.push_back(this->countdown_card_);
	for (const ControlsReminder& reminder : this->controls_reminders_)
	{
		cards.emplace_back(reminder.card.position(), reminder.card.size() + Vector2F(shadow, shadow));
	}
	if (!this->stage_entry_name().empty()) { cards.push_back(this->stage_entry_card_); }
	return cards;
}

void CountdownCards::draw_resume(DrawList& list, const PaperCard& paper, float remaining,
	bool reduce_effects) const
{
	list.set_filter(TextureFilter::point);
	this->countdown_art_->draw_card(list, this->countdown_card_, paper.scale());
	const float duration = this->presentation_->pause_menu().resume_countdown;
	const float beat_age = std::min(duration - remaining, std::ceil(remaining) - remaining);
	this->countdown_art_->draw(list, this->countdown_number_box_,
		std::to_wstring(static_cast<int>(std::ceil(remaining))), beat_age,
		reduce_effects);
	list.set_filter(TextureFilter::linear);
	this->resume_heading_->draw(list);
	list.set_filter(TextureFilter::point);
}

void CountdownCards::draw_replay_banner(DrawList& list, const PaperCard& paper) const
{
	list.set_filter(TextureFilter::point);
	this->countdown_art_->draw_card(list, this->replay_card_, paper.scale());
	list.set_filter(TextureFilter::linear);
	this->replay_heading_->draw(list);
	list.set_filter(TextureFilter::point);
}

void CountdownCards::draw(DrawList& draw_list, const PaperCard& paper, bool getting_ready,
	float beat_age, bool reduce_effects) const
{
	if (getting_ready)
	{
		const float scale = paper.scale();
		draw_list.set_filter(TextureFilter::point);
		this->countdown_art_->draw_card(draw_list, this->countdown_card_, scale);
		if (!this->stage_entry_name().empty())
		{
			this->countdown_art_->draw_card(draw_list, this->stage_entry_card_, scale);
		}
		for (const ControlsReminder& reminder : this->controls_reminders_)
		{
			paper.draw(draw_list, reminder.card, scale);
		}
	}
	draw_list.set_filter(TextureFilter::point);
	this->countdown_art_->draw(draw_list, this->countdown_number_box_,
		this->countdown_label_, beat_age, reduce_effects);
	// Keep the shared controls text on its existing font treatment.
	draw_list.set_filter(TextureFilter::linear);

	// Clear the cards when movement begins. GO! keeps its existing one-second beat.
	if (getting_ready)
	{
		this->countdown_heading_->draw(draw_list);
		if (!this->stage_entry_name().empty())
		{
			this->stage_entry_->draw(draw_list);
		}
		for (const ControlsReminder& reminder : this->controls_reminders_)
		{
			reminder.heading->draw(draw_list);
			reminder.text->draw(draw_list);
		}
	}

	draw_list.set_filter(TextureFilter::point);
}
