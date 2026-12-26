#include "game/pch.h"
#include "game/objects/level/level.h"
#include "game/config/presentation/presentation.h"
#include "game/objects/terrain/crude_drawing.h"
#include "game/objects/hud/player_identity_hud.h"
#include "engine/render/text_encoding.h"

using namespace labrador;

// Level's developer tools (level.h, "Developer tools"): overlays, station
// labels and the per-player cheats (Debug-only callers), plus set_arena_view
// and place_player which also serve Release replay/arena-capture and
// practice-loadout paths. Present in every build.

void Level::set_overlays(const LevelOverlays& overlays)
{
	this->overlays_ = overlays;
	this->refresh_station_labels();
}

void Level::refresh_station_labels()
{
	const StationLabelPresentation& look = this->presentation_->debug_overlay().station_label;
	if (this->overlays_.stations && this->station_labels_.empty() && !this->stations_.empty())
	{
		for (const LevelStation& station : this->stations_)
		{
			const bool hidden = false;
			this->station_labels_.push_back(this->scene_->add(std::make_unique<UiText>(
				station.name, widen(station.name), look.font, station.position + look.offset,
				this->render_resources_, CrudeDrawing::premultiplied(look.colour), hidden,
				look.scale)));
		}
		// Admit them now, so a paused match shows them too. This runs between
		// world updates, when every tick's own additions have been admitted
		// and its retirements made, so the labels are all this tick ends.
		this->end_scene_tick();
	}
	// The scene never retires a plain object, so off is set_hidden, which
	// skips the draw and keeps the words, the box and the colour. The colour
	// is premultiplied because the blend is (ONE, INV_SRC_ALPHA) and the tint
	// multiplies the texel as given (engine/render/renderer.h, draw_text).
	for (std::size_t index = 0; index < this->station_labels_.size(); ++index)
	{
		UiText& label = *this->station_labels_[index];
		label.set_position(this->stations_[index].position + look.offset);
		label.set_scale(look.scale);
		label.set_colour(CrudeDrawing::premultiplied(look.colour));
		label.set_hidden(!this->overlays_.stations);
	}
}

int Level::station_label_count() const
{
	return static_cast<int>(this->station_labels_.size());
}

const UiText& Level::station_label(int index) const
{
	return *this->station_labels_.at(static_cast<std::size_t>(index));
}

void Level::set_arena_view(bool on)
{
	this->arena_view_ = on;
	this->refresh_views();
}

bool Level::arena_view() const
{
	return this->arena_view_;
}

int Level::scene_view_count() const
{
	return this->scene_->view_count();
}

const Scene::View& Level::scene_view(int index) const
{
	return this->scene_->view(index);
}

const Camera& Level::overview_camera() const
{
	return this->zoom_out_finish_camera_;
}

void Level::set_seat_labels(std::vector<std::wstring> labels)
{
	this->identity_->set_seat_labels(std::move(labels), this->players_, this->roster_);
}

int Level::projectile_count() const
{
	return this->projectile_count_;
}

int Level::collision_object_count() const
{
	return static_cast<int>(this->scene_->collision_objects().size());
}

void Level::set_players_showing_debug(bool showing)
{
	for (Player* player : this->players_)
	{
		player->set_showing_debug(showing);
	}
}

void Level::set_player_cheats(bool damage_immune, bool infinite_ammo)
{
	for (Player* player : this->players_)
	{
		player->set_damage_immune(damage_immune);
		player->set_infinite_ammo(infinite_ammo);
	}
}

bool Level::place_player(int participant, const Vector2F& top_left)
{
	if (participant < 0 || participant >= this->player_count())
	{
		return false;
	}
	Player* player = this->players_[static_cast<size_t>(participant)];
	if (player->state() == PlayerState::dead)
	{
		player->force_respawn();
		this->identity_->emphasise(static_cast<size_t>(participant));
	}
	player->place_at(top_left);
	player->update_weapon_position();
	this->refresh_player_cameras();
	this->refresh_views();
	return true;
}

bool Level::respawn_player(int participant)
{
	if (participant < 0 || participant >= this->player_count())
	{
		return false;
	}
	Player* player = this->players_[static_cast<size_t>(participant)];
	const bool was_dead = player->state() == PlayerState::dead;
	player->force_respawn();
	if (was_dead)
	{
		this->identity_->emphasise(static_cast<size_t>(participant));
	}
	player->update_weapon_position();
	this->refresh_player_cameras();
	this->refresh_views();
	return true;
}

bool Level::kill_player(int participant)
{
	if (participant < 0 || participant >= this->player_count())
	{
		return false;
	}
	this->players_[static_cast<size_t>(participant)]->kill();
	return true;
}
