#pragma once

#include "game/pch.h"
#include "game/states/menu_content_validation.h"
#include "game/config/content_validation.h"
#include "game/directory_consts.h"
#include "game/objects/level/stage.h"
#include "game/config/play_settings.h"
#include "game/config/presentation/presentation.h"
#include "game/config/sound_groups.h"
#include "game/config/stage_catalog.h"
#include "game/config/stage_loading.h"
#include "game/config/stage_scan_diagnostics.h"
#include "game/states/menu_context.h"
#include "game/config/tuning.h"
#include "game/contracts/level_format.h"
#include "game/objects/level/level_object_builder.h"
#include "game/contracts/user_stage_contract.h"
#include "engine/assets/json.h"
#include "engine/assets/sprite_sheet_loader.h"
#include "engine/audio/audio_resources.h"
#include "engine/core/file_path.h"
#include "engine/render/sprite_font_file.h"
#include "scripts/acceptance/support/json_fixture.h"
#include "scripts/acceptance/support/content_world.h"
#include "scripts/acceptance/support/probe.h"
#include "scripts/acceptance/support/scratch.h"
#include "scripts/acceptance/support/user_stage_limit_fixture.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <stdexcept>
#include <string>
#include <vector>

// ROAD#16: stages from the player's own folder, each validated on its own, a
// broken one refused with one line while the rest load. Every folder here is
// a scratch folder beside this executable; the real LOCALAPPDATA is never
// read or written (the directory check points LOCALAPPDATA at scratch first).


namespace user_stages_acceptance
{
	using namespace labrador;
	using acceptance::require;

	struct World
	{
		RenderResources render;
		AudioResources audio;

		explicit World(const std::filesystem::path& content)
		{
			acceptance::load_cpu_assets(content, render, audio);
		}
	};

	// What wWinMain's "level" kind produces from the staged manifest.
	struct Shipped
	{
		StageCatalog catalog;
		const Registry<LevelLoadedInfo>& levels = catalog.level_infos();
		const StageList& stages = catalog.stages();
		// How many stages the manifest lists: the user stages follow them.
		size_t count = 0;
	};

	inline void load_shipped(const std::filesystem::path& content, Shipped& shipped)
	{
		for (const acceptance::ManifestEntry& level : acceptance::manifest_level_paths(content))
		{
			shipped.catalog.add(read_stage_definition(path_to_utf8(level.path), level.name));
		}
		shipped.count = shipped.stages.size();
	}

	using acceptance::read_document;



	inline std::string with_source_metadata(const std::string& stage, const std::string& member)
	{
		const std::size_t end = stage.find_last_of('}');
		require(end != std::string::npos, "Complete-source fixture needs the shipped stage's closing root");
		return stage.substr(0, end) + ',' + member + stage.substr(end);
	}


	template<class Edit>
	void write_level(const rapidjson::Document& base, const std::filesystem::path& path, Edit edit)
	{
		rapidjson::Document document;
		document.CopyFrom(base, document.GetAllocator());
		edit(document);
		acceptance::write_document(document, path);
	}

	inline void set_string(rapidjson::Document& document, rapidjson::Value& owner, const char* key, const char* value)
	{
		owner[key].SetString(value, document.GetAllocator());
	}

	inline std::filesystem::path fresh(const std::filesystem::path& path)
	{
		std::filesystem::remove_all(path);
		std::filesystem::create_directories(path);
		return path;
	}

	struct Fixture
	{
		World* world;
		const GameTuning* tuning;
		const Presentation* presentation;
		PlaySettings play_settings;

		UserStageChecks checks() const
		{
			return UserStageChecks{ tuning, presentation, &world->render,
				&world->audio, &play_settings };
		}
	};

	inline UserStageScan scan(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& folder, Shipped& shipped)
	{
		load_shipped(content, shipped);
		return load_user_stages(folder, fixture.checks(), shipped.catalog);
	}

	inline bool refused(const UserStageScan& result, const std::string& file, const std::string& reason)
	{
		const std::string prefix = "user stage refused: " + file + ": ";
		return std::any_of(result.refused.begin(), result.refused.end(), [&](const std::string& line)
		{
			return line.rfind(prefix, 0) == 0 && line.find(reason, prefix.size()) != std::string::npos;
		});
	}


	void check_name_contract();
	void check_runtime_source(const std::filesystem::path& content, const std::filesystem::path& scratch);
	void check_runtime_source_scan(const Fixture& fixture, const std::filesystem::path& content, const std::filesystem::path& scratch);
	void check_directory(const std::filesystem::path& scratch);
	void check_empty(const Fixture& fixture, const std::filesystem::path& content, const std::filesystem::path& scratch);
	void check_mixed(const Fixture& fixture, const std::filesystem::path& content, const std::filesystem::path& scratch);
	void check_stage_names(const Fixture& fixture, const std::filesystem::path& content, const std::filesystem::path& scratch);
	void check_user_collision(const Fixture& fixture, const std::filesystem::path& content, const std::filesystem::path& scratch);
	void check_rescan(const Fixture& fixture, const std::filesystem::path& content, const std::filesystem::path& scratch);
	void check_invalid_display_names(const Fixture& fixture, const std::filesystem::path& content, const std::filesystem::path& scratch);
	void check_limits(const Fixture& fixture, const std::filesystem::path& content, const std::filesystem::path& scratch);
	void check_diagnostics(const Fixture& fixture);
	void check_hint(const Presentation& presentation);
	void check_diagnostic_presentation(const Fixture& fixture, const std::filesystem::path& content, const std::filesystem::path& scratch);
}
