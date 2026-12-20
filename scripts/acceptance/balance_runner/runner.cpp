#include "game/pch.h"
#include "scripts/acceptance/balance_runner/runner.h"
#if COLOURWARS_DEV_TOOLS
#include "game/ai/match_bot_driver.h"
#include "game/ai/match_bot_ballistics.h"
#include "game/debug/tune/tune_document.h"
#include <fstream>
#include <iterator>
#include "game/debug/replay/bot_driver.h"
#include "game/debug/replay/match_fingerprint.h"
#include "game/input/input_slots.h"
#include "game/match/paint_owners.h"
#include "game/objects/level/level_builder.h"
#include "game/objects/level/level_loaded_info.h"
#include "game/objects/weapons/weapon_feedback.h"
#include "game/config/presentation/presentation.h"
#include "engine/assets/json.h"
#include "engine/assets/sprite_sheet_loader.h"
#include "engine/audio/sound_bank.h"
#include "engine/render/sprite_font_file.h"
#include "engine/core/file_path.h"
#include "scripts/acceptance/support/content_world.h"
#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <set>
#include <stdexcept>
#include <utility>

namespace balance_runner
{
    namespace
    {
        using namespace labrador;

        // CPU content and services only. There is no Application, window,
        // render device, audio device, input reader or player profile.
        class CpuWorld final
        {
        public:
            explicit CpuWorld(const std::filesystem::path& content, const std::filesystem::path& patch) :
                tuning_(parse_json(patched_tuning_text(content, patch), "balance tuning (memory)")),
                presentation_(path_to_utf8(content / "presentation.json").c_str())
            {
                // The accepted bank is not read: this tool has no audio backend/device
                // and never evaluates the mix, so every bank is a silent stand-in.
                acceptance::load_cpu_assets(content, this->render_, this->audio_);
                for (const acceptance::ManifestEntry& stage : acceptance::manifest_level_paths(content))
                {
                    auto level = std::make_unique<LevelLoadedInfo>(path_to_utf8(stage.path).c_str());
                    level->validate();
                    this->levels_.add(stage.name, std::move(level));
                    this->stages_.insert(stage.name);
                }
                this->tuning_.validate_resources(this->render_, this->audio_);
                this->presentation_.validate_resources(this->render_, this->audio_);
                this->builder_ = std::make_unique<LevelBuilder>(&this->viewports_, &this->render_, &this->audio_,
                    &this->preferences_, &this->levels_, &this->tuning_, &this->presentation_,
                    &this->resolution_, nullptr, &this->partitioner_);
            }

            bool has_stage(const std::string& stage) const { return this->stages_.contains(stage); }
            labrador::RectangleF arena(const std::string& stage) const
            { return this->levels_.get(stage)->out_of_bounds_rectangle(); }
            const GameTuning& tuning() const { return this->tuning_; }
            // The whole-pixel pane the renderer and PlayerCamera use for `view`.
            labrador::Viewport pane(int view) const
            { return labrador::Viewport(this->viewports_.player_viewport(view).pixel_rect()); }
            std::unique_ptr<Level> build(const Options& options, const std::string& stage, std::uint32_t seed)
            {
                MatchSetup settings;
                settings.set_player_count(options.players);
                settings.set_stage(stage);
                settings.set_duration(options.duration);
                switch (options.players)
                {
                case 1: settings.set_screen_layout(ScreenLayout::one_player); break;
                case 2: settings.set_screen_layout(ScreenLayout::two_player); break;
                case 3: settings.set_screen_layout(ScreenLayout::three_player); break;
                case 4: settings.set_screen_layout(ScreenLayout::four_player); break;
                default: throw std::invalid_argument("Players must be in 1..4");
                }
                for (int view = 0; view < options.players; ++view)
                {
                    settings.set_player_team(view, view % 2 == 0 ? PlayerTeam::a : PlayerTeam::b);
                    settings.set_player_weapon(view, options.tools.at(static_cast<std::size_t>(view)));
                    if (!options.subs.empty()) { settings.set_player_sub(view, options.subs.at(static_cast<std::size_t>(view))); }
                }
                // Keep each seat unclaimed (-1): BotDriver addresses views,
                // while PlayerBuilder allocates distinct device-less paint owners.
                this->viewports_.set_layout(settings.screen_layout());
                return this->builder_->build_level(settings, TeamColourPair::blue_orange, OpeningMode::off,
                    MatchRandom(seed));
            }

        private:
            GameTuning tuning_;
            Presentation presentation_;
            RenderResources render_;
            AudioResources audio_;
            PlaySettings preferences_;
            Registry<LevelLoadedInfo> levels_{ "Level" };
            std::set<std::string> stages_;
            ResolutionManager resolution_;
            ViewportManager viewports_{ &this->resolution_ };
            Partitioner partitioner_;
            std::unique_ptr<LevelBuilder> builder_;
        };

        // The shipping driver as one of MetricsSeats' interchangeable filters:
        // it reads the world only through Level::bot_world.
        class MatchSeats final : public SeatInputFilter
        {
        public:
            explicit MatchSeats(std::unique_ptr<MatchBotDriver> driver) : driver_(std::move(driver)) {}
            void filter_seats(std::vector<PlayerInputData>& seats, const Level& level) override
            { this->driver_->drive(seats, level.bot_world()); }
            const MatchBotDriver* driver() const { return this->driver_.get(); }

        private:
            std::unique_ptr<MatchBotDriver> driver_;
        };

        // This is the existing active-logic input seam, not a per-frame or
        // countdown clock. The bot's just-produced fire intent is sampled with
        // the actual full-shot affordability state before the world advances.
        class MetricsSeats final : public SeatInputFilter
        {
        public:
            MetricsSeats(const GameTuning& tuning, std::uint32_t seed, const Options& options) : tuning_(&tuning)
            {
                if (options.bot == "match")
                {
                    // Every seat is the shipping driver's bot, P1 included,
                    // which a roster cannot express: P1 stays its human host.
                    std::vector<std::optional<BotDifficulty>> seats(options.difficulties.begin(),
                        options.difficulties.end());
                    auto driver = std::make_unique<MatchSeats>(
                        std::make_unique<MatchBotDriver>(&tuning, seats, seed));
                    this->match_ = driver->driver();
                    this->bots_ = std::move(driver);
                }
                else
                {
                    auto driver = std::make_unique<BotDriver>(&tuning, seed);
                    for (int view = 0; view < options.players; ++view) { driver->assign(view, options.bot); }
                    this->bots_ = std::move(driver);
                }
            }
            void filter_seats(std::vector<PlayerInputData>& seats, const Level& level) override
            {
                this->bots_->filter_seats(seats, level);
                ++this->active_ticks_;
                for (int view = 0; view < level.player_count(); ++view)
                {
                    const Player& player = level.player(view);
                    SeatResult& result = this->seats_.at(static_cast<std::size_t>(view));
                    if (player.state() != PlayerState::alive || player.health() <= 0.0f) { continue; }
                    ++result.alive_ticks;
                    const PlayerInputData& input = seats.at(static_cast<std::size_t>(view));
                    // Sample ready intent before contacts: a lethal contact later in this
                    // step can prevent emission. This is not a paid-shot counter.
                    if (input.primary_shoot && player.primary_weapon().ready_to_shoot()) { ++result.ready_fire_intents; }
                    const SubWeapon* sub = player.sub_weapon();
                    this->sub_before_.at(static_cast<std::size_t>(view)) = sub ? sub->cooldown_remaining() : 0.0f;
                    if (this->match_ != nullptr)
                    {
                        if (this->match_->bot(view)->refilling()) { ++result.refilling_ticks; }
                        const BotWorld& world = level.bot_world();
                        const BotBody body = world.body(view);
                        const WeaponTuning& tool = this->tuning_->weapon(body.weapon);
                        const ProjectileTuning& projectile = this->tuning_->projectile(tool.details.proj_type);
                        const float reach = match_bot_ballistics::horizontal_reach(tool, projectile) + body.muzzle_reach +
                            projectile.details.col_rect_size.x * 0.5f + this->tuning_->player().size.x * 0.5f;
                        const float radius = std::min(reach, this->tuning_->bots().sight_distance);
                        // The shipping bot's sight, which an enemy paint wall blocks (REV#21).
                        const std::vector<BotPlantedSub> planted = world.planted_subs();
                        for (int other = 0; other < world.participant_count(); ++other)
                        {
                            const BotBody enemy = world.body(other);
                            if (other != view && enemy.alive && enemy.health > 0.0f && enemy.team != body.team &&
                                Vector2F::distance_squared(body.center, enemy.center) <= radius * radius &&
                                MatchBotDriver::clear_sight(world, planted, body.team, body.center, enemy.center))
                            { ++result.engaged_ticks; break; }
                        }
                    }
                    if (player.primary_weapon().readiness() == WeaponReadiness::empty)
                    {
                        ++result.ammo_starved_ticks;
                        if (seats.at(static_cast<std::size_t>(view)).primary_shoot) { ++result.fire_starved_ticks; }
                    }
                }
            }
            void observe_after(const Level& level, const std::array<PlayerState, 4>& before)
            {
                for (int view = 0; view < level.player_count(); ++view)
                {
                    const SubWeapon* sub = level.player(view).sub_weapon();
                    if (before.at(static_cast<std::size_t>(view)) == PlayerState::alive && sub != nullptr &&
                        sub->cooldown_remaining() > this->sub_before_.at(static_cast<std::size_t>(view)))
                    { ++this->seats_.at(static_cast<std::size_t>(view)).observed_sub_cooldown_resets; }
                    if (before.at(static_cast<std::size_t>(view)) == PlayerState::alive &&
                        level.player(view).state() == PlayerState::dead)
                    { ++this->seats_.at(static_cast<std::size_t>(view)).observed_death_edges; }
                }
            }
            std::uint64_t active_ticks() const { return this->active_ticks_; }
            const std::array<SeatResult, 4>& seats() const { return this->seats_; }
            // The shipping driver, or null under a Debug behaviour.
            const MatchBotDriver* match() const { return this->match_; }

        private:
            const GameTuning* tuning_;
            std::array<float, 4> sub_before_{};
            std::unique_ptr<SeatInputFilter> bots_;
            const MatchBotDriver* match_ = nullptr;
            std::uint64_t active_ticks_ = 0;
            std::array<SeatResult, 4> seats_{};
        };

        std::uint64_t lethal_total(const PlayerLethalProjectiles& lethal)
        {
            std::uint64_t total = lethal.uncredited;
            for (std::uint64_t count : lethal.enemy_by_owner) { total += count; }
            return total;
        }

        // REV#37: classify one tick's hurt victims by where they stood in the
        // shooter's own pane. 1v1 only, so the one opponent is the shooter.
        // A drop to zero with no new projectile lethal is kill(), not a hit.
        void tally_hit_views(const CpuWorld& world, const Level& level, std::array<SeatResult, 4>& seats,
            const std::array<PlayerState, 4>& before, const std::array<float, 4>& health_before,
            const std::array<std::uint64_t, 4>& lethal_before)
        {
            if (level.player_count() != 2) { return; }
            for (int victim = 0; victim < 2; ++victim)
            {
                const auto index = static_cast<std::size_t>(victim);
                const Player& hurt = level.player(victim);
                if (before.at(index) != PlayerState::alive || !(health_before.at(index) > 0.0f) ||
                    !(hurt.health() < health_before.at(index))) { continue; }
                if (hurt.health() <= 0.0f && lethal_total(hurt.lethal_projectiles()) == lethal_before.at(index)) { continue; }
                const int shooter = 1 - victim;
                const Player& own = level.player(shooter);
                if (own.team() == hurt.team()) { continue; }
                SeatResult& seat = seats.at(static_cast<std::size_t>(shooter));
                ++seat.dealt_hit_ticks;
                if (own.state() != PlayerState::alive || own.health() <= 0.0f) { ++seat.dealt_hits_shooter_down; }
                const int view = level.view_for_participant(shooter);
                if (view < 0) { throw std::runtime_error("A 1v1 seat has no pane for the hit-view tally"); }
                const RectangleF visible = own.camera().visible_rectangle(world.pane(view));
                const RectangleF body = hurt.rectangle();
                const float overlap_x = std::min(body.right(), visible.right()) - std::max(body.left(), visible.left());
                const float overlap_y = std::min(body.bottom(), visible.bottom()) - std::max(body.top(), visible.top());
                if (overlap_x <= 0.0f || overlap_y <= 0.0f) { ++seat.dealt_hits_outside_pane; }
                else if (overlap_x * overlap_y < 0.5f * body.width * body.height) { ++seat.dealt_hits_partial_pane; }
            }
        }

        // Builds every shot of a sweep with its shape, and puts the shipped
        // shape back however the sweep ends.
        class RoundShotsScope final
        {
        public:
            explicit RoundShotsScope(RoundShotShape shape) { set_round_shot_shape(shape); }
            ~RoundShotsScope() { set_round_shot_shape(RoundShotShape::rectangle); }
            RoundShotsScope(const RoundShotsScope&) = delete;
            RoundShotsScope& operator=(const RoundShotsScope&) = delete;
        };

        Result run_match(CpuWorld& world, const Options& options, const std::string& stage, std::uint32_t seed)
        {
            std::unique_ptr<Level> level = world.build(options, stage, seed);
            MetricsSeats samples(world.tuning(), seed, options);
            const float dt = fixed_dt();
            const double bound = std::ceil((static_cast<double>(options.duration) +
                world.tuning().match().countdown) / dt) + 600.0;
            if (!std::isfinite(bound) || bound > 50000.0)
            { throw std::runtime_error("Configured countdown/duration exceeds the runner's 50000-step per-match budget"); }
            const std::uint64_t max_steps = static_cast<std::uint64_t>(bound);
            const std::vector<PlayerInputData> neutral(static_cast<std::size_t>(input_slots::count));
            std::uint64_t updates = 0;
            bool time_up = false, activity_observed = false;
            std::array<SeatResult, 4> hit_views{};
            for (; updates < max_steps; ++updates)
            {
                std::array<PlayerState, 4> before{};
                std::array<labrador::Vector2F, 4> before_centers{};
                std::array<float, 4> before_ammo{};
                std::array<float, 4> before_health{};
                std::array<std::uint64_t, 4> before_lethal{};
                for (int view = 0; view < level->player_count(); ++view)
                {
                    const auto index = static_cast<std::size_t>(view);
                    before.at(index) = level->player(view).state();
                    before_health.at(index) = level->player(view).health();
                    before_lethal.at(index) = lethal_total(level->player(view).lethal_projectiles());
                    before_centers.at(index) = level->player(view).center();
                    before_ammo.at(index) = level->player(view).weapon_ammo();
                }
                const std::uint64_t active_before = samples.active_ticks();
                level->update(neutral, dt, &samples);
                if (samples.active_ticks() != active_before)
                {
                    samples.observe_after(*level, before);
                    tally_hit_views(world, *level, hit_views, before, before_health, before_lethal);
                    for (int view = 0; view < level->player_count(); ++view)
                    {
                        const auto index = static_cast<std::size_t>(view);
                        activity_observed = activity_observed || level->player(view).center() != before_centers.at(index) ||
                            level->player(view).weapon_ammo() != before_ammo.at(index);
                    }
                }
                if (level->state() == LevelState::zoom_out)
                {
                    time_up = true;
                    ++updates;
                    break;
                }
            }
            if (!time_up || samples.active_ticks() == 0)
            { throw std::runtime_error("Match did not reach its real time-up transition within the bounded step budget"); }
            const LevelEndInfo end = level->level_end_info();
            Result result;
            result.stage = stage; result.seed = seed; result.players = options.players;
            result.bot = policy_label(options); result.duration = options.duration;
            result.active_ticks = samples.active_ticks();
            result.team_a_area = end.team_a_area; result.team_b_area = end.team_b_area;
            result.paintable_area = end.total_area;
            result.final_fingerprint = MatchFingerprint::of(*level, static_cast<int>(updates)).hash;
            result.round_shots = options.round_shots;
            result.flight_retirements = level->flight_retirements();
            result.launch_retirements = level->launch_retirements();
            result.seats = samples.seats();
            for (std::size_t seat = 0; seat < result.seats.size(); ++seat)
            {
                SeatResult& into = result.seats.at(seat);
                const SeatResult& from = hit_views.at(seat);
                into.dealt_hit_ticks = from.dealt_hit_ticks;
                into.dealt_hits_outside_pane = from.dealt_hits_outside_pane;
                into.dealt_hits_partial_pane = from.dealt_hits_partial_pane;
                into.dealt_hits_shooter_down = from.dealt_hits_shooter_down;
                if (from.dealt_hits_outside_pane + from.dealt_hits_partial_pane > from.dealt_hit_ticks ||
                    from.dealt_hits_shooter_down > from.dealt_hit_ticks)
                { throw std::runtime_error("Hit-view tally classified more hits than it counted"); }
            }
            if (level->player_count() == 2 && level->view_for_participant(0) >= 0)
            {
                result.pane_height_pixels = world.pane(level->view_for_participant(0)).height;
                result.pane_body_pixels = level->player(0).rectangle().height * level->player(0).camera().scale;
            }
            for (int view = 0; view < options.players; ++view)
            { result.seats[static_cast<std::size_t>(view)].sub = level->player(view).sub_weapon()->type(); }
            result.activity_observed = activity_observed;
            for (int view = 0; view < level->player_count(); ++view)
            {
                const Player& player = level->player(view);
                SeatResult& seat = result.seats.at(static_cast<std::size_t>(view));
                seat.team = player.team(); seat.tool = player.primary_weapon().type();
                seat.paint_owner = paint_owners::index(player.player_num(), view);
                if (seat.paint_owner < 0 || static_cast<std::size_t>(seat.paint_owner) >= end.player_areas.size())
                { throw std::runtime_error("Actual player has no valid paint owner"); }
                seat.paint_area = end.player_areas.at(static_cast<std::size_t>(seat.paint_owner));
                seat.final_health = player.health(); seat.final_ammo = player.weapon_ammo();
                if (samples.match() != nullptr)
                {
                    const MatchBot* bot = samples.match()->bot(view);
                    if (bot == nullptr) { throw std::runtime_error("A match-policy seat has no shipping bot"); }
                    seat.difficulty = bot->difficulty();
                }
            }
            std::vector<PlayerLethalProjectiles> victims;
            victims.reserve(static_cast<std::size_t>(level->player_count()));
            for (int view = 0; view < level->player_count(); ++view)
            { victims.push_back(level->player(view).lethal_projectiles()); }
            attribute_eliminations(result, victims);
            std::vector<balance_regions::RosterSeat> roster;
            for (int view = 0; view < result.players; ++view)
            {
                const SeatResult& seat = result.seats.at(static_cast<std::size_t>(view));
                roster.push_back({ seat.team, seat.paint_owner, tool_name(seat.tool) });
            }
            PaintTotal expected;
            expected.total = end.total_area; expected.team_a = end.team_a_area; expected.team_b = end.team_b_area;
            expected.player_areas = end.player_areas;
            result.paint_report.emplace(level->paint_surfaces(), std::move(roster),
                balance_regions::stage_partition(stage, world.arena(stage)));
            result.paint_report->verify_runtime(expected);
            if (MatchFingerprint::of(*level, static_cast<int>(updates)).hash != result.final_fingerprint)
            { throw std::runtime_error("Read-only final paint snapshot changed the existing match fingerprint"); }
            return result;
        }
    }

    std::string patched_tuning_text(const std::filesystem::path& content, const std::filesystem::path& patch)
    {
        const auto read = [](const std::filesystem::path& path)
        {
            std::ifstream input(path, std::ios::binary);
            if (!input) { throw std::invalid_argument("Cannot read balance tuning input: " + labrador::path_to_utf8(path)); }
            std::string text{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
            if (input.bad()) { throw std::runtime_error("Cannot finish reading balance tuning input"); }
            return text;
        };
        TuneDocument baseline("tuning", read(content / "tuning.json"));
        if (patch.empty()) { return baseline.current().text(); }
        const std::string patch_text = read(patch);
        const labrador::JsonDocument values = labrador::parse_json(patch_text, "balance patch");
        const JsonSpanDocument spans(patch_text, "balance patch");
        const std::vector<std::string> keys = values.root().keys();
        if (keys.size() != spans.leaves().size())
        { throw std::invalid_argument("Balance patch must be a flat object of existing dotted numeric/boolean paths"); }
        std::set<std::string> seen;
        for (const std::string& key : keys)
        {
            if (!seen.insert(key).second || !(key.starts_with("weapons.") || key.starts_with("projectiles.") ||
                key.starts_with("subs.") || key.starts_with("bots.")))
            { throw std::invalid_argument("Balance patch key is repeated or outside the allowed sections: " + key); }
            const JsonLeaf* replacement = spans.find(key);
            const JsonLeaf* original = baseline.find(key);
            if (replacement == nullptr || original == nullptr || original->kind != replacement->kind ||
                replacement->kind == JsonLeaf::Kind::string)
            { throw std::invalid_argument("Balance patch requires an existing same-type numeric/boolean leaf: " + key); }
            baseline.commit(baseline.edited(*original, spans.token(*replacement)), key);
        }
        return baseline.current().text();
    }

    std::string hit_view_lines(const Result& result)
    {
        std::string lines;
        if (result.players != 2) { return lines; }
        for (int seat = 0; seat < 2; ++seat)
        {
            const SeatResult& shooter = result.seats.at(static_cast<std::size_t>(seat));
            const SeatResult& victim = result.seats.at(static_cast<std::size_t>(1 - seat));
            lines += "hit-view stage=" + result.stage + " seed=" + std::to_string(result.seed) +
                " shooter=" + std::to_string(seat) + " tool=" + tool_name(shooter.tool) +
                " victim_tool=" + tool_name(victim.tool) +
                " hits=" + std::to_string(shooter.dealt_hit_ticks) +
                " outside=" + std::to_string(shooter.dealt_hits_outside_pane) +
                " partial=" + std::to_string(shooter.dealt_hits_partial_pane) +
                " shooter_down=" + std::to_string(shooter.dealt_hits_shooter_down) +
                " eliminations=" + std::to_string(shooter.credited_enemy_eliminations) +
                " pane_px=" + std::to_string(static_cast<long>(std::lround(result.pane_height_pixels))) +
                " body_px=" + std::to_string(static_cast<long>(std::lround(result.pane_body_pixels))) + "\n";
        }
        return lines;
    }

    std::string round_shots_name(RoundShotShape shape)
    {
        return shape == RoundShotShape::circle ? "circle" : "rectangle";
    }

    std::string shot_contacts_lines(const Result& result)
    {
        std::string lines;
        const auto line = [&](const char* phase, const char* kind, const ShotRetirementCounts& counts)
        {
            lines += "shot-contacts stage=" + result.stage + " seed=" + std::to_string(result.seed) +
                " shape=" + round_shots_name(result.round_shots) + " phase=" + phase + " kind=" + kind +
                " cover=" + std::to_string(counts.cover) + " player=" + std::to_string(counts.player) +
                " breakable=" + std::to_string(counts.breakable) + " expired=" + std::to_string(counts.expired) +
                " out=" + std::to_string(counts.out_of_bounds) + "\n";
        };
        line("flight", "ball", result.flight_retirements.ball);
        line("flight", "grenade", result.flight_retirements.grenade);
        line("launch", "ball", result.launch_retirements.ball);
        line("launch", "grenade", result.launch_retirements.grenade);
        return lines;
    }

    void attribute_eliminations(Result& result, const std::vector<PlayerLethalProjectiles>& victims)
    {
        if (result.players < 1 || result.players > 4 || victims.size() != static_cast<std::size_t>(result.players))
        { throw std::invalid_argument("Lethal snapshots must match the actual roster"); }
        std::array<int, paint_owners::count> owner_views;
        owner_views.fill(-1);
        for (int view = 0; view < result.players; ++view)
        {
            const SeatResult& seat = result.seats.at(static_cast<std::size_t>(view));
            if (seat.paint_owner < 0 || seat.paint_owner >= paint_owners::count ||
                (seat.team != PlayerTeam::a && seat.team != PlayerTeam::b))
            { throw std::invalid_argument("Lethal attribution requires valid roster owners and teams"); }
            int& known = owner_views.at(static_cast<std::size_t>(seat.paint_owner));
            if (known >= 0) { throw std::invalid_argument("Lethal attribution requires unique roster owners"); }
            known = view;
        }
        std::array<std::uint64_t, 4> credits{}, deaths{}, uncredited{};
        std::uint64_t total_credits = 0, total_uncredited = 0;
        for (int victim = 0; victim < result.players; ++victim)
        {
            const auto index = static_cast<std::size_t>(victim);
            uncredited[index] = victims[index].uncredited;
            for (std::size_t owner = 0; owner < victims[index].enemy_by_owner.size(); ++owner)
            {
                const std::uint64_t count = victims[index].enemy_by_owner[owner];
                const int attacker = owner_views[owner];
                // A raw source owner is not sufficient credit: it must identify
                // another actual participant on the opposing team.
                if (attacker >= 0 && attacker != victim &&
                    result.seats[static_cast<std::size_t>(attacker)].team != result.seats[index].team)
                {
                    credits[static_cast<std::size_t>(attacker)] += count;
                    deaths[index] += count;
                    total_credits += count;
                }
                else { uncredited[index] += count; }
            }
            total_uncredited += uncredited[index];
        }
        // Publish only after the complete roster has validated; repeated
        // snapshots recompute the same totals instead of accumulating twice.
        result.credited_enemy_eliminations = total_credits;
        result.uncredited_projectile_lethals = total_uncredited;
        for (std::size_t view = 0; view < result.seats.size(); ++view)
        {
            result.seats[view].credited_enemy_eliminations = credits[view];
            result.seats[view].credited_enemy_projectile_deaths = deaths[view];
            result.seats[view].uncredited_projectile_lethals = uncredited[view];
        }
    }

    std::vector<Result> run_sweep(const Options& options)
    {
        validate_options(options);
        CpuWorld world(options.content, options.tuning_patch);
        // Validate the complete request before the first match, including
        // manifest membership (never build an arbitrary level path).
        for (const std::string& stage : options.stages)
        {
            if (!world.has_stage(stage)) { throw std::invalid_argument("Stage is not in the content manifest: " + stage); }
        }
        const RoundShotsScope round_shots(options.round_shots);
        std::vector<Result> results;
        results.reserve(options.stages.size() * options.seeds.size());
        for (const std::string& stage : options.stages)
        {
            for (std::uint32_t seed : options.seeds)
            {
                try { results.push_back(run_match(world, options, stage, seed)); }
                catch (const std::exception& error)
                { throw std::runtime_error("Stage " + stage + ", seed " + std::to_string(seed) + ": " + error.what()); }
            }
        }
        return results;
    }
}
#endif
