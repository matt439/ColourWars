#include "game/pch.h"
#include "game/match/round_tape.h"
#include "game/objects/level/level.h"

void RoundTape::start(unsigned int seed, const MatchSetup& settings)
{
	this->clear();
	this->seed_ = seed;
	this->settings_ = settings;
	this->started_ = true;
}

void RoundTape::clear()
{
	*this = RoundTape();
}

void RoundTape::spoil()
{
	this->spoiled_ = true;
	// Nothing reads a spoiled tape again; release outer capacities as well so
	// a long round's buffers do not wait for the next build.
	std::vector<std::vector<PlayerInputData>>().swap(this->seats_);
	std::vector<float>().swap(this->dts_);
	std::vector<Gap>().swap(this->gaps_);
	this->next_gap_ = 0;
}

void RoundTape::set_cheats(bool damage_immune, bool infinite_ammo)
{
	if (damage_immune == this->damage_immune_ && infinite_ammo == this->infinite_ammo_) { return; }
	if (!this->seats_.empty()) { this->spoil(); return; }
	this->damage_immune_ = damage_immune;
	this->infinite_ammo_ = infinite_ammo;
}

bool RoundTape::playable() const
{
	return this->started_ && !this->spoiled_ && !this->seats_.empty();
}

bool offers_watch_replay(const RoundTape& tape, const Level& on_screen)
{
	return tape.playable() && !on_screen.practice();
}

int RoundTape::steps() const
{
	return static_cast<int>(this->seats_.size());
}

const std::vector<PlayerInputData>& RoundTape::seats(int step) const
{
	return this->seats_.at(static_cast<std::size_t>(step));
}

float RoundTape::dt(int step) const
{
	return this->dts_.at(static_cast<std::size_t>(step));
}

int RoundTape::step_before_end(float seconds) const
{
	// A millisecond's tolerance, so eight seconds of 1/60 s float steps is
	// 480 steps however the sum rounds.
	const double wanted = static_cast<double>(seconds) - 0.001;
	double total = 0.0;
	int step = this->steps();
	while (step > 0 && total < wanted)
	{
		--step;
		total += static_cast<double>(this->dts_[static_cast<std::size_t>(step)]);
	}
	return step;
}

void RoundTape::record_step(const std::vector<PlayerInputData>& seats, float dt)
{
	if (!this->started_ || this->spoiled_) { return; }
	// Bound recording length to prevent unbounded growth (4 hours at 60 Hz).
	constexpr std::size_t max_recorded_steps = 4u * 60u * 60u * 60u;
	if (this->seats_.size() >= max_recorded_steps) { this->spoil(); return; }
	this->seats_.push_back(seats);
	this->dts_.push_back(dt);
}

void RoundTape::record_suspend()
{
	if (!this->started_ || this->spoiled_) { return; }
	constexpr std::size_t max_recorded_gaps = 65536u;
	if (this->gaps_.size() >= max_recorded_gaps) { this->spoil(); return; }
	this->gaps_.push_back({ this->steps(), false, {} });
}

void RoundTape::record_resume(const std::vector<PlayerInputData>& seats)
{
	if (!this->started_ || this->spoiled_) { return; }
	constexpr std::size_t max_recorded_gaps = 65536u;
	if (this->gaps_.size() >= max_recorded_gaps) { this->spoil(); return; }
	this->gaps_.push_back({ this->steps(), true, seats });
}

void RoundTape::apply_gaps(Level& level, int step) const
{
	if (this->next_gap_ >= this->gaps_.size() || this->gaps_[this->next_gap_].step > step)
	{
		this->next_gap_ = 0;
	}
	while (this->next_gap_ < this->gaps_.size() && this->gaps_[this->next_gap_].step < step)
	{
		++this->next_gap_;
	}
	while (this->next_gap_ < this->gaps_.size() && this->gaps_[this->next_gap_].step == step)
	{
		apply_gap(level, this->gaps_[this->next_gap_]);
		++this->next_gap_;
	}
}

void RoundTape::apply_gap(Level& level, const Gap& gap)
{
	if (gap.resume)
	{
		level.prepare_resume(gap.seats);
	}
	else
	{
		// Its jump buffers only: the replay's voices are not paused.
		level.interrupt_players();
	}
}

RoundTapeRecorder::RoundTapeRecorder(RoundTape* tape) : tape_(tape)
{
	if (this->tape_ == nullptr)
	{
		throw std::invalid_argument("RoundTapeRecorder requires a non-null tape.");
	}
}

void RoundTapeRecorder::prepare(SeatInputFilter* next, float dt)
{
	this->next_ = next;
	this->dt_ = dt;
}

void RoundTapeRecorder::filter_seats(std::vector<PlayerInputData>& seats, const Level& level)
{
	if (this->next_ != nullptr) { this->next_->filter_seats(seats, level); }
	this->tape_->record_step(seats, this->dt_);
}

bool RoundTapeRecorder::replaces_bot_inputs() const
{
	return this->next_ != nullptr && this->next_->replaces_bot_inputs();
}

RoundTapePlayer::RoundTapePlayer(const RoundTape* tape, int first) : tape_(tape), step_(first)
{
	if (this->tape_ == nullptr)
	{
		throw std::invalid_argument("RoundTapePlayer requires a non-null tape.");
	}
	if (this->step_ < 0)
	{
		throw std::invalid_argument("RoundTapePlayer requires a non-negative starting step.");
	}
}

void RoundTapePlayer::filter_seats(std::vector<PlayerInputData>& seats, const Level& /*level*/)
{
	if (this->finished()) { return; }
	const std::vector<PlayerInputData>& recorded = this->tape_->seats(this->step_);
	if (recorded.size() == seats.size()) { seats = recorded; }
	++this->step_;
}

bool RoundTapePlayer::finished() const
{
	return this->step_ < 0 || this->step_ >= this->tape_->steps();
}
