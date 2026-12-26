"""Exercise publication integrity, optional fallback and incremental staging."""

from __future__ import annotations

import hashlib
import contextlib
import io
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest
from unittest import mock

import audio_pipeline as pipeline
import publish_runtime_bank as publication


ROOT = pipeline.REPOSITORY


class RuntimeBankChecks(unittest.TestCase):
    def test_publication_failure_uses_stderr(self) -> None:
        stdout, stderr = io.StringIO(), io.StringIO()
        with mock.patch("sys.argv", ["publish_runtime_bank.py"]), \
                mock.patch.object(publication, "publish", side_effect=pipeline.InvalidAudio("broken receipt")), \
                contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            self.assertEqual(publication.main(), 1)
        self.assertEqual(stdout.getvalue(), "")
        self.assertIn("Runtime bank publication failed: broken receipt", stderr.getvalue())

    def setUp(self) -> None:
        self.scratch = tempfile.TemporaryDirectory()
        self.folder = Path(self.scratch.name)
        self.bank = self.folder / "paint_exe.xwb"
        self.bank.write_bytes(b"accepted fixture bank")
        self.receipt = self.folder / "receipt.json"
        self.receipt.write_text(json.dumps({"bytes": self.bank.stat().st_size,
            "sha256": pipeline.sha256(self.bank), "waves": ["ui.confirm"]}), encoding="utf-8")
        self.definition = {"waves": ["ui.confirm"], "create_effect_instance_for_each_wave": False,
                           "sound_effect_instances": [{"name": "probe", "wave": "ui.confirm"}]}
        self.write_definition()

    def tearDown(self) -> None:
        self.scratch.cleanup()

    def write_definition(self) -> None:
        (self.folder / "paint_exe.json").write_text(json.dumps(self.definition), encoding="utf-8")

    def check(self, *, require: bool = False) -> subprocess.CompletedProcess:
        return subprocess.run(["cmake", f"-DBANK_DIR={self.folder}", f"-DRECEIPT={self.receipt}",
            f"-DREQUIRE_BANK={'ON' if require else 'OFF'}", "-P", str(ROOT / "cmake/check_wave_bank.cmake")],
            text=True, capture_output=True)

    def test_hash_and_definition_are_checked(self) -> None:
        self.assertEqual(self.check().returncode, 0)
        self.bank.write_bytes(b"different bank")
        result = self.check()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("differs from its accepted build receipt", result.stderr)
        self.definition["waves"] = ["misspelt.confirm"]
        self.write_definition()
        result = self.check()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("differs from accepted bank entry", result.stderr)

    def test_implicit_and_invalid_effects_are_rejected(self) -> None:
        self.definition["create_effect_instance_for_each_wave"] = True
        self.write_definition()
        self.assertIn("must be named explicitly", self.check().stderr)
        self.definition["create_effect_instance_for_each_wave"] = False
        self.definition["sound_effect_instances"][0]["wave"] = "missing.wave"
        self.write_definition()
        self.assertIn("invalid or duplicate effect", self.check().stderr)
        self.definition["sound_effect_instances"] = [{"name": "probe", "wave": "ui.confirm"}] * 2
        self.write_definition()
        self.assertIn("invalid or duplicate effect", self.check().stderr)

    def test_optional_missing_bank_passes_but_audible_release_requires_it(self) -> None:
        self.bank.unlink()
        result = self.check()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("optional silent fallback", result.stdout)
        self.assertIn("audible release requires", self.check(require=True).stderr)

    def test_incremental_staging_removes_legacy_and_absent_bank(self) -> None:
        # Exercise the shared content mirror used by game builds, including
        # stale audio removal and optional-bank remove/restore, without
        # modifying the tracked bank or either configured build directory.
        result = subprocess.run(["cmake", f"-DTEST_DIR={self.folder}", "-P",
            str(ROOT / "cmake/check_runtime_staging.cmake")], text=True, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("Runtime staging checks passed", result.stdout)

    def test_publisher_requires_the_exact_accepted_master_set(self) -> None:
        manifest = {"cues": [{"id": "ui.confirm"}]}
        report = {"cues": [{"id": "ui.confirm", "sha256": "accepted"}]}
        acceptance = {"status": "accepted", "master_sha256": {"ui.confirm": "accepted"}}
        self.assertEqual(publication.runtime_masters(manifest, report, acceptance), {"ui.confirm": "accepted"})
        report["cues"][0]["sha256"] = "changed"
        with self.assertRaisesRegex(pipeline.InvalidAudio, "runtime master hashes differ"):
            publication.runtime_masters(manifest, report, acceptance)

    def test_new_runtime_cue_requires_its_own_hash_and_keeps_accepted_hashes(self) -> None:
        manifest = {"cues": [{"id": "ui.confirm"}, {"id": "umbrella.shot"}]}
        report = {"cues": [{"id": "ui.confirm", "sha256": "accepted"}, {"id": "umbrella.shot", "sha256": "new"}]}
        record = {"status": "accepted", "master_sha256": {"ui.confirm": "accepted"}}
        with self.assertRaisesRegex(pipeline.InvalidAudio, "runtime master hashes differ"):
            publication.runtime_masters(manifest, report, record)
        record["pending_listening_master_sha256"] = {"umbrella.shot": "new"}
        self.assertEqual(publication.runtime_masters(manifest, report, record),
                         {"ui.confirm": "accepted", "umbrella.shot": "new"})
        record["pending_listening_master_sha256"]["ui.confirm"] = "new"
        with self.assertRaisesRegex(pipeline.InvalidAudio, "accepted and pending listening"):
            publication.runtime_masters(manifest, report, record)

    def test_tracked_bank_names_and_hash_match_accepted_receipt(self) -> None:
        receipt = json.loads((ROOT / "scripts/audio/runtime-bank.json").read_text(encoding="utf-8"))
        acceptance = json.loads((ROOT / "game/audio/paint_exe/acceptance.json").read_text(encoding="utf-8"))
        bank = (ROOT / "game/content/sounds/paint_exe.xwb").read_bytes()
        self.assertEqual(hashlib.sha256(bank).hexdigest(), receipt["sha256"])
        self.assertEqual(len(bank), receipt["bytes"])
        self.assertEqual(receipt["accepted_master_sha256"], acceptance["master_sha256"])
        self.assertEqual(receipt["pending_listening_master_sha256"], acceptance["pending_listening_master_sha256"])
        self.assertEqual(struct.unpack_from("<3I", bank), (0x444E4257, 46, 44))
        metadata, _ = struct.unpack_from("<II", bank, 12)
        flags, count, _, entry_size, name_size, _, _, build_time = struct.unpack_from("<II64sIIIIQ", bank, metadata)
        self.assertEqual(build_time, 0, "XWBTool's wall clock leaked into the reproducible bank")
        self.assertEqual((flags, count, entry_size, name_size), (65536, 108, 24, 64))
        names_at, names_size = struct.unpack_from("<II", bank, 36)
        self.assertEqual(names_size, count * name_size)
        names = [bank[names_at + i * name_size:names_at + (i + 1) * name_size].rstrip(b"\0").decode("ascii")
                 for i in range(count)]
        self.assertEqual(names, receipt["waves"])
        entries_at, _ = struct.unpack_from("<II", bank, 20)
        for index, name in enumerate(names):
            if not name.startswith("music."):
                continue
            _, fmt, _, _, start, length = struct.unpack_from("<6I", bank, entries_at + index * entry_size)
            self.assertEqual(fmt & 3, 2, name)
            self.assertEqual((fmt >> 2) & 7, 2, name)
            self.assertEqual(((fmt >> 23) & 255) + 22, 262, name)
            self.assertEqual(start % 512, 0, name)
            self.assertEqual(length % 512, 0, name)
        music_streams = receipt["music_streams"]
        self.assertEqual(len(music_streams), 7)
        for stream in music_streams:
            ogg = (ROOT / "game/content/music" / stream["file"]).read_bytes()
            self.assertEqual(len(ogg), stream["bytes"], stream["id"])
            self.assertEqual(hashlib.sha256(ogg).hexdigest(), stream["sha256"], stream["id"])

    def test_check_music_streams_cmake_validates_absent_and_corrupt_streams(self):
        script = ROOT / "cmake/check_music_streams.cmake"
        music_dir = ROOT / "game/content/music"
        ok = subprocess.run(
            ["cmake", f"-DMUSIC_DIR={music_dir}", "-DREQUIRE_MUSIC=ON", "-P", str(script)],
            capture_output=True, text=True, check=False,
        )
        self.assertEqual(ok.returncode, 0, ok.stdout + ok.stderr)
        with tempfile.TemporaryDirectory() as temp:
            empty = Path(temp) / "empty"
            empty.mkdir()
            opt = subprocess.run(
                ["cmake", f"-DMUSIC_DIR={empty}", "-P", str(script)],
                capture_output=True, text=True, check=False,
            )
            self.assertEqual(opt.returncode, 0, opt.stdout + opt.stderr)
            self.assertIn("optional silent fallback", opt.stdout + opt.stderr)
            req = subprocess.run(
                ["cmake", f"-DMUSIC_DIR={empty}", "-DREQUIRE_MUSIC=ON", "-P", str(script)],
                capture_output=True, text=True, check=False,
            )
            self.assertNotEqual(req.returncode, 0)
            corrupt = Path(temp) / "corrupt"
            corrupt.mkdir()
            receipt = json.loads((ROOT / "scripts/audio/runtime-bank.json").read_text(encoding="utf-8"))
            first_file = receipt["music_streams"][0]["file"]
            (corrupt / first_file).write_bytes(b"corrupt")
            bad = subprocess.run(
                ["cmake", f"-DMUSIC_DIR={corrupt}", "-P", str(script)],
                capture_output=True, text=True, check=False,
            )
            self.assertNotEqual(bad.returncode, 0)
            self.assertIn("differs from its accepted build receipt", " ".join((bad.stdout + bad.stderr).split()))


if __name__ == "__main__":
    unittest.main()
