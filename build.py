"""Play, test or build Anti-Aircraft Gunner for QPC2 and Q-emuLator."""
import argparse
import configparser
import ctypes
import hashlib
from ctypes import wintypes
import msvcrt
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import time
import zipfile

ROOT = Path(__file__).resolve().parent
WORKSPACE = ROOT.parent / "codex-workspace"
WORK = (WORKSPACE / ".scratch" / "qmac-gunner" if WORKSPACE.is_dir()
        else Path(os.environ.get("LOCALAPPDATA", ROOT)) / "Anti-Aircraft Gunner" / "work")
OUTPUT = ROOT / "gunner_exe"
EXAMPLE_DIR = WORKSPACE / "artifacts" / "qlgame" if WORKSPACE.is_dir() else ROOT
ARCHIVE = ROOT / "qmac106.zip"
QPC = ROOT / "qpc"
if not QPC.is_dir() and (ROOT.parent / "QLChat" / "runtime" / "qpc").is_dir():
    QPC = ROOT.parent / "QLChat" / "runtime" / "qpc"
QEM = Path(os.environ.get("ProgramFiles(x86)", ROOT)) / "Q-emuLator"
SMSQ_QEM = ROOT / "runtime" / "SMSQ_QEM"
SAVES = ROOT / "saves"
HEADER = b"]!QDOS File Header\x00\x0f"
DISPLAY = "QPC 800x600 type 32 stride 1600"
TITLE_PCM = WORK / "titlepcm"
MUSIC_TIMEOUT = 5
QPC_SIZES = ((800, 600), (1024, 512), (512, 384), (512, 256))
QEM_SIZES = ((1024, 768), (1024, 512), (512, 256))


def discard_music(path):
    """A locked music file must never prevent startup or mask a game error."""
    try:
        path.unlink(missing_ok=True)
    except OSError:
        pass


def prepare_music(folder, target):
    """Publish only a complete stream. False tells the job to ignore even a stale target."""
    stage = target.with_name(target.name + ".part")
    compact = target.with_name("titleadp")
    try:
        source = folder / "titleadp"
        if source.is_file():
            # Copy compressed blocks unchanged. The QL decodes them during play.
            stage.unlink(missing_ok=True)
            with source.open("rb") as src, stage.open("xb") as dst:
                while block := src.read(1024):
                    if len(block) != 1024 or block[2] > 88 or block[3]:
                        raise ValueError("Invalid IMA ADPCM block")
                    dst.write(block)
                if not dst.tell():
                    raise ValueError("Empty ADPCM stream")
            stage.replace(compact)
            return True
        # The QL checks titleadp first. Never let an old copy shadow new PCM.
        compact.unlink(missing_ok=True)
        for suffix in ("wav", "mp3", "flac", "ogg"):
            source = folder / f"title.{suffix}"
            if not source.is_file():
                continue
            stage.unlink(missing_ok=True)
            subprocess.run(["ffmpeg", "-nostdin", "-n", "-xerror", "-v", "error", "-protocol_whitelist", "file",
                            "-f", suffix, "-i", source, "-map", "0:a:0", "-ac", "2",
                            "-ar", "20000", "-f", "u8", stage], check=True, timeout=MUSIC_TIMEOUT,
                            stderr=subprocess.DEVNULL)
            size = stage.stat().st_size
            if not size or size % 2:
                raise ValueError("Empty or incomplete stereo recording")
            with stage.open("ab") as output:
                output.write(b"\x80" * (-size % 800))
            stage.replace(target)
            return True
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f"Skipping title music ({type(error).__name__}).", file=sys.stderr)
    finally:
        discard_music(stage)
    return False


def boot_disk(program):
    # Minimal QLWA volume, 512 clusters of 4 sectors. Cluster 0 holds
    # the allocation map, cluster 1 the root and cluster 2 the boot file.
    data = program.encode("ascii")
    if len(data) > 2048 - 64:
        raise ValueError("Boot exceeds one cluster")
    disk = bytearray(1024 * 1024)
    struct.pack_into(">4sH20s14HI", disk, 0, b"QLWA", 4,
                     b"WIN1".ljust(20), 0, 0x5147, 2, 0, 4, 0, 0, 0, 512,
                     509, 3, 1, 3, 1, 128)
    for index in range(3, 511):
        struct.pack_into(">H", disk, 64 + 2*index, index + 1)
    entry = 2048 + 64
    struct.pack_into(">I10xH4s", disk, entry, 64 + len(data), 4, b"boot")
    struct.pack_into(">HH", disk, entry + 56, 1, 2)
    disk[4160:4160+len(data)] = data
    return disk


def install_tools(path):
    if not path.is_file():
        raise RuntimeError(f"QMAC archive missing at {path}. Set --archive or play using --prebuilt")
    with zipfile.ZipFile(path) as archive:
        for name in ("QMAC", "QLINK"):
            info = archive.getinfo(name)
            # Preserve executable type and dataspace from the QDOS ZIP extra field.
            if info.extra[4:12] != b"QDOS02\0\0" or info.extra[17:18] != b"\x01":
                raise ValueError(f"Missing QDOS executable metadata for {name} in {path}")
            header = HEADER + info.extra[16:22] + bytes(4)
            (WORK / name.lower()).write_bytes(header + archive.read(name))


def guest_script(modules, test, run, music=True, prebuilt=False, adpcm=False):
    lines = [
        "DATA_USE 'dos1_'", "PROG_USE 'dos1_'", "OPEN_NEW #3,dos1_log",
        "WHEN ERRor", "  PRINT #3;'SMSQ/E error at line ';ERLIN",
        "  CLOSE #3", "  QPC_EXIT", "END WHEN",
        "PRINT #3;'QPC ';SCR_XLIM;'x';SCR_YLIM;' type ';DISP_TYPE;' stride ';SCR_LLEN",
    ]

    def execute(label, command):
        lines.extend([f"EW dos1_{command}", "rc=Q_ERR",
                      f"PRINT #3;'{label} exit ';rc", "IF rc<>0 THEN GO TO 32000"])

    if not prebuilt:
        for name in modules:
            execute(name, f"qmac,#3;'{name}_asm {name}_list {name}_rel -link -errors -nowinds -qerror'")
        execute("QLINK", "qlink,#3;'-with game -list -nowinds -qerror'")
    if test:
        lines.append("OPEN_NEW #4,dos1_result")
        execute("Job", "game_bin,#4;'adpt'" if adpcm else "game_bin,#4;'test'")
        lines.append("CLOSE #4")
        if modules == ["main"] and not adpcm:
            for w, h in QPC_SIZES:
                if (w, h) != QPC_SIZES[0]:
                    lines.append(f"DISP_COLOUR 3,{w},{h}")
                lines.extend(["PRINT #3;SCR_XLIM;'x';SCR_YLIM;' format ';DISP_TYPE",
                              f"OPEN_NEW #4,dos1_view{h}"])
                execute(f"View{h}", "game_bin,#4;'size'")
                lines.append("CLOSE #4")
    elif run and modules == ["main"]:
        lines.append("OPEN_NEW #4,dos1_result")
        mode = "live" if music else "skip"
        execute("Job", f"game_bin,#4;'{mode}'")
        lines.append("CLOSE #4")
    elif run:
        execute("Job", "game_bin")
    lines.append("PRINT #3;'BUILD COMPLETE'")
    script = "".join(f"{i*10} {line}\n" for i, line in enumerate(lines, 10))
    return (script + "32000 CLOSE #3\n32010 QPC_EXIT\n").encode("ascii")


def risk_table(*entries):
    rows = b"".join(struct.pack(">I3sx", value, tag) for value, tag in entries)
    return b"AAG2" + bytes(40) + rows.ljust(80, b"\0")


def test_files(drive, saves, adpcm=False):
    (drive / "titleadp").unlink(missing_ok=True)
    if adpcm:
        target = drive / "titlepcm"
        target.unlink(missing_ok=True)
        if not (ROOT / "titleadp").is_file() or not prepare_music(ROOT, target):
            raise RuntimeError("Supply a valid titleadp beside build.py for --test-adpcm")
        return
    # Two nearly silent blocks identifiable by their first stereo pair.
    (drive / "titlepcm").write_bytes(b"\x80" * 800 + b"\x81" + b"\x80" * 799)
    (drive / "shortpcm").write_bytes(b"\x80" * 799)
    (drive / "emptypcm").write_bytes(b"")
    (drive / "badindex").write_bytes(bytes((0,0,89,0)) + bytes(1020))
    (drive / "badpad").write_bytes(bytes((0,0,0,1)) + bytes(1020))
    (saves / "testscores").write_bytes(struct.pack(">4s5I", b"AAG1", 987650, 8900, 1500, 1100, 950))
    (saves / "riskboards").write_bytes(b"AAG2broken")
    (saves / "riskbackup").write_bytes(risk_table((4000, b"OLD")))
    (saves / "riskbad00").write_bytes(b"prior damage")
    for name in ("testboards", "testbackup", "teststage", "riskbad01", "riskstage"):
        (saves / name).unlink(missing_ok=True)


def prepare(src, archive, test, run, prebuilt=False, adpcm=False):
    music = False
    if prebuilt:
        modules = ["main"]
        job = read_job(OUTPUT)
    else:
        sources = sorted(src.glob("*.asm"), key=lambda p: (p.stem.lower() != "main", p.name))
        modules = [p.stem.lower() for p in sources]
        if not modules or modules[0] != "main":
            raise ValueError(f"Expected {src / 'main.asm'} as entry module")
        for name in modules:
            if not re.fullmatch("[a-z][a-z0-9_]{0,19}", name):
                raise ValueError(f"Invalid module name: {name}")
    for name in ("log", "game_bin", "game_map", "stage", "result"):
        (WORK / name).unlink(missing_ok=True)
    if prebuilt:
        (WORK / "game_bin").write_bytes(job)
    else:
        for source, name in zip(sources, modules):
            for suffix in ("_rel", "_list"):
                (WORK / (name + suffix)).unlink(missing_ok=True)
            (WORK / (name + "_asm")).write_bytes(source.read_text(encoding="ascii").encode("ascii"))
        if src.resolve() == ROOT / "src":
            run_checked("Generating artwork", [sys.executable, "-B", ROOT / "art.py", WORK], stderr=subprocess.PIPE)
            for include in src.glob("*.inc"):
                (WORK / (include.stem + "_in")).write_bytes(include.read_text(encoding="ascii").encode("ascii"))
        install_tools(archive)
        link = "filetype 1\ndata 4k\n" + "".join(f"input {m}\n" for m in modules)
        (WORK / "game_link").write_bytes(link.encode("ascii"))
    if run and modules == ["main"]:
        music = prepare_music(ROOT, TITLE_PCM)
    (WORK / "boot.win").write_bytes(boot_disk(
        "100 OPEN_NEW #4,dos1_stage\n110 PRINT #4;'boot'\n120 CLOSE #4\n130 LRUN dos1_build_bas\n"))
    (WORK / "build_bas").write_bytes(guest_script(modules, test, run, music, prebuilt, adpcm))
    saves = WORK / "test-scores" if test else SAVES
    saves.mkdir(parents=True, exist_ok=True)
    if test and modules == ["main"]:
        test_files(WORK, saves, adpcm)
        for _, h in QPC_SIZES:
            (WORK / f"view{h}").unlink(missing_ok=True)
    (WORK / "build.ini").write_text(f"""[General]
CountryCode=44
ShowDialog=0
NoExitThroughX=0
TaskButton=0
[Keyboard]
KeyboardDriver=1
[Screen]
ScreenDriver=0
ScreenFilter=1
ColourDepth=3
ResolutionX=800
ResolutionY=600
WindowSizeX=800
WindowSizeY=600
WindowMode=1
[Emulation]
Memory=32
PowerManagement=1
[Boot]
BootFromFLP=0
BootFromWIN=1
[WIN]
WIN1={WORK / 'boot.win'}
AlwaysRemovable=1
[DOS]
DOS1={WORK}\\
DOS2={saves}\\
ConvertFileExtension=0
""", encoding="ascii")
    return modules


def accept_startup(pid):
    # Some QPC2 starts still present the configuration dialog when hidden.
    # Address only this child process's OK button. Never send global keystrokes.
    user = ctypes.WinDLL("user32")
    user.GetDlgItem.restype = wintypes.HWND
    user.GetDlgItem.argtypes = (wintypes.HWND, ctypes.c_int)
    user.GetWindowThreadProcessId.argtypes = (wintypes.HWND, ctypes.POINTER(wintypes.DWORD))
    user.GetWindowTextW.argtypes = (wintypes.HWND, wintypes.LPWSTR, ctypes.c_int)
    user.PostMessageW.argtypes = (wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM)

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def visit(hwnd, param):
        owner = wintypes.DWORD()
        user.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid:
            title = ctypes.create_unicode_buffer(128)
            user.GetWindowTextW(hwnd, title, len(title))
            if title.value.startswith("QPC configuration "):
                button = user.GetDlgItem(hwnd, 1)
                if button and user.GetWindowTextW(button, title, len(title)):
                    if title.value.replace("&", "") == "OK":
                        return not user.PostMessageW(hwnd, 0x111, 1, button)
        return True
    return not user.EnumWindows(visit, 0)


def run_qpc(qpc, run):
    if not all((qpc / name).is_file() for name in ("QPC2.exe", "smsqe.bin")):
        raise RuntimeError(f"QPC2 or smsqe.bin missing at {qpc}. Set --qpc to their folder")
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = 1 if run else subprocess.SW_HIDE
    with subprocess.Popen([qpc / "QPC2.exe", "-os", qpc / "smsqe.bin", "-ini", WORK / "build.ini"],
                          cwd=qpc, startupinfo=startup) as proc:
        try:
            for _ in range(80):
                if proc.poll() is not None or (WORK / "stage").exists() or accept_startup(proc.pid):
                    break
                time.sleep(.1)
            if proc.wait(timeout=None if run else 60):
                raise RuntimeError(f"QPC2 exited with code {proc.returncode}")
        except subprocess.TimeoutExpired:
            stage = "running build_bas" if (WORK / "stage").exists() else "booting SMSQ/E"
            raise RuntimeError(f"Timed out {stage}") from None
        finally:
            if proc.poll() is None:
                proc.kill()


def check_views(drive, sizes, q60, keep_frames):
    """Compare native dirty frames with a separately scaled full repaint."""
    def source_row(y, height):
        if height != 256:
            return y * 600 // height
        if y < 32:
            return 2*y
        if y >= 224:
            return 536 + 2*(y-224)
        return 64 + (y-32)*472//192

    for sw, sh in sizes:
        path = drive / f"view{sh}"
        label = f"{sw}x{sh} mode {32+q60}"
        w, h = min(800, sw), min(600, sh)
        with path.open("rb") as f:
            delay, mode, pitch, x, y, left, top = struct.unpack(">7H", f.read(14))
            if (mode, pitch, x, y, left, top) != (q60, 2*sw, w, h, (sw-w)//2, (sh-h)//2):
                raise RuntimeError(f"{label} incorrect viewport {(mode,pitch,x,y,left,top)}")
            if not 3 <= delay <= 50:
                raise RuntimeError(f"{label} scheduler returned {delay} ticks after a four-tick wait")
            offsets = [2*(x*800//w) for x in range(w)]
            counts = []
            for scene, tick, reload in (("title", 0, 0), ("shot", 9, 49), ("catch-up", 57, 1),
                                        ("ready", 58, 0), ("searchlights", 0, 0)):
                if tick:
                    state = struct.unpack(">8H", f.read(16))
                    if state != (tick, 400, 300, 1, 1, 0, 1, reload):
                        raise RuntimeError(f"{label} {scene} aim, input or reload mismatch {state}")
                masks = struct.unpack(">150H", f.read(300))
                tiles = sum((a | b).bit_count() for a, b in zip(masks[:75], masks[75:]))
                if (scene == "title" and tiles != 1200) or not 0 < tiles <= 1200:
                    raise RuntimeError(f"{label} {scene} incorrect dirty map")
                if scene != "title":
                    counts.append(tiles)
                native = f.read(w*h*2)
                full = f.read(960000)
                if len(full) != 960000 or len(native) != w*h*2:
                    raise RuntimeError(f"{label} {scene} truncated capture")
                for row in range(h):
                    start = 1600*source_row(row, h)
                    line = full[start:start+1600]
                    expected = line if w == 800 else b"".join(line[i:i+2] for i in offsets)
                    if native[row*w*2:(row+1)*w*2] != expected:
                        raise RuntimeError(f"{label} {scene} partial redraw mismatch on row {row}")
            border = struct.unpack(">4H4s", f.read(12))
            if border != (1, 2, 1, 0, b"PM-\0"):
                raise RuntimeError(f"{label} margin input mismatch {border}")
            if max(counts) >= 1200 or f.read(1):
                raise RuntimeError(f"{label} missed partial redraw or unexpected data")
        print(f"Verified {label} scheduler, aiming, margin input, 50-tick reload and five native frames. "
              f"Combat updated {min(counts)} to {max(counts)} of 1200 tiles.")
        if not keep_frames:
            path.unlink()


def check_gunner(path, *, q60=False, saves=None):
    """Check both the QL job state and the actual screen, not just the exit code."""
    from art import effect, glyphs

    def pixel(x, y):
        p = (800*y+x)*2
        return image[p:p+2]

    def rgb(n):
        if q60:
            return struct.pack(">H", (n & 0xf800) | (n >> 13 & 0x7c0) |
                               (n >> 2 & 0x3e) | (n >> 10 & 1))
        return struct.pack("<H", (n >> 8 & 0xf800) | (n >> 5 & 0x7e0) | (n >> 3 & 31))

    def sky_pixel(code):
        # The reference captures are little-endian RGB565.
        n = int.from_bytes(bytes.fromhex(code), "little")
        return rgb((n & 0xf800) << 8 | (n & 0x7e0) << 5 | (n & 31) << 3)

    def digits(x, y, expected, scale=2):
        for i, digit in enumerate(expected):
            for dx, column in enumerate(bytes.fromhex(glyphs[digit])):
                for dy in range(7):
                    lit = pixel(x+(i*6+dx)*scale,y+dy*scale) == rgb(0xfff0cc)
                    if lit != bool(column & (64 >> dy)):
                        raise RuntimeError(f"Expected {expected} at ({x},{y}) on tick {t}, digit {i+1}")

    lost_at = (243,214,78,177)  # impact tick for each gun, in emplacement order
    with path.open("rb") as frames:
        # At 0, 90, 180 and 360 seconds the guest runs 50 updates from the
        # same formation. The player's shell should always fly at full speed.
        ramp = 180 * 50
        opening = ramp // 2
        normal = opening + ramp
        for start in (0, ramp//2, ramp, 2*ramp):
            sample = frames.read(16)
            if len(sample) != 16:
                raise RuntimeError("Incomplete pace measurements")
            rates = [min(opening+start+i, normal) for i in range(50)]
            distance = sum(rates)
            elapsed = sum(range(opening, min(opening+start, normal))) % normal
            travelled = fall = drift = 0
            age = 1
            for rate in rates:
                elapsed += rate
                if travelled*3 >= 18*normal:  # Monoplane crossed its release point
                    fall += (2 + age//8)*rate
                    drift += 3*rate
                    age += elapsed//normal
                elapsed %= normal
                travelled += rate
            expected = (404, rates[-1], 100+6*distance//normal, 688-5*distance//normal,
                        676-distance//normal, 228+fall//normal, 3 if start < ramp else 4,
                        248+drift//(2*normal))
            actual = struct.unpack(">8H", sample)
            if actual != expected:
                raise RuntimeError(f"Pace at {start//50}s: expected {expected}, got {actual}")
        print("Verified opening pace, gradual acceleration, speed cap and unchanged shell flight.")
        for radius, age, damage in ((46, -12, 0), (47, 31, 2)):
            actual = struct.unpack(">hHHH", frames.read(8))
            expected = (age, 293, 333, damage)
            if actual != expected:
                raise RuntimeError(f"Bomb at {radius}px: expected {expected}, got {actual}")
        print("Verified drift at all paces, a 46-pixel interception and a 47-pixel miss over gun 02.")
        for pace, count in (("opening", 400), ("full", 170)):
            samples = list(struct.iter_unpack(">H2s", frames.read(4*count)))
            drops = [n for n, _ in samples]
            if 1 not in drops or drops != sorted(drops) or drops[-1] != 1:
                raise RuntimeError(f"Expected one stealth bomb at {pace} speed")
            drop = drops.index(1)
            visible = [i for i, (_, colour) in enumerate(samples) if colour == rgb(0x65ffef)]
            if visible != list(range(drop-50, drop+50)):
                raise RuntimeError(f"Stealth at {pace}: drop {drop}, visible {visible[:2]}..{visible[-2:]}")
        print("Verified stealth jet visibility for 50 frames before and 50 from release at both speeds.")
        for expected in [(1650,1,1,1,1,4,1650), (1650,1,0,1,1,4,1650),
                         (2750,7,7,7,1,6,500)]:
            actual = struct.unpack(">I6H", frames.read(16))
            if actual != expected:
                raise RuntimeError(f"Scoring trial: expected {expected}, got {actual}")
        print("Verified multiple targets, one double bonus, pre-release bonus and streak reset.")
        # The last bomb lands on the second update. The surviving pair earns
        # one payout, and the following wave starts after 150 frames.
        for t, wave, left, pause, size, gun in [(1,1,0,0,6,1), (2,1,0,150,8,1),
                                                (151,1,0,1,8,3), (152,2,8,0,8,3)]:
            stats = struct.unpack(">I9H", frames.read(22))
            payout = 0 if t == 1 else 1000
            expected = (payout,0,0,0,wave,left,payout,pause,size,payout//500)
            if stats != expected:
                raise RuntimeError(f"Wave transition {t}: expected {expected}, got {stats}")
            state = struct.unpack(">10H", frames.read(20))
            image = frames.read(960000)
            if state[4:8] != (gun,0,0,4 if t == 1 else 5):
                raise RuntimeError(f"Incorrect guns or firing between waves at {t}: {state}")
            digits(276,28,f"{wave:03d}")
            digits(488,536,"20" if t <= 2 else "17")
            if t > 1:
                digits(88,536,{2:"20",151:"18",152:"17"}[t])
            if pause:
                digits(358,192,"001",4)
                digits(366,254,"2")
                digits(518,254,"1000")
                digits(342,304,"002")
                digits(542,304,"08")
                digits(450,350,str((pause+49)//50),4)
            if t == 152:
                digits(550,570,"08")
        for wave, size in enumerate((8,10,12,14,16,18,18), start=2):
            actual = struct.unpack(">HI6H", frames.read(18))
            # Both guns now finish their first repair before wave 2 ends.
            expected = (size+(4 if wave%3 == 0 else 0),2000*wave-1000,0,0,0,wave,0,2000)
            if actual != expected:
                raise RuntimeError(f"Wave {wave}: expected {expected}, got {actual}")
        for expected in [(2250,1,1,1,1,0,2000), (2250,1,1,1,2,8,2000)]:
            actual = struct.unpack(">I6H",frames.read(16))
            if actual != expected:
                raise RuntimeError(f"Final interception: expected {expected}, got {actual}")
        print("Verified late impact and interception, bonus, 3-second break and aircraft counts through wave 8.")
        for expected in [(3,0,0,6,0,1,51,0), (3,0,0,4,0,0,50,0),
                         (1,0,1,4,0,50,50,0), (1,0,1,0,0,0,0,0),
                         (2,0,1,2,0,1250,0,0), (2,0,1,3,1000,1500,0,0)]:
            actual = struct.unpack(">4H4I", frames.read(24))
            if actual != expected:
                raise RuntimeError(f"Gun repairs: expected {expected}, got {actual}")
        print("Verified independent 20, 25 and 30 second repairs, repeat hits, reselection and firing.")
        for stage, height, pause in [(63,493,0),(-12,500,0),(-6,500,150)]:
            age, x, _, y, drops, countdown = struct.unpack(">h5H",frames.read(12))
            stats = struct.unpack(">I6H",frames.read(16))
            if (age,y,drops,countdown) != (stage,height,0,pause) or not 460 < x < 490:
                raise RuntimeError(f"Unexpected crash state: {age}, {x}, {y}, {drops}, {countdown}")
            if stats != (2500 if pause else 500,1,1,1,1,0,2000 if pause else 500):
                raise RuntimeError(f"Incorrect final aircraft score: {stats}")
        # At opening pace on wave 2 and full pace on waves 5 and 8, check
        # all three sprites at the leader and wing positions on screen.
        for t, wave, x, y, side, dx, dy, marker in [
                (300,2,267,238,1,30,-2,0xef9b3b),
                (90,5,392,124,-1,30,2,0xffed93),
                (200,8,358,354,1,0,-18,0xffdc76)]:
            state = struct.unpack(">10H",frames.read(20))
            image = frames.read(960000)
            digits(276,28,f"{wave:03d}")
            for px,py in ((x,y), (x-72*side,y-44), (x-72*side,y+44)):
                if pixel(px+dx,py+dy) != rgb(marker):
                    raise RuntimeError(f"Wave {wave} formation missing aircraft at {px},{py}")
            if wave == 2:
                stats = struct.unpack(">I6H",frames.read(16))
                planes = [struct.unpack(">12h",frames.read(24)) for _ in range(3)]
                # The upper wingman drops at x=199. The lower one is
                # downed with its bomb still aboard. Neither affects the lead.
                if stats != (300,1,1,1,2,7,300) or [
                        (p[0],p[1],p[4],p[6],p[9]) for p in planes] != [
                        (279,238,0,317,2),(207,194,0,-1,2),(207,282,35,620,2)]:
                    raise RuntimeError(f"Unexpected wingman hit: {stats}, {planes}")
        print("Verified three V formations, independent drops, wingman scoring and surviving aircraft.")
        for t, wave, left, score, shots, kills, drops, award in [
                (80,3,10,0,0,0,0,0), (176,3,10,100,1,0,5,100),
                (187,6,15,650,2,1,2,550), (110,3,9,750,2,1,0,650)]:
            stats = struct.unpack(">I6H",frames.read(16))
            state = struct.unpack(">10H",frames.read(20))
            image = frames.read(960000)
            if stats != (score,shots,shots,shots,wave,left,award) or state[5:9] != (kills,shots,0,drops):
                raise RuntimeError(f"Bomber on wave {wave} frame {t}: {stats}, {state}")
            digits(20,28,f"{score:08d}")
            if not kills:
                x = -74+3*t
                for dx, colour in zip((-12,8), (0xff7036,0x405571) if shots else (0xffbf47,0xffbf47)):
                    if pixel(x+dx,178) != rgb(colour):
                        raise RuntimeError(f"Incorrect bomber armour at {t}")
            for i in range(drops):
                age = t - (126 if wave == 3 else 153) - 12*i
                bx = (304+36*i+3*age//2) if wave == 3 else (415-36*i-3*age//2)
                by = 234 + sum(2+j//8 for j in range(1,age+1))
                if not any(pixel(u,by+5)==rgb(0xff6639) for u in range(bx-5,bx+6)):
                    raise RuntimeError(f"Missing bomber release {i+1} at {bx},{by} on wave {wave}")
        print("Verified five-bomb stick, two-hit armour, interrupted stick and pre-drop kill.")
        # Follow the nose through the dive, release, level flight and pull-up.
        # Repeat at opening pace with gun 02 already out, then defend gun 02.
        for t, wave, x, y, nose, bomb, damage, score in [
                (100,4,444,208,(-16,24),(0,0,0),0,0),
                (120,4,364,334,(-22,18),(9,364,364),0,0),
                (136,4,300,376,(-32,0),(25,332,422),0,0),
                (152,4,236,334,(-22,-24),(-12,300,510),2,0),
                (440,7,571,325,(14,-28),(-7,499,510),6,0),
                (130,4,428,235,None,(0,0,0),0,400),
                (168,4,172,235,(-18,-28),(0,326,437),0,250)]:
            plane = struct.unpack(">12h",frames.read(24))
            payload = struct.unpack(">3h",frames.read(6))
            stats = struct.unpack(">I6H",frames.read(16))
            state = struct.unpack(">10H",frames.read(20))
            image = frames.read(960000)
            kills, shots = int(nose is None), int(bool(score))
            drops = int(bomb[2] != 0)
            if (plane[:3] != (x,y,4 if wave == 7 else -4) or bool(plane[4]) != bool(kills)
                    or plane[6] != (-1 if drops else 364) or payload != bomb
                    or stats != (score,shots,shots,shots,wave,6+2*(wave-1)-kills,score)
                    or state[5:9] != (kills,shots,damage,drops)):
                raise RuntimeError(f"Dive bomber at {t}: {plane}, {payload}, {stats}, {state}")
            if nose and pixel(x+nose[0],y+nose[1]) != rgb(0xff6432):
                raise RuntimeError(f"Incorrect dive bomber pitch on wave {wave} at {t}")
        print("Verified targeted dives from both sides, pull-up, pre-drop kill and bomb interception.")
        # Check both pixels in each doubled backdrop pair. The middle view
        # is 75 frames into the transition from day to sunset.
        for i, sky in enumerate(("962b","962b","333b","b042","2a21","8608","8608")):
            t = struct.unpack(">10H",frames.read(20))[0]
            image = frames.read(960000)
            if any(pixel(u,56) != sky_pixel(sky) for u in range(8)):
                raise RuntimeError(f"Incorrect sky palette in view {i}")
            if i in (0,1) and pixel(312+24*i,142) != rgb(0x86b6d8):
                raise RuntimeError("Cloud failed to drift 24 pixels in 96 frames")
            if i >= 5:
                if any(pixel(x,460) != rgb(0xfffff0) for x in (170,630)):
                    raise RuntimeError("Missing searchlight lamps")
                if pixel(470 if i == 5 else 224,66) != bytes.fromhex("7326" if q60 else "b363"):
                    raise RuntimeError("Missing night sweep")
                if pixel(224 if i == 5 else 470,66) != sky_pixel("a608"):
                    raise RuntimeError("Stale searchlight beam")
        print("Verified cloud drift, sky fade, four lighting stages and both searchlights.")
        if struct.unpack(">H",frames.read(2))[0] != 400:
            raise RuntimeError("Sampled sound queue did not accept a silent block")
        for clip in (0,1,3,2):
            pcm = frames.read(800)
            expected = bytes(value ^ 128 for value in effect(clip)[:400])
            if pcm[::2] != expected or pcm[1::2] != expected or len(set(expected)) < 20:
                raise RuntimeError(f"Incorrect sound effect {clip}")
        print("Verified SSSS submission and gun, burst, impact and hit samples.")
        if struct.unpack(">5i", frames.read(20)) != (-1,)*5:
            raise RuntimeError("Broken PCM or ADPCM title stream did not stay disabled")
        print("Verified fallback for empty/short streams and invalid ADPCM block headers.")
        # Title, help and pause use the same frame dispatcher as gameplay.
        # Rows include page, skill, mute, pointer, hover, cap, ticks, aim,
        # buttons, gun, hits, shots, pace, carry, reload, jet, shell and audio.
        menu = []
        block = 0
        for i in range(40):
            row = struct.unpack(">20h",frames.read(40))
            menu.append(row)
            stream,sent,pair = struct.unpack(">iHH",frames.read(8))
            if row[0] == 1 and not row[2]:
                if stream in (0,-1) or sent != 400 or pair != 0x8080 + block * 256:
                    raise RuntimeError(f"Title stream failed at input {i}: {stream}, {sent}, {pair:#x}")
                block ^= 1
            else:
                if stream:
                    raise RuntimeError(f"Title audio still active at input {i}")
                block = 0
            if i in (0,3,5,13):
                t = struct.unpack(">10H",frames.read(20))[0]
                image = frames.read(960000)
                if i in (0,3):
                    digits(412,18,"00987650" if i == 0 else "00000000")
                    if pixel(332 if i == 0 else 172,282) != rgb(0x65f0df):
                        raise RuntimeError("Missing difficulty selection")
                    if pixel(110+2*(t-1)-32,118) != rgb(0xffed93):
                        raise RuntimeError("Title flypast failed")
                    # The white muzzle caps move independently above fixed pivots.
                    # These title captures are three ticks apart, near gun 1's turn.
                    tips = ((130,460),(312,448),(488,448),(670,460)) if i == 0 else (
                            (130,460),(314,448),(490,448),(672,458))
                    for base, (x, y) in zip((100,300,500,700), tips):
                        cap = [(u,v) for u in range(base-40,base+41,2)
                               for v in range(444,468,2) if pixel(u,v) == rgb(0xfff0cc)]
                        if cap != [(x+dx,y) for dx in range(-4,5,2)] or pixel(base,490) != rgb(0x98b9c9):
                            raise RuntimeError(f"Title gun at {base} misplaced on tick {t}")
                elif pixel(100 if i == 5 else 160,68 if i == 5 else 144) != rgb(0x65f0df):
                    raise RuntimeError("Missing instructions or pause panel")
        for i,page in [(0,1),(5,3),(7,1),(9,0),(13,2),(14,4),(16,2),(20,0),
                       (23,2),(25,1),(29,0),(31,2),(32,0),(34,2),(35,1),(39,0)]:
            if menu[i][0] != page:
                raise RuntimeError(f"Incorrect menu page at input {i}: {menu[i]}")
        for i,skill,pace,cap in [(9,0,3375,10125),(29,2,8100,13500),(39,1,4500,13500)]:
            if (menu[i][1],menu[i][14],menu[i][6]) != (skill,pace,cap):
                raise RuntimeError(f"Incorrect difficulty at input {i}: {menu[i]}")
        if [menu[i][2] for i in (0,3,12,18,30,33)] != [0,1,1,0,1,0] or menu[12][19]:
            raise RuntimeError("Mouse or keyboard mute failed")
        if any(r[7:10]+r[11:] != menu[12][7:10]+menu[12][11:] for r in menu[13:20]):
            raise RuntimeError("Gameplay changed during pause or help")
        if (menu[10][13],menu[12][16:19],menu[20][16:19],menu[21][13]) != (
                0,(49,106,2),(48,107,3),1):
            raise RuntimeError("Click leaked through a menu or resume failed")
        print("Verified title gun sweep, flypast, audio loop, difficulty, help, mute, pause, resume and return to title.")
        t = struct.unpack(">10H",frames.read(20))[0]
        image = frames.read(960000)
        for x,y,value in [(156,216,2450),(398,216,987650),(640,216,3500),(640,256,2450)]:
            digits(x,y,f"{value:08d}")
        saves = saves or WORK / "test-scores"
        if (saves / "testscores").read_bytes() != struct.pack(">4s5I",b"AAG1",987650,8900,1500,1100,950):
            raise RuntimeError("Legacy scores were modified")
        expected = bytearray(b"AAG2")
        for table in ([(2450,b"ABC")],
                      [(987650,b"---"),(8900,b"---"),(2450,b"QPM"),(1500,b"---"),(1100,b"---")],
                      [(3500,b"HIT"),(2450,b"XYZ")]):
            for value,tag in table:
                expected += struct.pack(">I3sx",value,tag)
            expected += bytes(8*(5-len(table)))
        saved = (saves / "testboards").read_bytes()
        if saved != expected:
            raise RuntimeError(f"Incorrect difficulty tables: {saved.hex()}")
        print("Verified legacy import, three tables, mouse and keyboard initials, ties, sorting and reload.")
        for t in range(2, 321, 2):
            record = frames.read(20)
            image = frames.read(960000)
            if len(record) != 20 or len(image) != 960000:
                raise RuntimeError(f"Missing frame at tick {t}")
            tick, x, y, button, gun, hits, shots, damage, drops, endtime = struct.unpack(">10H", record)
            # Includes held presses, an intentional miss and an in-flight switch.
            expected_gun = 1
            for change, selected in [(18,2),(46,3),(80,0),(92,1),(112,3),(132,0),
                                     (144,1),(152,3),(162,0),
                                     (170,1),(214,0),(244,65535),(310,1)]:
                if t >= change:
                    expected_gun = selected
            # Clicks on frames 62, 132 and 145 are blocked. Gun 01 fires
            # exactly 50 frames apart despite two other guns firing meanwhile.
            launches = ((2,1),(26,2),(48,3),(84,0),(96,1),(122,3),(134,0))
            expected_shots = sum(t > frame for frame, _ in launches)
            expected_hits = sum(t >= k for k in (22,42,56,96,110,136))
            # Seed 813. The westbound jet releases its bomb before being hit.
            expected_drops = sum(t >= k for k in (15,71,121,130,152,186,222,230))
            expected_damage = sum(1 << i for i,when in enumerate(lost_at) if t >= when)
            if t >= 310:
                expected_shots = expected_hits = expected_damage = expected_drops = 0
                # The new round started on frame 309. Check the visible jet.
                if pixel(100+2*(t-308)-32,98) != rgb(0xffed93):
                    raise RuntimeError(f"Opening speed not restored at tick {t}")
            if (damage,drops) != (expected_damage,expected_drops):
                raise RuntimeError(f"Unexpected damage/drop count at {t}: {damage:04b}/{drops}")
            if (tick, gun, hits, shots) != (t, expected_gun, expected_hits, expected_shots):
                raise RuntimeError(f"Unexpected counters at {tick}: gun {gun+1}, {hits}/{shots}")
            total = (0,500,950,1250,1600,2000,2450)[hits]
            digits(20,28,f"{total:08d}")
            digits(148,28,"00987650")
            digits(472,28,f"{hits if t < 172 else 0:03d}")
            accuracy = str((100*hits+shots//2)//shots if shots else 0)
            digits(400-12*len(accuracy),28,accuracy)
            for i, gx in enumerate((100,300,500,700)):
                if damage & (1 << i):
                    if t >= lost_at[i]+12 and pixel(gx,522) != rgb(0xff6748):
                        raise RuntimeError(f"Missing wreck marker at {t}, gun {i+1}")
                # A nearby missed bomb can obscure one end of the platform.
                elif not any(pixel(gx+dx,506) == rgb(0xffbf47 if i == gun else 0x98b9c9)
                             for dx in (-32,32)):
                    raise RuntimeError(f"Incorrect emplacement marker at {t}")
                else:
                    age = min((t-frame for frame, g in launches if g == i and frame < t), default=50)
                    for segment in range(10):
                        colour = 0x60e5be if age >= 50 else (0xffbf47 if segment < age//5 else 0x405571)
                        # A nearby blast can cover a corner of a segment.
                        if not any(pixel(gx-30+6*segment+dx,sy) == rgb(colour)
                                   for dx in (0,2) for sy in (540,542)):
                            raise RuntimeError(f"Incorrect reload meter at {t}, gun {i+1}, segment {segment}")
            if 258 <= t <= 262:
                digits(438,170,"00002450")
                if pixel(100,96) != rgb(0x65f0df):
                    raise RuntimeError("Missing high-score entry panel")
            elif 264 <= t < 310:
                if endtime < 15 or pixel(400,134) != rgb(0xff6748):
                    raise RuntimeError(f"Missing game-over panel at {t}")
                digits(394,198,"00002450",4)
                digits(350,252,"006")
                digits(490,348,"00002450")
            elif pixel(x,y) != rgb(0xfff0cc):
                raise RuntimeError(f"Aiming sight missing at {t}")
            # Check actual descent and continued flight after the jet is down.
            for start, bx, by, vx, impact in [(15,615,168,-5,78),(71,264,284,-4,120),
                    (121,591,228,3,177),(130,399,113,6,198),(152,466,171,-5,214),
                    (186,681,276,-4,236),(222,61,448,6,243),(230,135,230,3,286)]:
                if start <= t < min(impact,258):
                    bx += int(vx*(t-start)/2)
                    by += sum(2+age//8 for age in range(1,t-start+1))
                    # At release the two jet bombs cross. Only the left edge
                    # of the newer bomb's tilted red band remains exposed.
                    if start == t == 152:
                        if pixel(bx-8,by-2) != rgb(0xff6639):
                            raise RuntimeError("Missing tilted westbound bomb")
                    elif not any(pixel(u,by+5) == rgb(0xff6639) for u in range(bx-4,bx+6)):
                        raise RuntimeError(f"Missing bomb at ({bx},{by}) at tick {t}")
            # The eastbound jet starts falling on tick 21. Follow its engine
            # flame and the smoke behind it, then check the ground explosion.
            for when, fx, fy, sx, sy in [(42,316,144,262,88),(54,347,213,320,133),
                                         (76,381,407,378,322)]:
                if t == when:
                    if pixel(fx,fy) != rgb(0xfff6ac):
                        raise RuntimeError(f"Missing diving aircraft at tick {t}")
                    if not any(pixel(u,v) == rgb(0x70616a)
                               for u in range(sx-6,sx+7) for v in range(sy-6,sy+7)):
                        raise RuntimeError(f"Missing smoke trail at tick {t}")
            if t == 86 and pixel(392,500) != rgb(0xfff6cb):
                raise RuntimeError("Missing aircraft crash at ground level")
            if t <= 18:
                phase = ((t-1)//2+3)%4
                tip = (230+3*t+38+2*(0,1,0,-1)[phase],210+2*(6,4,1,4)[phase])
                if pixel(*tip) != rgb(0xffdb87):
                    raise RuntimeError(f"Incorrect rotating propeller at {t}")
                start = (3,1,0,2)[(phase+2)%4]
                if pixel(100+6*t-42+2*start,98) != rgb(0xff732a):
                    raise RuntimeError(f"Incorrect jet flame length at {t}")
                recoil = {2:(446,0xfff0cc),6:(450,0xfffbe6),8:(458,0x738e9b),
                          12:(450,0xfff0cc),16:(446,0xfff0cc)}
                if t in recoil:
                    y_tip, colour = recoil[t]
                    if pixel(294,y_tip) != rgb(colour):
                        raise RuntimeError(f"Incorrect recoil or muzzle flash at {t}")
                # Check the exhaust, monoplane nose stripe and BOTH biplane
                # wings at their expected positions in both directions.
                for px,py,v in [(100,96,6),(688,150,-5)]:
                    if pixel(px+t*v+(-32 if v>0 else 30),py+2) != rgb(0xffed93):
                        raise RuntimeError(f"Jet missing in lane {py} at {t}")
                for px,py,v in [(230,210,3),(548,266,-4)]:
                    if pixel(px+t*v+(30 if v>0 else -32),py-2) != rgb(0xef9b3b):
                        raise RuntimeError(f"Monoplane missing in lane {py} at {t}")
                for px,py,v in [(90,324,2),(676,386,-1)]:
                    if any(pixel(px+t*v,py+dy) != rgb(0xffdc76) for dy in (-18,6)):
                        raise RuntimeError(f"Biplane missing in lane {py} at {t}")
            # The third returning jet enters from the left on tick 204.
            # Its exhaust should move at full jet speed below both biplanes.
            if 220 <= t < 243:
                exhaust = -42 + 6*(t-204) - 32
                if pixel(exhaust,432) != rgb(0xffed93):
                    raise RuntimeError(f"Low jet missing at tick {t}")
            if t in (6, 10, 16):
                # The target stays fixed at (220,96) after button release.
                age = t-2
                if pixel(300-80*age//19,490-394*age//19) != rgb(0xfffede):
                    raise RuntimeError(f"Incorrect shell position at {t}")
            if t == 22 and pixel(220,96) != rgb(0xfff6cb):
                raise RuntimeError("Missing impact flash after changing guns")
            if t == 52 and pixel(700-80*4//7,490-104*4//7) != rgb(0xfffede):
                raise RuntimeError("Gun 04 shell came from the wrong position")
        def storage_state(page, warning, pending, high, tag):
            actual = struct.unpack(">HHHI4s", frames.read(14))
            expected = page, warning, pending, high, tag+b"\0"
            if actual != expected:
                raise RuntimeError(f"Score recovery or click guard: expected {expected}, got {actual}")

        def warning_image():
            frames.read(20)
            data = frames.read(960000)
            if rgb(0xff6748) not in data[570*1600:584*1600]:
                raise RuntimeError("Missing save failure banner")
            return data

        storage_state(0, 4, 0, 0, bytes(3))
        storage_state(0, 2, 0, 4000, b"OLD")
        for _ in range(4):
            storage_state(6, 2, 0, 4000, b"OLD")
        storage_state(0, 1, 1, 7000, b"PM-")
        image = warning_image()
        for x, y, text in ((264,28,"23456"), (466,28,"1234"), (556,28,"1000"),
                           (638,28,"12345"), (352,252,"12345"), (538,252,"23456")):
            digits(x, y, text)
        storage_state(0, 0, 0, 7000, b"PM-")
        storage_state(1, 1, 1, 8000, b"A--")
        warning_image()
        for _ in range(2):
            storage_state(1, 0, 0, 8000, b"A--")
        prior = [(7000, b"PM-"), (4000, b"OLD")]
        for name, data in (("riskbad00", b"prior damage"), ("riskbad01", b"AAG2broken"),
                           ("riskbackup", risk_table(*prior)),
                           ("riskboards", risk_table((8000,b"A--"), *prior))):
            if (saves / name).read_bytes() != data:
                raise RuntimeError(f"Incorrect preserved or recovered data in {name}")
        strokes = struct.unpack(">6BH", frames.read(8))
        if strokes != (1, 1, 2, 2, 10, 0, 1):
            raise RuntimeError(f"Unexpected pointer driver strokes and final page {strokes}")
        print("Verified pointer driver returned HIT (1), DO (2) and keyboard Enter (10).")
        if frames.read(1):
            raise RuntimeError("Unexpected data after the last capture")
        print("Verified initials guard, wide counters, failed saves, retry, exit flush and damage recovery.")
    print("Verified rotating propellers, jet flame, muzzle flash, recoil and barrel return.")
    print("Verified live score, accuracy, streaks, ranking, high-score file and independent reloads.")
    print("Verified diving aircraft, smoke, ground impact, wave clearance and 8 moving bomb trajectories.")
    print("Verified 160 frames, low jet, 6 hits, 1 miss, 4 gun losses, selection and restart.")


def check_motion(path):
    """Compare the emulated framebuffer with the expected sprite every two ticks."""
    size = 800 * 600 * 2
    with path.open("rb") as frames:
        background = frames.read(size)
        if len(background) != size or background[:1600] == background[-1600:]:
            raise RuntimeError("Missing or blank sky")
        # Use the first image as the reference shape. Each coloured tile
        # is 4x4 pixels. Rebuild every expected frame on the original sky.
        first = frames.read(size)
        tiles = []
        for row in range(0, 64, 4):
            for col in range(0, 112, 4):
                pos = (112 + row) * 1600 + (88 + col) * 2
                if first[pos:pos + 8] != background[pos:pos + 8]:
                    tiles.append((col, row, first[pos:pos + 2]))
        if len(tiles) != 240 or (0, 32, b"\x21\xfb") not in tiles:
            raise RuntimeError("Rocket shape or initial flame colour is incorrect")
        frames.seek(size)
        for tick in range(0, 281, 2):
            # Exact edge contacts are bottom 106, right 120, top 240, left 258.
            x = 88 + tick * 5 if tick < 120 else max(0, 688 - (tick - 120) * 5)
            if tick >= 258:
                x = (tick - 258) * 5
            y = 112 + tick * 4 if tick < 106 else abs(536 - (tick - 106) * 4)
            expected = bytearray(background)
            for col, row, colour in tiles:
                if 120 <= tick < 258:
                    col = 108 - col
                if tick & 4 and colour == b"\x21\xfb":
                    colour = b"\xb9\xfd"
                pos = (y + row) * 1600 + (x + col) * 2
                for offset in (0, 1600, 3200, 4800):
                    expected[pos + offset:pos + offset + 8] = colour * 4
            if frames.read(size) != expected:
                raise RuntimeError(f"Unexpected screen pixels at tick {tick}, expected ({x}, {y})")
        if frames.read(size) != background or frames.read(1):
            raise RuntimeError("Final background was not restored exactly")
    print("Verified 141 moving frames, four edge turns and exact background restoration.")


def read_job(path):
    if not path.is_file():
        raise RuntimeError(f"Game executable missing at {path}. Supply --output or build once with python build.py")
    job = path.read_bytes()
    if not (job.startswith(HEADER) and job[21:26] == bytes([1, 0, 0, 16, 0])
            and job[36:38] == bytes([0x4a, 0xfb])):
        raise RuntimeError(f"Invalid QDOS executable header or dataspace in {path}")
    return job


def check_adpcm(path):
    """Compare SSSS submissions with independently decoded IMA WAV samples."""
    raw = (path.parent / "titleadp").read_bytes()
    if raw != (ROOT / "titleadp").read_bytes():
        raise RuntimeError("ADPCM block data changed during staging")
    # Wrap the raw blocks only for the reference decoder on the test host.
    fmt = struct.pack("<HHIIHHHH", 17, 1, 10000, 5017, 1024, 4, 2, 2041)
    wav = b"WAVEfmt " + struct.pack("<I", len(fmt)) + fmt + b"data" + struct.pack("<I", len(raw)) + raw
    reference = subprocess.run(
        ["ffmpeg", "-v", "error", "-f", "wav", "-i", "pipe:0", "-f", "s16le", "pipe:1"],
        input=b"RIFF" + struct.pack("<I", len(wav)) + wav, capture_output=True, timeout=15)
    if reference.returncode or len(reference.stdout) != len(raw)//1024 * 2041 * 2:
        raise RuntimeError("FFmpeg failed to decode the reference ADPCM stream")
    from itertools import cycle, islice
    expected = bytearray()
    last = 0
    for sample, in islice(cycle(struct.iter_unpack("<h", reference.stdout)), 1550*200):
        mid = 128 + ((last + sample) >> 9)
        level = 128 + (sample >> 8)
        expected.extend((mid, mid, level, level))
        last = sample
    actual = path.read_bytes()
    if actual != expected:
        pos = next((i for i, (a,b) in enumerate(zip(actual, expected)) if a != b), min(len(actual),len(expected)))
        raise RuntimeError(f"ADPCM output mismatch at byte {pos}, received {len(actual)} bytes")
    print(f"Verified 31 seconds of native ADPCM playback, {len(raw)//1024} blocks, "
          f"{len(actual):,} SSSS bytes match FFmpeg with 2x interpolation.")


def validate(modules, test, keep_frames, prebuilt=False, adpcm=False):
    log = (WORK / "log").read_text(encoding="latin1")
    print(log, end="")
    if DISPLAY not in log:
        raise RuntimeError(f"Expected {DISPLAY}")
    if not prebuilt:
        for name in modules:
            listing = WORK / (name + "_list")
            if listing.exists():
                details = listing.read_text(encoding="latin1")
                if re.search(r"TOTAL (ERRORS|WARNINGS)\s+[1-9]", details):
                    print(f"{name}.asm\n{details.strip()}")
            if f"{name} exit 0\n" not in log:
                raise RuntimeError(f"QMAC failed for {name}.asm")
        # QLINK reports zero ordinary errors even with unresolved externals.
        if "Link successfully completed" not in log or "QLINK exit 0\n" not in log:
            raise RuntimeError("QLINK failed. See the log and GAME_map")
        counts = re.findall(r"TOTAL ERRORS\s+(\d+)", log)
        if counts != ["0"] * (len(modules) + 1) or "BUILD COMPLETE" not in log:
            raise RuntimeError("Build or job execution incomplete")
    elif "Job exit 0" not in log or "BUILD COMPLETE" not in log:
        raise RuntimeError("The prebuilt game did not finish normally")
    job = read_job(WORK / "game_bin")
    if not test and "Job exit 0" in log and modules == ["main"]:
        ticks, x, y, _, gun, hits, shots = struct.unpack(">7H", (WORK / "result").read_bytes())
        selection = "none" if gun == 65535 else gun+1
        print(f"Session: {ticks} ticks, aim ({x}, {y}), gun {selection}, hits {hits}, shots {shots}")
    if test:
        if "Job exit 0" not in log:
            raise RuntimeError("Linked job failed the execution test")
        result = WORK / "result"
        if adpcm:
            check_adpcm(result)
        elif modules == ["main", "report"] and result.read_bytes() == b"QMAC + QLINK OK\n":
            print("Original toolchain test passed.")
        else:
            if modules == ["main"]:
                check_gunner(result)
                check_views(WORK, QPC_SIZES, False, keep_frames)
            else:
                check_motion(result)
        if not keep_frames:
            result.unlink()
    if prebuilt:
        if OUTPUT.read_bytes() != job:
            raise RuntimeError("The QPC2 copy differs from the supplied executable")
        print(f"Used prebuilt {OUTPUT}")
        return OUTPUT
    output = OUTPUT if modules == ["main"] else EXAMPLE_DIR / (modules[-1] + "_exe")
    output.parent.mkdir(parents=True, exist_ok=True)
    temp = output.with_suffix(".tmp")
    temp.write_bytes(job)
    temp.replace(output)
    print(f"Built {output} ({len(job)} bytes)")
    return output


def run_qemulator(job, *, test=False, keep_frames=False, adpcm=False):
    # QDOS starts BOOT, then the SMSQ/E loader restarts it under SBASIC.
    folder = WORK / ("qem-test" if test else "qem")
    drive = folder / "win1"
    drive.mkdir(parents=True, exist_ok=True)
    saves = folder / "test-scores" if test else SAVES
    saves.mkdir(parents=True, exist_ok=True)
    if not SMSQ_QEM.is_file():
        raise RuntimeError(f"Missing SMSQ_QEM at {SMSQ_QEM}. Set --smsq-qem to the SMSQ/E loader file")
    if not (QEM / "QemuLator.exe").is_file():
        raise RuntimeError(f"Q-emuLator missing at {QEM}. Set --qem to its installation folder")
    shutil.copyfile(SMSQ_QEM, drive / "SMSQ_QEM")
    shutil.copyfile(job, drive / "gunner")
    roms = QEM / "QL ROMs"
    settings = dict(Ram="8064K", MainRom=roms / "QL_ROM_JS", BackRom=roms / "TK2_rom",
                    BackRomActive="Yes", ExpRomActive="No", UseFloppyName="Yes",
                    FloppyName="FLP", UseHardDiskName="Yes", HardDiskName="WIN",
                    HasRamDisk="Yes", RamDiskName="RAM", HasParPort="No", TCP="Off",
                    Subdirs="Off", Speed="Full", FastStartup="Yes", AutoStartSession="Yes",
                    FirstKey="F1", DisplayMode="Window", AcceleratedGraphics="No",
                    Sound="On", SampledSound="On", VideoCard="Q60", Joystick1="None",
                    SER1="None", SER2="None", SER3="None", SER4="None",
                    Slot1=drive, Slot2=saves)
    settings.update({f"Slot{i}": "Empty" for i in range(3, 9)})
    config = folder / "gunner.QCF"
    config.write_text("".join(f"{k}={v}\n" for k,v in settings.items()), encoding="ascii")
    try:
        if test:
            test_files(drive, saves, adpcm)
            for name in ("result", "done", *(f"view{h}" for _, h in QEM_SIZES)):
                (drive / name).unlink(missing_ok=True)
            action = "adpt" if adpcm else "test"
            launch = f"""125 OPEN_NEW #4,win1_result
130 EW win1_gunner,#4;'{action}'
131 rc=Q_ERR
132 CLOSE #4"""
            for i, (w, h) in enumerate(() if adpcm else QEM_SIZES):
                n = 150 + i*10
                launch += f"""
{n} IF rc<>0 THEN GO TO 200
{n+1} DISP_COLOUR 3,{w},{h}
{n+2} OPEN_NEW #4,win1_view{h}
{n+3} EW win1_gunner,#4;'size'
{n+4} rc=Q_ERR
{n+5} CLOSE #4"""
            launch += """
200 OPEN_NEW #3,win1_done
201 PRINT #3;rc
202 CLOSE #3"""
        else:
            music = prepare_music(ROOT, drive / "titlepcm")
            launch = "130 EW win1_gunner" + ("" if music else ";'skip'")
        (drive / "boot").write_bytes(f"""100 IF VER$<>"HBA" THEN TK2_EXT:LRESPR win1_SMSQ_QEM:STOP
110 DISP_COLOUR 3,1024,768
120 OPEN #4,con_1024x768a0x0:PAPER #4,0:CLS #4:CLOSE #4
{launch}
210 DISP_COLOUR 0,512,256
""".encode("ascii"))
        cmd = [QEM / "QemuLator.exe", config]
        if test:
            check_qemulator(cmd, folder, drive, saves, keep_frames, adpcm)
        else:
            run_checked("Q-emuLator", cmd, cwd=folder)
    finally:
        discard_music(drive / "titlepcm")
        discard_music(drive / "titleadp")


def check_qemulator(cmd, folder, drive, saves, keep_frames, adpcm=False):
    binary = (drive / "gunner").read_bytes()
    if binary != (WORK / "game_bin").read_bytes() or binary != OUTPUT.read_bytes():
        raise RuntimeError("The two test jobs differ from the release executable")
    print("QPC2 and Q-emuLator job SHA-256", hashlib.sha256(binary).hexdigest())
    done, result = drive / "done", drive / "result"
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = subprocess.SW_HIDE
    with subprocess.Popen(cmd, cwd=folder, startupinfo=startup) as proc:
        try:
            # Time out a stalled guest, not one still writing the 200+ MB of captures.
            captures = [result, *(drive / f"view{h}" for _, h in QEM_SIZES)]
            last_size = 0
            last_progress = time.monotonic()
            while not (done.exists() and done.stat().st_size):
                if proc.poll() is not None:
                    raise RuntimeError(f"Q-emuLator exited early (code {proc.returncode}). Check {drive}")
                size = sum(path.stat().st_size for path in captures if path.exists())
                if size > last_size:
                    last_size = size
                    last_progress = time.monotonic()
                elif time.monotonic() - last_progress > 180:
                    raise RuntimeError(f"Q-emuLator test stalled after {size} bytes. Check {drive}")
                time.sleep(.2)
        finally:
            # SMSQ/E returns to BASIC after EW. Close only this test instance.
            if proc.poll() is None:
                proc.terminate()
    if done.read_bytes().strip() != b"0":
        raise RuntimeError(f"Q-emuLator job returned {done.read_bytes()!r}")
    if adpcm:
        check_adpcm(result)
    else:
        check_gunner(result, q60=True, saves=saves)
        check_views(drive, QEM_SIZES, True, keep_frames)
    if not keep_frames:
        result.unlink()


def run_checked(label, cmd, **kwargs):
    try:
        subprocess.run(cmd, check=True, **kwargs)
    except subprocess.CalledProcessError as error:
        detail = error.stderr.decode(errors="replace").strip().splitlines() if error.stderr else []
        message = f" ({detail[-1]})" if detail else ""
        raise RuntimeError(f"{label} failed with exit code {error.returncode}{message}") from None


def configure_paths(parser, args):
    global WORK, OUTPUT, QPC, QEM, ARCHIVE, SMSQ_QEM, SAVES, TITLE_PCM
    config = configparser.ConfigParser(interpolation=None)
    file = args.config or ROOT / "gunner.ini"
    if args.config or file.exists():
        with file.open(encoding="utf-8-sig") as stream:
            config.read_file(stream)
    paths = config["paths"] if "paths" in config else {}

    def setting(name, default):
        value = getattr(args, name)
        if value is None and name in paths:
            value = file.parent / os.path.expandvars(paths[name])
        return (value or default).expanduser().absolute()

    WORK = setting("work", WORK)
    OUTPUT = setting("output", OUTPUT)
    QPC = setting("qpc", QPC)
    QEM = setting("qem", QEM)
    ARCHIVE = setting("archive", ARCHIVE)
    SMSQ_QEM = setting("smsq_qem", SMSQ_QEM)
    SAVES = setting("saves", SAVES)
    TITLE_PCM = WORK / "titlepcm"
    if OUTPUT.resolve().is_relative_to(WORK.resolve()) or SAVES.resolve().is_relative_to(WORK.resolve()):
        parser.error("Keep the release and saves outside the disposable --work directory")


def acquire_lock(lock):
    try:
        msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
    except PermissionError:
        raise RuntimeError("Anti-Aircraft Gunner is already running or building. Close it before starting again.") from None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--test", action="store_true", help="run the QPC2 gameplay and display checks")
    mode.add_argument("--test-both", action="store_true", help="test one build in QPC2 and Q-emuLator")
    mode.add_argument("--test-adpcm", action="store_true", help="test local titleadp in both emulators for 31 seconds each")
    mode.add_argument("--run", action="store_true", help="play Anti-Aircraft Gunner in QPC2")
    mode.add_argument("--qemulator", action="store_true", help="build and play in Q-emuLator")
    parser.add_argument("--keep-frames", action="store_true", help="retain native display captures after tests")
    parser.add_argument("--src", type=Path, default=ROOT / "src", help="folder containing main.asm and modules")
    parser.add_argument("--prebuilt", action="store_true", help="use the release without assembling or linking")
    parser.add_argument("--config", type=Path, help="optional paths file (default gunner.ini)")
    for option, description in (
        ("qpc", "QPC2.exe and smsqe.bin folder"), ("archive", "qmac106.zip file"),
        ("qem", "QemuLator.exe and QL ROMs folder"), ("smsq-qem", "SMSQ_QEM file"),
        ("work", "private disposable working directory"), ("output", "release executable"),
        ("saves", "shared high-score directory"),
    ):
        parser.add_argument("--" + option, type=Path, help=description)
    args = parser.parse_args()
    if args.test_adpcm:
        args.test_both = True
    configure_paths(parser, args)
    if (args.qemulator or args.test_both or args.prebuilt) and args.src.resolve() != ROOT / "src":
        parser.error("Q-emuLator and prebuilt launch require the Anti-Aircraft Gunner source setting")
    if args.prebuilt and not (args.run or args.qemulator or args.test or args.test_both):
        parser.error("Use --prebuilt with a play or test command")
    test = args.test or args.test_both
    WORK.mkdir(parents=True, exist_ok=True)
    with (WORK / "build.lock").open("a+b") as lock:
        acquire_lock(lock)
        try:
            if args.prebuilt and args.qemulator:
                read_job(OUTPUT)
                job = OUTPUT
            else:
                modules = prepare(args.src, ARCHIVE, test, args.run, args.prebuilt, args.test_adpcm)
                run_qpc(QPC, args.run)
                job = validate(modules, test, args.keep_frames, args.prebuilt, args.test_adpcm)
            if args.qemulator or args.test_both:
                run_qemulator(job, test=args.test_both, keep_frames=args.keep_frames, adpcm=args.test_adpcm)
        finally:
            discard_music(TITLE_PCM)
            discard_music(WORK / "titleadp")


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError, KeyError, configparser.Error, zipfile.BadZipFile, struct.error) as error:
        sys.exit(f"ERROR: {error}\nBuild files: {WORK}")
