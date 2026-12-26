#include "game/pch.h"
#include "engine/assets/asset_manifest_loader.h"
#include "engine/assets/resource_loader.h"
#include "engine/audio/audio_device.h"
#include "engine/audio/audio_resources.h"
#include "engine/audio/music_stream.h"
#include "engine/core/file_path.h"
#include "scripts/acceptance/support/probe.h"
#include "scripts/acceptance/support/stage_catalog.h"
#include "scripts/acceptance/support/stderr_capture.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace labrador;

namespace
{
	using acceptance::require;

	struct EnvRestore
	{
		const char* name;
		bool had_value = false;
		std::string previous;

		explicit EnvRestore(const char* env_name, const char* value) : name(env_name)
		{
			char* buffer = nullptr;
			size_t len = 0;
			if (_dupenv_s(&buffer, &len, env_name) == 0 && buffer != nullptr)
			{
				this->had_value = true;
				this->previous = buffer;
				std::free(buffer);
			}
			_putenv_s(env_name, value);
		}
		~EnvRestore()
		{
			_putenv_s(this->name, this->had_value ? this->previous.c_str() : "");
		}
	};

	struct TempDir
	{
		std::filesystem::path path;
		explicit TempDir(const std::string& label) :
			path(std::filesystem::temp_directory_path() /
				("ColourWars-" + label + "-" + std::to_string(GetCurrentProcessId())))
		{
			std::error_code ignored;
			std::filesystem::remove_all(this->path, ignored);
			std::filesystem::create_directories(this->path);
		}
		~TempDir()
		{
			std::error_code ignored;
			std::filesystem::remove_all(this->path, ignored);
		}
	};

	template <typename Fn>
	bool throws_open_error(Fn fn)
	{
		try
		{
			fn();
		}
		catch (const std::out_of_range&)
		{
			return true;
		}
		catch (const std::runtime_error&)
		{
			return true;
		}
		return false;
	}
}

int main(int argc, char** argv)
{
	return acceptance::run_probe("music streams", [&]
	{
		require(argc == 2, "Usage: music_streams.exe <staged content directory>");
		const std::filesystem::path content(argv[1]);
		const EnvRestore driver("SDL_AUDIO_DRIVER", "dummy");

		AudioDevice device;

		const auto entries = acceptance::manifest_entries(content, "music", ".ogg");
		require(!entries.empty(), "manifest.json must declare at least one music stream");
		for (const auto& entry : entries)
		{
			const AudioDevice::StreamHandle handle = device.open_music_stream(path_to_utf8(entry.path));
			MusicStream stream(&device, handle);
			stream.set_volume(0.0f);
			stream.play(true, 0.0f);
			device.update();
			require(stream.state() == SoundState::playing, "MusicStream did not enter playing state for " + entry.name);
			stream.pause();
			require(stream.state() == SoundState::paused, "MusicStream did not pause for " + entry.name);
			stream.resume();
			require(stream.state() == SoundState::playing, "MusicStream did not resume for " + entry.name);
			stream.stop();
			require(stream.state() == SoundState::stopped, "MusicStream did not stop for " + entry.name);
		}

		const TempDir temp("music-streams");
		const std::filesystem::path missing = temp.path / "missing.ogg";
		require(throws_open_error([&] { std::ignore = device.open_music_stream(path_to_utf8(missing)); }),
			"Opening a missing .ogg stream must throw");

		const std::filesystem::path corrupt = temp.path / "corrupt.ogg";
		{
			std::ofstream out(corrupt, std::ios::binary);
			out << "not-an-ogg-stream";
		}
		require(throws_open_error([&] { std::ignore = device.open_music_stream(path_to_utf8(corrupt)); }),
			"Opening a corrupt .ogg stream must throw");

		const std::filesystem::path empty_dir = temp.path / "empty_music";
		std::filesystem::create_directories(empty_dir);
		const std::filesystem::path manifest_path = temp.path / "manifest.json";
		{
			std::ofstream out(manifest_path);
			out << "{\"assets\":[{\"kind\":\"music\",\"directory\":\"empty_music/\",\"names\":[\"missing_track\"],\"optional\":true}]}\n";
		}
		AudioResources audio;
		RenderResources render;
		ResourceLoader loader(&render, nullptr, &audio, &device);
		const std::filesystem::path err_file = temp.path / "stderr.log";
		{
			acceptance::StderrCapture capture(err_file);
			loader.load_manifest(read_asset_manifest(path_to_utf8(manifest_path).c_str()));
			capture.finish();
		}
		std::ifstream err_in(err_file);
		const std::string captured((std::istreambuf_iterator<char>(err_in)),
			std::istreambuf_iterator<char>());
		MusicStream* fallback = audio.music("missing_track");
		require(fallback != nullptr, "Optional missing music must install a silent MusicStream");
		require(captured.find("The manifest marks this music optional") != std::string::npos,
			"Optional missing music did not emit its diagnostic");
		fallback->play(true);
		fallback->pause();
		fallback->resume();
		fallback->stop();

		std::cout << "PASS music streams: decoded " << entries.size() <<
			" Ogg Vorbis streams on SDL3 dummy driver, refused missing/corrupt files, and verified optional silent fallback\n";
		return 0;
	});
}
