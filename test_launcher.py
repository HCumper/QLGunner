"""Windows launcher checks. All writes go to a private test directory."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import build


class LauncherTests(unittest.TestCase):
    def setUp(self):
        scratch = build.WORK.parent / "gunner-launch-tests"
        scratch.mkdir(parents=True, exist_ok=True)
        folder = tempfile.TemporaryDirectory(dir=scratch)
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.work = self.root / "work"
        self.work.mkdir()
        self.ini = self.root / "local.ini"
        self.ini.write_text("[paths]\nwork=work\nsaves=data\noutput=release\n"
                            "archive=missing.zip\nsmsq_qem=loader\nqem=emu\nqpc=qpc\n")
        self.release = self.root / "release"
        self.release.write_bytes(build.HEADER + bytes([0,1,0,0,16,0]) + bytes(10) + b"J\xfb")
        for key in ("WORK", "SAVES", "OUTPUT", "QPC", "QEM", "ARCHIVE", "SMSQ_QEM", "TITLE_PCM"):
            self.enter_patch(patch.object(build, key, getattr(build, key)))

    def enter_patch(self, p):
        mock = p.start()
        self.addCleanup(p.stop)
        return mock

    def launch(self, *args):
        with patch.object(sys, "argv", ["build.py", "--config", str(self.ini), *args]):
            build.main()

    def test_qpc_prebuilt_skips_tools_and_honours_overrides(self):
        run = self.enter_patch(patch.object(build, "run_qpc"))
        self.enter_patch(patch.object(build, "prepare_music", return_value=False))
        tools = self.enter_patch(patch.object(build, "install_tools"))
        child = self.enter_patch(patch.object(build, "run_checked"))
        self.enter_patch(patch.object(build, "validate"))
        self.launch("--prebuilt", "--run", "--qpc", str(self.root / "custom"))
        run.assert_called_once_with(self.root / "custom", True)
        child.assert_not_called()
        tools.assert_not_called()
        self.assertEqual((self.work / "game_bin").read_bytes(), self.release.read_bytes())
        script = (self.work / "build_bas").read_text()
        self.assertIn("game_bin,#4;'skip'", script)
        self.assertNotIn("qmac", script)
        self.assertNotIn("qlink", script)
        self.assertIn(str(self.root / "data"), (self.work / "build.ini").read_text())

    def test_qem_prebuilt_needs_no_qpc_or_archive(self):
        (self.root / "loader").write_bytes(b"test loader")
        (self.root / "emu").mkdir()
        (self.root / "emu" / "QemuLator.exe").touch()
        self.enter_patch(patch.object(build, "prepare_music", return_value=False))
        child = self.enter_patch(patch.object(build, "run_checked"))
        qpc = self.enter_patch(patch.object(build, "run_qpc"))
        self.launch("--prebuilt", "--qemulator")
        qpc.assert_not_called()
        child.assert_called_once()
        drive = self.work / "qem" / "win1"
        self.assertEqual((drive / "gunner").read_bytes(), self.release.read_bytes())
        self.assertEqual((drive / "SMSQ_QEM").read_bytes(), b"test loader")
        self.assertIn("EW win1_gunner;'skip'", (drive / "boot").read_text())

    def test_second_launcher_reports_the_busy_session(self):
        with (self.work / "build.lock").open("a+b") as lock:
            build.acquire_lock(lock)
            result = subprocess.run([sys.executable, "-B", build.__file__, "--prebuilt", "--run",
                                     "--config", str(self.ini)], capture_output=True, text=True, timeout=10)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("already running or building", result.stderr)
        self.assertNotIn("Traceback", result.stderr)

    def test_both_play_modes_use_native_blocks_and_clean_up(self):
        # The compact track takes priority over the full recording.
        data = bytes((1, 2, 3, 0)) + bytes(1020)
        (self.root / "titleadp").write_bytes(data)
        (self.root / "title.wav").touch()
        (self.root / "loader").write_bytes(b"test loader")
        (self.root / "emu").mkdir()
        (self.root / "emu" / "QemuLator.exe").touch()
        self.enter_patch(patch.object(build, "ROOT", self.root))
        self.enter_patch(patch.object(build, "validate"))
        ffmpeg = self.enter_patch(patch("build.subprocess.run"))

        def check(drive, script, command):
            self.assertIn(command, (drive / script).read_text())
            self.assertEqual((drive / "titleadp").read_bytes(), data)
            self.assertFalse((drive / "titlepcm").exists())

        qem_drive = self.work / "qem" / "win1"
        with patch.object(build, "run_qpc", side_effect=lambda *a: check(
                self.work, "build_bas", "game_bin,#4;'live'")) as qpc:
            self.launch("--prebuilt", "--run")
            qpc.assert_called_once()
        with patch.object(build, "run_checked", side_effect=lambda *a, **kw: check(
                qem_drive, "boot", "130 EW win1_gunner\n")) as qem:
            self.launch("--prebuilt", "--qemulator")
            qem.assert_called_once()
        ffmpeg.assert_not_called()
        for drive in (self.work, qem_drive):
            self.assertFalse((drive / "titleadp").exists())
        self.assertEqual((self.root / "titleadp").read_bytes(), data)

    def test_failed_art_and_emulator_have_clear_errors(self):
        for label in ("Generating artwork", "Q-emuLator"):
            with self.subTest(label=label), self.assertRaisesRegex(RuntimeError, label + " failed with exit code 7"):
                build.run_checked(label, [sys.executable, "-B", "-c", "raise SystemExit(7)"])

    def test_missing_prebuilt_does_not_silently_build(self):
        with self.assertRaisesRegex(RuntimeError, "Game executable missing"):
            self.launch("--prebuilt", "--run", "--output", str(self.root / "absent"))

    def test_shortcuts_play_prebuilt(self):
        self.assertEqual(build.OUTPUT, build.ROOT / "gunner_exe")
        for name, option in [("Play.cmd", "--run"), ("Play-QemuLator.cmd", "--qemulator")]:
            self.assertIn(f'--prebuilt {option} --output "%~dp0gunner_exe" %*',
                          (build.ROOT / name).read_text())


if __name__ == "__main__":
    unittest.main()
