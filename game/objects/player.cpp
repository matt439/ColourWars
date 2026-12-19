#include "game/pch.h"
#include "game/objects/pitch_variation.h"
#include "game/objects/blocked_shot_feedback.h"
#include "game/objects/player.h"
#include "game/objects/projectile.h"
#include "game/objects/paint_audio.h"
#include "game/objects/structure.h"
#include "game/objects/fixed_slab_geometry.h"

#include "engine/collision/resolve.h"

#include <limits>

using namespace labrador;

namespace
{
    // The authored body is neutral; its matching clothing clip carries team colour.
    const Colour player_tint = Colour::white;

    constexpr float default_hard_landing_speed = 800.0f;
    constexpr float knockback_min_damage = 0.05f;
    constexpr float knockback_lift_min_damage = 0.15f;
    constexpr float knockback_damage_scale = 900.0f;
    constexpr float knockback_min_strength = 70.0f;
    constexpr float knockback_max_strength = 480.0f;
    constexpr float knockback_vertical_scale = 0.45f;
    constexpr float knockback_lift_scale = 0.32f;
    constexpr float knockback_max_lift = 160.0f;
    constexpr float hit_confirm_volume_pitch_cap = 0.25f;
    constexpr float hit_confirm_combo_window = 0.45f;
    constexpr int hit_confirm_combo_max = 8;
    constexpr float hit_confirm_combo_step = 0.035f;
    constexpr float hit_confirm_cooldown_time = 0.065f;

    bool coordinate_at(float actual, float expected, float extent)
    {
        const float tolerance = 4.0f * std::numeric_limits<float>::epsilon() *
            std::max({ 1.0f, std::abs(actual), std::abs(expected), extent });
        return std::abs(actual - expected) <= tolerance;
    }

    bool feet_at(const RectangleF& body, float height)
    {
        // Include horizontal world scale: narrow_phase SAT separates ramp slopes
        // using dot products in world coordinates, whose float ULP scales with X.
        const float extent = std::max({ body.height, std::abs(body.left()),
            std::abs(body.right()), std::abs(body.top()) });
        return coordinate_at(body.bottom(), height, extent);
    }

    // A contact as seen from self: the other body and the normal pointing
    // from it towards self. other is null when self is not in the pair.
    struct SeenContact
    {
        const CollisionObject* other = nullptr;
        Vector2F normal;
    };

    SeenContact seen_from(const Contact& contact, const CollisionObject* self)
    {
        if (contact.a == self) { return { contact.b, contact.normal }; }
        if (contact.b == self) { return { contact.a, -contact.normal }; }
        return {};
    }

    // The normal pushes self up off the other body's top, not its side.
    bool top_normal(const Vector2F& normal)
    {
        return normal.y > 0.0f && std::abs(normal.y) >= std::abs(normal.x);
    }

    // One identity for the player's per-roster sounds and idle motion: the
    // builder's roster participant, else the input slot (0 for a device-less body).
    int sound_identity(int sound_index, int player_num)
    {
        return sound_index >= 0 ? sound_index : std::max(player_num, 0);
    }
}

Player::Player(const RectangleF& rectangle,
    const GameTuning* tuning,
    const MovementFeedbackPresentation* movement_feedback,
    const CombatFeedbackPresentation* combat_feedback,
    const RespawnRedrawPresentation* respawn_redraw,
    RenderResources* render_resources,
    const AudioResources* audio_resources,
    const PlaySettings* preferences,
    int player_num,
    PlayerTeam team,
    WeaponType /*primary*/,
    std::unique_ptr<Weapon> primary_weapon,
    WeaponType /*secondary*/,
    const Colour& team_colour,
    const Viewport& view_port,
    const labrador::Vector2F& respawn_position,
    const Vector2F& velocity,
    float rotation,
    const Vector2F& origin,
    SpriteFlip flip,
    float layer_depth,
    int sound_index,
    const FigurePresentation* figure,
    const ViewShakePresentation* view_shake,
    const FigurePerson& person,
    MatchVariant variant) :
    colourwars::MovingObject(velocity),
    colourwars::AnimationObject(tuning->player().idle.sheet,
                    tuning->player().idle.strip,
                    render_resources, player_tint, rotation, origin, flip, layer_depth),
    TextureObject(tuning->player().idle.sheet,
                  tuning->player().idle.uniform_texture,
                  render_resources, team_colour, rotation, origin, flip, layer_depth),
    colourwars::SoundBankObject(tuning->player().sound_bank, audio_resources),
    tuning_(tuning),
    figure_(figure),
    clothing_(tuning->player().idle, render_resources, team_colour,
        rotation, origin, flip, layer_depth),
    attachments_(movement_feedback, figure, render_resources),
    quiet_character_(figure, sound_identity(sound_index, player_num)),
    movement_feedback_(movement_feedback, render_resources),
    combat_feedback_(combat_feedback, render_resources),
    view_shake_(view_shake),
    movement_audio_(&tuning->player().movement_sounds, audio_resources,
        tuning->player().sound_bank, sound_identity(sound_index, player_num)),
    respawn_redraw_(respawn_redraw, render_resources),
    primary_(std::move(primary_weapon)),
    player_num_(player_num),
    team_(team),
    team_colour_(team_colour),
    viewport_(view_port),
    rectangle_(rectangle),
    prev_rectangle_(rectangle),
    respawn_position_(respawn_position)
{
    if (!valid_match_variant(variant))
    {
        throw std::invalid_argument("Unknown player match variant");
    }
    this->primary_->set_endless_paint(variant == MatchVariant::endless_paint);
    this->preferences_ = preferences;
    this->movement_feedback_look_ = movement_feedback;
    this->view_shake_look_ = view_shake;
    this->person_ = person;
    this->respawn_look_ = respawn_redraw;
    const PlayerTuning& player = tuning->player();
    this->idle_sheet_ = render_resources->resolve_sprite_sheet(player.idle.sheet);
    const SpriteSheet* idle_sheet = render_resources->sprite_sheet(this->idle_sheet_);
    this->idle_body_ = idle_sheet->animation_strip(
        idle_sheet->resolve_animation_strip(player.idle.strip)).frame_rect(0);
    this->idle_paint_ = idle_sheet->animation_strip(
        idle_sheet->resolve_animation_strip(player.idle.paint_strip)).frame_rect(0);
    for (size_t index = 0; index < this->figure_clips_.size(); ++index)
    {
        const PlayerAnimationTuning& clip =
            this->animation_info(static_cast<PlayerAnimationState>(index));
        this->figure_clips_[index] = {
            render_resources->resolve_sheet_frame(clip.sheet, clip.uniform_texture),
            render_resources->resolve_sheet_strip(clip.sheet, clip.strip),
            render_resources->resolve_sheet_strip(clip.sheet, clip.paint_strip) };
    }
    for (const PlayerAnimationState state : { PlayerAnimationState::taking_off,
        PlayerAnimationState::landing, PlayerAnimationState::firing,
        PlayerAnimationState::hurt, PlayerAnimationState::elimination })
    {
        const RenderResources::SheetStrip& body =
            this->figure_clips_[static_cast<size_t>(state)].body;
        const AnimationStrip& strip =
            render_resources->sprite_sheet(body.sheet())->animation_strip(body.strip());
        this->action_clips_[static_cast<size_t>(state) -
            static_cast<size_t>(PlayerAnimationState::taking_off)] =
            { strip.frame_count(), strip.frame_time() };
    }
    if (this->person_.slipped() && figure != nullptr)
    {
        // The person's bands, named for the body strips they sit over
        // (presentation.json figure.slips); a missing one is an atlas bug.
        const auto band = [&](const std::string& strip, int frame)
        {
            const SpriteSheet::frame_handle handle = idle_sheet->resolve_sprite_frame(
                this->person_.band_frame(figure->slips, strip, frame));
            return idle_sheet->sprite_frame(handle).source_rectangle();
        };
        const RectangleI idle_band = band(player.idle.strip, 0);
        for (size_t index = 0; index < this->face_bands_.size(); ++index)
        {
            const auto state = static_cast<PlayerAnimationState>(index);
            if (state < PlayerAnimationState::taking_off)
            {
                this->face_bands_[index] = { idle_band };
                continue;
            }
            const ActionClip& clip = this->action_clips_[index -
                static_cast<size_t>(PlayerAnimationState::taking_off)];
            for (int frame = 0; frame < clip.frames; ++frame)
            {
                this->face_bands_[index].push_back(band(this->animation_info(state).strip, frame));
            }
        }
        this->face_band_texels_ = figure->slips.band;
        // Startup validation holds every band to this size. A band tuned since
        // then no longer fits the baked faces, so draw the authored face whole
        // rather than stretch them.
        for (const std::vector<RectangleI>& bands : this->face_bands_)
        {
            for (const RectangleI& face : bands)
            {
                if (static_cast<float>(face.width) != this->face_band_texels_.width ||
                    static_cast<float>(face.height) != this->face_band_texels_.height)
                {
                    this->face_bands_ = {};
                    break;
                }
            }
        }
    }
    if (player.idle.frame_time.has_value())
    {
        colourwars::AnimationObject::set_frame_time(*player.idle.frame_time);
    }

    this->health_ = player.starting_health;
    this->respawn_timer_ = player.respawn_delay;

    this->damage_sound_ =
        this->resolve_wave(player.damage_sound.name);
    this->death_sound_ =
        this->resolve_wave(player.death_sound.name);
    this->jump_sound_ =
        this->resolve_wave(player.jump_sound.name);
    this->respawn_sound_ =
        this->resolve_wave(player.respawn_sound.name);
    this->hit_confirm_sound_ =
        this->resolve_wave(player.hit_confirm_sound.name);
    // A roster participant past the table is a builder bug; a device-slot
    // fallback (keyboard/mouse is slot 4) wraps onto the four cues.
    if (sound_index >= static_cast<int>(player.redraw_sounds.size()))
    {
        throw std::runtime_error("Player redraw sound requires a roster index from 0 to 3");
    }
    this->redraw_index_ = static_cast<size_t>(sound_identity(sound_index, player_num)) %
        player.redraw_sounds.size();
    this->redraw_voice_ = RedrawVoice(this, player.sound_bank, audio_resources,
        player.redraw_sounds[this->redraw_index_].name);
}

Player::~Player()
{
    this->stop_redraw_sound();
}

CollisionObjectType Player::collision_type() const
{
    switch (this->team_)
    {
    case PlayerTeam::a:
        return CollisionObjectType::player_team_a;
    case PlayerTeam::b:
        return CollisionObjectType::player_team_b;
    default:
        throw std::runtime_error("Invalid player team");
    }
}
CollisionLayer Player::layer() const
{
    return collision_layer(this->collision_type());
}
CollisionMask Player::mask() const
{
    // An empty mask excludes dead players from every contact.
    if (this->state_ != PlayerState::alive)
    {
        return 0;
    }
    return collision_mask(this->collision_type());
}
CollisionTag Player::tag() const
{
    return to_collision_tag(this->collision_type());
}
const Shape* Player::shape() const
{
	return this->collision_rectangle();
}
bool Player::for_deletion() const
{
	return false;
}

const RectangleF* Player::collision_rectangle() const
{
	return &this->rectangle_;
}

void Player::touch(Collider& receiver, const Vector2F& normal, float penetration)
{
    receiver.on_player_contact(*this, normal, penetration);
}

void Player::on_structure_contact(const Structure& other, const Vector2F& normal,
    float penetration)
{
    if (other.jump_through())
    {
        this->on_jump_through_contact(other);
        return;
    }
    if (const FixedSlabGeometry* slab = other.slab_geometry())
    {
        this->on_fixed_slab_contact(other, *slab, normal, penetration);
        return;
    }
    if (other.ramp())
    {
        this->on_ramp_contact(other, normal, penetration);
        return;
    }
    this->on_solid_contact(other, normal, penetration);
}

void Player::on_player_contact(const Player& /*other*/, const Vector2F& /*normal*/,
    float /*penetration*/)
{
    // The collision mask must exclude all other types.
    throw std::runtime_error(
        "Player contacted an object its mask should have excluded");
}
void Player::end_contacts(std::span<const Contact> contacts,
    std::span<const HorizontalSupportRef> supports)
{
    // The new solid slab keeps its own support line; its normal extrusion's
    // AABB is not the line the feet walk on. Legacy ramps retain their path.
    if (this->projected_fixed_slab_support_ && !this->supported_this_tick_ &&
        !this->hit_ceiling_this_tick_ && this->is_on_ramp())
    {
        if (const auto support = this->fixed_slab_support_at(this->rectangle_);
            support && feet_at(this->rectangle_, support->y))
        {
            this->supported_this_tick_ = true;
            this->support_position_ = *support;
        }
    }
    const auto slab_position = this->fixed_slab_support_at(this->rectangle_);
    if (!this->can_act() || !this->supported_this_tick_ || !this->is_on_ramp() ||
        !slab_position || !feet_at(this->rectangle_, slab_position->y))
    {
        this->fixed_slab_support_.reset();
    }
    this->projected_fixed_slab_support_ = false;

    // A projected slope can touch without penetrating, so dispatch may have
    // no manifold to resolve. Retain that support only if later wall/ceiling
    // responses left the body on the same surface. Real contacts take priority.
    if (this->projected_ramp_support_ && !this->supported_this_tick_ &&
        !this->hit_ceiling_this_tick_ && this->is_on_ramp())
    {
        if (const auto support = this->ramp_support_at(this->rectangle_);
            support && feet_at(this->rectangle_, support->y))
        {
            this->supported_this_tick_ = true;
            this->support_position_ = *support;
        }
    }
    const auto ramp_position = this->ramp_support_at(this->rectangle_);
    if (!this->can_act() || !this->supported_this_tick_ || !this->is_on_ramp() ||
        !ramp_position || !feet_at(this->rectangle_, ramp_position->y))
    {
        this->ramp_support_.reset();
    }
    this->projected_ramp_support_ = false;

    // Dispatch remeasures each pair and can skip an adjacent floor once the
    // first has separated the feet. Retain the measured top candidates too;
    // painted_support checks that they still touch the final footprint.
    for (const Contact& contact : contacts)
    {
        const SeenContact seen = seen_from(contact, this);
        // A player's contacts are with structures and projectiles only.
        const Structure* surface = seen.other != nullptr ? Collider::of(*seen.other).structure() : nullptr;
        if (surface != nullptr && top_normal(seen.normal))
        {
            if (surface->holds_flat_top_paint())
            {
                this->paint_supports_.push_back(surface);
            }
        }
        // At either endpoint the initial manifold can be horizontal before
        // adjacent ground removes downward movement: entering uphill at the
        // toe, or downhill at the high crest. Recognize that exact endpoint
        // from the final grounded pose, regardless of pair dispatch order.
        if (surface != nullptr && this->supported_this_tick_ &&
            this->move_state() == PlayerMoveState::on_ground &&
            !this->hit_ceiling_this_tick_ && this->can_act())
        {
            if (surface->ramp())
            {
                const RectangleF ramp = surface->shape()->bounding_box();
                const bool rises_right = surface->ramp_rises_right();
                const float toe = rises_right ? ramp.left() : ramp.right();
                const float corner = rises_right ? this->rectangle_.right() : this->rectangle_.left();
                const bool uphill = rises_right ? this->movement_requested_x_ > 0.0f :
                    this->movement_requested_x_ < 0.0f;
                const bool at_toe = uphill && feet_at(this->rectangle_, ramp.bottom()) &&
                    coordinate_at(corner, toe, this->rectangle_.width);
                const float crest = rises_right ? ramp.right() : ramp.left();
                const float crest_corner = rises_right ? this->rectangle_.left() :
                    this->rectangle_.right();
                const bool downhill = rises_right ? this->movement_requested_x_ < 0.0f :
                    this->movement_requested_x_ > 0.0f;
                const bool at_crest = downhill && feet_at(this->rectangle_, ramp.top()) &&
                    coordinate_at(crest_corner, crest, this->rectangle_.width);
                if (at_toe || at_crest)
                {
                    this->ramp_support_ = RampSupport{ ramp, rises_right };
                    this->set_move_state(rises_right ? PlayerMoveState::on_ramp_right :
                        PlayerMoveState::on_ramp_left);
                    this->support_position_ = at_toe ? Vector2F(toe, ramp.bottom()) :
                        Vector2F(crest, ramp.top());
                }
            }
            else if (const FixedSlabGeometry* slab = surface->slab_geometry())
            {
                const Vector2F start = slab->top_start();
                const Vector2F end = slab->top_end();
                const bool rises_right = end.y < start.y;
                const Vector2F toe = rises_right ? start : end;
                const Vector2F crest = rises_right ? end : start;
                const float toe_corner = rises_right ? this->rectangle_.right() : this->rectangle_.left();
                const bool uphill = rises_right ? this->movement_requested_x_ > 0.0f :
                    this->movement_requested_x_ < 0.0f;
                const bool downhill = rises_right ? this->movement_requested_x_ < 0.0f :
                    this->movement_requested_x_ > 0.0f;
                const bool at_toe = uphill && feet_at(this->rectangle_, toe.y) &&
                    coordinate_at(toe_corner, toe.x, this->rectangle_.width);
                // The adjoining flat may resolve first while the body
                // straddles the crest. Keep that real vertex support until
                // the trailing corner enters the slope, rather than requiring
                // a discrete step to land exactly on the crest's X.
                const bool at_crest = downhill && feet_at(this->rectangle_, crest.y) &&
                    this->rectangle_.left() <= crest.x && this->rectangle_.right() >= crest.x;
                if (at_toe || at_crest)
                {
                    this->remember_fixed_slab_support(*surface, *slab);
                    this->set_move_state(rises_right ? PlayerMoveState::on_ramp_right :
                        PlayerMoveState::on_ramp_left);
                    this->support_position_ = at_toe ? toe : crest;
                }
            }
        }
    }
    const PlayerMoveState move_state = this->move_state();
    const bool established_support = this->landing_feedback_ready_;

    if (!this->can_act())
    {
        // Contact order must not leave a landing puff from a fatal impact.
        this->movement_feedback_.clear();
        this->had_ground_support_ = false;
        this->landing_feedback_ready_ = false;
    }
    else
    {
        if (this->supported_this_tick_)
        {
            // Suppress the first settling contact after spawn. Thereafter only
            // a real unsupported-to-supported transition can land, including a
            // drop or a walked-off ledge. Ground/ramp seams remain quiet.
            if (!this->had_ground_support_ && this->landing_feedback_ready_)
            {
                this->movement_feedback_.land(this->support_position_,
                    this->support_impact_speed_);
                if (this->preferences_->view_shake_enabled(this->player_num_))
                {
                    this->view_shake_.land(this->support_impact_speed_);
                }
                const float hard_landing_speed = this->view_shake_look_ != nullptr
                    ? this->view_shake_look_->landing_min_speed : default_hard_landing_speed;
                if (this->support_impact_speed_ > hard_landing_speed)
                {
                    this->pending_rumble_.hard_landing = true;
                }
                if (this->support_impact_speed_ >= this->movement_feedback_look_->landing_min_speed)
                {
                    this->start_action(PlayerAnimationState::landing);
                }
            }
            this->landing_feedback_ready_ = true;
        }
        this->had_ground_support_ = this->supported_this_tick_;
    }

    // Only a resolving ground contact maintains support. Track ceiling contact
    // separately so a head bonk does not leave the idle animation active during descent.
    if ((this->grounded() && !this->supported_this_tick_) ||
        (move_state == PlayerMoveState::on_ceiling &&
            !this->hit_ceiling_this_tick_))
    {
        this->set_move_state(PlayerMoveState::in_air);
    }

    // Sample underfoot support before any buffered takeoff so a bunny-hop on
    // own paint carries momentum; refresh afterward if not launching so fatal
    // contacts and spawn settling still reset history.
    const bool acting_before_jump = this->can_act();
    if (!this->player_tuning().paint_underfoot.enabled || !acting_before_jump)
    {
        this->underfoot_support_team_ = this->underfoot_step_team_ = PlayerTeam::none;
    }
    else if (this->movement_audio_dt_ > 0.0f)
    {
        this->underfoot_support_team_ = this->gameplay_support_team();
    }

    if (!this->can_act())
    {
        this->reset_jump_input();
    }
    else if (this->hit_ceiling_this_tick_)
    {
        // A ceiling is not support for a grace jump. Wait for a later landing
        // before consuming a buffer, including simultaneous floor/ceiling hits.
        this->ledge_grace_remaining_ = 0.0f;
    }
    else if (this->supported_this_tick_)
    {
        this->ledge_grace_remaining_ = this->player_tuning().ledge_grace_time;
        if (this->move_state() == PlayerMoveState::on_drop_down_ground &&
            this->input_.drop_through && !this->input_.jump_pressed)
        {
            // A held drop will leave this platform on the next update. An old
            // airborne buffer must not turn that intent into a bounce instead.
            this->reset_jump_input();
        }
        else if (this->jump_buffer_remaining_ > 0.0f &&
            !this->jump_waiting_for_release_)
        {
            // Contacts run after movement. Launch here so a buffered landing
            // responds on the contact tick, after every separation is complete.
            this->start_jump();
            this->update_animation_state();
        }
    }

    // Ground-aware tool feedback sees the completed contact phase, including a
    // buffered jump. Fatal contacts and spawn settling silently reset history.
    const bool acting = this->can_act();
    if (!supports.empty()) { this->choose_carrier(contacts, supports); }
    // Static movement retains its exact original subtraction. Involuntary
    // carry changes world pose, never personal footsteps or tool locomotion.
    const float resolved_x = this->movement_carried_x_ == 0.0f ?
        this->rectangle_.x - this->movement_start_x_ :
        (this->rectangle_.x - this->movement_start_x_) - this->movement_carried_x_;
    // Separation from a wall or an overlapping spawn is not walked distance.
    const float distance = resolved_x * this->movement_requested_x_ > 0.0f ?
        std::min(std::abs(resolved_x), std::abs(this->movement_requested_x_)) : 0.0f;
    const std::optional<PaintedSupport> paint = this->painted_support();
    const bool enemy_paint = paint.has_value() && paint->team != PlayerTeam::none &&
        this->team_ != PlayerTeam::none && paint->team != this->team_;
    const MovementContactCues cues = this->movement_audio_.end_contacts(acting, this->supported_this_tick_,
        this->grounded(), this->support_impact_speed_, distance, this->movement_previous_velocity_,
        this->input_.x_movement, this->movement_audio_dt_, paint.has_value(), enemy_paint);
    // Share the stride/reversal event with audio, including while muted. A
    // skid replaces that tick's step visually to keep the contact uncluttered.
    if (cues.skid || cues.step)
    {
        this->movement_feedback_.contact(cues.skid ? MovementFeedbackKind::skid :
            MovementFeedbackKind::step, paint ? paint->position : this->support_position_,
            cues.skid ? this->movement_previous_velocity_ : resolved_x,
            paint ? std::optional<Colour>(paint->colour) : std::nullopt);
    }
    this->movement_audio_dt_ = 0.0f;
    this->primary_->update_ground_contact(
        acting && this->supported_this_tick_ && this->grounded(),
        acting && established_support, this->weapon_contact_dt_);
    if (acting)
    {
        this->primary_->update_resolved_motion(
            this->supported_this_tick_ && this->grounded(), established_support,
            std::copysign(distance, resolved_x), this->weapon_contact_dt_);
    }
    else
    {
        this->primary_->reset_motion();
    }

    this->quiet_character_.update(acting && !this->preferences_->reduce_effects,
        this->supported_this_tick_ && this->grounded(),
        std::abs(this->velocity().x) < 0.01f && std::abs(this->input_.x_movement) < 0.01f &&
            !this->input_.primary_shoot,
        this->action_.has_value(), this->movement_previous_velocity_, this->velocity().x,
        this->weapon_contact_dt_);

    this->supported_this_tick_ = false;
    this->hit_ceiling_this_tick_ = false;
    this->knockback_lifted_this_tick_ = false;
    this->support_impact_speed_ = 0.0f;
    this->paint_supports_.clear();
    this->resolved_flat_supports_.clear();
}

void Player::remember_flat_support(const Structure& other)
{
    this->resolved_flat_supports_.push_back(&other);
}

void Player::clear_carrier() noexcept
{
    this->carrier_id_ = 0;
    this->prepared_carrier_.reset();
    this->resolved_flat_supports_.clear();
    // Do not erase this tick's applied carry before feedback subtracts it.
}

HorizontalMotionId Player::carrier_id() const { return this->carrier_id_; }

void Player::prepare_carrier_step(std::optional<HorizontalCarryStep> step) noexcept
{
    if (!step || step->id == 0 || step->id != this->carrier_id_)
    {
        this->clear_carrier();
        return;
    }
    this->prepared_carrier_ = *step;
}

void Player::apply_carrier(float dt)
{
    if (!(dt > 0.0f) || !this->prepared_carrier_) { return; }
    const HorizontalCarryStep step = *this->prepared_carrier_;
    this->prepared_carrier_.reset();
    const float overlap = std::min(this->rectangle_.right(), step.previous_top.right()) -
        std::max(this->rectangle_.left(), step.previous_top.left());
    if (!this->can_act() || !this->on_flat_ground() ||
        step.id != this->carrier_id_ || !(overlap > 0.0f) ||
        !feet_at(this->rectangle_, step.previous_top.top()))
    {
        this->clear_carrier();
        return;
    }
    const float before = this->rectangle_.x;
    // A lift carries its rider by y (E2); footsteps subtract only carried x.
    this->rectangle_.offset(step.displacement_x, step.displacement_y);
    this->movement_carried_x_ = this->rectangle_.x - before;
}

void Player::choose_carrier(std::span<const Contact> contacts,
    std::span<const HorizontalSupportRef> supports)
{
    if (!this->can_act() || !this->on_flat_ground() || !this->supported_this_tick_)
    {
        this->clear_carrier();
        return;
    }
    const HorizontalSupportRef* best = nullptr;
    float best_overlap = -1.0f;
    for (const HorizontalSupportRef& candidate : supports)
    {
        if (candidate.surface == nullptr || !candidate.surface->flat()) { continue; }
        bool measured_top = false;
        for (const Contact& contact : contacts)
        {
            const SeenContact seen = seen_from(contact, this);
            if (seen.other == candidate.surface && top_normal(seen.normal)) { measured_top = true; break; }
        }
        const bool resolved_top = std::find(this->resolved_flat_supports_.begin(),
            this->resolved_flat_supports_.end(), candidate.surface) != this->resolved_flat_supports_.end();
        if (!measured_top && !resolved_top) { continue; }
        const RectangleF surface = candidate.surface->shape()->bounding_box();
        const float overlap = std::min(this->rectangle_.right(), surface.right()) -
            std::max(this->rectangle_.left(), surface.left());
        if (!(overlap > 0.0f) || !feet_at(this->rectangle_, surface.top())) { continue; }
        if (candidate.motion != 0 && candidate.motion == this->carrier_id_)
        {
            this->prepared_carrier_.reset();
            return; // Still valid established carrier wins before overlap ties.
        }
        const bool static_first = best != nullptr && candidate.motion == 0 && best->motion != 0;
        const bool same_kind = best != nullptr && (candidate.motion == 0) == (best->motion == 0);
        if (best == nullptr || overlap > best_overlap ||
            (overlap == best_overlap && (static_first || (same_kind && candidate.order < best->order))))
        {
            best = &candidate;
            best_overlap = overlap;
        }
    }
    this->carrier_id_ = best == nullptr ? 0 : best->motion;
    this->prepared_carrier_.reset();
}

PlayerTeam Player::gameplay_support_team() const
{
    if (this->fixed_slab_support_ && this->is_on_ramp() && this->can_act() && this->supported_this_tick_)
    {
        if (const auto point = this->fixed_slab_support_at(this->rectangle_);
            point && feet_at(this->rectangle_, point->y))
        {
            return this->fixed_slab_support_->surface->top_paint_team(point->x);
        }
    }
    if (!this->can_act() || !this->supported_this_tick_ || !this->on_flat_ground()) { return PlayerTeam::none; }
    const float foot_x = this->rectangle_.center().x;
    PlayerTeam answer = PlayerTeam::none;
    for (std::size_t index = 0; index < this->paint_supports_.size(); ++index)
    {
        const Structure* support = this->paint_supports_[index];
        bool duplicate = false;
        for (std::size_t previous = 0; previous < index; ++previous)
        { duplicate |= this->paint_supports_[previous] == support; }
        if (duplicate) { continue; }
        const RectangleF surface = support->shape()->bounding_box();
        if (!(foot_x >= surface.left() && foot_x < surface.right()) ||
            !feet_at(this->rectangle_, surface.top())) { continue; }
        const PlayerTeam team = support->top_paint_team(foot_x);
        if (team == PlayerTeam::none) { continue; }
        if (answer != PlayerTeam::none && answer != team) { return PlayerTeam::none; }
        answer = team;
    }
    return answer;
}

PlayerPaintUnderfootState Player::paint_underfoot_state() const
{
    if (!this->player_tuning().paint_underfoot.enabled) { return {}; }
    return { true, this->underfoot_support_team_, this->underfoot_step_team_ };
}

float Player::underfoot_speed_multiplier() const
{
    const PaintUnderfootTuning& effect = this->player_tuning().paint_underfoot;
    if (!effect.enabled || !this->can_act()) { return 1.0f; }
    if (this->underfoot_step_team_ == this->team_ || this->air_own_paint_momentum_)
    {
        return effect.own_speed_multiplier;
    }
    if (this->underfoot_step_team_ != PlayerTeam::none)
    {
        return effect.enemy_speed_multiplier;
    }
    return 1.0f;
}

float Player::underfoot_ammo_multiplier() const
{
    const PaintUnderfootTuning& effect = this->player_tuning().paint_underfoot;
    if (!effect.enabled || this->underfoot_step_team_ == PlayerTeam::none ||
        !this->can_act()) { return 1.0f; }
    return this->underfoot_step_team_ == this->team_ ? effect.own_ammo_regen_multiplier : effect.enemy_ammo_regen_multiplier;
}
float Player::ammo_regen_multiplier() const
{
    return this->underfoot_ammo_multiplier() *
        this->tuning_->handicap(this->handicap_).paint_refill;
}

int Player::handicap() const
{
    return this->handicap_;
}

void Player::set_handicap(int level)
{
    if (!handicaps::valid(level))
    {
        throw std::invalid_argument("Handicap level must be none, +1 or +2");
    }
    this->handicap_ = level;
}

std::optional<Player::PaintedSupport> Player::painted_support() const
{
    if (this->fixed_slab_support_ && this->is_on_ramp() && this->supported_this_tick_)
    {
        if (const auto point = this->fixed_slab_support_at(this->rectangle_);
            point && feet_at(this->rectangle_, point->y))
        {
            if (const auto colour = this->fixed_slab_support_->surface->top_paint_colour(point->x))
            {
                const PlayerTeam team = this->fixed_slab_support_->surface->top_paint_team(point->x);
                return PaintedSupport{ *colour, *point, team };
            }
        }
    }
    for (const Structure* support : this->paint_supports_)
    {
        const RectangleF surface = support->shape()->bounding_box();
        const float left = std::max(this->rectangle_.left(), surface.left());
        const float right = std::min(this->rectangle_.right(), surface.right());
        // Later contacts may have separated the feet from this surface. Use
        // a few representable float steps, rather than a world-sized margin.
        const float tolerance = 4.0f * std::numeric_limits<float>::epsilon() *
            std::max({ 1.0f, std::abs(surface.top()), std::abs(this->rectangle_.y),
                this->rectangle_.height, std::abs(this->rectangle_.bottom()) });
        if (left < right && std::abs(this->rectangle_.bottom() - surface.top()) <= tolerance)
        {
            const float sample_x = left + (right - left) / 2.0f;
            if (const std::optional<Colour> colour = support->top_paint_colour(sample_x))
            {
                // A seam's resolving floor can be dry while this adjacent
                // measured support is wet. Keep tint and origin together.
                const PlayerTeam team = support->top_paint_team(sample_x);
                return PaintedSupport{ *colour, { sample_x, surface.top() }, team };
            }
        }
    }
    return std::nullopt;
}

void Player::on_solid_contact(const Structure& other,
    const Vector2F& normal, float penetration)
{
    if (this->projected_fixed_slab_support_ && normal.y < 0.0f &&
        std::abs(normal.y) >= std::abs(normal.x))
    {
        if (const auto support = this->fixed_slab_support_at(this->prev_rectangle_);
            support && feet_at(this->prev_rectangle_, support->y))
        {
            const bool rises_right = this->fixed_slab_support_->end.y < this->fixed_slab_support_->start.y;
            this->rectangle_ = this->prev_rectangle_;
            this->projected_ramp_support_ = false;
            colourwars::MovingObject::set_velocity_x(0.0f);
            colourwars::MovingObject::set_velocity_y(0.0f);
            this->support_position_ = *support;
            this->supported_this_tick_ = true;
            this->hit_ceiling_this_tick_ = true;
            this->set_move_state(rises_right ? PlayerMoveState::on_ramp_right : PlayerMoveState::on_ramp_left);
            this->projected_fixed_slab_support_ = false;
            // The restored pose still has its real fixed-lifetime support.
            // Retain the line so held uphill input rejects the same blocked
            // step next tick instead of falling back into the slab/ceiling.
            return;
        }
    }
    // A grounded slope step rises with the ramp. If that rise meets a
    // ceiling, separating downward would put the feet inside the same ramp.
    // Reject the attempted step at its previous supported pose instead. A
    // jump has already cleared projection, so its ordinary head bonk remains.
    if (this->projected_ramp_support_ && normal.y < 0.0f &&
        std::abs(normal.y) >= std::abs(normal.x))
    {
        if (const auto support = this->ramp_support_at(this->prev_rectangle_);
            support && feet_at(this->prev_rectangle_, support->y))
        {
            this->rectangle_ = this->prev_rectangle_;
            this->projected_ramp_support_ = false;
            colourwars::MovingObject::set_velocity_x(0.0f);
            colourwars::MovingObject::set_velocity_y(0.0f);
            this->support_position_ = *support;
            this->supported_this_tick_ = true;
            this->hit_ceiling_this_tick_ = true;
            this->set_move_state(this->ramp_support_->rises_right ?
                PlayerMoveState::on_ramp_right : PlayerMoveState::on_ramp_left);
            return;
        }
    }
    this->rectangle_.offset(separation(normal, penetration));

    // Classify the contact by its dominant normal component.
    if (std::abs(normal.y) >= std::abs(normal.x))
    {
        if (normal.y > 0.0f)
        {
            if (this->knockback_lifted_this_tick_ && this->velocity().y < 0.0f)
            {
                // Keep upward knockback lift applied earlier this tick.
                return;
            }
            this->support_impact_speed_ = std::max(this->support_impact_speed_,
                this->velocity().y);
            const RectangleF surface = other.shape()->bounding_box();
            this->support_position_ = { (std::max(this->rectangle_.left(), surface.left()) +
                std::min(this->rectangle_.right(), surface.right())) / 2.0f,
                this->rectangle_.bottom() };
        }
        colourwars::MovingObject::set_velocity_y(0.0f);
        if (normal.y > 0.0f)
        {
            this->supported_this_tick_ = true;
            if (other.holds_flat_top_paint())
            {
                this->paint_supports_.push_back(&other);
            }
        }
        else
        {
            this->hit_ceiling_this_tick_ = true;
        }
        this->set_move_state(normal.y > 0.0f ?
            PlayerMoveState::on_ground : PlayerMoveState::on_ceiling);
        if (normal.y > 0.0f) { this->remember_flat_support(other); }
    }
    else
    {
        this->set_velocity_x(0.0f);
    }
}
void Player::on_ramp_contact(const Structure& other,
    const Vector2F& normal, float penetration)
{
    // A ramp's vertical face and flat underside resolve as walls; only its
    // hypotenuse needs slope handling.
    if (normal.y <= 0.0f)
    {
        this->on_solid_contact(other, normal, penetration);
        return;
    }
    const bool rises_right = other.ramp_rises_right();

    // Separate vertically on slopes; separation along the normal would slide
    // the player downhill and prevent climbing.
    this->rectangle_.offset(
        separation_along(normal, penetration, Vector2F::direction_down));
    if (this->knockback_lifted_this_tick_ && this->velocity().y < 0.0f) { return; }

    this->fixed_slab_support_.reset();
    this->projected_fixed_slab_support_ = false;
    this->set_move_state(rises_right ?
        PlayerMoveState::on_ramp_right : PlayerMoveState::on_ramp_left);
    this->supported_this_tick_ = true;

    this->support_impact_speed_ = std::max(this->support_impact_speed_,
        this->velocity().y);
    // On a slope the lower supporting corner touches the surface; the centre
    // of the player's bottom edge floats above it.
    const RectangleF surface = other.shape()->bounding_box();
    this->ramp_support_ = RampSupport{ surface, rises_right };
    const float support_x = rises_right ?
        this->rectangle_.right() : this->rectangle_.left();
    this->support_position_ = { std::clamp(support_x, surface.left(), surface.right()),
        this->rectangle_.bottom() };

    colourwars::MovingObject::set_velocity_y(0.0f);
}

void Player::remember_fixed_slab_support(const Structure& slab, const FixedSlabGeometry& geometry)
{
    this->ramp_support_.reset();
    this->projected_ramp_support_ = false;
    this->fixed_slab_support_ = FixedSlabSupport{
        geometry.top_start(), geometry.top_end(), &slab };
    this->clear_carrier();
}

void Player::on_fixed_slab_contact(const Structure& slab, const FixedSlabGeometry& geometry,
    const Vector2F& normal, float penetration)
{
    const Vector2F inward = geometry.inward_normal();
    const float alignment = normal.x * inward.x + normal.y * inward.y;
    // SAT may select world Y at a top endpoint. Both that normal and the
    // slab's top normal qualify; either end cap and the underside do not.
    const bool top_contact = normal.y > 0.0f &&
        std::abs(normal.y) >= std::abs(normal.x) &&
        alignment >= inward.y - 4.0f * std::numeric_limits<float>::epsilon();
    const Vector2F start = geometry.top_start();
    const Vector2F end = geometry.top_end();
    if (!top_contact || this->rectangle_.right() < start.x || this->rectangle_.left() > end.x)
    {
        this->on_solid_contact(slab, normal, penetration);
        return;
    }

    this->rectangle_.offset(separation_along(normal, penetration, Vector2F::direction_down));
    if (this->knockback_lifted_this_tick_ && this->velocity().y < 0.0f) { return; }
    this->remember_fixed_slab_support(slab, geometry);
    const bool rises_right = end.y < start.y;
    this->set_move_state(rises_right ? PlayerMoveState::on_ramp_right : PlayerMoveState::on_ramp_left);
    this->supported_this_tick_ = true;
    this->support_impact_speed_ = std::max(this->support_impact_speed_, this->velocity().y);
    if (const auto point = this->fixed_slab_support_at(this->rectangle_))
    {
        this->support_position_ = *point;
    }
    colourwars::MovingObject::set_velocity_y(0.0f);
}

std::optional<Vector2F> Player::fixed_slab_support_at(const RectangleF& body) const
{
    if (!this->fixed_slab_support_) { return std::nullopt; }
    const FixedSlabSupport& slab = *this->fixed_slab_support_;
    if (body.right() < slab.start.x || body.left() > slab.end.x) { return std::nullopt; }
    const bool rises_right = slab.end.y < slab.start.y;
    const float x = std::clamp(rises_right ? body.right() : body.left(), slab.start.x, slab.end.x);
    const float along = (x - slab.start.x) / (slab.end.x - slab.start.x);
    return Vector2F(x, slab.start.y + along * (slab.end.y - slab.start.y));
}

std::optional<Vector2F> Player::ramp_support_at(const RectangleF& body) const
{
    if (!this->ramp_support_) { return std::nullopt; }
    const RampSupport& ramp = *this->ramp_support_;
    if (body.right() < ramp.bounds.left() || body.left() > ramp.bounds.right())
    {
        return std::nullopt;
    }
    const bool rises_right = ramp.rises_right;
    const float x = std::clamp(rises_right ? body.right() : body.left(),
        ramp.bounds.left(), ramp.bounds.right());
    const float along = (x - ramp.bounds.left()) / ramp.bounds.width;
    return Vector2F(x, rises_right ? ramp.bounds.bottom() - along * ramp.bounds.height :
        ramp.bounds.top() + along * ramp.bounds.height);
}

void Player::on_jump_through_contact(const Structure& other)
{
    // Land only while moving down (+y) from above the platform on the previous tick.
    const bool moving_down = this->velocity().y > 0.0f;

    const RectangleF other_rect = other.shape()->bounding_box();
    const bool was_above = this->prev_rectangle_.bottom() <= other_rect.top();

    if (moving_down && was_above &&
        this->move_state() != PlayerMoveState::dropping_down)
    {
        this->support_impact_speed_ = std::max(this->support_impact_speed_,
            this->velocity().y);
        colourwars::MovingObject::set_velocity_y(0.0f);
        this->rectangle_.y = other_rect.top() - this->rectangle_.height;
        this->support_position_ = { (std::max(this->rectangle_.left(), other_rect.left()) +
            std::min(this->rectangle_.right(), other_rect.right())) / 2.0f, other_rect.top() };
        this->set_move_state(PlayerMoveState::on_drop_down_ground);
        this->supported_this_tick_ = true;
        this->remember_flat_support(other);
    }
}

void Player::update_weapon_position()
{
    this->primary_->set_player_center(this->center());
}
void Player::on_projectile_contact(Projectile& source,
    const Vector2F& /*normal*/, float /*penetration*/)
{
    // The projectile side is unchanged: paint still lands.
    if (this->damage_immune_)
    {
        return;
    }

    // Damage belongs to the projectile's own tuning record: its kind's for a
    // tool's shot, the sub's for a grenade and its drops (ROAD#11).
    const float damage = source.player_damage() *
        this->tuning_->handicap(this->handicap_).damage_taken;
    if (!(damage > 0.0f))
    {
        return;
    }
    const bool vulnerable = this->can_act();
    const CollisionLayer enemy_layer = this->team_ == PlayerTeam::a ?
        collision_layers::projectile_team_b : this->team_ == PlayerTeam::b ?
        collision_layers::projectile_team_a : CollisionLayer{ 0 };
    const bool from_enemy = enemy_layer != 0 && source.layer() == enemy_layer;
    this->health_ -= damage;
    if (this->health_ <= 0.0f)
    {
        this->underfoot_support_team_ = this->underfoot_step_team_ = PlayerTeam::none;
        this->air_own_paint_momentum_ = false;
        this->clear_carrier();
    }
    if (vulnerable && this->health_ <= 0.0f)
    {
        this->primary_->reset_canopy();
        // Capture the fatal contact now: the dead state arrives next update.
        // Later hits cannot replace credit. This metadata changes no damage,
        // contact, feedback, timer, or random-number decision.
        const int owner = source.player_num();
        if (from_enemy && owner >= 0 && owner < paint_owners::count)
        {
            ++this->lethal_projectiles_.enemy_by_owner[static_cast<size_t>(owner)];
            this->pending_shooter_hits_.push_back({ owner, true });
        }
        else { ++this->lethal_projectiles_.uncredited; }
        if (from_enemy && source.team() != PlayerTeam::none)
        {
            this->fatal_attacker_ = EliminationBurst{
                this->rectangle_.center(), source.team(), owner, source.team_colour() };
        }
    }

    if (damage > 0.0f && this->can_act())
    {
        const int owner = source.player_num();
        if (from_enemy && owner >= 0 && owner < paint_owners::count)
        {
            this->pending_shooter_hits_.push_back({ owner, false });
        }
        // Directional knockback for impactful hits (Sniper, Bucket, Umbrella pellets,
        // Roller, Grenade), clamped to player max_velocity so tunnelling bounds hold.
        if (damage >= knockback_min_damage)
        {
            const Vector2F shot_vel = source.shot_velocity();
            const float speed_sq = shot_vel.x * shot_vel.x + shot_vel.y * shot_vel.y;
            Vector2F dir = Vector2F::zero;
            if (speed_sq > 1.0f)
            {
                dir = shot_vel / std::sqrt(speed_sq);
            }
            else if (source.projectile_type() == ProjectileType::rolling)
            {
                dir = { this->center().x >= source.bounds().center().x ? 1.0f : -1.0f, 0.0f };
            }
            if (dir.x != 0.0f || dir.y != 0.0f)
            {
                const float strength = std::clamp(damage * knockback_damage_scale,
                    knockback_min_strength, knockback_max_strength);
                const Vector2F max_vel = this->player_tuning().max_velocity;
                const float new_vx = std::clamp(
                    colourwars::MovingObject::velocity_x() + dir.x * strength,
                    -max_vel.x, max_vel.x);
                const float lift = damage >= knockback_lift_min_damage ?
                    -std::min(knockback_max_lift, strength * knockback_lift_scale) : 0.0f;
                const float new_vy = std::clamp(
                    colourwars::MovingObject::velocity_y() + dir.y * strength * knockback_vertical_scale + lift,
                    -max_vel.y, max_vel.y);
                colourwars::MovingObject::set_velocity_x(new_vx);
                colourwars::MovingObject::set_velocity_y(new_vy);
                if (lift < 0.0f) { this->knockback_lifted_this_tick_ = true; }
                if (lift < 0.0f && this->grounded())
                {
                    this->supported_this_tick_ = false;
                    this->projected_ramp_support_ = false;
                    this->projected_fixed_slab_support_ = false;
                    this->clear_carrier();
                    this->ramp_support_.reset();
                    this->fixed_slab_support_.reset();
                    this->set_move_state(PlayerMoveState::in_air);
                }
            }
        }
        this->pending_rumble_.hit = true;
        this->start_action(PlayerAnimationState::hurt);
        this->combat_feedback_.hurt();
        if (this->preferences_->view_shake_enabled(this->player_num_)) { this->view_shake_.hurt(); }
        if (this->damage_sound_timer_ >= this->player_tuning().damage_sound_delay)
        {
            const float pitch = colourwars::deterministic_pitch_offset(
                this->pitch_counter_, this->player_num_, 0.06f);
            this->play_wave(this->damage_sound_, this->player_tuning().damage_sound.volume, pitch);
            this->damage_sound_timer_ = 0.0f;
        }
    }

    this->health_regen_timer_ = 0.0f;
}

void Player::update(float dt)
{
    // One completed contact snapshot feeds movement and the later weapon call.
    // dt0 does not refresh terrain context; the disabled path always clears it.
    if (!this->player_tuning().paint_underfoot.enabled || !this->can_act())
    {
        this->underfoot_support_team_ = this->underfoot_step_team_ = PlayerTeam::none;
        this->air_own_paint_momentum_ = false;
    }
    else if (dt > 0.0f)
    {
        const bool fixed_slab_ground = this->is_on_ramp() && this->fixed_slab_support_.has_value();
        const bool on_paintable_ground = this->on_flat_ground() || fixed_slab_ground;
        this->underfoot_step_team_ = on_paintable_ground ?
            this->underfoot_support_team_ : PlayerTeam::none;
        this->underfoot_support_team_ = PlayerTeam::none;
        if (this->grounded())
        {
            this->air_own_paint_momentum_ = false;
        }
    }
    if (dt > 0.0f && std::isfinite(dt))
    {
        this->hit_confirm_cooldown_ = std::max(0.0f, this->hit_confirm_cooldown_ - dt);
        this->hit_confirm_combo_timer_ = std::max(0.0f, this->hit_confirm_combo_timer_ - dt);
        if (this->hit_confirm_combo_timer_ <= 0.0f)
        {
            this->hit_confirm_combo_count_ = 0;
        }
    }
    this->projected_ramp_support_ = false;
    this->projected_fixed_slab_support_ = false;
    this->paint_supports_.clear();
    this->resolved_flat_supports_.clear();
    this->movement_audio_dt_ = dt;
    this->movement_start_x_ = this->rectangle_.x;
    this->movement_carried_x_ = 0.0f;
    this->movement_previous_velocity_ = this->velocity().x;
    this->movement_requested_x_ = 0.0f;
    // Age old cues before movement can emit new ones; every new event is drawn
    // on its actual tick at age zero, irrespective of the number of views.
    this->movement_feedback_.update(dt);
    this->combat_feedback_.update(dt);
    this->view_shake_.update(dt, this->preferences_->view_shake_enabled(this->player_num_));
    this->age_action(dt);
    if (this->state_ == PlayerState::alive && this->health_ <= 0.0f)
    {
        // Damage arrives during contacts, after update. Retire input before the
        // next movement tick so a fatal hit cannot produce a final jump.
        this->state_ = PlayerState::dead;
        this->flight_time_ = 0.0f;
        this->primary_->reset_motion();
        this->movement_audio_.reset();
        this->movement_feedback_.clear();
        this->had_ground_support_ = false;
        this->landing_feedback_ready_ = false;
        this->ramp_support_.reset();
        this->fixed_slab_support_.reset();
        this->reset_jump_input();
        this->set_move_state(PlayerMoveState::in_air);
        this->start_action(PlayerAnimationState::elimination);
        this->pending_rumble_.elimination = true;
        this->air_own_paint_momentum_ = false;
        this->hit_confirm_combo_timer_ = 0.0f;
        this->hit_confirm_combo_count_ = 0;
        this->hit_confirm_cooldown_ = 0.0f;
        if (this->fatal_attacker_.has_value())
        {
            this->fatal_attacker_->origin = this->rectangle_.center();
            this->pending_elimination_burst_ = this->fatal_attacker_;
            this->fatal_attacker_.reset();
        }
        this->combat_feedback_.eliminate(this->rectangle_);
        if (this->preferences_->view_shake_enabled(this->player_num_)) { this->view_shake_.eliminate(); }
        this->play_wave(this->death_sound_, this->player_tuning().death_sound.volume);
    }

    else if (this->state_ == PlayerState::alive)
    {
        this->update_movement(dt);

        // Select and advance animation during update: draw may be culled or run
        // concurrently for several views.
        this->update_animation_state();

        if (this->action_.has_value())
        {
            this->update_action_frame();
        }
        else
        {
            colourwars::AnimationObject::update(dt);
            this->clothing_.advance(dt);
        }

        this->damage_sound_timer_ += dt;
        this->update_flight(dt);
    }
    else if (this->state_ == PlayerState::dead)
    {
        this->reset_jump_input();
        this->update_animation_state();
        this->update_action_frame();
        // Frozen/developer probes must not rewind the visible outline across
        // its audio boundary before a later pause/resume.
        this->respawn_timer_ -= std::max(dt, 0.0f);

        if (this->respawn_timer_ <= 0.0f)
        {
            this->respawn();
            this->respawn_timer_ = this->player_tuning().respawn_delay;
        }
    }
	else
	{
		throw std::logic_error("Player cannot update unknown state " +
			std::to_string(static_cast<int>(this->state_)));
	}
    if (this->input_.toggle_debug)
    {
        this->showing_debug_ = !this->showing_debug_;
    }

    // Regenerate up to the configured starting health while alive. Paint
    // underfoot can pause both the delay and the regeneration on enemy paint.
    if (this->can_act())
    {
        const PlayerTuning& tuning = this->player_tuning();
        const bool regen_blocked = tuning.paint_underfoot.enabled &&
            tuning.paint_underfoot.enemy_blocks_health_regen &&
            this->underfoot_step_team_ != PlayerTeam::none && this->underfoot_step_team_ != this->team_;
        if (!regen_blocked)
        {
            if (this->health_regen_timer_ >= tuning.health_regen_delay)
            {
                this->health_ += tuning.health_regen_rate * dt;
                if (this->health_ > tuning.starting_health)
                {
                    this->health_ = tuning.starting_health;
                }
            }
            this->health_regen_timer_ += dt;
        }
    }
    this->update_redraw_sound(dt);
}
std::vector<std::unique_ptr<Projectile>>
    Player::update_weapon_and_get_projectiles(float dt,
    std::span<CollisionObject* const> objects,
    std::optional<ProjectileTargetFlags> known, std::span<Player* const> canopy_holders,
    std::span<Projectile* const> planted_breakables)
{
    this->weapon_contact_dt_ = dt;
    // Moving projectile contacts can be fatal before this phase, while state_
    // still says alive. Neither those players nor dead players can act. Stop the
    // loop explicitly because skipping update also skips normal release handling.
    if (!this->can_act())
    {
        this->primary_->stop_sounds();
        this->primary_->reset_motion();
        return {};
    }

    // Before, so the shot is affordable; after, so the HUD shows a full tank.
    // The shipping variant lives in the weapon's supply policy, independently
    // of this Debug cheat, so restoring normal cheats cannot disable it.
    if (this->infinite_ammo_)
    {
        this->primary_->reset_ammo(false);
    }
    auto projectiles = this->primary_->update_and_get_projectiles(
        this->input(),
        this->center(),
        colourwars::MovingObject::velocity(),
        this->facing_right(),
        dt, this->ammo_regen_multiplier());
    // The sub spends the tank the tool has just drawn on, so a held shot and
    // a throw in one step both pay. Its release is a shot like any other.
    if (this->sub_ != nullptr)
    {
        for (auto& released : this->sub_->update(this->input().sub_pressed, *this->primary_,
            this->center(), this->primary_->throw_direction(this->facing_right()),
            colourwars::MovingObject::velocity(), dt))
        {
            projectiles.push_back(std::move(released));
        }
    }
    // A paid shot is still a shot when its muzzle immediately contacts cover.
    // Check before launch obstruction retires it, never from held input or the
    // weapon's looping presentation flag (which also spans the cooldown).
    if (dt > 0.0f && !projectiles.empty())
    {
        this->start_action(PlayerAnimationState::firing);
    }
    if (this->infinite_ammo_)
    {
        this->primary_->reset_ammo(false);
    }
    // A launch can stop a grenade at once, against cover beside the thrower;
    // it bursts there, and its drops launch from where it stopped.
    const size_t launched = projectiles.size();
    for (size_t index = 0; index < projectiles.size(); ++index)
    {
        // The vector may grow below; the projectile itself does not move.
        Projectile& projectile = *projectiles[index];
        projectile.resolve_launch_obstruction(index < launched ?
            projectile.launch_origin(this->center()) : projectile.bounds().center(), objects,
            known, canopy_holders, planted_breakables);
        if (this->paint_audio_ != nullptr)
        {
            projectile.flush_paint_audio(*this->paint_audio_);
        }
        if (const auto contact = projectile.take_blocked_contact();
            contact && this->blocked_shot_feedback_ != nullptr)
        {
            this->blocked_shot_feedback_->emit(*contact);
        }
        auto burst = projectile.take_burst();
        const bool has_burst = !burst.empty();
        if (projectile.for_deletion() &&
            ((projectile.is_grenade() && has_burst) ||
             (!projectile.is_grenade() && projectile.projectile_type() == ProjectileType::ball &&
              projectile.bounds().width >= 70.0f)))
        {
            this->pending_launch_bursts_.push_back({ projectile.projectile_type(),
                projectile.team(), projectile.player_num(), projectile.bounds().center(),
                projectile.team_colour(), projectile.bounds().width,
                projectile.is_grenade(), has_burst });
        }
        for (auto& drop : burst)
        {
            projectiles.push_back(std::move(drop));
        }
    }
    std::erase_if(projectiles, [this](const auto& projectile)
        {
            if (!projectile->for_deletion()) { return false; }
            this->launch_retirements_.count(*projectile, false);
            return true;
        });
    return projectiles;
}
void Player::prepare_canopy(float dt)
{
    if (this->can_act())
    { this->primary_->prepare_canopy(this->input(), this->center(), this->facing_right(), dt); }
}

std::optional<WeaponCanopy> Player::canopy() const
{
    return this->can_act() ? this->primary_->canopy() : std::nullopt;
}

void Player::take_canopy_hit(float damage)
{
    if (this->can_act()) { this->primary_->take_canopy_hit(damage); }
}

void Player::set_paint_audio(PaintAudio* audio)
{
    this->paint_audio_ = audio;
}
void Player::set_blocked_shot_feedback(BlockedShotFeedback* feedback)
{
    this->blocked_shot_feedback_ = feedback;
}
void Player::update_prev_rectangle()
{
	this->prev_rectangle_ = this->rectangle_;
}

void Player::update_movement(float dt)
{
    const PlayerTuning& base = this->player_tuning();
    const float multiplier = this->underfoot_speed_multiplier();
    // Neutral/off copies the old operands without an extra multiply by one.
    const float initial = multiplier == 1.0f ? base.x_initial_velocity : base.x_initial_velocity * multiplier;
    const float acceleration = multiplier == 1.0f ? base.x_acceleration : base.x_acceleration * multiplier;
    const float braking_rate = multiplier == 1.0f ? base.x_deacceleration : base.x_deacceleration * multiplier;
    const float cap = multiplier == 1.0f ? base.max_velocity.x : base.max_velocity.x * multiplier;
    const auto previous_ramp_position = this->ramp_support_at(this->rectangle_);
    const bool on_previous_ramp = this->is_on_ramp() && previous_ramp_position &&
        feet_at(this->rectangle_, previous_ramp_position->y);
    const auto previous_slab_position = this->fixed_slab_support_at(this->rectangle_);
    const bool on_previous_slab = this->is_on_ramp() && previous_slab_position &&
        feet_at(this->rectangle_, previous_slab_position->y);
    this->jump_buffer_remaining_ = std::max(0.0f, this->jump_buffer_remaining_ - dt);
    this->ledge_grace_remaining_ = std::max(0.0f, this->ledge_grace_remaining_ - dt);
    if (this->jump_waiting_for_release_)
    {
        if (!this->input_.jump_held && !this->input_.jump_pressed)
        {
            this->jump_waiting_for_release_ = false;
        }
    }
    else if (this->input_.jump_pressed)
    {
        this->jump_buffer_remaining_ = this->player_tuning().jump_buffer_time;
    }

    const PlayerInputData input = this->input_;
    const float x_input = input.x_movement;
    const PlayerMoveState move_state = this->move_state();
    const bool drop_through = this->input_.drop_through;
    const bool jump_pressed = this->input_.jump_pressed &&
        !this->jump_waiting_for_release_;

    // One rule for the chain: a velocity within are_equal's epsilon of zero
    // is at rest, and the stick's direction is its exact sign. Every branch
    // below therefore sees a nonzero velocity or no input.
    const float velocity_x = colourwars::MovingObject::velocity_x();
    if (are_equal(velocity_x, 0.0f) && x_input != 0.0f)
    {
        colourwars::MovingObject::set_velocity_x(initial * x_input);
    }
    else if (x_input == 0.0f)
    {
        // Release braking stops at zero rather than reversing.
        if (velocity_x > 0.0f)
        {
            colourwars::MovingObject::alter_velocity_x(-braking_rate * dt);
            if (colourwars::MovingObject::velocity_x() < 0.0f)
            {
                colourwars::MovingObject::set_velocity_x(0.0f);
            }
        }
        else if (velocity_x < 0.0f)
        {
            colourwars::MovingObject::alter_velocity_x(braking_rate * dt);
            if (colourwars::MovingObject::velocity_x() > 0.0f)
            {
                colourwars::MovingObject::set_velocity_x(0.0f);
            }
        }
    }
    else if ((velocity_x > 0.0f) == (x_input > 0.0f))
    {
        colourwars::MovingObject::alter_velocity_x(acceleration * dt * x_input);
        if (std::fabs(colourwars::MovingObject::velocity_x()) > cap)
        {
            colourwars::MovingObject::set_velocity_x(std::copysign(cap, x_input));
        }
    }
    else
    {
        // Opposing input always includes release braking. Small corrections
        // must not make stopping weaker than letting go of the stick.

        const float braking = braking_rate +
            acceleration * std::fabs(x_input);
        const float time_to_stop = std::fabs(velocity_x) / braking;
        if (dt <= time_to_stop)
        {
            colourwars::MovingObject::alter_velocity_x(std::copysign(braking * dt, x_input));
        }
        else
        {
            // Spend only the remainder accelerating in the new direction;
            // braking itself cannot propel the player past zero.
            colourwars::MovingObject::set_velocity_x(std::clamp(
                acceleration * x_input * (dt - time_to_stop),
                -cap, cap));
        }
    }
    if (this->is_on_ramp())
    {
		// increase gravity on ramp
		colourwars::MovingObject::alter_velocity_y(this->player_tuning().gravity * this->player_tuning().ramp_gravity_multiplier * dt);
	}
	else
	{
		colourwars::MovingObject::alter_velocity_y(this->player_tuning().gravity * dt);
    }
    if (colourwars::MovingObject::velocity_y() > this->player_tuning().max_velocity.y)
    {
        colourwars::MovingObject::set_velocity_y(this->player_tuning().max_velocity.y);
    }

    // dropping_down lasts for one update.
    if (move_state == PlayerMoveState::dropping_down)
	{
		this->set_move_state(PlayerMoveState::in_air);
	}

    if (move_state == PlayerMoveState::on_drop_down_ground && drop_through &&
        !jump_pressed)
    {
        this->reset_jump_input();
        colourwars::MovingObject::alter_velocity_y(this->player_tuning().drop_down_velocity);
        this->set_move_state(PlayerMoveState::dropping_down);
    }
	else
	{
        this->do_jump(dt);
	}

    // Accepted jump/drop has already released support. A rider receives the
    // platform's world displacement before its own unchanged integration.
    this->apply_carrier(dt);
    const Vector2F displacement = colourwars::MovingObject::velocity() * dt;
    this->movement_requested_x_ = displacement.x;
    this->rectangle_.offset(displacement.x, displacement.y);

    // Gravity keeps ordinary contacts supplied with downward movement, but
    // must not sink a supported slope walker below an adjoining flat crest.
    // Follow only the ramp already under the body, including its endpoint
    // while the footprint still overlaps it. This cannot climb a new step.
    // do_jump and the one-way drop transition have already changed the move
    // state when support is intentionally left. Down alone does not leave a
    // solid ramp, so it must not disable its grounded surface constraint.
    if (dt > 0.0f && on_previous_ramp && this->is_on_ramp())
    {
        if (const auto support = this->ramp_support_at(this->rectangle_))
        {
            this->rectangle_.y = support->y - this->rectangle_.height;
            colourwars::MovingObject::set_velocity_y(0.0f);
            this->projected_ramp_support_ = true;
        }
    }
    if (dt > 0.0f && on_previous_slab && this->is_on_ramp())
    {
        if (const auto support = this->fixed_slab_support_at(this->rectangle_))
        {
            this->rectangle_.y = support->y - this->rectangle_.height;
            colourwars::MovingObject::set_velocity_y(0.0f);
            this->projected_fixed_slab_support_ = true;
        }
    }

    if (x_input > 0.0f)
    {
        this->set_facing_right(true);
    }
    else if (x_input < 0.0f)
    {
        this->set_facing_right(false);
    }
}

void Player::do_jump(float dt)
{
    const PlayerMoveState move_state = this->move_state();
    const bool jump_requested = !this->jump_waiting_for_release_ &&
        (this->input_.jump_pressed || this->jump_buffer_remaining_ > 0.0f);
    // A context reset blocks new takeoffs, but pausing an existing jump must
    // preserve its held-button extension when simulation resumes.
    const bool jump_held = this->input_.jump_held;
   
    if ((this->grounded() || this->ledge_grace_remaining_ > 0.0f) &&
        jump_requested)
    {
		this->start_jump();
	}
	else if (move_state == PlayerMoveState::jumping)
	{
		if (jump_held)
		{
			if (this->air_time() <= this->player_tuning().jump_max_time)
			{
				colourwars::MovingObject::alter_velocity_y(this->player_tuning().jump_acceleration * dt);
			}
			else
			{
				this->set_move_state(PlayerMoveState::in_air);
			}
		}
		else
		{
			this->set_move_state(PlayerMoveState::in_air);
		}
		this->alter_air_time(dt);
	}

    if (this->velocity_y() < -this->player_tuning().max_velocity.y)
    {
        this->set_velocity_y(-this->player_tuning().max_velocity.y);
    }
}

void Player::start_jump()
{
    this->air_own_paint_momentum_ = this->player_tuning().paint_underfoot.enabled &&
        (this->underfoot_support_team_ == this->team_ ||
         this->underfoot_step_team_ == this->team_);
    this->underfoot_support_team_ = PlayerTeam::none;
    this->clear_carrier();
    this->ramp_support_.reset();
    this->fixed_slab_support_.reset();
    this->projected_ramp_support_ = false;
    this->projected_fixed_slab_support_ = false;
    this->start_action(PlayerAnimationState::taking_off);
    // A grace jump occurs at the current airborne feet; it does not invent a
    // ground contact at the ledge. Buffered jumps use the resolved support.
    this->movement_feedback_.takeoff(this->had_ground_support_ ?
        this->support_position_ : Vector2F(this->rectangle_.center().x,
            this->rectangle_.bottom()));
    this->had_ground_support_ = false;
    this->jump_buffer_remaining_ = 0.0f;
    this->ledge_grace_remaining_ = 0.0f;
    colourwars::MovingObject::set_velocity_y(std::max(this->player_tuning().jump_launch_velocity,
        -this->player_tuning().max_velocity.y));
    this->set_air_time(0.0f);
    this->set_move_state(PlayerMoveState::jumping);
    const float pitch = colourwars::deterministic_pitch_offset(
        this->pitch_counter_, this->player_num_, 0.06f);
    this->play_wave(this->jump_sound_, this->player_tuning().jump_sound.volume, pitch);
}

const MovementFeedback& Player::movement_feedback() const
{
    return this->movement_feedback_;
}

const CombatFeedback& Player::combat_feedback() const
{
    return this->combat_feedback_;
}

const QuietCharacter& Player::quiet_character() const
{
    return this->quiet_character_;
}

void Player::set_sub_weapon(std::unique_ptr<SubWeapon> sub)
{
    this->sub_ = std::move(sub);
}

const SubWeapon* Player::sub_weapon() const
{
    return this->sub_.get();
}

const Weapon& Player::primary_weapon() const
{
    if (this->primary_ == nullptr)
    {
        throw std::runtime_error("Player has no primary weapon");
    }
    return *this->primary_;
}

void Player::set_player_input(const PlayerInputData& input)
{
	this->input_ = input;
}

const ViewShake& Player::view_shake() const { return this->view_shake_; }

void Player::clear_view_shake() { this->view_shake_.clear(); }

void Player::reset_jump_input()
{
    this->clear_carrier();
    this->jump_buffer_remaining_ = 0.0f;
    this->ledge_grace_remaining_ = 0.0f;
    this->jump_waiting_for_release_ = true;
}

void Player::observe_jump_release(bool held)
{
    if (!held) { this->jump_waiting_for_release_ = false; }
}

const RectangleF& Player::rectangle() const
{
	return this->rectangle_;
}
Vector2F Player::center() const
{
	return this->rectangle_.center();
}
const Vector2F& Player::velocity() const
{
    return colourwars::MovingObject::velocity();
}
const Camera& Player::camera() const
{
	return this->camera_;
}
const Viewport& Player::viewport() const
{
	return this->viewport_;
}
float Player::input_x_movement() const
{
	return this->input_.x_movement;
}
const Vector2F& Player::input_shoot_direction() const
{
	return this->input_.shoot_direction;
}
bool Player::input_primary_shoot() const
{
	return this->input_.primary_shoot;
}
bool Player::input_jump_pressed() const
{
	return this->input_.jump_pressed;
}
bool Player::input_jump_held() const
{
	return this->input_.jump_held;
}
PlayerMoveState Player::move_state() const
{
	return this->move_state_;
}
bool Player::showing_debug() const
{
	return this->showing_debug_;
}
const PlayerTuning& Player::player_tuning() const
{
    return this->tuning_->player();
}

void Player::place_at(const Vector2F& top_left)
{
    this->clear_rumble_events();
    this->pending_shooter_hits_.clear();
    this->pending_launch_bursts_.clear();
    this->knockback_lifted_this_tick_ = false;
    this->clear_carrier();
    this->underfoot_support_team_ = this->underfoot_step_team_ = PlayerTeam::none;
    this->air_own_paint_momentum_ = false;
    this->fatal_attacker_.reset();
    this->pending_elimination_burst_.reset();
    this->hit_confirm_combo_timer_ = 0.0f;
    this->hit_confirm_combo_count_ = 0;
    this->hit_confirm_cooldown_ = 0.0f;
    this->view_shake_.clear();
    this->quiet_character_.reset();
    this->combat_feedback_.clear();
    this->primary_->reset_motion();
    this->action_.reset();
    this->action_age_ = 0.0f;
    this->set_animation_state(PlayerAnimationState::idle);
    this->paint_supports_.clear();
    this->movement_audio_.reset();
    this->movement_audio_dt_ = 0.0f;
    this->movement_feedback_.clear();
    this->had_ground_support_ = false;
    this->landing_feedback_ready_ = false;
    this->support_impact_speed_ = 0.0f;
    this->ramp_support_.reset();
    this->fixed_slab_support_.reset();
    this->projected_ramp_support_ = false;
    this->projected_fixed_slab_support_ = false;
    this->rectangle_.set_position(top_left);
    this->prev_rectangle_ = this->rectangle_;
    this->flight_time_ = 0.0f;
    this->reset_jump_input();
    this->set_move_state(PlayerMoveState::in_air);
    this->set_air_time(0.0f);
    this->supported_this_tick_ = false;
    this->hit_ceiling_this_tick_ = false;
    colourwars::MovingObject::set_rotation(0.0f);
    colourwars::MovingObject::set_velocity(Vector2F::zero);
}

RumbleEvents Player::take_rumble_events() noexcept
{
    RumbleEvents result = this->pending_rumble_;
    result.merge(this->primary_->take_rumble_events());
    this->pending_rumble_ = {};
    return result;
}

void Player::clear_rumble_events() noexcept
{
    this->pending_rumble_ = {};
    this->primary_->clear_rumble_events();
}

void Player::on_enemy_hit(bool fatal)
{
    const auto advance_combo = [this]()
    {
        this->hit_confirm_combo_timer_ = hit_confirm_combo_window;
        this->hit_confirm_combo_count_ = std::min(this->hit_confirm_combo_count_ + 1,
            hit_confirm_combo_max);
        this->hit_confirm_cooldown_ = hit_confirm_cooldown_time;
    };
    const bool human = this->player_num_ >= 0;
    if (fatal)
    {
        if (human)
        {
            this->play_wave(this->hit_confirm_sound_,
                this->player_tuning().hit_confirm_sound.volume, hit_confirm_volume_pitch_cap);
        }
        this->pending_rumble_.kill_confirm = true;
        if (this->preferences_->view_shake_enabled(this->player_num_))
        {
            this->view_shake_.kill_confirm();
        }
        advance_combo();
        return;
    }
    this->pending_rumble_.hit_confirm = true;
    if (this->hit_confirm_cooldown_ <= 0.0f)
    {
        if (human)
        {
            const float pitch = std::min(hit_confirm_volume_pitch_cap,
                static_cast<float>(this->hit_confirm_combo_count_) * hit_confirm_combo_step);
            this->play_wave(this->hit_confirm_sound_,
                this->player_tuning().hit_confirm_sound.volume, pitch);
        }
        advance_combo();
    }
}

std::vector<ShooterHitEvent> Player::take_shooter_hit_events()
{
    std::vector<ShooterHitEvent> events;
    events.swap(this->pending_shooter_hits_);
    return events;
}

std::vector<LaunchBurstEvent> Player::take_launch_burst_events()
{
    std::vector<LaunchBurstEvent> events;
    events.swap(this->pending_launch_bursts_);
    return events;
}

std::optional<EliminationBurst> Player::take_elimination_burst() noexcept
{
    const std::optional<EliminationBurst> burst = this->pending_elimination_burst_;
    this->pending_elimination_burst_.reset();
    return burst;
}

void Player::force_respawn()
{
    this->respawn();
    this->respawn_timer_ = this->player_tuning().respawn_delay;
}

void Player::kill()
{
    this->primary_->reset_canopy();
    this->clear_carrier();
    this->fixed_slab_support_.reset();
    this->projected_fixed_slab_support_ = false;
    this->knockback_lifted_this_tick_ = false;
    this->health_ = 0.0f;
    this->health_regen_timer_ = 0.0f;
    this->underfoot_support_team_ = this->underfoot_step_team_ = PlayerTeam::none;
    this->air_own_paint_momentum_ = false;
    this->fatal_attacker_.reset();
    this->pending_elimination_burst_.reset();
    this->quiet_character_.reset();
    this->primary_->reset_motion();
}

void Player::set_coloured(bool coloured, const Colour& grey)
{
    this->grey_ = coloured ? std::nullopt : std::optional<Colour>(grey);
    this->primary_->set_paint_override(this->grey_);
}

void Player::set_showing_debug(bool showing)
{
    this->showing_debug_ = showing;
}

void Player::set_damage_immune(bool immune)
{
    this->damage_immune_ = immune;
}

void Player::set_infinite_ammo(bool infinite)
{
    this->infinite_ammo_ = infinite;
}

void Player::respawn()
{
    this->stop_redraw_sound();
    this->place_at(this->respawn_position_);
    this->health_ = this->player_tuning().starting_health;
    this->health_regen_timer_ = 0.0f;
    this->damage_sound_timer_ = this->player_tuning().damage_sound_delay;
    this->primary_->reset_ammo();
    this->primary_->reset_canopy();
    if (this->sub_ != nullptr) { this->sub_->reset(); }
    this->state_ = PlayerState::alive;
    this->play_wave(this->respawn_sound_, this->player_tuning().respawn_sound.volume);
}
void Player::stop_sounds()
{
    this->primary_->stop_sounds();
    this->stop_redraw_sound();
}
void Player::stop_tool_sounds()
{
    this->primary_->stop_sounds();
}
void Player::reset_tool_motion()
{
    this->view_shake_.clear();
    this->primary_->reset_motion();
    this->quiet_character_.reset();
}
void Player::add_voices(MatchVoices& voices)
{
    this->primary_->add_voices(voices);
    voices.add(this->redraw_voice_);
}

Player::RedrawVoice::RedrawVoice(const Player* owner,
    const std::string& sound_bank_name, const AudioResources* audio_resources,
    const std::string& effect_name) :
    MatchVoice(sound_bank_name, audio_resources, effect_name),
    owner_(owner)
{
}
bool Player::RedrawVoice::playing() const
{
    return this->playing_;
}
void Player::RedrawVoice::start(float volume)
{
    this->play(true, volume);
    this->playing_ = true;
}
void Player::RedrawVoice::pause()
{
    if (this->playing_ && !this->paused_)
    {
        MatchVoice::pause();
        this->paused_ = true;
    }
}
void Player::RedrawVoice::resume()
{
    if (this->playing_)
    {
        if (!this->owner_->redrawing())
        {
            this->stop();
            return;
        }
        if (this->paused_)
        {
            MatchVoice::resume();
            this->paused_ = false;
        }
    }
}
void Player::RedrawVoice::stop()
{
    if (this->playing_)
    {
        MatchVoice::stop();
        this->playing_ = false;
        this->paused_ = false;
    }
}

bool Player::redrawing() const
{
    return this->state_ == PlayerState::dead && !this->drawn_whole() &&
        this->respawn_redraw_.drawing(this->respawn_progress());
}

float Player::redraw_volume() const
{
    return this->player_tuning().redraw_sounds[this->redraw_index_].volume;
}

void Player::update_redraw_sound(float dt)
{
    // Drawing can be culled or repeated for several views; only a progressing
    // simulation tick starts the pen, and a long tick never catches up a replay.
    if (dt <= 0.0f)
    {
        return;
    }
    if (!this->redrawing())
    {
        this->stop_redraw_sound();
        return;
    }
    if (!this->redraw_voice_.playing())
    {
        this->redraw_voice_.start(this->redraw_volume());
    }
    else
    {
        this->redraw_voice_.set_volume(this->redraw_volume());
    }
}

void Player::stop_redraw_sound()
{
    this->redraw_voice_.stop();
}
void Player::set_move_state(PlayerMoveState state)
{
	this->move_state_ = state;
}

void Player::set_air_time(float time)
{
	this->air_time_ = time;
}

void Player::alter_air_time(float time)
{
	this->air_time_ += time;
}

void Player::set_facing_right(bool facing_right)
{
	this->facing_right_ = facing_right;
}

bool Player::facing_right() const
{
	return this->facing_right_;
}

int Player::player_num() const
{
	return this->player_num_;
}

float Player::health() const
{
	return this->health_;
}

void Player::set_camera(const Camera& camera)
{
	this->camera_ = camera;
}

const PlayerLethalProjectiles& Player::lethal_projectiles() const
{
    return this->lethal_projectiles_;
}

float Player::longest_airtime() const
{
    return this->longest_flight_;
}

void Player::update_flight(float dt)
{
    const PlayerMoveState move = this->move_state();
    if (move == PlayerMoveState::jumping || move == PlayerMoveState::in_air ||
        move == PlayerMoveState::dropping_down)
    {
        this->flight_time_ += std::max(dt, 0.0f);
        return;
    }
    this->longest_flight_ = std::max(this->longest_flight_, this->flight_time_);
    this->flight_time_ = 0.0f;
}

float Player::weapon_ammo() const
{
	return this->primary_->ammo();
}

const Colour& Player::team_colour() const
{
	return this->team_colour_;
}

PlayerState Player::state() const
{
	return this->state_;
}

PlayerTeam Player::team() const
{
	return this->team_;
}

float Player::respawn_timer() const
{
	return this->respawn_timer_;
}

float Player::respawn_progress() const
{
    // The delay is live tuning: a change mid-wait must not leave 0..1.
    const float delay = this->player_tuning().respawn_delay;
    return delay > 0.0f ?
        std::clamp(1.0f - this->respawn_timer_ / delay, 0.0f, 1.0f) : 1.0f;
}

RectangleF Player::spawn_rectangle() const
{
    return RectangleF(this->respawn_position_, this->rectangle_.size());
}

Vector2F Player::camera_focus() const
{
    if (this->state_ == PlayerState::dead &&
        this->player_tuning().respawn_delay - this->respawn_timer_ >=
            this->respawn_redraw_.camera_hold())
    {
        return this->spawn_rectangle().center();
    }
    return this->center();
}

float Player::air_time() const
{
	return this->air_time_;
}

const PlayerInputData& Player::input() const
{
	return this->input_;
}

std::string Player::player_move_state_string() const
{
    switch (this->move_state_)
    {
    case PlayerMoveState::on_ground:
        return "on_ground";
    case PlayerMoveState::on_drop_down_ground:
        return "on_drop_down_ground";
    case PlayerMoveState::dropping_down:
        return "dropping_down";
    case PlayerMoveState::on_ceiling:
        return "on_ceiling";
	case PlayerMoveState::on_ramp_left:
		return "on_ramp_left";
	case PlayerMoveState::on_ramp_right:
		return "on_ramp_right";
    case PlayerMoveState::in_air:
        return "in_air";
    case PlayerMoveState::jumping:
        return "jumping";
    };
	return "invalid";
}

bool Player::grounded() const
{
	return supported(this->move_state_);
}

bool Player::on_flat_ground() const
{
	return this->move_state_ == PlayerMoveState::on_ground ||
		this->move_state_ == PlayerMoveState::on_drop_down_ground;
}

bool Player::can_act() const
{
	return this->state_ == PlayerState::alive && this->health_ > 0.0f;
}

bool Player::is_on_ramp() const
{
	return this->move_state_ == PlayerMoveState::on_ramp_left ||
		this->move_state_ == PlayerMoveState::on_ramp_right;
}
