#pragma once

#include <cstdint>

namespace colourwars
{
	// Deterministic subtle pitch jitter in [-range, +range] for repeated SFX.
	// Uses a local counter and salt rather than std::rand() so replays stay bit-exact.
	inline float deterministic_pitch_offset(std::uint32_t& counter, int salt,
		float range = 0.07f) noexcept
	{
		std::uint32_t hash = (++counter) * 2654435761u ^
			(static_cast<std::uint32_t>(salt) * 747796405u);
		hash ^= hash >> 16;
		hash *= 0x45d9f3bu;
		hash ^= hash >> 16;
		const int step = static_cast<int>(hash % 17u) - 8;
		return (static_cast<float>(step) / 8.0f) * range;
	}
}
