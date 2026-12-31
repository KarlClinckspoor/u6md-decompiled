# The replay DOS build, and the port checked against it

A build of GAME.EXE that records every value the game reads from outside (keys, the mouse, the
time of day that seeds the random generator, the DOS version, the CPU calibration, the memory the
heap takes, the music player's end-of-song flag) and can replay a recording, writing the game's
state at each key to `STATE.OUT`. Two DOS runs of one recording must agree, and the native port
replays the same recordings and must agree with DOS. The harness is Exhume's
`runtime/replay/replay.c`; the game's side is `SRC/rpgame.h` (the bindings and the dump's
sections) and `SRC/hookgame.h` (the hooks). Savage Empire's replay build is the model, Ultima VI's
before it (u6-decompiled's `docs/PROVING_A_PORT.md` is the method; `docs/PORT_PLAN.md` here the
plan).

## Commands

From the repository's root (`tools/md/rp.py --help` has them all):

| | |
|---|---|
| `python3 tools/md/rp.py build` | build it into `build/dos/replay/GAME.EXE` (skipped when nothing changed; `--force`) |
| `python3 tools/md/rp.py chargen` | the character every run starts from: MARTIAN.EXE's character creation run by script (cached in `build/dos/stage/`) |
| `python3 tools/md/rp.py stage [--session NAME \| --setup "..."]` | the saved game a session starts from: the character with its `setup` applied (`tools/md/mdsave.py`) |
| `python3 tools/md/rp.py record OUT [--session NAME \| --keys "..."] [--setup "..."]` | record a session (default `smoke`) |
| `python3 tools/md/rp.py replay OUT/RECORD.OUT OUT2` | replay it |
| `python3 tools/md/rp.py check OUT [--session NAME \| --rec REC]` | record (or take REC), replay twice, compare the recording with the first replay and the two replays, and their saved games |
| `python3 tools/md/rp.py compare A B` | compare two dumps, masks applied |
| `python3 tools/md/rp.py show STATE [PNGDIR]` | list a dump's checkpoints, write each one's screen as a PNG |
| `python3 tools/md/rp.py log REC` | what a recording holds |
| `python3 tools/md/rp.py port REC OUT [--fixes LIST]` | replay a DOS recording in the native port and compare the two: dumps and saved games |
| `python3 tools/md/rp.py suite [--only NAME ...] [--dos]` | every session in the port against its DOS recording (below) |
| `python3 tools/md/rp.py golden [--only NAME ...]` | each session's golden from DOSBox-X (below, "Goldens") |
| `python3 tools/md/rp.py verify [OUT] [--variant V]` | every check against the goldens, no DOS needed |
| `python3 tools/md/rp.py port-dgroup` | regenerate the port's DGROUP table and its masks from a port build (`port/tools/gen_dgroup.py`) |
| `python3 tools/md/rp.py martian-screens OUT [--session NAME]` | a MARTIAN.EXE session (`_chargen`, `_menu`, `_story`, `_intro`, `_ending`, `_ending_woman`) in DOS and in the port: the screen and the DAC at each key it reads and at each `shot` of its script, compared frame by frame |
| `python3 tools/md/rp.py port-chargen OUT` | MARTIAN.EXE's character creation in the port, as `chargen` runs it in DOS; its OBJLIST must be DOS's, byte for byte |
| `python3 tools/md/rp.py port-switch OUT` | two program switches in one run of the port: GAME.EXE without a character runs MARTIAN.EXE, whose character creation runs GAME.EXE again |
| `python3 tools/md/rp.py port-orphans OUT` | a save with things whose container is gone, where DOS hangs (docs/port/FIXES.md, "A save that hangs"); the port must finish it and keep them |

Needs: Python 3.11+, DOSBox-X (`MD_DOSBOX_X`, `dosbox-x` on PATH, or the snap's), the gate's
toolchain, and your copy of the game in `gamedata/MARTIAN` (or `MD_GAMEDATA`) as installed, with
its SAVEGAME without a character.

## The build

`tools/md/rpbuild.py` stages GAME.EXE's sources as the gate does, then in one DOSBox session builds
the normal GAME.EXE (which must be the original) and the replay build: every C module again with
`-DREPLAY`, `OSILIB/MOUSERP.ASM` and `DELAYRP.ASM` in place of MOUSE.ASM and DELAY.ASM, Exhume's
`replay.c` with `-DREPLAY -DRP_FAR_STORAGE` (it keeps nothing in DGROUP), its `rpfar.asm` and
`OSILIB/STACKRP.ASM`, linked outside the overlays so the harness stays resident. It compares the
two maps: `_DATA`, `_BSS`, `_BSSEND` and every DGROUP public must keep its offset, so that near
pointers kept in the game's state are the real game's. If anything moved, the build fails and
leaves no GAME.EXE.

The hooks make the code a little longer, so DGROUP's paragraph moves with them: `exhume.toml`'s
`[replay.segments]` `first_block_para` must follow `RGAME.MAP` (rp.py says so when it does not),
and `rp.py port-dgroup` regenerates the port's table of DOS code addresses.

## The hooks

`SRC/hookgame.h`; each is the original tokens in the DOS build, which the gate proves:
- `KEY(a)`: the game's key reads;
- `RECORD_VAR`: gettime's two words (the seed), OSI_lowInit's CpuSpeed and int 12h's memory size;
- `RECORDED16`: the DOS version DISK_init reads, `farcoreleft()` in HEAP_init (it moves with the
  replay build's size and VROOMM's overlay buffer; the port places the heap from it where DOS
  does), and every read of `musicStopped`, which the music player's timer interrupt sets when a
  song ends (sound.c's MUS_PlaySong);
- the mouse reset and polls, in `MOUSERP.ASM`;
- `HOOK_EXEC()`: the session ends where GAME runs MARTIAN.EXE (no character, the ending) and where
  the game exits by itself (PartyUnconscious's game over, the scripts' end of the game). Without
  it, DOS's `exit` skips replay.c's last chunks and the recording is cut short.

`HOOK_JOURNEY` marks where the port logs the Hero's journey (docs/port/PORT.md). It is nothing in
both DOS builds, and it only reads.

Not recorded: what the expanded memory manager reports, which the port's emulated EMM gives as the
replay build's DOSBox-X does (`runtime/wou/ems.c`).

## Running

Every run copies the game folder to a scratch C:, puts the replay build there as GAME.EXE and the
session's stage over it, and runs DOSBox-X headless on `tests/replay/dosbox-x.conf` with one
batch: `[replay] dos_env` set in order, then

- **recording**: `tools/md/keyfeed.py`'s KEYFEED.COM loaded high (mode bios: each key offered after
  N of the game's own keyboard polls; a fixed date and time, so a fixed seed), then GAME.EXE. Every
  recording of a script is the same file;
- **replaying**: REPLAY.IN beside GAME.EXE, then GAME.EXE.

### The character and the stages

`rp.py chargen` runs `MARTIAN.EXE N X` (no music, no introduction) on a fresh copy of the game with
`[_chargen]`'s keys typed by KEYFEED.COM in mode dos (MARTIAN.EXE reads keys with Turbo C's kbhit
and getch): character creation, the name "Avatar", the answers, and quit. The OBJLIST it leaves
is checked against `objlist_sha1`.

A session's `setup` (`tests/replay/sessions.toml`) changes that saved game before it runs, with
`tools/md/mdsave.py`'s commands: `give`, `place`, `put`, `fill`, `teleport`, `party`, `npc`, `set`.
The result is cached in `build/dos/stage-HASH`, and DOS's runs and the port's start from it. That
is how a session reaches the dreams, the machinery, a shop or the edge of the map without
playing there.

## The dump

`SRC/rpgame.h` lists the sections: GSTA (the saved state) and HEAP (the conventional heap, every
far block of the game) once the game is set up; DATA and BSS (all of DGROUP's data) always; STAK,
RAND, NULL, CNTS; PAL and SCRN (the frame); SEGS (DGROUP's segment and the heap's, from which the
compare of DOS with the port counts the far pointers' segments).

## Masks

`exhume.toml`'s `[[replay.mask]]`, each with its reason (`why`): the start-up tick count, the
music player's state, which its timer interrupt steps whenever it comes, the stack's low mark, and
the interrupt vectors KEYFEED.COM sets in a recording.

The port against DOS adds cross masks (two DOS runs still compare these bytes): what
`port/tools/gen_dgroup.py --masks` generates (DGROUP's ranges the port has no counterpart for:
Turbo C's run-time data, string literals, the library assembly's own variables), and by hand the
file handles, the DOS code addresses of interrupt routines the port keeps as host pointers,
ObjStatus before the saved game fills it, the graphics driver's copies of its arguments, STACKRP's
words, and VarStr's slots that point at read-only literals.

## The port against DOS

`rp.py port REC OUT` runs the native port (`port/`; `MD_PORT` names a ready build) with
`--dos-replay REC` from a home folder staged as a DOS run's game folder (its SAVEGAME, then the
stage), and compares the two runs' dumps and saved games. The port writes DGROUP in DOS's layout
from its own globals (`port/game/dgroup_port.c`, generated), every pointer in DOS's form, and lays
its C graphics driver's state over the driver's block in HEAP.

`rp.py suite` checks every session at once against its DOS recording (`build/rp/NAME/rec`; made
with `rp.py check` when missing, or for all with `--dos`, which a session whose setup or keys
changed needs). Each is replayed in the port with fixes off, which must be identical to DOS. Then
it runs with the fix the session shows (its `fix`) and with `--fixes all`, which must differ from
DOS; a session without a fix must stay identical with `--fixes all`. A run in which the port
crashes never counts as "differs". Every check over the 120 sessions passing.

### The whole quest

The session `quest` plays the game from its first screen in the capsule to the hand-over to the
ending program: 6987 checkpoints, DOS and the port identical at each. Its keys are not in
`sessions.toml` but in `tests/replay/quest.keys` (`keys_file`): a line `GAP:AX` for each key, the
polls before it and the BIOS's AX in hex, between `#` notes that say what each part does. In a key
script the same key is `x:HHHH/GAP`. A run of it writes a STATE.OUT of 3.3 GB (its golden 1.9 MB,
its recording 74 KB), more than fits in memory here, so `rp.py` and `mdgolden.py` run Exhume's
`replay.py` through `tools/md/mdreplay.py`, which maps a dump and cuts out a section at a time.
With the fixes on, the day to wake up on differs from DOS, as it should (MD-007), and so does the
date after waking; nothing else.

### Goldens: the checks without DOS

Each session's DOS recording is committed as `tests/replay/NAME.rec`. A recording holds only the
game's inputs and the values it read from outside, no game data. What DOS made of it is committed
as digests: `tests/replay/golden/NAME/golden.json` (`tools/md/mdgolden.py`, over Exhume's
`golden.py`). It holds a 64-bit BLAKE2b of each dump section at each checkpoint, taken as the port
is compared with DOS (the masks, the far pointers' segments by the block they name), a SHA-256 of
each saved-game file and of each file of the session's stage. MARTIAN.EXE's sessions get
a digest of each frame, `golden/screens/NAME.json`.

- `python3 tools/md/rp.py golden [--only NAME ...]` makes them: each recording replayed twice in
  DOSBox-X, the two runs required identical, and once in the port. The words that hold far
  segments (`golden/segslots.json`) come from those DOS and port pairs.
- `python3 tools/md/rp.py verify [OUT] [--variant V] [--only NAME ...]` runs `suite`'s checks
  against the goldens, with no DOS: fixes off identical to the golden; the session's fix and
  `--fixes all` different from it; the screen session; `port-chargen`, `port-switch` and `port-orphans`. 116
  checks, all passing. A golden is stale, and fails, when its recording, its stage or the slots,
  or for the screen session its settings or MARTIAN.EXE, have changed since it was made.
- A session with an `enhance` (docs/port/FIXES.md, "Enhancements") has a second recording,
  `NAME-on.rec`, of the same keys, made in the port with that enhancement on (`rp.py port-record
  OUT NAME --enhance LIST`; `golden` makes it when missing). It is format 5, which names the
  enhancement and which DOS cannot replay, so its golden is the port's: two replays, required
  identical. `verify` checks it, and that DOS's recording of the session differs with the
  enhancement on. The port records without a mouse, so its polls are not DOS's one for one.
- `--variant` (on `port`, `suite`, `verify`, `golden`, `port-chargen`, `port-switch`,
  `martian-screens`, `port-build`) picks the port's build: `linux-gcc` (default on Linux),
  `linux-clang`, `linux-asan` (gcc with AddressSanitizer); `win-gcc` and `win-clang` with MSYS2;
  `mac-clang` on macOS. Each builds in `build/port-VARIANT`. CI runs `verify` in each
  (`docs/port/PORT.md`, "CI").

### Sound, DOS against the port

`tools/md/soundcmp.py run OUT NAME` runs a session in DOSBox-X in real time, recording its sound
and the AdLib's registers, and then in the port; `effects OUT` and `play OUT NAME...` compare the
two. The session `sfx` plays every effect with the debug key Alt+233, the music off, and `organ`
plays the pipe organ. The script's header explains the figures. Results (2026-12-22): all 56
effects send the chip the same registers and pitches; in `combat` the 146 effect notes are the
same, in order. Effects made of noise match no better between two DOS runs. The port is 1.65 times
as loud as DOSBox-X throughout.

It caught the sweep (effect 14, MUS_SweepSfx: 51 notes 26 ms apart, started by the game's code and
not by the timer), whose notes the port played 17 and 33 ms apart, on the music timer's ticks.
Each write to the emulated chip now keeps its place between two ticks (`runtime/wou/strax.c`,
`wou_timer_phase`).

### What the comparisons caught in the port

Each of these left DOS's bytes alone (both gates identical) and made the port DOS's:
- **Values left in AX.** Functions without a `return` whose callers use the result: COMBAT_Missile
  and PromptUseTarget, object.c's SearchArea and FindLoc. On the host each returns what DOS
  leaves in AX.
- **Pointers cut to 16 bits.** music.c's SoundTimer hook and VOICE(n) cast a pointer to a 16-bit
  type; main.c read GrMemorySeg as segment:offset; talkdr.c's value stack and inputStr are whole
  pointers on the host (CR-028).
- **Writing a string literal.** talk.c points `$N` at a literal and talkdr.c writes the NPC's name
  into it. DOS has no read-only data; on the host every conversation crashed (CR-001). The port
  gives it a writable copy at DOS's offset (WRITABLE_STR).
- **Index -1 and reads past a table.** `ObjStatus[-1]` and `AnimFrameShift[-1]` are DOS's bytes of
  the pointer before each table, and reads past initialised tables (DirIncrX, FurnitureTypes, the
  distance table, the missile angles, ComModeNames) read DOS's next bytes, from the dumps' image of
  DGROUP (port/game/dosbytes.c, `DOS_ELEM`, CODE_REVIEW 6.1).
- **Uninitialised locals** read before they are set (the M60's direction, Missiles' sprite
  position, InsertObj's type, and more): `STACK_JUNK` gives what DOS's frame holds.
- **A dead frame.** MUS_PlayLoopSfx hands the address of a local to the timer, which reads it
  after the function returns (CR-016); the host keeps it static.
- **The modules' own driver macros.** Eight modules call the graphics driver through `GrDriver.f`
  themselves, which on the host is the driver's image, not code: the first session to begin
  combat crashed the port. They take `gr.h`'s direct calls on the host.
- **The DGROUP table.** A far pointer kept as DOS words became a 64 KB copy over replay.c's own
  variables, the replays' first desync; of two declarations of one global, the bigger host type
  now wins (port/tools/gen_dgroup.py, gen_bss.py).
- **MARTIAN.EXE**: TM.DRV's filled ellipse (the cannon shot of the introduction), SuperTM's busy
  word after a fault, the drifting shape's 16-bit wrap, and ReadLines' end on a normalised FP_OFF.
