# Martian Dreams, native port (branch `portable`)

*Worlds of Ultima: Martian Dreams* (Origin Systems, 1991) for Windows, Linux and macOS, on SDL2.
The port compiles the game's own decompiled C: `GAME.EXE`'s (`SRC/`) and `MARTIAN.EXE`'s
(`SRC_M/`: the title, the introduction, the main menu, character creation and the ending). These
are the same files that still build byte-identical programs for DOS. The DOS pieces they need are
rewritten in C under `port/` and in the shared runtime (`runtime/`, from Ultima VI's and Savage
Empire's ports): the OSI assembly, the VGA and title graphics drivers, the AdLib music driver
STRAX.DRV, DOS's files, memory and expanded memory. On top of the game there is a settings screen
(F11).

You need your own copy of Martian Dreams (the GOG version works). The port reads the game's files
from its folder and never writes there.

## Downloads

Ready-made builds are on the repository's Releases page:
- `mdport-windows-x64.zip`: `md.exe` with `SDL2.dll`. Unzip it and run `md.exe`. If the port
  cannot find the game, it asks for the folder.
- `mdport-linux-x64.tar.gz`: `md`, built on Ubuntu 22.04. It needs glibc 2.35 or newer and SDL2
  (`sudo apt install libsdl2-2.0-0`).
- `mdport-macos-arm64.tar.gz`: `md` with `libSDL2-2.0.0.dylib`, for Apple Silicon, macOS 11 and
  later. The download is not signed by a registered developer, so macOS refuses to start it at
  first. In Terminal, in the folder you unpacked it in:

      xattr -dr com.apple.quarantine mdport-macos-arm64
      ./mdport-macos-arm64/md --data "/path/to/Martian Dreams/MARTIAN"

  (or allow it under System Settings, Privacy & Security, "Open Anyway", once for `md` and once
  for `libSDL2-2.0.0.dylib`).

## Playing

`md --data FOLDER` the first time: the folder with `GAME.EXE`, `MARTIAN.EXE`, `MAPTILES.VGA`, ...
(in the GOG release, the `MARTIAN` folder inside the game's folder). The port remembers it.
Without `--data` it also looks in `MD_DATA`, the current folder, the folder of the executable, and
the usual GOG folders on Windows.

- **Home folder**: the settings (`mdport.cfg`), your saved game (`SAVEGAME/`) and the port's log
  (`mdport.log`). It is `%APPDATA%\mdport` on Windows, `~/.local/share/mdport` on Linux and
  `~/Library/Application Support/mdport` on macOS; `--home DIR` chooses another. The game's
  writes go there, and files it has not written are read from the game folder, so the first
  start uses the game's own saved game, as installed.
- **The start**: as in DOS, the port starts with `MARTIAN.EXE`: the title and the introduction
  (a key skips them), then the main menu. A new character goes on to the game. With the setting
  "Main menu at start" off, or `--game`, the port goes straight to the game when the saved game
  has a character. A saved game without one always goes back to the menu, as `GAME.EXE` does in
  DOS.
- **The ending** plays as in DOS, when the game runs `MARTIAN.EXE` for it, then the port exits.
- **Music**: the AdLib music, through STRAX.DRV's AdLib driver in C (`runtime/wou/strax.c`) on an
  emulated OPL chip (Nuked OPL3). The game needs expanded memory for its music, and the port
  provides it, as a DOS machine with EMS does.
- **Saving and loading** are the game's own: Ctrl+S saves (it asks first). Quitting or closing
  the window does not save.
- **Back to previous save** (F11's Game tab). The game writes a save file by file over the one before, so a
  crash, a power cut or a full disk in the middle leaves files of two saves, in DOS too. Before each save
  the port therefore copies the complete save that is there to `backups/last-save.tar` in the home folder.
  There is one such copy: it is replaced only by another complete save, never by half of one. The row
  shows when that save was made, and asks before it goes back. The port then starts again from it. What you
  did since is lost, but the saved game it replaces is moved to `backups/SAVEGAME-DATE/`.
  After a save that was cut short, the settings screen opens by itself on that row: at the next start, or
  at once when the disk was full. Close it to play on with the saved game as it is; if you then save, the
  copy also stays as `backups/last-save-DATE.tar`. By hand: any archive program opens the `.tar`; its
  `SAVEGAME` folder goes in the home folder, in place of the one there.
- **Your own keys** (F11's Game tab, Keys). A list of the game's commands, each with its key. Choose one, press
  Enter, then the new key. If another command has that key, the two are swapped; if none has it, the
  command's old key does nothing. Delete gives a command its original key again, "Original keys" gives them all.
  Your keys count only where the game waits for a command: names and conversations, yes/no questions,
  "more" prompts and menus keep the original ones. While a command waits for its target, its key again confirms
  the target, as in the original; Enter and the command's original letter do too. A key that already does
  something there goes on doing that, so confirm with Enter or the original letter: the directions, Space, Tab,
  digits, F1 to F10, `*` `/` `+` `-` `` ` `` `~`, Alt with a command's letter, and Y and N, and for Use also S, R and C (a gun's setting).
  F11, Alt+Enter, Alt+F4 and Esc cannot be given to a command. Recordings hold the original keys, so a replay does
  not depend on yours. The changes are the `keys=` line of the settings file.
- **Known limit: typed text assumes a US keyboard.** On another layout, letters come out right, but some punctuation
  is wrong or missing.
- **F11**: the settings screen, in the title and the menu too. The game is paused while it is open.
  - Display: fullscreen (also Alt+Enter), window scale, 4:3 aspect, whole-number scaling, at once; the
    port's version.
  - Sound: the sound effects and their volume; the music and its volume, at once.
  - Game: the game speed and the map animation limit (below); the game folder; recording on/off and the Hero's journey on/off (below); Open in
    Cartographer (below); the main menu at start, and this screen at start; Keys and Back to previous save (above); New game.
  - Replay: the ten newest recordings, to watch (below).
  - Fixes and Enhance: each fix and each enhancement on or off (below), from the next start.
- **New game** (F11's Game tab) starts over from the title with the game folder's own saved game, as
  installed: a new character, if it has none. Yours is kept in `backups/SAVEGAME-DATE/` in the home
  folder; to go back to it, put it back as `SAVEGAME`.

## Recordings and the Hero's journey

Every session of `GAME.EXE` is recorded (unless "Record sessions" is off, or `--no-recording`):
`recordings/YYYYMMDD-HHMMSS/` in the home folder holds `RECORD.OUT` (the inputs), `stage/` (the saved
game it started from) and `args.txt`.

To watch one, choose it in the settings screen's Replay tab, or start with `--replay NAME` (or a
recording's folder). It plays at the game's pace; the tab, or `--speed`, sets 2, 4 or 8 times that,
or as fast as possible. It runs in a temporary copy, with the fixes and enhancements it was played
with, so your own saved game is not touched, and the port exits at its end. "Take over" in the
Replay tab stops it, and you play on from that moment; what you then save goes to
`backups/SAVEGAME-takeover-DATE/` when you leave.

For tests, a replay in a home whose `SAVEGAME` is a copy of the recording's `stage/`, with the state
dumps:

    md --home HOME --dos-replay recordings/NAME/RECORD.OUT --hidden

With "Hero's journey" on (the settings screen's Game tab; `journey=` in `mdport.cfg`; on by
default), each recording also gets `journey.jsonl`: where the party was on every turn, for drawing
the journey on a map (Ultima Cartographer opens it). All recordings are then kept; with it off, the
newest five, and those that have a log. The format is Ultima VI's. The first line names the fields
and the build (a hash of the program); each other line is one entry:

    {"journey":1,"game":"md","build":"...","fields":["turn","event","x","y","z","time","type","party","rng"]}
    [118,"turn",413,632,0,"1895-01-13 07:18",343,4,2882339]

- `event`: `turn` (a turn ended), `start`, `new` (a `start` at a new game's first minute), `save`,
  `restore`, `teleport` and `level` (the new place, after a teleport or an entrance), `dream` (the
  dreamer's first place in a dream), `wake` (the party's place again), `death` (the party is
  overcome), `resurrect`, `ending`.
- `x`, `y`, `z`: in a dream the dreamer's place; in combat the Avatar's; otherwise that of the
  member the player leads with. Levels 2 and 3 are the dreams. `type`: that object's type.
- `time`: the game's date, months of 28 days. `party`: how many are in it (in a dream too, where
  the dreamer walks alone).
- `rng`: the random generator's state, which two different runs do not share for long.

What differs from Ultima VI's log, because the game does:
- `dream` and `wake` are new; there is no `moongate`, `redgate` or `orb`, and no vehicle.
- Ctrl+S saves and then reloads the game. Only the save is logged; `restore` is the player's own
  (Ctrl+R, or the choice after a full disk).
- Dying in a dream only wakes the dreamer, or puts them back at a place in the dream: a `wake` or a
  `teleport`, not a `death`.
- Waking from the cliff dream can set the date to 0000-00-00 (the original's fault that the fix
  `dream-date` corrects), and the log says so.
- A session in which no game was played (no character yet) leaves no log.

"Open in Cartographer" (the settings screen's Game tab) opens
[Ultima Cartographer](https://karlclinckspoor.github.io/UltimaCartographer/) in the browser on this
game's map, with the journey of the whole playthrough: the logs of every session since the last new
game, the one being played included. (Logs from before `new` was told apart are all joined.) The port
writes a small page, `cartographer.html` in the home folder, which packs the log into the address after its `#`, a part browsers do not send to the server: the log stays on this
computer. (`runtime/ui/cartographer.c`; the site's side is its `docs/journey.md`, "A log in a link".)
A log too long for an address, over about 100,000 turns, is to be opened on the site by hand. A browser
that may not read the home folder (a snap's, when that folder is a hidden one) cannot show the page.

`--journey FILE` writes the log to FILE, whatever the session is, so any recording gives its journey
later:

    md --home HOME --dos-replay RECORD.OUT --hidden --journey FILE

A replay of a recording that has a `journey.jsonl` beside it is checked against it, entry by entry.
The log (`mdport.log`, and stderr) says that it matches, or the first turn where it differs, and the
port then exits with code 3. A recording is only sure to replay exactly on the build that made it.

The hooks are `HOOK_JOURNEY` in `SRC/hookgame.h`, nothing in the DOS builds, and
`port/game/journey.c`, which only reads the game's variables, so the log does not change a game or
its replay.

## Game speed and map animation

Both are rows of F11's Game tab, take effect at once and are off by default.

**Game speed** (`game-speed=` in `mdport.cfg`): 100% (DOS) to 800%. The game's own waits are that much shorter: missiles in
flight, the pauses of a fight, the bridge, rest, dreams, a follower's step, a talk's pause. These keep their pace: the
music; the waits that make a sound or keep two sounds apart (all of `SRC/sound.c`, and
those left as `TimerDelay` in `combat.c`, `canmove.c`, `map.c`, `npctrack.c`, `useact2.c` and `useact3.c`); a replay, which
has its own speed; the title, the menu, the introduction and the ending.

**Map animation limit** (`map-limit=` in `mdport.cfg`, the Game tab): on the map the game draws a picture, looks for a key and
starts again, with no wait of its own, so its water, lights and people move as fast as the machine draws. In the port that
is 7 or 8 pictures a second in a window: the game looks at the mouse at each of the map's 121 tiles, and the port rests a
millisecond at each (hundreds a second with no mouse, as in a run with no window). Off, the default, leaves that as it is.
At 10 to 70 the port draws that many a second, evenly, if the PC can. A key or a click never waits for the next picture.

Idle pictures draw from the game's random numbers, as in DOS, where a faster PC or a longer wait gives other dice rolls.
Recordings are not affected: a session played at any setting, or with the setting changed on the way, replays the same.

The code is in `runtime/wou/kbd.c` (`osi_set_map_limit`) and
`runtime/wou/pit.c` (`OSI_gameDelay`); the sources mark a wait that follows the speed with `GAME_DELAY` (`SRC/mdport.h`),
which is plain `TimerDelay` in the DOS build.

## Fixes of the original's faults

The port can fix nine faults of the original game. They are **off by default**, and off the port
plays exactly as DOS does. Turn them on in the settings screen's Fixes tab (F11), with
`--fixes all` or `--fixes NAME,NAME`, or with `fixes=` in `mdport.cfg`; `md --fixes list` lists
them. The choice applies from the next start.

| Name | What it fixes |
|---|---|
| `dreamstuff` | Dreamstuff used in a full pack destroys what it imagines (the M60 the dream needs, among others). |
| `hazard-1hp` | A trap meant to leave its victim 1 HP kills about half the victims it finds at 1 HP. |
| `container-spill` | A deleted container (a body left behind, a carried bag) loses most of what it holds, which turns up later inside an unrelated object. |
| `dismiss-active` | Dismissing a companion in combat gives the turn to the wrong member, or to nobody. |
| `cable-shock` | Replacing the power cable without gloves wipes Spector's other talk flags. |
| `shop-wrap` | Numbers in conversations wrap at 16 bits: huge prices become small ones, and counts above 255 go wrong. |
| `dream-date` | Waking from the cliff dream sets the calendar back to an old date, or to 0/0/0. |
| `full-object-table` | Objects are lost for good when an area loads with the object table full. |
| `archer-ammo` | Companions and foes choose a gun they have no rounds for, and do nothing turn after turn. |

What each one does, how it is built and how it is tested: [FIXES.md](FIXES.md).

## Enhancements

Six changes to how the original plays, also **off by default**, in the settings screen's Enhance
tab, with `--enhance all` or `--enhance NAME,NAME`, or with `enhance=` in `mdport.cfg`:

| Name | What it does |
|---|---|
| `get-list` | Get on a place with several things: the arrow keys choose which, Enter takes it. |
| `look-tile` | Look also lists everything on the place. |
| `grouped-finds` | A search names identical things once, with their count: "knives (2x)". |
| `get-to-bag` | Get fills the bag that is open in the inventory view. |
| `bump-doors` | Walking into a closed door, gate or hatch opens it, if it opens by hand. |
| `click-use` | Clicking a thing in the inventory that can't be readied uses it, if it has a use: a berry is eaten. |

## Options

    --data DIR          the game folder (remembered)
    --home DIR          where settings and saved games go
    --game              start with GAME.EXE (a saved game with a character), not MARTIAN.EXE
    --fixes LIST        fix the original's faults: all, none, or names (--fixes list); off by default
    --enhance LIST      the enhancements: all, none, or names (--enhance list); off by default
    --replay NAME       watch a recording; --speed N: 1, 2, 4, 8, or 0 for as fast as possible
    --scale N, --fullscreen, --no-aspect, --no-integer, --no-audio
    --screenshot FILE   write the screen as a BMP when the game ends
    --video FILE        the session as a video with its music (needs ffmpeg, or MD_FFMPEG)
    --help              every option, the test ones too

## Building it yourself

The port lives on the `portable` branch, with two submodules:

    git clone --recursive -b portable https://github.com/KarlClinckspoor/u6md-decompiled
    cd u6md-decompiled

Linux (Debian/Ubuntu: `sudo apt install cmake ninja-build gcc libsdl2-dev`):

    cmake -S port -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ./build/md --data "/path/to/MARTIAN"

macOS (Xcode's command line tools, and Homebrew: `brew install cmake ninja sdl2`): the same
commands.

Windows, with MSYS2 (MINGW64 shell: `pacman -S mingw-w64-x86_64-{gcc,cmake,ninja,SDL2}`): the
same commands, then copy `SDL2.dll` from MSYS2's `mingw64/bin` next to `build/md.exe`.
MSVC's own compiler does not take the game's C89; MinGW and clang do. Cross-compiling from Linux:
[BUILD.md](BUILD.md).

## How it is checked

The port is proved equal to the original DOS program, not just tested by playing:
- **120 recorded sessions** of `GAME.EXE` were recorded in DOS: the whole quest, from the capsule to
  the ending program; walking, talking, saving, looking,
  getting, dropping, moving, wearing and using things, dreams, combat
  with a rifle and the M60, traps, the power and the machinery, a jetter, resting with a level-up
  and the cold of the night, death and resurrection, the game over, the edges of the map, the
  ending, and one session for each fault a fix corrects and each enhancement. Each replays in the
  port with the same game state, memory, screen and saved games as in DOS, at every step. A few masked ranges the
  port has no counterpart for, such as Turbo C's run-time data, are left out of the comparison.
- **MARTIAN.EXE**: character creation writes DOS's character byte for byte and shows DOS's
  screens, the main menu, its two introductions, the ending and the credits, frame by frame; the switch from `GAME.EXE` to `MARTIAN.EXE` and back works in one run.
- **Builds**: both DOS programs still rebuild byte for byte from the same sources. CI
  (`.github/workflows/accuracy.yml`) runs the checks on Linux (gcc, clang, and gcc with
  AddressSanitizer), Windows (gcc, clang) and macOS.

`python3 tools/md/rp.py verify` runs the checks against the stored DOS results
(`tests/replay/golden/`), with no DOS needed; [docs/REPLAY.md](../REPLAY.md) describes the method
and the tools.

## CI

`.github/workflows/accuracy.yml` has these jobs:
- **build**: the port on Ubuntu (gcc, clang) and macOS. It needs no data, so forks' pull
  requests run it too.
- **gate**: `tools/md/mdbuild.py` for both programs on Ubuntu, with snap DOSBox-X.
- **verify**: `rp.py verify` on Linux gcc, Linux clang, Linux with AddressSanitizer, Linux with UBSan
  (null pointers and table bounds; the first fault fails the run), macOS, and Windows gcc and clang.
- **routines**: the four `port/tests/*_diff.py`, the port's C of the drivers and the assembly against
  the original routines. To run them: `pip install unicorn`.
- **coverage**: `tools/md/coverage.py`, what the sessions run and what they never reach, as the run's
  summary. [docs/COVERAGE.md](../COVERAGE.md) is that page, made by hand when sessions are added.

The game is never in this repository. All but `build` take it from an encrypted bundle, as
Ultima VI's and Savage Empire's CI do (exhume/docs/ci-bundle.md):
- **The CI key:** its public half is `tools/md/makebundle.sh`'s default recipient; the owner keeps
  the key file (`~/.config/age/md-ci-key.txt`). `MD_AGE_RECIPIENT` names another key.
- **The bundle:** `sh tools/md/makebundle.sh` writes
  `~/md-ci-assets.tar.gz.age`: your copy of the game, the original toolchain and the character
  every session starts from, with SHA256SUMS, encrypted with age to that public key. Commit that
  one file to the private storage repository (`tools/md/ci-fetch.sh`'s `MD_ASSETS_REPO`,
  `KarlClinckspoor/u6port_testing` by default).
- **The two secrets of this repository:** `MD_ASSETS_DEPLOY_KEY`, a read-only deploy key of the
  storage repository, and `MD_ASSETS_AGE_KEY`, the whole age key file. Without them only `build`
  runs.
- **On the runner:** `tools/md/ci-fetch.sh` clones the storage repository with the deploy key,
  trusting only the SSH host keys GitHub publishes, and deletes the key. Then
  `tools/md/ci-assets.sh` decrypts the bundle, checks every file against SHA256SUMS, and puts
  each where the tools expect it.

`.github/workflows/port-release.yml` ("port builds") makes the downloads: Linux (Ubuntu 22.04,
clang), Windows (MinGW, cross-compiled) and macOS (Apple Silicon, SDL2 built from source and
shipped beside `md`). A `port-v*` tag publishes them as a release, with
[port/RELEASE_NOTES.md](../../port/RELEASE_NOTES.md) as its text. GitHub also skips a tag's build when
the tagged commit's message has `[skip ci]`: to release without the other checks, tag a commit that
does not have it, below a branch head that does.

## Not in this version

- Sound cards other than the AdLib, and video modes other than VGA.
- The medium- and low-severity findings of `docs/CODE_REVIEW.md` that no fix covers yet.
