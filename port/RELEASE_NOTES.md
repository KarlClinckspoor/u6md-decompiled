Version 1.1 beta 2 of the native port of *Worlds of Ultima: Martian Dreams*, for Windows, Linux and macOS (Apple Silicon). It runs the decompiled `GAME.EXE` and `MARTIAN.EXE` sources on SDL2: the whole game, from the title and the introduction to the ending, with its AdLib music.

You need your own copy of Martian Dreams (the GOG version works). The port reads the game's files from that folder and never writes there. Start it with `--data <game folder>` once (in the GOG release, the `MARTIAN` folder) and it remembers the folder. On Windows it asks for the folder if it can't find the game.

**New since 1.1 beta**
- Searching a body with several things in it prints what DOS prints, a stray comma included: "you find , a knife and 5 rifle rounds."
- The port no longer reads past the end of its tables when characters look for a path. This had no known effect on play.
- Five more sessions prove the port equal to DOS: look, get, drop, move and equip.

**New since 1.0**
- Every session of the game is recorded in `recordings/` in the port's home folder. `--no-recording` or the settings screen turns it off.
- The Hero's journey: each recording gets a log of where the party was on every turn (`journey.jsonl`). While it is on, as it is by default, all recordings are kept; with it off, the newest five.
- Timed waits last as long as in DOS. In 1.0 they took half as long.
- The notes of the sound effects' sweeps are evenly spaced, as in DOS.
- `--speed N` plays a recording back at 1, 2, 4 or 8 times the game's pace.

**Played to the ending**

A scripted game ran from the landing on Mars to the ending in the port. It used the game's debug teleport to get from place to place, so this is not yet a normal playthrough: one game played through without teleports has not been done. That is the main thing this beta would like to hear about. `docs/QUEST_WALKTHROUGH.md` in the repository lists what the quest needs, all spoilers.

**Proved equal to DOS**
- 38 sessions recorded in the original DOS program replay in the port with the same game state, memory, screen and saved games, at every step. They cover walking, talking, looking, taking, dropping, moving and equipping things, saving, combat with a rifle and the M60, traps, the power plants and a steam jetter, resting with a level-up and the night's cold, death and resurrection, the game over, the edges of the map, a bridge, a barge, a conveyor belt, survival with food and the cold, healing, the dream and its stages, a long run across the map, the ending, and one session for each fault a fix corrects. A few masked ranges the port has no counterpart for (Turbo C's runtime data, for one) are left out of the comparison.
- `MARTIAN.EXE`: character creation writes the same character as DOS, byte for byte, and shows DOS's screens, frame by frame.
- The DOS programs still rebuild byte for byte from the same sources. For this version the sessions were replayed on Linux only (gcc, and builds with AddressSanitizer, UBSan and MemorySanitizer); on Windows and macOS they were last replayed for the commit before its last changes.

**Fixes of the original's faults, optional and off by default**

Eight faults of the original game, each shown in a recorded DOS session. Turn them on in the settings screen's **Fixes** tab (F11), with `--fixes all`, or with `fixes=all` in `mdport.cfg`. Off, the port plays exactly as DOS.
- Dreamstuff used in a full pack destroys what it imagines, the M60 the dream needs among others.
- A trap meant to leave its victim 1 HP kills about half the victims it finds at 1 HP.
- A deleted container (a body left behind, a carried bag) loses most of what it holds.
- Dismissing a companion in combat gives the turn to the wrong member, or to nobody.
- Replacing the power cable without gloves wipes Spector's other conversation flags.
- Numbers in conversations wrap at 16 bits: huge prices become small ones, and counts above 255 go wrong.
- Waking from the cliff dream sets the calendar back to an old date, or to 0/0/0.
- Objects are lost for good when an area loads with the object table full.

Side-by-side videos of seven of them (fix off and on, with sound) can be made with `tools/md/fixvideos.py` from the sources. Five lesser faults found in the code review (a spray that kills an airsquid, the last row of an area search at the map's seam, path-finding slots held across a level change, followers' movement cost, the agrobot's and janitor's steps) are left for a later release.

**What's in it**
- The game, the title, the introduction, the main menu, character creation and the ending.
- The AdLib music through an emulated OPL chip (Nuked OPL3), and the sound effects.
- F11 opens a settings screen over the game (display, sound, game folder, fixes). The game is paused while it's open.
- `--video FILE` films a session, with its music (needs ffmpeg).

**Known limits**
- Not ported: sound cards other than the AdLib, video modes other than VGA.
- Typed text (names, conversations) assumes a US keyboard: on another layout some punctuation comes out wrong or missing.
- The macOS build is for Apple Silicon only, and is not signed by a registered developer (see below).

**Downloads**
- `mdport-windows-x64.zip`: `md.exe` with `SDL2.dll`. Unzip and run `md.exe`.
- `mdport-linux-x64.tar.gz`: `md`, built on Ubuntu 22.04. It needs glibc 2.35 or newer and SDL2 (`sudo apt install libsdl2-2.0-0`).
- `mdport-macos-arm64.tar.gz`: `md` with `libSDL2-2.0.0.dylib`. macOS refuses an unsigned download at first: after unpacking, run `xattr -dr com.apple.quarantine mdport-macos-arm64` in Terminal, then `./mdport-macos-arm64/md --data "/path/to/MARTIAN"`.

`README.md` inside each archive has the options, keys and details. The OPL emulator is Nuked OPL3 (LGPL 2.1); SDL2 is under the zlib license. Each archive includes the licenses of what it ships.
