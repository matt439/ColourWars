"""Publish the technically checked, hash-pinned bank without re-encoding its masters.

    python scripts/audio/audio_pipeline.py build
    python scripts/audio/publish_runtime_bank.py

Normal CMake builds only verify the published artifact and its receipt. Python
and FFmpeg belong to this explicit authoring workflow, not the game build.
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import shutil
import sys

import audio_pipeline as pipeline


def runtime_masters(manifest: dict, report: dict, acceptance: dict) -> dict[str, str]:
    measured = {cue["id"]: cue["sha256"] for cue in report["cues"]}
    pipeline.require(acceptance.get("status") == "accepted", "production set is not accepted")
    pipeline.require(pipeline.runtime_master_hashes(acceptance) == measured,
                     "runtime master hashes differ from the current production set")
    pipeline.require([cue["id"] for cue in manifest["cues"]] == [cue["id"] for cue in report["cues"]],
                     "production report cue order differs")
    return measured


def publish(output: Path, root: Path = pipeline.REPOSITORY) -> dict:
    production = root / "game/audio/paint_exe"
    manifest, measured = pipeline.validate(production / "cues.json", production / "sources.json", root)
    acceptance = json.loads((production / "acceptance.json").read_text(encoding="utf-8-sig"))
    masters = runtime_masters(manifest, measured, acceptance)
    report = json.loads((output / "build-report.json").read_text(encoding="utf-8-sig"))
    pipeline.require(report.get("warnings") == [], "build report contains technical listening flags")
    pipeline.require({cue["id"]: cue["sha256"] for cue in report["exports"]} == masters,
                     "encoded bank was built from different masters")
    bank_exports = report["bank_exports"]
    stream_exports = report["music_streams"]
    source = output / "paint_exe.xwb"
    bank = pipeline.inspect_bank(source, bank_exports)
    pipeline.require(bank["sha256"] == report["bank"]["sha256"], "bank differs from its build report")
    music_dir = root / "game/content/music"
    music_dir.mkdir(parents=True, exist_ok=True)
    music_receipt = []
    for stream in stream_exports:
        ogg_source = Path(stream["export_path"])
        pipeline.require(ogg_source.is_file(), f"missing exported music stream: {ogg_source}")
        actual_sha = pipeline.sha256(ogg_source)
        actual_bytes = ogg_source.stat().st_size
        pipeline.require(actual_sha == stream["export_sha256"] and actual_bytes == stream["export_bytes"],
                         f"music stream differs from build report: {stream['id']}")
        shutil.copyfile(ogg_source, music_dir / f"{stream['id']}.ogg")
        music_receipt.append({
            "id": stream["id"],
            "file": f"{stream['id']}.ogg",
            "bytes": actual_bytes,
            "sha256": actual_sha,
            "master_sha256": stream["sha256"],
        })
    receipt = {"version": 2, "bank": "paint_exe.xwb", "bytes": bank["bytes"],
               "sha256": bank["sha256"], "waves": [exported["id"] for exported in bank_exports],
               "music_streams": music_receipt,
               "accepted_master_sha256": acceptance["master_sha256"],
               "pending_listening_master_sha256": acceptance.get("pending_listening_master_sha256", {}),
               "music_encoding": {"format": "Ogg Vorbis (-q:a 6) for looping tracks; MS-ADPCM for one-shot stings",
                                  "samples_per_block": pipeline.ADPCM_FRAMES_PER_BLOCK,
                                  "stereo_block_bytes": 2 * pipeline.ADPCM_BYTES_PER_CHANNEL,
                                  "loop_padding": f"Hold the first boundary sample for at most {pipeline.ADPCM_FRAMES_PER_BLOCK - 1} derived frames; accepted masters remain unchanged.",
                                  "encoder": f"FFmpeg libvorbis -q:a 6 (loops); FFmpeg {pipeline.FFMPEG_ADPCM_WINDOW_FRAMES}-frame overlapping windows (stings)."},
               "music_exports": [{key: exported[key] for key in
                   ("id", "sha256", "export_sha256", "frames", "export_frames", "padding_frames",
                    "loop_start", "loop_length", "decoded")}
                   for exported in bank_exports if exported["id"].startswith("music.")],
               "warnings": report["warnings"], "tools": report["tools"]}
    shutil.copyfile(source, root / "game/content/sounds/paint_exe.xwb")
    definition_path = root / "game/content/sounds/paint_exe.json"
    definition = json.loads(definition_path.read_text(encoding="utf-8"))
    bank_waves = [exported["id"] for exported in bank_exports]
    bank_wave_set = set(bank_waves)
    definition["waves"] = bank_waves
    definition["sound_effect_instances"] = [
        instance for instance in definition.get("sound_effect_instances", [])
        if instance.get("wave") in bank_wave_set
    ]
    definition_path.write_text(json.dumps(definition, indent=2) + "\n", encoding="utf-8")
    (root / "scripts/audio/runtime-bank.json").write_text(
        json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    return receipt


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=pipeline.REPOSITORY / "out/audio-production")
    args = parser.parse_args()
    try:
        receipt = publish(args.output.resolve())
        print(f"Published {len(receipt['waves'])} runtime waves ({receipt['bytes']:,} bytes).")
        return 0
    except (pipeline.InvalidAudio, OSError, ValueError, KeyError) as error:
        print(f"Runtime bank publication failed: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
