#include "game/pch.h"
#include "game/config/crt_trial.h"
#include "game/objects/opening/match_opening.h"
#include "game/carried/removed_members.h"
#include "game/objects/level/level_inputs.h"
#include "game/objects/level/match_audio.h"
#include "game/objects/player/player.h"
#include "game/objects/team_colour.h"
#include "game/config/presentation/presentation.h"
#include "game/config/tuning.h"
#include "game/config/play_settings.h"
#include "engine/render/resolution_manager.h"
#include "engine/render/viewport_manager.h"
#include "engine/scene/scene.h"
#include <algorithm>
#include <cmath>

using namespace labrador;

// The opening before the split (docs/backstory.md, "Opening"): the person's
// monitor, the person in front of it, the two colours tried on the two halves
// and undone, the person leaving, then the countdown in the picture and the
// push through the glass. None of it touches the simulation: the players are
// not updated until the countdown is over, as before.

namespace
{
	RectangleF lerp(const RectangleF& from, const RectangleF& to, float amount)
	{
		return RectangleF(from.x + (to.x - from.x) * amount,
			from.y + (to.y - from.y) * amount,
			from.width + (to.width - from.width) * amount,
			from.height + (to.height - from.height) * amount);
	}

	Vector2F lerp(const Vector2F& from, const Vector2F& to, float amount)
	{
		return from + (to - from) * amount;
	}

	float smooth(float amount)
	{
		const float t = std::clamp(amount, 0.0f, 1.0f);
		return t * t * (3.0f - 2.0f * t);
	}

	// How far into a span of `length` seconds starting at `start` the opening is.
	float through(float time, float start, float length)
	{
		return length > 0.0f ? std::clamp((time - start) / length, 0.0f, 1.0f) :
			(time >= start ? 1.0f : 0.0f);
	}

	// Of each preview: the cursor reaches the swatch, then the colour shows.
	constexpr float reach = 0.4f;
	constexpr float opening_stand = 0.35f;
	constexpr float reveal_sit = 0.6f;

	bool crossed(float before, float after, float edge)
	{
		return before < edge && after >= edge;
	}

	// The opening's edges in seconds, each the one before plus its span, so the
	// beat, its sounds and its length agree to the bit.
	struct OpeningTimes
	{
		float first = 0.0f;  // the cursor sets off for colour A
		float second = 0.0f; // and for colour B
		float undo = 0.0f;
		float leave = 0.0f;  // the sigh; then out of the chair and the room
		float end = 0.0f;    // the countdown starts
	};

	OpeningTimes opening_times(const OpeningTuning& timing)
	{
		OpeningTimes times;
		times.first = timing.settle;
		times.second = times.first + timing.preview;
		times.undo = times.second + timing.preview;
		times.leave = times.undo + timing.undo;
		times.end = times.leave + timing.leave;
		return times;
	}

	// The reveal's edges in seconds, built the same way.
	struct RevealTimes
	{
		float first = 0.0f;  // seated; the cursor sets off for colour A
		float second = 0.0f; // and for colour B
		float decide = 0.0f; // wavering between the two
		float click = 0.0f;
		float leave = 0.0f;  // the coverage has shown; the person goes
		float gone = 0.0f;   // out of the room; the teams react
	};

	RevealTimes reveal_times(const RevealTuning& timing)
	{
		RevealTimes times;
		times.first = timing.walk_in;
		times.second = times.first + timing.hover;
		times.decide = times.second + timing.hover;
		times.click = times.decide + timing.decide;
		times.leave = times.click + timing.show;
		times.gone = times.leave + timing.leave;
		return times;
	}
}

MatchOpening::MatchOpening(const LevelServices& services, const std::string& sound_bank_name,
	const TeamColour* team_colours, MatchAudio* audio, BotRandom persona, bool quick,
	const std::vector<Player*>& players) :
	colourwars::SoundBankObject(sound_bank_name, services.audio_resources),
	match_(&services.tuning->match()),
	presentation_(services.presentation),
	resolution_manager_(services.resolution_manager),
	viewport_manager_(services.viewport_manager),
	preferences_(services.preferences),
	crt_runtime_(services.crt_runtime),
	team_colours_(team_colours),
	audio_(audio)
{
	const Presentation* presentation = services.presentation;
	RenderResources* render_resources = services.render_resources;
	const OpeningPresentation& look = presentation->opening();
	this->monitor_ = std::make_unique<Monitor>(&look, render_resources,
		MonitorPersona::roll(look, persona));
	this->silhouette_ = std::make_unique<Silhouette>(&look, render_resources);
	this->cursor_ = std::make_unique<ScreenCursor>(&look, render_resources);
	this->acting_ = std::make_unique<FigureActing>(&look, &presentation->respawn_redraw(),
		render_resources);
	this->reveal_text_ = std::make_unique<const MenuResultsText>(presentation->menu_text().results);
	this->reveal_art_ = std::make_unique<RevealArt>(&look, render_resources);
	this->hover_sound_ = this->resolve_wave(this->match_->hover_sound.name);
	this->click_sound_ = this->resolve_wave(this->match_->click_sound.name);
	this->close_sound_ = this->resolve_wave(this->match_->close_sound.name);
	// A quick rematch starts with the colours being tried.
	this->opening_time_ = quick ? this->match_->opening.settle : 0.0f;
	this->colour_players(players, false, false);
}

MatchOpening::~MatchOpening() = default;

void MatchOpening::set_picture(const RectangleF& bounds, float middle)
{
	this->picture_bounds_ = bounds;
	this->picture_middle_ = middle;
}

MatchOpening::OpeningBeat MatchOpening::opening_beat() const
{
	const OpeningTuning& timing = this->match_->opening;
	const float time = this->opening_time_;
	const OpeningTimes times = opening_times(timing);
	const float first = times.first;
	const float second = times.second;
	const float undo = times.undo;
	const float leave = times.leave;

	OpeningBeat beat;
	const float a = through(time, first, timing.preview);
	const float b = through(time, second, timing.preview);
	beat.previewing_a = time >= first && time < second && a >= reach;
	beat.previewing_b = time >= second && time < undo && b >= reach;
	beat.picker = time >= first && time < undo;
	beat.cursor_at_a = smooth(a / reach);
	beat.cursor_at_b = smooth(b / reach);
	beat.cursor_back = smooth(through(time, undo, timing.undo));

	// The sigh, then out of the chair, then out of the room.
	const float leaving = through(time, leave, timing.leave);
	beat.pose.sigh = std::sin(std::clamp(leaving / opening_stand, 0.0f, 1.0f) * pi);
	beat.pose.stand = smooth((leaving - opening_stand) / 0.25f);
	beat.pose.leave = smooth((leaving - 0.6f) / 0.4f);
	return beat;
}

float MatchOpening::opening_length() const
{
	return opening_times(this->match_->opening).end;
}

bool MatchOpening::intro_showing(const OpeningClock& clock)
{
	return clock.state == LevelState::opening ||
		(clock.state == LevelState::start_countdown && clock.intro_countdown);
}

float MatchOpening::push_ratio(const OpeningClock& clock) const
{
	if (clock.state != LevelState::start_countdown || !clock.intro_countdown)
	{
		return 0.0f;
	}
	const float push = this->match_->opening.push;
	return smooth(1.0f - clock.start_timer / push);
}

float MatchOpening::glass_push(const OpeningClock& clock) const
{
	if (reveal_showing(clock) && clock.state == LevelState::zoom_out)
	{
		// Back out of the panes into the glass, the push in reverse.
		return 1.0f - smooth(clock.zoom_ratio);
	}
	return this->push_ratio(clock);
}

RectangleF MatchOpening::intro_screen(const OpeningClock& clock) const
{
	// The glass grows to fill the window as the view pushes through it.
	const RectangleF window(Vector2F::zero, this->resolution_manager_->resolution_vec());
	return this->monitor_->screen_for_glass(
		lerp(this->monitor_->glass(window), window, this->glass_push(clock)));
}

void MatchOpening::colour_players(const std::vector<Player*>& players, bool team_a, bool team_b)
{
	for (Player* player : players)
	{
		player->set_coloured(player->team() == PlayerTeam::a ? team_a : team_b,
			this->presentation_->opening().figure_grey);
	}
}

void MatchOpening::skip(const std::vector<Player*>& players)
{
	// Do not advance through the remaining story beats on a skip, or let a
	// bypassed story cue follow the person into the split countdown.
	this->audio_->set_room_tone(false);
	this->audio_->sigh_sound().stop();
	this->audio_->chair_sound().stop();
	this->audio_->undo_sound().stop();
	this->audio_->colour_in_sound().stop();
	this->audio_->glass_in_sound().stop();
	this->audio_->skip_sound().play(false,
		this->match_->skip_sound.volume);
	this->colour_players(players, true, true);
}

MatchOpening::Step MatchOpening::update_opening(float dt, bool skip_requested,
	const std::vector<Player*>& players)
{
	if (skip_requested)
	{
		this->skip(players);
		return Step::countdown;
	}
	// Room sound belongs to the monitor, including a quick opening. Starting
	// here keeps construction and stationary presentation updates silent.
	this->audio_->set_room_tone(true);
	const float before = this->opening_time_;
	this->opening_time_ += dt;
	const MatchTuning& match = *this->match_;
	const OpeningTuning& timing = match.opening;
	const OpeningTimes times = opening_times(timing);
	const float undo = times.undo;
	const float leave = times.leave;
	// The cursor reaches each swatch before that half receives its colour.
	// Test the actual timeline edges so a long update does not lose either.
	for (const float edge : { times.first + reach * timing.preview,
		times.second + reach * timing.preview })
	{
		if (crossed(before, this->opening_time_, edge))
		{
			this->play_wave(this->hover_sound_, match.hover_sound.volume);
		}
	}
	if (crossed(before, this->opening_time_, undo))
	{
		this->audio_->undo_sound().play(false, match.undo_sound.volume);
	}
	if (crossed(before, this->opening_time_, leave))
	{
		this->audio_->sigh_sound().play(false, match.sigh_sound.volume);
	}
	if (crossed(before, this->opening_time_, leave + opening_stand * timing.leave))
	{
		this->audio_->chair_sound().play(false, match.chair_sound.volume);
	}
	if (this->opening_time_ >= this->opening_length())
	{
		// The figures come alive in their colours as the countdown starts.
		this->audio_->colour_in_sound().play(false,
			match.colour_in_sound.volume);
		this->colour_players(players, true, true);
		return Step::intro_countdown;
	}
	// Each team sees itself in colour only while its own half is previewed.
	const OpeningBeat beat = this->opening_beat();
	this->colour_players(players, beat.previewing_a, beat.previewing_b);
	return Step::stay;
}

void MatchOpening::add_intro_views(Scene& scene, const std::vector<int>& view_participants,
	const std::vector<Player*>& players, const OpeningClock& clock) const
{
	const RectangleF screen = this->intro_screen(clock);
	const RectangleF picture = this->monitor_->picture(screen);
	const float push = this->glass_push(clock);
	if (push <= 0.0f)
	{
		const Viewport view(picture);
		scene.add_view(view, Camera::frame(this->picture_bounds_, view));
		return;
	}
	// One view per human, all the whole picture at first, each flying out to
	// its own pane and its own camera.
	for (size_t i = 0; i < view_participants.size(); ++i)
	{
		const RectangleF pane = Viewport(this->viewport_manager_->player_viewport(
			static_cast<int>(i)).pixel_rect()).rectangle();
		const Viewport view(lerp(picture, pane, push));
		scene.add_view(view, colourwars::intermediate_camera(
			Camera::frame(this->picture_bounds_, view),
			players[static_cast<std::size_t>(view_participants[i])]->camera(), push));
	}
}

void MatchOpening::draw(Renderer& renderer, const Scene& scene, const OpeningClock& clock,
	const std::vector<Player*>& players,
	const std::function<void(DrawList&)>& draw_countdown) const
{
	const Viewport fullscreen = this->viewport_manager_->fullscreen_viewport();
	const RectangleF window(Vector2F::zero, this->resolution_manager_->resolution_vec());
	const RectangleF screen = this->intro_screen(clock);

	// Behind the picture: the scene's first view continues this list.
	if (renderer.view_count() == 0)
	{
		renderer.set_view_count(1);
	}
	DrawList behind = renderer.view(renderer.view_count() - 1);
	behind.set_viewport(fullscreen);
	behind.set_camera(Camera::default_camera);
	behind.set_filter(TextureFilter::point);
	this->monitor_->draw(behind, screen);

	// Each view's figures act in that view's own camera.
	scene.draw(renderer,
		[this, &players](int /*view*/, DrawList& list) { this->draw_acting(list, players); });

	if (crt_trial::enabled(this->crt_runtime_) && !this->preferences_->reduce_effects)
	{
		const auto glass = this->monitor_->glass(screen);
		renderer.set_post_values(PostEffect::crt,
			crt_values(crt_trial::settings(this->presentation_->opening().crt_trial, glass),
				renderer.back_buffer_size()));
		// Physical foreground and authored UI stay sharp. The film affects
		// only the monitor's already-drawn picture, not the person or menus.
		renderer.begin_overlay();
	}

	// In front: the last view executes after every other.
	DrawList front = renderer.view(renderer.view_count() - 1);
	if (reveal_showing(clock))
	{
		this->draw_reveal(front, screen, clock);
		return;
	}
	if (clock.state != LevelState::opening)
	{
		front.set_viewport(fullscreen);
		front.set_camera(Camera::default_camera);
		front.set_filter(TextureFilter::point);
		this->monitor_->draw_front_details(front, screen);
		draw_countdown(front);
		return;
	}

	const OpeningBeat beat = this->opening_beat();
	if (beat.previewing_a || beat.previewing_b)
	{
		// The preview over its team's half, in the picture's own space.
		const RectangleF picture = this->monitor_->picture(screen);
		const Viewport view(picture);
		const Camera camera = Camera::frame(this->picture_bounds_, view);
		const RectangleF visible = camera.visible_rectangle(view);
		const float middle = std::clamp(this->picture_middle_, visible.x, visible.right());
		const RectangleF half = beat.previewing_a ?
			RectangleF(visible.x, visible.y, middle - visible.x, visible.height) :
			RectangleF(middle, visible.y, visible.right() - middle, visible.height);
		front.set_viewport(view);
		front.set_camera(camera);
		this->monitor_->draw_preview(front,
			half, this->team_colours_->team_colour(
				beat.previewing_a ? PlayerTeam::a : PlayerTeam::b));
	}
	front.set_viewport(fullscreen);
	front.set_camera(Camera::default_camera);
	front.set_filter(TextureFilter::point);
	this->monitor_->draw_front_details(front, screen);
	this->monitor_->draw_close_button(front, screen);
	if (beat.picker)
	{
		this->monitor_->draw_picker(front, screen,
			this->team_colours_->team_colour(PlayerTeam::a),
			this->team_colours_->team_colour(PlayerTeam::b));
	}

	// From the middle of the picture to each swatch, then back.
	const RectangleF picture = this->monitor_->picture(screen);
	const Vector2F rest = picture.position() + Vector2F(picture.width * 0.62f, picture.height * 0.4f);
	const Vector2F a = this->monitor_->swatch(screen, 0).center();
	const Vector2F b = this->monitor_->swatch(screen, 1).center();
	Vector2F cursor = lerp(rest, a, beat.cursor_at_a);
	cursor = lerp(cursor, b, beat.cursor_at_b);
	cursor = lerp(cursor, rest, beat.cursor_back);
	this->cursor_->draw(front, cursor, window.height);

	this->silhouette_->draw(front, window, this->monitor_->persona(), beat.pose);
}

// ---------------------------------------------------------------------------
// The reveal (docs/backstory.md, "The reveal"): the views pull back out of the
// panes into the same monitor, the same person comes back and sits down,
// hovers each colour over the whole picture, wavers, and clicks the winner;
// the slot fills and the coverage shows; the person leaves. With no winner
// (in practice, nothing painted) there is nothing to choose: the person
// looks, then closes the program without saving.

bool MatchOpening::reveal_showing(const OpeningClock& clock)
{
	return clock.state == LevelState::zoom_out ||
		clock.state == LevelState::overview || clock.state == LevelState::finished;
}

float MatchOpening::reveal_length() const
{
	const RevealTuning& timing = this->match_->reveal;
	// Once the program is closed nobody is left to celebrate.
	const float react = this->winner_ == PlayerTeam::none ? 0.0f : timing.react;
	return reveal_times(timing).gone + react;
}

void MatchOpening::restore_colours(const std::vector<Player*>& players)
{
	this->colour_players(players, true, true);
}

void MatchOpening::skip_reveal(const std::vector<Player*>& players)
{
	this->audio_->set_room_tone(false);
	this->audio_->chair_sound().stop();
	this->audio_->celebrate_sound().stop();
	this->audio_->slump_sound().stop();
	this->reveal_time_ = this->reveal_length();
	this->update_acting(0.0f, OpeningClock{ LevelState::finished, false, 0.0f, 1.0f }, players);
}

void MatchOpening::start_reveal(const LevelEndInfo& end_info)
{
	this->audio_->set_room_tone(true);
	this->end_info_ = end_info;
	this->winner_ = this->end_info_.winning_team();
	this->reveal_time_ = 0.0f;
}

MatchOpening::RevealBeat MatchOpening::reveal_beat() const
{
	const RevealTuning& timing = this->match_->reveal;
	const float time = this->reveal_time_;
	const RevealTimes times = reveal_times(timing);
	const float first = times.first;
	const float second = times.second;
	const float decide = times.decide;
	const float click = times.click;
	const float leave = times.leave;

	RevealBeat beat;
	// Keep the reveal silhouette tucked to the lower-right corner and compact
	// so the painted arena centre and both score cards remain unobstructed.
	beat.pose.anchor_x = 0.88f;
	beat.pose.scale = 0.54f;
	const float walking = through(time, 0.0f, timing.walk_in);
	beat.pose.leave = 1.0f - smooth(walking / reveal_sit);
	beat.pose.stand = 1.0f - smooth((walking - reveal_sit) / 0.4f);
	// Begin stepping right and back right at the verdict click so the
	// silhouette never rises across Team B's percentage card during `show`.
	const float step_back_start = click;
	const float step_back_span = std::max(0.25f, (leave + timing.leave) - step_back_start);
	const float leaving = through(time, step_back_start, step_back_span);
	if (leaving > 0.0f)
	{
		// Slide out to the right while easing up, keeping head clearance below the score cards.
		beat.pose.leave = smooth(leaving / 0.75f);
		beat.pose.stand = smooth(leaving / 0.55f) * 0.45f;
	}

	const float a = through(time, first, timing.hover);
	const float b = through(time, second, timing.hover);
	beat.cursor_at_a = smooth(a / reach);
	beat.cursor_at_b = smooth(b / reach);
	beat.showing_a = time >= first && time < second && a >= reach;
	beat.showing_b = time >= second && time < decide && b >= reach;
	beat.picker = time >= first;
	// Back and forth between the two, faster as it goes, until the click.
	const float wavering = through(time, decide, timing.decide);
	beat.waver = time >= decide && time < click ?
		0.5f - 0.5f * std::cos(wavering * wavering * 3.14159265f * 5.0f) : 0.0f;
	beat.clicked = time >= click;
	return beat;
}

bool MatchOpening::update_reveal(float dt, const std::vector<Player*>& players)
{
	const float before_time = this->reveal_time_;
	this->reveal_time_ += dt;
	const MatchTuning& match = *this->match_;
	const RevealTuning& timing = match.reveal;
	const RevealTimes times = reveal_times(timing);
	const float click = times.click;
	const float leave = times.leave;
	const bool closing = this->winner_ == PlayerTeam::none;
	if (crossed(before_time, this->reveal_time_, reveal_sit * timing.walk_in))
	{
		this->audio_->chair_sound().play(false, match.chair_sound.volume);
	}
	// A draw moves to the close button and shows no colour swatches.
	if (!closing)
	{
		for (const float edge : { times.first + reach * timing.hover,
			times.second + reach * timing.hover })
		{
			if (crossed(before_time, this->reveal_time_, edge))
			{
				this->play_wave(this->hover_sound_, match.hover_sound.volume);
			}
		}
	}
	if (crossed(before_time, this->reveal_time_, click))
	{
		this->play_wave(closing ? this->close_sound_ : this->click_sound_,
			closing ? match.close_sound.volume : match.click_sound.volume);
	}
	if (crossed(before_time, this->reveal_time_, leave))
	{
		this->audio_->chair_sound().play(false, match.chair_sound.volume);
	}
	// The picture stays silent while the person is in the room. Each team
	// gets one reaction after they leave, staggered by ~0.75s so winner cheer
	// and loser slump stay distinct instead of clashing on the same tick.
	const float slump_offset = std::min(0.75f, timing.react * 0.5f);
	if (!closing && crossed(before_time, this->reveal_time_, times.gone))
	{
		const bool winners = std::any_of(players.begin(), players.end(),
			[this](const Player* player) { return player->team() == this->winner_; });
		if (winners)
		{
			this->audio_->celebrate_sound().play(false,
				match.celebrate_sound.volume);
		}
	}
	if (!closing && crossed(before_time, this->reveal_time_, times.gone + slump_offset))
	{
		const bool losers = std::any_of(players.begin(), players.end(),
			[this](const Player* player) { return player->team() != this->winner_; });
		if (losers)
		{
			this->audio_->slump_sound().play(false,
				match.slump_sound.volume);
		}
	}
	if (this->reveal_time_ >= this->reveal_length())
	{
		this->audio_->set_room_tone(false);
		return true;
	}
	return false;
}

void MatchOpening::draw_reveal(DrawList& front, const RectangleF& screen,
	const OpeningClock& clock) const
{
	if (clock.state == LevelState::zoom_out)
	{
		front.set_viewport(this->viewport_manager_->fullscreen_viewport());
		front.set_camera(Camera::default_camera);
		front.set_filter(TextureFilter::point);
		this->monitor_->draw_front_details(front, screen);
		return;
	}
	const RectangleF window(Vector2F::zero, this->resolution_manager_->resolution_vec());
	const Viewport fullscreen = this->viewport_manager_->fullscreen_viewport();
	const RevealBeat beat = this->reveal_beat();
	const float click_age = beat.clicked ?
		this->reveal_time_ - reveal_times(this->match_->reveal).click : -1.0f;
	const Colour colour_a = this->team_colours_->team_colour(PlayerTeam::a);
	const Colour colour_b = this->team_colours_->team_colour(PlayerTeam::b);
	const RectangleF picture = this->monitor_->picture(screen);

	const bool closing = this->winner_ == PlayerTeam::none;
	if (!closing && (beat.showing_a || beat.showing_b))
	{
		// The whole picture this time: the person is deciding, not trying.
		const Viewport view(picture);
		const Camera camera = Camera::frame(this->picture_bounds_, view);
		front.set_viewport(view);
		front.set_camera(camera);
		this->monitor_->draw_preview(front, camera.visible_rectangle(view),
			beat.showing_a ? colour_a : colour_b);
	}
	front.set_viewport(fullscreen);
	front.set_camera(Camera::default_camera);
	front.set_filter(TextureFilter::point);
	const Vector2F rest = picture.position() + Vector2F(picture.width * 0.62f, picture.height * 0.4f);
	if (closing)
	{
		// Stares at the empty picture, moves to the close button, hesitates.
		const Vector2F close = this->monitor_->close_button(screen).center();
		const Vector2F cursor = beat.clicked ? close :
			lerp(rest, close, beat.cursor_at_b);
		if (beat.clicked)
		{
			this->monitor_->draw_closed(front, screen);
		}
		this->monitor_->draw_front_details(front, screen);
		if (!beat.clicked)
		{
			this->monitor_->draw_close_button(front, screen);
		}
		this->cursor_->draw(front, cursor, window.height, click_age, this->preferences_->reduce_effects);
		this->silhouette_->draw(front, window, this->monitor_->persona(), beat.pose);
		return;
	}

	this->monitor_->draw_front_details(front, screen);
	this->monitor_->draw_close_button(front, screen);
	if (beat.picker)
	{
		this->monitor_->draw_picker(front, screen, colour_a, colour_b);
	}
	if (beat.clicked)
	{
		this->monitor_->draw_saved(front, screen, this->team_colours_->team_colour(this->winner_));
	}

	const Vector2F a = this->monitor_->swatch(screen, 0).center();
	const Vector2F b = this->monitor_->swatch(screen, 1).center();
	Vector2F cursor = lerp(rest, a, beat.cursor_at_a);
	cursor = lerp(cursor, b, beat.cursor_at_b);
	cursor = lerp(cursor, a, beat.waver);
	if (beat.clicked)
	{
		cursor = this->winner_ == PlayerTeam::a ? a : b;
	}

	if (beat.clicked)
	{
		// The coverage, each half's number in its own colour.
		const OpeningPresentation& look = this->presentation_->opening();
		const std::wstring texts[2] = { this->end_info_.team_a_percentage_string(*this->reveal_text_),
			this->end_info_.team_b_percentage_string(*this->reveal_text_) };
		const Colour colours[2] = { colour_a, colour_b };
		for (int side = 0; side < 2; ++side)
		{
			const float height = std::min(picture.height * 0.45f,
				look.percent_height * window.height /
				(1.0f - look.reveal_art.padding * 2.0f - look.reveal_art.shadow_offset));
			const Vector2F centre(picture.x + picture.width * (side == 0 ? 0.25f : 0.75f),
				picture.y + picture.height * 0.32f);
			const Vector2F size(picture.width * 0.46f, height);
			this->reveal_art_->draw(front, RectangleF(centre - size * 0.5f, size),
				texts[side], colours[side], click_age, this->preferences_->reduce_effects);
		}
		front.set_filter(TextureFilter::point);
	}

	this->cursor_->draw(front, cursor, window.height, click_age, this->preferences_->reduce_effects);
	this->silhouette_->draw(front, window, this->monitor_->persona(), beat.pose);
}

// ---------------------------------------------------------------------------
// The figures' acting: as they come alive they look at their hands, then
// across at the other side; while the person is back they freeze, but cheat;
// alone again, the winners celebrate and the losers slump.

void MatchOpening::update_acting(float dt, const OpeningClock& clock,
	const std::vector<Player*>& players)
{
	FigureAct act = FigureAct::none;
	if (clock.state == LevelState::start_countdown && clock.intro_countdown)
	{
		const float countdown = this->match_->countdown;
		const float alive = countdown > 0.0f ? 1.0f - clock.start_timer / countdown : 1.0f;
		act = alive < 0.35f ? FigureAct::look_at_hands :
			alive < 0.7f ? FigureAct::look_across : FigureAct::none;
	}
	else if (clock.state == LevelState::overview || clock.state == LevelState::finished)
	{
		const RevealTuning& timing = this->match_->reveal;
		const bool alone = this->reveal_time_ >= reveal_times(timing).gone;
		// A draw is nobody's to celebrate.
		act = !alone ? FigureAct::cheat :
			this->winner_ != PlayerTeam::none ? FigureAct::celebrate : FigureAct::none;
	}
	if (clock.state != LevelState::finished)
	{
		this->act_time_ += dt;
	}

	const OpeningPresentation& look = this->presentation_->opening();
	const bool reduce = this->preferences_ != nullptr && this->preferences_->reduce_effects;
	this->acts_.assign(players.size(), FigureAct::none);
	for (size_t participant = 0; participant < players.size(); ++participant)
	{
		Player* player = players[participant];
		FigureAct mine = act;
		if (mine == FigureAct::celebrate && this->winner_ != PlayerTeam::none &&
			player->team() != this->winner_)
		{
			mine = FigureAct::slump;
		}
		this->acts_[participant] = mine;

		// Each figure out of step with the others.
		const float time = this->act_time_ + static_cast<float>(participant) * 0.37f;
		const float height = player->rectangle().height;
		FigurePose pose;
		pose.whole = reveal_showing(clock);
		switch (mine)
		{
		case FigureAct::cheat:
			// Knees shaking: a jitter of the whole figure, a few times a second.
			// Suppressed under Reduce effects.
			if (!reduce)
			{
				pose.offset.x = (static_cast<int>(time * 18.0f) % 2 == 0 ? 1.0f : -1.0f) *
					look.shake * player->rectangle().width;
			}
			break;
		case FigureAct::celebrate:
			// Landed once the results are up, or kept still under Reduce effects.
			pose.offset.y = (reduce || clock.state == LevelState::finished) ? 0.0f :
				-std::abs(std::sin(time * pi * 2.2f)) * look.hop * height;
			pose.tool = false;
			break;
		case FigureAct::slump:
			pose.squash = look.slump;
			break;
		default:
			break;
		}
		player->set_pose(pose);
	}
}

void MatchOpening::draw_acting(DrawList& list, const std::vector<Player*>& players) const
{
	if (this->acts_.size() != players.size())
	{
		return;
	}
	for (size_t index = 0; index < players.size(); ++index)
	{
		const Player* player = players[index];
		const FigureAct act = this->acts_[index];
		if (act == FigureAct::none ||
			(player->state() == PlayerState::dead && !player->drawn_whole()))
		{
			continue;
		}
		const RectangleF figure = player->figure_canvas(player->posed_rectangle());
		const bool right = player->facing_right();
		const float time = this->act_time_ + static_cast<float>(index) * 0.37f;
		const float across = player->team() == PlayerTeam::a ? 1.0f : -1.0f;
		// The eyes sit where the match's person drew them (FigurePerson).
		// Skip the stroke allocation when celebrating (eyes are not drawn).
		switch (act)
		{
		case FigureAct::look_at_hands:
			this->acting_->draw_eyes(list, figure, right, Vector2F(right ? 0.6f : -0.6f, 1.0f),
				player->drawn_strokes());
			break;
		case FigureAct::look_across:
			this->acting_->draw_eyes(list, figure, right, Vector2F(across, 0.0f),
				player->drawn_strokes());
			break;
		case FigureAct::cheat:
		{
			const bool reduce = this->preferences_ != nullptr && this->preferences_->reduce_effects;
			if (reduce)
			{
				this->acting_->draw_eyes(list, figure, right,
					Vector2F(across, -0.2f), player->drawn_strokes());
			}
			else
			{
				// Darting: one side, then the other, never at the person.
				this->acting_->draw_eyes(list, figure, right,
					Vector2F(std::sin(time * 4.3f) > 0.0f ? 1.0f : -1.0f, -0.2f),
					player->drawn_strokes());
				this->acting_->draw_sweat(list, figure, right, time);
			}
			break;
		}
		case FigureAct::slump:
			this->acting_->draw_eyes(list, figure, right, Vector2F(0.0f, 1.0f),
				player->drawn_strokes());
			break;
		default:
			break;
		}
	}
}
