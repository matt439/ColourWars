#pragma once

#include "game/contracts/team_gate_contract.h"
#include "game/objects/player_team.h"
#include <array>

namespace team_signage
{
	// Shared 3x5 bitmap glyphs for team badges on gates and moving platforms.
	inline constexpr std::array<unsigned int, 5> glyph_a{ 2u, 5u, 7u, 5u, 5u };
	inline constexpr std::array<unsigned int, 5> glyph_b{ 6u, 5u, 6u, 5u, 6u };

	constexpr PlayerTeam team_for_leader(team_gate_contract::Leader leader) noexcept
	{
		switch (leader)
		{
		case team_gate_contract::Leader::team_a: return PlayerTeam::a;
		case team_gate_contract::Leader::team_b: return PlayerTeam::b;
		case team_gate_contract::Leader::none:
		default: return PlayerTeam::none;
		}
	}
}
