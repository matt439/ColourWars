#include "game/pch.h"
#include "scripts/acceptance/sub_weapons/fixtures.h"

using namespace sub_weapons_acceptance;

int wmain(int argc, wchar_t* argv[])
{
    return acceptance::run_probe("sub weapons", [&]
    {
        require(argc == 2, "sub_weapons <content>");
        const std::filesystem::path content = std::filesystem::absolute(argv[1]);
        World world(content);
        check_tuning(world, content);
        check_tank(world);
        check_throw(world);
        check_players(world);
        check_controls();
        check_round(world);
        check_bot_policy(world.assets.tuning);
        check_bot_planted_subs(world.assets.tuning);
        check_bot_answers_planted(world.assets.tuning);
        check_bot_round(world);
        check_sprinkler(world);
        check_wall(world);
        check_loadout(world);
        return 0;
    });
}
