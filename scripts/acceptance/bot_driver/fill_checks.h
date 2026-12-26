#pragma once

#include "game/ai/match_bot_driver.h"
#include "game/ai/match_bot_ballistics.h"
#include "scripts/acceptance/support/probe.h"

namespace bot_fill_acceptance
{
    class FillWorld final : public BotWorld
    {
    public:
        explicit FillWorld(const GameTuning& tuning) : tuning_(tuning) {}
        bool present = true;
        bool target_hidden = false;
        PlayerTeam leader = PlayerTeam::none;
        PlayerTeam last = PlayerTeam::none;
        PlayerTeam second_target = PlayerTeam::b;
        labrador::Vector2F trigger{ -120.0f, 0.0f };

        std::vector<labrador::Vector2F> more_triggers;

        int participant_count() const override { return 1; }
        BotBody body(int) const override
        {
            BotBody bot;
            bot.team = PlayerTeam::a;
            bot.alive = bot.grounded = bot.tool_ready = true;
            bot.health = 100.0f;
            bot.ammo = tuning_.starting_ammo();
            return bot;
        }
        std::optional<BotFillObservation> visible_fill(PlayerTeam,
            const std::function<bool(labrador::Vector2F)>& sees) const override
        {
            if (!present || !sees(trigger)) { return std::nullopt; }
            BotFillObservation observation{};
            observation.trigger_tiles = { { { 90.0f, 0.0f }, PlayerTeam::a },
                { trigger, PlayerTeam::none } };
            for (const auto point : more_triggers)
            {
                if (sees(point)) { observation.trigger_tiles.push_back({ point, PlayerTeam::b }); }
            }
            observation.target_tiles.push_back({ { 0.0f, -10.0f }, PlayerTeam::a });
            if (sees({ 0.0f, -20.0f }))
            { observation.target_tiles.push_back({ { 0.0f, -20.0f }, second_target }); }
            observation.leader = leader;
            observation.last_team = last;
            return observation;
        }
        bool line_of_sight(labrador::Vector2F, labrador::Vector2F point) const override
        { return !target_hidden || point.y != -20.0f; }
        bool traversal_line_of_sight(labrador::Vector2F, labrador::Vector2F, PlayerTeam) const override
        { return true; }
        std::vector<PlayerTeam> gate_permissions() const override { return {}; }
        std::vector<PaintSurfaceSample> paint_surfaces() const override { return {}; }
        std::vector<labrador::RectangleF> obstacles(PlayerTeam) const override { return {}; }
        std::vector<MatchBotSupport> supports(PlayerTeam) const override { return {}; }
        std::vector<MatchBotRamp> ramps() const override { return {}; }
        std::optional<PlayerTeam> top_paint_team(labrador::Vector2F, PlayerTeam) const override { return {}; }
        std::vector<BotPlantedSub> planted_subs() const override { return {}; }

    private:
        const GameTuning& tuning_;
    };

    inline void check_driver(const GameTuning& tuning)
    {
        using acceptance::require;
        FillWorld world(tuning);
        const auto react = [&]()
        {
            MatchBotDriver driver(&tuning, { BotDifficulty::hard }, 17);
            std::vector<PlayerInputData> seats(1);
            for (int i = 0; i < tuning.bot(BotDifficulty::hard).reaction_steps; ++i)
            { driver.drive(seats, world); }
            return seats.front();
        };
        world.present = false;
        const auto ordinary = react();
        world.present = true;
        const auto capture = react();
        require(capture.primary_shoot && capture.shoot_direction.x < -0.9f &&
            capture.shoot_direction != ordinary.shoot_direction &&
            capture.x_movement == ordinary.x_movement && capture.jump_pressed == ordinary.jump_pressed,
            "A visible partially enemy top did not redirect just the shot to its non-team trigger");
        world.target_hidden = true;
        require(react().shoot_direction == ordinary.shoot_direction, "A bot valued unseen enemy fill tiles");
        world.target_hidden = false;
        world.second_target = PlayerTeam::a;
        require(react().shoot_direction == ordinary.shoot_direction, "A bot sought a wholly friendly fill");
        world.second_target = PlayerTeam::none;
        world.last = PlayerTeam::a;
        require(react().shoot_direction == ordinary.shoot_direction, "A bot tried to repeat its own fill");
        world.last = PlayerTeam::b;
        world.leader = PlayerTeam::a;
        require(react().shoot_direction == ordinary.shoot_direction, "A bot targeted a trigger it already leads");
        world.leader = PlayerTeam::none;
        // A sprayer at (1913.9, 718) beside the Yard baffle: its nearest
        // left tile lies inside the muzzle, while the far end is hittable.
        world.trigger = { 26.0f, 4.0f };
        require(react().shoot_direction == ordinary.shoot_direction, "A bot shot a trigger inside its muzzle");
        world.more_triggers.emplace_back(26.0f, 80.0f);
        const auto fallback = react();
        require(fallback.primary_shoot && fallback.shoot_direction.y > 0.8f &&
            fallback.shoot_direction != ordinary.shoot_direction && fallback.x_movement == ordinary.x_movement,
            "An unreachable nearest fill tile hid a reachable tile farther along the same face");
        // More eligible tiles than the flight budget, all inside the muzzle
        // except the far end. The sampled ranks must retain that end.
        const WeaponTuning& tool = tuning.weapon(WeaponType::sprayer);
        const ProjectileTuning& projectile = tuning.projectile(tool.details.proj_type);
        require(match_bot_ballistics::paint_angle(tool, projectile, {}, world.more_triggers.front()).has_value(),
            "The sprayer fixture needs a reachable far tile");
        for (const float y : { 8.0f, 16.0f, 20.0f, 32.0f })
        {
            const labrador::Vector2F point(26.0f, y);
            require(!match_bot_ballistics::paint_angle(tool, projectile, {}, point),
                "The sprayer fixture needs unreachable intermediate tiles");
            world.more_triggers.push_back(point);
        }
        require(react().shoot_direction == fallback.shoot_direction,
            "The bounded fill shot search discarded the reachable far end of a long strip");
        world.more_triggers.clear();
        world.trigger.x = -10000.0f;
        require(react().shoot_direction == ordinary.shoot_direction, "A bot aimed at a distant trigger");

        // CR26-060: fill_beacon (Easy ignores, Hard seeks side standoff outside
        // solid trigger centre), needs_trigger_tap, final_stretch refill resume,
        // wounded_disengaging / enemy_critical, and update_top_up.
        {
            MatchBotObservation view;
            view.alive = view.grounded = true;
            view.size = tuning.player().size;
            view.ammo = 1.0f;
            view.health = 1.0f;
            view.engage_distance = 600.0f;
            view.fill_beacon = labrador::Vector2F(600.0f, 0.0f);
            view.obstacles.emplace_back(-1000.0f, view.size.y * 0.5f, 2000.0f, 100.0f);
            view.supports.push_back({ view.obstacles.back(), false, true });
            MatchBotObservation plain_view = view;
            plain_view.fill_beacon.reset();
            MatchBot easy(&tuning, BotDifficulty::easy, 91);
            MatchBot easy_plain(&tuning, BotDifficulty::easy, 91);
            MatchBot hard(&tuning, BotDifficulty::hard, 91);
            PlayerInputData easy_in, easy_plain_in, hard_in;
            for (int i = 0; i < tuning.bot(BotDifficulty::hard).reaction_steps; ++i)
            {
                easy_in = easy.think(view);
                easy_plain_in = easy_plain.think(plain_view);
                hard_in = hard.think(view);
            }
            require(hard_in.x_movement > 0.0f,
                "Hard bot ignored active fill_beacon side standoff");
            require(easy_in.x_movement == easy_plain_in.x_movement,
                "Easy bot should ignore active fill_beacon");

            // needs_trigger_tap: when our team leads but needs a post-unlock tap,
            // the driver still offers trigger tiles.
            struct TapWorld final : public BotWorld
            {
                explicit TapWorld(const GameTuning& t) : tuning_(t) {}
                int participant_count() const override { return 1; }
                BotBody body(int) const override
                {
                    BotBody b; b.team = PlayerTeam::a; b.alive = b.grounded = b.tool_ready = true;
                    b.health = 100.0f; b.ammo = tuning_.starting_ammo(); return b;
                }
                std::optional<BotFillObservation> visible_fill(PlayerTeam,
                    const std::function<bool(labrador::Vector2F)>&) const override
                {
                    BotFillObservation obs{};
                    obs.trigger_tiles = { { { -140.0f, 0.0f }, PlayerTeam::a } };
                    obs.target_tiles = { { { 0.0f, -20.0f }, PlayerTeam::b } };
                    obs.leader = PlayerTeam::a;
                    obs.last_team = PlayerTeam::b;
                    obs.needs_trigger_tap = true;
                    obs.has_unowned_targets = true;
                    return obs;
                }
                std::optional<labrador::Vector2F> active_fill_beacon(PlayerTeam) const override
                { return labrador::Vector2F(-140.0f, 0.0f); }
                bool line_of_sight(labrador::Vector2F, labrador::Vector2F) const override { return true; }
                bool traversal_line_of_sight(labrador::Vector2F, labrador::Vector2F, PlayerTeam) const override { return true; }
                std::vector<PlayerTeam> gate_permissions() const override { return {}; }
                std::vector<PaintSurfaceSample> paint_surfaces() const override { return {}; }
                std::vector<labrador::RectangleF> obstacles(PlayerTeam) const override { return {}; }
                std::vector<MatchBotSupport> supports(PlayerTeam) const override { return {}; }
                std::vector<MatchBotRamp> ramps() const override { return {}; }
                std::optional<PlayerTeam> top_paint_team(labrador::Vector2F, PlayerTeam) const override { return {}; }
                std::vector<BotPlantedSub> planted_subs() const override { return {}; }
                const GameTuning& tuning_;
            } tap_world(tuning);
            MatchBotDriver tap_driver(&tuning, { BotDifficulty::hard }, 19);
            std::vector<PlayerInputData> tap_seats(1);
            for (int i = 0; i < tuning.bot(BotDifficulty::hard).reaction_steps; ++i)
            { tap_driver.drive(tap_seats, tap_world); }
            require(tap_seats[0].primary_shoot && tap_seats[0].shoot_direction.x < -0.9f,
                "Bot ignored needs_trigger_tap on an active fill beacon");

            // final_stretch: Hard bot resumes from refill at <= 0.32 ammo when <= 30s remain.
            MatchBot stretch_early(&tuning, BotDifficulty::hard, 29);
            MatchBot stretch_late(&tuning, BotDifficulty::hard, 29);
            MatchBotObservation low;
            low.alive = low.grounded = true;
            low.size = tuning.player().size;
            low.engage_distance = 600.0f;
            low.ammo = 0.0f;
            low.shot_empty = true;
            low.match_time_remaining = 60.0f;
            stretch_early.think(low);
            low.match_time_remaining = 20.0f;
            stretch_late.think(low);
            low.shot_empty = false;
            low.ammo = 0.35f;
            low.match_time_remaining = 60.0f;
            stretch_early.think(low);
            low.match_time_remaining = 20.0f;
            stretch_late.think(low);
            require(stretch_early.refilling() && !stretch_late.refilling(),
                "final_stretch (<=30s) did not lower Hard bot refill resume threshold");

            // wounded_disengaging vs enemy_critical.
            MatchBot disengage_bot(&tuning, BotDifficulty::hard, 37);
            MatchBot finish_bot(&tuning, BotDifficulty::hard, 37);
            MatchBotObservation duel;
            duel.alive = duel.grounded = true;
            duel.size = tuning.player().size;
            duel.ammo = 1.0f;
            duel.engage_distance = 600.0f;
            duel.health = 0.25f;
            duel.enemies.push_back({ { 400.0f, 0.0f }, {}, 600.0f, 0.80f });
            PlayerInputData disengage_in;
            for (int i = 0; i < tuning.bot(BotDifficulty::hard).reaction_steps; ++i)
            { disengage_in = disengage_bot.think(duel); }
            require(disengage_in.x_movement < 0.0f,
                "Wounded Hard bot failed to disengage from healthy opponent");
            duel.enemies[0].health = 0.20f;
            PlayerInputData finish_in;
            for (int i = 0; i < tuning.bot(BotDifficulty::hard).reaction_steps; ++i)
            { finish_in = finish_bot.think(duel); }
            require(finish_in.x_movement >= 0.0f || finish_in.primary_shoot,
                "Wounded Hard bot failed to contest critical enemy");

            // update_top_up: Hard bot holds fire on own paint at mid ammo with no threats.
            MatchBot topup_bot(&tuning, BotDifficulty::hard, 43);
            MatchBotObservation own;
            own.alive = own.grounded = own.underfoot = true;
            own.footing = MatchBotFooting::own;
            own.size = tuning.player().size;
            own.engage_distance = 600.0f;
            own.ammo = 0.50f;
            PlayerInputData topup_in;
            for (int i = 0; i < tuning.bot(BotDifficulty::hard).reaction_steps; ++i)
            { topup_in = topup_bot.think(own); }
            require(!topup_in.primary_shoot,
                "Hard bot did not hold fire to top up on own paint");
        }
    }
}
