#include "game/pch.h"
#include "game/objects/level/level_end_info.h"
#include "game/config/presentation/presentation_menu_text.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <string>
using namespace labrador;

namespace
{
	// One decimal place, truncated rather than rounded, independent of LC_NUMERIC.
	std::string one_decimal_ascii(float percentage)
	{
		if (!std::isfinite(percentage)) { return "0.0"; }
		char buffer[64]{};
		const auto formatted = std::to_chars(buffer, buffer + sizeof(buffer),
			static_cast<double>(percentage), std::chars_format::fixed, 6);
		if (formatted.ec != std::errc{}) { return "0.0"; }
		std::string result(buffer, formatted.ptr);
		const size_t decimal_point = result.find('.');
		if (decimal_point != std::string::npos)
		{
			result = result.substr(0, decimal_point + 2);
		}
		return result;
	}

	std::wstring one_decimal(float percentage)
	{
		const std::string ascii = one_decimal_ascii(percentage);
		return std::wstring(ascii.begin(), ascii.end());
	}
}

std::wstring percentage_text(float percentage)
{
	return one_decimal(percentage) + L"%";
}

int percentage_tenths(float percentage)
{
	if (!std::isfinite(percentage)) { return 0; }
	std::string digits = one_decimal_ascii(percentage);
	const size_t decimal_point = digits.find('.');
	if (decimal_point != std::string::npos)
	{
		digits.erase(decimal_point, 1);
	}
	else
	{
		digits += '0';
	}
	long long parsed = 0;
	const auto result = std::from_chars(digits.data(), digits.data() + digits.size(), parsed);
	if (result.ec == std::errc::result_out_of_range)
	{
		return percentage < 0.0f ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
	}
	if (result.ec != std::errc{} || result.ptr != digits.data() + digits.size())
	{
		return 0;
	}
	return static_cast<int>(std::clamp<long long>(
		parsed, std::numeric_limits<int>::min(), std::numeric_limits<int>::max()));
}

PlayerTeam LevelEndInfo::winning_team() const
{
	if (this->team_a_area > this->team_b_area)
	{
		return PlayerTeam::a;
	}
	else if (this->team_b_area > this->team_a_area)
	{
		return PlayerTeam::b;
	}
	return PlayerTeam::none;
}

bool LevelEndInfo::one_team_only() const
{
	return this->team_a_played != this->team_b_played;
}

float LevelEndInfo::coverage_ratio() const
{
	if (this->total_area <= 0.0f)
	{
		return 0.0f;
	}
	return (this->team_a_area + this->team_b_area) / this->total_area;
}

float LevelEndInfo::team_a_ratio() const
{
	// With one team, show arena coverage; a share of painted area alone
	// would be 100% regardless of how little was painted.
	if (this->one_team_only())
	{
		return this->team_a_played ? this->coverage_ratio() : 0.0f;
	}

	if (this->team_a_area == 0.0f && this->team_b_area == 0.0f)
	{
		return 0.5f;
	}
	return this->team_a_area / (this->team_a_area + this->team_b_area);
}
float LevelEndInfo::team_b_ratio() const
{
	if (this->one_team_only())
	{
		return this->team_b_played ? this->coverage_ratio() : 0.0f;
	}

	if (this->team_a_area == 0.0f && this->team_b_area == 0.0f)
	{
		return 0.5f;
	}
	return this->team_b_area / (this->team_a_area + this->team_b_area);
}
float LevelEndInfo::team_a_percentage() const
{
	return 100.0f * this->team_a_ratio();
}
float LevelEndInfo::team_b_percentage() const
{
	return 100.0f * this->team_b_ratio();
}
// Label each team explicitly rather than relying on bar position or colour.
std::wstring LevelEndInfo::team_a_percentage_string(const MenuResultsText& text) const
{
	return text.team_a_percentage_line(percentage_text(this->team_a_percentage()));
}
std::wstring LevelEndInfo::team_b_percentage_string(const MenuResultsText& text) const
{
	return text.team_b_percentage_line(percentage_text(this->team_b_percentage()));
}
std::wstring LevelEndInfo::winning_team_string(const MenuResultsText& text) const
{
	// A single-team match reports coverage without declaring a winner.
	if (this->one_team_only())
	{
		return text.solo_coverage_line(percentage_text(100.0f * this->coverage_ratio()));
	}

	PlayerTeam winning = this->winning_team();
	if (winning == PlayerTeam::a)
	{
		return text.competitive_team_a_wins;
	}
	else if (winning == PlayerTeam::b)
	{
		return text.competitive_team_b_wins;
	}
	else if (winning == PlayerTeam::none)
	{
		return text.competitive_draw;
	}
	throw std::logic_error("LevelEndInfo has no text for winning team " +
		std::to_string(static_cast<int>(winning)));
}

std::wstring LevelEndInfo::player_percentage_string(int slot) const
{
	// Invalid or unattributed owners have no per-player credit.
	if (slot < 0 || static_cast<size_t>(slot) >= this->player_areas.size())
	{
		return percentage_text(0.0f);
	}
	return percentage_text(this->total_area > 0.0f ?
		100.0f * this->player_areas.at(static_cast<size_t>(slot)) / this->total_area : 0.0f);
}

std::vector<std::optional<MatchAward>> LevelEndInfo::awards(const std::vector<int>& owners) const
{
	std::vector<std::optional<MatchAward>> result(owners.size());
	if (owners.size() < 2)
	{
		return result;
	}
	const auto tally = [this](MatchAward award, int owner) -> double
	{
		if (owner < 0 || owner >= paint_owners::count)
		{
			return 0.0;
		}
		const auto index = static_cast<size_t>(owner);
		switch (award)
		{
		case MatchAward::paint_laid:
			return this->laid_areas[index];
		case MatchAward::recaptured:
			return this->recaptured_areas[index];
		case MatchAward::airtime:
			return this->longest_airtimes[index];
		case MatchAward::splats:
			return static_cast<double>(this->splats[index]);
		}
		return 0.0;
	};
	for (int a = 0; a < match_award_count; ++a)
	{
		const auto award = static_cast<MatchAward>(a);
		double best = 0.0;
		for (const int owner : owners)
		{
			best = std::max(best, tally(award, owner));
		}
		if (!(best > 0.0))
		{
			continue;
		}
		for (size_t row = 0; row < owners.size(); ++row)
		{
			if (!result[row].has_value() && tally(award, owners[row]) == best)
			{
				result[row] = award;
			}
		}
	}
	return result;
}
