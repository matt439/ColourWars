#include "game/pch.h"
#include "scripts/acceptance/user_stages/fixtures.h"

namespace user_stages_acceptance
{
	void check_name_contract()

	{
		// Baseline first: this is a pure string check, before creating scratch or
		// constructing any reserved destination. Never exercise a device path.
		require(!user_stage_contract::usable_name("CON"), "Reserved Windows stage name was accepted");
		const char* reserved[] = { "CON", "PRN", "AUX", "NUL",
			"COM0", "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
			"LPT0", "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9" };
		for (const char* name : reserved)
		{
			std::string lower(name), mixed(name);
			for (std::size_t index = 0; index < lower.size(); ++index)
			{
				if (lower[index] >= 'A' && lower[index] <= 'Z')
				{
					lower[index] = static_cast<char>(lower[index] + ('a' - 'A'));
					if (index % 2 != 0) { mixed[index] = lower[index]; }
				}
			}
			for (const std::string& spelling : { std::string(name), lower, mixed })
			{
				require(!user_stage_contract::usable_name(spelling),
					"A reserved Windows stage stem was accepted: " + spelling);
			}
		}
		// COM0 and LPT0 are refused like the registration helper refuses them
		// (F5: a user stage registers unchanged), so its records follow it.
		// These are identifier checks only, especially COM10/LPT10; no path or
		// filesystem operation is used to decide what Windows would open.
		for (const char* name : { "console", "console_map", "nul_map", "con_1", "prn1", "auxiliary",
			"COM10", "LPT10", "my_con", "_lpt9", "lpt_9", "A0b9_-", "a-", "_", "con_", "nul-stage", "COM1_copy" })
		{
			require(user_stage_contract::usable_name(name), "A valid neighboring stage identifier was refused: " + std::string(name));
		}
		require(user_stage_contract::usable_name(std::string(64, 'a')) &&
			!user_stage_contract::usable_name(std::string(65, 'a')), "Stage name length boundaries changed");
		for (const std::string& name : { std::string(), std::string("-arena"), std::string("bad name"),
			std::string("arena.v1"), std::string("arena/name"), std::string("caf\xC3\xA9"), std::string(1, '\0') })
		{
			require(!user_stage_contract::usable_name(name), "Existing ASCII/leading-character stage-name refusal changed");
		}
		const std::string rule = user_stage_contract::name_rule();
		std::string explanation = rule;
		for (char& character : explanation)
			if (character >= 'A' && character <= 'Z') { character = static_cast<char>(character + ('a' - 'A')); }
		require(explanation.find("ascii") != std::string::npos && explanation.find("64") != std::string::npos &&
			(explanation.find("reserv") != std::string::npos || explanation.find("device") != std::string::npos),
			"The shared name-rule diagnostic does not explain reserved stems and existing character limits");
		std::cout << "PASS stage name contract: 24 reserved ASCII stems in three cases, valid neighbors, "
			"length/ASCII/leading rules and explanatory diagnostics; no reserved path I/O\n";
	}


	void check_runtime_source(const std::filesystem::path& content, const std::filesystem::path& scratch)
	{
		const auto original = content / "levels/close_quarters.json";
		const std::string stage = acceptance::read_text(original);
		const auto path = scratch / "complete-source.json";
		const std::string name = path_to_utf8(path);
		acceptance::write_text(path, stage);
		const LevelLoadedInfo pristine(name.c_str());
		pristine.validate();
		const auto refusal = [&](const std::string& bytes)
		{
			acceptance::write_text(path, bytes);
			std::string diagnostic;
			try { const LevelLoadedInfo loaded(name.c_str()); }
			catch (const std::runtime_error& error) { diagnostic = error.what(); }
			require(acceptance::read_text(path) == bytes, "Runtime admission changed its private source bytes");
			return diagnostic;
		};
		const auto named_offset = [&](const std::string& diagnostic, std::size_t offset)
		{
			require(diagnostic.find(name) != std::string::npos &&
				diagnostic.find("(offset " + std::to_string(offset) + ')') != std::string::npos,
				"Runtime source refusal lost its source or original-snapshot byte offset: " + diagnostic);
		};

		// First new regression: a real complete stage was previously accepted as
		// its prefix when the bounded input contained a raw NUL and more bytes.
		const std::string hidden_suffix = stage + std::string(1, '\0') + R"({"hidden":true})";
		const std::string baseline = refusal(hidden_suffix);
		require(!baseline.empty(), "Runtime accepted a raw NUL JSON suffix.");
		named_offset(baseline, stage.size());
		for (const std::string& prefix : { std::string(), std::string("\xef\xbb\xbf") })
		{
			for (const std::string& suffix : { std::string(1, '\0'),
				std::string(" \r\n") + '\0' + "trailing bytes" })
			{
				const std::string bytes = prefix + stage + suffix;
				const std::string diagnostic = refusal(bytes);
				require(diagnostic.find("NUL") != std::string::npos, "Runtime did not identify a raw NUL suffix");
				named_offset(diagnostic, bytes.find('\0'));
			}
		}

		const std::array<std::string, 6> malformed{ std::string("\x80"), std::string("\xc0\xaf"),
			std::string("\xc2"), std::string("\xed\xa0\x80"), std::string("\xf4\x90\x80\x80"), std::string("\xff") };
		std::size_t malformed_cases = 0;
		for (const std::string& prefix : { std::string(), std::string("\xef\xbb\xbf") })
		{
			for (const std::string& invalid : malformed)
			{
				for (bool key : { false, true })
				{
					const std::string member = key ? "\"unknown-" + invalid + "\":true" :
						"\"unknown\":{\"text\":\"" + invalid + "\"}";
					const std::string bytes = prefix + with_source_metadata(stage, member);
					const std::string diagnostic = refusal(bytes);
					require(diagnostic.find("encoding") != std::string::npos,
						"Runtime accepted malformed UTF-8 in an unknown value or key");
					named_offset(diagnostic, prefix.size() + stage.find_last_of('}') + 1 + member.find(invalid));
					++malformed_cases;
				}
			}
		}

		// Preserve diagnostics already owned by the engine syntax parser, even
		// when a later byte would also fail the new complete-source check.
		for (const std::string& bytes : { std::string("{\"format\":2,}"),
			std::string("{\"format\":1,\"text\":\"") + '\0' + "\"}",
			std::string("{\"format\":2,\"unknown\":\"") + malformed[1] + "\",}" })
		{
			std::string expected;
			try { const auto document = parse_json(bytes, name); }
			catch (const std::runtime_error& error) { expected = error.what(); }
			require(!expected.empty() && refusal(bytes) == expected,
				"Complete-source validation replaced an earlier engine syntax diagnostic");
		}
		for (const std::string& format : { std::string("2"), std::string("true") })
		{
			const std::string base = "{\"format\":" + format + '}';
			const std::string expected = refusal(base);
			// A raw NUL is a syntax error the engine parser owns (v0.3.0), so it
			// outranks the format check, like the syntax cases above.
			const std::string nul_bytes = base + '\0' + "suffix";
			std::string nul_expected;
			try { const auto document = parse_json(nul_bytes, name); }
			catch (const std::runtime_error& error) { nul_expected = error.what(); }
			require(expected.find("format") != std::string::npos &&
				!nul_expected.empty() && refusal(nul_bytes) == nul_expected &&
				refusal("{\"format\":" + format + ",\"unknown\":\"" + malformed[1] + "\"}") == expected,
				"Complete-source validation changed unsupported/malformed format diagnostic precedence");
		}

		const auto hash = [&](const std::string& bytes)
		{
			acceptance::write_text(path, bytes);
			const LevelLoadedInfo loaded(name.c_str());
			loaded.validate();
			require(acceptance::read_text(path) == bytes, "Loading a valid snapshot changed its bytes");
			return loaded.semantic_hash();
		};
		const std::string metadata = with_source_metadata(stage,
			std::string(R"("unknown":{"text":"A\u0000B","utf8":"caf)") + "\xc3\xa9" +
			R"(","number":1,"order":{"first":true,"second":null}})");
		const std::string equivalent = with_source_metadata(stage,
			R"("unknown":{"text":"\u0041\u0000B","utf8":"caf\u00e9","number":1e0,"order":{"first":true,"second":null}})");
		const std::uint64_t valid_hash = hash(metadata);
		require(hash(equivalent) == valid_hash && hash("\xef\xbb\xbf" + equivalent + " \r\n\t") == valid_hash &&
			hash(stage) == hash("\xef\xbb\xbf" + stage),
			"Complete-source admission changed valid UTF-8/BOM/escaped-NUL/equal-number semantic meaning");
		require(hash(with_source_metadata(stage,
			R"("unknown":{"text":"A\u0000B","utf8":"caf\u00e9","number":1,"order":{"second":null,"first":true}})")) != valid_hash,
			"Runtime fingerprint lost authored unknown-member order");
		acceptance::write_text(path, metadata);
		const LevelLoadedInfo cached(name.c_str());
		acceptance::write_text(path, hidden_suffix);
		require(cached.semantic_hash() == valid_hash && !cached.display_name().empty(),
			"An admitted runtime definition reread subsequently malformed disk bytes");
		require(acceptance::read_text(original) == stage, "Runtime source checks changed the staged input asset");
		std::cout << "PASS complete runtime source: raw NUL suffixes, " << malformed_cases <<
			" malformed UTF-8 key/value/BOM cases, original offsets, syntax/format precedence, "
			"valid decoded/hash equivalence and cached private snapshot\n";
	}


	void check_runtime_source_scan(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& scratch)
	{
		const auto folder = fresh(scratch / "complete-source-scan");
		const std::string stage = acceptance::read_text(content / "levels/close_quarters.json");
		acceptance::write_text(folder / "a-valid.json", stage);
		acceptance::write_text(folder / "b-nul.json", stage + '\0' + "unparsed suffix");
		acceptance::write_text(folder / "c-value.json", with_source_metadata(stage, "\"unknown\":\"\xc0\xaf\""));
		acceptance::write_text(folder / "d-key.json", with_source_metadata(stage, "\"unknown-\xed\xa0\x80\":true"));
		Shipped shipped;
		const UserStageScan result = scan(fixture, content, folder, shipped);
		require(result.accepted == std::vector<std::string>{ "a-valid" } && result.refused.size() == 3 &&
			shipped.stages.size() == shipped.count + 1 && shipped.levels.contains("a-valid") &&
			!shipped.levels.contains("b-nul") && !shipped.levels.contains("c-value") && !shipped.levels.contains("d-key"),
			"Mixed runtime source scan lost its valid sibling or published malformed definitions");
		require(refused(result, "b-nul.json", "NUL") && refused(result, "c-value.json", "encoding") &&
			refused(result, "d-key.json", "encoding"), "Mixed runtime source scan lost per-file refusal causes");
		for (const std::string& diagnostic : result.refused)
		{
			require(diagnostic.find("(offset ") != std::string::npos &&
				diagnostic.find('\n') == std::string::npos && diagnostic.find('\r') == std::string::npos,
				"Mixed runtime source refusal lost its byte location or one-line boundary");
		}
		std::cout << "PASS complete runtime source scan: valid sibling retained, raw NUL and malformed "
			"UTF-8 value/key refused independently before registry publication\n";
	}

	void check_directory(const std::filesystem::path& scratch)
	{
		// Point LOCALAPPDATA at scratch, never the player's profile, and restore on exit.
		struct LocalAppDataGuard
		{
			std::optional<std::wstring> prior;
			LocalAppDataGuard()
			{
				wchar_t* value = nullptr;
				std::size_t length = 0;
				if (_wdupenv_s(&value, &length, L"LOCALAPPDATA") == 0 && value != nullptr)
				{
					this->prior = value;
					std::free(value);
				}
			}
			~LocalAppDataGuard()
			{
				if (this->prior) { _wputenv_s(L"LOCALAPPDATA", this->prior->c_str()); }
				else { _wputenv_s(L"LOCALAPPDATA", L""); }
			}
		} restore;
		const std::filesystem::path profile = fresh(scratch / "profile");
		require(_wputenv_s(L"LOCALAPPDATA", profile.c_str()) == 0, "Cannot isolate LOCALAPPDATA");
		require(path_from_utf8(directory_consts::user_stage_directory()) == profile / "ColourWars" / "stages",
			"User stages must live in %LOCALAPPDATA%\\ColourWars\\stages, beside the save");
		require(path_from_utf8(directory_consts::save_file_path()).parent_path() ==
			path_from_utf8(directory_consts::user_stage_directory()).parent_path(),
			"The user stage folder must sit beside the save");
		require(!std::filesystem::exists(profile / "ColourWars"), "Asking for the folder must not create it");
		std::cout << "PASS user stage folder is %LOCALAPPDATA%\\ColourWars\\stages and is not created on lookup\n";
	}

	void check_empty(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& scratch)
	{
		{
			Shipped shipped;
			const UserStageScan result = scan(fixture, content, scratch / "no-such-folder", shipped);
			require(result.accepted.empty() && result.refused.empty() && shipped.stages.size() == shipped.count,
				"A missing user stage folder must add nothing and say nothing");
		}
		{
			Shipped shipped;
			const UserStageScan result = scan(fixture, content, fresh(scratch / "empty"), shipped);
			require(result.accepted.empty() && result.refused.empty() && shipped.stages.size() == shipped.count,
				"An empty user stage folder must add nothing and say nothing");
		}
		{
			const std::filesystem::path file = scratch / "not-a-folder";
			std::filesystem::remove_all(file);
			acceptance::write_text(file, "x");
			Shipped shipped;
			const UserStageScan result = scan(fixture, content, file, shipped);
			require(result.accepted.empty() && result.refused.size() == 1 &&
				result.refused.front().find("is not a folder") != std::string::npos && shipped.stages.size() == shipped.count,
				"A file where the folder should be must be one refusal line and no stages");
		}
		std::cout << "PASS missing, empty and non-folder user stage paths leave the shipped stages\n";
	}

	void check_mixed(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& scratch)
	{
		// A non-ASCII folder name: paths cross the engine as UTF-8.
		const std::filesystem::path folder = fresh(scratch / L"stäges");
		const rapidjson::Document base = read_document(content / "levels" / "close_quarters.json");

		write_level(base, folder / "my_arena.json", [](rapidjson::Document& d)
		{
			set_string(d, d, "display_name", "My Arena");
			// Asks for Random, so it joins it; zz-second leaves the key out
			// and, unlike a shipped stage without it, stays explicit-only.
			d.AddMember("include_in_random", true, d.GetAllocator());
		});
		write_level(base, folder / "zz-second.json", [](rapidjson::Document& d)
		{
			set_string(d, d, "display_name", "Second Of Mine");
		});
		acceptance::write_text(folder / "broken.json", "{ \"display_name\": \"Broken\", ");
		write_level(base, folder / "no_spawns.json", [](rapidjson::Document& d)
		{
			d.RemoveMember("spawn_locations");
		});
		write_level(base, folder / "missing_frame.json", [](rapidjson::Document& d)
		{
			set_string(d, d["collision_objects"][0], "frame_name", "no_such_frame_anywhere");
		});
		write_level(base, folder / "loud_music.json", [](rapidjson::Document& d)
		{
			// match.go is a match effect in the SFX group; as music it would
			// sit under two volume settings.
			set_string(d, d["sound"], "music_name", "match.go");
		});
		write_level(base, folder / "Crossfeed.json", [](rapidjson::Document& d)
		{
			set_string(d, d, "display_name", "Not Crossfeed");
		});
		write_level(base, folder / "bad name.json", [](rapidjson::Document&) {});
		write_level(base, folder / "-leading.json", [](rapidjson::Document&) {});
		write_level(base, folder / "emoji_name.json", [](rapidjson::Document& d)
		{
			set_string(d, d, "display_name", "Paint \xF0\x9F\x8E\xA8");
		});
		acceptance::write_text(folder / "notes.txt", "not a stage");
		std::filesystem::create_directories(folder / "nested.json");

		Shipped shipped;
		const UserStageScan result = scan(fixture, content, folder, shipped);
		require(result.accepted == std::vector<std::string>{ "my_arena", "zz-second" },
			"Exactly the two valid user stages must load, in file-name order");
		require(result.refused.size() == 8, "Each of the eight bad files must be refused once; got " +
			std::to_string(result.refused.size()));
		for (const std::string& line : result.refused)
		{
			require(line.find('\n') == std::string::npos && line.find('\r') == std::string::npos,
				"A refusal must be one line: " + line);
			std::cout << "  " << line << '\n';
		}
		require(refused(result, "broken.json", "broken.json"), "Broken JSON was not refused by file");
		require(refused(result, "no_spawns.json", "spawn_locations"), "A level without spawns was not refused by key");
		require(refused(result, "missing_frame.json", "no_such_frame_anywhere"),
			"A missing sprite frame was not refused by name");
		require(refused(result, "loud_music.json", "match.go"), "A sound-group conflict was not refused");
		require(refused(result, "Crossfeed.json", "a shipped stage's ('crossfeed')"),
			"A case-only collision with a shipped stage was not refused");
		require(refused(result, "bad name.json", "file name"), "A file name with a space was not refused");
		require(refused(result, "-leading.json", "file name"), "A leading hyphen was not refused");
		require(refused(result, "emoji_name.json", "display_name"), "An undrawable display name was not refused");

		require(shipped.stages.size() == shipped.count + 2, "Stage Select must offer the shipped stages and two user stages");
		for (size_t index = 0; index < shipped.count; ++index)
		{
			require(!shipped.stages[index].user, "Shipped stages must stay first and unmarked");
		}
		const Stage& mine = shipped.stages[shipped.count];
		require(mine.name == "my_arena" && mine.display_name == "My Arena" && mine.user && mine.include_in_random,
			"A user stage asking for Random must follow the shipped ones, marked and a Random candidate");
		// menu_text.stage_names names only shipped stages: a user stage's
		// title is its own display_name, which no locale reaches.
		require(fixture.presentation->menu_text().stage_name("my_arena") == nullptr &&
			fixture.presentation->menu_text().stage_title(mine.name, mine.display_name, "my_arena") == L"My Arena",
			"A user stage's title must be its own display_name");
		require(shipped.stages[shipped.count + 1].name == "zz-second" && shipped.stages[shipped.count + 1].user &&
			!shipped.stages[shipped.count + 1].include_in_random,
			"The second user stage must follow the first, explicit-only without include_in_random");
		require(shipped.levels.contains("my_arena") && shipped.levels.contains("zz-second") &&
			!shipped.levels.contains("broken") && !shipped.levels.contains("Crossfeed"),
			"Only accepted user stages may reach the level registry");
		require(shipped.levels.get("crossfeed")->display_name() == "Crossfeed",
			"A colliding user stage must not replace the shipped stage");
		// The opted-in user stage joins the shipped Random pool, which the
		// hint counts; the one without the key does not.
		const StageList shipped_only(shipped.stages.begin(), shipped.stages.begin() + static_cast<std::ptrdiff_t>(shipped.count));
		const std::vector<size_t> shipped_random = random_stage_indices(shipped_only);
		std::vector<size_t> expected_random = shipped_random;
		expected_random.push_back(shipped.count);
		require(!shipped_random.empty() && random_stage_indices(shipped.stages) == expected_random,
			"Only the user stage asking for Random may join the Random pool, after the shipped candidates");

		// The startup path after the scan: the whole list, user stages
		// included, passes the same checks and joins the sound groups.
		validate_shell_content(*fixture.tuning, *fixture.presentation, &fixture.world->render,
			&fixture.world->audio, shipped.levels, shipped.stages, fixture.play_settings);
		AudioResources audio;
		audio.add_sound_bank("paint_exe", SoundBank::silent());
		sound_groups::assign(audio, *fixture.tuning, *fixture.presentation, shipped.levels, shipped.stages);
		std::cout << "PASS a folder of ten files loads its two valid stages after the shipped stages and refuses "
			"broken JSON, a missing key, a missing frame, a sound conflict, a shipped-name collision, "
			"two bad file names and an undrawable name, one line each\n";
	}

	// presentation.json's menu_text.stage_names against the stage list
	// (validate_stage_names) and its English against the levels
	// (check_stage_names_agree): exactly the shipped stages, each its level's
	// display_name; user stages never in it.
	void check_stage_names(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& scratch)
	{
		Shipped shipped;
		load_shipped(content, shipped);
		validate_stage_names(*fixture.presentation, shipped.stages);
		const std::string base_path = (content / "presentation.json").string();
		check_stage_names_agree(base_path, shipped.stages);
		const auto refuses = [](const char* what, std::initializer_list<const char*> fragments, auto action)
		{
			std::string message = "accepted";
			try { action(); }
			catch (const std::exception& error)
			{
				message = error.what();
				bool all = true;
				for (const char* fragment : fragments) { all = all && message.find(fragment) != std::string::npos; }
				if (all) { return; }
			}
			throw std::runtime_error(std::string(what) + " was not refused as expected: " + message);
		};
		const auto edited = [&](const char* name, auto edit)
		{
			rapidjson::Document document = read_document(content / "presentation.json");
			edit(document);
			const std::filesystem::path path = scratch / (std::string("stage-names-") + name + ".json");
			acceptance::write_document(document, path);
			return path.string();
		};
		const std::string missing = edited("missing",
			[](rapidjson::Document& d) { d["menu_text"]["stage_names"].RemoveMember("crossfeed"); });
		refuses("A shipped stage stage_names lacks", { "menu_text.stage_names", "'crossfeed'", "manifest" },
			[&] { validate_stage_names(Presentation(missing.c_str()), shipped.stages); });
		const std::string extra = edited("extra", [](rapidjson::Document& d)
			{ d["menu_text"]["stage_names"].AddMember("nowhere", "Nowhere", d.GetAllocator()); });
		refuses("A stage_names entry the manifest lacks", { "menu_text.stage_names", "'nowhere'", "not a stage" },
			[&] { validate_stage_names(Presentation(extra.c_str()), shipped.stages); });
		// Startup's whole check refuses both before the first menu.
		refuses("validate_shell_content with a missing stage name", { "'crossfeed'" }, [&]
			{
				validate_shell_content(*fixture.tuning, Presentation(missing.c_str()), &fixture.world->render,
					&fixture.world->audio, shipped.levels, shipped.stages, fixture.play_settings);
			});

		StageList listed = shipped.stages;
		// A user stage is never in the table, and an entry for one is refused.
		listed.push_back({ "my_arena", "My Arena", "stage_close_quarters", false, true });
		validate_stage_names(*fixture.presentation, listed);
		const std::string user_named = edited("user", [](rapidjson::Document& d)
			{ d["menu_text"]["stage_names"].AddMember("my_arena", "My Arena", d.GetAllocator()); });
		refuses("A stage_names entry for a user stage", { "'my_arena'", "not a stage" },
			[&] { validate_stage_names(Presentation(user_named.c_str()), listed); });
		StageList hidden = shipped.stages;
		hidden.push_back({ "_hidden", "Hidden", "stage_close_quarters", true, false });
		refuses("A shipped stage named like a comment", { "'_hidden'", "'_'" },
			[&] { validate_stage_names(*fixture.presentation, hidden); });

		// The base English must be the level's display_name, byte for byte.
		StageList drifted = shipped.stages;
		const auto crossfeed = std::find_if(drifted.begin(), drifted.end(),
			[](const Stage& stage) { return stage.name == "crossfeed"; });
		require(crossfeed != drifted.end(), "The stage-names fixture needs Crossfeed");
		crossfeed->display_name = "Crossfeed ";
		refuses("A stage_names entry that differs from its level", { "'crossfeed'", "'Crossfeed'", "'Crossfeed '",
			"levels/crossfeed.json", "agree" }, [&] { check_stage_names_agree(base_path, drifted); });
		// A user stage's own display_name is never compared.
		check_stage_names_agree(base_path, listed);
		std::cout << "PASS stage names: presentation.json names exactly the shipped stages, each its level's "
			"display_name; a missing, extra, user or '_' entry and a drifted display_name are refused\n";
	}

	void check_user_collision(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& scratch)
	{
		// Two user stages differing only in case: the first by file name wins.
		// NTFS folders are case-insensitive, so this needs a second folder scan.
		const std::filesystem::path first = fresh(scratch / "first");
		const std::filesystem::path second = fresh(scratch / "second");
		const rapidjson::Document base = read_document(content / "levels" / "close_quarters.json");
		write_level(base, first / "Twin.json", [](rapidjson::Document&) {});
		write_level(base, second / "twin.json", [](rapidjson::Document&) {});
		Shipped shipped;
		const UserStageScan once = scan(fixture, content, first, shipped);
		const UserStageScan twice = load_user_stages(second, fixture.checks(), shipped.catalog);
		require(once.accepted == std::vector<std::string>{ "Twin" } && twice.accepted.empty() &&
			refused(twice, "twin.json", "another user stage's ('Twin')") && shipped.stages.size() == shipped.count + 1,
			"A user stage may not take another user stage's name");
		std::cout << "PASS a user stage cannot take another user stage's name\n";
	}

	std::vector<std::string> names(const StageList& stages)
	{
		std::vector<std::string> result;
		for (const Stage& stage : stages) { result.push_back(stage.name); }
		return result;
	}

	void check_rescan(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& scratch)
	{
		// What Stage Select does as it opens from the main menu: reread the
		// folder in place of the user stages, leaving the shipped stages alone.
		const std::filesystem::path folder = fresh(scratch / "rescan");
		const rapidjson::Document base = read_document(content / "levels" / "close_quarters.json");
		Shipped shipped;
		load_shipped(content, shipped);
		const std::vector<std::string> manifest = names(shipped.stages);

		UserStageFolder unattached;
		require(unattached.scan().accepted.empty() && unattached.rescan().accepted.empty() &&
			!unattached.attached() && unattached.latest_scan().refused.empty(),
			"An unattached folder (every probe's GameMenu) must do nothing");

		UserStageFolder session;
		session.attach(folder, fixture.checks(), &fixture.world->audio, &shipped.catalog);
		write_level(base, folder / "b_arena.json", [](rapidjson::Document& d)
		{
			set_string(d, d, "display_name", "B Arena");
		});
		require(session.scan().accepted == std::vector<std::string>{ "b_arena" } && shipped.stages.size() == manifest.size() + 1,
			"The startup scan must load the folder's one stage");
		require(session.latest_scan().accepted == std::vector<std::string>{ "b_arena" } &&
			session.latest_scan().refused.empty(), "Startup scan details were not retained");

		// Saved while the game runs: a new stage that sorts first, an edit and
		// a broken file.
		write_level(base, folder / "a_arena.json", [](rapidjson::Document& d)
		{
			set_string(d, d, "display_name", "A Arena");
			d.AddMember("include_in_random", false, d.GetAllocator());
		});
		write_level(base, folder / "b_arena.json", [](rapidjson::Document& d)
		{
			set_string(d, d, "display_name", "B Arena Edited");
		});
		acceptance::write_text(folder / "broken.json", "{");
		const UserStageScan second = session.rescan();
		require(session.latest_scan().accepted == second.accepted && session.latest_scan().refused == second.refused,
			"The retained rescan outcome lost a refused file");
		require(second.accepted == std::vector<std::string>{ "a_arena", "b_arena" } &&
			second.refused.size() == 1 && refused(second, "broken.json", "broken.json"),
			"A rescan must add a new stage, reread an edited one and refuse a broken one");
		std::vector<std::string> expected = manifest;
		expected.push_back("a_arena");
		expected.push_back("b_arena");
		require(names(shipped.stages) == expected,
			"After a rescan the shipped stages stay first and user stages follow in file-name order");
		require(shipped.stages[manifest.size() + 1].display_name == "B Arena Edited" &&
			shipped.levels.get("b_arena")->display_name() == "B Arena Edited" && shipped.stages[manifest.size() + 1].user &&
			!shipped.stages[manifest.size() + 1].include_in_random, "An edited user stage must play its new definition");
		require(shipped.stages[manifest.size()].name == "a_arena" && !shipped.stages[manifest.size()].include_in_random,
			"A user stage saying include_in_random false must stay explicit-only");

		// Nothing changed: the same list, and the same refusal.
		const UserStageScan same = session.rescan();
		require(session.latest_scan().refused == second.refused, "An unchanged refusal disappeared from details");
		require(same.accepted == second.accepted && same.refused == second.refused &&
			names(shipped.stages) == expected, "A rescan with no change must give the same list");

		// One file deleted and the other broken since: both leave the list.
		std::filesystem::remove(folder / "a_arena.json");
		write_level(base, folder / "b_arena.json", [](rapidjson::Document& d)
		{
			d.RemoveMember("spawn_locations");
		});
		const UserStageScan third = session.rescan();
		require(third.accepted.empty() && third.refused.size() == 2 &&
			refused(third, "b_arena.json", "spawn_locations") && names(shipped.stages) == manifest,
			"A vanished or now-broken user stage must leave the list, keeping the shipped stages");
		require(shipped.levels.get("crossfeed")->display_name() == "Crossfeed",
			"A rescan must not touch a shipped definition");
		require(session.latest_scan().refused == third.refused, "Changed refusal details were not refreshed");

		const MenuContext ownerless(nullptr, nullptr, nullptr);
		require(ownerless.stage_scan() == nullptr, "Unattached menu context gained scan details");
		// The main menu's owner lends the folder; this one counts its rescans.
		struct FolderOwner final : MenuOwner
		{
			explicit FolderOwner(UserStageFolder& stage_folder) : user_stages(&stage_folder) {}
			UserStageFolder* user_stages;
			int rescans = 0;
			bool detached = false;
			void update_menu_music(float) override {}
			void rescan_stages() override { ++this->rescans; }
			const UserStageScan* stage_scan() const override
			{
				return this->detached ? nullptr : &this->user_stages->latest_scan();
			}
		};
		FolderOwner owner(session);
		MenuContext menu(nullptr, nullptr, nullptr, &owner);
		const int& rescans = owner.rescans;
		require(menu.stage_scan() == &session.latest_scan() && menu.stage_scan()->refused == third.refused && rescans == 0,
			"Reading scan details performed a rescan or lost the session result");
		menu.rescan_stages();
		require(rescans == 1, "Details callback changed the existing explicit rescan boundary");

		write_level(base, folder / "b_arena.json", [](rapidjson::Document& d)
		{
			set_string(d, d, "display_name", "B Arena Fixed");
		});
		const UserStageScan fixed = session.rescan();
		require(fixed.accepted == std::vector<std::string>{ "b_arena" } && fixed.refused.size() == 1 &&
			session.latest_scan().refused == fixed.refused && shipped.levels.get("b_arena")->display_name() == "B Arena Fixed",
			"Fixing a refused stage did not update the retained details and playable definition");
		std::filesystem::remove(folder / "b_arena.json");
		std::filesystem::remove(folder / "broken.json");
		const UserStageScan cleared = session.rescan();
		require(cleared.accepted.empty() && cleared.refused.empty() && menu.stage_scan()->refused.empty() &&
			names(shipped.stages) == manifest, "A clean rescan retained stale refusal details");
		owner.detached = true;
		require(menu.stage_scan() == nullptr, "Detaching scan details left a stale result");
		// The whole list still passes what startup checks.
		validate_shell_content(*fixture.tuning, *fixture.presentation, &fixture.world->render,
			&fixture.world->audio, shipped.levels, shipped.stages, fixture.play_settings);
		std::cout << "PASS a rescan adds a new user stage, rereads an edited one and drops a deleted or broken one, "
			"keeping the shipped stages first\n";
	}

	// REV#2: the format's upper limits (level_format::limit). A stage past one
	// is refused with one line naming the rule, the same reader refuses it as a
	// shipped stage, and a folder past its file limit is read for its first
	// files by name.
	void check_invalid_display_names(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& scratch)
	{
		// F006: blank, whitespace-only, LF and CR multi-line display_name values
		// must be refused by the user-stage scanner (and by read_stage_definition).
		const std::filesystem::path folder = fresh(scratch / "invalid-display-names");
		const rapidjson::Document base = read_document(content / "levels" / "close_quarters.json");
		const std::pair<const char*, const char*> bad_cases[] = {
			{ "empty.json", "" },
			{ "spaces.json", "   " },
			{ "lf_multi.json", "Line One\nLine Two" },
			{ "cr_multi.json", "Line One\rLine Two" },
		};
		for (const auto& [file, value] : bad_cases)
		{
			write_level(base, folder / file, [&](rapidjson::Document& d)
			{
				set_string(d, d, "display_name", value);
			});
		}
		Shipped shipped;
		const UserStageScan result = scan(fixture, content, folder, shipped);
		require(result.accepted.empty() && result.refused.size() == 4,
			"Blank or multi-line display_name values must be refused by load_user_stages");
		for (const auto& [file, value] : bad_cases)
		{
			(void)value;
			require(refused(result, file, "nonblank and single-line"),
				std::string("Missing nonblank/single-line refusal for ") + file);
		}
		std::cout << "PASS invalid display names: blank, whitespace-only, LF and CR multi-line refused\n";
	}

	void check_limits(const Fixture& fixture, const std::filesystem::path& content,
		const std::filesystem::path& scratch)
	{
		namespace limit = level_format::limit;
		const std::filesystem::path folder = fresh(scratch / "limits");
		const rapidjson::Document base = read_document(content / "levels" / "close_quarters.json");
		const std::string stage = acceptance::read_text(content / "levels" / "close_quarters.json");
		// close_quarters' floor: a StructurePaintable with a material and its top face on.
		constexpr rapidjson::SizeType floor_index = 4;
		require(std::string(base["collision_objects"][floor_index]["type"].GetString()) == "StructurePaintable" &&
			base["collision_objects"][floor_index].HasMember("material") &&
			base["collision_objects"][floor_index]["paintable_faces"]["top"].GetBool(),
			"The limits fixture needs close_quarters' paintable floor");

		write_level(base, folder / "wide_bounds.json", [](rapidjson::Document& d)
		{
			// The record's case: a width typed with four extra digits.
			d["level_bounds"]["out_of_bounds"]["width"].SetDouble(60000000.0);
		});
		write_level(base, folder / "wide_object.json", [&](rapidjson::Document& d)
		{
			// Every edge inside the coordinate limit; only the width is over.
			d["collision_objects"][floor_index]["rectangle"]["x"].SetDouble(-limit::max_coordinate + 1000.0);
			d["collision_objects"][floor_index]["rectangle"]["width"].SetDouble(limit::max_object_extent + 500.0);
		});
		write_level(base, folder / "far_object.json", [&](rapidjson::Document& d)
		{
			// An ordinary width a billion units out, where a float's spacing
			// is wider than the terrain outline's step.
			d["collision_objects"][floor_index]["rectangle"]["x"].SetDouble(1.0e9);
		});
		write_level(base, folder / "far_ramp.json", [&](rapidjson::Document& d)
		{
			rapidjson::Value ramp(rapidjson::kObjectType);
			ramp.CopyFrom(d["collision_objects"][0], d.GetAllocator());
			ramp["type"].SetString("StructureRamp");
			ramp["collision_type"].SetString("STRUCTURE_RAMP_RIGHT");
			ramp["material"].SetString("set_square");
			ramp.RemoveMember("rectangle");
			rapidjson::Value triangle(rapidjson::kObjectType);
			triangle.AddMember("x1", 1.0e9, d.GetAllocator()); triangle.AddMember("y1", 5000.0, d.GetAllocator());
			triangle.AddMember("x2", 1.0e9 + 512.0, d.GetAllocator()); triangle.AddMember("y2", 5000.0, d.GetAllocator());
			triangle.AddMember("x3", 1.0e9 + 512.0, d.GetAllocator()); triangle.AddMember("y3", 4800.0, d.GetAllocator());
			ramp.AddMember("triangle", triangle, d.GetAllocator());
			d["collision_objects"].PushBack(ramp, d.GetAllocator());
		});
		const auto decorations = [](rapidjson::Document& d, std::size_t count)
		{
			rapidjson::Value& visuals = d["non_collision_objects"];
			while (visuals.Size() > count) { visuals.PopBack(); }
			while (visuals.Size() < count)
			{
				rapidjson::Value copy(rapidjson::kObjectType);
				copy.CopyFrom(visuals[0], d.GetAllocator());
				visuals.PushBack(copy, d.GetAllocator());
			}
		};
		write_level(base, folder / "many_objects.json",
			[&](rapidjson::Document& d) { decorations(d, limit::max_objects + 1); });
		write_level(base, folder / "most_objects.json",
			[&](rapidjson::Document& d) { decorations(d, limit::max_objects); });
		write_level(base, folder / "long_paint.json", [&](rapidjson::Document& d)
		{
			// One face inside the object limit and past the paint limit.
			const double width = (limit::max_paint_length + limit::max_object_extent) / 2.0;
			require(width > limit::max_paint_length && width < limit::max_object_extent,
				"The paint limit must sit below the object limit for this fixture");
			d["collision_objects"][floor_index]["rectangle"]["x"].SetDouble(-width / 2.0);
			d["collision_objects"][floor_index]["rectangle"]["width"].SetDouble(width);
		});
		require(stage.size() < limit::max_file_bytes, "The shipped stage must be inside the file limit");
		acceptance::write_text(folder / "file_at_limit.json",
			stage + std::string(limit::max_file_bytes - stage.size(), ' '));
		acceptance::write_text(folder / "file_over_limit.json",
			stage + std::string(limit::max_file_bytes + 1 - stage.size(), ' '));

		// A member nothing reads, nested under the root object: the root is
		// one level, so this many arrays reach the limit and one more passes
		// it. The third is far past where the recursive parsers overflow.
		const auto nested = [&stage](std::size_t arrays)
		{
			const std::size_t root = stage.find('{');
			require(root != std::string::npos, "The shipped stage has no root object");
			return stage.substr(0, root + 1) + "\"zz_nested\":" + std::string(arrays, '[') +
				std::string(arrays, ']') + "," + stage.substr(root + 1);
		};
		acceptance::write_text(folder / "nested_at_limit.json", nested(limit::max_nesting - 1));
		acceptance::write_text(folder / "nested_over_limit.json", nested(limit::max_nesting));
		acceptance::write_text(folder / "nested_deep.json", nested(100000));

		Shipped shipped;
		const UserStageScan result = scan(fixture, content, folder, shipped);
		for (const std::string& line : result.refused)
		{
			require(line.rfind("user stage refused: ", 0) == 0 && line.find('\n') == std::string::npos &&
				line.find('\r') == std::string::npos, "A limit refusal must be one refusal line: " + line);
			std::cout << "  " << line << '\n';
		}
		require(result.accepted == std::vector<std::string>{ "file_at_limit", "most_objects", "nested_at_limit" } &&
			result.refused.size() == 9 && shipped.stages.size() == shipped.count + 3,
			"A stage at the file, object and nesting limits must each load, and the nine past a limit must not; got " +
			std::to_string(result.accepted.size()) + " accepted and " + std::to_string(result.refused.size()) + " refused");
		const std::string coordinate = "coordinate limit of +/-" + limit::whole(limit::max_coordinate);
		const std::string extent = "wider or taller than the level format's limit of " + limit::whole(limit::max_bounds_extent);
		require(refused(result, "wide_bounds.json", "level_bounds") && refused(result, "wide_bounds.json", coordinate),
			"Over-wide bounds were not refused naming level_bounds and the limit");
		require(refused(result, "wide_object.json", "collision_objects") && refused(result, "wide_object.json", extent),
			"An over-size object was not refused naming collision_objects and the limit");
		require(refused(result, "far_object.json", "collision_objects") && refused(result, "far_object.json", coordinate),
			"An object far from the origin was not refused naming collision_objects and the limit");
		require(refused(result, "far_ramp.json", "triangle") && refused(result, "far_ramp.json", coordinate),
			"A ramp far from the origin was not refused naming its triangle and the limit");
		require(refused(result, "many_objects.json", "non_collision_objects") &&
			refused(result, "many_objects.json", "holds " + std::to_string(limit::max_objects + 1) + " objects"),
			"Too many objects were not refused naming the array and its count");
		require(refused(result, "long_paint.json", "collision_objects") &&
			refused(result, "long_paint.json", limit::whole(limit::max_paint_length) + " world units of paint"),
			"Too much paintable face was not refused naming the paint limit");
		require(refused(result, "file_over_limit.json", std::to_string(limit::max_file_bytes) + " bytes"),
			"A file one byte over the limit was not refused naming the limit");
		const std::string nesting = "more than " + std::to_string(limit::max_nesting) + " deep";
		require(refused(result, "nested_over_limit.json", nesting) && refused(result, "nested_deep.json", nesting),
			"A file nested past the limit was not refused naming the limit");

		// The manifest's reader (wWinMain's "level" kind): a shipped stage past
		// a limit throws, which fails startup like any content bug. The object
		// and paint limits throw from the content check every stage then gets.
		const LevelObjectBuilder builder(&fixture.world->render, &fixture.play_settings, &fixture.tuning->paint());
		for (const char* name : { "wide_bounds", "many_objects", "file_over_limit", "wide_object", "far_object",
			"far_ramp", "long_paint", "nested_over_limit", "nested_deep" })
		{
			bool thrown = false;
			try
			{
				const StageDefinition definition = read_stage_definition(
					path_to_utf8(folder / (std::string(name) + ".json")), name);
				validate_stage_objects(*fixture.tuning, builder, fixture.world->render, fixture.world->audio,
					*definition.info);
			}
			catch (const std::runtime_error&) { thrown = true; }
			require(thrown, std::string("A shipped stage past a limit did not fail its startup checks: ") + name);
		}

		// One file more than the folder limit: the first by name are read and
		// the last is neither loaded nor refused by name.
		const std::filesystem::path crowded = fresh(scratch / "limits-count");
		acceptance::fill_before_user_stage_limit(crowded, stage);
		acceptance::write_text(crowded / "y-edge.json", stage);
		acceptance::write_text(crowded / "zz-last.JSON", stage);
		Shipped counted;
		const UserStageScan count = scan(fixture, content, crowded, counted);
		const std::size_t files = limit::max_user_stage_files + 1;
		require(count.accepted == std::vector<std::string>{ "Z-FIRST", "y-edge" } &&
			count.refused.size() == limit::max_user_stage_files - 1 && !counted.levels.contains("zz-last"),
			"A folder one file past the limit must load its first and 256th stages, refuse the broken files it read "
			"and leave the 257th file unread");
		require(refused(count, path_to_utf8(crowded), "holds " + std::to_string(files) + " .json files") &&
			refused(count, path_to_utf8(crowded), "first " + std::to_string(limit::max_user_stage_files) + " by file name"),
			"The folder line must give the folder's count and the limit");
		require(std::any_of(count.refused.begin(), count.refused.end(),
			[](const std::string& line) { return line.find("m-1000.JSON") != std::string::npos; }),
			"A malformed file with an uppercase extension must count toward the folder limit");
		require(std::none_of(count.refused.begin(), count.refused.end(),
			[](const std::string& line) { return line.find("zz-last") != std::string::npos; }),
			"The file past the folder limit must not be refused by name");
		std::cout << "PASS format limits: bounds, object size and distance, ramp distance, object count, paint length, "
			"file size and nesting refused with one line each and by the manifest's reader; a stage at the object, file "
			"and nesting limits loads; a folder of " << files << " files is read for its first " << limit::max_user_stage_files << "\n";

		// C27: colliding mover user stages are refused during scan instead of crashing on match start.
		{
			const std::filesystem::path bad_mover = fresh(scratch / "bad-mover-admission");
			rapidjson::Document doc;
			doc.Parse(stage.data(), stage.size());
			require(!doc.HasParseError() && doc.IsObject(), "C27: parse base stage fixture");
			rapidjson::Value blocker(rapidjson::kObjectType);
			blocker.AddMember("type", "Structure", doc.GetAllocator());
			blocker.AddMember("collision_type", "STRUCTURE", doc.GetAllocator());
			blocker.AddMember("sheet_name", "sprite_sheet_1", doc.GetAllocator());
			blocker.AddMember("frame_name", "square_white_4", doc.GetAllocator());
			blocker.AddMember("colour", "808080", doc.GetAllocator());
			rapidjson::Value brect(rapidjson::kObjectType);
			brect.AddMember("x", 900, doc.GetAllocator());
			brect.AddMember("y", 400, doc.GetAllocator());
			brect.AddMember("width", 100, doc.GetAllocator());
			brect.AddMember("height", 200, doc.GetAllocator());
			blocker.AddMember("rectangle", brect, doc.GetAllocator());
			doc["collision_objects"].PushBack(blocker, doc.GetAllocator());

			rapidjson::Value mover(rapidjson::kObjectType);
			mover.AddMember("type", "StructurePaintable", doc.GetAllocator());
			mover.AddMember("collision_type", "STRUCTURE_PAINTABLE", doc.GetAllocator());
			mover.AddMember("sheet_name", "sprite_sheet_1", doc.GetAllocator());
			mover.AddMember("frame_name", "square_white_4", doc.GetAllocator());
			mover.AddMember("colour", "GAINSBORO", doc.GetAllocator());
			rapidjson::Value mrect(rapidjson::kObjectType);
			mrect.AddMember("x", 600, doc.GetAllocator());
			mrect.AddMember("y", 450, doc.GetAllocator());
			mrect.AddMember("width", 200, doc.GetAllocator());
			mrect.AddMember("height", 40, doc.GetAllocator());
			mover.AddMember("rectangle", mrect, doc.GetAllocator());
			rapidjson::Value faces(rapidjson::kObjectType);
			faces.AddMember("left", false, doc.GetAllocator());
			faces.AddMember("top", true, doc.GetAllocator());
			faces.AddMember("right", false, doc.GetAllocator());
			faces.AddMember("bottom", false, doc.GetAllocator());
			mover.AddMember("paintable_faces", faces, doc.GetAllocator());
			rapidjson::Value motion(rapidjson::kObjectType);
			motion.AddMember("type", "horizontal", doc.GetAllocator());
			motion.AddMember("travel_x", 400, doc.GetAllocator());
			motion.AddMember("period", 4.0, doc.GetAllocator());
			motion.AddMember("phase", 0.0, doc.GetAllocator());
			mover.AddMember("motion", motion, doc.GetAllocator());
			doc["collision_objects"].PushBack(mover, doc.GetAllocator());

			acceptance::write_document(doc, bad_mover / "colliding_mover.json");
			Shipped mover_catalog;
			const UserStageScan mover_scan = scan(fixture, content, bad_mover, mover_catalog);
			require(mover_scan.accepted.empty() && !mover_catalog.levels.contains("colliding_mover") &&
				refused(mover_scan, "colliding_mover.json", "moving structure admission"),
				"C27: colliding mover user stage must be refused by scan (got accepted=" +
					std::to_string(mover_scan.accepted.size()) + ", refused=" +
					(mover_scan.refused.empty() ? std::string("<none>") : mover_scan.refused[0]) + ")");
		}
	}

}
