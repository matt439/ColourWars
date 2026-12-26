#include "game/pch.h"
#include "game/debug/dev_tools.h"

#if COLOURWARS_DEV_TOOLS
#include "engine/app/content_root.h"
#include "engine/core/file_path.h"
#include "engine/render/text_encoding.h"
#include "game/debug/debug_director_impl.h"
#include "game/debug/script/debug_files.h"
#include "game/debug/tune/tune_document.h"
#include "game/debug/tune/tune_scope.h"
#include "game/debug/tune/tune_target.h"
#include "game/config/presentation/presentation.h"
#include "game/save/atomic_file.h"
#include "game/source_paths.h"
#include <cmath>
#include <limits>

// tune, tune.diff, tune.reset, tune.save and tune.find: live edits of the
// numbers, booleans and audited presentation colours, validated by the
// game's own readers. See docs/debug-console.md, "Live tuning".

namespace
{
	// By DebugDirectorImpl::tuning_file and presentation_file.
	constexpr int file_count = DebugDirectorImpl::tune_file_count;
	constexpr const char* file_names[file_count] = { "tuning", "presentation" };

	// Forward slashes throughout, as reload prints its directory.
	std::string shown(const std::filesystem::path& path)
	{
		return labrador::path_to_utf8(path.lexically_normal().generic_wstring());
	}

	// Console quoting and JSON quoting have different escape rules. Encode the
	// supplied value as one string token before the complete Presentation read.
	std::string colour_token(std::string_view value)
	{
		constexpr char hex[] = "0123456789abcdef";
		std::string result = "\"";
		for (const char c : value)
		{
			const unsigned char byte = static_cast<unsigned char>(c);
			if (byte < 0x20)
			{
				result += "\\u00";
				result += hex[byte >> 4];
				result += hex[byte & 0x0f];
				continue;
			}
			if (c == '"' || c == '\\') { result += '\\'; }
			result += c;
		}
		result += '"';
		return result;
	}

	// `tune` completes its path one segment at a time and its value with the
	// words that path accepts.
	class TuneCommand final : public DebugCommand
	{
	public:
		using Paths = std::function<std::vector<std::string>()>;
		using Token = std::function<std::string(const std::string&)>;
		using Body = std::function<DebugStatus(const DebugArgs&, DebugLog&)>;

		TuneCommand(Paths paths, Token token, Body body) :
			DebugCommand("tune", "print or set a number, boolean or audited presentation colour: "
				"tune <path> [value|next|prev|+=x|-=x|toggle] [restart]; colours use a name or RRGGBB/RRGGBBAA",
				{ { "path", false, {} }, { "value", true, {} }, { "restart", true, {} } }),
			paths_(std::move(paths)), token_(std::move(token)), body_(std::move(body))
		{
		}

		std::vector<std::string> completions(const std::vector<std::string>& previous,
			std::string_view partial) const override
		{
			if (previous.empty())
			{
				// Parent of the partial path: up to its last '.' or '['.
				const std::size_t cut = partial.find_last_of(".[");
				const std::string_view parent = cut == std::string_view::npos ?
					std::string_view() : partial.substr(0, cut + 1);
				return tune_children(this->paths_(), parent);
			}
			if (previous.size() == 1)
			{
				const std::string token = this->token_(previous.front());
				if (token == "true" || token == "false")
				{
					return { "on", "off", "toggle" };
				}
				if (!token.empty() && token.front() == '"') { return { "WHITE", "BLACK" }; }
				return token.empty() ? std::vector<std::string>() :
					std::vector<std::string>{ "next", "prev" };
			}
			if (previous.size() == 2)
			{
				return { "restart" };
			}
			return {};
		}

		DebugStatus run(const DebugArgs& args, DebugLog& log) override
		{
			return this->body_(args, log);
		}

	private:
		Paths paths_;
		Token token_;
		Body body_;
	};
}

void DebugDirectorImpl::set_content_directories(std::filesystem::path source,
	std::filesystem::path staged)
{
	this->source_override_ = std::move(source);
	this->staged_override_ = std::move(staged);
	for (std::unique_ptr<TuneDocument>& document : this->tune_docs_)
	{
		document.reset();
	}
	this->tune_load_tried_ = false;
	++this->tune_generation_;
}

std::filesystem::path DebugDirectorImpl::source_content_directory() const
{
	return this->source_override_.empty() ?
		std::filesystem::path(labrador::widen(source_paths::content_directory)) :
		this->source_override_;
}

std::filesystem::path DebugDirectorImpl::staged_content_directory() const
{
	return this->staged_override_.empty() ?
		std::filesystem::path(labrador::widen(labrador::executable_directory())) :
		this->staged_override_;
}

void DebugDirectorImpl::load_tune_documents()
{
	this->tune_load_tried_ = true;
	++this->tune_generation_;
	for (int file = 0; file < file_count; ++file)
	{
		const std::filesystem::path path = this->staged_content_directory() /
			labrador::widen(std::string(file_names[file]) + ".json");
		bool ok = false;
		std::string text = debug_files::read_file(path, ok);
		if (!ok)
		{
			this->log_.warning("tune: cannot read " + shown(path));
			continue;
		}
		try
		{
			this->tune_docs_[static_cast<std::size_t>(file)] =
				std::make_unique<TuneDocument>(file_names[file], std::move(text));
		}
		catch (const std::exception& e)
		{
			this->log_.warning(std::string("tune: ") + e.what());
		}
	}
}

int DebugDirectorImpl::tune_file_index(std::string_view file) const
{
	for (int index = 0; index < file_count; ++index)
	{
		if (file == file_names[index])
		{
			return index;
		}
	}
	return -1;
}

TuneDocument* DebugDirectorImpl::tune_document(std::string_view file)
{
	if (!this->tune_load_tried_)
	{
		this->load_tune_documents();
	}
	const int index = this->tune_file_index(file);
	return index < 0 ? nullptr : this->tune_docs_[static_cast<std::size_t>(index)].get();
}

std::vector<std::string> DebugDirectorImpl::tune_paths()
{
	std::vector<std::string> paths;
	for (const char* file : file_names)
	{
		if (const TuneDocument* document = this->tune_document(file))
		{
			const std::vector<std::string> some = document->prefixed_paths();
			paths.insert(paths.end(), some.begin(), some.end());
		}
	}
	return paths;
}

std::array<int, 3> DebugDirectorImpl::tune_revision()
{
	std::array<int, 3> revision{ 0, -1, -1 };
	static_assert(std::tuple_size_v<decltype(revision)> == 1 + file_count);
	for (std::size_t file = 0; file < static_cast<std::size_t>(file_count); ++file)
	{
		if (const TuneDocument* document = this->tune_document(file_names[file]))
		{
			revision[file + 1] = document->revision();
		}
	}
	// Read after tune_document(), which may have just loaded them.
	revision[0] = this->tune_generation_;
	return revision;
}

std::string DebugDirectorImpl::tune_token(const std::string& path)
{
	const std::size_t dot = path.find('.');
	if (dot == std::string::npos)
	{
		return {};
	}
	const TuneDocument* document = this->tune_document(std::string_view(path).substr(0, dot));
	if (document == nullptr)
	{
		return {};
	}
	const JsonLeaf* leaf = document->find(std::string_view(path).substr(dot + 1));
	return leaf == nullptr ? std::string() : std::string(document->current().token(*leaf));
}

DebugStatus DebugDirectorImpl::tune_validate_and_apply(int file, const std::string& candidate,
	const std::string& edited_path)
{
	TuneDocument& document = *this->tune_docs_[static_cast<std::size_t>(file)];
	const std::string name = file_names[file];

	// Every edit runs the reader and, with an application, the resource checks
	// startup runs on that file; paint also reaches every stage's objects, and
	// the player's size and the speeds its per-step travel is taken from reach
	// every stage's tunnelling bound.
	const bool checks_levels =
		(name == "tuning" &&
			(edited_path.empty() || edited_path.starts_with("paint.") ||
				edited_path.starts_with("player.size.") ||
				edited_path.starts_with("player.max_velocity.") || edited_path.starts_with("player.paint_underfoot.") ||
				edited_path == "player.x_initial_velocity" ||
				edited_path == "player.drop_down_velocity")) ||
		(name == "presentation" &&
			(edited_path.empty() ||
				edited_path.starts_with("figure.slips.band.") ||
				edited_path == "main_menu.weapon_description.max_width"));
	try
	{
		// Parsed in memory under the content file's name, so a rejection
		// names tuning.json or presentation.json and nothing is written.
		this->tune_targets_[static_cast<std::size_t>(file)]->validate(candidate, name + ".json",
			this->data_, checks_levels);
	}
	catch (const std::exception& e)
	{
		return DebugStatus::failure("tune: rejected: " + std::string(e.what()));
	}

	// F9 is a live switch; only an edit of the flag itself replaces it.
	const bool touches_toggle = name == "presentation" && (edited_path.empty() ?
		document.edits().count("movement_feedback.enabled") != 0 :
		edited_path == "movement_feedback.enabled");
	try
	{
		if (edited_path.empty())
		{
			document.rebase(candidate);
		}
		else
		{
			document.commit(candidate, edited_path);
		}
	}
	catch (const std::exception& e)
	{
		return DebugStatus::failure("tune: rejected: " + std::string(e.what()));
	}
	this->tune_targets_[static_cast<std::size_t>(file)]->apply(!touches_toggle);
	return DebugStatus::success();
}

DebugStatus DebugDirectorImpl::tune_value(const std::string& path, const std::optional<std::string>& word_arg,
	bool restart)
{
	const std::size_t dot = path.find('.');
	const int file = dot == std::string::npos ? -1 :
		this->tune_file_index(std::string_view(path).substr(0, dot));
	if (file < 0)
	{
		return DebugStatus::failure("tune: a path starts with tuning. or presentation. "
			"(Tab completes it)");
	}
	TuneDocument* document = this->tune_document(file_names[file]);
	if (document == nullptr)
	{
		return DebugStatus::failure(std::string("tune: ") + file_names[file] +
			".json could not be read at startup");
	}
	const std::string rest = path.substr(dot + 1);
	const JsonLeaf* leaf = document->find(rest);
	if (leaf == nullptr)
	{
		return DebugStatus::failure("tune: no tunable value '" + path + "' (only numbers, booleans "
			"and audited presentation colours; other strings, fonts and absent keys are not tunable; try tune.find)");
	}
	const std::string token(document->current().token(*leaf));
	const TuneScope scope = tune_scope_of(path);
	if (!word_arg)
	{
		const auto edit = document->edits().find(rest);
		return DebugStatus::success(path + " = " + token +
			(edit != document->edits().end() ? "  (file: " + edit->second.baseline_token + ")" :
				std::string()) + "  [" + tune_scope_name(scope) + "]");
	}
	const std::string& word = *word_arg;
	if (word.empty())
	{
		return DebugStatus::failure("tune: value cannot be empty");
	}
	if (const auto refused = this->refuse_while_replaying("tune"))
	{
		return *refused;
	}
	if (this->has_pending_content())
	{
		return DebugStatus::failure("tune: a reload is queued; restart (or leave the match) first");
	}

	std::string next;
	if (leaf->kind == JsonLeaf::Kind::string)
	{
		next = colour_token(word);
	}
	else if (leaf->kind == JsonLeaf::Kind::boolean)
	{
		bool ok = true;
		const bool value = BoolVariable::parse(word, token == "true", ok);
		if (!ok)
		{
			return DebugStatus::failure("tune: " + path + " is on or off (on, off, toggle)");
		}
		next = value ? "true" : "false";
	}
	else
	{
		double current = 0.0;
		if (!DebugArgs::parse_double(token, current))
		{
			return DebugStatus::failure("tune: " + path + " holds '" + token + "', not a number");
		}
		const bool integer = tune_integer_token(token);
		double value = 0.0;
		if (word == "next" || word == "prev")
		{
			const double step = tune_step(current, integer);
			value = word == "next" ? current + step : current - step;
		}
		else if (word.size() > 2 && (word.compare(0, 2, "+=") == 0 || word.compare(0, 2, "-=") == 0))
		{
			double delta = 0.0;
			if (!DebugArgs::parse_double(std::string_view(word).substr(2), delta))
			{
				return DebugStatus::failure("tune: '" + word + "' is not +=number or -=number");
			}
			value = word[0] == '+' ? current + delta : current - delta;
		}
		else if (!DebugArgs::parse_double(word, value))
		{
			return DebugStatus::failure("tune: '" + word + "' is not a number, next, prev, "
				"+=x or -=x");
		}
		const double max_float = static_cast<double>((std::numeric_limits<float>::max)());
		if (!std::isfinite(value) || std::fabs(value) > max_float)
		{
			return DebugStatus::failure("tune: '" + word + "' is outside the finite float range");
		}
		next = tune_format(value, token);
	}
	if (next == token)
	{
		return DebugStatus::success(path + " = " + token + " (unchanged)");
	}

	const DebugStatus applied = this->tune_validate_and_apply(file,
		document->edited(*leaf, next), rest);
	if (!applied.ok)
	{
		return applied;
	}
	std::string message = "tune: " + path + " " + token + " -> " + next + " " +
		tune_scope_note(scope);
	if (restart)
	{
		if (this->match_ != nullptr)
		{
			this->request_.restart = true;
			return DebugStatus::success(message + "; restarting the match", true);
		}
		message += " (no match to restart)";
	}
	return DebugStatus::success(message);
}

DebugStatus DebugDirectorImpl::tune_reset(const std::optional<std::string>& what_arg)
{
	if (const auto refused = this->refuse_while_replaying("tune.reset"))
	{
		return *refused;
	}
	if (this->has_pending_content())
	{
		return DebugStatus::failure("tune.reset: a reload is queued; restart (or leave the match) "
			"first");
	}
	std::vector<int> files;
	std::string path;
	if (what_arg && what_arg->empty())
	{
		return DebugStatus::failure("tune.reset: path cannot be empty");
	}
	const std::string& what = what_arg ? *what_arg : std::string();
	if (what.empty() || what == "all")
	{
		files = { tuning_file, presentation_file };
	}
	else if (this->tune_file_index(what) >= 0)
	{
		files = { this->tune_file_index(what) };
	}
	else
	{
		path = what;
	}

	if (!path.empty())
	{
		const std::size_t dot = path.find('.');
		const int file = dot == std::string::npos ? -1 :
			this->tune_file_index(std::string_view(path).substr(0, dot));
		TuneDocument* document = file < 0 ? nullptr : this->tune_document(file_names[file]);
		const std::string rest = dot == std::string::npos ? std::string() : path.substr(dot + 1);
		if (document == nullptr || document->edits().count(rest) == 0)
		{
			return DebugStatus::failure("tune.reset: '" + path + "' has no live edit (tune.diff "
				"lists them)");
		}
		const std::string was = document->edits().at(rest).current_token;
		const std::string back = document->edits().at(rest).baseline_token;
		const DebugStatus applied = this->tune_validate_and_apply(file,
			document->reverted(rest), rest);
		if (!applied.ok)
		{
			return applied;
		}
		return DebugStatus::success("tune.reset: " + path + " " + was + " -> " + back + " " +
			tune_scope_note(tune_scope_of(path)));
	}

	int reverted = 0;
	for (const int file : files)
	{
		TuneDocument* document = this->tune_document(file_names[file]);
		if (document == nullptr || document->edits().empty())
		{
			continue;
		}
		const int count = static_cast<int>(document->edits().size());
		const DebugStatus applied = this->tune_validate_and_apply(file,
			document->reverted(""), "");
		if (!applied.ok)
		{
			return applied;
		}
		reverted += count;
	}
	return DebugStatus::success(reverted == 0 ? std::string("tune.reset: no edits") :
		"tune.reset: " + std::to_string(reverted) + " value(s) back to the file's");
}

std::vector<std::string> DebugDirectorImpl::tune_diff_lines(const std::string& which)
{
	std::vector<std::string> lines;
	for (int file = 0; file < file_count; ++file)
	{
		if (!which.empty() && which != "all" && which != file_names[file])
		{
			continue;
		}
		const TuneDocument* document = this->tune_document(file_names[file]);
		if (document == nullptr)
		{
			continue;
		}
		for (const auto& [path, edit] : document->edits())
		{
			const std::string full = std::string(file_names[file]) + "." + path;
			lines.push_back(full + "  " + edit.baseline_token + " -> " + edit.current_token +
				"  [" + tune_scope_name(tune_scope_of(full)) + "]");
		}
		if (file == presentation_file)
		{
			const JsonLeaf* flag = document->current().find("movement_feedback.enabled");
			if (flag != nullptr)
			{
				const bool in_file = document->current().token(*flag) == "true";
				if (in_file != this->presentation_->movement_feedback().enabled)
				{
					lines.push_back(std::string("presentation.movement_feedback.enabled  live "
						"toggle (F9) is ") + (in_file ? "off" : "on") + ", not a file edit");
				}
			}
		}
	}
	return lines;
}

DebugStatus DebugDirectorImpl::tune_save(const std::string& which, bool force)
{
	// The save makes the file live, outside any recorded input; and a queued
	// reload would put the texts it read back over the saved values.
	if (const auto refused = this->refuse_while_replaying("tune.save"))
	{
		return *refused;
	}
	if (this->has_pending_content())
	{
		return DebugStatus::failure("tune.save: a reload is queued; restart (or leave the match) "
			"first");
	}
	std::vector<int> files;
	if (which.empty() || which == "all")
	{
		files = { tuning_file, presentation_file };
	}
	else if (this->tune_file_index(which) >= 0)
	{
		files = { this->tune_file_index(which) };
	}
	else
	{
		return DebugStatus::failure("tune.save: tuning, presentation or all");
	}

	std::vector<std::string> done;
	bool failed = false;
	for (const int file : files)
	{
		TuneDocument* document = this->tune_document(file_names[file]);
		if (document == nullptr || document->edits().empty())
		{
			continue;
		}
		const std::string name = std::string(file_names[file]) + ".json";
		const std::filesystem::path source = this->source_content_directory() / labrador::widen(name);
		std::error_code error;
		if (!std::filesystem::is_regular_file(source, error))
		{
			this->log_.error("tune.save: no source tree at " +
				shown(this->source_content_directory()) +
				"; tune.save needs a Debug build made from a checkout");
			failed = true;
			continue;
		}
		bool ok = false;
		const std::string before = debug_files::read_file(source, ok);
		if (!ok)
		{
			this->log_.error("tune.save: cannot read " + shown(source));
			failed = true;
			continue;
		}
		TuneSplice splice;
		try
		{
			splice = document->splice(before, force);
		}
		catch (const std::exception& e)
		{
			this->log_.error(std::string("tune.save: ") + e.what());
			failed = true;
			continue;
		}
		if (!splice.conflicts.empty())
		{
			for (const std::string& conflict : splice.conflicts)
			{
				this->log_.error("tune.save: conflict: " + conflict);
			}
			this->log_.error("tune.save: " + name + " not written; edit it by hand, reload, "
				"or 'tune.save " + file_names[file] + " force' to overwrite those values");
			failed = true;
			continue;
		}
		if (!replace_file_atomically(source, splice.text))
		{
			this->log_.error("tune.save: cannot write " + shown(source));
			failed = true;
			continue;
		}
		// The game's reader on the file as written, and every startup check
		// that reads it (resources and stages), so a save never leaves a file
		// the next launch refuses.
		try
		{
			bool read = false;
			const std::string written = debug_files::read_file(source, read);
			if (!read)
			{
				throw std::runtime_error("cannot read " + shown(source) + " back");
			}
			this->tune_targets_[static_cast<std::size_t>(file)]->validate(
				written, shown(source), this->data_, true);
			this->tune_targets_[static_cast<std::size_t>(file)]->apply(true);
		}
		catch (const std::exception& e)
		{
			const std::string why = std::string("tune.save: the written file did not load (") +
				e.what() + ")";
			if (replace_file_atomically(source, before))
			{
				this->log_.error(why + "; the old bytes are back");
			}
			else
			{
				// Keep the old bytes somewhere a person can find them.
				std::filesystem::path backup = source;
				backup += L".bak";
				const bool kept = replace_file_atomically(backup, before);
				this->log_.error(why + "; putting the old bytes back FAILED, so " + shown(source) +
					" holds the rejected text" + (kept ? "; the old file is in " + shown(backup) :
						std::string("; and they could not be kept beside it either")));
			}
			failed = true;
			continue;
		}
		// A relaunch without a rebuild reads the staged copy: keep it equal,
		// and whole if the write fails.
		const std::filesystem::path staged = this->staged_content_directory() / labrador::widen(name);
		if (!replace_file_atomically(staged, splice.text))
		{
			this->log_.warning("tune.save: could not refresh the staged " +
				shown(staged) + "; the next build copies it");
		}
		document->rebase(splice.text);
		done.push_back(std::to_string(splice.written) + " value(s) written to " +
			shown(source));
	}
	if (done.empty() && !failed)
	{
		return DebugStatus::success("tune.save: no edits to save");
	}
	for (std::size_t i = 0; i + 1 < done.size(); ++i)
	{
		this->log_.info("tune.save: " + done[i]);
	}
	if (failed)
	{
		return DebugStatus::failure(done.empty() ? "tune.save: nothing written" :
			"tune.save: " + done.back() + "; the rest failed");
	}
	return DebugStatus::success("tune.save: " + done.back());
}

void DebugDirectorImpl::register_tune_commands()
{
	using Args = const DebugArgs&;
	DebugRegistry& registry = this->registry_;

	auto tune = std::make_unique<TuneCommand>(
		[this] { return this->tune_paths(); },
		[this](const std::string& path) { return this->tune_token(path); },
		[this](Args args, DebugLog&)
		{
			const bool restart = args.has(2) && args.text(2) == "restart";
			if (args.has(2) && !restart)
			{
				return DebugStatus::failure("tune: the third word may only be restart");
			}
			return this->tune_value(args.text(0),
				args.has(1) ? std::optional<std::string>(args.text(1)) : std::nullopt,
				restart);
		});
	registry.add(std::move(tune), DebugMenuTraits::of("tuning", DebugMenuTraits::Form::hidden));

	const auto files = [] { return std::vector<std::string>{ "all", "tuning", "presentation" }; };

	registry.add_command("tune.diff", "list the live tune edits (and the F9 toggle when it differs)",
		{ { "tuning|presentation", true, files } },
		[this](Args args, DebugLog& log)
		{
			if (args.has(1))
			{
				return DebugStatus::failure("usage: tune.diff [all|tuning|presentation]");
			}
			if (args.has(0) && args.text(0) != "all" && args.text(0) != "tuning" && args.text(0) != "presentation")
			{
				return DebugStatus::failure("tune.diff: expected all, tuning or presentation");
			}
			const std::vector<std::string> lines = this->tune_diff_lines(
				args.has(0) ? args.text(0) : std::string());
			for (const std::string& line : lines)
			{
				log.info("  " + line);
			}
			return DebugStatus::success(lines.empty() ? std::string("tune.diff: no edits") :
				"tune.diff: " + std::to_string(lines.size()) + " line(s)");
		}, DebugMenuTraits::of("tuning", DebugMenuTraits::Form::run));

	registry.add_command("tune.reset", "put live edits back to the file's values: a path, a file, or all",
		{ { "path|tuning|presentation|all", true, [this]
			{
				std::vector<std::string> words = { "all", "tuning", "presentation" };
				for (const char* file : file_names)
				{
					if (const TuneDocument* document = this->tune_document(file))
					{
						for (const auto& edit : document->edits())
						{
							words.push_back(std::string(file) + "." + edit.first);
						}
					}
				}
				return words;
			} } },
		[this](Args args, DebugLog&)
		{
			return this->tune_reset(args.has(0) ? std::optional<std::string>(args.text(0)) : std::nullopt);
		}, DebugMenuTraits::of("tuning", DebugMenuTraits::Form::run));

	registry.add_command("tune.save", "write the live edits into the SOURCE content files (only those tokens), "
		"then reload them; force overwrites values changed on disk",
		{ { "tuning|presentation|all", true, files },
			{ "force", true, [] { return std::vector<std::string>{ "force" }; } } },
		[this](Args args, DebugLog&)
		{
			if (args.has(2))
			{
				return DebugStatus::failure("usage: tune.save [all|tuning|presentation] [force]");
			}
			const auto is_target = [](const std::string& word)
			{
				return word == "all" || word == "tuning" || word == "presentation";
			};
			bool force = false;
			std::string which = "all";
			if (args.has(0) && !args.has(1))
			{
				const std::string& first = args.text(0);
				if (first == "force") { force = true; }
				else if (is_target(first)) { which = first; }
				else { return DebugStatus::failure("usage: tune.save [all|tuning|presentation] [force]"); }
			}
			else if (args.has(0) && args.has(1))
			{
				const std::string& first = args.text(0);
				const std::string& second = args.text(1);
				if (second == "force" && is_target(first)) { which = first; force = true; }
				else if (first == "force" && is_target(second)) { which = second; force = true; }
				else { return DebugStatus::failure("usage: tune.save [all|tuning|presentation] [force]"); }
			}
			return this->tune_save(which, force);
		}, DebugMenuTraits::of("tuning", DebugMenuTraits::Form::run));

	registry.add_command("tune.find", "list tunable paths containing a word",
		{ { "word", false, {} } },
		[this](Args args, DebugLog& log)
		{
			int shown = 0;
			for (const std::string& path : this->tune_paths())
			{
				if (path.find(args.text(0)) != std::string::npos)
				{
					log.info("  " + path + " = " + this->tune_token(path));
					++shown;
				}
			}
			return shown == 0 ? DebugStatus::failure("tune.find: nothing contains '" +
				args.text(0) + "'") : DebugStatus::success(std::to_string(shown) + " path(s)");
		}, DebugMenuTraits::of("tuning", DebugMenuTraits::Form::hidden));
}
#endif
