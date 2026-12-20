#include "game/pch.h"
#include "scripts/acceptance/sub_weapons/fixtures.h"

namespace sub_weapons_acceptance
{
    void check_tuning(const World& world, const std::filesystem::path& content)
    {
        const GameTuning& tuning = world.assets.tuning;
        require(sub_name(SubType::grenade) == std::string("grenade") &&
            sub_from_name("grenade") == SubType::grenade && !sub_from_name("grenade_std"),
            "The grenade is spelt once, as 'grenade'");
        const SubTuning& grenade = tuning.sub(SubType::grenade);
        require(grenade.cost > 0.0f && grenade.cost <= tuning.starting_ammo() &&
            grenade.cooldown > 0.0f && grenade.burst_count >= 1 && grenade.burst_count <= 32 &&
            grenade.body.max_velocity == tuning.projectile(ProjectileType::ball).max_velocity &&
            grenade.burst.details.player_damage > 0.0f,
            "The shipped grenade has a payable cost, a cooldown, a burst and the shared speed cap");

        acceptance::JsonVariants variants(content / "tuning.json", L"sub-weapons");
        const auto loads = [&](auto edit)
        {
            const auto path = variants.write(edit);
            return !refused([&] { const GameTuning edited(path_to_utf8(path).c_str()); });
        };
        require(loads([](rapidjson::Document&) {}), "An unedited copy of the tuning did not load");
        // A cost past a full tank loads, as a shot's does: the sub reads as
        // empty rather than refusing a fixture that shrinks the tank.
        require(loads([&](rapidjson::Document& document)
            { document["subs"]["grenade"]["cost"].SetFloat(tuning.starting_ammo() * 1.5f); }),
            "A sub costing more than a full tank was refused");
        require(!loads([](rapidjson::Document& document)
            { document["subs"]["grenade"]["cost"].SetFloat(0.0f); }), "A free sub loaded");
        for (const int count : { 0, 33 })
        {
            require(!loads([count](rapidjson::Document& document)
                { document["subs"]["grenade"]["burst_count"].SetInt(count); }),
                "A burst outside 1 to 32 drops loaded");
        }
        require(!loads([](rapidjson::Document& document)
            {
                document["subs"]["grenade"].AddMember("fuse", 1.0f, document.GetAllocator());
            }), "A misspelt sub key loaded");
        require(!loads([](rapidjson::Document& document) { document.RemoveMember("subs"); }),
            "Tuning without its subs loaded");
        const SubTuning& sprinkler = tuning.sub(SubType::sprinkler);
        require(sub_from_name("sprinkler") == SubType::sprinkler && sprinkler.cost > 0.0f &&
            sprinkler.interval >= dt && sprinkler.lifetime >= sprinkler.interval && sprinkler.hits >= 1 &&
            grenade.interval == 0.0f && grenade.hits == 0,
            "The shipped sprinkler has a spray schedule and a hit count, and the grenade none");
        require(!loads([](rapidjson::Document& document)
            { document["subs"]["grenade"].AddMember("hits", 3, document.GetAllocator()); }),
            "A grenade took the sprinkler's keys");
        for (const char* key : { "interval", "lifetime", "hits" })
        {
            require(!loads([key](rapidjson::Document& document)
                { document["subs"]["sprinkler"].RemoveMember(key); }), "A sprinkler without its schedule loaded");
        }
        require(!loads([](rapidjson::Document& document)
            { document["subs"]["sprinkler"]["interval"].SetFloat(0.001f); }), "A spray faster than a step loaded");
        require(!loads([](rapidjson::Document& document)
            { document["subs"]["sprinkler"]["lifetime"].SetFloat(0.1f); }), "A sprinkler that never sprays loaded");
        require(!loads([](rapidjson::Document& document)
            { document["subs"]["sprinkler"]["hits"].SetInt(0); }), "A sprinkler nothing can break loaded");
        const SubTuning& wall = tuning.sub(SubType::wall);
        require(sub_from_name("wall") == SubType::wall && wall.reach > 0.0f && wall.hits >= 1 &&
            wall.lifetime >= wall.interval && wall.body.details.col_rect_size.y > wall.body.details.col_rect_size.x &&
            sprinkler.reach == 0.0f, "The shipped wall is upright, with a reach, a schedule and a hit count");
        require(!loads([](rapidjson::Document& document)
            { document["subs"]["sprinkler"].AddMember("reach", 100.0f, document.GetAllocator()); }),
            "A sprinkler took the wall's reach");
        require(!loads([](rapidjson::Document& document) { document["subs"]["wall"].RemoveMember("reach"); }),
            "A wall without its reach loaded");
        require(!loads([](rapidjson::Document& document) { document["subs"]["wall"].RemoveMember("hits"); }),
            "A wall without its hits loaded");
        std::cout << "PASS tuning: shipped grenade, sprinkler and wall, cost bounds, burst bounds, the planted subs' schedules, the wall's reach and unknown keys\n";
    }

    void check_tank(World& world)
    {
        const float full = world.assets.tuning.starting_ammo();
        const float cost = world.assets.tuning.sub(SubType::grenade).cost;
        auto tank = world.tank();
        int paid = 0;
        while (tank->can_pay(cost) && paid < 100)
        {
            require(tank->spend_paint(cost), "A tank that could pay refused");
            ++paid;
        }
        require(paid == static_cast<int>(std::floor(full / cost + 0.0001f)) &&
            !tank->spend_paint(cost) && close_to(tank->ammo(), full - static_cast<float>(paid) * cost),
            "The tank paid for more or fewer subs than it holds");

        // The refill waits out the ordinary delay after a sub, as after a shot.
        auto refill = world.tank();
        require(refill->spend_paint(cost), "A full tank refused a sub");
        const float after = refill->ammo();
        PlayerInputData idle;
        idle.connected = true;
        const int delay_steps = static_cast<int>(world.assets.tuning.ammo_regen_delay() / dt) - 1;
        for (int step = 0; step < delay_steps; ++step)
        {
            refill->update_and_get_projectiles(idle, Vector2F::zero, Vector2F::zero, true, dt);
        }
        require(refill->ammo() == after, "The tank refilled inside the delay after a sub");
        for (int step = 0; step < 120; ++step)
        {
            refill->update_and_get_projectiles(idle, Vector2F::zero, Vector2F::zero, true, dt);
        }
        require(refill->ammo() > after, "The tank never refilled after a sub");

        auto endless = world.tank();
        endless->set_endless_paint(true);
        for (int use = 0; use < 10; ++use)
        {
            require(endless->can_pay(cost) && endless->spend_paint(cost), "Endless paint refused a sub");
        }
        require(endless->ammo() == full, "Endless paint spent the tank on subs");
        std::cout << "PASS tank: whole cost only, the refill delay restarts, Endless paint spends nothing\n";
    }

    void check_throw(World& world)
    {
        const SubTuning& tuning = world.assets.tuning.sub(SubType::grenade);
        auto tank = world.tank();
        auto sub = world.grenade();
        const Vector2F origin(100.0f, 200.0f);
        const Vector2F up_right = Vector2F(1.0f, -1.0f).normalized();
        const Vector2F running(300.0f, -500.0f);

        require(sub->type() == SubType::grenade && sub->ready(*tank), "A new grenade was not ready");
        require(sub->update(true, *tank, origin, up_right, running, 0.0f).empty() &&
            tank->ammo() == world.assets.tuning.starting_ammo(), "A zero step threw");
        require(sub->update(false, *tank, origin, up_right, running, dt).empty(),
            "The grenade left without a press");

        auto thrown = sub->update(true, *tank, origin, up_right, running, dt);
        require(thrown.size() == 1, "A press threw other than one grenade");
        auto* grenade = dynamic_cast<ProjectileGrenade*>(thrown.front().get());
        require(grenade != nullptr && grenade->projectile_type() == ProjectileType::ball &&
            grenade->team() == PlayerTeam::a && grenade->player_num() == 0,
            "The throw was not this player's paint grenade");
        require(close_to(grenade->bounds().center().x, origin.x) && close_to(grenade->bounds().center().y, origin.y),
            "The grenade did not leave the thrower's centre");
        const Vector2F expected = up_right * tuning.throw_speed + Vector2F(running.x, 0.0f);
        const Vector2F measured = flown(*grenade);
        require(close_to(measured.x, expected.x, slack) && close_to(measured.y, expected.y, slack),
            "The grenade did not leave along the aim with the thrower's run");
        require(close_to(tank->ammo(), world.assets.tuning.starting_ammo() - tuning.cost),
            "The throw did not take its cost from the tank");
        require(close_to(sub->cooldown_remaining(), tuning.cooldown) && !sub->ready(*tank),
            "The throw did not start the cooldown");

        // Inside the cooldown a press throws nothing and costs nothing.
        const float before = tank->ammo();
        require(sub->update(true, *tank, origin, up_right, running, dt).empty() && tank->ammo() == before,
            "A press inside the cooldown threw");
        sub->reset();
        require(sub->cooldown_remaining() == 0.0f, "Reset kept the cooldown");

        // A press the tank cannot pay for throws nothing and leaves it alone.
        while (tank->can_pay(tuning.cost)) { tank->spend_paint(tuning.cost); }
        const float short_of = tank->ammo();
        require(sub->update(true, *tank, origin, up_right, running, dt).empty() &&
            tank->ammo() == short_of && sub->cooldown_remaining() == 0.0f,
            "A tank short of the cost threw or was charged");

        // The grenade bursts once, and only once it has retired.
        require(grenade->take_burst().empty() && !grenade->burst(), "The grenade burst in flight");
        grenade->set_for_deletion(true);
        const Vector2F centre = grenade->bounds().center();
        // Spoke 0 is straight up; the rest follow evenly round the circle.
        auto drops = grenade->take_burst();
        require(static_cast<int>(drops.size()) == tuning.burst_count && grenade->burst() &&
            grenade->take_burst().empty(), "The grenade did not burst into its drops exactly once");
        for (size_t index = 0; index < drops.size(); ++index)
        {
            const Projectile& drop = *drops[index];
            const float angle = -pi / 2.0f + 2.0f * pi * static_cast<float>(index) /
                static_cast<float>(drops.size());
            const Vector2F velocity = Vector2F::unit_vec_from_angle(angle) * tuning.burst_speed;
            require(dynamic_cast<const ProjectileBall*>(&drop) != nullptr &&
                drop.team() == PlayerTeam::a && drop.player_num() == 0 &&
                drop.player_damage() == tuning.burst.details.player_damage &&
                close_to(drop.bounds().center().x, centre.x) && close_to(drop.bounds().center().y, centre.y),
                "A drop did not leave the grenade's centre with the burst's damage");
            const Vector2F measured_drop = flown(*drops[index]);
            require(close_to(measured_drop.x, velocity.x, slack) && close_to(measured_drop.y, velocity.y, slack),
                "A drop did not fly out along its own spoke at the burst's speed");
        }
        require(grenade->player_damage() == tuning.body.details.player_damage,
            "The grenade's body does not carry its own damage");
        std::cout << "PASS throw: aim and run, cost, cooldown, short tank, one even burst\n";
    }

    void check_players(World& world)
    {
        const float full = world.assets.tuning.starting_ammo();
        const SubTuning& tuning = world.assets.tuning.sub(SubType::grenade);
        auto players = world.players(setup(MatchVariant::standard));
        for (const auto& player : players)
        {
            require(player->sub_weapon() != nullptr && player->sub_weapon()->type() == SubType::grenade,
                "A human or bot was built without the grenade");
        }
        Player& thrower = *players[0];
        Player& enemy = *players[1];

        thrower.set_player_input(throwing(Vector2F::direction_up));
        auto first = thrower.update_weapon_and_get_projectiles(dt, {});
        require(first.size() == 1 && dynamic_cast<ProjectileGrenade*>(first.front().get()) != nullptr &&
            flown(*first.front()).y < 0.0f && close_to(thrower.weapon_ammo(), full - tuning.cost),
            "A player's Sub press did not throw one grenade along the aim for its cost");
        require(thrower.update_weapon_and_get_projectiles(dt, {}).empty(),
            "A held press threw again inside the cooldown");

        // The roller, whose aim is a fixed downward tilt, throws forward and up.
        enemy.set_player_input(throwing(Vector2F::direction_down));
        auto lobbed = enemy.update_weapon_and_get_projectiles(dt, {});
        require(lobbed.size() == 1 && flown(*lobbed.front()).y < 0.0f,
            "The roller threw its grenade at the floor");

        // A drop's hit takes the burst's damage, not the bucket's.
        auto grenade = std::move(first.front());
        grenade->set_for_deletion(true);
        auto drops = grenade->take_burst();
        const float health = enemy.health();
        enemy.on_projectile_contact(*drops.front(), Vector2F::zero, 0.0f);
        require(close_to(health - enemy.health(), tuning.burst.details.player_damage),
            "A drop's hit did not take the burst's damage");

        // An eliminated player throws nothing; a respawn clears the cooldown.
        thrower.kill();
        thrower.set_player_input(throwing(Vector2F::direction_up));
        require(thrower.update_weapon_and_get_projectiles(dt, {}).empty(), "An eliminated player threw");
        thrower.force_respawn();
        require(thrower.update_weapon_and_get_projectiles(dt, {}).size() == 1,
            "A respawned player kept the cooldown or lost the tank");

        // Endless paint: the tank stays full and the cooldown paces the throws.
        auto endless = world.players(setup(MatchVariant::endless_paint));
        endless[0]->set_player_input(throwing(Vector2F::direction_up));
        const float seconds = 10.0f;
        int throws = 0;
        for (int step = 0; step < static_cast<int>(seconds / dt); ++step)
        {
            for (const auto& released : endless[0]->update_weapon_and_get_projectiles(dt, {}))
            {
                throws += dynamic_cast<const ProjectileGrenade*>(released.get()) != nullptr ? 1 : 0;
            }
            require(endless[0]->weapon_ammo() == full, "Endless paint spent the tank on a grenade");
        }
        const int paced = static_cast<int>(std::floor(seconds / tuning.cooldown)) + 1;
        require(throws >= paced - 1 && throws <= paced, "Endless paint did not pace grenades by the cooldown");
        std::cout << "PASS players: every seat carries one, aim, roller lob, burst damage, elimination, Endless paint\n";
    }

    void check_controls()
    {
        const auto pad_sub = [](const ActionBindings& bindings)
        { return bindings.game_pad[static_cast<size_t>(GameAction::sub)].buttons; };
        const auto mouse_sub = [](const ActionBindings& bindings)
        { return bindings.game_desktop[static_cast<size_t>(GameAction::sub)].mouse_buttons; };

        const ActionBindings& defaults = default_action_bindings();
        require(pad_sub(defaults) == std::vector<GamepadButton>{ GamepadButton::right_shoulder } &&
            mouse_sub(defaults) == std::vector<MouseButton>{ MouseButton::right } &&
            defaults.game_desktop[static_cast<size_t>(GameAction::sub)].keys.empty(),
            "The Sub action's defaults are not RB and the right mouse button");

        // Sub is a choice like the others (slice 5): one slot's profile moves
        // only that slot, a key works as well as a button, and no control
        // serves Sub and another action at once.
        InputBindings lb_sub;
        lb_sub.pads[1][PadAction::sub] = { PadControl::left_shoulder, PadControl::none };
        require(pad_sub(effective_action_bindings(lb_sub, 1)) == std::vector<GamepadButton>{ GamepadButton::left_shoulder } &&
            pad_sub(effective_action_bindings(lb_sub, 0)) == std::vector<GamepadButton>{ GamepadButton::right_shoulder },
            "A profile that chose LB for Sub did not move only its own Sub");
        InputBindings shared;
        shared.pads[2][PadAction::jump] = { PadControl::right_shoulder, PadControl::none };
        bool refused = false;
        try { shared.validate(); } catch (const std::invalid_argument&) { refused = true; }
        InputBindings alternate;
        alternate.pads[0][PadAction::sub] = { PadControl::right_shoulder, PadControl::left_shoulder };
        bool alternate_refused = false;
        try { alternate.validate(); } catch (const std::invalid_argument&) { alternate_refused = true; }
        require(refused && alternate_refused, "Sub shared RB with Jump, or took a second pad control");

        InputBindings key_sub;
        key_sub.keyboard_sub = { Key::q, MouseButton::none };
        const ActionBindings keyed = effective_action_bindings(key_sub);
        require(mouse_sub(keyed).empty() &&
            keyed.game_desktop[static_cast<size_t>(GameAction::sub)].keys == std::vector<Key>{ Key::q },
            "The keyboard Sub key did not replace the right mouse button");
        InputBindings right_shoot;
        right_shoot.keyboard_shoot = { Key::none, MouseButton::right };
        require(keyboard_control_conflict(right_shoot, KeyboardAction::shoot, right_shoot.keyboard_shoot) ==
            KeyboardAction::sub, "Shoot on the right mouse button did not conflict with Sub");
        std::cout << "PASS controls: RB and right mouse by default, rebindable per pad and on the keyboard, never shared\n";
    }

    void check_round(World& world)
    {
        const MatchSetup settings = setup(MatchVariant::standard, false);
        auto level = world.level(settings);
        level->start_without_countdown();
        std::vector<PlayerInputData> devices(input_slots::count);
        devices[0].connected = true;
        devices[1].connected = true;
        const int burst = world.assets.tuning.sub(SubType::grenade).burst_count;
        int most = 0;
        for (int step = 0; step < 90; ++step)
        {
            // One press, aimed down at the floor; never the tool.
            devices[0] = step == 0 ? throwing(Vector2F::direction_down) : PlayerInputData{};
            devices[0].connected = true;
            level->update(devices, dt);
            most = std::max(most, level->projectile_count());
        }
        require(most >= burst, "The thrown grenade never burst into its drops in the round");
        const LevelEndInfo result = level->level_end_info();
        require(result.team_a_area > 0.0f && result.team_b_area == 0.0f,
            "A grenade alone did not paint the stage for its team");
        std::cout << "PASS round: one thrown grenade bursts and paints without the tool\n";
    }


    void check_loadout(World& world)
    {
        using Step = LoadoutChoice::Step;
        LoadoutChoice row(WeaponType::roller, SubType::sprinkler);
        require(row.step() == Step::tool && row.tool() == WeaponType::roller &&
            row.sub_choice() == static_cast<size_t>(SubType::sprinkler), "A row starts on its tool, keeping the sub it came with");
        require(!row.back() && row.step() == Step::tool, "Back on the tool has nothing to undo");
        require(row.cycle(Direction::right) && row.tool() == WeaponType::mister &&
            row.sub_choice() == static_cast<size_t>(SubType::sprinkler), "Left/Right on the tool changes only the tool");
        require(!row.cycle(Direction::up) && row.tool() == WeaponType::mister, "Up/Down is P1's row move, not a choice");
        require(row.proceed() && row.step() == Step::sub, "A moves from the tool to the sub");
        require(row.cycle(Direction::right) && row.sub_choice() == static_cast<size_t>(SubType::wall) &&
            row.tool() == WeaponType::mister, "Left/Right on the sub changes only the sub");
        require(row.cycle(Direction::right) && row.sub_choice() == LoadoutChoice::random_sub &&
            row.cycle(Direction::right) && row.sub_choice() == static_cast<size_t>(SubType::grenade) &&
            row.cycle(Direction::left) && row.sub_choice() == LoadoutChoice::random_sub,
            "The subs wrap through Random");
        require(row.proceed() && row.step() == Step::ready && !row.proceed() && !row.cycle(Direction::left) &&
            row.sub_choice() == LoadoutChoice::random_sub, "A readies the row, which then holds its choices");
        require(row.back() && row.step() == Step::sub && row.back() && row.step() == Step::tool,
            "Back steps from ready to the sub and from the sub to the tool");
        for (unsigned int draw = 0; draw < 6; ++draw)
        {
            require(row.resolved_sub(draw) == static_cast<SubType>(draw % sub_count), "Random draws each sub");
        }
        require(LoadoutChoice(WeaponType::random_primary, SubType::wall).resolved_sub(5) == SubType::wall,
            "A concrete sub ignores the draw");
        bool refused = false;
        try { static_cast<void>(LoadoutChoice(WeaponType::sprayer, SubType::count)); }
        catch (const std::invalid_argument&) { refused = true; }
        require(refused, "A row refuses an unresolved sub");

        // Every choice has a name and a description, and its line in both
        // steps names it after the Boost label.
        const MenuText& text = world.assets.presentation.menu_text();
        const SubMenuText& copy = text.subs;
        for (size_t choice = 0; choice < SubMenuText::choice_count; ++choice)
        {
            const std::wstring boost = text.handicap_label(2);
            const std::wstring line = copy.label(choice, false, boost);
            const std::wstring choosing = copy.label(choice, true, boost);
            require(!copy.names[choice].empty() && !copy.descriptions[choice].empty() &&
                line.find(boost) == 0 && choosing.find(boost) == 0 &&
                line.find(copy.names[choice]) != std::wstring::npos &&
                choosing.find(copy.names[choice]) != std::wstring::npos && line != choosing,
                "Each sub's line and choosing line follow the Boost label, name it and differ");
        }

        // The HUD: ready with a full tank, not once spent, the tick at its cost.
        const GameTuning& tuning = world.assets.tuning;
        MatchSetup settings = setup(MatchVariant::standard, false);
        settings.set_duration(120.0f);
        settings.set_player_sub(1, SubType::wall);
        auto level = world.level(settings);
        level->start_without_countdown();
        const Player& player = level->player(0);
        SubHudCue cue = level->sub_hud_cue(player);
        require(cue.shown && cue.ready &&
            close_to(cue.cost, tuning.sub(SubType::grenade).cost / tuning.starting_ammo()),
            "A full tank shows the sub ready, with the tick at its cost");
        std::vector<PlayerInputData> inputs(input_slots::count);
        inputs[0] = throwing(Vector2F::direction_up);
        level->update(inputs, dt);
        cue = level->sub_hud_cue(player);
        require(cue.shown && !cue.ready, "A spent sub shows not ready");
        require(level->player(1).sub_weapon()->type() == SubType::wall, "The other seat carries its own sub");

        MatchSetup endless = setup(MatchVariant::endless_paint, false);
        endless.set_duration(120.0f);
        auto endless_level = world.level(endless);
        endless_level->start_without_countdown();
        const SubHudCue free = endless_level->sub_hud_cue(endless_level->player(0));
        require(free.shown && free.ready && free.cost == 0.0f, "Endless paint shows readiness without a cost tick");
        std::cout << "PASS loadout: tool then sub then ready, back steps, Random draws each sub, every sub's copy; "
            "HUD readiness and cost tick, none under Endless paint\n";
    }
}
