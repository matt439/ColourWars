#pragma once

#include "game/objects/terrain/horizontal_motion.h"
#include "game/objects/projectiles/projectile_target_flags.h"
#include "game/objects/weapons/shot_retirements.h"

#include "game/config/play_settings.h"
#include "game/contracts/match_variant.h"
#include "game/match/paint_owners.h"

#include "game/config/tuning.h"
#include "game/objects/weapon_type.h"
#include "game/objects/player_team.h"
#include "game/objects/player_input_data.h"
#include "game/objects/weapons/weapon.h"
#include "game/objects/weapons/sub_weapon.h"
#include "game/objects/player/movement_feedback.h"
#include "game/objects/weapons/combat_feedback.h"
#include "game/objects/player/movement_audio.h"
#include "game/objects/level/match_voices.h"
#include "game/carried/sound_bank_object.h"
#include "game/objects/player/respawn_redraw.h"
#include "game/objects/player/figure_clothing.h"
#include "game/objects/player/figure_attachments.h"
#include "game/objects/player/figure_person.h"
#include "game/objects/player/quiet_character.h"
#include "game/objects/level/view_shake.h"
#include "engine/math/rectanglef.h"
#include "engine/math/shape.h"
#include "engine/math/vector2f.h"
#include "game/carried/animation_object.h"
#include "engine/collision/collision_object.h"
#include "engine/collision/contacts.h"
#include "game/objects/terrain/collider.h"
#include "game/objects/terrain/collision_object_type.h"
#include "game/carried/moving_object.h"
#include "engine/audio/sound_bank.h"
#include "engine/audio/audio_resources.h"
#include "engine/render/colour.h"
#include "engine/render/camera.h"
#include "engine/render/viewport.h"
#include <array>
#include <cstdint>
#include <optional>

// Passive match-lifetime counts. Owner indices use paint_owners, not view or
// device-slot assumptions. Respawn retains them; no gameplay callback is added.
struct PlayerLethalProjectiles
{
    std::array<std::uint64_t, paint_owners::count> enemy_by_owner{};
    std::uint64_t uncredited = 0;
    bool operator==(const PlayerLethalProjectiles&) const = default;
};

// Attacker-coloured paint splash emitted when an enemy projectile eliminates a player (REV#50).
struct EliminationBurst
{
    labrador::Vector2F origin;
    PlayerTeam team = PlayerTeam::none;
    int owner = -1;
    labrador::Colour colour;
};

// Hit confirmation routed by Level back to the attacking player.
struct ShooterHitEvent
{
    int attacker_owner = -1;
    bool fatal = false;
};

// Launch-obstructed grenade/ball event forwarded to Level for burst SFX & splats.
struct LaunchBurstEvent
{
    PlayerTeam team = PlayerTeam::none;
    int owner = -1;
    labrador::Vector2F center = labrador::Vector2F::zero;
    float backdrop_splat_radius = 0.0f;
    bool is_grenade = false;
    bool has_burst = false;
};

// Owned values only: contact pointers never escape their completed phase.
struct PlayerPaintUnderfootState
{
    bool enabled = false;
    PlayerTeam support_team = PlayerTeam::none;
    PlayerTeam step_team = PlayerTeam::none;
    bool operator==(const PlayerPaintUnderfootState&) const = default;
};
enum class PlayerState
{
    alive,
    dead
};

class FixedSlabGeometry;
class BlockedShotFeedback;

enum class PlayerMoveState
{
	on_ground,
    on_drop_down_ground,
    on_ramp_left,
	on_ramp_right,
    dropping_down,
	on_ceiling,
    jumping,
    in_air,
};

// Standing on something: flat ground, a drop-through platform or a ramp. A
// ceiling contact is not support.
constexpr bool supported(PlayerMoveState state)
{
    return state == PlayerMoveState::on_ground || state == PlayerMoveState::on_drop_down_ground ||
        state == PlayerMoveState::on_ramp_left || state == PlayerMoveState::on_ramp_right;
}

enum class PlayerAnimationState
{
	idle,
	walking,
	jumping,
	falling,
    running,
    taking_off,
    landing,
    firing,
    hurt,
    elimination,
};


// How the opening and the reveal move a figure without touching the
// simulation: drawn shifted, squashed from the feet up, without its tool.
struct FigurePose
{
    labrador::Vector2F offset = labrador::Vector2F::zero;
    float squash = 0.0f;
    bool tool = true;
    // A dead figure drawn finished at its spawn: in the reveal everyone is
    // in the picture, however far its redraw had got when the clock ran out.
    bool whole = false;
};

class Player final : public colourwars::MovingObject,
                     public Collider,
                     public colourwars::AnimationObject, public labrador::TextureObject,
                     public colourwars::SoundBankObject
{
public:
    // Borrowed tuning and presentation must outlive the player. The builder supplies the spawn
    // rectangle; tuning supplies movement and health parameters.
    // The builder supplies sound_index as the roster participant, independently
    // of sparse input slots and device-less bots or Debug dummy players.
    // The match variant captures the weapon's supply policy for this player.
    Player(const labrador::RectangleF& rectangle,
        const GameTuning* tuning,
        const MovementFeedbackPresentation* movement_feedback,
        const CombatFeedbackPresentation* combat_feedback,
        const RespawnRedrawPresentation* respawn_redraw,
        labrador::RenderResources* render_resources,
        const labrador::AudioResources* audio_resources,
        const PlaySettings* preferences,
        int player_num,
        PlayerTeam team,
        std::unique_ptr<Weapon> primary_weapon,
        const labrador::Colour& team_colour,
        const labrador::Viewport& view_port,
        const labrador::Vector2F& respawn_position,
        const labrador::Vector2F& velocity = labrador::Vector2F::zero,
        float rotation = 0.0f,
        const labrador::Vector2F& origin = labrador::Vector2F::zero,
        labrador::SpriteFlip flip = labrador::SpriteFlip::none,
        float layer_depth = 0.0f,
        int sound_index = -1,
        const FigurePresentation* figure = nullptr,
        const ViewShakePresentation* view_shake = nullptr,
        const FigurePerson& person = FigurePerson(),
        MatchVariant variant = MatchVariant::standard);

    ~Player() override;

    void update(float dt) override;
    std::vector<std::unique_ptr<Projectile>>
        update_weapon_and_get_projectiles(float dt,
        std::span<labrador::CollisionObject* const> objects,
        std::optional<ProjectileTargetFlags> known = std::nullopt,
        std::span<Player* const> canopy_holders = {},
        std::span<Projectile* const> planted_breakables = {});
    // Two-phase launch API used by Level::update_players so same-tick
    // point-blank trades between participants cannot suppress higher seats.
    std::vector<std::unique_ptr<Projectile>> spawn_weapon_projectiles(float dt);
    void resolve_spawned_projectiles(std::vector<std::unique_ptr<Projectile>>& projectiles,
        std::span<labrador::CollisionObject* const> objects,
        std::optional<ProjectileTargetFlags> known = std::nullopt,
        std::span<Player* const> canopy_holders = {},
        std::span<Projectile* const> planted_breakables = {});
    // Borrowed from the owning Level; launch hits are flushed before retired
    // shots leave this function, rather than disappearing before Scene sees them.
    void set_paint_audio(PaintAudio* audio);
    void set_blocked_shot_feedback(BlockedShotFeedback* feedback);
    void draw(labrador::DrawList& draw_list) const override;

    labrador::RectangleF bounds() const override;
    // While dead, the spawn too: the redraw is there, wherever the player fell.
    labrador::RectangleF cull_bounds(float units_per_pixel) const override;

    const labrador::Shape* shape() const override;
    labrador::CollisionLayer layer() const override;
    labrador::CollisionMask mask() const override;
    labrador::CollisionTag tag() const override;
    // Lands on, climbs or is stopped by the structure, as it answers
    // jump_through, slab_geometry and ramp.
    void on_structure_contact(const Structure& other,
        const labrador::Vector2F& normal, float penetration) override;
    // Players never touch: the collision masks exclude them, so this throws.
    void on_player_contact(const Player& other,
        const labrador::Vector2F& normal, float penetration) override;
    // Takes the shot's damage, unless immune; the paint still lands.
    void on_projectile_contact(Projectile& source,
        const labrador::Vector2F& normal, float penetration) override;
    // Always false: Level holds borrowed Player pointers for the entire match.
    // A dead player respawns rather than being retired by Scene.
    bool for_deletion() const override;

    // Finish the contact phase after dispatch. Measured contacts retain adjacent
    // support candidates whose callbacks an earlier separation made redundant.
    void end_contacts(std::span<const labrador::Contact> contacts = {},
        std::span<const HorizontalSupportRef> supports = {});
    // Level supplies a copied established-carrier step before Scene updates.
    void prepare_carrier_step(std::optional<HorizontalCarryStep> step) noexcept;
    HorizontalMotionId carrier_id() const;
    const MovementFeedback& movement_feedback() const;
    const CombatFeedback& combat_feedback() const;
    const QuietCharacter& quiet_character() const;
    const ViewShake& view_shake() const;
    void clear_view_shake();

    // The equipped tool, including its current gameplay aim.
    const Weapon& primary_weapon() const;
    void prepare_canopy(float dt);
    std::optional<WeaponCanopy> canopy() const;
    void take_canopy_hit(float damage = Projectile::breakable_damage_unit);
    // The sub weapon, which spends this tool's tank; null for a player built
    // without one, who ignores the Sub action. Set before the match starts.
    void set_sub_weapon(std::unique_ptr<SubWeapon> sub);
    const SubWeapon* sub_weapon() const;
    bool aim_marker_allowed() const;
    // Movement facing, which mirrors the figure.
    bool facing_right() const;
    // The selected presentation clip and its deterministic, simulation-aged
    // action phase. Locomotion has no active action and reports frame/age zero.
    PlayerAnimationState animation_state() const;
    float action_age() const;
    int action_frame() const;
    // The match's person, whose slips this figure carries (FigurePerson), and
    // the strokes they drew it with: the respawn pen's and the eyes' source.
    const FigurePerson& person() const;
    std::vector<RespawnStroke> drawn_strokes() const;

	void set_player_input(const PlayerInputData& input);
    // Context changes discard queued jumps and require a release before a new
    // press. Level calls this when a pause/reconnect menu covers the match.
    void reset_jump_input();
    // Context transitions can observe neutral input while simulation is frozen.
    void observe_jump_release(bool held);
    void set_camera(const labrador::Camera& camera);

	const labrador::RectangleF& rectangle() const;
	labrador::Vector2F center() const;
    // Expose MovingObject's protected accessor.
    const labrador::Vector2F& velocity() const;
	const labrador::Camera& camera() const;
	const labrador::Viewport& viewport() const;
	float input_x_movement() const;
	const labrador::Vector2F& input_shoot_direction() const;
	bool input_primary_shoot() const;
	bool input_jump_pressed() const;
	bool input_jump_held() const;
	PlayerMoveState move_state() const;
    // supported(move_state()): the move state says the feet are on something.
    bool grounded() const;
    // Alive with health left: the body still moves, paints and takes contacts.
    bool can_act() const;
    // Stable human input slot, or -1 for a device-less player; not a roster
    // participant or human-pane index. Pad reassignment leaves it unchanged.
    int player_num() const;
    // Drain after completed gameplay/contact work, even when output is gated.
    // The equipped weapon's dry-trigger event joins this player's events.
    RumbleEvents take_rumble_events() noexcept;
    void clear_rumble_events() noexcept;
    // Shooter-side hit/kill confirmation routed by Level from enemy contacts.
    void on_enemy_hit(bool fatal);
    std::vector<ShooterHitEvent> take_shooter_hit_events();
    std::vector<LaunchBurstEvent> take_launch_burst_events();
    std::optional<EliminationBurst> take_elimination_burst() noexcept;

	bool showing_debug() const;

    float health() const;
    // Fatal projectile contacts, before the later dead-state transition.
    const PlayerLethalProjectiles& lethal_projectiles() const;
    // This player's round shots that cover stopped at launch, before any
    // flight (ROAD#44's tally; Level::launch_retirements sums them).
    const ShotRetirements& launch_retirements() const { return this->launch_retirements_; }
    // The longest flight that ended in a landing this match, in seconds.
    // Passive like the lethal counts: a fall to elimination never lands.
    float longest_airtime() const;

    float weapon_ammo() const;
    const labrador::Colour& team_colour() const;

    const PlayerInputData& input() const;

    PlayerState state() const;

    PlayerTeam team() const;
    // The seat's handicap level (handicaps::valid): less damage taken and a
    // faster paint refill, from tuning. Set by the builder; kept on respawn.
    int handicap() const;
    void set_handicap(int level);
    // Paint underfoot times the handicap's refill boost.
    float ammo_regen_multiplier() const;
    PlayerPaintUnderfootState paint_underfoot_state() const;
    // Live underfoot team for bot sensing before end_contacts() flips step_team.
    PlayerTeam upcoming_underfoot_team() const;

    float respawn_timer() const;
    // How far the redraw at the spawn has come: 0 at death, 1 at respawn.
    float respawn_progress() const;
    // Where the player is drawn while dead, and appears again.
    labrador::RectangleF spawn_rectangle() const;
    // What the camera follows: the player, or, a moment after death, the
    // spawn where the figure is being redrawn.
    labrador::Vector2F camera_focus() const;

    void update_weapon_position();
    void update_prev_rectangle();
    void stop_sounds();
    // The tool's looping fire voice only, as a resume re-reads held input.
    void stop_tool_sounds();
    // Lifecycle reset, separate from the audio stops.
    void reset_tool_motion();

    // Registers the tool's loop voice, then the redraw voice, so the match
    // pauses, resumes and stops them with its own (game/objects/level/match_voices.h).
    void add_voices(MatchVoices& voices);

	std::string player_move_state_string() const;

    // Developer tools. Plain state in every build; only Debug builds set it
    // (the console's overlay.player, god, ammo, goto and respawn).
    void set_showing_debug(bool showing);
    void set_damage_immune(bool immune);
    void set_infinite_ammo(bool infinite);
    // At rest at `top_left` (the character's top-left), placed exactly as a
    // respawn places it, without the respawn's health, ammo, state or sound.
    void place_at(const labrador::Vector2F& top_left);
    // Respawns now, at the spawn, as the respawn timer would.
    void force_respawn();
    // Health to zero, ignoring god: the next update dies as a fatal hit does.
    void kill();
    // Settles an alive player whose health is already zero into PlayerState::dead
    // (used at match end so final-tick eliminations draw dead/whole at spawn).
    void settle_death();

    // In the opening the figures are grey until they see their colour
    // (docs/backstory.md): uniform and tool in `grey` until coloured.
    void set_coloured(bool coloured, const labrador::Colour& grey);
    // Set by Level between updates; drawing only.
    void set_pose(const FigurePose& pose);
    // Where the figure is drawn, with its pose: at its spawn if it is dead
    // and drawn whole.
    labrador::RectangleF posed_rectangle() const;
    // The painter's whole canvas around a hitbox rectangle, overhang included.
    labrador::RectangleF figure_canvas(const labrador::RectangleF& body) const;
    // Dead, but in the picture because the reveal draws everyone.
    bool drawn_whole() const;

private:
    PaintAudio* paint_audio_ = nullptr;
    BlockedShotFeedback* blocked_shot_feedback_ = nullptr;
    labrador::Camera camera_ = labrador::Camera::default_camera;

    // Borrowed, never null. Includes player movement/health and projectile damage tuning.
    const GameTuning* tuning_ = nullptr;

    // Borrowed; null leaves the canvas at the hitbox.
    const FigurePresentation* figure_ = nullptr;
    FigureClothing clothing_;
    FigureAttachments attachments_;
    QuietCharacter quiet_character_;
    MovementFeedback movement_feedback_;
    CombatFeedback combat_feedback_;
    ViewShake view_shake_;
    MovementAudio movement_audio_;
    float movement_audio_dt_ = 0.0f;
    float movement_start_x_ = 0.0f;
    float movement_requested_x_ = 0.0f;
    float movement_previous_velocity_ = 0.0f;
    RespawnRedraw respawn_redraw_;
    std::optional<labrador::Colour> grey_;
    FigurePose pose_;
    bool had_ground_support_ = false;
    bool landing_feedback_ready_ = false;
    float weapon_contact_dt_ = 0.0f;
    float support_impact_speed_ = 0.0f;
    const MovementFeedbackPresentation* movement_feedback_look_ = nullptr;
    const ViewShakePresentation* view_shake_look_ = nullptr;
    labrador::Vector2F support_position_;
    // The last resolved upright ramp, copied rather than borrowed from Scene.
    // Grounded travel follows this surface before contacts so a continuous
    // crest cannot become a wall merely because gravity was applied first.
    struct RampSupport
    {
        labrador::RectangleF bounds;
        bool rises_right = false;
    };
    std::optional<RampSupport> ramp_support_;
    bool projected_ramp_support_ = false;
    std::optional<labrador::Vector2F> ramp_support_at(
        const labrador::RectangleF& body) const;
    // Fixed slabs are immutable, non-retiring Scene objects for the round.
    // The owning Level outlives its Players; no destructor dereferences this
    // borrow. Retaining it also permits post-paint queries when exact tangent
    // projection leaves no penetrating contact in the current phase.
    struct FixedSlabSupport
    {
        labrador::Vector2F start;
        labrador::Vector2F end;
        const Structure* surface = nullptr;
    };
    std::optional<FixedSlabSupport> fixed_slab_support_;
    bool projected_fixed_slab_support_ = false;
    std::optional<labrador::Vector2F> fixed_slab_support_at(
        const labrador::RectangleF& body) const;
    void remember_fixed_slab_support(const Structure& slab, const FixedSlabGeometry& geometry);
    // Supports holding paint on a flat top (holds_flat_top_paint), borrowed
    // only for this contact phase; query after every paint callback.
    std::vector<const Structure*> paint_supports_;
    // Successful flat resolving callbacks can differ from measured normals
    // at one-way edges. These borrows end with the current contact phase.
    std::vector<const Structure*> resolved_flat_supports_;
    struct PaintedSupport
    {
        labrador::Colour colour;
        labrador::Vector2F position;
        PlayerTeam team = PlayerTeam::none;
    };
    std::optional<PaintedSupport> painted_support() const;
    PlayerTeam gameplay_support_team() const;
    float underfoot_speed_multiplier() const;
    float underfoot_ammo_multiplier() const;
    // Only an immutable Level identity crosses contact phases; no borrowed
    // structure/contact pointer survives end_contacts. The step is consumed
    // before personal integration; applied distance is reset each update.
    HorizontalMotionId carrier_id_ = 0;
    std::optional<HorizontalCarryStep> prepared_carrier_;
    float movement_carried_x_ = 0.0f;
    void clear_carrier() noexcept;
    void apply_carrier(float dt);
    void remember_flat_support(const Structure& other);
    void choose_carrier(std::span<const labrador::Contact> contacts,
        std::span<const HorizontalSupportRef> supports);
    PlayerTeam underfoot_support_team_ = PlayerTeam::none;
    PlayerTeam underfoot_step_team_ = PlayerTeam::none;
    // Preserves own-paint horizontal speed across a jump until landing on neutral/enemy paint.
    bool air_own_paint_momentum_ = false;

    const PlayerTuning& player_tuning() const;

    std::unique_ptr<Weapon> primary_ = nullptr;
    std::unique_ptr<SubWeapon> sub_ = nullptr;
    RumbleEvents pending_rumble_;

    // Health and respawn delay are initialized from tuning in the constructor.
    float health_ = 0.0f;
    float damage_sound_timer_ = 0.0f;
    float air_time_ = 0.0f;
    float jump_buffer_remaining_ = 0.0f;
    float ledge_grace_remaining_ = 0.0f;
    bool jump_waiting_for_release_ = false;
    bool facing_right_ = true;
    bool showing_debug_ = false;
    // Developer cheats: no paint damage; the tank refilled around every shot.
    bool damage_immune_ = false;
    bool infinite_ammo_ = false;
    int handicap_ = 0;
    PlayerState state_ = PlayerState::alive;
    float respawn_timer_ = 0.0f;
    PlayerInputData input_ = PlayerInputData();
    PlayerMoveState move_state_ = PlayerMoveState::in_air;
    PlayerAnimationState animation_state_ = PlayerAnimationState::idle;
    std::optional<PlayerAnimationState> action_;
    float action_age_ = 0.0f;
    struct ActionClip
    {
        int frames = 0;
        float frame_time = 0.0f;
    };
    std::array<ActionClip, 5> action_clips_;
    // Each animation state's uniform frame, body strip and paint strip,
    // resolved once in the constructor so a state change resolves no name.
    struct FigureClip
    {
        labrador::RenderResources::SheetFrame uniform;
        labrador::RenderResources::SheetStrip body;
        labrador::RenderResources::SheetStrip paint;
    };
    static constexpr size_t animation_state_count_ =
        static_cast<size_t>(PlayerAnimationState::elimination) + 1;
    std::array<FigureClip, animation_state_count_> figure_clips_;
    labrador::RenderResources::SpriteSheetHandle idle_sheet_;
    labrador::RectangleI idle_body_;
    labrador::RectangleI idle_paint_;
    // The person's face band over each state's body frames, resolved once;
    // empty for the house hand, whose faces are the body frames' own. Every
    // locomotion state draws the idle band, as it shares idle's torso.
    FigurePerson person_;
    const RespawnRedrawPresentation* respawn_look_ = nullptr;
    std::array<std::vector<labrador::RectangleI>, animation_state_count_> face_bands_;
    // The canvas texels the bands replace, taken with the bands: they are
    // baked art, so a tuned band waits for the next build like they do.
    labrador::RectangleF face_band_texels_;
    // A body frame, with the person's band over its face when they have one.
    void draw_body(labrador::DrawList& draw_list, const labrador::RectangleI& source,
        const labrador::RectangleF& canvas, const labrador::RectangleI* band,
        labrador::SpriteFlip flip) const;
    const labrador::RectangleI* face_band(bool idle) const;

    int player_num_ = 0;
    PlayerTeam team_ = PlayerTeam::none;
    labrador::Colour team_colour_ = labrador::Colour::gray;
    labrador::Viewport viewport_ = labrador::Viewport();

    labrador::RectangleF rectangle_ = labrador::RectangleF::zero;
    labrador::RectangleF prev_rectangle_ = labrador::RectangleF::zero;

    labrador::Vector2F respawn_position_ = labrador::Vector2F::zero;

    const PlaySettings* preferences_ = nullptr;

    // The pen heard while the figure is redrawn at its spawn. It keeps its
    // own playing and paused state, so a pause touches it only while it
    // sounds, and a resume stops it instead if the redraw has ended since.
    class RedrawVoice final : public MatchVoice
    {
    public:
        RedrawVoice() = default;
        RedrawVoice(const Player* owner, const std::string& sound_bank_name,
            const labrador::AudioResources* audio_resources,
            const std::string& effect_name);
        bool playing() const;
        void start(float volume);
        void pause() override;
        void resume() override;
        void stop() override;
    private:
        const Player* owner_ = nullptr;
        bool playing_ = false;
        bool paused_ = false;
    };

    // Sound handles resolved once at construction.
    labrador::SoundBank::WaveHandle damage_sound_;
    labrador::SoundBank::WaveHandle death_sound_;
    labrador::SoundBank::WaveHandle jump_sound_;
    labrador::SoundBank::WaveHandle respawn_sound_;
    labrador::SoundBank::WaveHandle hit_confirm_sound_;
    RedrawVoice redraw_voice_;
    size_t redraw_index_ = 0;
    std::uint32_t pitch_counter_ = 0;
    float hit_confirm_combo_timer_ = 0.0f;
    int hit_confirm_combo_count_ = 0;
    float hit_confirm_cooldown_ = 0.0f;
    std::optional<EliminationBurst> fatal_attacker_;
    std::optional<EliminationBurst> pending_elimination_burst_;
    std::vector<ShooterHitEvent> pending_shooter_hits_;
    std::vector<LaunchBurstEvent> pending_launch_bursts_;


    float health_regen_timer_ = 0.0f;

	const labrador::RectangleF* collision_rectangle() const;

	CollisionObjectType collision_type() const;

	// Set by the responses that resolve a vertical contact; cleared after
	// every contact phase. Sideways and ignored platform contacts set neither.
	bool supported_this_tick_ = false;
	bool hit_ceiling_this_tick_ = false;
	bool knockback_lifted_this_tick_ = false;

	void touch(Collider& receiver,
		const labrador::Vector2F& normal, float penetration) override;

	// Resolve flat surfaces using the contact normal and penetration depth.
	void on_solid_contact(const Structure& other,
		const labrador::Vector2F& normal,
		float penetration);

	void on_ramp_contact(const Structure& ramp,
		const labrador::Vector2F& normal, float penetration);

    void on_fixed_slab_contact(const Structure& slab, const FixedSlabGeometry& geometry,
        const labrador::Vector2F& normal, float penetration);

	void on_jump_through_contact(const Structure& other);
	void settle_slope_supports(std::span<const labrador::Contact> contacts);
	void record_landing_feedback();
	void resolve_contact_cues_and_motion(std::span<const labrador::Contact> contacts,
		std::span<const HorizontalSupportRef> supports, bool established_support,
		const std::optional<PaintedSupport>& pre_jump_paint = std::nullopt);

	void update_movement(float dt);
	void do_jump(float dt);
    void start_jump();

    PlayerAnimationState calculate_animation_state() const;

    // Select the clip during update; rendering may run concurrently for several views.
    void update_animation_state();
    void set_animation_state(PlayerAnimationState state, bool restart = false);
    void start_action(PlayerAnimationState state);
    void age_action(float dt);
    void update_action_frame();
    ActionClip action_clip(PlayerAnimationState state) const;
    void draw_figure(labrador::DrawList& draw_list,
        const labrador::RectangleF& rectangle, bool idle = false) const;
    void draw_respawn(labrador::DrawList& draw_list) const;

    const PlayerAnimationTuning& animation_info(PlayerAnimationState state) const;

    void respawn();
    bool redrawing() const;
    float redraw_volume() const;
    void update_redraw_sound(float dt);
    void stop_redraw_sound();

    void set_facing_right(bool facing_right);

    float air_time() const;
    void set_air_time(float air_time);
    void alter_air_time(float change);

    void set_move_state(PlayerMoveState move_state);

    // On flat ground or a drop-through platform, not a ramp.
    bool on_flat_ground() const;
    bool is_on_ramp() const;
    PlayerLethalProjectiles lethal_projectiles_{};
    ShotRetirements launch_retirements_;
    float flight_time_ = 0.0f;
    float longest_flight_ = 0.0f;
    void update_flight(float dt);
};
