#include "game/pch.h"
#include "game/debug/dev_tools.h"

#if COLOURWARS_DEV_TOOLS
#include "engine/app/application.h"
#include "game/debug/replay/bot_driver.h"
#include "game/debug/debug_director_impl.h"
#include "game/debug/commands/debug_variable.h"
#include "game/debug/replay/replay.h"
#include "game/debug/tune/tune_document.h"
#include "game/input/input_slots.h"
#include "game/config/presentation/presentation.h"
#include "game/objects/weapons/round_shot_shape.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

using namespace labrador;

namespace
{
	std::string device_label(int slot)
	{
		if (input_slots::is_keyboard_and_mouse(slot))
		{
			return "kbm";
		}
		if (input_slots::is_pad(slot))
		{
			return "pad" + std::to_string(slot + 1);
		}
		return "idle";
	}

	std::string controller_label(const MatchSetup& settings, const SeatSetup& player)
	{
		if (player.controller == PlayerController::human)
		{
			return device_label(settings.device_slot(player.num));
		}
		return valid_bot_difficulty(player.difficulty) ?
			std::string("bot ") + bot_difficulty_key(player.difficulty) : std::string("bot unknown");
	}
}

std::vector<std::string> DebugDirectorImpl::status_lines() const
{
	std::vector<std::string> lines;
	const int depth = this->application_ != nullptr ? this->application_->depth() : 0;
	lines.push_back("stack depth " + std::to_string(depth) +
		(this->match_ != nullptr ? ", in a match" : ", in the menus"));
	if (this->application_ != nullptr && this->application_->renderer() != nullptr)
	{
		const RenderDeviceInfo& device = this->application_->renderer()->device_info();
		const char* kind = "unknown";
		switch (device.kind)
		{
		case RenderDeviceKind::hardware: kind = "hardware"; break;
		case RenderDeviceKind::software: kind = "software"; break;
		case RenderDeviceKind::null_device: kind = "null_device"; break;
		}
		lines.push_back("renderer: backend=" + device.backend + " kind=" + kind +
			" vendor=" + std::to_string(device.vendor_id) + " device=" + std::to_string(device.device_id) +
			" name=" + device.device_name);
	}

	if (this->match_ != nullptr)
	{
		const MatchSetup& settings = this->match_->debug_settings();
		lines.push_back("match: stage " + settings.stage() + ", " +
			std::to_string(settings.player_count()) + " player(s)" +
			", best of " + std::to_string(settings.best_of()));
		const std::vector<SeatSetup>& players = settings.player_settings();
		const std::vector<std::string> views = this->match_->debug_status();
		for (std::size_t i = 0; i < players.size(); ++i)
		{
			const std::string bot = this->player_ != nullptr ? std::string("replay") :
				this->bot_driver_ != nullptr ? this->bot_for_seat(static_cast<int>(i), players[i].num,
					players[i].controller == PlayerController::bot) :
				std::string();
			lines.push_back("  P" + std::to_string(i + 1) + " " + controller_label(settings, players[i]) +
				" team " + (players[i].team == PlayerTeam::a ? "a" : "b") + " " +
				MatchPlanner::weapon_name(players[i].weapon) +
				(players[i].handicap != 0 ? " boost " + std::to_string(players[i].handicap) : std::string()) +
				(bot.empty() ? std::string() : " bot " + bot) +
				(i < views.size() ? "  " + views[i] : std::string()));
		}
		lines.push_back("updates " + std::to_string(this->level_updates_) + " since the build" +
			(this->recorder_ != nullptr ? ", recording " + this->recorder_->name() : std::string()) +
			(this->player_ != nullptr ? ", replaying " + this->player_->name() : std::string()));
		// `seed n` with this number builds the round again (HYG#39).
		lines.push_back("round seed " + std::to_string(this->round_seed_));
	}
	lines.push_back(std::string("seed ") + (this->seed_ ? std::to_string(*this->seed_) :
		std::string("off (time)")) + "; bots: dummies " +
		(this->dummy_bot_.empty() ? std::string("off") : this->dummy_bot_) +
		(this->seat_bots_.empty() ? std::string() : ", " + std::to_string(this->seat_bots_.size()) +
			" seat(s) named"));

	lines.push_back("clock: timescale " + NumberVariable::format(this->clock_.timescale()) +
		(this->clock_.paused() ? ", paused (" + std::to_string(this->clock_.pending_steps()) +
			" step(s) pending)" : ", running"));
	lines.push_back(std::string("script.background ") + (this->background_scripts_ ? "on" : "off") +
		(this->background_scripts_ && !this->background_updates_allowed() ? " (window gate closed)" : ""));
	if (round_shot_shape() == RoundShotShape::circle)
	{
		lines.push_back("shots.round circle");
	}
	lines.push_back(std::string("feedback ") +
		(this->presentation_->movement_feedback().enabled ? "on" : "off"));
	std::string overlays;
	for (const auto& [name, on] : { std::pair<const char*, bool>{ "player", this->overlay_player_ },
		{ "collision", this->overlay_collision_ }, { "camera", this->overlay_camera_ },
		{ "paint", this->overlay_paint_ }, { "stations", this->overlay_stations_ } })
	{
		overlays += on ? std::string(overlays.empty() ? "" : " ") + name : "";
	}
	lines.push_back("overlays: " + (overlays.empty() ? std::string("none") : overlays) +
		"; cheats: god " + (this->god_ ? "on" : "off") + ", ammo " +
		(this->infinite_ammo_ ? "inf" : "normal"));
	const std::vector<std::string> stations = this->station_names();
	if (!stations.empty())
	{
		std::string names;
		for (const std::string& station : stations)
		{
			names += " " + station;
		}
		lines.push_back("stations:" + names);
	}
	if (this->pending_goto_)
	{
		lines.push_back("queued: goto " + this->pending_goto_->station + " " +
			std::to_string(this->pending_goto_->seat));
	}
	if (!this->request_.empty())
	{
		lines.push_back("queued: " + this->request_.describe());
	}
	if (this->has_pending_content())
	{
		lines.push_back("queued: reloaded content for the next build");
	}
	if (!this->log_.transcript_path().empty())
	{
		lines.push_back("logfile " + this->log_.transcript_path());
	}
	if (this->scripts_.running())
	{
		lines.push_back("script:");
		for (const std::string& line : this->scripts_.stack_lines(this->wait_context()))
		{
			lines.push_back(line);
		}
	}
	if (this->live_open_)
	{
		lines.push_back("console: live (the keyboard seat is idle)");
	}
	return lines;
}

std::string DebugDirectorImpl::status_strip() const
{
	std::string strip;
	const auto add = [&strip](const std::string& part)
		{
			strip += strip.empty() ? "" : "  ";
			strip += part;
		};
	if (this->clock_.timescale() != 1.0f)
	{
		add("x" + NumberVariable::format(this->clock_.timescale()));
	}
	if (this->clock_.paused())
	{
		add("PAUSED");
	}
	if (this->background_scripts_) { add("BACKGROUND"); }
	if (round_shot_shape() == RoundShotShape::circle) { add("ROUND CIRCLE"); }
	if (!this->presentation_->movement_feedback().enabled)
	{
		add("feedback off");
	}
	if (this->god_)
	{
		add("GOD");
	}
	if (this->infinite_ammo_)
	{
		add("AMMO INF");
	}
	const std::string bots = this->player_ == nullptr ? this->bot_summary() : std::string();
	if (!bots.empty())
	{
		add(bots);
	}
	if (this->recorder_ != nullptr)
	{
		add("REC " + this->recorder_->name() + " " + std::to_string(this->level_updates_));
	}
	else if (this->record_series_ != nullptr)
	{
		// Saved at the end of its round; the End menu's next round carries it on.
		add("REC " + this->record_series_name_ + " next round");
	}
	if (this->player_ != nullptr)
	{
		add("PLAY " + this->replay_label(*this->player_) + (this->player_->finished ?
			std::string(" done (") + (this->player_->matched ? "MATCH" : "DIVERGED") + ")" :
			" " + std::to_string(this->level_updates_) + "/" +
				std::to_string(this->player_->file().updates)));
	}
	{
		int edits = 0;
		for (const auto& document : this->tune_docs_)
		{
			edits += document != nullptr ? static_cast<int>(document->edits().size()) : 0;
		}
		if (edits > 0)
		{
			add("TUNED " + std::to_string(edits));
		}
	}
	std::string overlays;
	for (const auto& [name, on] : { std::pair<const char*, bool>{ "collision", this->overlay_collision_ },
		{ "camera", this->overlay_camera_ }, { "paint", this->overlay_paint_ },
		{ "stations", this->overlay_stations_ }, { "perf", this->overlay_perf_ } })
	{
		overlays += on ? std::string(" ") + name : "";
	}
	if (!overlays.empty())
	{
		add("ovl" + overlays);
	}
	// A script that is waiting says so wherever the strip shows, whatever
	// stalled it (a paused clock, a lost focus, an open console).
	const std::string script = this->scripts_.waiting(this->wait_context());
	if (!script.empty() && !this->capturing_)
	{
		add("SCRIPT " + script);
	}
	return strip;
}

std::vector<std::string> DebugDirectorImpl::paint_lines() const
{
	if (!this->overlay_paint_ || this->match_ == nullptr)
	{
		return {};
	}
	const MatchPaint paint = this->match_->debug_paint();
	const auto percent = [&paint](float area)
		{
			char buffer[16] = {};
			std::snprintf(buffer, sizeof(buffer), "%.1f%%", paint.total > 0.0f ?
				static_cast<double>(area / paint.total * 100.0f) : 0.0);
			return std::string(buffer);
		};
	std::vector<std::string> lines;
	lines.push_back("paint  A " + percent(paint.team_a) + "  B " + percent(paint.team_b) +
		"  free " + percent(std::max(0.0f, paint.total - paint.team_a - paint.team_b)));
	const MatchSetup& settings = this->match_->debug_settings();
	const std::vector<SeatSetup>& players = settings.player_settings();
	std::string seats;
	for (std::size_t i = 0; i < players.size() && i < paint.seats.size(); ++i)
	{
		seats += (seats.empty() ? "" : "   ") + std::string("P") + std::to_string(i + 1) + " " +
			controller_label(settings, players[i]) + " " + percent(paint.seats[i]);
	}
	if (!seats.empty())
	{
		lines.push_back(seats);
	}
	return lines;
}
#endif
