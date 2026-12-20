#include "game/pch.h"
#include "game/objects/pitch_variation.h"
#include "game/objects/weapons/paint_audio.h"

PaintAudio::PaintAudio(const PaintTuning* tuning, const labrador::AudioResources* audio) :
    colourwars::SoundBankObject(tuning->sound_bank, audio),
    tuning_(tuning)
{
    for (const SoundTuning& sound : tuning->splash_sounds)
    {
        this->splashes_.push_back(this->resolve_wave(sound.name));
    }
    for (size_t i = 0; i < this->impacts_.size(); ++i)
    {
        this->impacts_[i] = this->resolve_wave(tuning->impact_sounds[i].name);
    }
    this->capture_ = this->resolve_wave(tuning->capture_sound.name);
    this->dud_ = this->resolve_wave(tuning->dud_sound.name);
    this->fill_burst_ = this->resolve_wave(tuning->fill.burst_sound.name);
    for (size_t i = 0; i < this->owners_.size(); ++i)
    {
        this->owners_[i].next_splash = i % this->splashes_.size();
    }
}

void PaintAudio::update(float dt)
{
    this->emitting_ = std::isfinite(dt) && dt > 0.0f;
    if (!this->emitting_) { return; }
    for (Owner& owner : this->owners_)
    {
        owner.impact_remaining = std::max(0.0f, owner.impact_remaining - dt);
        owner.capture_remaining = std::max(0.0f, owner.capture_remaining - dt);
    }
}

void PaintAudio::contact(ProjectileType type, int owner, bool painted, bool captured)
{
    if (!this->emitting_) { return; }
    Owner& state = this->owners_[paint_owners::slot_or_fallback(owner)];
    if (state.impact_remaining <= 0.0f)
    {
        if (painted)
        {
            const size_t kind = static_cast<size_t>(type);
            const float impact_pitch = colourwars::deterministic_pitch_offset(
                state.pitch_counter, owner, 0.07f);
            this->play_wave(this->impacts_.at(kind),
                this->tuning_->impact_sounds.at(kind).volume, impact_pitch);
            const size_t variant = state.next_splash;
            const float splash_pitch = colourwars::deterministic_pitch_offset(
                state.pitch_counter, owner + 17, 0.07f);
            this->play_wave(this->splashes_[variant],
                this->tuning_->splash_sounds[variant].volume, splash_pitch);
            state.next_splash = (variant + 1) % this->splashes_.size();
        }
        else
        {
            const float dud_pitch = colourwars::deterministic_pitch_offset(
                state.pitch_counter, owner + 31, 0.06f);
            this->play_wave(this->dud_, this->tuning_->dud_sound.volume, dud_pitch);
        }
        state.impact_remaining = this->tuning_->min_impact_interval;
    }
    // A capture has its own, quieter budget: a friendly repaint cannot consume
    // it, and a prior dud/impact cannot hide a newly changed patch's cue.
    if (painted && captured && state.capture_remaining <= 0.0f)
    {
        const float capture_pitch = colourwars::deterministic_pitch_offset(
            state.pitch_counter, owner + 53, 0.06f);
        this->play_wave(this->capture_, this->tuning_->capture_sound.volume, capture_pitch);
        state.capture_remaining = this->tuning_->min_capture_interval;
    }
}

void PaintAudio::fill_burst()
{
    if (!this->emitting_) { return; }
    this->play_wave(this->fill_burst_, this->tuning_->fill.burst_sound.volume, 0.0f);
}

void PaintAudio::fill_unlock()
{
    if (!this->emitting_) { return; }
    this->play_wave(this->fill_burst_, this->tuning_->fill.burst_sound.volume * 0.45f, 0.25f);
}
