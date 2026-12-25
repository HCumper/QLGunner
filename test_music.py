"""Launcher regressions for optional title music. Run with python -m unittest test_music."""
from contextlib import redirect_stderr
import io
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import build


class MusicTests(unittest.TestCase):
    def setUp(self):
        scratch = build.WORK.with_name("gunner-music-tests")
        scratch.mkdir(parents=True, exist_ok=True)
        folder = tempfile.TemporaryDirectory(dir=scratch)
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.target = self.root / "titlepcm"
        self.stage = self.root / "titlepcm.part"
        self.source = self.root / "title.wav"
        self.source.touch()
        self.target.write_bytes(b"stale")

    def prepare(self):
        with redirect_stderr(io.StringIO()):
            return build.prepare_music(self.root, self.target)

    def test_missing_source_skips_stale_music(self):
        self.source.unlink()
        self.assertFalse(self.prepare())
        self.assertIn(b"game_bin,#4;'skip'", build.guest_script(["main"], False, True, False))

    def test_failed_conversion_never_publishes_a_partial_stream(self):
        for error in (FileNotFoundError(), PermissionError(), subprocess.TimeoutExpired("ffmpeg", 5),
                      subprocess.CalledProcessError(1, "ffmpeg")):
            def fail(args, **kwargs):
                self.assertGreater(kwargs["timeout"], 0)
                Path(args[-1]).write_bytes(b"partial")
                raise error

            with self.subTest(error=error), patch("build.subprocess.run", side_effect=fail):
                self.assertFalse(self.prepare())
                self.assertFalse(self.stage.exists())
                self.assertEqual(self.target.read_bytes(), b"stale")

    def test_empty_or_incomplete_output(self):
        for data in (b"", b"\x80"):
            with patch("build.subprocess.run", side_effect=lambda args, **kw: Path(args[-1]).write_bytes(data)):
                self.assertFalse(self.prepare())
                self.assertFalse(self.stage.exists())

    def test_locked_files(self):
        with patch.object(Path, "unlink", side_effect=PermissionError()):
            self.assertFalse(self.prepare())
            build.discard_music(self.target)
        with patch.object(Path, "replace", side_effect=PermissionError()), \
             patch("build.subprocess.run", side_effect=lambda args, **kw: Path(args[-1]).write_bytes(bytes(800))):
            self.assertFalse(self.prepare())
            self.assertFalse(self.stage.exists())

    def test_success_replaces_old_file_and_pads_last_block(self):
        with patch("build.subprocess.run", side_effect=lambda args, **kw: Path(args[-1]).write_bytes(bytes(802))):
            self.assertTrue(self.prepare())
        self.assertEqual(self.target.read_bytes(), bytes(802) + b"\x80" * 798)
        self.assertFalse(self.stage.exists())


if __name__ == "__main__":
    unittest.main()
