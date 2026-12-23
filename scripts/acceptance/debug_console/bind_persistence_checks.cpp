#include "game/pch.h"
#include "scripts/acceptance/debug_console/fixtures.h"

#if COLOURWARS_DEV_TOOLS
#include "engine/core/file_path.h"
#include "game/debug/input/debug_binds.h"
#include <iostream>

namespace debug_console_acceptance
{
	namespace
	{
		// The only handle opened here belongs to a private acceptance::ScratchDirectory. Permit
		// reads and writes, but keep deletion blocked until this owner releases it.
		class PrivateBindReadLock
		{
		public:
			explicit PrivateBindReadLock(const std::filesystem::path& path) :
				handle_(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
					nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr))
			{
				require(this->handle_ != INVALID_HANDLE_VALUE,
					"DBG#10 could not lock the private binds.cfg against deletion");
			}

			~PrivateBindReadLock()
			{
				if (this->handle_ != INVALID_HANDLE_VALUE) { CloseHandle(this->handle_); }
			}

			void release()
			{
				require(this->handle_ != INVALID_HANDLE_VALUE && CloseHandle(this->handle_) != 0,
					"DBG#10 could not release its private binds.cfg handle");
				this->handle_ = INVALID_HANDLE_VALUE;
			}

			PrivateBindReadLock(const PrivateBindReadLock&) = delete;
			PrivateBindReadLock& operator=(const PrivateBindReadLock&) = delete;

		private:
			HANDLE handle_ = INVALID_HANDLE_VALUE;
		};

		bool has_warning(const DebugLog& log)
		{
			for (const DebugLogLine& line : log.lines())
			{
				if (line.severity == DebugSeverity::warning) { return true; }
			}
			return false;
		}

		void check_default_persistence(GameTuning& tuning, Presentation& presentation,
			bool reset_command)
		{
			acceptance::ScratchDirectory scratch(reset_command ? L"bind_reset_locked" : L"bind_converge_locked");
			const std::filesystem::path file = scratch.root() / L"binds.cfg";
			TestDirector writer(tuning, presentation);
			writer.impl.set_user_directory(scratch.root());
			writer.director.run_launch_arguments({});
			require(writer.impl.execute("bind f12 echo retained-private-override").ok,
				"DBG#10 could not save its private F12 override");
			const DebugBinds saved_table = writer.impl.binds();
			const std::string saved_bytes = read_text(file);
			require(saved_table != DebugBinds::defaults() &&
				saved_bytes.find("bind f12") != std::string::npos,
				"DBG#10 private fixture has no persisted override");

			// Declared after scratch: every exit closes the owned handle before
			// acceptance::ScratchDirectory removes its private files, including a failed assertion.
			PrivateBindReadLock lock(file);
			writer.impl.log().clear();
			const char* command = reset_command ? "binds.reset" : "unbind f12";
			require(writer.impl.execute(command).ok,
				"DBG#10 restoring defaults must still apply to this session");
			require(writer.impl.binds() == DebugBinds::defaults() && read_text(file) == saved_bytes,
				"DBG#10 blocked removal changed the saved bytes or failed to apply current defaults");
			// The first new regression reaches the real reset and the blocked
			// private file before demanding the previously missing warning.
			const std::string expected_warning = "binds: cannot remove " + labrador::path_to_utf8(file) +
				"; the change holds for this session";
			require(log_contains(writer.impl.log(), expected_warning, DebugSeverity::warning),
				"DBG#10 blocked binds.cfg removal did not warn that the change holds for this session");
			{
				TestDirector locked_reload(tuning, presentation);
				locked_reload.impl.set_user_directory(scratch.root());
				locked_reload.director.run_launch_arguments({});
				require(locked_reload.impl.binds() == saved_table && read_text(file) == saved_bytes,
					"DBG#10 a new private session did not retain the still-saved overrides");
			}

			lock.release();
			writer.impl.log().clear();
			require(writer.impl.execute("binds.reset").ok &&
				writer.impl.binds() == DebugBinds::defaults() && !std::filesystem::exists(file) &&
				!has_warning(writer.impl.log()),
				"DBG#10 reset did not remove the private saved overrides cleanly after release");
			{
				TestDirector cleared_reload(tuning, presentation);
				cleared_reload.impl.set_user_directory(scratch.root());
				cleared_reload.director.run_launch_arguments({});
				require(cleared_reload.impl.binds() == DebugBinds::defaults() && !std::filesystem::exists(file),
					"DBG#10 a new private session did not retain the successfully reset defaults");
			}

			writer.impl.log().clear();
			require(writer.impl.execute("binds.reset").ok &&
				writer.impl.binds() == DebugBinds::defaults() && !std::filesystem::exists(file) &&
				!has_warning(writer.impl.log()),
				"DBG#10 an already absent binds.cfg produced a removal warning");
		}
	}

	void check_bind_persistence_failures(GameTuning& tuning, Presentation& presentation)
	{
		check_default_persistence(tuning, presentation, true);
		check_default_persistence(tuning, presentation, false);
		// F062/F063: exclusive read locks and oversize files surface errors
		// instead of silently parsing as empty text or clobbering user files.
		class PrivateExclusiveLock
		{
		public:
			explicit PrivateExclusiveLock(const std::filesystem::path& path) :
				handle_(CreateFileW(path.c_str(), GENERIC_READ, 0,
					nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr))
			{
				require(this->handle_ != INVALID_HANDLE_VALUE,
					"F062/F063 could not exclusively lock private scratch file");
			}
			~PrivateExclusiveLock()
			{
				if (this->handle_ != INVALID_HANDLE_VALUE) { CloseHandle(this->handle_); }
			}
			void release()
			{
				require(this->handle_ != INVALID_HANDLE_VALUE && CloseHandle(this->handle_) != 0,
					"F062/F063 could not release exclusive scratch lock");
				this->handle_ = INVALID_HANDLE_VALUE;
			}
			PrivateExclusiveLock(const PrivateExclusiveLock&) = delete;
			PrivateExclusiveLock& operator=(const PrivateExclusiveLock&) = delete;
		private:
			HANDLE handle_ = INVALID_HANDLE_VALUE;
		};
		{
			acceptance::ScratchDirectory scratch(L"debug_files_locked");
			const std::filesystem::path binds = scratch.root() / L"binds.cfg";
			const std::filesystem::path history = scratch.root() / L"history.txt";
			const std::filesystem::path autoexec = scratch.root() / L"autoexec.cfg";
			const std::filesystem::path script = scratch.root() / L"locked.cfg";
			const std::string saved_binds = "bind f12 echo retained\n";
			const std::string saved_history = "old-history\n";
			write_text(binds, saved_binds);
			write_text(history, saved_history);
			write_text(autoexec, "echo autoexec-ran\n");
			write_text(script, "echo script-ran\n");
			PrivateExclusiveLock lock_binds(binds);
			PrivateExclusiveLock lock_history(history);
			PrivateExclusiveLock lock_autoexec(autoexec);
			PrivateExclusiveLock lock_script(script);
			TestDirector locked(tuning, presentation);
			locked.impl.set_user_directory(scratch.root());
			locked.impl.set_script_directories({ scratch.root() });
			locked.director.run_launch_arguments({});
			require(log_contains(locked.impl.log(), "binds: cannot read", DebugSeverity::warning) &&
				!log_contains(locked.impl.log(), "0 change(s)", DebugSeverity::info) &&
				!std::filesystem::exists(scratch.root() / L"binds.cfg.bad"),
				"F062: locked binds.cfg warns, never logs 0 change(s), and is not renamed");
			require(log_contains(locked.impl.log(), "history: cannot read", DebugSeverity::warning),
				"F063: locked history.txt logs a read warning");
			require(log_contains(locked.impl.log(), "autoexec: could not read", DebugSeverity::error),
				"F063: locked autoexec.cfg logs a read error");
			require(locked.impl.execute("bind f12 echo in-memory").ok,
				"F062: session bind succeeds without overwriting unreadable binds.cfg");
			locked.impl.submit_console_line("echo history-guard");
			const DebugStatus exec_status = locked.impl.execute("exec locked");
			require(!exec_status.ok && exec_status.message.find("exec: cannot read") != std::string::npos,
				"F063: locked exec script fails with cannot read instead of 0 statement(s)");
			lock_binds.release();
			lock_history.release();
			lock_autoexec.release();
			lock_script.release();
			require(read_text(binds) == saved_binds && read_text(history) == saved_history,
				"F062/F063: locked binds.cfg and history.txt bytes remained untouched");
		}
		{
			acceptance::ScratchDirectory scratch(L"history_oversize");
			const std::filesystem::path history = scratch.root() / L"history.txt";
			const std::string big(1024u * 1024u + 16u, 'a');
			write_text(history, big);
			TestDirector oversize(tuning, presentation);
			oversize.impl.set_user_directory(scratch.root());
			oversize.director.run_launch_arguments({});
			require(log_contains(oversize.impl.log(), "history: history.txt is too large", DebugSeverity::warning),
				"F063: oversize history.txt warns");
			oversize.impl.submit_console_line("echo must-not-overwrite");
			require(read_text(history).size() == big.size(),
				"F063: oversize history.txt was not overwritten");
		}
		std::cout << "PASS binds persistence: private locked reset and unbind-to-defaults warn, "
			"apply current defaults and preserve saved overrides; release/retry removes the file, "
			"fresh sessions reload the expected table, absent files do not warn; locked/oversize "
			"binds/history/autoexec/script files report errors and preserve bytes.\n";
	}
}
#endif
