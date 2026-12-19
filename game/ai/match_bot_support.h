#pragma once

#include "engine/math/rectanglef.h"
#include <cstdint>
#include <span>

// Current rectangular top supports, separate from upright ramp surfaces.
struct MatchBotSupport
{
	labrador::RectangleF bounds;
	bool one_way = false;
	bool paintable = false;
	// The level object's stable identity, nonzero; zero compares by bounds.
	// A moving support keeps its identity while its bounds change every step.
	std::uint32_t id = 0;
	// A translating support; a bot riding one holds there to paint it.
	bool moving = false;
};

struct MatchBotRamp
{
	labrador::RectangleF bounds;
	bool rises_right = false;
};

inline bool same_support(const MatchBotSupport& a, const MatchBotSupport& b)
{
	if (a.id != 0 || b.id != 0) { return a.id == b.id; }
	return a.bounds == b.bounds;
}

inline bool is_one_way_obstacle(std::span<const MatchBotSupport> supports,
	const labrador::RectangleF& obstacle)
{
	for (const MatchBotSupport& platform : supports)
	{
		if (platform.one_way && obstacle == platform.bounds) { return true; }
	}
	return false;
}
