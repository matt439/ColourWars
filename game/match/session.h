#pragma once

#include "game/objects/level/level_end_info.h"

struct MenuEndText;
struct MenuResultsText;

// Win ledger for a fixed-roster series. Draws award no win, so best-of counts
// decisive rounds. Restarting an unfinished round leaves the ledger unchanged;
// finish_round is idempotent until next_round.
class Session
{
public:
	explicit Session(int best_of = 1);
	void finish_round(const LevelEndInfo& result);
	void next_round();
	bool is_series() const;
	bool complete() const;
	int round() const;
	// The finished round's winner; none after a draw and before it finishes.
	PlayerTeam round_winner() const;
	int team_a_wins() const;
	int team_b_wins() const;
	std::wstring score_string(const MenuResultsText& text) const;
	std::wstring result_string(const MenuResultsText& text) const;
	std::wstring continue_string(const MenuEndText& text) const;

private:
	int best_of_ = 1;
	int round_ = 1;
	int team_a_wins_ = 0;
	int team_b_wins_ = 0;
	bool round_finished_ = false;
	PlayerTeam round_winner_ = PlayerTeam::none;
};

// The ledger the End menu's continuation plays next: a complete session starts
// afresh at best_of (Play Series Again, Rematch); otherwise the next round of
// the same ledger (Next Round, Replay Draw). Throws while the round is unfinished.
Session next_session(const Session& finished, int best_of);
