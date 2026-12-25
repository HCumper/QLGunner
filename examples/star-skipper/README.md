# Star Skipper

Run the 68000 sprite demo from the project root in PowerShell. Press **Space** in QPC2 to
exit. Any key that produces an input byte also works.

```powershell
python build.py --src examples/star-skipper --run
```

The build starts QPC2, assembles with QMAC, links with QLINK and runs the
result as a native SMSQ/E job. To build without running, omit `--run`.
To run the existing executable manually, map the artifacts folder below to
`DOS1_` in QPC2 and enter `EW dos1_game_exe` at the SBasic prompt.

The demo requires an 800 × 600 screen in QPC mode 32 with a 1,600-byte
stride. It reads the display base from the Pointer Environment and checks
the screen layout before writing pixels. It does not switch video modes.
Use the dedicated QPC2 session for this full-screen demo. It writes directly
to screen memory and does not implement desktop window switching.

## How it moves

`main.asm` saves the 112 × 64 pixels beneath the rocket, draws it, waits
up to one 50 Hz tick for a key and restores the saved pixels. Each step moves
five pixels horizontally and four vertically. The sprite reverses direction
at the edges. `sprite.asm` contains the sky, planet, rocket and RGB565
palette. Each letter draws a 4 × 4 square and each dot leaves the sky visible.
The rocket faces its direction of travel and its exhaust flickers.

## Check the animation

```powershell
python build.py --src examples/star-skipper --test
```

Test mode passes an output channel and the word `test` to the job. It
captures the original background, every second frame from step 0 to 280
and the restored background. Windows compares all 141 moving frames against
the initial sprite moved and mirrored on a clean background, including the
two flame colours. The last frame must match the original sky byte for byte.
The capture uses about 137 MB of temporary disk space. Add `--keep-frames`
to retain the raw RGB565LE file `result` until the next build.

The earlier two-module build example is preserved in `examples/toolchain`.

## Files

- The entry module is `main.asm`. The script assembles it first, followed
  by every other `.asm` file in the folder in alphabetical order. Use ASCII
  and short module names beginning with a letter. QLINK uses file type 1 and
  4 KiB of dataspace. Change the dataspace in `build.py` and its header check
  together if the program needs more stack space.
- The build prints the path to the last successful QDOS executable,
  `game_exe`, including the host file header.
- The private boot disk, INI, generated `build_bas`, `game_link`, QMAC
  listings, relocatable files, `GAME_map` and `log` are in the work
  folder selected with `--work` or `gunner.ini`. The next build reuses
  that directory. A nonzero Windows exit code means the build failed.
  Check the console and listings before rebuilding.

## Local requirements

Use Windows with Python 3.10 or later. No third-party Python packages are
needed. The tested versions are

- QPC2 5.02 and stock SMSQ/E 3.38.
- QMAC 1.06 and QLINK 1.03 from `qmac106.zip`.

Use `--qpc` to select another QPC2 directory and `--archive` to select
another copy of the original ZIP with QDOS metadata intact. Use `--src`
to choose a different folder containing `main.asm`. Both `--run` and `--test`
execute the linked job.

The script starts a separate QPC2 process with a temporary WIN1 boot disk
and DOS1 mapped to the build directory. If the English startup dialog
appears, it confirms OK only for that process. SMSQ/E reports the display
dimensions, mode and row length. Windows checks for 800 × 600, QPC mode 32
and 1,600 bytes per row. The build closes its own session with `QPC_EXIT`.
It requires a Windows desktop session and does not change the user's QPC
profile or boot disk.
