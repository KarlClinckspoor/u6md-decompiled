# Martian Dreams, native port: the plan

Written 2026-12-02. Sources it builds on, not repeated here:
- `../u6-decompiled/docs/PORTING_SE_MD.md`: the plan for both games (what carries over, risks).
- `docs/PORT_LESSONS_FROM_SE.md`: what the Savage Empire port taught, and where that plan was wrong.
- `../u6-decompiled/docs/PROVING_A_PORT.md` and `LESSONS_PORT.md`: the proof method.
- `../u6se-decompiled` (branch `portable`): the working model. Its files are named below as `SE:`.

## 0. Where things stand

| | Ultima VI | Savage Empire | Martian Dreams |
|---|---|---|---|
| Decompiled, gate identical | yes | yes | yes (909/909 functions named) |
| Type pass, replay build | yes | yes | yes |
| Native port, proved against DOS | 51 sessions, 5 builds | 19 sessions, 46 checks, 5 builds | 120 sessions with the whole quest, 267 checks, 7 builds (the newest sessions on Linux only so far) |
| On the shared runtime (`u6-runtime`) | yes | yes | yes |

SE took 30 November to 2 December from the type pass to every session identical plus ten fixes:
days, not the five to seven weeks the plan said. It was fast because the runtime and Exhume's replay
harness already existed, the sources were byte-identical from the start, and the proof came before
the features. MD gets all of that, plus SE's port as a near-template, so the same order is followed.

What MD shares with SE, measured on the GOG files:
- `STRAX.DRV` and `SUPERTM.DRV`: **identical files** (SE's `port/sys/strax.c` and
  `port/savage/supertm.c` apply unchanged).
- `TM.DRV`: 29,779 bytes against SE's 29,781 (a near copy: diff, then port the differences).
- `SYSTEM.LZC` (the VGA driver): different file, stored in LZCTYPE's E0h form. Not compared yet.
- The library (`SRC/LIB`, `SRC_M/LIB`): SE's, plus EMS heap compaction (`EMSNEXT.ASM`,
  `emsmerge.c`) and `MEM_size`.
- `talkdr.c` 99% SE's; the OSI assembly 99-100%.

What MD has that SE did not: 17 VROOMM overlays in `GAME.EXE`, 37 game modules (35k lines of C
against SE's ~24k), Turbo C++ 1.01 for Origin's library files, a 1,024-tile wrapping map, the dream,
machinery, survival rules, 13 cut scenes, a longer introduction.

## 1. Decisions to take first

1. **Branch**: `portable` in this repository, as in SE and Ultima VI. `main` keeps the
   decompilation. (Default unless you say otherwise.)
2. **Shared C code**: moved into `u6-runtime` before MD's port starts (Phase A). Recommended;
   the alternative is a third copy of each file.
3. **Python tools** (`rp.py`, `rpbuild.py`, `keyfeed.py`, `missing_returns.py`, `declsync.py`,
   `gen_*.py`, `segolden.py`, `fixvideos.py`): **recommended: fork them into `tools/md` / `port/tools`**,
   as the decompilation forked `tools/se`, and factor the common parts into the runtime only once
   both copies are stable. Faster now; costs a later merge.
4. **How the work runs**: done directly in the main session, not by workers (your choice,
   2026-12-02). Commit per step; push only when you say so.

## 2. The phases

Each phase ends with the checks named in it passing; a later phase never starts on a red one.
"The gate" is `tools/md/mdbuild.py --target game` and `--target martian`, both identical.

### Phase A. Shared code into the runtime (in `u6se-decompiled` and `u6-runtime`), ~1 day

Move from SE's `port/` into `u6-runtime` what MD will link too:
- `sys/strax.c` (same STRAX.DRV);
- `lib/ems.c`, `pit.c`, `dosfile.c`, `lzw.c`, `farptr.c` (the library both games share);
- `sys/timer.c`, `video.c`, `kbd.c`, `mouse.c`, and the exec handling in `dosint.c`;
- the session glue (recordings, `--video`, `--date`) if it can move without Ultima VI moving too.

Game-specific hooks stay behind `rtgame.h`. Check: SE's `rp.py suite` at 0 failures, and `rp.py
verify` against its goldens, in the five builds. Ultima VI's port does not move its submodule
pointer in this phase. When it does later, its 51 goldens decide.

### Phase B. Types, declarations, missing returns (MD, `portable`), 1-2 days

1. Add the submodules `exhume` (branch `u6-tc20`) and `runtime`. Add `exhume.toml` (SE's as the
   model: profile `borland-tc101`, `c_opts` from `tools/md/target.py`, replay magic `MDGR`).
2. `SRC/mdport.h` (Exhume's `portable.h`, as SE's `seport.h`). It replaces `se.h`'s typedefs and
   the per-file typedefs (`console.c`, `main.c`, `music.c`, `npctrack.c`, `use.c`). Then the same
   for `SRC_M`.
3. Exhume's `tools/widths.py` on the remaining plain `int`, `long` and `unsigned` (~896 in GAME.EXE).
   **Gate after each module.** Each file keeps its `/* compiler: */` line (1.00 or 1.01).
4. Declarations that disagree between files: gcc `-flto -Wlto-type-mismatch` over the host build,
   and SE's `declsync.py`. The library's definitions take the callers' `int16`. (This was the Windows
   clang portrait fault in SE.)
5. Missing returns: port `missing_returns.py` (clang `-Wreturn-type` + used-value callers + a
   reviewed table). Known: `COMBAT_Missile` (`SRC/combat.c:754`) and `DeleteObj`
   (`SRC/object.c:1058`). Host-only `AX_RETURN`/`AX_KEEP` from the disassembly. Expect more.
6. Also bring over now: `PTR2INT16` / `NEARLONG` for `talkdr.c`'s OP_VARSTR and OP_STRSEARCH,
   `STACK_JUNK`, and SE's other host macros.

### Phase C. The replay DOS build and the first sessions, 1-2 days

1. `SRC/hookgame.h`: every input of GAME.EXE through a hook that is the original tokens in the DOS
   build (keys, mouse, seed, date, DOS and drive queries, `farcoreleft`, CPU calibration, every
   read of `musicMarker` as `RECORDED16`). Gate unchanged.
2. `tools/md/rpbuild.py`: the replay build, with DGROUP's offsets checked against the map.
   **New for MD:** it still links `OVERLAY.LIB`. Put Exhume's `replay.c` in a resident segment.
   Hooks inside the overlaid modules make those overlays bigger, so the overlay buffer and
   `farcoreleft()` of the replay build differ from the original's. That is fine because they are
   recorded, but write down both values.
3. `tests/replay/sessions.toml` with `smoke`, `walk`, `save`. Check first that MD polls the
   keyboard through the BIOS (KEYFEED.COM mode bios). Fix the clock (KEYFEED's 1990-01-01 12:00);
   with it, the copy-protection question is always the same one (`gamedata/secret answers.txt`).
   An `[_chargen]` save with a character.
4. DOSBox-X with EMS **on** (music needs it). Each session recorded once, replayed twice,
   identical (`rp.py check`).
5. Measure `farcoreleft()` and the far heap's start for both programs in DOSBox-X (SE: GAME.EXE
   5A430h, SAVAGE.EXE 87080h). MD's VROOMM buffer is part of the answer.

### Phase D. The first native build, 2-3 days

1. `port/CMakeLists.txt` on the runtime. Compile SE's `port/game` equivalents, generated:
   `tu_*.c` and `dgroup_port.c` (`gen_dgroup.py`), `bss.c` (`gen_bss.py` from `SRC/BSS.ASM`),
   `MSGS.ASM`/`MONSDATA.ASM` blocks (`gen_block.py`), `gamestat_port.c`, `rpport.c`, `rpgame.h`.
2. **Overlays**: on the host the 17 overlaid modules are ordinary code. Code pointers in data (the
   use table, handlers) must dump as DOS has them: **overlay stub entries**, seg:ofs from
   `tools/md/stuborder.py` and the map. The DGROUP generator's code-pointer table lists stubs.
3. The arena: `dosmem_set_heap` with Phase C's measured heap start and block header, so the
   recorded `farcoreleft()` and the far blocks' segments match DOS.
4. Run to the first conversation. MD's own `rtgame.c` (title, data files, `mdport.cfg`, home
   folder `mdport`), binary `md`.

### Phase E. Drivers in C, each checked against the original in Unicorn, 2-3 days

1. **VGA**: unpack MD's `SYSTEM.LZC` driver entry (LZCTYPE E0h), diff its disassembly against
   SE's driver, port the differences into a copy of SE's `port/gfx/mcga.c`. Check call for call
   with `port/tests/mcga_diff.py`.
2. **STRAX.DRV**: from the runtime, nothing to do. Re-run `strax_diff.py` against MD's copy anyway.
3. **EMS**: the runtime's emulated EMM answers as DOSBox-X's configuration does. Compaction is
   Origin's code above it, so it should come free. Prove it with a session (Phase G).
4. Sound effects (`sound.c`'s hardware layer) as SE's.

**Check: the port replays `smoke`, `walk` and `save`, every dump identical to DOS, saved games
file for file.** From here on, every change is checked against DOS automatically.

Status (2026-12-02):
- VGA: done. MD's driver turned out to be Ultima VI's U6MCGA.DRV with SE's one change
  (GR_FADE_TO_SCREEN takes a destination), not SE's driver changed further: the tile loader asks
  for disk 5, GR_INIT_MEMORY loads ANIMMASK.VGA (MD has none: the load fails, as in DOS) and
  GR_ANIMATE_TILES (3Fh) is U6's. `port/gfx/mcga.c` is SE's C with those parts put back at MD's
  offsets; `port/tests/mcga_diff.py` passes (54,830 calls in three configurations, 4379 of the
  4398 code bytes run; the rest are empty procedure frames and NOPs).
- STRAX.DRV and SUPERTM.DRV are byte for byte SE's, so SE's `strax_diff.py` and
  `supertm_diff.py` already cover them. TM.DRV differs: Phase F.
- EMS and sound effects: the runtime's, unchanged; proved by the sessions.
- Test set-ups: `tools/md/mdsave.py` (Ultima VI's `u6save.py` with MD's OBJLIST) edits the
  character's saved game; `rp.py`'s `setup` takes its commands and stages the result for DOS and
  the port alike (`rp.py stage --setup "..."`).
- **The check passes** (Windows MinGW and Linux gcc, both `-O3`): `rp.py suite` replays `smoke`
  (14 checkpoints), `walk` (56) and `save` (11) in the port, every dump identical to DOS and the
  saved games identical file for file. `rp.py port REC OUT` checks one recording; `rp.py
  port-dgroup --nm NM` regenerates the DGROUP table and the masks from a Linux build's symbols.
- What it took, for the next port:
  - Host faults in the game's C, each a host branch (the DOS bytes unchanged, gates identical):
    pointers cast to `long` or `unsigned` (music.c's timer hook, `VOICE(n)`, main.c's
    `GrMemorySeg`); values left in AX by functions with no `return` (`SearchArea`, `FindLoc`,
    `COMBAT_Missile`, `PromptUseTarget`), which `-O3` turns into lost objects; visible.c's
    `a[0][AreaOffset]` over a `[40][40]` array, which `-O3` reads as row 0 only (`AREA_SQ`).
    UBSan at `-O3` and gcc `-Wreturn-type` in gnu99 mode found the last two kinds.
  - The generators: gen_dgroup gave a far pointer the port keeps as DOS words (`emsMapped`) a
    length of -4, and the copy overwrote replay.c's own variables (the first desync); gen_bss took
    `console.c`'s `char Screen` over `main.c`'s `struct tSurface` (now the bigger host type); the
    static callbacks in DGROUP and the driver's info (`DISK_NullCallback` in disk.c's overlay stub,
    gfx.c's `DiskConfirm`) are in `STATIC_FUNCS`.
  - `__ObjSerialize` saves an uninitialised stack byte (`STACK_JUNK_SET`, as Ultima VI does), so
    the replay DOS build changed and the sessions were recorded again.
  - Cross masks in `exhume.toml`, each with its reason: file handles, the saved int 8 vectors,
    ObjStatus before the saved game fills it (DOS never clears BSS), and the graphics driver's
    copies of its last call's arguments (CS:2F50..2F79, the words SE masked unexplained).

### Phase F. MARTIAN.EXE: title, introduction, character creation, ending, 2-3 days

1. `port/martian/` from SE's `port/savage/`: the OSI rewrites (`SRC_M/OSILIB`: mouse, text,
   palette, shapes, video mode, retrace), `gen_savage.py` → `gen_martian.py` (keep wrappers so the
   program starts with its data as DOS loads it), renames, `mbss.c`.
2. Title drivers: `supertm.c` unchanged (same SUPERTM.DRV), `tm.c` with TM.DRV's differences.
   `tm_diff.py`, `supertm_diff.py` in Unicorn.
3. `Calibrate` (8087 emulator, a square root): record its result.
4. The exec chain in one process: MARTIAN.EXE → GAME.EXE; GAME.EXE without a character →
   MARTIAN.EXE (Origin already frees memory first, SE-002's fix); the end, `martian.exe !`.
5. Checks, as SE's (cheaper than a MARTIAN.EXE replay build, and they found real faults):
   - `rp.py port-chargen`: the port's character creation, typed at MARTIAN.EXE's own `kbhit`
     polls, writes DOS's save byte for byte;
   - `rp.py martian-screens`: screen and DAC at every key read, DOS against the port;
   - `rp.py port-switch`: two program switches in one run.
   The introduction reads no keys. To compare it at all, MD's longer introduction needs a frame
   clock (the `--video` virtual clock is the start).

Status (2026-12-02): done. `port/tests/mosi_diff.py` (SE's `sosi_diff.py` with MARTIAN.EXE's
addresses) passes on every group.
- `port/martian/` holds SE's OSI C and drivers, renamed; `port/tools/gen_martian.py` writes
  `mrename.h`, `mbss.c` and the keep wrappers.
- `rp.py port-chargen` writes DOS's OBJLIST byte for byte (dcf00004...).
- `rp.py martian-screens`: all 32 frames identical to DOS.
- `rp.py port-switch`: GAME.EXE → MARTIAN.EXE → character creation → GAME.EXE.
- `martian.exe !` plays the ending and the credits.
- `tm_diff.py` and `supertm_diff.py` pass. TM.DRV's VGA entry is SE's file after all, so
  `tm.c` is unchanged.
- `Calibrate`: live, the count is large and machineSpeed is 1, as on a fast machine. Under
  `--clock-tick 3000` (KEYFEED's tick) the count is 2999, as in DOS. The square root is libm's.
- KEYFEED's int 1Ah now fixes the BIOS tick count when a session has a tick, and the port's
  `clock()` reads 0 under `--clock-tick`. MARTIAN.EXE's text cursor and its dialogue animation
  are timed with it.
- The host bugs found: pointers as integers (`tSurface`, `DrawSprites`, `savedPalette`); FP_OFF
  arithmetic (`ReadLines`); a 4-byte `0L` read as a pointer (`LZC_loadType`, Win64 only);
  LZC.C's near-malloc path; the empty loop in `WaitMusicFlags`. The last two are in shared code
  GAME.EXE never reaches.
- `docs/port/MARTIAN.md` describes it all.

### Phase G. Sessions across the game, 3-5 days

Set up through the saved game (`tools/md` save editor from `u6save.py`, MD's state block and type
numbers) and the debug commands, so each session is a few dozen keys. Each covers only what its keys
reach, so there is one per code path that matters. A first list (SE ended at 19; expect 25-30):

| Session | Covers |
|---|---|
| `seam-east`, `seam-north` | the 1,024-tile wrap both ways (506 wrap sites), the region cache (U6 CR-019 re-checked against the wrapping window) |
| `dream` | dream.c, dreamobj.c, dreamstg.c (three overlays) |
| `cutscene` | cutscene.c, one of the 13 |
| `power`, `belt`, `bridge`, `barge`, `jetter` | the machinery overlays |
| `survival` | air, cold, lamp fuel |
| `use3` | the use table with a three-object combination, each useact overlay at least once |
| `obelisk` | level-up |
| `revive` | party death and revive (revive.c) |
| `ranged` | `COMBAT_Missile`'s returned AX, COMBAT_FireM60 |
| `combat` | melee, LoseHP, AI_Like/AI_Unfriendly |
| `talk` | a conversation that uses OP_VARSTR / OP_STRSEARCH, talk flags |
| `crowded` | a full object table as an area loads |
| `ems-compact` | enough songs to make the EMS heap compact |
| `rest` | the tent, an hour passing |
| `longrun` | several places across the map, areas loading and unloading |
| `ending` | the last cut scene, the exec to `martian.exe !` |

Port against DOS on every one, in the five builds (Linux gcc and clang, Windows gcc and clang,
macOS clang). Build Windows clang from the start: SE's declaration fault showed only there.

Status (2026-12-07): done, 32 sessions, all identical to DOS in linux-gcc (`rp.py suite`), fixes
off and on. Besides smoke, talk, walk, save and the eight fix sessions: `ending`, `ranged` (a
rifle), `m60`, `seam-east`, `seam-corner` (the wrap at 0,0, north and west), `rest` (the tent, the
obelisk dream's level-up, the night's cold), `power` (both levers, two cut scenes, a jetter),
`revive`, `game-over`, `bridge`, `barge` (the party riding barge 4 and the barge lever), `belt`
(underground, until it stops at random), `survival` (thin air, an air bottle, a lantern run dry and
relit), `combat` (an egg hatched by the area window shifting, melee, AI_Assault, AI_Unfriendly,
AI_Like), `heal` (Dr. Blood: OP_SETNAME_Y_YOU, OP_HEAL, OP_CURE), `dream` (stages A1, 60, A4 and
the stage-85 maze to a wake trigger), `dream-foes` and `dream-20` (stages 5 and 20, whose
creatures kill the dreamer: waking by death), `dream-barge` (stage 4) and `longrun` (six places by
the debug teleport). Not made, with the reason:
- a VARSTR conversation: none of MD's 99 scripts uses OP_STRSEARCH, OP_GETSTR or $0-$9
  (`dialogue_export.py`); `heal` covers the $Y path instead;
- ems-compact: only MEM_free compacts the EMS heap, and GAME.EXE frees no EMS block in play (the
  songs stay loaded, cut scenes use fixed buffers);
- use3: covered already, useact1 by `cable-shock` (pliers, spool, cable) and `rest`, useact2 by
  `barge` and `dreamstuff`, useact3 by `survival`;
- `crowded` is `full-object-table`, `obelisk` is in `rest`, `cutscene` in `power`;
- stages 25 and 40 (the cliff, a closed cell) are left to `dream-date`'s cliff dream.
The other builds run in CI (Phase I). Found on the way: the modules' own driver macros crashed the
port at the first combat (a92ff2a), and the game's own exits cut the recording (HOOK_EXEC,
d66d400).

Added 2026-12-26, where [COVERAGE.md](COVERAGE.md) showed the everyday commands never run: `look`,
`get`, `drop`, `move` and `equip`, identical to DOS.

### Phase H. Fixes of the original's faults, 2-3 days

Off by default, a few lines under `#ifndef __TURBOC__`, `MD_FIX(FIX_...)`, one session per fix
(fix off: identical to DOS; fix on: differs where it acts; every other session identical with all
fixes on). **Test that a fault can happen before fixing it.** Candidates:
- `docs/FINDINGS.md`, "Bugs of the original": `TalkFlags[2] &= 4` for `&= ~4`, the radium
  action's uninitialised local, the precedence faults in combat.c and npctrack.c, TakeObj skipping
  objects, InsertObj's early `QuanType`, ApplyTerrainEffects' coordinates, ShowPortrait.
- Ultima VI's CR-001 to CR-022 (`../u6-decompiled/docs/CODE_REVIEW.md`), re-found by MD's type
  numbers.
- SE-003, SE-005, SE-006, SE-007, SE-008, SE-009 re-checked. SE-002 and SE-010 are already fixed
  by Origin in MD.

Videos with `fixvideos.py` for each (fix off left, fix on right).

Status (2026-12-07): eight fixes, MD-001 to MD-008 (`docs/port/FIXES.md`), each with its session;
the CODE_REVIEW's critical and high findings are covered. `tools/md/fixvideos.py` (SE's) films
seven of them (`dream-date` changes nothing on screen); `full-object-table-seen` is the session
that makes MD-008 visible. The medium findings wait for a release after v1:
- none loses a saved game, an item the story needs, or crashes; v1's promise is DOS's game exactly,
  with the eight fixes as options, and these would be more options, not corrections of v1;
- CR-012 (a spray killing an airsquid continues in the explosion's list) and CR-018 (`SearchArea`
  skips its last row at the x seam) are plain faults with a clear correction: the first candidates
  for v1.1, each with a session (an airsquid in a shotgun's spray; an egg on the last row by the
  seam);
- CR-011 (path slots leak across a level change) needs eight walkers left behind and heals itself
  at the next schedule hour: a session to prove it can happen first;
- CR-009 (followers pay movement twice) is how all three games have always played: fixing it
  doubles the party's pace per game minute, a change of the game's feel, not a fault a player
  sees; CR-010 (agrobot and janitor never step straight) may be meant (the intent is the question).
  Both need a decision, not just code, and could stay as they are.

### Phase I. Goldens, CI, release, docs, 1-2 days

`sessions.toml` expectations (`fix`, `ending`, `ending_fixed`); `rp.py suite`; DOS digests to
`tests/replay/golden/`; `rp.py verify`; CI with the gate in DOSBox-X, the encrypted data bundle
(`makebundle.sh`, `ci-fetch.sh`) and the five builds; the release workflow (`mdport-windows-x64.zip`,
`-linux-x64.tar.gz`, `-macos-arm64.tar.gz`). Docs as SE's: `docs/port/PORT.md`, `BUILD.md`,
`FIXES.md`, `MARTIAN.md`, `docs/REPLAY.md`, `port/RELEASE_NOTES.md`.

Status (2026-12-08): done; released as `port-v1.0`. Goldens for the 33 sessions and `_chargen`'s
screens (`tools/md/mdgolden.py`), `rp.py golden`, `rp.py verify` (78 checks, all passing, no DOS,
in all six builds) and `--variant`; the workflows
(`accuracy.yml`, `port-release.yml`), the bundle scripts and the docs are written. CI is green
since 8783c56: the gate (snap DOSBox-X), and verify 53/53 in linux-gcc, linux-clang, linux-asan,
mac-clang, win-gcc and win-clang. win-clang first failed 11 sessions with portraits: the library's
int parameters where GAME.EXE passes int16, as SE's (2b133cc).

## 3. Estimate

Measured against SE's actual pace (type pass to all sessions identical in two days, fixes a day
later) and scaled for MD's size and overlays: **about two to three weeks of sessions in all**.
Phases A-E, the point from which DOS checks every change, are about the first week.

## 4. Risks, and what to do about each

| Risk | Answer |
|---|---|
| Overlays in the replay build: hooks grow overlays, so the buffer and `farcoreleft()` change | recorded values; measure both builds; keep `replay.c` resident |
| Function pointers in dumps are stub entries, not code addresses | generate the stub table from the map and `stuborder.py`; first `smoke` diff shows it at once |
| The far heap's place depends on the VROOMM buffer | probe it in DOSBox-X before writing the arena (Phase C.5) |
| Two compilers in one program | the gate keeps each file under its own; the host compiles all alike |
| MD's VGA driver further from SE's than expected | Unicorn diff per entry point, as SE's was |
| Faults that only a byte compare finds (missing returns, uninitialised locals, reads past arrays, `int16` pointers, decl mismatches) | run the scans in Phase B, before any session; expect each new session to find one more |
| Music timing as an input | every `musicMarker` read recorded; player state masked in the dumps |
| Introduction not comparable without key reads | frame clock; until then, compare screens only at key reads |

## 5. First week, in order

1. Phase A in SE + runtime; SE `rp.py suite` 0 failures.
2. Phase B.1-B.3 on GAME.EXE, then SRC_M; gate per module.
3. Phase B.4-B.6.
4. Phase C (hooks, replay build, `smoke`/`walk`/`save` twice identical, `farcoreleft` probes).
5. Phase D to the first conversation.
6. Phase E; the port identical to DOS on the three sessions.
7. Phase F.
