#pragma once

#include "game/contracts/horizontal_motion_contract.h"
#include "game/objects/terrain/horizontal_motion.h"
#include "game/objects/projectiles/projectile_target_flags.h"
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace labrador
{
    class Scene;
    class CollisionObject;
}
class Player;
class Structure;
struct PlayerTuning;
class TranslatingStructurePaintable;
class TeamGateStructurePaintable;

// The stage structures a Level drives each step (HYG#40): its translating
// movers and their supports, its team gates and the projectile targets, with
// what those targets answer about movers and fixed slabs (REV#6).
// Every pointer is a borrow from the Level's Scene, collected once by admit()
// when the builder's objects are admitted. Admitted fixed movers explicitly
// refuse retirement and the scene never retires a structure or a player, so
// the borrows live for the match; no terrain add/remove API is exposed after
// admission. The Scene and the players are passed in to each call that reads
// them; this keeps no pointer to either.
class LevelStructures
{
public:
    // One step's prepared movement, validated before any of it is committed.
    struct Frame
    {
        std::vector<HorizontalPreparedStep> motions;
        std::vector<std::optional<HorizontalCarryStep>> carriers;
    };

    // Collects the movers (validated before any is bound), then the gates,
    // then the projectile targets, each in Scene order, with their flags and
    // the structures among them. Throws std::invalid_argument when the movers
    // cannot be admitted.
    void admit(const labrador::Scene& scene, std::span<Player* const> players,
        const PlayerTuning& player_tuning);

    // Static admission check for startup and user-stage validation (no Scene or
    // live Players required): verifies mover/lift corridors against world bounds
    // and blocking geometry plus fixed-step budget at initial zero velocity.
    static void validate_static_admission(const labrador::RectangleF& out_of_bounds,
        std::span<const std::unique_ptr<labrador::CollisionObject>> built_objects,
        const PlayerTuning& player_tuning);

    bool has_horizontal_motion() const;
    Frame prepare(float dt, const labrador::Scene& scene,
        std::span<Player* const> players, const PlayerTuning& player_tuning) const;
    void commit(const Frame& prepared, std::span<Player* const> players) noexcept;
    void publish_zero(std::span<Player* const> players) noexcept;
    std::vector<HorizontalStructureState> horizontal_structure_states() const;
    // Every structure in Scene order, with its mover's identity if it has one.
    std::span<const HorizontalSupportRef> supports() const;

    // Once a step, before any of the step's movement or paint.
    void settle_gates(std::span<Player* const> players);
    // The stage's team gates in Scene order.
    std::span<const TeamGateStructurePaintable* const> team_gates() const;

    // Scene-owned geometry and players, which live for the whole match. Flying
    // paint sweeps this list so its cost does not grow with other projectiles.
    std::span<labrador::CollisionObject* const> projectile_targets() const;
    // What projectile_targets() answers about movers and fixed slabs, asked
    // once in admit(). The list never changes afterwards, and neither answer
    // can: a structure is a mover or a slab by construction.
    ProjectileTargetFlags target_flags() const;
    // Every structure among the targets, in Scene order.
    std::span<Structure* const> structure_targets() const;

private:
    void admit_horizontal(const labrador::Scene& scene, std::span<Player* const> players,
        const PlayerTuning& player_tuning);
    void validate_admission(const labrador::Scene& scene,
        std::span<Player* const> players) const;
    void validate_budget(const Frame* prepared, const labrador::Scene& scene,
        std::span<Player* const> players, const PlayerTuning& player_tuning) const;
    // E3b: a lift whose prepared step would close on a living player holds
    // still for that step instead; replaced before the budget check.
    void hold_closing_lifts(Frame& frame, float dt, const labrador::Scene& scene,
        std::span<Player* const> players) const;

    std::vector<TranslatingStructurePaintable*> horizontal_structures_;
    std::vector<HorizontalSupportRef> horizontal_supports_;
    std::vector<const TeamGateStructurePaintable*> team_gates_view_;
    std::vector<TeamGateStructurePaintable*> team_gates_;
    std::vector<labrador::CollisionObject*> projectile_targets_;
    ProjectileTargetFlags target_flags_;
    std::vector<Structure*> structure_targets_;
    // Reusable scratch storage for hold_closing_lifts (avoids per-tick allocs).
    mutable std::vector<std::pair<const labrador::CollisionObject*, horizontal_motion_contract::Box>> lift_blocking_;
    mutable std::vector<horizontal_motion_contract::Box> lift_others_;
};
