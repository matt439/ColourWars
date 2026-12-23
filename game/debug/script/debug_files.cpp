#include "game/pch.h"
#include "game/debug/dev_tools.h"

#if COLOURWARS_DEV_TOOLS
#include "game/debug/script/debug_files.h"
#include "game/save/atomic_file.h"
#include <algorithm>
#include <array>
#include <fstream>

namespace debug_files
{
	std::string read_file(const std::filesystem::path& path, std::size_t limit,
		bool& too_big, bool& ok)
	{
		too_big = false;
		ok = false;
		std::ifstream stream(path, std::ios::binary);
		if (!stream.is_open())
		{
			return {};
		}
		std::string text;
		std::array<char, 4096> buffer{};
		while (stream)
		{
			const std::size_t remaining = limit - text.size();
			const std::size_t want = remaining < buffer.size() ? remaining + 1 : buffer.size();
			stream.read(buffer.data(), static_cast<std::streamsize>(want));
			const std::streamsize got = stream.gcount();
			if (got <= 0)
			{
				break;
			}
			const std::size_t count = static_cast<std::size_t>(got);
			if (count > remaining)
			{
				too_big = true;
				return {};
			}
			text.append(buffer.data(), count);
		}
		if (stream.bad() || !stream.eof())
		{
			return {};
		}
		ok = true;
		return text;
	}

	std::string read_file(const std::filesystem::path& path, bool& ok)
	{
		std::ifstream stream(path, std::ios::binary);
		std::string text;
		if (stream)
		{
			text.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
		}
		ok = stream.is_open() && !stream.bad();
		return ok ? text : std::string();
	}

	bool write_file(const std::filesystem::path& path, const std::string& text)
	{
		return replace_file_atomically(path, text);
	}
}
#endif
