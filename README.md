# Anti-Aircraft Gunner

Defend four gun emplacements against waves of aircraft in this mouse-controlled game for SMSQ/E. Written in Motorola 68000 assembly using QMAC, it runs in 16-bit high colour with the Pointer Environment.

<img src="packaging/day.png" width="49%" alt="Daylight attack above the four guns"> <img src="packaging/night.png" width="49%" alt="Searchlights during a night attack">

## Play version 1.1

The four gun barrels now sweep across the sky on the title screen. The game also plays [optional ADPCM music](#optional-title-music) directly on the 68000. Both packages include the sound effects. Supply your own recording for title music.

- **[Windows ZIP](https://github.com/HCumper/QLGunner/raw/main/release/Anti-Aircraft-Gunner-1.1-Windows.zip)** includes both emulator launchers and the illustrated guide. Extract the folder and follow [Windows setup](packaging/Windows.txt). Supply your own emulator and system files.
- **[Native QL ZIP](https://github.com/HCumper/QLGunner/raw/main/release/Anti-Aircraft-Gunner-1.1-QL.zip)** includes the same game and text guides. Use QL UnZip to preserve the executable attributes. See [native setup](packaging/QL.txt).
- [SHA-256 checksums](release/SHA256SUMS.txt) cover both downloads. The game has been tested in QPC2 and Q-emuLator. Physical hardware remains untested.

If you cloned this repository, copy [packaging/portable.ini](packaging/portable.ini) to `gunner.ini` in the project root and set the paths for your installation.

## Controls and gameplay

Both launchers use the same prebuilt **`gunner_exe`**. Playing needs Python 3.10 or later and the chosen emulator. QMAC and QLINK are only used when building. At startup the game reads the SMSQ/E display mode and selects the appropriate colours, mouse coordinates, audio buffering and file devices.

**After editing the assembly or artwork**, run `python build.py` from the project folder and check that the build succeeds. Both shortcuts run the last built executable. Use `python build.py --test-both` to rebuild and run both emulator test suites in one step.

For **QPC2**, double-click `Play.cmd` to open the game at 800 × 600 in 16-bit high colour.

For **Q-emuLator**, double-click `Play-QemuLator.cmd`. The launcher starts Q-emuLator directly using the local SMSQ/E loader and the Q60 display. The 800 × 600 playfield is centred in a 1024 × 768 mode 33 screen. Escape returns to BASIC. Close the emulator to finish the session. Both launchers use the same title recording and high scores.

On the title screen, the four gun barrels sweep back and forth beneath the flypast. Each gun follows its left neighbour by a little over half a second. Click **Easy**, **Normal** or **Hard**, then **Start Game**. The turquoise button shows your selection. **Instructions** opens a quick guide. **Sound On** and **Sound Off** show the current setting. Click to switch between them.

| Control | Action |
| --- | --- |
| Move the mouse | Aim the crosshair. The selected gun tracks your aim. |
| Left click | Fire one shell at the marked point in the sky. On the game-over screen, click to start a new round. |
| Right click | Cycle through the surviving gun positions. Gold marks the active gun. |
| P or the Pause button | Pause the action and timers. Press P again or click Resume to continue. |
| M or the speaker icon | Toggle game sound without changing Windows volume. |
| Escape | End the game. The QPC2 launcher closes its window and Q-emuLator returns to BASIC. |

The black margins ignore mouse clicks but still track button releases. Dragging a held button back into the playfield cannot fire another shot or cycle the guns. Keyboard shortcuts work in the margins.

The pause menu lets you read instructions without restarting the action. **End Round - Title Screen** ends the round and offers initials for a qualifying score. At game over, **Title** returns to difficulty selection and a click in the playfield restarts. Sound and difficulty stay selected until you close the game. Click **High Scores** on the title screen to compare all three tables.

Each gun takes one second (50 game ticks) to reload after firing. The bar under each gun fills in gold and turns green when ready. Right-click to switch to another gun while it reloads. Early clicks are ignored, so click again when the bar turns green. Every gun starts the round ready to fire.

## Graphics and sound

SMSQ/E supplies the 50 Hz game clock. When drawing takes longer than 20 ms, the game processes elapsed ticks before applying the next click and drawing another frame. It catches up by at most one second per frame after a long stall. Pause freezes the simulation. Actual frame rate depends on the machine.

The renderer tracks 50 × 8 pixel rectangles on the 800 × 600 playfield. It restores the areas occupied by the previous frame's sprites and searchlights and copies the combined old and new areas to the display. A change of sky palette repaints the full background.

The first four waves take place in daylight, at sunset, at dusk and at night. The cycle repeats from wave 5. The sky, clouds and landscape fade to the next lighting palette during each three-second break. Two layers of clouds drift overhead. At night two searchlights sweep independently across the sky. They leave the stealth jet's visibility window unchanged.

Propellers spin and jet exhaust flickers through four animation frames. A damaged heavy bomber trails smoke from its burning engine. Wrecks leave smoke along their actual descent. The gun flashes, recoils and returns to full extension over 12 frames. Its barrel keeps the firing angle during recoil even if you switch guns.

The game mixes gunfire, air bursts, hits and ground explosions through the [SMSQ/E Sampled Sound System](https://dilwyn.theqlforum.com/docs/ebooks/smsqe/SMSQE_A4.pdf#page=103). The effects are built into the job. On a system without SSSS the game runs silently. In QPC2 use the sampled sound volume control for these effects.

Keep Q-emuLator in the foreground for sound. Its Windows audio output can go silent when another window has focus. In mode 33 the game queues about 600 ms of title music and can submit a complete 300 ms effect in one frame. Muting or pausing clears queued audio.

### Optional title music

Place a compact `titleadp` file beside `Play.cmd` for either launcher. For direct use, transfer it as an ordinary binary file to `dos1_titleadp` in mode 32 or `win1_titleadp` in mode 33. The game loops the recording while the title is visible. Leaving the title or pressing M stops playback. Returning to the title or unmuting starts it from the beginning.

The file contains the data blocks of a 10 kHz mono IMA ADPCM WAV, without the RIFF header. Each 1,024-byte block contains a signed little-endian predictor, a step index from 0 to 88, a zero byte and 2,040 codes in low-nibble-first order. The decoder interpolates between samples and feeds 20 kHz stereo to SSSS. A 147-block loop lasts 30.0027 seconds and uses 147 KiB. Neither launcher needs FFmpeg for playback of this format.

To extract blocks from your own **already encoded** WAV of this format, run the following once in the game folder. Check the input format before extracting. The command preserves an existing `titleadp`.

```powershell
ffmpeg -n -i loop.wav -map 0:a:0 -c:a copy -f data titleadp
```

If `titleadp` is absent, Windows looks for `title.wav`, `title.mp3`, `title.flac` or `title.ogg` in that order. Direct launches fall back to `titlepcm`.

For the Windows PCM fallback, FFmpeg creates a temporary stream of unsigned 8-bit stereo samples at 20 kHz, padded to whole 800-byte blocks. The executable contains no recording. If staging fails, conversion takes over five seconds or no recording is available, the game starts without music. A damaged block, failed read, rewind or audio submission silences music for that session. Game effects remain enabled when sound is on. Relaunch to retry.

## Attack waves

Wave 1 starts with six aircraft, one in each direction in each altitude band. Each new wave adds two aircraft up to 18 in wave 7 and beyond. Up to six fly at once. Later waves enter from both edges in staggered groups, alternating which aircraft arrive first.

Look for **FORMATION IN** on the countdown. The turquoise arrows show the direction of travel. Three aircraft enter in a V on wave 2 and every third wave thereafter. Monoplanes lead off in wave 2, jets in wave 5 and biplanes in wave 8. The sequence repeats, reversing direction each time a group appears.

The three planes count toward the wave total. Each has its own bomb release point. The survivors hold course if you shoot one down. For a double kill, aim halfway between the leader and a wingman and allow for shell travel.

The lower strip counts aircraft still to deal with, including reinforcements. Shooting down a plane or letting it fly off reduces the count. **Bombs falling** means the last plane has gone but at least one bomb can still hit a gun. Keep firing until the sky is clear.

Each surviving gun then earns 500 points. A three-second countdown shows the payout and the next wave size. You can switch guns and let them reload during the break. Firing resumes with the next wave. Your score, damage, selected gun, streak and speed carry over.

Difficulty changes the pace of aircraft, falling bombs and replacement flights. The ramp pauses during breaks. The guns, shells, repairs and scoring rules are the same on every setting. Restarting returns you to wave 1 at the selected opening pace.

| Difficulty | Opening speed | Maximum speed | Combat time to maximum at 50 Hz |
| --- | ---: | ---: | ---: |
| Easy | 25% | 75% | 135 seconds |
| Normal (default) | 33⅓% | 100% | 180 seconds |
| Hard | 60% | 100% | 108 seconds |

## Aircraft

| Altitude | Aircraft | Playfield pixels per tick at full speed |
| --- | --- | --- |
| High | Swept-wing jets with glowing exhaust | 5–6 |
| High to low and back | Dive bomber with a yellow and orange nose | 4 horizontally |
| Middle | Single-wing propeller aircraft | 3–4 |
| Middle | Four-engine heavy bomber | 3 |
| Low | Biplanes with gold wings and fixed landing gear | 1–2 |

Watch for a fast jet skimming below the biplanes, just above the guns. The third jet to return flies low, then one in every five jet returns does the same. Either direction counts. The jet keeps its speed and drops its bomb much closer to the ground, leaving less time to intercept it.

The next jet to return after each low pass is a high-flying stealth jet. Look for a dark flying wing with a cyan canopy. It appears one second before its bomb release and vanishes one second after release, even as the game speeds up. Its bomb stays visible. Stealth affects visibility only, so a well-placed burst can still hit the hidden jet.

Aim farther ahead of jets than biplanes. The shell bursts at the position you clicked, even if you move the mouse or switch guns before it gets there. A nearby gun shortens the flight.

**Heavy bomber.** Watch for the BOMBER IN warning before waves 3, 6, 9 and so on. One four-engine bomber replaces a monoplane, alternating directions on successive appearances. Two gold bars show its armour. The first hit starts an engine fire and leaves one orange bar. The bomber keeps flying and can still release its bombs. Switch to a ready gun for the second hit.

**Dive bomber.** The DIVE BOMBER warning appears before waves 4, 7, 10 and so on. The arrow shows which way the bomber will fly. It replaces one monoplane, picks a working gun and approaches from the farther edge. Watch for the yellow and orange nose tipping down. It releases one bomb 64 pixels short of the gun, levels out over the emplacement and climbs away. At full speed you have about 0.64 seconds after release to intercept the bomb.

The second hit brings down a heavy bomber. Other aircraft take one hit. Downed aircraft trail smoke, lose forward speed and dive into the ground. They cannot drop another bomb, score again or damage a gun on impact. If the wave has reinforcements, a replacement enters after a short delay. The wave summary waits for the last crash.

## Bomb trajectories

The dive bomber aims at a gun. Other aircraft get a random release point. The heavy bomber drops a stick of five bombs, releasing one every 36 pixels of travel. Other aircraft drop one bomb each. Shooting down the heavy bomber interrupts the stick. Bombs already in flight keep moving.

A released bomb keeps half the aircraft's horizontal speed and accelerates downward. Its nose tilts with the flight path. A jet's bomb can travel much farther sideways than a biplane's.

To intercept a bomb, left-click below it and ahead in the direction it is moving. Allow more lead if your gun is far away. The shell destroys every airborne bomb within 46 pixels of its burst. Intercepted bombs explode harmlessly in mid-air. A bomb landing anywhere on the flat top of a gun platform knocks the gun out until it is repaired. The hit counter tracks aircraft only.

## Gun repairs

You start on gun 02. If your active gun is destroyed, control passes to the next working gun. Each gun's first repair takes **20 seconds**. Each completed repair adds five seconds to that gun's next repair, so the next three take 25, 30 and 35 seconds. Each gun keeps its own history across waves. All four reset to 20 seconds on a new round.

Each wreck shows the seconds left. The countdown continues between waves and freezes when paused. Further hits on the wreck leave it unchanged. A repaired gun returns fully loaded. Right-click to select it again.

If all four guns are out of action at once, the round ends immediately. Left-click when the game-over panel appears to restore the guns and reset your score. Ammunition is unlimited.

## Scoring

| Target or achievement | Points |
| --- | ---: |
| Biplane | 100 |
| Monoplane | 200 |
| Dive bomber | 300 |
| Jet, including low and stealth passes | 400 |
| Heavy bomber, first hit | 100 |
| Heavy bomber, second hit | 500 |
| Falling bomb | 250 |
| Aircraft downed before its first bomb release | +100 per aircraft |
| Two or more targets destroyed by one shell | +500 once per shell |
| Each working gun when the sky clears, including repaired guns | +500 |

Each successive hit earns another 50 bonus points, up to 250 per shell from the sixth hit onward. A miss breaks the streak. Bursts count in the order they explode. All bonuses stack. For example, hitting a jet with its bomb still aboard on the third consecutive hit earns 600 points.

**Accuracy** is the percentage of fired shells that hit at least one aircraft or bomb, rounded to the nearest whole percent. Both heavy bomber hits count toward accuracy and streaks. Only the second counts as a kill. A double kill counts as one successful shell. Shots still in flight count as fired. Clicks during reload do not count. **Hits** counts aircraft downed.

The shots field shows all five digits. Hits, streaks and wave numbers expand from three to five digits as needed. The underlying 16-bit counters can represent values through 65,535.

The lower strip briefly displays points earned per burst. The game-over panel shows your longest streak, the wave reached and the five highest distinct scores for your difficulty.

## High scores and initials

Easy, Normal and Hard have separate top-five tables. The title and in-game best score follow the selected difficulty. A positive score qualifies if it fits the table and is distinct from the scores already there.

When you qualify, type up to three letters or click the alphabet. Keyboard input works immediately, including P and M as letters. The panel waits for a released mouse button and about a quarter second before it accepts a new click. **Delete** removes the last letter. Click **Save Score** or press **Enter** to confirm. Right-clicking does not save. Blank positions appear as dashes. Escape exits and saves any qualifying score with the initials entered so far, or `---` if none were entered. Closing QPC2 from Windows bypasses the save.

The launchers share `saves/gunnerboards` through DOS2 in QPC2 and WIN2 in Q-emuLator. Running the job directly uses `dos1_gunnerboards` in mode 32 and `win2_gunnerboards` in mode 33.

The game checks the record size, format, ordering and initials before loading a table. It tries `gunnerbackup` if the main file is missing or damaged. If neither is usable it can import the old `gunnerscores` into Normal without changing that file. A recovered table is available immediately in memory.

For each save, the game writes `gunnerstage` and checks it byte for byte. It keeps the last valid table in `gunnerbackup`, preserves a damaged file as `gunnerbad00` through `gunnerbad99` using the first free number, and verifies the published file again. The drive needs rename and delete support. If there is no free recovery name, move the numbered files somewhere safe to free a slot.

A failed save stays pending in memory across rounds. A warning appears on the title and game-over screens. The game retries every five seconds of game clock time and again on exit. If the first failure occurs while exiting, the game returns to the title. Pressing Escape with a pending save makes a final attempt and exits even if the drive is still unavailable. In that case the unsaved changes are lost.

### Resetting high scores

Close both emulators first. To reset all three tables, move `gunnerboards`, `gunnerbackup` and the older `gunnerscores` file, if present, out of the configured saves directory. Keep them elsewhere if you may want to restore the scores. Removing only `gunnerboards` restores the backup automatically. Leaving `gunnerscores` in place can import the old Normal scores again. The numbered `gunnerbadNN` files are never loaded automatically.

## Build and test from Windows

```powershell
python build.py
python build.py --run
python build.py --test
python build.py --test-both
```

The first command builds without starting gameplay. The second builds and plays. The third runs a repeatable input sequence with a fixed random seed in QPC2. It samples movement at 0, 90, 180 and 360 seconds by advancing the pace clock between trials. It then checks 160 captured frames of full-speed play and a slow restart, covering all six flight paths, firing and cycling the guns, six hits, one intentional miss, eight bomb drops and all four gun losses. This test bypasses physical mouse input.

`--test-both` builds once, runs the QPC2 tests, verifies that the release and both emulator copies are byte-identical, and runs the same tests in Q-emuLator. It prints the shared SHA-256 digest. Each emulator has its own test leaderboard and uses synthetic audio samples.

With a local `titleadp` and FFmpeg installed, `python -B build.py --prebuilt --test-adpcm` checks the same executable in both emulators. Each session plays the animated title and captures 31 seconds of buffers accepted by SSSS. The host compares every byte with FFmpeg's reference decode after interpolation, including the restart of a 30-second loop. This checks delivery to the sound driver, not the host speaker output.

The display tests run in QPC2 at 800 × 600, 1024 × 512, 512 × 384 and 512 × 256, and in Q-emuLator at 1024 × 768, 1024 × 512 and 512 × 256. They read five frames per size from video memory and compare every playfield pixel with an independently scaled full redraw. They check the scheduler, mouse coordinate conversion, a delayed click, a held button, a 48-tick gap across counter wrap and the exact reload boundary.

The firing checks cover independent reload bars, blocked shots before one second and a successful shot exactly 50 frames after the previous shot from that gun. Two trials check the same moving bomb heading for gun 02. A burst 46 pixels away saves the gun. At 47 pixels the bomb gets through. Two more trials check the stealth jet's canopy on every frame against the bomb release, heading right at the opening pace and left at full speed.

Flight checks follow bomb drift in both directions, the burning engine and smoke trail of a downed jet, the ground explosion and the timing of the final wave payout.

Scoring trials check multiple targets in one burst, bomb-only streaks, the bonus cap, missed shots, wave payouts, ranking and the displayed numbers.

Wave trials check a final bomb hitting a gun and a final bomb intercepted after all aircraft leave. They also check the countdown, firing lock, gun selection, and reinforcements through wave 8. In the aircraft-count trial the test removes bombs after release to keep the round running.

Repair trials check two guns lost one second apart, a second hit on a wreck, countdowns during a wave break, firing after 1,000 frames and independent 20, 25 and 30 second repairs.

Formation trials check all three aircraft positions in waves 2, 5 and 8. They also verify the score for hitting a wingman before release while the leader and other wingman continue on course.

Heavy bomber trials check both armour bars, a complete five-bomb stick after one hit, an interrupted run with two bombs already falling and a two-hit kill before the first release.

Dive bomber trials check the descent, release, pull-up and gun impacts from both directions, including selection of a working gun when one is out. Separate shots test a kill before release and interception of the falling bomb.

Graphics trials check the cloud positions, lighting palettes, transition, searchlights, propeller tips, exhaust length, muzzle flash and barrel return. Sound trials send one silent block to SSSS and compare the first 400 sample pairs of each effect with the generated waveform.

Menu trials exercise all three opening speeds, instructions from title and pause, mute, switching pages while holding a click and resuming a shell in flight. Two nearly silent sample blocks check title playback, looping, stopping and restarting without using the player's recording.

Scoreboard trials check the old file import, keyboard and mouse initials, deletion, ties, sorting, independent tables and reloading from disk.

Add `--keep-frames` to retain about 216 MB for QPC2 and 209 MB for Q-emuLator, including the display tests. The preflight data includes four screenshots of a wave transition, three of V formations, four of heavy bomber runs, seven of dive bomber attacks, seven lighting views and five menu views. The main sequence contains 160 frames, each with ten big-endian words of state followed by 960,000 bytes of playfield data in the display's native colour format.

### Configuring a Windows installation

Edit the `[paths]` section of your local `gunner.ini` or use `--config` to select a different file. Relative paths in the file start at its own folder. Command-line options take precedence. Both shortcut scripts pass through extra options. For a build, put `qmac106.zip` in the project folder or set `archive` to its location.

| Setting | Command-line option | Purpose |
| --- | --- | --- |
| `output` | `--output` | Builds default to `gunner_exe` beside `build.py`. Both shortcuts explicitly use the file beside them. To play a custom build, pass `--output` to the shortcut. |
| `qpc` | `--qpc` | Folder with QPC2.exe and smsqe.bin. The launcher checks the adjacent `qpc` folder and the local QLChat runtime. |
| `qem` | `--qem` | Q-emuLator installation with its QL ROMs folder |
| `smsq_qem` | `--smsq-qem` | Q-emuLator SMSQ/E loader, locally installed as `runtime/SMSQ_QEM` |
| `archive` | `--archive` | QMAC and QLINK ZIP for builds only |
| `saves` | `--saves` | Writable shared directory for high scores |
| `work` | `--work` | Private scratch directory for emulator boot files, generated data and diagnostics |

Keep the executable and scores outside the scratch directory. Use a dedicated scratch directory, since the launcher replaces temporary files there. A second launch using the same directory reports that a session is already running.

To run the existing release from the project folder, use `python build.py --prebuilt --run` or `python build.py --prebuilt --qemulator`. The latter needs no QPC2 installation. Use `python build.py --prebuilt --test-both` to retest the release without assembling it. Run `python -B -m unittest test_launcher test_music` to check Windows launcher and optional audio handling.

Both emulator tests exercise mouse and keyboard input in the margins, the initials guard, five-digit counters, first-frame button codes, right click, Enter, a locked backup, a failed save on each exit path, retry, recovery and preservation of damaged score data. They use separate test folders and leave player scores alone.

### Running the prebuilt job

The universal executable is [gunner_exe](gunner_exe). It requires the Pointer Environment and two 960,000-byte buffers. Use a dedicated session and avoid switching QL jobs during play. The game checks the mode, dimensions and bytes per line before writing to the display.

| Emulator | Display | Map executable folder to | Run |
| --- | --- | --- | --- |
| QPC2 | Mode 32, 800 × 600, 1,600 bytes per line | DOS1 | `EW dos1_gunner_exe` |
| Q-emuLator | Q60 mode 33, 1024 × 768, 2,048 bytes per line | WIN1 | `EW win1_gunner_exe` |

For a Q40, Q60 or Q68 running SMSQ/E, use a QL-aware transfer that preserves the executable file type and 4,096-byte data space. Select a supported 16-bit screen before launching the job. With the job on WIN1, run `EW win1_gunner_exe`. Allow room for the job itself, the two buffers, SMSQ/E and the Pointer Environment. The game uses WIN2 for mode 33 scores. These hardware configurations have only been tested under emulation.

| Screen | Playfield | Placement |
| --- | --- | --- |
| 1024 × 768 | 800 × 600 | Centred |
| 800 × 600 | 800 × 600 | Full screen |
| 1024 × 512 | 800 × 512 | Centred horizontally |
| 512 × 384 | 512 × 384 | Full screen |
| 512 × 256 | 512 × 256 | Full screen with extra detail retained in the score and gun strips |

The game accepts modes 32 and 33. It reads the active screen size and line stride without changing the display mode. Unsupported configurations exit before drawing. Scaling also applies to pointer coordinates. The same playfield geometry, scoring and timing apply at every size.

Q-emuLator maps WIN1 to a private boot directory and WIN2 to the game's saves folder. For manual use, set up a writable WIN2 for scores. See [optional title music](#optional-title-music) for device names.

## Packaging a release

Run these commands from the project folder to test the existing `gunner_exe` and package it. After changing the source, omit `--prebuilt` to rebuild first.

```powershell
python -B build.py --prebuilt --test-both
python -B -m unittest test_launcher test_music
python -B package_release.py
```

The packager reads the version from `package_release.py` and the player guides, screenshots and portable settings from `packaging`. It creates two ZIP files and `SHA256SUMS.txt` in `release`. Share the ZIP files separately. They carry the same game in different filesystem formats.

- **Windows** includes the headered job, launcher scripts, portable `gunner.ini`, setup notes and an illustrated offline guide. Extract the entire folder and edit the paths for your emulator.
- **QL** stores the native job and its QDOS file attributes alongside two plain-text guides. Extract using QL UnZip on the target system. For example, with the archive copied to `dos1_gunner_zip` and UnZip on DOS1, run `EW dos1_unzip;'dos1_gunner_zip -d win1_'` and then `EW win1_gunner_exe`.

The packages exclude emulator installations, ROMs, SMSQ/E, assembler tools, personal settings, scores and the optional music recording.

## Source

- `src/main.asm` allocates buffers and reads SMSQ/E pointer events.
- `src/clock.inc` counts scheduler ticks and unlinks the timer on exit.
- `src/tiles.inc` tracks dirty areas and transfers the scaled picture to video memory.
- `src/probe.inc` exercises timing and captures native and full redraws for the display tests.
- `src/setup.inc` opens the console, detects the display and converts the sprite colours and sky palettes once for mode 33.
- `src/menu.inc` handles the title flypast, buttons, shortcuts, instructions and pause state.
- `src/play.inc` handles button transitions, aircraft, shells and hits.
- `src/crash.inc` moves disabled aircraft, records the smoke path and draws dives and ground impacts.
- `src/waves.inc` schedules reinforcements, checks for falling bombs and handles survival bonuses and breaks.
- `src/flight.inc` selects and deploys V formations and restores the usual aircraft on later passes.
- `src/heavy.inc` launches the heavy bomber, spaces its bomb releases and draws its damage state.
- `src/dive.inc` picks a target gun and flies the dive bomber along a curved path with matching nose angles.
- `src/score.inc` awards target and streak points, imports earlier scores, ranks entries and schedules retries.
- `src/storage.inc` validates, stages, backs up and recovers high scores.
- `src/checks.inc` tests margin input, initials and score failures under both emulators.
- `src/ranks.inc` handles initials and draws the standings.
- `src/hud.inc` draws the score strip, bonus notices and game-over standings.
- `src/stealth.inc` calculates the visibility window for high-flying stealth jets.
- `src/bombs.inc` chooses release points, updates falling bombs, checks impacts, selects surviving guns and resets the round.
- `src/draw.inc` assembles each frame and clips the sprite spans to the screen.
- `src/weather.inc` controls lighting, animation, cloud drift and the two night searchlights.
- `src/sound.inc` mixes three voices and queues short blocks of 20 kHz audio.
- `src/music.inc` streams an optional title recording through the same sound queue.
- `src/adpcm.inc` decodes IMA blocks and doubles the sample rate during playback.
- `src/test.inc` supplies scripted inputs and captures frames only when launched with a test channel.
- `art.py` builds the pixel art, palettes, flight curve and sound samples. QMAC embeds the results in the job, so there are no external game assets to install.

The earlier examples are in [Star Skipper](examples/star-skipper) and [toolchain](examples/toolchain). Run the original sprite test from the project root with `python build.py --src examples/star-skipper --test`.
