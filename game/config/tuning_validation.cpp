#include "game/pch.h"
#include "game/config/tuning.h"
#include "game/config/resource_validation.h"

#include <optional>
#include <vector>
#include <stdexcept>
#include <string>

// GameTuning::validate_resources and validate_match_sounds: the startup checks
// of the parsed tuning against the loaded fonts, frames, animations and sounds.
// The sounds are the two reference lists below, which game/config/sound_groups.cpp
// also walks to put each one in its group.

using namespace labrador;

void GameTuning::validate_resources(const RenderResources& render,
	const AudioResources& audio) const
{
	const ResourceValidation check(this->source_path_, render, audio);
	check.frame("paint.frame", this->paint_.sheet, this->paint_.frame);
	const auto splash = [&](ProjectileType type, const char* key)
	{
		check.animation(std::string("paint.splash.animations.") + key,
			this->paint_.splash_sheet,
			this->paint_.splash_animations[static_cast<size_t>(type)]);
		const SpriteSheet* sheet = render.sprite_sheet(this->paint_.splash_sheet);
		const AnimationStrip& clip = sheet->animation_strip(sheet->resolve_animation_strip(
			this->paint_.splash_animations[static_cast<size_t>(type)]));
		if (clip.looping() || !(clip.frame_time() > 0.0f) || clip.frame_count() <= 0 ||
			!std::isfinite(clip.frame_time() * static_cast<float>(clip.frame_count())))
		{
			throw std::runtime_error(this->source_path_ + ": paint.splash.animations." + key +
				" must be nonlooping with a finite, positive lifetime.");
		}
	};
	for_each_projectile(splash);
	for (const SoundReference& sound : this->sound_references())
	{
		check.sound(sound);
	}

	const auto animation = [&](const char* key, const PlayerAnimationTuning& clip,
		bool action = false)
	{
		const std::string prefix = std::string("player.animations.") + key;
		check.animation(prefix + ".strip", clip.sheet, clip.strip);
		check.animation(prefix + ".paint_strip", clip.sheet, clip.paint_strip);
		check.frame("player.animations.uniform", clip.sheet, clip.uniform_texture);
		const SpriteSheet* sheet = render.sprite_sheet(clip.sheet);
		const AnimationStrip& body = sheet->animation_strip(sheet->resolve_animation_strip(clip.strip));
		const AnimationStrip& paint = sheet->animation_strip(sheet->resolve_animation_strip(clip.paint_strip));
		if (body.frame_count() <= 0 || paint.frame_count() <= 0)
		{
			throw std::runtime_error(this->source_path_ + ": " + prefix +
				" strips must contain at least one frame.");
		}
		const auto& body_size = body.frame_rect(0);
		const auto& paint_size = paint.frame_rect(0);
		if (body.frame_count() != paint.frame_count() || body.frame_time() != paint.frame_time() ||
			body.looping() != paint.looping() || body_size.width != paint_size.width ||
			body_size.height != paint_size.height)
		{
			throw std::runtime_error(this->source_path_ + ": " + prefix +
				".paint_strip must match body frame count, time, looping and dimensions.");
		}
		const float frame_time = clip.frame_time.value_or(body.frame_time());
		if (action && (body.looping() || !std::isfinite(frame_time) || frame_time <= 0.0f ||
			!std::isfinite(frame_time * static_cast<float>(body.frame_count()))))
		{
			throw std::runtime_error(this->source_path_ + ": " + prefix +
				".strip must be a non-looping clip with a finite positive duration.");
		}
	};
	animation("idle", this->player_.idle);
	animation("walk", this->player_.walk);
	animation("running", this->player_.running);
	animation("jumping", this->player_.jumping);
	animation("falling", this->player_.falling);
	animation("takeoff", this->player_.takeoff, true);
	animation("land", this->player_.land, true);
	animation("fire", this->player_.fire, true);
	animation("hurt", this->player_.hurt, true);
	animation("elimination", this->player_.elimination, true);

	const auto weapon = [&](WeaponType type, const char* key)
	{
		const WeaponTuning& entry = this->weapon(type);
		const WeaponDetails& details = entry.details;
		const std::string prefix = std::string("weapons.") + key;
		check.frame(prefix + ".frame", details.sheet_name, details.frame_name);
		if (type == WeaponType::umbrella)
		{
			check.frame(prefix + ".canopy.open_frame", entry.canopy.sheet, entry.canopy.open_frame);
			check.frame(prefix + ".canopy.cracked_frame", entry.canopy.sheet, entry.canopy.cracked_frame);
			check.frame(prefix + ".canopy.shut_frame", entry.canopy.sheet, entry.canopy.shut_frame);
		}
		const std::string paint_name = details.frame_name + "_paint";
		check.frame(prefix + ".frame (paint overlay)", details.sheet_name, paint_name);
		const SpriteSheet* sheet = render.sprite_sheet(details.sheet_name);
		const SpriteFrame& body = sheet->sprite_frame(
			sheet->resolve_sprite_frame(details.frame_name));
		const SpriteFrame& paint = sheet->sprite_frame(
			sheet->resolve_sprite_frame(paint_name));
		if (body.source_rectangle().size() != paint.source_rectangle().size() ||
			body.origin() != paint.origin())
		{
			throw std::runtime_error(this->source_path_ + ": " + prefix +
				" paint overlay must match the base frame dimensions and origin.");
		}
		if (type == WeaponType::sprayer || type == WeaponType::mister)
		{
			const std::string supply_name = details.frame_name + "_supply";
			check.animation(prefix + ".frame (supply strip)", details.sheet_name, supply_name);
			const AnimationStrip& supply = sheet->animation_strip(
				sheet->resolve_animation_strip(supply_name));
			if (supply.frame_count() < 2)
			{
				throw std::runtime_error(this->source_path_ + ": " + prefix +
					" supply strip '" + supply_name + "' needs empty and full levels.");
			}
			bool canvas = body.origin() == labrador::Vector2F::zero;
			for (int level = 0; canvas && level < supply.frame_count(); ++level)
			{
				canvas = supply.frame_rect(level).size() == body.source_rectangle().size();
			}
			if (!canvas)
			{
				throw std::runtime_error(this->source_path_ + ": " + prefix +
					" supply strip '" + supply_name +
					"' levels must retain the body canvas and zero authored origin.");
			}
		}
		// Weapon's debug marker uses the weapon's own sheet as well.
		check.frame(prefix + ".sheet (nozzle marker)", details.sheet_name, "nozzle");
	};
	for_each_tuned_weapon(weapon);

	const auto projectile = [&](ProjectileType type, const char* key)
	{
		const ProjectileDetails& details = this->projectile(type).details;
		check.animation(std::string("projectiles.") + key + ".animation",
			details.sheet_name, details.animation_strip_name);
	};
	for_each_projectile(projectile);

	for_each_sub([&](SubType type, const char* key)
	{
		const SubTuning& entry = this->sub(type);
		const std::string prefix = std::string("subs.") + key;
		check.animation(prefix + ".body.animation",
			entry.body.details.sheet_name, entry.body.details.animation_strip_name);
		check.animation(prefix + ".burst.animation",
			entry.burst.details.sheet_name, entry.burst.details.animation_strip_name);
	});
	check.animation("elimination_burst.drop.animation",
		this->elimination_burst_.drop.details.sheet_name,
		this->elimination_burst_.drop.details.animation_strip_name);
}

void GameTuning::validate_match_sounds(const RenderResources& render,
	const AudioResources& audio, const std::string& bank) const
{
	const ResourceValidation check(this->source_path_, render, audio);
	for (const SoundReference& sound : this->match_sound_references(bank))
	{
		check.sound(sound);
	}
}

std::vector<SoundReference> GameTuning::sound_references() const
{
	std::vector<SoundReference> sounds;
	const auto wave = [&](std::string key, const std::string& bank, const std::string& name)
	{
		sounds.push_back({ std::move(key), bank, name, false });
	};
	const auto effect = [&](std::string key, const std::string& bank, const std::string& name)
	{
		sounds.push_back({ std::move(key), bank, name, true });
	};

	for (size_t i = 0; i < this->paint_.splash_sounds.size(); ++i)
	{
		wave("paint.splash_sounds[" + std::to_string(i) + "].name",
			this->paint_.sound_bank, this->paint_.splash_sounds[i].name);
	}
	wave("paint.capture_sound.name", this->paint_.sound_bank,
		this->paint_.capture_sound.name);
	wave("paint.dud_sound.name", this->paint_.sound_bank,
		this->paint_.dud_sound.name);
	wave("paint.fill.burst_sound.name", this->paint_.sound_bank,
		this->paint_.fill.burst_sound.name);
	const auto impact = [&](ProjectileType type, const char* key)
	{
		wave(std::string("paint.impact_sounds.") + key + ".name",
			this->paint_.sound_bank,
			this->paint_.impact_sounds[static_cast<size_t>(type)].name);
	};
	for_each_projectile(impact);

	wave("player.sounds.damage.name", this->player_.sound_bank,
		this->player_.damage_sound.name);
	wave("player.sounds.death.name", this->player_.sound_bank,
		this->player_.death_sound.name);
	wave("player.sounds.jump.name", this->player_.sound_bank,
		this->player_.jump_sound.name);
	wave("player.sounds.respawn.name", this->player_.sound_bank,
		this->player_.respawn_sound.name);
	wave("player.sounds.hit_confirm.name", this->player_.sound_bank,
		this->player_.hit_confirm_sound.name);
	for (size_t i = 0; i < this->player_.redraw_sounds.size(); ++i)
	{
		effect("player.redraw_sounds[" + std::to_string(i) + "].name",
			this->player_.sound_bank, this->player_.redraw_sounds[i].name);
	}
	const auto movement_choices = [&](const char* key,
		const std::vector<SoundTuning>& choices)
	{
		for (size_t i = 0; i < choices.size(); ++i)
		{
			wave(std::string("player.movement_sounds.") + key + "[" +
				std::to_string(i) + "].name", this->player_.sound_bank, choices[i].name);
		}
	};
	movement_choices("land", this->player_.movement_sounds.land);
	movement_choices("step", this->player_.movement_sounds.step);
	movement_choices("step_painted", this->player_.movement_sounds.step_painted);
	wave("player.movement_sounds.step_enemy.name", this->player_.sound_bank,
		this->player_.movement_sounds.step_enemy.name);
	wave("player.movement_sounds.skid.name", this->player_.sound_bank,
		this->player_.movement_sounds.skid.name);

	const auto weapon = [&](WeaponType type, const char* key)
	{
		const WeaponTuning& entry = this->weapon(type);
		const WeaponDetails& details = entry.details;
		const std::string prefix = std::string("weapons.") + key;
		wave(prefix + ".shoot_sound.name", details.sound_bank_name,
			details.shoot_sound_name);
		if (type == WeaponType::umbrella)
		{
			wave(prefix + ".canopy.open_sound.name", details.sound_bank_name, entry.canopy.open_sound.name);
			wave(prefix + ".canopy.block_sound.name", details.sound_bank_name, entry.canopy.block_sound.name);
			wave(prefix + ".canopy.break_sound.name", details.sound_bank_name, entry.canopy.break_sound.name);
		}
		wave(prefix + ".feedback_sounds.empty.name", details.sound_bank_name,
			entry.feedback_sounds.empty.name);
		wave(prefix + ".feedback_sounds.recovered.name", details.sound_bank_name,
			entry.feedback_sounds.recovered.name);
		const auto feedback_sound = [&](const char* feedback,
			const std::optional<SoundTuning>& sound)
		{
			if (sound.has_value())
			{
				wave(prefix + ".feedback_sounds." + feedback + ".name",
					details.sound_bank_name, sound->name);
			}
		};
		feedback_sound("stop", entry.feedback_sounds.stop);
		feedback_sound("ready", entry.feedback_sounds.ready);
		feedback_sound("lift", entry.feedback_sounds.lift);
		feedback_sound("settle", entry.feedback_sounds.settle);
		feedback_sound("low", entry.feedback_sounds.low);
		if (entry.loop_sounds.present)
		{
			for (size_t index = 0; index < entry.loop_sounds.team_a.size(); ++index)
			{
				effect(prefix + ".loop_sounds.team_a[" + std::to_string(index) + "]",
					details.sound_bank_name, entry.loop_sounds.team_a[index]);
				effect(prefix + ".loop_sounds.team_b[" + std::to_string(index) + "]",
					details.sound_bank_name, entry.loop_sounds.team_b[index]);
			}
		}
	};
	for_each_tuned_weapon(weapon);

	for_each_sub([&](SubType type, const char* key)
	{
		const SubTuning& entry = this->sub(type);
		const std::string prefix = std::string("subs.") + key;
		wave(prefix + ".throw_sound.name", entry.sound_bank, entry.throw_sound.name);
		if (entry.burst_sound.has_value())
		{
			wave(prefix + ".burst_sound.name", entry.sound_bank, entry.burst_sound->name);
		}
		wave(prefix + ".empty_sound.name", entry.sound_bank, entry.empty_sound.name);
	});
	return sounds;
}

std::vector<SoundReference> GameTuning::match_sound_references(const std::string& bank) const
{
	const auto effect = [&](const char* key, const SoundTuning& sound)
	{
		return SoundReference{ key, bank, sound.name, true };
	};
	const auto wave = [&](const char* key, const SoundTuning& sound)
	{
		return SoundReference{ key, bank, sound.name, false };
	};
	return {
		effect("match.sounds.countdown.name", this->match_.countdown_sound),
		effect("match.sounds.go.name", this->match_.go_sound),
		effect("match.sounds.time_up.name", this->match_.time_up_sound),
		effect("match.sounds.last_ten.name", this->match_.last_ten_sound),
		SoundReference{ "match.sounds.hurry_up.name", bank,
			this->match_.hurry_up_sound.name, true, SoundGroupRole::music },
		effect("match.sounds.zoom_out.name", this->match_.zoom_out_sound),
		effect("match.sounds.room_tone.name", this->match_.room_tone_sound),
		wave("match.sounds.hover.name", this->match_.hover_sound),
		wave("match.sounds.click.name", this->match_.click_sound),
		effect("match.sounds.sigh.name", this->match_.sigh_sound),
		effect("match.sounds.chair.name", this->match_.chair_sound),
		effect("match.sounds.glass_in.name", this->match_.glass_in_sound),
		wave("match.sounds.close.name", this->match_.close_sound),
		effect("match.sounds.celebrate.name", this->match_.celebrate_sound),
		effect("match.sounds.slump.name", this->match_.slump_sound),
		effect("match.sounds.colour_in.name", this->match_.colour_in_sound),
		effect("match.sounds.skip.name", this->match_.skip_sound),
		effect("match.sounds.undo.name", this->match_.undo_sound),
	};
}
