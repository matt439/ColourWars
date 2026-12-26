#include "game/pch.h"
#include "game/config/sound_groups.h"
#include "game/config/environment.h"

#include <map>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using namespace labrador;

namespace
{
	const char* const music_group = "music";
	const char* const sfx_group = "sfx";
	const char* const muted_group = "muted";

	bool muted_flag = false;

	SoundGroupHandle group(AudioResources& audio, const char* name)
	{
		try
		{
			return audio.resolve_sound_group(name);
		}
		catch (const std::out_of_range&)
		{
			return audio.add_sound_group(name);
		}
	}

	void append_stage_sounds(std::vector<SoundReference>& sounds, const GameTuning& tuning,
		const LevelLoadedInfo& info, const Stage& stage)
	{
		const std::string bank = info.sound_bank_name();
		const std::vector<SoundReference> match = tuning.match_sound_references(bank);
		sounds.insert(sounds.end(), match.begin(), match.end());
		const std::string where = (stage.user ? "user stage " : "levels/") +
			stage.name + ".json: sound.";
		if (info.has_music())
		{
			sounds.push_back({ where + "music_name", bank, info.music_name(), true,
				SoundGroupRole::music });
		}
		if (info.has_end_sting())
		{
			sounds.push_back({ where + "end_sting_name", bank, info.end_sting_name(), true,
				SoundGroupRole::music });
		}
	}

	std::vector<SoundReference> content_sounds(const GameTuning& tuning,
		const Presentation& presentation, const Registry<LevelLoadedInfo>& level_infos,
		const StageList& stages)
	{
		std::vector<SoundReference> sounds = tuning.sound_references();
		const std::vector<SoundReference> menu = presentation.sound_references();
		sounds.insert(sounds.end(), menu.begin(), menu.end());
		for (const Stage& stage : stages)
		{
			append_stage_sounds(sounds, tuning, *level_infos.get(stage.name), stage);
		}
		return sounds;
	}

	// Membership is per wave or effect, not per play, so one sound cannot be
	// music in one place and an effect in another - and the volume preview
	// stays outside the SFX group only while nothing else names its wave.
	void check_one_group_each(const std::vector<SoundReference>& sounds)
	{
		std::map<std::tuple<std::string, std::string, bool>, const SoundReference*> seen;
		for (const SoundReference& sound : sounds)
		{
			const auto [at, added] = seen.try_emplace(
				std::make_tuple(sound.bank, sound.name, sound.effect), &sound);
			if (!added && at->second->group != sound.group)
			{
				throw std::runtime_error(sound.key + " and " + at->second->key + " both name " +
					(sound.effect ? "effect '" : "wave '") + sound.name +
					"', but play it under different volume settings; give one its own sound.");
			}
		}
	}

	void throw_sound_conflict(const SoundReference& sound, const std::string& existing_key)
	{
		throw std::runtime_error(sound.key + " and " + existing_key + " both name " +
			(sound.effect ? "effect '" : "wave '") + sound.name +
			"', but play it under different volume settings; give one its own sound.");
	}
}

sound_groups::ConflictChecker::ConflictChecker(const GameTuning& tuning,
	const Presentation& presentation, const Registry<LevelLoadedInfo>& level_infos,
	const StageList& stages)
{
	for (const SoundReference& sound : content_sounds(tuning, presentation, level_infos, stages))
	{
		const auto [at, added] = this->seen_.try_emplace(
			std::make_tuple(sound.bank, sound.name, sound.effect),
			Entry{ sound.key, sound.group });
		if (!added && at->second.group != sound.group)
		{
			throw_sound_conflict(sound, at->second.key);
		}
	}
}

void sound_groups::ConflictChecker::check(const GameTuning& tuning,
	const LevelLoadedInfo& candidate, const Stage& stage) const
{
	std::vector<SoundReference> sounds;
	append_stage_sounds(sounds, tuning, candidate, stage);
	std::map<SoundKey, Entry> batch;
	for (const SoundReference& sound : sounds)
	{
		const SoundKey key = std::make_tuple(sound.bank, sound.name, sound.effect);
		if (const auto existing = this->seen_.find(key); existing != this->seen_.end())
		{
			if (existing->second.group != sound.group)
			{
				throw_sound_conflict(sound, existing->second.key);
			}
			continue;
		}
		const auto [at, added] = batch.try_emplace(key, Entry{ sound.key, sound.group });
		if (!added && at->second.group != sound.group)
		{
			throw_sound_conflict(sound, at->second.key);
		}
	}
}

void sound_groups::ConflictChecker::add(const GameTuning& tuning,
	const LevelLoadedInfo& candidate, const Stage& stage)
{
	std::vector<SoundReference> sounds;
	append_stage_sounds(sounds, tuning, candidate, stage);
	for (const SoundReference& sound : sounds)
	{
		const auto [at, added] = this->seen_.try_emplace(
			std::make_tuple(sound.bank, sound.name, sound.effect),
			Entry{ sound.key, sound.group });
		if (!added && at->second.group != sound.group)
		{
			throw_sound_conflict(sound, at->second.key);
		}
	}
}

void sound_groups::check_candidate(const GameTuning& tuning, const Presentation& presentation,
	const Registry<LevelLoadedInfo>& level_infos, const StageList& stages,
	const LevelLoadedInfo& candidate, const Stage& stage)
{
	const ConflictChecker checker(tuning, presentation, level_infos, stages);
	checker.check(tuning, candidate, stage);
}

void sound_groups::assign(AudioResources& audio, const GameTuning& tuning,
	const Presentation& presentation, const Registry<LevelLoadedInfo>& level_infos,
	const StageList& stages)
{
	const std::vector<SoundReference> sounds =
		content_sounds(tuning, presentation, level_infos, stages);
	check_one_group_each(sounds);

	const SoundGroupHandle music = group(audio, music_group);
	const SoundGroupHandle sfx = group(audio, sfx_group);
	// Only a muted process adds the third group, so an unmuted one keeps the
	// preview in no group at all, exactly as the Controls page expects.
	const bool silence_rest = muted_flag;
	const SoundGroupHandle rest = silence_rest ? group(audio, muted_group) : SoundGroupHandle{};
	if (silence_rest) { audio.set_group_volume(rest, 0.0f); }
	for (const SoundReference& sound : sounds)
	{
		if (sound.group == SoundGroupRole::none && !silence_rest) { continue; }
		const SoundGroupHandle into = sound.group == SoundGroupRole::music ? music :
			sound.group == SoundGroupRole::sfx ? sfx : rest;
		if (sound.group == SoundGroupRole::music)
		{
			MusicStream* stream = nullptr;
			try { stream = audio.music(sound.name); }
			catch (const std::out_of_range&) {}
			if (stream != nullptr)
			{
				stream->set_group(into);
				continue;
			}
		}
		SoundBank* bank = audio.sound_bank(sound.bank);
		if (sound.effect)
		{
			bank->set_effect_group(bank->resolve_effect(sound.name), into);
		}
		else
		{
			bank->set_wave_group(bank->resolve_wave(sound.name), into);
		}
	}
}

void sound_groups::apply(AudioResources& audio, const PlaySettings& settings)
{
	audio.set_group_volume(audio.resolve_sound_group(music_group),
		muted_flag ? 0.0f : settings.music_gain());
	audio.set_group_volume(audio.resolve_sound_group(sfx_group),
		muted_flag ? 0.0f : settings.sfx_gain());
}

void sound_groups::set_muted(bool muted)
{
	muted_flag = muted;
}

bool sound_groups::muted()
{
	return muted_flag;
}

bool sound_groups::muted_by_environment()
{
	const std::string text = environment_variable("COLOURWARS_MUTE");
	return !text.empty() && text != "0";
}
