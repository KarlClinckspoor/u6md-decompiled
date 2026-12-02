# MARTIAN.EXE in the port

The port starts as DOS does, with `MARTIAN.EXE`: CONFIG.MD's cards, the title, the introduction,
the main menu, character creation and the ending. It runs `GAME.EXE` in the same process.
- `--game` starts with `GAME.EXE` directly.
- A recording or a replay (`--record`, `--dos-replay`) is always `GAME.EXE`'s alone.

Savage Empire's port, `SAVAGE.EXE` beside its `GAME.EXE` (u6se-decompiled's
`docs/port/SAVAGE.md`), is the model. Most of it carries over unchanged: MARTIAN.EXE's assembly
and its two title drivers are SAVAGE.EXE's code.

## The pieces

- **Its C**, `SRC_M/` as the DOS build compiles it, with host branches (`#ifndef __TURBOC__`)
  where Turbo C and the host differ:
  - inline assembly: `LIB/screen.c`, `OSILIB/VMODE.C`, `OSILIB/PALUSED.C`;
  - near pointers declared as words: `main.c`'s and `title.c`'s `struct tSurface`, `sprites.c`'s
    `DrawSprites`, `LIB/drvdata.c`'s `savedPalette` (and `OSILIB/PALSAVE.C`, `OSILIB/SHPHIGH.C`,
    which use them);
  - `main.c`'s `ReadLines`, which ends its loop on FP_OFF arithmetic (FP_OFF of an arena pointer
    is normalised in the port);
  - the declarations of `LZC_loadType`, whose last argument DOS's C passes as `0L`. On Win64 a
    fifth argument goes on the stack, and the 4-byte `0L` was read as an 8-byte pointer;
  - `LIB/tmdrv.c`, `LIB/supertm.c`: the drivers' entries are the C drivers' functions.
- **The library it shares with GAME.EXE** (`SRC/LIB`: `LZC.C`, `HEAP.C`, ..., and `SRC/music.c`)
  is GAME.EXE's port's, with two host branches added for paths only MARTIAN.EXE takes:
  - `LZC.C`: near `malloc`'s buffers are the host's, as in SE;
  - `music.c`'s `WaitMusicFlags`: DOS spins on a flag the timer interrupt changes. gcc made that
    loop endless, so the host pumps the platform in it.
- **Its names**: every public name it defines that `GAME.EXE`'s port does not share becomes
  `M_<name>` (`port/martian/mrename.h`), and its BSS is one block in DOS's order
  (`port/martian/mbss.c`). Both come from `port/tools/gen_martian.py`; rerun it after changing a
  type in `SRC_M`. The build force-includes `port/martian/mport.h` on its sources.
- **Its drivers in C**, SE's files unchanged (TM.DRV's and SUPERTM.DRV's VGA entries are the same
  code in both games):
  - `port/martian/tm.c`: TM.DRV entry 0 (`port/tests/tm_diff.py`: 34,740 calls identical);
  - `port/martian/supertm.c`: SUPERTM.DRV entry 0, rotated and scaled shapes
    (`port/tests/supertm_diff.py`: 10,541 calls identical).

  Each is tested against the original driver run in Unicorn, call by call, on MD's own shapes
  (TITLE, CREATE, SCENE1, ENDGAME, MDMENU and LOGOS.LZC, the font from FONTS.LZC).
- **Its assembly in C**: `port/martian/osilib/`, SE's `port/savage/osilib/` with MD's names.
  `port/tests/mosi_diff.py` runs each routine against the original's in MARTIAN.EXE (Unicorn),
  call by call, as SE's `sosi_diff.py` does: TEXT (with `TXT_select`, MARTIAN.EXE's alone),
  SHAPE, VIDEO, MOUSE, EVENTS, KEYB, CALIB and RANDOM all pass. The addresses are
  MARTIAN.EXE's: the link map's publics, and the rest found by their code bytes or moved with
  their module. The DS offsets come from the assembly's comments.
- **The Turbo C library calls** `GAME.EXE` does not make: `port/martian/mrun.c`. These are
  `kbhit`, `getch`, `ctrlbrk`, `setcbrk`, `time`, `clock`, `gettime`, `delay`, `open`, `read`,
  `write`, `close`, `fopen` (`mport.h` maps them to the `m_` functions), and the frame wait.

## One process, two programs

`port/sys/portmain.c`'s `on_exec` handles three execs:
- `MARTIAN.EXE`'s `execl("game.exe", 0)` after a character is made (`SRC_M/main.c`);
- `GAME.EXE`'s `execl("martian.exe", ...)` without a character (`SRC/main.c`);
- the ending, `martian.exe !` (`SRC/cutscene.c`).

Each one jumps back to `main`, which runs the program asked for with its command line. Each
program starts as DOS loads it:

- a fresh DOS arena;
- farcoreleft() as DOS gives it: `GAME.EXE`'s 55E50h, `MARTIAN.EXE`'s 7D910h. MARTIAN.EXE loads
  27AC0h bytes less: its image is 1BAD0h bytes against the replay GAME.EXE's 43590h, minalloc 0
  for both;
- its data, initialised and not, as it was before the first program ran:
  - **GAME.EXE's:** its whole DGROUP, kept over the replay dumps' table (`port/game/rpport.c`'s
    `md_dg_keep`): every global, the statics, the shared library's data, and the literals it
    writes into.
  - **MARTIAN.EXE's:** every variable its C files and its assembly's ports define, statics
    included (`port/martian/mkeep.c`, compiled through `port/martian/keep/stu_*.c`; all three from
    `port/tools/gen_martian.py`).
  - **Both:** BSS zeroed (`md_bss`, `m_bss`), and the resets of `ems.c`, `pit.c` and `dosfile.c`.

What stands for the machine stays as the program before left it: the EMM's pages, the interrupt
vectors and the AdLib chip.

For tests, `--exit-on-exec` ends the run at the first exec, and `--exec-limit N` ends it at the
Nth.

## Checked

`python tools/md/rp.py port-chargen OUT` runs the port's character creation as `rp.py chargen`
runs DOS's:
- `[_chargen]`'s arguments (`N X`), date, time and clock tick;
- its keys typed at MARTIAN.EXE's own kbhit polls (`--feed-dos`, KEYFEED.COM's mode dos);
- ended where MARTIAN.EXE runs GAME.EXE (`--exit-on-exec`).

The OBJLIST it writes is the DOS run's, byte for byte (`objlist_sha1` in
`tests/replay/sessions.toml`), on Windows and Linux. The DOS gates are unchanged: `MARTIAN.EXE`
and `GAME.EXE` are both identical to the originals.

`python tools/md/rp.py martian-screens OUT [--session NAME]` compares the screens.
- **How:** it runs a MARTIAN.EXE session in DOSBox-X and in the port, with the same date, time and
  keys typed at the same polls.
- **Frames:** at every key MARTIAN.EXE reads, before the key is given, the screen (A000:0000) and
  the DAC are appended to a file: KEYFEED.COM's dump in DOS, `--dump-screens` in the port.
- **Result:** `_chargen`'s 32 frames are identical to DOS's.
- **The clock:** MARTIAN.EXE times its text cursor and its dialogue animation with `clock()`, the
  BIOS tick count. When a session has a `tick`, KEYFEED.COM answers int 1Ah function 0 with a fixed
  count (the start time's), and the port's `clock()` reads 0 under `--clock-tick`. Without that,
  frames 8 to 15 differed by the cursor's blink.

`python tools/md/rp.py port-switch OUT` checks two switches in one run:
- `GAME.EXE` from the game folder's saved game, which has no character: "You must first create a
  character", then `MARTIAN.EXE`;
- its title and introduction, ended by keys, then `[_chargen]`'s keys make a character;
- the menu's third entry runs `GAME.EXE` again, where the run ends (`--exec-limit 2`).

The character must be in OBJLIST. It is not DOS's character: with music and the introduction on,
MARTIAN.EXE's random numbers follow the title's frames, which are timed by the music.

**Calibrate** (MARTIAN.EXE's machine speed test) waits for `time()` to change, then counts until
it changes again.
- Live in the port, the count is large and machineSpeed is 1, as on a fast machine.
- Under `--clock-tick 3000` (KEYFEED's tick in mode dos) it counts 2999, as DOS does, and
  machineSpeed is again 1.
- Its square root is the host's libm.

Seen headless, with screenshots: `martian.exe !`, run as GAME.EXE runs it after the last battle,
plays the ending and the credits from the new character's saved game.

Not yet:
- `MARTIAN.EXE`'s replay build;
- a comparison of the title and introduction. They read no keys and run on time and on the
  music, so they need a frame clock first.
