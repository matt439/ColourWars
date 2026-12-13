"""Render the editable ColourWars music scores.

Requires Python 3.11+, NumPy and SciPy. Run from any working directory.
Legacy acoustic tracks use only pitched/trimmed CC0 recordings named in
sources.json; high-energy arcade tracks ("engine": "groove") layer those
retained CC0 recordings with deterministic Python DSP drums, bass and leads.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
import sys
from functools import lru_cache
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, resample_poly, sosfilt

ROOT = Path(__file__).resolve().parent
RATE = 44100

# Shared authoring helpers; the game build does not import Python.
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "scripts/audio"))
from wave_writer import write_wave
from audio_pipeline import MAX_PEAK
PITCHES = {"C": 0, "C#": 1, "D": 2, "D#": 3, "E": 4, "F": 5,
           "F#": 6, "G": 7, "G#": 8, "A": 9, "A#": 10, "B": 11}


def midi(note: str) -> int:
    match = re.fullmatch(r"([A-G]#?)(-?\d+)", note)
    if not match:
        raise ValueError(f"Invalid scientific pitch: {note}")
    return 12 * (int(match[2]) + 1) + PITCHES[match[1]]


def midi_to_hz(note_num: int) -> float:
    return 440.0 * (2.0 ** ((note_num - 69) / 12.0))


def read_sample(path: Path) -> np.ndarray:
    rate, raw = wavfile.read(path)
    scale = float(2 ** (np.iinfo(raw.dtype).bits - 1))
    data = raw.astype(np.float64) / scale
    if data.ndim == 2:
        data = data.mean(axis=1)
    data -= np.mean(data)
    peak = float(np.max(np.abs(data)))
    # Trim the pre-attack microphone noise, not the instrument's attack.
    indices = np.flatnonzero(np.abs(data) > peak * 0.004)
    first = max(0, int(indices[0]) - round(rate * 0.001))
    data = data[first:]
    if rate != RATE:
        divisor = math.gcd(rate, RATE)
        data = resample_poly(data, RATE // divisor, rate // divisor)
    # A short de-click and normalized source level make velocities comparable.
    fade = min(44, len(data))
    data[:fade] *= np.linspace(0, 1, fade)
    data /= max(np.max(np.abs(data)), 1e-12)
    return data.astype(np.float32)


def bank() -> dict:
    result = {"uke": {}, "piano": {}, "percussion": {}}
    for path in sorted((ROOT / "sources/ukulele/samples").glob("*.wav")):
        if path.stem in ("body-tap", "chuck"):
            name = path.stem.replace("-", "_")
            result["percussion"][name] = (read_sample(path), f"music.ukulele.{name}")
        else:
            result["uke"][midi(path.stem)] = (read_sample(path), f"music.ukulele.{path.stem}")
    for path in sorted((ROOT / "sources/vcsl").glob("Upright*.wav")):
        name = path.stem.split("_")[2]
        # VCSL uses C3=middle C. Our score consistently uses scientific C4.
        result["piano"][midi(name) + 12] = (read_sample(path), f"music.vcsl.piano_{name}")
    percussion = {
        "cajon_low_1": "Cajon_hit1_mp_rr1.wav", "cajon_low_2": "Cajon_hit1_mp_rr2.wav",
        "cajon_high_1": "Cajon_hit2_mp_rr1.wav", "cajon_high_2": "Cajon_hit2_mp_rr2.wav",
        "clap_1": "Clap_rr1.wav", "clap_2": "Clap_rr2.wav", "clap_3": "Clap_rr3.wav",
        "shaker_down_1": "Mid_ShakerDouble_Down_rr1.wav", "shaker_down_2": "Mid_ShakerDouble_Down_rr2.wav",
        "shaker_up_1": "Mid_ShakerDouble_Up_rr1.wav", "shaker_up_2": "Mid_ShakerDouble_Up_rr2.wav",
        "bongo_1": "BongoH_Hit1_v2_rr1_Mid.wav", "bongo_2": "BongoH_Hit1_v2_rr2_Mid.wav",
        "claves": "Claves1_Hit_v1_rr1_Mid.wav",
    }
    for name, filename in percussion.items():
        result["percussion"][name] = (read_sample(ROOT / "sources/vcsl" / filename), f"music.vcsl.{name}")
    return result


BANK: dict = {}


@lru_cache(maxsize=1024)
def pitched(instrument: str, note: int, length_frames: int) -> tuple[np.ndarray, str]:
    candidates = BANK[instrument]
    base = min(candidates, key=lambda candidate: abs(candidate - note))
    data, source_id = candidates[base]
    ratio = 2 ** ((note - base) / 12)
    positions = np.arange(0, len(data), ratio)
    rendered = np.interp(positions, np.arange(len(data)), data).astype(np.float32)
    # Note-off emulates a hand damping the string/key; no artificial sustain.
    release = round((0.12 if instrument == "uke" else 0.22) * RATE)
    n = min(len(rendered), length_frames + release)
    rendered = rendered[:n].copy()
    if n > length_frames:
        rendered[length_frames:] *= np.linspace(1, 0, n - length_frames) ** 1.8
    fade = min(128, len(rendered))
    rendered[-fade:] *= np.linspace(1, 0, fade)
    return rendered, source_id


# ---------------------------------------------------------------------------
# Deterministic DSP Groove Engine (for high-energy arcade/hurry/victory tracks)
# ---------------------------------------------------------------------------

def _one_pole_lp(sig: np.ndarray, cutoff_hz: float) -> np.ndarray:
    sos = butter(2, min(cutoff_hz, RATE * 0.44), btype="lowpass", fs=RATE, output="sos")
    return sosfilt(sos, sig)


def _bandpass(sig: np.ndarray, lo: float, hi: float) -> np.ndarray:
    sos = butter(2, [max(20.0, lo), min(hi, RATE * 0.44)], btype="bandpass", fs=RATE, output="sos")
    return sosfilt(sos, sig)


def _highpass(sig: np.ndarray, cutoff: float) -> np.ndarray:
    sos = butter(2, max(20.0, cutoff), btype="highpass", fs=RATE, output="sos")
    return sosfilt(sos, sig)


@lru_cache(maxsize=64)
def synth_drum(kind: str, variant: int = 0) -> np.ndarray:
    kind_seed = sum((i + 1) * ord(ch) for i, ch in enumerate(kind))
    rng = np.random.default_rng(1000 + kind_seed + variant * 31)
    if kind == "kick":
        n = round(0.24 * RATE)
        t = np.arange(n, dtype=np.float64) / RATE
        # Punchy analog-style kick: fast pitch drop 168 -> 47 Hz + harmonic warmth + crisp click.
        f0, f1, tau = 168.0, 47.0, 0.022
        phase = 2.0 * math.pi * (f1 * t + (f0 - f1) * tau * (1.0 - np.exp(-t / tau)))
        body = (np.sin(phase) + 0.35 * np.exp(-t / 0.03) * np.sin(2.0 * phase)) * np.exp(-t / 0.088)
        click = rng.standard_normal(n) * np.exp(-t / 0.004)
        click = _bandpass(click, 1400, 5200) * 0.55
        sig = np.tanh((body + click) * 1.9) / math.tanh(1.9)
        att = round(0.0012 * RATE)
        sig[:att] *= np.linspace(0, 1, att)
        sig[-220:] *= np.linspace(1, 0, 220) ** 2
        return (sig / max(np.max(np.abs(sig)), 1e-12)).astype(np.float32)
    if kind in ("snare", "snare_ghost"):
        ghost = kind == "snare_ghost"
        n = round((0.085 if ghost else 0.19) * RATE)
        t = np.arange(n, dtype=np.float64) / RATE
        f0, f1, tau = (235.0, 165.0, 0.015) if ghost else (225.0, 148.0, 0.018)
        phase = 2.0 * math.pi * (f1 * t + (f0 - f1) * tau * (1.0 - np.exp(-t / tau)))
        tone = np.sin(phase) * np.exp(-t / (0.028 if ghost else 0.055))
        wires = _bandpass(rng.standard_normal(n), 1300, 8200) * np.exp(-t / (0.026 if ghost else 0.068))
        snap = _highpass(rng.standard_normal(n), 3200) * np.exp(-t / 0.010)
        sig = (0.58 * tone + 0.92 * wires + 0.45 * snap)
        sig = np.tanh(sig * (1.4 if ghost else 2.0)) / math.tanh(1.4 if ghost else 2.0)
        sig[-180:] *= np.linspace(1, 0, 180) ** 2
        return (sig / max(np.max(np.abs(sig)), 1e-12)).astype(np.float32)
    if kind in ("hat_c", "hat_o"):
        is_open = kind == "hat_o"
        n = round((0.26 if is_open else 0.058) * RATE)
        t = np.arange(n, dtype=np.float64) / RATE
        noise = _highpass(rng.standard_normal(n), 6200)
        metal = sum(np.sin(2.0 * math.pi * f * t + rng.uniform(0, 6.28))
                    for f in (3420, 4890, 6170, 7740, 9380)) * 0.16
        env = np.exp(-t / (0.095 if is_open else 0.016))
        sig = _highpass(noise + metal, 5400) * env
        att = round(0.0008 * RATE)
        sig[:att] *= np.linspace(0, 1, att)
        sig[-180:] *= np.linspace(1, 0, 180) ** 2
        return (sig / max(np.max(np.abs(sig)), 1e-12)).astype(np.float32)
    if kind == "crash":
        n = round(1.05 * RATE)
        t = np.arange(n, dtype=np.float64) / RATE
        noise = _bandpass(rng.standard_normal(n), 2800, 13500)
        metal = sum(np.sin(2.0 * math.pi * f * t + rng.uniform(0, 6.28))
                    for f in (2310, 3190, 4510, 5840, 7390, 9120)) * 0.11
        env = np.exp(-t / 0.34)
        att = round(0.004 * RATE)
        env[:att] *= np.linspace(0, 1, att)
        sig = (noise + metal) * env
        sig[-600:] *= np.linspace(1, 0, 600) ** 2
        return (sig / max(np.max(np.abs(sig)), 1e-12)).astype(np.float32)
    if kind in ("tom_hi", "tom_mid", "tom_lo"):
        f_map = {"tom_hi": (255.0, 168.0), "tom_mid": (190.0, 124.0), "tom_lo": (142.0, 84.0)}
        f0, f1 = f_map[kind]
        n = round(0.22 * RATE)
        t = np.arange(n, dtype=np.float64) / RATE
        tau = 0.032
        phase = 2.0 * math.pi * (f1 * t + (f0 - f1) * tau * (1.0 - np.exp(-t / tau)))
        sig = (np.sin(phase) + 0.32 * np.sin(2.0 * phase) * np.exp(-t / 0.04)) * np.exp(-t / 0.075)
        sig += _bandpass(rng.standard_normal(n), 900, 3500) * np.exp(-t / 0.006) * 0.28
        sig = np.tanh(sig * 1.7) / math.tanh(1.7)
        sig[-200:] *= np.linspace(1, 0, 200) ** 2
        return (sig / max(np.max(np.abs(sig)), 1e-12)).astype(np.float32)
    raise ValueError(f"Unknown synth drum: {kind}")


@lru_cache(maxsize=2048)
def synth_bass(note_num: int, length_frames: int, style: str = "funk") -> np.ndarray:
    """Warm, punchy slap/pick electric-synth bass with dynamic lowpass pluck."""
    freq = midi_to_hz(note_num)
    release = round(0.055 * RATE)
    n = length_frames + release
    t = np.arange(n, dtype=np.float64) / RATE
    # Rich band-limited saw+sub stack.
    sig = np.zeros(n, dtype=np.float64)
    # Strong fundamental sub + harmonics with dynamic pluck envelope.
    max_h = min(14, int((RATE * 0.42) / max(freq, 20.0)))
    pluck_tau = 0.055 if style == "funk" else 0.075
    pluck_env = np.exp(-t / pluck_tau)
    for h in range(1, max_h + 1):
        base_amp = (1.0 / (h ** 1.05))
        if h == 1:
            amp = 1.15
        elif h == 2:
            amp = 0.62 + 0.25 * pluck_env
        elif h == 3:
            amp = 0.34 + 0.32 * pluck_env
        else:
            # Higher harmonics brighten the pick/slap attack then roll off cleanly.
            amp = base_amp * (0.12 + (1.35 if style == "punk" else 1.05) * (pluck_env ** (0.7 + h * 0.14)))
        sig += amp * np.sin(2.0 * math.pi * freq * h * t)
    # Tight pick attack transient.
    env = np.exp(-t / (0.65 if style == "funk" else 0.95))
    att = min(round(0.003 * RATE), n)
    env[:att] *= np.linspace(0, 1, att)
    if n > length_frames:
        env[length_frames:] *= np.linspace(1, 0, n - length_frames) ** 1.8
    sig *= env
    sig = _one_pole_lp(sig, 2400 if style == "punk" else 1900)
    drive = 1.95 if style == "punk" else 1.55
    sig = np.tanh(sig * drive * 0.55)
    sig -= np.mean(sig)
    fade = min(96, n)
    sig[-fade:] *= np.linspace(1, 0, fade)
    return (sig / max(np.max(np.abs(sig)), 1e-12)).astype(np.float32)


@lru_cache(maxsize=2048)
def synth_lead(note_num: int, length_frames: int, voice: str = "arcade") -> np.ndarray:
    """Warm, detuned retro-modern arcade/brass-pop lead with musical vibrato."""
    freq = midi_to_hz(note_num)
    release = round((0.09 if voice != "stab" else 0.12) * RATE)
    n = length_frames + release
    t = np.arange(n, dtype=np.float64) / RATE
    # Subtle delayed vibrato on sustained notes so melodies sing instead of beeping.
    vib_depth = 0.0045 if voice == "arcade" else (0.0055 if voice == "whistle" else 0.0018)
    vib_delay = np.clip((t - 0.11) / 0.14, 0.0, 1.0)
    vib_phase = 2.0 * math.pi * freq * (t + (vib_depth / (2.0 * math.pi * 5.6)) * vib_delay * (1.0 - np.cos(2.0 * math.pi * 5.6 * t)))
    # Slight pitch scoop (quarter semitone upward in 18ms) on lead attack for organic feel.
    scoop = -0.015 * np.exp(-t / 0.016) if voice in ("arcade", "whistle") else 0.0
    detune_ratio = 2.0 ** (6.0 / 1200.0) if voice != "whistle" else 2.0 ** (3.0 / 1200.0)
    p1 = vib_phase * (1.0 + scoop)
    p2 = vib_phase * detune_ratio * (1.0 + scoop)
    max_h = min(10, int((RATE * 0.42) / max(freq, 40.0)))
    bright = np.exp(-t / (0.09 if voice == "stab" else 0.18))
    sig = np.zeros(n, dtype=np.float64)
    if voice == "whistle":
        # Sunny playful synth-flute/toy-organ tone for Results victory groove.
        for h, a in ((1, 1.0), (2, 0.36), (3, 0.16), (4, 0.06)):
            if freq * h < RATE * 0.44:
                sig += a * (0.65 * np.sin(h * p1) + 0.35 * np.sin(h * p2)) * (0.45 + 0.55 * bright ** (h * 0.4))
    elif voice == "stab":
        # Warm funky brass/organ chord stab.
        for h in range(1, min(max_h, 8) + 1):
            amp = (1.0 / (h ** 0.95)) * (0.35 + 0.65 * (bright ** (0.4 + h * 0.18)))
            sig += amp * (0.55 * np.sin(h * p1) + 0.45 * np.sin(h * p2))
    else:
        # Warm punchy Paint-arcade pulse/saw lead (Splatoon/Mario Kart energy, studio-warm highs).
        for h in range(1, max_h + 1):
            # Emphasize odd harmonics (square-ish punch) with warm even harmonics (saw glow).
            w = 1.0 if h % 2 == 1 else 0.62
            amp = (w / (h ** 1.15)) * (0.28 + 0.72 * (bright ** (0.35 + h * 0.16)))
            sig += amp * (0.55 * np.sin(h * p1) + 0.45 * np.sin(h * p2))
    att = min(round((0.008 if voice == "whistle" else 0.004) * RATE), n)
    env = np.ones(n, dtype=np.float64)
    env[:att] = np.linspace(0, 1, att)
    if voice == "stab":
        env *= np.exp(-t / 0.24)
    else:
        env *= 0.72 + 0.28 * np.exp(-t / 0.22)
    if n > length_frames:
        env[length_frames:] *= np.linspace(1, 0, n - length_frames) ** 1.7
    sig = _one_pole_lp(sig * env, 3300 if voice == "arcade" else (3200 if voice == "stab" else 3100))
    sig = np.tanh(sig * 0.95)
    sig -= np.mean(sig)
    fade = min(96, n)
    sig[-fade:] *= np.linspace(1, 0, fade)
    return (sig / max(np.max(np.abs(sig)), 1e-12)).astype(np.float32)


class Session:
    def __init__(self, frames: int, loop: bool, seed: int, beat_seconds: float):
        self.audio = np.zeros((frames, 2), dtype=np.float32)
        self.loop = loop
        self.rng = np.random.default_rng(seed)
        self.beat = beat_seconds
        self.events = []
        self.sources = set()

    def add(self, data: np.ndarray, time: float, gain: float, pan: float, source: str,
            role: str, note: str | None = None):
        start = round(time * RATE)
        pan_gains = np.array([math.cos((pan + 1) * math.pi / 4),
                              math.sin((pan + 1) * math.pi / 4)], dtype=np.float32)
        sample = data[:, None] * (gain * pan_gains[None, :])
        if self.loop:
            # Wrap full decays across the seam. No fade-out/fade-in gap in music.
            cursor = 0
            while cursor < len(sample):
                offset = (start + cursor) % len(self.audio)
                count = min(len(sample) - cursor, len(self.audio) - offset)
                self.audio[offset:offset + count] += sample[cursor:cursor + count]
                cursor += count
        else:
            offset = max(0, start)
            count = min(len(sample) - max(0, -start), len(self.audio) - offset)
            if count > 0:
                self.audio[offset:offset + count] += sample[max(0, -start):max(0, -start) + count]
        if source:
            self.sources.add(source)
        self.events.append({"frame": start, "role": role, "note": note,
                            "gain": round(gain, 5), "pan": pan, "source_id": source or "dsp.synth"})

    def note(self, instrument: str, note: str, beat: float, length: float,
             gain: float, pan: float = 0, human: bool = True, role: str = "melody"):
        data, source = pitched(instrument, midi(note), round(length * self.beat * RATE))
        # Keep the opening attack at zero; all later variations remain deterministic.
        jitter = self.rng.uniform(-0.009, 0.009) if human and beat > 0 else 0
        velocity = self.rng.uniform(0.92, 1.06) if human else 1
        self.add(data, beat * self.beat + jitter, gain * velocity, pan, source, role, note)

    def hit(self, instrument: str, beat: float, gain: float, pan: float = 0):
        data, source = BANK["percussion"][instrument]
        jitter = self.rng.uniform(-0.007, 0.007) if beat > 0 else 0
        self.add(data, beat * self.beat + jitter, gain * self.rng.uniform(0.88, 1.08),
                 pan, source, "percussion")


def _swing_beat(beat: float, swing: float) -> float:
    """Apply subtle 16th-note funk/arcade pocket to off-16ths without delaying beat 0."""
    if swing <= 0.0 or beat <= 0.0:
        return beat
    frac = beat - math.floor(beat * 2.0) / 2.0  # position within an 8th note [0, 0.5)
    if abs(frac - 0.25) < 0.02:
        return beat + swing
    return beat


def _add_to_bus(bus: np.ndarray, data: np.ndarray, time_s: float, gain: float, pan: float):
    start = round(time_s * RATE)
    pan_gains = np.array([math.cos((pan + 1.0) * math.pi / 4.0),
                          math.sin((pan + 1.0) * math.pi / 4.0)], dtype=np.float64)
    sample = data.astype(np.float64)[:, None] * (gain * pan_gains[None, :])
    n = len(bus)
    cursor = 0
    while cursor < len(sample):
        offset = (start + cursor) % n
        count = min(len(sample) - cursor, n - offset)
        bus[offset:offset + count] += sample[cursor:cursor + count]
        cursor += count


def _groove_drums(drums: np.ndarray, kick_frames: list[int], session: Session,
                  bar: int, style: str, intensity: float, is_section_start: bool,
                  is_turnaround: bool, is_buildup: bool, swing: float):
    beat_s = session.beat
    start = bar * 4.0
    rr = bar % 2 + 1
    rng = session.rng

    def add_drum(kind: str, b: float, gain: float, pan: float = 0.0, v: int = 0):
        sb = _swing_beat(b, swing)
        t = sb * beat_s
        if b > 0:
            t += rng.uniform(-0.0025, 0.0025)
        vel = rng.uniform(0.94, 1.05) if b > 0 else 1.0
        _add_to_bus(drums, synth_drum(kind, v), t, gain * vel, pan)
        if kind == "kick":
            kick_frames.append(round(t * RATE) % len(drums))

    def add_cc0(name: str, b: float, gain: float, pan: float = 0.0):
        sb = _swing_beat(b, swing)
        t = sb * beat_s
        if b > 0:
            t += rng.uniform(-0.003, 0.003)
        data, src = BANK["percussion"][name]
        _add_to_bus(drums, data, t, gain, pan)
        session.sources.add(src)
        session.events.append({"frame": round(t * RATE), "role": "percussion", "note": name,
                               "gain": round(gain, 5), "pan": pan, "source_id": src})

    if is_section_start:
        add_drum("crash", start, 0.28 * max(intensity, 0.8), 0.25)

    if style == "arcade":
        # Punchy Splatoon/funk-punk groove!
        if is_buildup:
            # 4-bar breakdown-to-chorus riser!
            for q in range(4):
                add_drum("kick", start + q, 0.54 * intensity, 0.0)
                add_cc0(f"cajon_low_{rr}", start + q, 0.16 * intensity, 0.0)
            if bar % 4 == 3:
                # Rapid snare + tom roll into the big drop!
                for idx, off in enumerate((0.0, 0.5, 1.0, 1.5, 2.0, 2.25, 2.5, 2.75, 3.0, 3.25, 3.5, 3.75)):
                    g = (0.28 + idx * 0.025) * intensity
                    add_drum("snare" if idx < 8 else ("tom_hi" if idx < 10 else "tom_mid"),
                             start + off, g, -0.15 + idx * 0.03)
                return
        # Kicks: driving syncopated funk-punk pocket
        kick_pat = [0.0, 1.75, 2.5] if bar % 2 == 0 else [0.0, 0.75, 2.0, 2.75]
        if intensity >= 0.95:
            kick_pat = [0.0, 1.5, 2.0, 2.75, 3.5] if bar % 2 == 0 else [0.0, 0.75, 2.0, 2.5, 3.5]
        for kb in kick_pat:
            add_drum("kick", start + kb, 0.62 * intensity, 0.0)
            add_cc0(f"cajon_low_{rr}", start + kb, 0.14 * intensity, 0.04)
        # Cracking backbeat snare + CC0 cajon/clap stack
        for sb in (1.0, 3.0):
            add_drum("snare", start + sb, 0.52 * intensity, -0.05)
            add_cc0(f"cajon_high_{rr}", start + sb, 0.16 * intensity, 0.08)
            if intensity >= 0.85:
                add_cc0("clap_1", start + sb, 0.15 * intensity, -0.35)
                add_cc0("clap_2", start + sb + 0.015, 0.14 * intensity, 0.35)
        # Funk ghost snares
        for gb in (0.75, 2.25, 3.75):
            if intensity >= 0.75:
                add_drum("snare_ghost", start + gb, 0.16 * intensity, -0.08)
        # Driving hi-hats & shakers
        for step in range(8):
            hb = start + step * 0.5
            if step in (3, 7) and intensity >= 0.85:
                add_drum("hat_o", hb, 0.18 * intensity, 0.32)
            else:
                acc = 1.0 if step % 2 == 0 else 0.65
                add_drum("hat_c", hb, 0.19 * acc * intensity, 0.30, v=step % 2)
            add_cc0(f"shaker_{'down' if step % 2 == 0 else 'up'}_{rr}", hb, 0.055 * intensity, -0.38)
        if intensity >= 0.95:
            for off in (0.25, 1.25, 2.25, 3.25):
                add_drum("hat_c", start + off, 0.10 * intensity, 0.34, v=1)
        # Crisp tom/snare turnaround fill on bar 7 of every 8-bar phrase
        if is_turnaround:
            add_drum("snare", start + 2.5, 0.44 * intensity, -0.1)
            add_drum("tom_hi", start + 3.0, 0.48 * intensity, -0.22)
            add_drum("tom_mid", start + 3.25, 0.50 * intensity, 0.0)
            add_drum("tom_lo", start + 3.5, 0.54 * intensity, 0.22)
            add_drum("snare", start + 3.75, 0.52 * intensity, -0.05)
            add_cc0("bongo_1", start + 3.0, 0.14 * intensity, -0.25)
            add_cc0("bongo_2", start + 3.5, 0.15 * intensity, 0.25)

    elif style == "hurry":
        # Electrified 166 BPM skate-punk / Splatoon "Now or Never!" sprint!
        # Double-time skate-punk beat: K-S-KK-S!
        kick_pat = [0.0, 1.5, 2.0, 2.5] if bar % 2 == 0 else [0.0, 0.5, 2.0, 2.5, 3.5]
        for kb in kick_pat:
            add_drum("kick", start + kb, 0.66 * intensity, 0.0)
            add_cc0(f"cajon_low_{rr}", start + kb, 0.13 * intensity, 0.0)
        snare_pat = [1.0, 3.0] if intensity < 1.05 else [1.0, 2.75, 3.0]
        for sb in snare_pat:
            add_drum("snare", start + sb, 0.56 * intensity, -0.05)
            add_cc0(f"cajon_high_{rr}", start + sb, 0.17 * intensity, 0.08)
            add_cc0("clap_1", start + sb, 0.16 * intensity, -0.36)
            add_cc0("clap_3", start + sb + 0.014, 0.15 * intensity, 0.36)
        # Relentless driving 8th-note hats + urgent offbeat open hats + claves pulse!
        for step in range(8):
            hb = start + step * 0.5
            is_o = (step % 2 == 1 and intensity >= 0.95)
            add_drum("hat_o" if is_o else "hat_c", hb, (0.17 if is_o else 0.21) * intensity, 0.32, v=step % 2)
            add_cc0(f"shaker_{'down' if step % 2 == 0 else 'up'}_{rr}", hb, 0.06 * intensity, -0.36)
        if bar % 2 == 0:
            add_cc0("claves", start + 0.5, 0.09 * intensity, 0.4)
            add_cc0("claves", start + 2.5, 0.09 * intensity, 0.4)
        if is_turnaround:
            for idx, (dk, off, pan) in enumerate([
                ("snare", 2.0, -0.1), ("tom_hi", 2.5, -0.25), ("tom_hi", 2.75, -0.2),
                ("tom_mid", 3.0, 0.0), ("tom_lo", 3.25, 0.22), ("snare", 3.5, -0.05), ("snare", 3.75, 0.05)
            ]):
                add_drum(dk, start + off, (0.48 + idx * 0.02) * intensity, pan)

    elif style == "victory":
        # Sunny, head-nodding 124 BPM celebratory neo-funk victory groove!
        kick_pat = [0.0, 1.75, 2.5] if bar % 2 == 0 else [0.0, 1.5, 2.5, 3.75]
        for kb in kick_pat:
            add_drum("kick", start + kb, 0.56 * intensity, 0.0)
            add_cc0(f"cajon_low_{rr}", start + kb, 0.14 * intensity, 0.04)
        for sb in (1.0, 3.0):
            add_drum("snare", start + sb, 0.44 * intensity, -0.06)
            add_cc0("clap_1", start + sb, 0.18 * intensity, -0.34)
            add_cc0("clap_2", start + sb + 0.015, 0.17 * intensity, 0.34)
        for gb in (0.75, 2.25, 3.25):
            add_drum("snare_ghost", start + gb, 0.15 * intensity, -0.08)
        for step in range(8):
            hb = start + step * 0.5
            if step == 7:
                add_drum("hat_o", hb, 0.15 * intensity, 0.34)
            else:
                add_drum("hat_c", hb, (0.17 if step % 2 == 0 else 0.11) * intensity, 0.30, v=step % 2)
            add_cc0(f"shaker_{'down' if step % 2 == 0 else 'up'}_{rr}", hb, 0.065 * intensity, -0.34)
        if bar % 2 == 1:
            add_cc0(f"bongo_{rr}", start + 1.5, 0.12 * intensity, -0.22)
            add_cc0(f"bongo_{3-rr}", start + 2.75, 0.12 * intensity, 0.22)
        if is_turnaround:
            add_drum("tom_hi", start + 3.0, 0.40 * intensity, -0.2)
            add_drum("tom_mid", start + 3.25, 0.42 * intensity, 0.0)
            add_drum("tom_lo", start + 3.5, 0.45 * intensity, 0.2)
            add_cc0("clap_3", start + 3.75, 0.18 * intensity, 0.0)


def _groove_bass(bass_bus: np.ndarray, chord: dict, bar: int, style: str,
                 intensity: float, beat_s: float, swing: float, rng: np.random.Generator):
    root = midi(chord["bass"])
    # Anchor bass firmly in the punchy E1..G2 electric-bass register (MIDI 28..45).
    while root > 46:
        root -= 12
    while root < 31:
        root += 12
    fifth = midi(chord.get("bass_fifth", chord["bass"]))
    while fifth > root + 8:
        fifth -= 12
    while fifth < root - 5:
        fifth += 12
    octave = root + 12
    start = bar * 4.0

    if style == "arcade":
        # Syncopated bouncy funk-punk bassline with octave jumps & chromatic walk!
        if bar % 2 == 0:
            pat = [(0.0, root, 0.65, 1.0), (0.75, root, 0.4, 0.85), (1.5, octave, 0.4, 0.92),
                   (2.0, fifth, 0.45, 0.9), (2.5, root, 0.6, 1.0), (3.5, fifth, 0.4, 0.88)]
        else:
            pat = [(0.0, root, 0.65, 1.0), (0.75, octave, 0.4, 0.9), (1.25, fifth, 0.4, 0.84),
                   (2.0, root, 0.5, 0.96), (2.75, root + 2 if bar % 4 == 3 else fifth, 0.4, 0.88),
                   (3.25, octave, 0.35, 0.92), (3.625, fifth, 0.3, 0.86)]
        bstyle = "funk"
    elif style == "hurry":
        # Blistering driving 8th-note skate-punk bass!
        pat = [
            (0.0, root, 0.42, 1.05), (0.5, root, 0.4, 0.88), (1.0, octave, 0.4, 0.96), (1.5, root, 0.4, 0.88),
            (2.0, fifth, 0.42, 0.98), (2.5, root, 0.4, 0.9), (3.0, octave, 0.4, 1.0),
            (3.5, root + 3 if bar % 2 == 1 else fifth, 0.4, 0.92),
        ]
        bstyle = "punk"
    else:
        # Warm, swaggering celebratory neo-funk bass!
        if bar % 2 == 0:
            pat = [(0.0, root, 0.85, 1.0), (1.5, octave, 0.4, 0.88), (2.0, fifth, 0.45, 0.9),
                   (2.5, root, 0.7, 0.95), (3.5, fifth, 0.4, 0.86)]
        else:
            pat = [(0.0, root, 0.75, 1.0), (1.0, octave, 0.35, 0.88), (1.5, fifth, 0.45, 0.86),
                   (2.25, root, 0.55, 0.94), (3.0, root + 2, 0.4, 0.88), (3.5, fifth, 0.4, 0.9)]
        bstyle = "funk"

    for off, n_midi, dur, acc in pat:
        sb = _swing_beat(start + off, swing)
        t = sb * beat_s
        if start + off > 0:
            t += rng.uniform(-0.002, 0.002)
        sig = synth_bass(n_midi, max(256, round(dur * beat_s * RATE)), bstyle)
        _add_to_bus(bass_bus, sig, t, 0.34 * acc * intensity, 0.0)


def _groove_chords(chord_bus: np.ndarray, session: Session, chord: dict, bar: int,
                   style: str, intensity: float, swing: float, is_section_start: bool):
    """Blend CC0 ukulele skank + CC0 upright piano stabs + warm brass-organ stabs."""
    beat_s = session.beat
    start = bar * 4.0
    notes = chord["notes"]

    def add_cc0_note(inst: str, note: str, b: float, dur: float, gain: float, pan: float, role: str):
        sb = _swing_beat(b, swing)
        data, src = pitched(inst, midi(note), max(256, round(dur * beat_s * RATE)))
        _add_to_bus(chord_bus, data, sb * beat_s, gain, pan)
        session.sources.add(src)
        session.events.append({"frame": round(sb * beat_s * RATE), "role": role, "note": note,
                               "gain": round(gain, 5), "pan": pan, "source_id": src})

    def add_stab(b: float, dur: float, gain: float, pan: float):
        sb = _swing_beat(b, swing)
        for n in notes:
            sig = synth_lead(midi(n), max(256, round(dur * beat_s * RATE)), "stab")
            _add_to_bus(chord_bus, sig, sb * beat_s, gain / len(notes), pan)

    if style == "arcade":
        # Funky ska-punk offbeat CC0 ukulele chops (left) + crisp CC0 piano stabs (right)
        for idx, off in enumerate((0.5, 1.5, 2.5, 3.5)):
            for s, note in enumerate(notes):
                add_cc0_note("uke", note, start + off + s * 0.012 / beat_s, 0.24,
                             0.075 * intensity, -0.44, "strum")
        if bar % 2 == 0:
            data_ch, src_ch = BANK["percussion"]["chuck"]
            _add_to_bus(chord_bus, data_ch, (start + 2.0) * beat_s, 0.09 * intensity, -0.42)
            session.sources.add(src_ch)
        for off, dur in ((0.0, 0.35), (1.75, 0.35), (3.0, 0.30)):
            for note in notes:
                add_cc0_note("piano", note, start + off, dur, 0.068 * intensity, 0.38, "chords")
        if intensity >= 0.9:
            add_stab(start + 0.0, 0.55, 0.14 * intensity, 0.18)
            add_stab(start + 2.5, 0.45, 0.11 * intensity, -0.18)
    elif style == "hurry":
        # Driving high-energy offbeat ukulele + slashing synth-brass/piano chord stabs!
        for off in (0.5, 1.5, 2.5, 3.5):
            for s, note in enumerate(notes):
                add_cc0_note("uke", note, start + off + s * 0.010 / beat_s, 0.20,
                             0.072 * intensity, -0.46, "strum")
        for off, dur in ((0.0, 0.40), (1.5, 0.35), (2.5, 0.35)):
            add_stab(start + off, dur, 0.16 * intensity, 0.22)
            for note in notes:
                add_cc0_note("piano", note, start + off, dur, 0.062 * intensity, 0.42, "chords")
    else:
        # Sunny celebratory victory groove: champagne fanfare chord on section starts + warm uke/piano comp!
        if is_section_start:
            add_stab(start, 1.1, 0.20 * intensity, 0.0)
        for off, dur in ((0.0, 0.6), (1.5, 0.4), (2.75, 0.45)):
            for note in notes:
                add_cc0_note("piano", note, start + off, dur, 0.075 * intensity, 0.36, "chords")
        for off in (0.5, 2.0, 3.5):
            for s, note in enumerate(notes):
                add_cc0_note("uke", note, start + off + s * 0.016 / beat_s, 0.30,
                             0.072 * intensity, -0.40, "strum")
        if intensity >= 0.9:
            add_stab(start + 1.5, 0.35, 0.11 * intensity, -0.15)


def _groove_melody(lead_bus: np.ndarray, session: Session, bars: list[str], start_bar: int,
                   voice: str, gain: float, pan: float, variation: int, swing: float,
                   octave_double: bool = False):
    beat_s = session.beat
    for bar_index, bar in enumerate(bars):
        beat = (start_bar + bar_index) * 4.0
        consumed = 0.0
        for token in bar.split():
            name, duration = token.split(":")
            length = float(duration)
            if name != "r":
                n_midi = midi(name)
                if variation == 2 and bar_index in (3, 7) and consumed >= 2:
                    n_midi += 12
                accent = 1.08 if consumed in (0.0, 2.0) else 0.95
                sb = _swing_beat(beat + consumed, swing)
                dur_frames = max(256, round(length * 0.84 * beat_s * RATE))
                if voice in ("uke", "piano"):
                    data, src = pitched(voice, n_midi, dur_frames)
                    _add_to_bus(lead_bus, data, sb * beat_s, gain * accent, pan)
                    session.sources.add(src)
                else:
                    sig = synth_lead(n_midi, dur_frames, voice)
                    _add_to_bus(lead_bus, sig, sb * beat_s, gain * accent, pan)
                    # Crisp opposite-side 8th-note slapback echo for arcade sheen!
                    _add_to_bus(lead_bus, sig, (sb + 0.5) * beat_s, gain * accent * 0.18, -pan * 0.85)
                    if octave_double:
                        if n_midi >= 74:
                            # Thick sub-octave chorus doubling keeps high hooks huge without shrill highs!
                            sig_sub = synth_lead(n_midi - 12, dur_frames, voice)
                            _add_to_bus(lead_bus, sig_sub, sb * beat_s, gain * accent * 0.38, -pan * 0.45)
                        elif n_midi + 12 <= 86:
                            sig_hi = synth_lead(n_midi + 12, dur_frames, voice)
                            _add_to_bus(lead_bus, sig_hi, sb * beat_s, gain * accent * 0.24, -pan * 0.4)
            consumed += length
        if abs(consumed - 4.0) > 1e-9:
            raise ValueError(f"Melody bar must contain 4 beats: {bar!r} ({consumed})")


def render_groove_track(track: dict, chords: dict) -> tuple[dict, dict]:
    bars = sum(len(track["sections"][part["section"]]["chords"]) for part in track["form"])
    nominal_frames = bars * 4 * 60 / track["bpm"] * RATE
    # Exact 512-frame multiple eliminates MS-ADPCM loop padding frames completely!
    frames = round(nominal_frames / 512) * 512
    beat = frames / RATE / (bars * 4)
    session = Session(frames, True, track["seed"], beat)
    swing = float(track.get("swing", 0.04))
    style = track["style"]

    drums = np.zeros((frames, 2), dtype=np.float64)
    bass_bus = np.zeros((frames, 2), dtype=np.float64)
    chord_bus = np.zeros((frames, 2), dtype=np.float64)
    lead_bus = np.zeros((frames, 2), dtype=np.float64)
    kick_frames: list[int] = []

    start = 0
    for section_index, part in enumerate(track["form"]):
        section = track["sections"][part["section"]]
        sec_len = len(section["chords"])
        is_buildup = bool(part.get("buildup", False))
        for index, chord_name in enumerate(section["chords"]):
            bar_num = start + index
            is_sec_start = (index == 0)
            is_turnaround = (index == sec_len - 1)
            _groove_drums(drums, kick_frames, session, bar_num, style,
                          part["intensity"], is_sec_start, is_turnaround, is_buildup, swing)
            _groove_bass(bass_bus, chords[chord_name], bar_num, style,
                         part["intensity"], beat, swing, session.rng)
            _groove_chords(chord_bus, session, chords[chord_name], bar_num, style,
                           part["intensity"], swing, is_sec_start)
        _groove_melody(lead_bus, session, section["melody"], start, part["lead"],
                       part["melody_gain"], float(part.get("lead_pan", 0.12)),
                       part.get("variation", 0), swing,
                       octave_double=bool(part.get("octave_double", False)))
        if "answer" in section and part.get("answer", False):
            _groove_melody(lead_bus, session, section["answer"], start,
                           part.get("answer_voice", "piano"),
                           float(part.get("answer_gain", 0.14)), -0.24, 0, swing)
        start += sec_len

    # Subtle musical kick-triggered ducking on bass + chords for punchy low-end clarity!
    duck = np.ones(frames, dtype=np.float64)
    duck_len = round(0.085 * RATE)
    duck_curve = 1.0 - 0.22 * np.exp(-np.arange(duck_len, dtype=np.float64) / (0.032 * RATE))
    for kf in kick_frames:
        end = kf + duck_len
        if end <= frames:
            duck[kf:end] = np.minimum(duck[kf:end], duck_curve)
        else:
            first = frames - kf
            duck[kf:] = np.minimum(duck[kf:], duck_curve[:first])
            duck[:end - frames] = np.minimum(duck[:end - frames], duck_curve[first:])

    # Clean stereo mix & subtle short room ambience on lead + chords (keep bass & kick tight!).
    # Emphasize drums + funky bass + Paint.exe craft chords while lead sits warmly on top under 4P SFX!
    wet_src = chord_bus * 1.18 + lead_bus * 0.72
    room = (np.roll(wet_src[:, ::-1], round(0.027 * RATE), axis=0) * 0.08
            + np.roll(wet_src[:, ::-1], round(0.049 * RATE), axis=0) * 0.05)
    audio = drums * 1.05 + bass_bus * 1.18 * duck[:, None] + chord_bus * 1.20 * duck[:, None] + lead_bus * 0.84 + room

    # Remove sub-28Hz rumble and apply warm transparent bus saturation + loudness mastering.
    hp = butter(2, 28.0, btype="highpass", fs=RATE, output="sos")
    # Pad circularly before filtering so the loop boundary has zero filter transient!
    pad = 4096
    wrapped = np.concatenate((audio[-pad:], audio, audio[:pad]), axis=0)
    for c in range(2):
        wrapped[:, c] = sosfilt(hp, wrapped[:, c])
    audio = wrapped[pad:-pad]
    audio -= audio.mean(axis=0)
    # Gentle warm bus glue.
    rms = math.sqrt(float(np.mean(audio * audio)))
    pre_gain = 10 ** (track["rms_dbfs"] / 20.0) / max(rms, 1e-12)
    audio = np.tanh(audio * pre_gain * 1.15) / 1.15
    # Final peak ceiling strictly below -1.4 dBFS so MS-ADPCM decode stays comfortably < -1 dBFS!
    rms2 = math.sqrt(float(np.mean(audio * audio)))
    final_gain = min(10 ** (track["rms_dbfs"] / 20.0) / max(rms2, 1e-12),
                     10 ** (-1.55 / 20.0) / max(float(np.max(np.abs(audio))), 1e-12))
    audio *= final_gain
    # Short micro-taper at the bar-0 loop seam keeps PCM and decoded 512-frame
    # MS-ADPCM boundary samples smoothly matched (<0.1% seam step, <1 ms onset).
    fade_out = 384
    fade_in = 64
    audio[-fade_out:] *= (0.5 * (1.0 + np.cos(np.linspace(0.0, np.pi, fade_out))))[:, None]
    audio[:fade_in] *= (0.5 * (1.0 - np.cos(np.linspace(0.0, np.pi, fade_in))))[:, None]
    audio[0] = 0.0
    audio[-1] = 0.0

    peak = float(np.max(np.abs(audio)))
    if peak > MAX_PEAK:
        raise ValueError(f"Peak exceeds -1 dBFS: {track['id']}")
    stem = track["id"].replace(".", "_")
    path = ROOT / "waves" / f"{stem}.wav"
    write_wave(path, audio, True, channels=2, loop_before_data=True)
    event_path = ROOT / "scores" / f"{stem}.events.json"
    event_path.write_text(json.dumps({"sample_rate": RATE, "events": session.events}, indent=2) + "\n")
    measured = {
        "frames": len(audio), "seconds": round(len(audio) / RATE, 6),
        "peak_dbfs": round(20 * math.log10(peak), 3),
        "rms_dbfs": round(20 * math.log10(math.sqrt(float(np.mean(audio * audio)))), 3),
        "loop_seam_max_step": float(np.max(np.abs(audio[-1] - audio[0]))),
        "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        "source_ids": sorted(session.sources),
        "events": len(session.events), "master_gain_db": round(20 * math.log10(final_gain), 3),
        "title": track["title"], "bars": bars,
        "nominal_bpm": track["bpm"], "rendered_bpm": round(60 / beat, 8),
    }
    cue = {"id": track["id"], "tier": track["tier"],
           "path": f"game/audio/paint_exe/music/waves/{stem}.wav",
           "loop": True, "source_ids": measured["source_ids"], "description": track["description"],
           "production_source": "game/audio/paint_exe/music/score.json"}
    return cue, measured


def melody(session: Session, bars: list[str], start_bar: int, instrument: str,
           gain: float, pan: float, variation: int):
    for bar_index, bar in enumerate(bars):
        beat = (start_bar + bar_index) * 4
        consumed = 0.0
        tokens = bar.split()
        for token in tokens:
            name, duration = token.split(":")
            length = float(duration)
            if name != "r":
                accent = 1.05 if consumed == 0 else 0.94
                # Reprises change voicing, phrasing and orchestration, not just level.
                if variation == 2 and bar_index in (3, 7) and consumed >= 2:
                    name = re.sub(r"\d+$", lambda m: str(int(m[0]) + 1), name)
                session.note(instrument, name, beat + consumed, length * 0.83,
                             gain * accent, pan)
            consumed += length
        if abs(consumed - 4) > 1e-9:
            raise ValueError(f"Melody bar must contain 4 beats: {bar!r} ({consumed})")


def accompaniment(session: Session, chord: dict, bar: int, style: str, intensity: float,
                  section: int):
    start = bar * 4
    notes = chord["notes"]
    bass = chord["bass"]
    # Distinct rhythmic identities: sparse desk, tight offbeats, broad stomp, cross-rhythm.
    if style == "desk":
        bass_beats, chord_beats = [0], [1.5, 3]
        bass_gain, chord_gain = 0.13, 0.065
    elif style == "dash":
        bass_beats, chord_beats = [0, 2, 3.5], [0.5, 1.5, 2.75, 3.5]
        bass_gain, chord_gain = 0.19, 0.086
    elif style == "crown":
        bass_beats, chord_beats = [0, 2], [1, 3]
        bass_gain, chord_gain = 0.22, 0.10
    else:
        bass_beats, chord_beats = [0, 1.5, 3], [0.75, 1.5, 2.5, 3.5]
        bass_gain, chord_gain = 0.19, 0.077
    for index, beat in enumerate(bass_beats):
        note = bass if index % 2 == 0 else chord.get("bass_fifth", bass)
        session.note("piano", note, start + beat, 0.8 if style != "desk" else 1.4,
                     bass_gain * intensity, -0.05, role="bass")
    for index, beat in enumerate(chord_beats):
        voiced = notes if index % 2 == 0 else list(reversed(notes))
        for string, note in enumerate(voiced):
            # A genuine three-string strum, rather than identical simultaneous attacks.
            session.note("uke", note, start + beat + string * 0.022 / session.beat,
                         0.37 if style != "desk" else 0.9,
                         chord_gain * intensity * (0.9 if index % 2 else 1), -0.33,
                         role="strum")
    rr = bar % 2 + 1
    if style == "desk":
        session.hit("body_tap", start, 0.085 * intensity, 0.12)
        if section > 0:
            session.hit("chuck", start + 2.5, 0.055 * intensity, -0.2)
        if bar % 4 == 3:
            session.hit("shaker_up_1", start + 3.5, 0.045, 0.35)
        return
    session.hit(f"cajon_low_{rr}", start, 0.18 * intensity, 0.06)
    session.hit(f"cajon_low_{3-rr}", start + 2, 0.14 * intensity, 0.06)
    for beat in (1, 3):
        name = f"clap_{bar % 3 + 1}" if style == "crown" else f"cajon_high_{rr}"
        session.hit(name, start + beat, (0.10 if style == "crown" else 0.15) * intensity, 0.17)
    for half_beat in range(8):
        name = f"shaker_{'down' if half_beat % 2 == 0 else 'up'}_{rr}"
        session.hit(name, start + half_beat / 2, (0.038 if half_beat % 2 else 0.055) * intensity, 0.42)
    if style == "fan":
        for beat in (0.75, 1.5, 2.75, 3.5):
            session.hit(f"bongo_{rr}", start + beat, 0.12 * intensity, -0.23)
        for beat in ([0, 1.5, 3] if bar % 2 == 0 else [1, 2]):
            session.hit("claves", start + beat, 0.045 * intensity, 0.35)
    elif style == "dash" and bar % 2:
        session.hit("chuck", start + 2.5, 0.1 * intensity, -0.25)
    if bar % 8 == 7:
        # A quiet hand-played turnaround distinguishes eight-bar phrases.
        for fill, beat in enumerate((2.5, 3, 3.5, 3.75)):
            session.hit(f"bongo_{fill % 2 + 1}", start + beat,
                        (0.065 + fill * 0.015) * intensity, -0.18)



def finish(session: Session, stem: str, target_rms_db: float) -> dict:
    audio = session.audio.astype(np.float64)
    # Small room reflections use the recordings themselves, never synthesized tones.
    original = audio.copy()
    for delay, level in ((0.031, 0.07), (0.053, 0.045)):
        offset = round(delay * RATE)
        if session.loop:
            audio += np.roll(original[:, ::-1], offset, axis=0) * level
        else:
            audio[offset:] += original[:-offset, ::-1] * level
    if session.loop:
        audio -= audio.mean(axis=0)
    rms = math.sqrt(float(np.mean(audio * audio)))
    gain = min(10 ** (target_rms_db / 20) / rms, 10 ** (-1.5 / 20) / np.max(np.abs(audio)))
    audio *= gain
    if session.loop:
        # Correct only the endpoint discrepancy across 1.45 ms, below a whole period
        # of the lowest note; tails already wrap naturally through the loop boundary.
        delta = audio[-1] - audio[0]
        audio[-64:] -= np.linspace(0, 1, 64)[:, None] * delta
    else:
        # Export only the natural recorded decay, not the padded working buffer.
        active = np.flatnonzero(np.max(np.abs(audio), axis=1) > 10 ** (-66 / 20))
        audio = audio[:min(len(audio), int(active[-1]) + 45)]
        audio[:44] *= np.linspace(0, 1, 44)[:, None]
        audio[-882:] *= np.linspace(1, 0, 882)[:, None] ** 2
        # The de-click itself can leave an inaudible tail. Keep just 1 ms beyond
        # the final -60 dBFS sample, then taper that final millisecond. This also
        # leaves room for one MS-ADPCM block's unavoidable decoder padding.
        audible = np.flatnonzero(np.max(np.abs(audio), axis=1) >= 0.001)
        audio = audio[:min(len(audio), int(audible[-1]) + 45)]
        audio[-44:] *= np.linspace(1, 0, 44)[:, None]
    peak = float(np.max(np.abs(audio)))
    if peak > MAX_PEAK:
        raise ValueError(f"Peak exceeds -1 dBFS: {stem}")
    path = ROOT / "waves" / f"{stem}.wav"
    write_wave(path, audio, session.loop, channels=2, loop_before_data=True)
    event_path = ROOT / "scores" / f"{stem}.events.json"
    event_path.write_text(json.dumps({"sample_rate": RATE, "events": session.events}, indent=2) + "\n")
    return {"frames": len(audio), "seconds": round(len(audio) / RATE, 6),
            "peak_dbfs": round(20 * math.log10(peak), 3),
            "rms_dbfs": round(20 * math.log10(math.sqrt(float(np.mean(audio * audio)))), 3),
            "loop_seam_max_step": float(np.max(np.abs(audio[-1] - audio[0]))) if session.loop else None,
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            "source_ids": sorted(session.sources),
            "events": len(session.events), "master_gain_db": round(20 * math.log10(gain), 3)}


def render_track(track: dict, chords: dict) -> tuple[dict, dict]:
    if track.get("engine") == "groove":
        return render_groove_track(track, chords)
    bars = sum(len(track["sections"][part["section"]]["chords"]) for part in track["form"])
    nominal_frames = bars * 4 * 60 / track["bpm"] * RATE
    frames = round(nominal_frames / 500) * 500
    beat = frames / RATE / (bars * 4)
    session = Session(frames, True, track["seed"], beat)
    start = 0
    for section_index, part in enumerate(track["form"]):
        section = track["sections"][part["section"]]
        for index, chord_name in enumerate(section["chords"]):
            accompaniment(session, chords[chord_name], start + index, track["style"],
                          part["intensity"], section_index)
        melody(session, section["melody"], start, part["lead"], part["melody_gain"],
               0.17 if part["lead"] == "piano" else -0.08, part.get("variation", 0))
        # A sparse answer voice enters only in the contrasting/return sections.
        if "answer" in section and part.get("answer", False):
            melody(session, section["answer"], start, "piano" if part["lead"] == "uke" else "uke",
                   0.07, 0.30, 0)
        start += len(section["chords"])
    measured = finish(session, track["id"].replace(".", "_"), track["rms_dbfs"])
    measured.update({"title": track["title"], "bars": bars,
                     "nominal_bpm": track["bpm"], "rendered_bpm": round(60 / beat, 8)})
    cue = {"id": track["id"], "tier": track["tier"],
           "path": f"game/audio/paint_exe/music/waves/{track['id'].replace('.', '_')}.wav",
           "loop": True, "source_ids": measured["source_ids"], "description": track["description"],
           "production_source": "game/audio/paint_exe/music/score.json"}
    return cue, measured


def render_sting(sting: dict) -> tuple[dict, dict]:
    session = Session(round(sting["seconds"] * RATE), False, sting["seed"], 60 / sting["bpm"])
    for event in sting["notes"]:
        instrument, note, beat, duration, gain, pan = event
        session.note(instrument, note, beat, duration, gain, pan, human=False)
    for instrument, beat, gain, pan in sting.get("hits", []):
        session.hit(instrument, beat, gain, pan)
    measured = finish(session, sting["id"].replace(".", "_"), sting.get("rms_dbfs", -21))
    cue = {"id": sting["id"], "tier": 2,
           "path": f"game/audio/paint_exe/music/waves/{sting['id'].replace('.', '_')}.wav",
           "loop": False, "source_ids": measured["source_ids"], "description": sting["description"],
           "production_source": "game/audio/paint_exe/music/score.json"}
    if sting["id"].startswith("music.end_sting."):
        cue["cue_id"] = "music.end_sting"
    return cue, measured


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--only", help="Render exactly one cue id; registry still requires a full render")
    args = parser.parse_args()
    score = json.loads((ROOT / "score.json").read_text(encoding="utf-8"))
    known_ids = {cue["id"] for cue in score["tracks"] + score["stings"]}
    if args.only is not None and args.only not in known_ids:
        parser.error(f"unknown cue id for --only: {args.only}")
    global BANK
    BANK = bank()
    (ROOT / "scores").mkdir(exist_ok=True)
    (ROOT / "waves").mkdir(exist_ok=True)
    cues, measurements = [], {}
    for track in score["tracks"]:
        if args.only and args.only != track["id"]:
            continue
        cue, measured = render_track(track, score["chords"])
        cues.append(cue)
        measurements[cue["id"]] = measured
        print(f"{cue['id']}: {measured['seconds']:.2f}s, {measured['peak_dbfs']:.2f} dBFS peak")
    for sting in score["stings"]:
        if args.only and args.only != sting["id"]:
            continue
        cue, measured = render_sting(sting)
        cues.append(cue)
        measurements[cue["id"]] = measured
        print(f"{cue['id']}: {measured['seconds']:.2f}s, {measured['peak_dbfs']:.2f} dBFS peak")
    if not args.only:
        (ROOT / "cues.json").write_text(json.dumps({"version": 1, "cues": cues}, indent=2) + "\n")
        (ROOT / "measurements.json").write_text(json.dumps(measurements, indent=2) + "\n")


if __name__ == "__main__":
    main()
