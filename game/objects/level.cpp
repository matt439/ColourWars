#include "game/pch.h"
#include "game/objects/level.h"
#include "game/objects/backdrop_splats.h"
#include "game/objects/pitch_variation.h"
#include "game/carried/removed_members.h"
#include "game/config/presentation/presentation.h"
#include "game/input/input_slots.h"
#include "game/objects/structure.h"
#include "game/objects/projectile_ball.h"
#include "game/objects/projectile_grenade.h"
#include "game/ai/match_bot_driver.h"
#include "game/objects/level_bot_world.h"
#include "game/objects/teammate_markers.h"
#include "game/objects/player_identity_hud.h"
#include "game/objects/match_audio.h"
#include "game/objects/countdown_cards.h"
#include "game/objects/match_opening.h"
#include <algorithm>
#include <cstddef>
#include <cmath>
#include <stdexcept>

using namespace labrador;

Level::GrenadeBurstAudio::GrenadeBurstAudio(const std::string& bank,
	const AudioResources* audio, const std::string& wave_name) :
	colourwars::SoundBankObject(bank, audio),
	wave_(this->resolve_wave(wave_name))
{
}

void Level::GrenadeBurstAudio::play(int owner, float volume)
{
	if (!this->wave_.valid()) { return; }
	const float pitch = colourwars::deterministic_pitch_offset(
		this->pitch_counter_, owner, 0.06f);
	this->play_wave(this->wave_, volume, pitch);
}

Level::Level(LevelWorld world, const LevelServices& services, LevelStage stage, LevelMatch round_setup) :
	colourwars::SoundBankObject(stage.audio.sound_bank_name, services.audio_resources),
	scene_(std::move(world.scene)),
	paint_fill_(std::move(world.paint_fill)),
	players_(std::move(world.players)),
	stations_(std::move(stage.stations)),
	viewport_dividers_(std::move(world.viewport_dividers)),
	resolution_manager_(services.resolution_manager),
	viewport_manager_(services.viewport_manager),
	cursor_marker_(services.presentation, services.resolution_manager),
	backdrop_splats_(world.backdrop_splats),
	team_colours_(round_setup.team_colours),
	tuning_(services.tuning),
	camera_bounds_(stage.camera_bounds),
	zoom_out_start_bounds_(stage.zoom_out_start_bounds),
	zoom_out_finish_bounds_(stage.zoom_out_finish_bounds)
{
	const GameTuning* tuning = services.tuning;
	const Presentation* presentation = services.presentation;
	RenderResources* render_resources = services.render_resources;
	const AudioResources* audio_resources = services.audio_resources;
	const MatchSetup* roster = round_setup.roster;
	this->preferences_ = services.preferences;
    this->crt_runtime_ = services.crt_runtime;
	this->presentation_ = presentation;
	this->render_resources_ = render_resources;
	this->roster_.resize(this->players_.size());
	if (roster != nullptr)
	{
		if (roster->player_settings().size() != this->players_.size())
		{ throw std::invalid_argument("Level roster must match its participants"); }
		this->roster_ = roster->player_settings();
	}
	this->participant_views_.assign(this->players_.size(), -1);
	this->identity_ = std::make_unique<PlayerIdentityHud>(presentation, render_resources,
		services.preferences, this->players_.size());
	for (std::size_t participant = 0; participant < this->players_.size(); ++participant)
	{
		if (this->roster_[participant].controller == PlayerController::human)
		{
			this->participant_views_[participant] = static_cast<int>(this->view_participants_.size());
			this->view_participants_.push_back(static_cast<int>(participant));
		}
		else
		{
			this->identity_->add_bot_text(participant, this->roster_[participant].difficulty);
		}
	}
	if (this->view_participants_.empty())
	{ throw std::invalid_argument("Level requires at least one human view"); }
	this->bot_world_ = std::make_unique<LevelBotWorld>(*this->scene_, this->players_, this->structures_,
		this->projectiles_, this->paint_fill_.get(), &this->timer_, !stage.lessons.empty());
	if (roster != nullptr && roster->bot_count() != 0)
	{ this->bot_driver_ = std::make_unique<MatchBotDriver>(tuning, *roster, round_setup.random.bot_seed()); }
	this->cards_ = std::make_unique<CountdownCards>(stage.name, &tuning->match(), presentation,
		this->resolution_manager_, render_resources, services.input_bindings);
	this->identity_->create_badge();
	this->teammate_markers_ = std::make_unique<TeammateMarkers>(&presentation->hud(), render_resources,
		this->viewport_manager_, services.preferences,
		this->view_participants_.size(), this->players_.size());
	this->paint_audio_ = std::make_unique<PaintAudio>(&tuning->paint(), audio_resources);
	this->blocked_shot_feedback_ = std::make_unique<BlockedShotFeedback>(
		&presentation->blocked_shot(), render_resources);
	for (Player* player : this->players_)
	{
		player->set_paint_audio(this->paint_audio_.get());
		player->set_blocked_shot_feedback(this->blocked_shot_feedback_.get());
		IdleDrip* drip = nullptr;
		const WeaponType type = player->primary_weapon().type();
		if (std::find(idle_drip_tools.begin(), idle_drip_tools.end(), type) != idle_drip_tools.end())
		{
			drip = this->scene_->add(std::make_unique<IdleDrip>(
				&presentation->idle_drip(type), render_resources, player->team_colour(),
				static_cast<uint32_t>(this->idle_drips_.size()), services.preferences));
		}
		this->idle_drips_.push_back(drip);
	}
	this->paper_ = PaperCard(presentation, this->resolution_manager_, render_resources);
	const MatchTuning& match = tuning->match();

	this->timer_ = round_setup.duration.value_or(match.duration);
	this->initial_duration_ = this->timer_;
	this->start_timer_ = match.countdown;
	this->zoom_out_timer_ = match.zoom_out;
	this->overview_timer_ = match.overview;
	const SubTuning& grenade_sub = tuning->sub(SubType::grenade);
	if (grenade_sub.burst_sound.has_value() && audio_resources != nullptr)
	{
		this->grenade_burst_audio_ = GrenadeBurstAudio(
			grenade_sub.sound_bank, audio_resources, grenade_sub.burst_sound->name);
	}
	this->elimination_burst_tuning_ = tuning->sub(SubType::grenade).burst;
	this->elimination_burst_tuning_.details.player_damage = 0.0f;
	this->elimination_burst_tuning_.details.delete_timer = 0.45f;
	this->elimination_burst_tuning_.details.size = { 42.0f, 42.0f };
	this->elimination_burst_tuning_.details.col_rect_size = { 42.0f, 42.0f };
	this->elimination_burst_strip_ = resolve_projectile_strip(
		this->elimination_burst_tuning_, *render_resources);

	this->debug_text_ = std::make_unique<DebugText>(
		render_resources, services.resolution_manager,
		&presentation->debug_overlay());
	this->interface_gameplay_ = std::make_unique<InterfaceGameplay>(
		render_resources, &presentation->hud(), &presentation->player_identity());
	this->identity_->refresh_texts(this->players_, this->roster_);
	// Resolves and registers the level's voices in their fixed order; each
	// player's tool loop and redraw pen follow, in roster order.
	this->audio_ = std::make_unique<MatchAudio>(stage.audio, audio_resources, &match, presentation);
	for (Player* player : this->players_)
	{
		player->add_voices(this->audio_->voices());
	}

	if (round_setup.opening != OpeningMode::off)
	{
		// Rolls the person, makes the monitor and the rest, resolves the
		// reveal's waves and greys the figures, in the order this always did.
		this->opening_ = std::make_unique<MatchOpening>(services, stage.audio.sound_bank_name,
			&this->team_colours_, this->audio_.get(), round_setup.random.persona(),
			round_setup.opening == OpeningMode::quick, this->players_);
		this->state_ = LevelState::opening;
	}

	this->lessons_ = PracticeLessons(std::move(stage.lessons), presentation, render_resources);
	this->build_opening_frame();
}

void Level::update(const std::vector<PlayerInputData>& commands, float dt,
    SeatInputFilter* seats)
{
    // All dynamic validation/allocation precedes layout, clocks and input/RNG.
    std::optional<HorizontalFrame> horizontal;
    if (this->has_horizontal_motion())
    {
        HorizontalMotion::validate_dt(dt);
        if (dt > 0.0f)
        {
            horizontal.emplace(this->structures_.prepare(
                dt, *this->scene_, this->players_, this->tuning_->player()));
        }
        this->structures_.publish_zero(this->players_);
    }
	this->refresh_layout();
	this->simulation_dt_ = dt;
	if (dt > 0.0f)
	{
		this->update_state(commands, dt, seats, horizontal ? &*horizontal : nullptr);
		// Chooses each figure's act for this moment and poses it.
		if (this->opening_ != nullptr)
		{
			this->opening_->update_acting(dt, this->opening_clock(), this->players_);
		}
	}
	this->intro_skip_requested_ = false;
	this->reveal_skip_requested_ = false;

	// Refresh on every path so views and overlays reflect the completed tick.
	this->refresh_views();
}

void Level::request_intro_skip()
{
	this->intro_skip_requested_ = true;
}

void Level::request_reveal_skip()
{
	this->reveal_skip_requested_ = true;
}

std::vector<SlotRumbleEvents> Level::take_rumble_events()
{
	std::vector<SlotRumbleEvents> result;
	// Complete allocation before consuming any player's pending flags.
	result.reserve(this->players_.size());
	for (Player* player : this->players_)
	{
		result.push_back({ player->player_num(), player->take_rumble_events() });
	}
	return result;
}

void Level::clear_rumble_events() noexcept
{
	for (Player* player : this->players_) { player->clear_rumble_events(); }
}

void Level::update_state(const std::vector<PlayerInputData>& commands,
	float dt, SeatInputFilter* seats, const HorizontalFrame* horizontal)
{
	if (this->state_ == LevelState::opening)
	{
		const MatchOpening::Step step = this->opening_->update_opening(
			dt, this->skip_requested(), this->players_);
		if (step != MatchOpening::Step::stay)
		{
			this->state_ = LevelState::start_countdown;
			this->intro_countdown_ = step == MatchOpening::Step::intro_countdown;
		}
		return;
	}
	if (this->intro_countdown_ && this->skip_requested())
	{
		this->skip_intro();
	}
	if (this->state_ == LevelState::start_countdown ||
		(this->state_ == LevelState::active && this->start_timer_ > -1.0f))
	{
		const bool starting = !this->countdown_started_;
		if (starting)
		{
			this->countdown_started_ = true;
			this->audio_->start_music();
		}
		const float before = this->start_timer_;
		this->start_timer_ -= dt;
		// Only the opening countdown pushes through the monitor. A long tick
		// crossing its start still owns one transition cue, never a backlog.
		if (this->intro_countdown_ && !this->glass_in_started_ &&
			this->start_timer_ <= this->tuning_->match().opening.push)
		{
			this->glass_in_started_ = true;
			this->audio_->set_room_tone(false);
			this->audio_->glass_in_sound().play(false,
				this->tuning_->match().glass_in_sound.volume);
		}
		// One cue for the displayed number, including the initial beat. A long
		// tick never queues the missed beats over GO or live play.
		if (this->start_timer_ > 0.0f &&
			(starting ||
				std::ceil(before) != std::ceil(this->start_timer_)))
		{
			const float beat = std::ceil(this->start_timer_);
			const float pitch = std::clamp((2.0f - beat) * 0.15f, -0.15f, 0.15f);
			this->audio_->countdown_sound().play(false,
				this->tuning_->match().countdown_sound.volume, pitch);
		}
		if (this->start_timer_ > 0.0f)
		{
			this->cards_->set_label(std::to_wstring(
				static_cast<int>(std::ceil(this->start_timer_))));
		}
		else
		{
			this->cards_->set_label(L"GO!");
		}

		if (this->start_timer_ <= 0.0f)
		{
			if (this->state_ == LevelState::start_countdown)
			{
				this->audio_->countdown_sound().stop();
				this->audio_->go_sound().play(false,
					this->tuning_->match().go_sound.volume);
			}
			this->state_ = LevelState::active;
			if (before > 0.0f || starting) { this->emphasise_players(); }
			this->intro_countdown_ = false;
		}
		else
		{
			return;
		}
	}
	if (this->state_ == LevelState::active)
	{
		this->update_level_logic(commands, dt, seats, horizontal);
		if (this->practice())
		{
			// Practice is solo, so the one human view is the one being taught.
			this->lessons_.update(*this->players_.at(
				static_cast<size_t>(this->view_participants_.front())));
		}
		// Practice has no clock to run out; the player leaves from pause.
		if (this->practice()) { return; }

		this->timer_ -= dt;
		if (!this->hurry_up_triggered_ && this->initial_duration_ > 30.0f &&
			this->timer_ > 0.0f && this->timer_ <= 30.0f)
		{
			this->hurry_up_triggered_ = true;
			this->audio_->enter_hurry_up();
		}
		// Sound only the current displayed second, never missed seconds after a
		// long update. Short matches also get their first positive clock cue.
		const float second = std::ceil(this->timer_);
		if (this->timer_ > 0.0f && second <= 10.0f && second != this->last_ten_second_)
		{
			this->last_ten_second_ = second;
			const float t = std::clamp((10.0f - second) / 9.0f, 0.0f, 1.0f);
			const float pitch = -0.10f + 0.40f * t;
			this->audio_->last_ten_sound().play(false,
				this->tuning_->match().last_ten_sound.volume, pitch);
		}
		if (this->timer_ <= 0.0f)
		{
			this->state_ = LevelState::zoom_out;
			this->post_match_elapsed_ = 0.0f;
			this->blocked_shot_feedback_->clear();

			// Seed the camera now: the zoom_out arm runs next tick, but refresh_views
			// already renders the newly entered state this frame.
			this->zoom_out_camera_ = this->zoom_out_start_camera_;

			this->audio_->end_music();
			// Stagger the musical sting after time_up so the whistle and sting do not collide.
			this->end_sting_pending_ = true;
			this->end_sting_delay_ = 0.45f;
			this->stop_player_sounds();
			for (Player* player : this->players_)
			{
				player->reset_tool_motion();
			}
			for (IdleDrip* drip : this->idle_drips_)
			{
				if (drip != nullptr) { drip->clear(); }
			}
			this->audio_->countdown_sound().stop();
			this->audio_->go_sound().stop();
			this->audio_->last_ten_sound().stop();
			this->audio_->time_up_sound().play(false,
				this->tuning_->match().time_up_sound.volume);
			this->audio_->zoom_out_sound().play(false,
				this->tuning_->match().zoom_out_sound.volume);
			// The scene's coverage is counted only when someone will reveal it.
			if (this->opening_ != nullptr) { this->opening_->start_reveal(this->level_end_info()); }
		}
	}
	else if (this->state_ == LevelState::zoom_out)
	{
		this->post_match_elapsed_ += dt;
		if (this->reveal_skip_requested_ && this->post_match_elapsed_ >= 0.35f)
		{
			this->finish_immediately();
			return;
		}
		this->zoom_out_timer_ -= dt;

		if (this->zoom_out_timer_ <= 0.0f)
		{
			this->state_ = LevelState::overview;
			this->zoom_out_timer_ = 0.0f;
			this->end_sting_pending_ = false;
			// Even a shortened glass transition leaves the returning person silent.
			this->audio_->stop_arena();
			// Let the glass cue's tail finish naturally; destruction still owns it.
		}
		else if (this->end_sting_pending_)
		{
			this->end_sting_delay_ -= dt;
			if (this->end_sting_delay_ <= 0.0f)
			{
				this->end_sting_pending_ = false;
				this->audio_->play_end_sting();
			}
		}

		// refresh_layout refits the endpoints when the window changes size.
		this->zoom_out_camera_ = colourwars::intermediate_camera(
			this->zoom_out_start_camera_, this->zoom_out_finish_camera_,
			this->zoom_out_camera_ratio());
	}
	else if (this->state_ == LevelState::overview && this->opening_ != nullptr)
	{
		this->post_match_elapsed_ += dt;
		if (this->reveal_skip_requested_ && this->post_match_elapsed_ >= 0.35f)
		{
			this->finish_immediately();
			return;
		}
		if (this->opening_->update_reveal(dt, this->players_))
		{
			this->state_ = LevelState::finished;
		}
	}
	else if (this->state_ == LevelState::overview)
	{
		this->post_match_elapsed_ += dt;
		if (this->reveal_skip_requested_ && this->post_match_elapsed_ >= 0.35f)
		{
			this->finish_immediately();
			return;
		}
		this->overview_timer_ -= dt;
		if (this->overview_timer_ <= 0.0f)
		{
			this->state_ = LevelState::finished;
		}
	}
	// GameLevel opens results when it sees finished, so this state needs no update arm.
	// Arena music fades through glass-out; overview and destruction stop it.

}

float Level::zoom_out_camera_ratio() const
{
	// Defensively treat a non-positive duration as a completed zoom, avoiding 0/0.
	// The tuning loader requires a positive duration.
	const float duration = this->tuning_->match().zoom_out;
	if (duration <= 0.0f)
	{
		return 1.0f;
	}

	return 1.0f - (this->zoom_out_timer_ / duration);
}

void Level::update_level_logic(const std::vector<PlayerInputData>& commands,
	float dt, SeatInputFilter* seats, const HorizontalFrame* horizontal)
{
	std::array<bool, max_players> was_dead{};
	for (size_t participant = 0; participant < this->players_.size(); ++participant)
	{
		was_dead[participant] = this->players_[participant]->state() == PlayerState::dead;
	}
	this->identity_->decay(dt);
	// Run the scene phases in order, with game-specific work between them.
	this->paint_audio_->update(dt);
	this->blocked_shot_feedback_->update(dt);
	this->apply_player_inputs(commands, seats);
    if (horizontal != nullptr) { this->structures_.commit(*horizontal, this->players_); }
	// Before any of this step's movement or paint, so a gate follows the
	// paint held before the step and its overlap test sees where players are.
	this->structures_.settle_gates(this->players_);

	this->scene_->update(dt);
	for (Player* player : this->players_) { player->prepare_canopy(dt); }
	this->resolve_projectile_movement();

	this->update_players(dt);

	this->scene_->resolve();
	// The admitted shots only: this tick's are still pending, and drain next tick.
	for (Projectile* projectile : this->projectiles_)
	{
		projectile->flush_paint_audio(*this->paint_audio_);
		if (const auto contact = projectile->take_blocked_contact())
		{
			this->blocked_shot_feedback_->emit(*contact);
		}
	}
	// Enemy rollers that reached a planted sub break it (swept shots met it
	// along their path, in resolve_projectile_movement), then a sub's grenade
	// that retired this tick bursts where it stopped and a planted sub sprays
	// on its schedule.
	this->strike_breakables();
	this->burst_projectiles();
	this->dispatch_combat_events();
	this->breakables_.clear();

	// Loss of ground support is known only after all contacts have been dispatched.
	for (Player* player : this->players_)
	{
        if (this->has_horizontal_motion())
        { player->end_contacts(this->scene_->contacts(), this->structures_.supports()); }
        else { player->end_contacts(this->scene_->contacts()); }
	}

	this->update_players_after_resolve();
	if (this->paint_fill_)
	{
		const PaintFill::Events events = this->paint_fill_->settle(
			dt, this->practice() ? -1.0f : this->timer_);
		if (events.burst) { this->paint_audio_->fill_burst(); }
		else if (events.unlocked) { this->paint_audio_->fill_unlock(); }
	}
	for (size_t participant = 0; participant < this->players_.size(); ++participant)
	{
		if (was_dead[participant] && this->players_[participant]->state() == PlayerState::alive)
		{
			this->identity_->emphasise(participant);
		}
	}
	this->update_idle_drips(dt);

	// Retire deleted/out-of-bounds objects and admit this tick's projectiles.
	// Deferred admission keeps the scene stable during iteration.
	this->end_scene_tick();

	// Count once per tick for all debug overlays.
	this->projectile_count_ = this->count_projectiles();
	this->teammate_markers_->update(dt, this->players_, this->view_participants_);

	// Leaving the arena is an uncredited elimination (REV#1). Players are never
	// retired: kill() zeroes health, and the next Player::update turns that into
	// the normal death, with its animation, sound and rumble, and the respawn at
	// the spawn after respawn_delay. Nobody is credited, because no projectile
	// crossed the health. A player already dead, or already at zero health this
	// tick, is left alone: it stays where it fell until respawn() places it.
	for (Player* player : this->players_)
	{
		if (!this->scene_->in_bounds(*player) && player->can_act())
		{
			player->kill();
		}
	}
}

void Level::apply_player_inputs(
	const std::vector<PlayerInputData>& commands, SeatInputFilter* seats)
{
	// One input per participant; a participant past the commands gets neutral input.
	this->input_buffer_.assign(this->players_.size(), PlayerInputData{});
	std::vector<PlayerInputData>& by_participant = this->input_buffer_;
	const size_t given = std::min(commands.size(), by_participant.size());
	std::copy(commands.begin(), commands.begin() + static_cast<std::ptrdiff_t>(given),
		by_participant.begin());

	if (this->bot_driver_ != nullptr && (seats == nullptr || !seats->replaces_bot_inputs()))
	{
		this->bot_driver_->drive(by_participant, *this->bot_world_);
	}
	if (seats != nullptr)
	{
		seats->filter_seats(by_participant, *this);
	}

	for (size_t i = 0; i < this->players_.size(); ++i)
	{
		this->players_[i]->set_player_input(by_participant[i]);
	}
}

const IdleDrip* Level::idle_drip(int participant) const
{
	return this->idle_drips_.at(static_cast<size_t>(participant));
}

void Level::update_idle_drips(float dt)
{
	for (size_t index = 0; index < this->players_.size(); ++index)
	{
		if (IdleDrip* drip = this->idle_drips_[index])
		{
			const Player& player = *this->players_[index];
			const Weapon& weapon = player.primary_weapon();
			const bool settled = player.can_act() &&
				player.grounded() && player.velocity().x == 0.0f && player.velocity().y == 0.0f &&
				player.input().x_movement == 0.0f && !player.input().primary_shoot &&
				!player.input().jump_held && !player.input().jump_pressed &&
				player.animation_state() == PlayerAnimationState::idle;
			drip->advance(settled, weapon.nozzle_pos(), weapon.rotation(), dt,
				this->structures_.projectile_targets());
		}
	}
}

void Level::handle_launch_burst(const LaunchBurstEvent& event)
{
	if (event.is_grenade && event.has_burst)
	{
		if (const auto& sound = this->tuning_->sub(SubType::grenade).burst_sound)
		{
			this->grenade_burst_audio_.play(event.owner, sound->volume);
		}
	}
	if (this->backdrop_splats_ != nullptr && event.team != PlayerTeam::none)
	{
		const Colour colour = this->team_colours_.team_colour(event.team);
		if (event.is_grenade && event.has_burst)
		{
			this->backdrop_splats_->stamp(event.center, colour,
				62.0f, ++this->backdrop_splat_seq_);
		}
		else if (!event.is_grenade && event.type == ProjectileType::ball && event.width >= 70.0f)
		{
			this->backdrop_splats_->stamp(event.center, colour,
				46.0f, ++this->backdrop_splat_seq_);
		}
	}
}

void Level::update_players(float dt)
{
	this->refresh_player_cameras();
	for (Player* player : this->players_)
	{
		for (std::unique_ptr<Projectile>& projectile :
			player->update_weapon_and_get_projectiles(
				dt, this->structures_.projectile_targets(),
				this->structures_.target_flags(), this->canopy_holders_, this->breakables_))
		{
			// Scene owns the shot; the typed pointer add() returns is what the
			// tick's projectile walks use. Pending until end_tick() admits it.
			this->pending_projectiles_.push_back(this->scene_->add(std::move(projectile)));
		}
		for (const LaunchBurstEvent& event : player->take_launch_burst_events())
		{
			this->handle_launch_burst(event);
		}
	}
}

void Level::strike_breakables()
{
	for (Projectile* target : this->projectiles_)
	{
		if (!target->takes_hits()) { continue; }
		const RectangleF bounds = target->bounds();
		for (Projectile* shot : this->projectiles_)
		{
			if (!target->takes_hits()) { break; }
			// Only enemy rollers; a swept shot met it in its sweep, along its
			// path (REV#3), so its travel's bounding box never counts. A shot
			// spends itself on the hit.
			if (shot == target || shot->for_deletion() || shot->takes_hits() ||
				is_swept(shot->projectile_type()) ||
				shot->team() == target->team() || !shot->travel_bounds().intersects(bounds)) { continue; }
			shot->set_for_deletion(true);
			target->take_hit(shot->player_damage());
		}
	}
}

void Level::burst_projectiles()
{
	std::vector<std::unique_ptr<Projectile>> drops;
	for (Projectile* projectile : this->projectiles_)
	{
		if (projectile == nullptr) { continue; }
		std::vector<std::unique_ptr<Projectile>> burst = projectile->take_burst();
		const ProjectileType kind = projectile->projectile_type();
		const bool grenade_burst = projectile->is_grenade() && !burst.empty();
		if (grenade_burst)
		{
			if (const auto& sound = this->tuning_->sub(SubType::grenade).burst_sound)
			{
				this->grenade_burst_audio_.play(projectile->player_num(), sound->volume);
			}
		}
		if (this->backdrop_splats_ != nullptr)
		{
			const PlayerTeam team = projectile->team();
			if (team != PlayerTeam::none)
			{
				const Colour colour = this->team_colours_.team_colour(team);
				if (grenade_burst)
				{
					// Heavy Grenade explosion stamps a bold non-scoring splatter on the backdrop.
					this->backdrop_splats_->stamp(projectile->bounds().center(), colour,
						62.0f, ++this->backdrop_splat_seq_);
				}
				else if (projectile->for_deletion() && !projectile->is_grenade() &&
					kind == ProjectileType::ball && projectile->bounds().width >= 70.0f)
				{
					// Heavy Bucket splash stamps a chunky backdrop splatter where it lands.
					this->backdrop_splats_->stamp(projectile->bounds().center(), colour,
						46.0f, ++this->backdrop_splat_seq_);
				}
			}
		}
		for (auto& drop : burst)
		{
			drops.push_back(std::move(drop));
		}
	}
	for (auto& drop : drops)
	{
		// A drop starts inside whatever stopped the grenade only by overlap:
		// it has not travelled, so its launch is its own position.
		drop->resolve_launch_obstruction(drop->bounds().center(),
			this->structures_.projectile_targets(), this->structures_.target_flags(),
			this->canopy_holders_, this->breakables_);
		drop->flush_paint_audio(*this->paint_audio_);
		if (const auto contact = drop->take_blocked_contact())
		{
			this->blocked_shot_feedback_->emit(*contact);
		}
		if (drop->for_deletion())
		{
			this->drop_launch_retirements_.count(*drop, false);
		}
		else
		{
			// Pending, like a tool's shot, until end_tick() admits it.
			this->pending_projectiles_.push_back(this->scene_->add(std::move(drop)));
		}
	}
}

void Level::dispatch_combat_events()
{
	// Route hit and kill confirmations back to the attacking player (matched by
	// primary weapon paint-owner index, covering both human seats and bots).
	for (Player* victim : this->players_)
	{
		for (const ShooterHitEvent& hit : victim->take_shooter_hit_events())
		{
			for (Player* candidate : this->players_)
			{
				if (candidate->primary_weapon().player_num() == hit.attacker_owner)
				{
					candidate->on_enemy_hit(hit.fatal);
					break;
				}
			}
		}
		const std::optional<EliminationBurst> burst = victim->take_elimination_burst();
		if (!burst.has_value())
		{
			continue;
		}
		const SubTuning& grenade_sub = this->tuning_->sub(SubType::grenade);
		this->elimination_burst_tuning_ = grenade_sub.burst;
		this->elimination_burst_tuning_.details.player_damage = 0.0f;
		this->elimination_burst_tuning_.details.delete_timer = 0.45f;
		this->elimination_burst_tuning_.details.size = { 42.0f, 42.0f };
		this->elimination_burst_tuning_.details.col_rect_size = { 42.0f, 42.0f };
		constexpr int burst_count = 12;
		const float base_speed = grenade_sub.burst_speed;
		const std::uint32_t seq = ++this->elimination_burst_seq_;
		if (this->backdrop_splats_ != nullptr)
		{
			this->backdrop_splats_->stamp(burst->origin, burst->colour,
				74.0f, ++this->backdrop_splat_seq_ ^ (seq * 2654435761u));
		}
		const Vector2F size = this->elimination_burst_tuning_.details.col_rect_size;
		for (int spoke = 0; spoke < burst_count; ++spoke)
		{
			const int angle_step = static_cast<int>((seq * 7u +
				static_cast<std::uint32_t>(spoke) * 13u) % 11u) - 5;
			const float angle = -pi / 2.0f +
				2.0f * pi * static_cast<float>(spoke) / static_cast<float>(burst_count) +
				static_cast<float>(angle_step) * 0.025f;
			const int speed_step = static_cast<int>((seq * 11u +
				static_cast<std::uint32_t>(spoke) * 5u) % 7u) - 3;
			const float speed = base_speed * (1.0f + static_cast<float>(speed_step) * 0.05f);
			const Vector2F velocity = Vector2F::unit_vec_from_angle(angle) * speed;
			auto drop = std::make_unique<ProjectileBall>(
				RectangleF(burst->origin, size), velocity,
				burst->team, burst->owner, burst->colour,
				this->render_resources_, this->elimination_burst_strip_,
				&this->elimination_burst_tuning_);
			drop->resolve_launch_obstruction(drop->bounds().center(),
				this->structures_.projectile_targets(), this->structures_.target_flags(),
				this->canopy_holders_, this->breakables_);
			drop->flush_paint_audio(*this->paint_audio_);
			if (!drop->for_deletion())
			{
				this->pending_projectiles_.push_back(this->scene_->add(std::move(drop)));
			}
		}
	}
}

void Level::resolve_projectile_movement()
{
	// Resolve the first hit along each projectile's travel before endpoint contacts
	// can consume it in scene order or miss a thin paintable face.
	// What the targets answer about movers and slabs was asked at admission.
	const ProjectileTargetFlags flags = this->structures_.target_flags();
	// The planted subs standing as this tick's travel begins, in scene order.
	// One planted during the walk takes hits from the next tick, whatever its
	// place in the scene; one broken during it stops nothing more (the sweep
	// asks takes_hits again).
	this->canopy_holders_.clear();
	for (Player* player : this->players_)
	{
		if (player->canopy()) { this->canopy_holders_.push_back(player); }
	}
	this->breakables_.clear();
	for (Projectile* projectile : this->projectiles_)
	{
		if (projectile->takes_hits()) { this->breakables_.push_back(projectile); }
	}
	for (Projectile* projectile : this->projectiles_)
	{
		projectile->resolve_movement_contacts(this->structures_.projectile_targets(), flags,
			this->breakables_, this->canopy_holders_);
	}
	// breakables_ stays populated through update_players, burst_projectiles and
	// dispatch_combat_events so launch obstructions stop on planted subs, then
	// clears before end_scene_tick() can free any shot.
}

void Level::end_scene_tick()
{
	// The shot list follows first, while the pointers it drops are still valid.
	this->retire_projectiles();
	this->scene_->end_tick();
	this->check_projectiles();
}

Projectile* Level::admit_projectile(std::unique_ptr<Projectile> projectile)
{
	if (projectile == nullptr)
	{
		throw std::invalid_argument("Level::admit_projectile: no projectile");
	}
	Projectile* admitted = this->scene_->add(std::move(projectile));
	this->pending_projectiles_.push_back(admitted);
	this->end_scene_tick();
	return admitted;
}

void Level::retire_projectiles()
{
	// What the coming end_tick() retires among the admitted collision objects:
	// its bounds sweep flags an object outside the scene, and every Projectile
	// records the flag, so both readings are this one predicate. A shot added
	// this tick is still pending, and end_tick() admits it whatever its flags;
	// the next end_tick() sweeps it.
	std::erase_if(this->projectiles_,
		[this](const Projectile* projectile)
		{
			const bool retired = projectile->for_deletion();
			const bool outside = !retired && !this->scene_->in_bounds(*projectile);
			if (retired || outside) { this->flight_retirements_.count(*projectile, outside); }
			return retired || outside;
		});
	// Admitted after the survivors, in the order they were added, as end_tick()
	// appends its pending list, so this list keeps the scene's order.
	this->projectiles_.insert(this->projectiles_.end(),
		this->pending_projectiles_.begin(), this->pending_projectiles_.end());
	this->pending_projectiles_.clear();
}

ShotRetirements Level::launch_retirements() const
{
	ShotRetirements total = this->drop_launch_retirements_;
	for (const Player* player : this->players_)
	{
		total += player->launch_retirements();
	}
	return total;
}

void Level::check_projectiles() const
{
#ifdef _DEBUG
	// The list must be the scene's projectiles, in scene order; a disagreement
	// would make the walks above skip, repeat or reorder a shot.
	// The perf overlay counted projectile tags, so the count must agree too.
	// The projectile targets are checked the same way once they are admitted
	// (the opening frame ends a scene tick before admission, with none): they
	// must be the scene's other collision objects in scene order, and their
	// cached mover and slab answers must be what the list answers now (REV#6).
	const std::span<CollisionObject* const> targets = this->structures_.projectile_targets();
	size_t target_index = 0;
	size_t index = 0;
	size_t tagged = 0;
	for (const CollisionObject* object : this->scene_->collision_objects())
	{
		if (is_projectile(to_collision_type(object->tag())))
		{
			++tagged;
		}
		if (const Projectile* projectile = Collider::of(*object).projectile())
		{
			if (index >= this->projectiles_.size() || this->projectiles_[index] != projectile)
			{
				throw std::logic_error("Level: the projectile list disagrees with the scene");
			}
			++index;
		}
		else if (!targets.empty())
		{
			if (target_index >= targets.size() || targets[target_index] != object)
			{
				throw std::logic_error("Level: the projectile targets disagree with the scene");
			}
			++target_index;
		}
	}
	if (!targets.empty() && (target_index != targets.size() ||
		!(this->structures_.target_flags() == ProjectileTargetFlags::scan(targets))))
	{
		throw std::logic_error("Level: the projectile targets disagree with the scene");
	}
	if (index != this->projectiles_.size() || tagged != index ||
		!this->pending_projectiles_.empty())
	{
		throw std::logic_error("Level: the projectile list disagrees with the scene");
	}
#endif
}

void Level::refresh_player_cameras()
{
	for (size_t i = 0; i < this->players_.size(); ++i)
	{
		Player* player = this->players_[i];
		const int view = this->participant_views_[i];
		if (view < 0) { continue; }
		// Fatal contacts can leave state alive until the next Player update.
		// Dead players retain velocity while camera_focus holds then visits spawn.
		const float velocity = player->can_act() ? player->velocity().x : 0.0f;
		const Camera camera = this->player_camera_.follow(
			player->camera_focus(),
			this->viewport_manager_->player_viewport(
				view),
			this->resolution_manager_->resolution_vec().y,
			this->presentation_->camera(),
			player->camera(),
			this->camera_bounds_, velocity);
		player->set_camera(camera);
	}
}

void Level::set_debug_frame_time(double frame_ms)
{
	this->debug_frame_ms_ = frame_ms;
}

void Level::refresh_layout()
{
	this->refresh_station_labels();
	this->cards_->refresh_controls();
	const Vector2F size = this->resolution_manager_->resolution_vec();
	if (size == this->layout_size_)
	{
		// Preferences can change while pause covers the same-sized match.
		this->refresh_views();
		return;
	}

	const Viewport screen(RectangleF(Vector2F::zero, size));
	this->zoom_out_start_camera_ = Camera::frame(this->zoom_out_start_bounds_, screen);
	this->zoom_out_finish_camera_ = Camera::frame(this->zoom_out_finish_bounds_, screen);
	this->zoom_out_camera_ = colourwars::intermediate_camera(
		this->zoom_out_start_camera_, this->zoom_out_finish_camera_,
		this->zoom_out_camera_ratio());
	this->cards_->centre(this->paper_);
	this->lessons_.centre(this->paper_);
	this->refresh_player_cameras();
	this->refresh_views();
	this->layout_size_ = size;
}

void Level::update_players_after_resolve()
{
	for (Player* player : this->players_)
	{
		player->update_weapon_position();
		player->update_prev_rectangle();
	}
}

Camera Level::view_camera(int participant) const
{
	const Player& player = *this->players_.at(static_cast<size_t>(participant));
	const int pane = this->view_for_participant(participant);
	if (this->state_ != LevelState::active || !this->preferences_->view_shake_enabled(player.player_num()) ||
		pane < 0 || player.view_shake().offset() == Vector2F::zero) { return player.camera(); }
	return PlayerCamera::displaced(player.camera(),
		this->viewport_manager_->player_viewport(pane), player.view_shake().offset(),
		this->camera_bounds_);
}

void Level::refresh_views()
{
	// Match draw()'s paths, including the intro countdown and glass return.
	// A small active pane still uses ordinary terrain. All mode writes happen
	// before drawing; Scene's workers only read each shared structure.
	const bool miniature = this->intro_showing() || this->reveal_showing() || this->arena_view_ ||
		(this->state_ != LevelState::start_countdown && this->state_ != LevelState::active);
	// Every structure among the stable projectile targets, picked out once at
	// admission. This is mode configuration, not a draw-order mirror.
	for (Structure* structure : this->structures_.structure_targets())
	{
		structure->set_miniature(miniature);
	}
	this->scene_->clear_views();

	if (this->arena_view_)
	{
		// Arena exports and the Debug time-lapse use the authored overview.
		this->scene_->add_view(this->viewport_manager_->fullscreen_viewport(),
			this->zoom_out_finish_camera_);
		return;
	}

	if (this->intro_showing() || this->reveal_showing())
	{
		this->opening_->add_intro_views(*this->scene_, this->view_participants_,
			this->players_, this->opening_clock());
		return;
	}

	if (this->state_ == LevelState::start_countdown ||
		this->state_ == LevelState::active)
	{
		// Human panes retain their participant identity across bot-seat gaps.
		for (size_t i = 0; i < this->view_participants_.size(); ++i)
		{
			this->scene_->add_view(
				Viewport(this->viewport_manager_->player_viewport(
					static_cast<int>(i)).pixel_rect()),
				this->view_camera(this->view_participants_[i]));
		}
	}
	else
	{
		// Use one fullscreen view without changing the shared split-screen layout.
		this->scene_->add_view(this->viewport_manager_->fullscreen_viewport(),
			this->zoom_out_camera_);
	}
}

int Level::player_count() const
{
	return static_cast<int>(this->players_.size());
}

const Player& Level::player(int participant) const
{
	return *this->players_.at(static_cast<size_t>(participant));
}

int Level::view_count() const
{
	return static_cast<int>(this->view_participants_.size());
}

int Level::participant_for_view(int view) const
{
	return this->view_participants_.at(static_cast<std::size_t>(view));
}

int Level::view_for_participant(int participant) const
{
	return this->participant_views_.at(static_cast<std::size_t>(participant));
}

bool Level::is_bot(int participant) const
{
	return this->roster_.at(static_cast<std::size_t>(participant)).controller == PlayerController::bot;
}

BotDifficulty Level::bot_difficulty(int participant) const
{
	return this->roster_.at(static_cast<std::size_t>(participant)).difficulty;
}

std::wstring_view Level::bot_identity(int participant) const
{
	return this->identity_->bot_identity(static_cast<std::size_t>(participant));
}

const BotWorld& Level::bot_world() const
{
	return *this->bot_world_;
}

std::vector<RectangleF> Level::bot_obstacles(PlayerTeam team) const
{
	return this->bot_world_->obstacles(team);
}

std::vector<MatchBotSupport> Level::bot_supports(PlayerTeam team) const
{
	return this->bot_world_->supports(team);
}

std::vector<MatchBotRamp> Level::bot_ramps() const
{
	return this->bot_world_->ramps();
}

bool Level::bot_line_of_sight(Vector2F from, Vector2F to) const
{
	return this->bot_world_->line_of_sight(from, to);
}

bool Level::bot_traversal_line_of_sight(Vector2F from, Vector2F to, PlayerTeam team) const
{
	return this->bot_world_->traversal_line_of_sight(from, to, team);
}

LevelState Level::state() const
{
	return this->state_;
}

bool Level::match_started() const
{
	return this->state_ == LevelState::active || this->state_ == LevelState::zoom_out ||
		this->state_ == LevelState::overview || this->state_ == LevelState::finished;
}

int Level::count_projectiles() const
{
	return static_cast<int>(this->projectiles_.size());
}

LevelEndInfo Level::level_end_info() const
{
	auto result = LevelEndInfo();
	result.team_colours = this->team_colours_;

	// Derive team participation from the players actually in the match.
	result.team_a_played = false;
	result.team_b_played = false;
	for (const Player* player : this->players_)
	{
		switch (player->team())
		{
		case PlayerTeam::a:
			result.team_a_played = true;
			break;
		case PlayerTeam::b:
			result.team_b_played = true;
			break;
		default:
			break;
		}
	}

	for (CollisionObject* object : this->scene_->collision_objects())
	{
		// Scoring is a role: a paintable support can retain jump-through
		// collision without losing its held area or player contribution.
		PaintableObject* paintable_object = Collider::of(*object).paintable();
		if (paintable_object == nullptr)
		{
			if (to_collision_type(object->tag()) == CollisionObjectType::structure_paintable)
			{
				throw std::runtime_error(
					"A structure_paintable collision object has no paintable role");
			}
			continue;
		}

		PaintTotal paint = paintable_object->paint_total();

		result.team_a_area += paint.team_a;
		result.team_b_area += paint.team_b;
		result.total_area += paint.total;
		for (size_t slot = 0; slot < result.player_areas.size(); ++slot)
		{
			result.player_areas[slot] += paint.player_areas[slot];
			result.laid_areas[slot] += paint.credit.laid[slot];
			result.recaptured_areas[slot] += paint.credit.recaptured[slot];
		}
	}

	// The award tallies the players keep. Lethal credit is already by owner.
	for (size_t participant = 0; participant < this->players_.size(); ++participant)
	{
		const Player* player = this->players_[participant];
		const int owner = paint_owners::index(player->player_num(), static_cast<int>(participant));
		if (owner >= 0)
		{
			result.longest_airtimes[static_cast<size_t>(owner)] = player->longest_airtime();
		}
		const PlayerLethalProjectiles& lethal = player->lethal_projectiles();
		for (size_t slot = 0; slot < result.splats.size(); ++slot)
		{
			result.splats[slot] += lethal.enemy_by_owner[slot];
		}
	}

	return result;
}

std::vector<PaintSurfaceSample> Level::paint_surfaces() const
{
    return this->bot_world_->paint_surfaces();
}

bool Level::has_horizontal_motion() const
{
    return this->structures_.has_horizontal_motion();
}

std::vector<HorizontalStructureState> Level::horizontal_structure_states() const
{
    return this->structures_.horizontal_structure_states();
}

std::span<const TeamGateStructurePaintable* const> Level::team_gates() const
{
    return this->structures_.team_gates();
}
