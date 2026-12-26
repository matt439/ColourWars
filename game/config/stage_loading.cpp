#include "game/pch.h"
#include "game/config/stage_loading.h"
#include "engine/core/file_path.h"
#include "game/config/content_validation.h"
#include "game/config/drawable_text.h"
#include "game/config/environment.h"
#include "game/objects/level/level_object_builder.h"
#include "game/config/sound_groups.h"
#include "game/contracts/level_format.h"
#include "game/contracts/user_stage_contract.h"

#include <algorithm>
#include <cstdio>
#include <system_error>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

using namespace labrador;

namespace
{
	// A refusal is one stderr line, whatever the diagnostic it carries.
	std::string one_line(std::string text)
	{
		std::replace_if(text.begin(), text.end(),
			[](char character) { return character == '\n' || character == '\r'; }, ' ');
		return text;
	}

	std::string refusal(const std::string& file, const std::string& reason)
	{
		return one_line("user stage refused: " + file + ": " + reason);
	}

	bool is_reparse_point(const std::filesystem::path& path, std::error_code& error)
	{
		error.clear();
#ifdef _WIN32
		const DWORD attributes = GetFileAttributesW(path.c_str());
		if (attributes == INVALID_FILE_ATTRIBUTES)
		{
			error = std::error_code(static_cast<int>(GetLastError()), std::system_category());
			return false;
		}
		return (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
#else
		const std::filesystem::file_status status = std::filesystem::symlink_status(path, error);
		return !error && std::filesystem::is_symlink(status);
#endif
	}

	void check_user_stage_content(const UserStageChecks& checks, const LevelObjectBuilder& builder,
		const sound_groups::ConflictChecker& sound_checker, const StageDefinition& candidate)
	{
		validate_stage_objects(*checks.tuning, builder, *checks.render, *checks.audio,
			*candidate.info);
		validate_stage_text(*checks.presentation, checks.render,
			*candidate.info, candidate.stage);
		sound_checker.check(*checks.tuning, *candidate.info, candidate.stage);
	}
}

StageDefinition read_stage_definition(const std::string& path, const std::string& name)
{
	auto info = std::make_unique<LevelLoadedInfo>(path.c_str());

	// Validate the definition before exposing it in stage selection.
	info->validate();

	// Validate authored display text now; the menu converts it again for display.
	const std::wstring display = drawable_text::widen_drawable(info->display_name(), "the display_name in " + path);
	if (display.find_first_not_of(L' ') == std::wstring::npos ||
		display.find_first_of(L"\r\n") != std::wstring::npos)
	{
		throw std::runtime_error("the display_name in " + path + ": must be nonblank and single-line.");
	}

	Stage stage{ name, info->display_name(), info->icon_frame(), info->include_in_random() };
	return StageDefinition{ std::move(stage), std::move(info) };
}

UserStageScan load_user_stages(const std::filesystem::path& directory,
	const UserStageChecks& checks, StageCatalog& catalog)
{
	const StageList& stages = catalog.stages();
	UserStageScan scan;
	std::error_code error;
	const std::filesystem::file_status dir_status = std::filesystem::symlink_status(directory, error);
	if (error)
	{
		if (dir_status.type() == std::filesystem::file_type::not_found ||
			!std::filesystem::exists(directory, error))
		{
			if (error && !std::filesystem::status_known(dir_status))
			{
				scan.refused.push_back(refusal(path_to_utf8(directory),
					"cannot read the folder: " + ansi_to_utf8(error.message())));
			}
			return scan;
		}
		scan.refused.push_back(refusal(path_to_utf8(directory),
			"cannot read the folder: " + ansi_to_utf8(error.message())));
		return scan;
	}
	if (!std::filesystem::exists(dir_status))
	{
		return scan;
	}
	std::error_code reparse_error;
	const bool dir_reparse = std::filesystem::is_symlink(dir_status) ||
		is_reparse_point(directory, reparse_error);
	if (reparse_error)
	{
		scan.refused.push_back(refusal(path_to_utf8(directory),
			"cannot read the folder: " + ansi_to_utf8(reparse_error.message())));
		return scan;
	}
	if (dir_reparse)
	{
		scan.refused.push_back(refusal(path_to_utf8(directory),
			"refuses a linked or reparse folder"));
		return scan;
	}
	if (!std::filesystem::is_directory(directory, error))
	{
		if (error)
		{
			scan.refused.push_back(refusal(path_to_utf8(directory),
				"cannot read the folder: " + ansi_to_utf8(error.message())));
		}
		else
		{
			scan.refused.push_back(refusal(path_to_utf8(directory), "is not a folder"));
		}
		return scan;
	}

	std::vector<std::filesystem::path> files;
	std::filesystem::directory_iterator entries(directory, error);
	for (; !error && entries != std::filesystem::directory_iterator(); entries.increment(error))
	{
		if (!user_stage_contract::has_json_extension(entries->path()))
		{
			continue;
		}
		std::error_code kind_error;
		const std::filesystem::file_status entry_status = entries->symlink_status(kind_error);
		if (kind_error)
		{
			scan.refused.push_back(refusal(path_to_utf8(entries->path().filename()),
				"cannot inspect the file: " + ansi_to_utf8(kind_error.message())));
			continue;
		}
		std::error_code entry_reparse_error;
		const bool entry_reparse = std::filesystem::is_symlink(entry_status) ||
			is_reparse_point(entries->path(), entry_reparse_error);
		if (entry_reparse_error)
		{
			scan.refused.push_back(refusal(path_to_utf8(entries->path().filename()),
				"cannot inspect the file: " + ansi_to_utf8(entry_reparse_error.message())));
			continue;
		}
		if (entry_reparse)
		{
			scan.refused.push_back(refusal(path_to_utf8(entries->path().filename()),
				"refuses a linked or reparse file"));
			continue;
		}
		if (user_stage_contract::is_stage_file(*entries))
		{
			files.push_back(entries->path());
		}
	}
	if (error)
	{
		scan.refused.push_back(refusal(path_to_utf8(directory),
			"cannot list the folder: " + ansi_to_utf8(error.message())));
		return scan;
	}
	// File-name order, so the Stage Select order does not depend on the
	// file system's.
	std::sort(files.begin(), files.end(), user_stage_contract::filename_less);
	// The format's folder limit: the rest are named by count, not read.
	if (files.size() > level_format::limit::max_user_stage_files)
	{
		scan.refused.push_back(refusal(path_to_utf8(directory), "holds " + std::to_string(files.size()) +
			" .json files; only the first " + std::to_string(level_format::limit::max_user_stage_files) +
			" by file name are read"));
		files.resize(level_format::limit::max_user_stage_files);
	}

	const LevelObjectBuilder builder(checks.render, checks.play_settings,
		&checks.tuning->paint(), &checks.presentation->gate_permission(),
		&checks.presentation->ferry_direction(),
		&checks.presentation->menu_text().arena_gags,
		checks.presentation->match().arena_caption_font);
	sound_groups::ConflictChecker sound_checker(*checks.tuning, *checks.presentation,
		catalog.level_infos(), stages);
	const size_t base_total = stages.size();
	const size_t base_random = random_stage_indices(stages).size();
	std::vector<StageDefinition> accepted;
	std::vector<std::string> accepted_labels;
	size_t accepted_random = 0;
	for (const std::filesystem::path& file : files)
	{
		std::string label;
		try
		{
			label = path_to_utf8(file.filename());
			const std::string name = path_to_utf8(file.stem());
			if (!user_stage_contract::usable_name(name))
			{
				scan.refused.push_back(refusal(label, user_stage_contract::name_rule()));
				continue;
			}
			const auto taken = std::find_if(stages.begin(), stages.end(),
				[&name](const Stage& stage) { return user_stage_contract::same_name(stage.name, name); });
			if (taken != stages.end())
			{
				scan.refused.push_back(refusal(label, std::string("the name '") + name +
					"' is already " + (taken->user ? "another user stage's" : "a shipped stage's") +
					" ('" + taken->name + "'); rename the file"));
				continue;
			}
			const auto taken_batch = std::find_if(accepted.begin(), accepted.end(),
				[&name](const StageDefinition& entry) { return user_stage_contract::same_name(entry.stage.name, name); });
			if (taken_batch != accepted.end())
			{
				scan.refused.push_back(refusal(label, std::string("the name '") + name +
					"' is already another user stage's ('" + taken_batch->stage.name + "'); rename the file"));
				continue;
			}

			StageDefinition candidate = read_stage_definition(path_to_utf8(file), name);
			// Opt-in only: a user stage joins Random when its file says
			// "include_in_random": true, never by the shipped default.
			candidate.stage.include_in_random = candidate.info->asks_for_random();
			candidate.stage.user = true;
			check_user_stage_content(checks, builder, sound_checker, candidate);
			sound_checker.add(*checks.tuning, *candidate.info, candidate.stage);
			if (candidate.stage.include_in_random)
			{
				++accepted_random;
			}
			accepted.push_back(std::move(candidate));
			accepted_labels.push_back(label);
		}
		catch (const std::exception& failure)
		{
			scan.refused.push_back(refusal(label.empty() ? "a file" : label, diagnostic_to_utf8(failure.what())));
		}
		catch (...)
		{
			scan.refused.push_back(refusal(label.empty() ? "a file" : label,
				"an unknown error while loading it"));
		}
	}
	if (!accepted.empty())
	{
		bool all_fit = true;
		try
		{
			checks.presentation->validate_stage_counts(*checks.render,
				base_total + accepted.size(), base_random + accepted_random);
		}
		catch (const std::exception&)
		{
			all_fit = false;
		}
		if (all_fit)
		{
			for (StageDefinition& candidate : accepted)
			{
				scan.accepted.push_back(candidate.stage.name);
				catalog.add(std::move(candidate));
			}
		}
		else
		{
			size_t total = base_total;
			size_t eligible = base_random;
			for (size_t index = 0; index < accepted.size(); ++index)
			{
				StageDefinition& candidate = accepted[index];
				const size_t next_random = eligible + (candidate.stage.include_in_random ? 1 : 0);
				try
				{
					checks.presentation->validate_stage_counts(*checks.render, total + 1, next_random);
					++total;
					eligible = next_random;
					scan.accepted.push_back(candidate.stage.name);
					catalog.add(std::move(candidate));
				}
				catch (const std::exception& failure)
				{
					scan.refused.push_back(refusal(accepted_labels[index], diagnostic_to_utf8(failure.what())));
				}
			}
		}
	}
	return scan;
}

void UserStageFolder::attach(std::filesystem::path directory, const UserStageChecks& checks,
	AudioResources* audio, StageCatalog* catalog)
{
	this->directory_ = std::move(directory);
	this->checks_ = checks;
	this->audio_ = audio;
	this->catalog_ = catalog;
	this->latest_scan_ = {};
	this->reported_.clear();
}

bool UserStageFolder::attached() const
{
	return this->catalog_ != nullptr;
}

void UserStageFolder::report(const UserStageScan& scan)
{
	std::set<std::string> now(scan.refused.begin(), scan.refused.end());
	for (const std::string& line : scan.refused)
	{
		if (this->reported_.count(line) == 0)
		{
			std::fprintf(stderr, "%s\n", line.c_str());
		}
	}
	std::fflush(stderr);
	this->reported_ = std::move(now);
}

UserStageScan UserStageFolder::scan()
{
	if (!this->attached())
	{
		return {};
	}
	this->catalog_->remove_user_stages();
	UserStageScan result = load_user_stages(this->directory_, this->checks_, *this->catalog_);
	this->report(result);
	this->latest_scan_ = result;
	return result;
}

UserStageScan UserStageFolder::rescan()
{
	if (!this->attached())
	{
		return {};
	}
	// A read that throws (never for what is in the folder) puts back the list
	// it started from, so a failure keeps a usable list.
	const StageList previous = this->catalog_->stages();
	this->catalog_->remove_user_stages();
	UserStageScan result;
	try
	{
		result = load_user_stages(this->directory_, this->checks_, *this->catalog_);
	}
	catch (...)
	{
		this->catalog_->restore_user_stages(previous);
		throw;
	}
	try
	{
		// Each accepted stage passed sound_groups::check_candidate against the
		// list before it, so this cannot fail on them; if it ever does, the
		// session goes on with the shipped stages alone.
		sound_groups::assign(*this->audio_, *this->checks_.tuning, *this->checks_.presentation,
			this->catalog_->level_infos(), this->catalog_->stages());
	}
	catch (const std::exception& failure)
	{
		this->catalog_->remove_user_stages();
		result.accepted.clear();
		result.refused.push_back(refusal(path_to_utf8(this->directory_),
			std::string("every user stage left out: ") + diagnostic_to_utf8(failure.what())));
	}
	this->report(result);
	this->latest_scan_ = result;
	return result;
}

const UserStageScan& UserStageFolder::latest_scan() const
{
	return this->latest_scan_;
}
