#pragma once

#include "game/objects/player_input_data.h"
#include "game/objects/sub_type.h"
#include "game/objects/weapon_type.h"
#include "game/config/tuning.h"
#include "game/ai/match_bot_support.h"
#include "game/ai/match_bot_locomotion.h"
#include "game/ai/bot_random.h"
#include "engine/math/rectanglef.h"
#include "engine/math/scalar.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace match_bot_math
{
	inline float clamp_span(float value, float low, float high, float fallback)
	{
		return low <= high ? std::clamp(value, low, high) : fallback;
	}

	inline float wrap_shoot_angle(float angle)
	{
		return std::remainder(angle, 2.0f * labrador::pi);
	}
}

// Value observations for the shipping decision policy. The driver includes
// only living enemies and standing enemy sprinklers within the shared sight
// range and with a clear sight line, which an enemy paint wall also blocks
// (REV#21). No unseen enemy position survives as a pursuit target.
struct MatchBotObservation
{
	struct Enemy
	{
		labrador::Vector2F center;
		labrador::Vector2F velocity;
		// The enemy's own engagement distance with its visible tool.
		float engage_distance = 0.0f;
		// Normalized health in [0, 1].
		float health = 1.0f;
	};

	labrador::Vector2F center;
	labrador::Vector2F velocity;
	labrador::Vector2F size;
	bool alive = false;
	bool grounded = false;
	bool on_platform = false;
	bool facing_right = true;
	// Normalized health in [0, 1].
	float health = 1.0f;
	float ammo = 0.0f;
	// Public remaining match seconds; negative when untimed or unknown.
	float match_time_remaining = -1.0f;
	// Public position of an unlocked contestable Act-3 Flood-Fill Swatch.
	std::optional<labrador::Vector2F> fill_beacon;
	// Endless paint ignores reserve and full-shot affordability observations.
	bool refill_enabled = true;
	// The seat's handicap refill multiplier; footing scaling comes from player state.
	float paint_refill = 1.0f;
	// Paint underfoot is on. footing is the support top under the body this
	// step, as the player's movement and refill read it. The rest are read
	// only for a refill: the ahead footings are this floor a short stride to
	// either side, at the leading foot and one braking distance further
	// (enemy if either is); on enemy paint, the refuges are how far along
	// this floor each way the nearest ground that isn't enemy paint lies,
	// negative where the floor ends or none lies within sight.
	bool underfoot = false;
	MatchBotFooting footing = MatchBotFooting::none;
	MatchBotFooting ahead_left = MatchBotFooting::none;
	MatchBotFooting ahead_right = MatchBotFooting::none;
	float refuge_left = -1.0f;
	float refuge_right = -1.0f;
	bool shot_empty = false;
	float engage_distance = 0.0f;
	WeaponType weapon = WeaponType::sprayer;
	bool canopy_broken = false;
	// The sub it carries and whether a Sub press now would throw it (ROAD#11).
	std::optional<SubType> sub;
	bool sub_ready = false;
	std::vector<Enemy> enemies;
	// Visible enemy sprinklers' centres: shot at in this tool's reach while no
	// enemy is engaged, never pursued (REV#21).
	std::vector<labrador::Vector2F> enemy_sprinklers;
	// In-range visible fill trigger tiles, nearest first. Aim only.
	std::vector<labrador::Vector2F> fill_triggers;
	// Sampled visible non-team scoring tiles, refreshed only for a replan.
	std::vector<labrador::Vector2F> territory;
	// Subset of sampled visible (or gate-routed) tiles owned by the opposing team (2x swing).
	std::vector<labrador::Vector2F> enemy_territory;
	// Non-team paint beyond a permitted gate: useful route destinations, but
	// occluded by projectile cover and never offered as paint aim targets.
	std::vector<labrador::Vector2F> route_territory;
	// Deterministic visible top paint on the current support, aim only. It
	// never supplies a standing/descent goal or consumes the navigation RNG.
	// A deliberate tool with none there may take another scoring top whose
	// straight launch from this pose, grounded or airborne, lands on it.
	std::optional<labrador::Vector2F> support_paint;
	// The support that support_paint lies on; valid only with it.
	labrador::RectangleF support_bounds;
	// Visible in-range non-team top paint on the current support, even where
	// this pose's launch clearance rejects every tile. Refreshed with it.
	// True when the driver populated support_open with a fresh surface scan.
	bool support_scanned = false;
	bool support_open = false;
	// Non-team top tiles on the current support, seen or not; negative when
	// this step did not scan the paint.
	int support_unpainted = -1;
	std::vector<labrador::RectangleF> obstacles;
	// Rectangular standing surfaces, distinct from conservative sight bounds.
	// One-way supports may be crossed by a deliberate downward route.
	std::vector<MatchBotSupport> supports;
	std::vector<MatchBotRamp> ramps;
};

// One opponent's match-lifetime decisions, independent of cameras and devices.
// Local standing/descent and adjacent-support ascents are a foundation for
// arena qualification, not complete platform path finding.
class MatchBot
{
public:
	MatchBot(const GameTuning* tuning, BotDifficulty difficulty, std::uint64_t seed);
	PlayerInputData think(const MatchBotObservation& view);
	bool needs_territory() const;
	// Settled gate permission changed. Discard held traversal state and replan
	// on this observation, retaining the reserve policy and random sequence.
	void replan_traversal();
	// A slow straight tool that qualifies each support shot before firing.
	bool deliberate(WeaponType weapon) const;
	// A finishing window is pending or open; the driver requalifies support aim.
	bool finishing() const;
	// Grounded on a moving paintable support at the last step; the driver
	// scans its top paint every step while the bot rides it.
	bool riding() const;
	// Holding fire until the reserve resumes.
	bool refilling() const;
	// The difficulty it was built with. Read-only, for measurement.
	BotDifficulty difficulty() const;
	std::uint64_t random();

private:
	const GameTuning* tuning_;
	MatchBotLocomotion locomotion_;
	BotDifficulty difficulty_;
	BotRandom random_;
	int react_in_ = 0;
	int replan_in_ = 0;
	int blocked_steps_ = 0;
	int recovery_left_ = 0;
	int progress_steps_ = 0;
	labrador::Vector2F progress_origin_;
	int jump_left_ = 0;
	bool jump_was_held_ = false;
	bool refilling_ = false;
	bool had_alive_step_ = false;
	bool has_goal_ = false;
	labrador::Vector2F goal_;
	bool has_paint_goal_ = false;
	labrador::Vector2F paint_goal_;
	float heading_ = 1.0f;
	PlayerInputData decision_;
	// The decision's single error draw, reapplied when a slow tool re-aims.
	float aim_error_ = 0.0f;
	bool ascending_ = false;
	bool ascent_airborne_ = false;
	bool continue_ascent_ = false;
	int ascent_steps_left_ = 0;
	bool seeking_after_descent_ = false;
	bool descent_airborne_ = false;
	int descent_turns_ = 0;
	// Supports are tracked by identity; a moving one refreshes its bounds.
	// Visited entries expire after ~14s of non-climbing play so surviving bots
	// reclaim stolen platforms without expiring a long climb mid-chain.
	struct VisitedSupport
	{
		MatchBotSupport support;
		int expires_in = 0;
	};
	MatchBotSupport ascent_support_;
	labrador::Vector2F ascent_takeoff_;
	std::vector<VisitedSupport> visited_supports_;
	// Active combat weave / strafe-jumping / paint sweep state (deterministic via random_).
	float strafe_dir_ = 1.0f;
	int strafe_steps_left_ = 0;
	int combat_jump_cooldown_ = 0;
	int sweep_phase_ = 0;
	int easy_pace_ = 0;
	bool has_route_goal_ = false;
	bool has_territory_goal_ = false;
	bool has_descent_goal_ = false;
	bool topping_up_ = false;
	bool ascent_crossing_ = false;
	float ascent_target_anchor_ = 0.0f;
	std::vector<std::uint8_t> obstacle_one_way_;
	bool climbing_ramp_ = false;
	int ramp_steps_left_ = 0;
	MatchBotRamp ramp_;
	labrador::Vector2F ramp_exit_;
	// A chain's final scoring landing holds the bot there for a finite window
	// long enough to recover its reserve and pass one cooldown.
	bool finish_pending_ = false;
	int finish_left_ = 0;
	MatchBotSupport finish_support_;
	float finish_x_ = 0.0f;
	// The finishing support's left edge when finish_x_ was chosen; a moving
	// support carries the held position with it.
	float finish_anchor_ = 0.0f;
	// The moving support ridden last step and the hold left on this ride.
	bool riding_ = false;
	bool cached_support_open_ = false;
	bool fill_override_allowed_ = true;
	bool canopy_hold_ = false;
	MatchBotSupport ride_support_;
	int ride_hold_left_ = 0;
	// The fewest unpainted tiles seen on this ride, and the steps able to
	// fire since that last fell. A ride that stops painting ends its hold.
	int ride_unpainted_ = -1;
	int ride_stalled_ = 0;
	// The last grounded centre that was not enemy paint, for a refill's way back.
	bool has_off_enemy_ = false;
	labrador::Vector2F off_enemy_center_;

	static constexpr float top_up_threshold(BotDifficulty difficulty) noexcept
	{
		return difficulty == BotDifficulty::hard ? 0.88f : 0.76f;
	}
	static float set_aim(PlayerInputData& input, float angle);
	float random_unit();
	void decide(const MatchBotObservation& view, const MatchBotObservation::Enemy* canopy_threat);
	void reset_for_death(const PlayerInputData& neutral);
	void update_reserve_state(const MatchBotObservation& view, const BotTuning& policy);
	void update_progress_and_stuck(const MatchBotObservation& view, const BotTuning& policy);
	void update_ride_state(const MatchBotObservation& view, const BotTuning& policy);
	void aim_deliberate_or_fill(const MatchBotObservation& view, PlayerInputData& input) const;
	const MatchBotObservation::Enemy* select_enemy(const MatchBotObservation& view,
		float& nearest_sq) const;
	float combat_movement(const MatchBotObservation& view,
		const MatchBotObservation::Enemy& enemy, bool wounded, bool enemy_wounded);
	bool choose_combat_jump(const MatchBotObservation& view, bool engaging,
		bool retreating, bool wounded_disengaging);
	bool update_top_up(const MatchBotObservation& view, bool engaging, bool has_enemy,
		bool has_sprinkler, bool finishing, bool seek_fill);
	void apply_sub_decision(const MatchBotObservation& view,
		const MatchBotObservation::Enemy* enemy, bool engaging,
		const MatchBotObservation::Enemy* canopy_threat, bool recovering);
	void choose_territory(const MatchBotObservation& view);
	bool standing_goal(const MatchBotObservation& view, labrador::Vector2F aim,
		labrador::Vector2F& standing) const;
	bool clear_standing(const MatchBotObservation& view, labrador::Vector2F center) const;
	bool clear_route(const MatchBotObservation& view, labrador::Vector2F center) const;
	bool clear_route(const MatchBotObservation& view, labrador::Vector2F from, labrador::Vector2F to) const;
	// The body (half-extents half) swept from `from` to `to` enters the
	// positive interior of `bounds`. Clipped in double, so touching an edge
	// or ending on it is clear.
	static bool crosses_interior(labrador::Vector2F from, labrador::Vector2F to,
		const labrador::RectangleF& bounds, labrador::Vector2F half);
	void choose_descent(const MatchBotObservation& view);
	void choose_ascent(const MatchBotObservation& view);
	void steer_ascent(const MatchBotObservation& view, PlayerInputData& input);
	void remember_descent(const MatchBotObservation& view, labrador::Vector2F goal);
	void choose_ramp(const MatchBotObservation& view);
	void steer_ramp(const MatchBotObservation& view, PlayerInputData& input);
	void open_finish(const MatchBotObservation& view, const MatchBotSupport& support);
	const MatchBotSupport* moving_support(const MatchBotObservation& view) const;
	void steer_finish(const MatchBotObservation& view, PlayerInputData& input);
	bool clear_ramp_path(const MatchBotObservation& view, labrador::Vector2F from,
		labrador::Vector2F to, const MatchBotRamp& ramp) const;
	bool obstacle_one_way(size_t index, const MatchBotObservation& view) const;
	bool obstacle_ahead(const MatchBotObservation& view) const;
	bool obstacle_in_direction(const MatchBotObservation& view, float direction) const;
	bool ledge_ahead(const MatchBotObservation& view) const;
	bool ledge_in_direction(const MatchBotObservation& view, float direction) const;
	bool unscored_floor(const MatchBotObservation& view) const;
	void mark_visited(const MatchBotSupport& support);
	bool is_visited(const MatchBotSupport& support) const;
	bool is_visited_bounds(const labrador::RectangleF& bounds) const;
	// The angle to use the sub at now, if the bot should: the sub is ready,
	// using it leaves the reserve above its low mark (and a grenade thrown at
	// an enemy beyond the tool's reach at least bots.sub_reserve), and its own
	// rule holds.
	// A grenade's flight passes within bots.sub_throw_miss of the selected
	// visible enemy; a sprinkler's lands that close to unowned scoring floor
	// ahead while no enemy is engaged; a wall stands between the bot and the
	// selected visible enemy whose tool reaches it, in the wall's height.
	std::optional<float> sub_use(const MatchBotObservation& view,
		const MatchBotObservation::Enemy* enemy, bool engaging, float movement) const;
	// The roller's fixed throw angle on the side it faces; empty for any other tool.
	std::optional<float> roller_throw(const MatchBotObservation& view, bool right) const;
};
