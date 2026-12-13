"""Render the physical sound candidates from the retained, licensed recordings.

Requires Python 3, NumPy, SciPy and FFmpeg (only the chair MP3 decoder).
Run from any directory. No downloads or runtime changes; deterministic DSP
layers may augment retained CC0 recordings where declared in recipes.json.
The JSON recipes are the editable production session; times refer to originals.
"""
from __future__ import annotations

import hashlib
import io
import json
import math
from pathlib import Path
import sys
import subprocess
import warnings

import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, resample_poly, sosfilt, sosfiltfilt

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
RATE = 44100

# Shared authoring helpers; the game build does not import Python.
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "scripts/audio"))
from wave_writer import write_wave


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read_source(row):
    path = REPO / row['path']
    if digest(path) != row['sha256']:
        raise ValueError(f"Source changed: {path}")
    if path.suffix == '.mp3':
        data = subprocess.run(['ffmpeg', '-v', 'error', '-i', str(path),
            '-f', 'wav', '-acodec', 'pcm_s16le', '-'], check=True,
            capture_output=True).stdout
        with warnings.catch_warnings():
            warnings.simplefilter('ignore', wavfile.WavFileWarning)
            rate, raw = wavfile.read(io.BytesIO(data))
    else:
        with warnings.catch_warnings():
            warnings.simplefilter('ignore', wavfile.WavFileWarning)
            rate, raw = wavfile.read(path)
    samples = raw.astype(np.float64)
    if raw.dtype.kind in 'iu':
        samples /= float(2 ** (raw.dtype.itemsize * 8 - 1))
    if samples.ndim > 1:
        samples = samples.mean(axis=1)
    return rate, samples


def synth_layer(layer):
    kind = layer['synth']
    if kind == 'sweep':
        n = max(1, round(layer['duration'] * RATE))
        t = np.arange(n, dtype=np.float64) / RATE
        f0 = float(layer['f0'])
        f1 = float(layer['f1'])
        tau = float(layer.get('tau', max(layer['duration'] * 0.25, 0.01)))
        # Analytic phase integral of f(t) = f1 + (f0 - f1) * exp(-t / tau).
        phase = 2.0 * math.pi * (f1 * t + (f0 - f1) * tau * (1.0 - np.exp(-t / tau)))
        wave_type = layer.get('wave', 'punch')
        if wave_type == 'sine':
            sig = np.sin(phase)
        elif wave_type == 'tri':
            sig = (2.0 / math.pi) * np.arcsin(np.sin(phase))
        elif wave_type == 'saw':
            sig = np.sin(phase) + 0.5 * np.sin(2.0 * phase) + 0.28 * np.sin(3.0 * phase)
        else:
            # Punchy body with warm 2nd/3rd harmonics that fade faster than fundamental.
            h_env = np.exp(-t / max(tau * 0.7, 0.008))
            sig = np.sin(phase) + 0.45 * h_env * np.sin(2.0 * phase) + 0.18 * h_env * np.sin(3.0 * phase)
        decay = float(layer.get('decay', layer['duration'] * 0.45))
        env = np.exp(-t / max(decay, 0.004))
        attack = min(max(1, round(layer.get('attack', 0.002) * RATE)), n)
        env[:attack] *= np.linspace(0.0, 1.0, attack)
        fade_out = min(max(1, round(layer.get('fade_out', 0.012) * RATE)), n)
        env[-fade_out:] *= np.linspace(1.0, 0.0, fade_out) ** 1.5
        samples = sig * env
        drive = float(layer.get('drive', 0.0))
        if drive > 0.0:
            samples = np.tanh(samples * drive) / math.tanh(drive)
    elif kind == 'chime':
        notes = layer['notes']
        total_sec = max(float(n[1]) + float(n[2]) * 3.5 for n in notes)
        total_sec = float(layer.get('duration', total_sec))
        n = max(1, round(total_sec * RATE))
        samples = np.zeros(n, dtype=np.float64)
        harmonics = layer.get('harmonics', [[1.0, 1.0, 1.0], [2.0, 0.38, 0.65], [3.0, 0.14, 0.4]])
        for freq, start_s, decay_s, gain in notes:
            start = round(float(start_s) * RATE)
            if start >= n:
                continue
            rem = n - start
            t = np.arange(rem, dtype=np.float64) / RATE
            tone = np.zeros(rem, dtype=np.float64)
            for mult, amp, h_decay in harmonics:
                f = float(freq) * float(mult)
                if f < RATE * 0.45:
                    tone += float(amp) * np.sin(2.0 * math.pi * f * t) * np.exp(-t / max(float(decay_s) * float(h_decay), 0.004))
            att = min(max(1, round(0.0025 * RATE)), rem)
            tone[:att] *= np.linspace(0.0, 1.0, att)
            samples[start:start + rem] += tone * float(gain)
        fade = min(round(0.015 * RATE), n // 4)
        if fade > 0:
            samples[-fade:] *= np.linspace(1.0, 0.0, fade) ** 2
    elif kind == 'squelch':
        n = max(1, round(layer['duration'] * RATE))
        rng = np.random.default_rng(int(layer.get('seed', 404)))
        noise = rng.standard_normal(n)
        t = np.arange(n, dtype=np.float64) / RATE
        f0 = float(layer['f0'])
        f1 = float(layer['f1'])
        tau = float(layer.get('tau', layer['duration'] * 0.45))
        # Time-varying resonant formant via short-block SVF (state-variable filter).
        q = float(layer.get('q', 5.0))
        damp = 1.0 / max(q, 0.7)
        low = 0.0
        band = 0.0
        out = np.zeros(n, dtype=np.float64)
        freqs = f1 + (f0 - f1) * np.exp(-t / max(tau, 0.005))
        if 'wobble_hz' in layer:
            freqs = np.clip(freqs * (1.0 + float(layer.get('wobble_depth', 0.2)) * np.sin(2.0 * math.pi * float(layer['wobble_hz']) * t)), 80.0, RATE * 0.35)
        f_coeff = 2.0 * np.sin(math.pi * np.clip(freqs, 60.0, RATE * 0.35) / RATE)
        for i in range(n):
            fc = f_coeff[i]
            high = noise[i] - low - damp * band
            band += fc * high
            low += fc * band
            out[i] = band
        decay = float(layer.get('decay', layer['duration'] * 0.55))
        env = np.exp(-t / max(decay, 0.006))
        att = min(max(1, round(layer.get('attack', 0.004) * RATE)), n)
        env[:att] *= np.linspace(0.0, 1.0, att)
        fade = min(max(1, round(layer.get('fade_out', 0.018) * RATE)), n)
        env[-fade:] *= np.linspace(1.0, 0.0, fade) ** 1.6
        samples = out * env
    elif kind == 'whoosh':
        n = max(1, round(layer['duration'] * RATE))
        rng = np.random.default_rng(int(layer.get('seed', 707)))
        noise = rng.standard_normal(n)
        t = np.arange(n, dtype=np.float64) / RATE
        u = t / max(layer['duration'], 1e-6)
        f0 = float(layer['f0'])
        f1 = float(layer['f1'])
        freqs = f0 * ((f1 / f0) ** u)
        q = float(layer.get('q', 2.8))
        damp = 1.0 / max(q, 0.7)
        low = 0.0
        band = 0.0
        out = np.zeros(n, dtype=np.float64)
        f_coeff = 2.0 * np.sin(math.pi * np.clip(freqs, 60.0, RATE * 0.35) / RATE)
        for i in range(n):
            fc = f_coeff[i]
            high = noise[i] - low - damp * band
            band += fc * high
            low += fc * band
            out[i] = band
        peak_pos = float(layer.get('peak_pos', 0.5))
        env = np.where(u <= peak_pos, (u / max(peak_pos, 1e-4)) ** 1.3,
                       ((1.0 - u) / max(1.0 - peak_pos, 1e-4)) ** 1.8)
        samples = out * np.clip(env, 0.0, 1.0)
    else:
        raise ValueError(f"Unknown synth layer kind: {kind}")
    samples -= np.mean(samples)
    rms = np.sqrt(np.mean(samples ** 2))
    samples *= 10 ** (layer.get('level_db', -18) / 20) / max(rms, 1e-12)
    return samples


def piece(layer, cache):
    if 'synth' in layer:
        return synth_layer(layer)
    rate, source = cache[layer['source']]
    a, b = layer['seconds']
    if a < 0 or b > len(source) / rate + .001 or a >= b:
        raise ValueError(f'Invalid source excerpt {layer}')
    samples = source[round(a * rate):round(b * rate)].copy()
    samples -= samples.mean()
    # A speed change also changes pitch, as on a tape machine. No oscillator.
    speed = layer.get('speed', 1.0)
    effective_rate = round(rate * speed)
    common = math.gcd(effective_rate, RATE)
    samples = resample_poly(samples, RATE // common, effective_rate // common)
    for kind, cutoff in [('highpass', layer.get('highpass', 70)),
                         ('lowpass', layer.get('lowpass', 16000))]:
        if cutoff:
            samples = sosfiltfilt(butter(2, cutoff, btype=kind, fs=RATE,
                                       output='sos'), samples)
    if 'bandpass' in layer:
        lo, hi = layer['bandpass']
        samples = sosfiltfilt(butter(2, [lo, hi], btype='bandpass', fs=RATE,
                                     output='sos'), samples)
    if layer.get('reverse', False):
        samples = samples[::-1].copy()
    if 'env_exp' in layer:
        t = np.arange(len(samples), dtype=np.float64) / RATE
        samples *= np.exp(-t / max(float(layer['env_exp']), 0.005))
    if 'fade_in' in layer:
        n = min(max(1, round(float(layer['fade_in']) * RATE)), len(samples))
        samples[:n] *= np.linspace(0.0, 1.0, n)
    if 'fade_out' in layer:
        n = min(max(1, round(float(layer['fade_out']) * RATE)), len(samples))
        samples[-n:] *= np.linspace(1.0, 0.0, n) ** 1.6
    if 'am_hz' in layer:
        t = np.arange(len(samples), dtype=np.float64) / RATE
        depth = float(layer.get('am_depth', 0.35))
        phase0 = float(layer.get('am_phase', 0.0))
        samples *= (1.0 - depth * 0.5) + (depth * 0.5) * np.sin(2.0 * math.pi * float(layer['am_hz']) * t + phase0)
    if 'drive' in layer and float(layer['drive']) > 0:
        d = float(layer['drive'])
        peak = max(float(np.max(np.abs(samples))), 1e-12)
        samples = np.tanh((samples / peak) * d) / math.tanh(d) * peak
    # Relative layer levels are independent of recording microphone gain.
    rms = np.sqrt(np.mean(samples ** 2))
    samples *= 10 ** (layer.get('level_db', -18) / 20) / max(rms, 1e-12)
    return samples


def trim(samples):
    # Find the actual gesture, leaving 1 ms ahead of it and 4 ms of decay.
    threshold = max(np.max(np.abs(samples)) * .006, .00001)
    active = np.flatnonzero(np.abs(samples) > threshold)
    if not len(active):
        raise ValueError('Silent candidate')
    return samples[max(0, active[0] - 44):min(len(samples), active[-1] + 177)]


def join_loop(samples, seconds):
    """Overlap tail/head; retain a continuous region instead of a silent seam."""
    overlap = min(round(seconds * RATE), len(samples) // 3)
    w = .5 - .5 * np.cos(np.linspace(0, np.pi, overlap))
    seam = samples[-overlap:] * (1 - w) + samples[:overlap] * w
    result = np.concatenate((samples[overlap:-overlap], seam))
    # Move the seam to the interior. The output boundary is consecutive samples
    # from the source, not unrelated ends; match the endpoint by a tiny taper.
    result = np.roll(result, len(result) // 2)
    n = min(128, len(result) // 10)
    delta = result[-1] - result[0]
    result[-n:] -= delta * np.linspace(0, 1, n) ** 2
    return result


def build_periodic_loop(layers, loop_seconds, recipe):
    n = round(float(loop_seconds) * RATE)
    samples = np.zeros(n, dtype=np.float64)
    for (offset, data), spec in zip(layers, recipe['layers']):
        if spec.get('tile_crossfade'):
            cf = min(round(float(spec['tile_crossfade']) * RATE), len(data) // 3)
            w = 0.5 - 0.5 * np.cos(np.linspace(0, math.pi, cf))
            seam = data[-cf:] * (1.0 - w) + data[:cf] * w
            unit = np.concatenate((data[cf:-cf], seam))
            # Tile seamlessly into exact length n using periodic overlap-add.
            step = len(unit)
            cur = 0
            tiled = np.zeros(n, dtype=np.float64)
            while cur < n:
                chunk = min(step, n - cur)
                tiled[cur:cur + chunk] = unit[:chunk]
                cur += chunk
            # Smooth wrap seam of tiled layer inside buffer.
            seam_n = min(round(0.06 * RATE), n // 6)
            w2 = 0.5 - 0.5 * np.cos(np.linspace(0, math.pi, seam_n))
            end_part = tiled[-seam_n:].copy()
            tiled[:seam_n] = tiled[:seam_n] * w2 + end_part * (1.0 - w2)
            tiled = np.roll(tiled, offset % n)
            samples += tiled
        else:
            # Circularly wrap short rhythmic wet pops/splatters across the loop boundary.
            cursor = 0
            while cursor < len(data):
                pos = (offset + cursor) % n
                chunk = min(len(data) - cursor, n - pos)
                samples[pos:pos + chunk] += data[cursor:cursor + chunk]
                cursor += chunk
    if 'loop_am_cycles' in recipe:
        cycles = int(recipe['loop_am_cycles'])
        depth = float(recipe.get('loop_am_depth', 0.3))
        phase = 2.0 * math.pi * cycles * np.arange(n, dtype=np.float64) / n
        samples *= (1.0 - depth * 0.5) + (depth * 0.5) * np.sin(phase)
    samples -= np.mean(samples)
    taper = min(128, n // 10)
    delta = samples[-1] - samples[0]
    samples[-taper:] -= delta * np.linspace(0.0, 1.0, taper) ** 2
    return samples


def main():
    sources = json.loads((HERE / 'sources.json').read_text())['sources']
    recipes = json.loads((HERE / 'recipes.json').read_text())['recipes']
    pending = json.loads((HERE.parent / 'acceptance.json').read_text()).get('pending_listening_master_sha256', {})
    needed = {layer['source'] for recipe in recipes for layer in recipe['layers'] if 'source' in layer}
    cache = {row['id']: read_source(row) for row in sources if row['id'] in needed}
    cues, provenance = [], []
    (HERE / 'masters').mkdir(exist_ok=True)
    for recipe in recipes:
        layers = [(round(layer.get('offset', 0) * RATE), piece(layer, cache))
                  for layer in recipe['layers']]
        loop = recipe.get('loop', False)
        if loop and 'loop_seconds' in recipe:
            samples = build_periodic_loop(layers, recipe['loop_seconds'], recipe)
        else:
            samples = np.zeros(max(offset + len(data) for offset, data in layers))
            for offset, data in layers:
                samples[offset:offset + len(data)] += data
            if loop:
                samples = join_loop(samples, recipe.get('crossfade', .15))
            else:
                samples = trim(samples)
                n = min(44, len(samples) // 10)
                samples[:n] *= np.linspace(0, 1, n)
                n = min(round(recipe.get('tail_fade', .016) * RATE), len(samples) // 4)
                samples[-n:] *= np.linspace(1, 0, n) ** 2
        if 'bus_drive' in recipe and float(recipe['bus_drive']) > 0:
            d = float(recipe['bus_drive'])
            pk = max(float(np.max(np.abs(samples))), 1e-12)
            samples = np.tanh((samples / pk) * d) / math.tanh(d) * pk
            if loop:
                taper = min(128, len(samples) // 10)
                delta = samples[-1] - samples[0]
                samples[-taper:] -= delta * np.linspace(0.0, 1.0, taper) ** 2
        rms = np.sqrt(np.mean(samples ** 2))
        target = 10 ** (recipe.get('rms_db', -20) / 20)
        peak = 10 ** (recipe.get('peak_db', -3) / 20)
        samples *= min(target / max(rms, 1e-12), peak / np.max(np.abs(samples)))
        if not loop and 'trim_final_tail_dbfs' in recipe:
            threshold = 10 ** (recipe['trim_final_tail_dbfs'] / 20)
            active = np.flatnonzero(np.abs(samples) >= threshold)
            if len(active):
                samples = samples[:min(len(samples), active[-1] + 89)]
                n = min(88, len(samples) // 10)
                samples[-n:] *= np.linspace(1, 0, n)
        path = HERE / 'masters' / (recipe['id'].replace('.', '_') + '.wav')
        channels = recipe.get('channels', 1)
        pcm = write_wave(path, samples, loop, channels)
        source_ids = sorted({layer['source'] for layer in recipe['layers'] if 'source' in layer})
        has_synth = any('synth' in layer for layer in recipe['layers'])
        cue = {key: recipe[key] for key in ['id', 'cue_id', 'tier', 'description']}
        cue.update(path=path.relative_to(REPO).as_posix(), loop=loop,
                   source_ids=source_ids, recommended_gain=recipe.get('gain', 1.0),
                   production_source='game/audio/paint_exe/foley/recipes.json')
        cues.append(cue)
        provenance.append(dict(**cue, creator='ColourWars edit from credited recordings',
            license='CC0-1.0', release_use=True, redistribution=True,
            attribution='None required; creators credited voluntarily in sources.json',
            obtained='2026-10-14',
            recipe=recipe, modifications=('Mono fold-down, source-time excerpt, recorded-layer mix'
                + (' with deterministic Python DSP synthesis' if has_synth else '')
                + ', speed/filter edits as listed, DC removal, polyphase resampling, RMS/peak mastering; '
                + ('continuous overlap loop and smpl region' if loop else 'onset trim and short edge fades')),
            export=f'PCM signed 16-bit little-endian {channels}-channel WAV, 44100 Hz',
            sha256=digest(path), frames=len(pcm), duration_seconds=len(pcm)/RATE,
            peak_dbfs=20 * math.log10(max(np.max(np.abs(pcm.astype(float))) / 32768, 1e-12)),
            rms_dbfs=20 * math.log10(max(np.sqrt(np.mean((pcm.astype(float)/32768)**2)), 1e-12)),
            loop_start=0 if loop else None, loop_end_inclusive=len(pcm)-1 if loop else None,
            review_status=('Shipped for attended listening; master hash in ../acceptance.json.'
                if recipe['id'] in pending else 'Technical production record; current author acceptance is in ../acceptance.json; in-game acceptance (ROAD#3) was waived on 2026-11-05, not performed')))
    (HERE / 'cues.json').write_text(json.dumps({'version': 1, 'cues': cues}, indent=2)+'\n')
    (HERE / 'PROVENANCE.json').write_text(json.dumps({'version': 1, 'assets': provenance}, indent=2)+'\n')
    print(f'Rendered {len(cues)} foley candidates from {len(needed)} retained recordings.')


if __name__ == '__main__':
    main()
