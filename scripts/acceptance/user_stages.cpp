#include "game/pch.h"
#include "scripts/acceptance/user_stages/fixtures.h"

using namespace user_stages_acceptance;

int main(int argc, char** argv)
{
	return acceptance::run_probe("user stages", [&]
	{
		require(argc == 2, "Usage: user_stages.exe <staged game directory>");
		check_name_contract();
		const std::filesystem::path content(argv[1]);
		const acceptance::ScratchDirectory scratch_dir(L"user-stages");
		const std::filesystem::path& scratch = scratch_dir.root();
		check_runtime_source(content, scratch);
		check_directory(scratch);
		World world(content);
		const GameTuning tuning((content / "tuning.json").string().c_str());
		const Presentation presentation((content / "presentation.json").string().c_str());
		presentation.validate_resources(world.render, world.audio);
		const Fixture fixture{ &world, &tuning, &presentation, PlaySettings{} };
		check_hint(presentation);
		check_diagnostics(fixture);
		check_diagnostic_presentation(fixture, content, scratch);
		check_runtime_source_scan(fixture, content, scratch);
		check_empty(fixture, content, scratch);
		check_mixed(fixture, content, scratch);
		check_user_collision(fixture, content, scratch);
		check_stage_names(fixture, content, scratch);
		check_rescan(fixture, content, scratch);
		check_invalid_display_names(fixture, content, scratch);
		check_limits(fixture, content, scratch);
		std::cout << "PASS user stages: per-user folder, per-file validation and refusal, "
			"no shipped or user name collisions, Stage Select order and marker, Random only on request.\n";
		return 0;
	});
}
