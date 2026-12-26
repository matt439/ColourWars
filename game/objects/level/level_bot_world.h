#pragma once

#include "game/ai/bot_world.h"
#include <vector>

namespace labrador
{
    class Scene;
}
class Player;
class Projectile;
class LevelStructures;
class PaintFill;

// A Level's world as its shipping bots see it (HYG#40). Every member is a
// borrow from the owning Level, which never moves: the scene, its player
// vector (indexed by roster participant, never resized), its structures,
// whose projectile targets are admitted after this is built, and its admitted
// shots in scene order, which retire_projectiles prunes before anything is
// destroyed, so no pointer there is dead. Reads go through the borrows on
// each call, so nothing here is a copy.
class LevelBotWorld final : public BotWorld
{
public:
    LevelBotWorld(const labrador::Scene& scene, const std::vector<Player*>& players,
        const LevelStructures& structures, const std::vector<Projectile*>& projectiles,
        const PaintFill* fill = nullptr, const float* timer = nullptr, bool practice = false);
    LevelBotWorld(const LevelBotWorld&) = delete;
    LevelBotWorld& operator=(const LevelBotWorld&) = delete;
    LevelBotWorld(LevelBotWorld&&) = delete;
    LevelBotWorld& operator=(LevelBotWorld&&) = delete;

    int participant_count() const override;
    BotBody body(int participant) const override;
    std::vector<PlayerTeam> gate_permissions() const override;
    std::optional<BotFillObservation> visible_fill(PlayerTeam viewer,
        const std::function<bool(labrador::Vector2F)>& sees) const override;
    float match_time_remaining() const override;
    std::optional<labrador::Vector2F> active_fill_beacon(PlayerTeam viewer) const override;
    // Exact scoring tiles in Scene paintable-role order (Level::paint_surfaces).
    std::vector<PaintSurfaceSample> paint_surfaces() const override;
    void fill_paint_surfaces(std::vector<PaintSurfaceSample>& out) const override;
    std::vector<labrador::RectangleF> obstacles(PlayerTeam permitted) const override;
    std::vector<MatchBotSupport> supports(PlayerTeam permitted) const override;
    std::vector<MatchBotRamp> ramps() const override;
    std::optional<PlayerTeam> top_paint_team(labrador::Vector2F foot,
        PlayerTeam permitted) const override;
    std::vector<BotPlantedSub> planted_subs() const override;
    bool line_of_sight(labrador::Vector2F from, labrador::Vector2F to) const override;
    bool traversal_line_of_sight(labrador::Vector2F from, labrador::Vector2F to,
        PlayerTeam team) const override;

private:
    const PaintFill* fill_;
    const float* timer_ = nullptr;
    bool practice_ = false;
    const labrador::Scene& scene_;
    const std::vector<Player*>& players_;
    const LevelStructures& structures_;
    const std::vector<Projectile*>& projectiles_;
};
