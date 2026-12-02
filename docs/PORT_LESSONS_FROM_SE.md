# Porting Martian Dreams: lessons from the Savage Empire port

The Savage Empire's native port (`../u6se-decompiled`, branch `portable`) went from its type pass to
replaying every DOS session identically between 30 November and 1 December 2026. Ten opt-in fixes
of the original's faults followed by 2 December. The plan for both games
(`../u6-decompiled/docs/PORTING_SE_MD.md`) estimated five to seven weeks for Savage Empire. This
document records what worked, what the plan got wrong, which faults only the comparison with DOS
found, and what each of these means for Martian Dreams. It complements the plan and Ultima VI's
`docs/LESSONS_PORT.md`, and does not repeat them.

## 1. Why it was fast

- **Step 0 of the plan was already done.** The shared runtime (`runtime/`, the `u6-runtime`
  submodule: the platform layer, the DOS arena, the settings screen, the OPL emulator) and
  Exhume's replay harness (`exhume/runtime/replay/replay.c`, `tools/replay.py`) existed before the
  port started. SE linked them; it did not copy them.
- **The sources were byte-identical from the start.** Every change, host-only or not, was checked
  by the gate (`tools/se/sebuild.py --target game|savage`) within minutes. Nothing was ever
  forked.
- **The proof came before the features.** The order was:
  1. types (Exhume's `portable.h` through `SRC/seport.h`, explicit widths by `tools/widths.py`);
  2. replay hooks that are the original tokens in the DOS build;
  3. the replay DOS build, with DGROUP's offsets checked against the map;
  4. sessions recorded and replayed twice in DOSBox-X, identical;
  5. the first native build, to Intanya's conversation;
  6. the drivers in C, each checked call by call against the original in Unicorn;
  7. the port replaying DOS's recordings, every dump identical.

  Steps 1 to 5 took one day. From step 7 on, every later change was checked against DOS
  automatically.

**For Martian Dreams:** do it in the same order. Before writing any MD port code, move the parts
of SE's port that MD will share out of SE's `port/` and into the runtime. The runtime holds only
the DOS arena, the file system, Borland's library and the fixes' parsing (`runtime/sys`); the rest
is still SE's own:
- `port/sys/strax.c` (STRAX.DRV is the same file in both games);
- `port/lib/ems.c`, `pit.c`, `dosfile.c` and `lzw.c` (the library both games share);
- `port/sys/timer.c`, `video.c`, `kbd.c`, `mouse.c` and the exec handling in `dosint.c`.

Prove the move with SE's `rp.py suite`, which must stay at 0 failures. Otherwise MD starts with
a third copy of each file (Ultima VI's port has the first).

## 2. What the plan got wrong

- **EMS.** The plan proposed running the proofs with EMS off. That cannot work: without EMS the
  games play no music ("No EMS found; no music possible", `music.c`), and the music matters,
  because it is an input (next point). The proofs ran with EMS on in DOSBox-X
  (`tests/replay/dosbox-x.conf`). The port's emulated EMM (`port/lib/ems.c`) reports exactly what
  that configuration reports, so the EMM's answers need no recording. MD's library adds
  compaction to the EMS heap: emulate it the same way and cover it with a session that loads
  enough songs to compact.
- **The music is an input.** The game waits for a jingle to reach a marker that the music
  player's timer interrupt sets (`musicMarker`), so how many times the game polls it depends on
  timing. Every read of `musicMarker` is recorded (`RECORDED16`). The player's own state in DATA,
  BSS and STRAX.DRV's heap block is masked in the dumps.
- **The launcher did not need its own replay build to be trusted.** The plan put a SAVAGE.EXE
  replay build last (step 6). Instead, three cheaper checks proved it:
  - `rp.py port-chargen`: character creation in the port, typed at SAVAGE.EXE's own `kbhit`
    polls (`--feed-dos`, KEYFEED.COM's mode dos), writes DOS's OBJLIST byte for byte;
  - `rp.py savage-screens`: the screen and the DAC at every key read, DOS against the port,
    frame by frame, for character creation, the menu's pages, the ending and the in-progress
    message;
  - `rp.py port-switch`: two program switches in one run.

  These are worth more than a replay build, and they found two real faults (section 3). For
  MARTIAN.EXE, start with the same three. The title and introduction read no keys and were not
  compared; MD's longer introduction will need a frame clock to be compared at all.

## 3. Faults in the port that only the comparison with DOS found

Each of these let the port build, run and look right. Only a byte compare with DOS showed it.

- **Missing returns.** Turbo C lets a function fall off its end with whatever AX holds, and its
  callers use that. Compiled for the host, the same function returns garbage.
  - `COMBAT_Missile` has no `return`. In DOS AX keeps `Missiles`' result, and the AI's
    line-of-fire test reads it. In the port an NPC with a readied bow went another way than in DOS.
    Only a session with a ranged weapon readied (`archer-ammo`) showed it: the melee `combat`
    session never calls it.
  - `tools/se/missing_returns.py` finds more. gcc gives no warning for implicit `int`, so the
    script runs clang's `-Wreturn-type` with the port's own compile commands, finds the callers
    that use the value, and keeps a table of reviewed cases. It found four more: AddObj, DeleteObj,
    PushBoulder and OrchidLoseHP.
  - The fix, on the host only, returns what the disassembly (objdump `-m i8086`) shows DOS leaves
    in AX: `AX_RETURN` and `AX_KEEP` in `SRC/seport.h`.
  - One of them was a fault of the original game too: OrchidLoseHP's leftover AX became the
    attacker's experience (fix SE-009).

  **MD still has two of them:** `COMBAT_Missile` (`SRC/combat.c:754`) and `DeleteObj`
  (`SRC/object.c:1058`) end without a `return`. Origin fixed `AddObj`. Port `missing_returns.py`
  and run it before the first session, not after.
- **Uninitialised locals.** `Credits` in SAVAGE.EXE sums heights into a local it never clears. In
  DOS the stack happens to hold 0 there; the port had host junk and scrolled no credits.
  `STACK_JUNK(0)` gives the host DOS's value.
- **Reads past an array** that DOS answers from the next variable: `diskDrive[9]` reads
  `driveKind[0]`, and `chanUser[13..16]` reads `tickTime`'s bytes. Keep DOS's layout, or give
  the host the same value.
- **A pointer kept in an `int16`** (`talkdr.c`'s OP_VARSTR and OP_STRSEARCH). Ultima VI's
  `PTR2INT16` and `NEARLONG` keep the whole pointer on the host. MD's talkdr.c is 99% SE's: bring
  these over as they are.
- **Program switches.** Every exec must reach the port's handler, not just the first. The game
  without a character runs the launcher, whose character creation runs the game again. Each
  program must also start with its data as DOS loads it, initialised data included:
  - GAME.EXE's whole DGROUP is kept over the dump table (`se_dg_keep`);
  - SAVAGE.EXE's variables are kept through generated wrappers (`port/tools/gen_savage.py`).

  MD has the same two programs, so reuse the generator.
- **Declarations that disagree between files.** GAME.EXE's C declares the library it shares with
  the launcher with `int16` parameters, and the library defined them with `int`. Under Turbo C
  both are 16 bits; on the host they are not. The Windows x64 convention leaves a 16-bit
  argument's upper bits undefined. gcc and Linux clang widen it anyway, but Windows clang does
  not. So `LZC_load` read a garbage index, and every conversation portrait lost its face, in that
  one build of five. gcc's `-flto -Wlto-type-mismatch` lists every such pair. MD links the same
  library: run it before the first session, and give the library's definitions the callers'
  `int16`, which Turbo C compiles to the same bytes. It also argues for building with Windows
  clang from the start.
- **`printf` with a missing argument.** SAVAGE.EXE's in-progress message has a `%s` and no
  argument; DOS prints nothing there. The port passes `""`.

## 4. Sessions

- **A fixed clock gives a fixed seed.** KEYFEED.COM's clock (1990-01-01 12:00) seeds the random
  generator. It also fixes the copy-protection question: always page 22's. Every session starts
  with the same opening that answers it. The port's `--date` gives a live run the same clock.
- **Set up through the saved game, not by walking.** `rp.py`'s setups edit the character's saved
  game before the recording, for example:
  - give the dark moonstone one hit point to reach the ending;
  - make Triolo's arrows something else (`archer`);
  - add 2,260 objects to fill the object table (`crowded`);
  - add talk flags.

  A session then needs only a few dozen keys. MD's machinery, survival rules and wrap-around seam
  can be set up the same way.
- **Each session covers only what its keys reach.** The melee combat session missed
  COMBAT_Missile; a walk misses the object table's limit. Write a session for each code path that
  matters, and expect a new one to find something.
- **Keep each session's expectation in `sessions.toml`** (`fix`, `ending`, `ending_fixed`).
  `rp.py suite` then replays every session in the port against its DOS recording. Fixes off, the
  port must match DOS. The session's own fix, and `--fixes all`, must make it differ. A session
  that shows no fix must stay identical with every fix on. SE ends at 46 checks over 19 sessions.
  The DOS results are then committed as digests (`tests/replay/golden/`, `rp.py golden`), so
  `rp.py verify` and CI run every check without DOS.
- **Fed keys and `getch`.** KEYFEED's gap counts `kbhit` polls. A key that the program reads with
  `getch` alone, as SAVAGE.EXE's main menu does, comes at once whatever its gap. That is right
  for the tests, but a live video needs the wait (`port/savage/srun.c` waits only under
  `--video`).

## 5. Fixes of the original's faults

- **Off by default.** With fixes off the port plays exactly as DOS does. Each fix is a few lines
  under `#ifndef __TURBOC__`, guarded by `SE_FIX(FIX_...)`, and registered in `port/sys/fixes.h`
  and `fixes.c`. The DOS builds never see a fix, so the gate and the replay build's size are
  unchanged.
- **One session per fix.** Fix off, the session is identical to DOS. Fix on, it diverges at the
  point where the fix acts. The other sessions stay identical with every fix on.
- **Test whether a fault can happen before fixing it.** Two of Ultima VI's faults turned out
  unreachable in SE. CR-019 (the region cache) cannot happen because the window shifts in step
  with the area's origin. CR-002 (the inventory scroll) cannot happen because SE's inventory never
  scrolls. Both are documented, not fixed.
- **Ultima VI's code review, applied to SE** (`../u6-decompiled/docs/CODE_REVIEW.md`, CR-001 to
  CR-022):
  - five still applied and were fixed (CR-004, CR-014, CR-017, CR-013, CR-007);
  - one is handled by the port (CR-009);
  - one was fixed by Origin (CR-005);
  - the rest are in code SE does not have.

  Run the same review on MD's code. Also check SE's own fixes there:
  - **Origin already fixed two in MD.** The no-character exec frees memory before running
    MARTIAN.EXE (SE-002, `SRC/main.c:708`). The launcher's songs test `musicOn == 1` (SE-010:
    SAVAGE.EXE tested a flag for -1 that is only ever 0 or 1, so its menu and ending were silent).
  - **The others need checking:** SE-003 (the fuse's object number), SE-005 (weight 255), SE-006
    (dismissing the active member), SE-007 (a weapon without ammunition), SE-008 (the full object
    table) and SE-009 (OrchidLoseHP's leftover AX).

## 6. Tools that paid off

- **`--video`** films a replay at the game's own pace. One frame per tick of a virtual clock,
  which counts the time the busy-loop delays would have taken (none in a replay) plus 25 ms per
  key poll. The music comes from int 8 run by the frames, with the OPL chip rendered in step.
  The dumps are the same with and without it.
- **`tools/se/fixvideos.py`** puts each fix's two runs side by side: fix off on the left, fix on
  on the right, with the left run's sound in the left channel and the right run's in the right.
  The videos were the fastest way to show a fix to a person, and twice showed that a session
  did not show what it was meant to:
  - the explosion was off-screen;
  - the lost objects were never seen.
- **Measure sound instead of trusting it.** ffmpeg's `volumedetect` on each channel showed which
  runs had music (about -32 dB) and which were silent (-91 dB). That is how SE-010's silence was
  found to be the original's.
- **Build on WSL's own file system** (`~/seport-replay`), not on `/mnt/c`: much faster.

## 7. What is new for Martian Dreams

The plan's section 3 still stands. The SE port adds these points:

- **Overlays.** On the host the 17 overlaid modules are ordinary code. In DOS the overlay
  buffer takes conventional memory, so measure `farcoreleft()` in DOSBox-X for both programs, as
  SE's were measured (GAME.EXE 5A430h, SAVAGE.EXE 87080h). Code pointers in data that DOS's dumps
  hold must be the stub entries.
- **Two compilers in one program** (Turbo C++ 1.00 for the game, 1.01 for Origin's library). The
  host compiles both the same way. The gate keeps each file under its own compiler.
- **MARTIAN.EXE's `Calibrate`** uses the 8087 emulator and a square root: record its result,
  as GAME.EXE's CPU speed is recorded.
- **The map wraps at 1,024 tiles.** Write a session that crosses the seam both ways early. The
  region cache (CR-019), which could not go wrong in SE, should be re-checked against MD's
  wrapping window.

## 8. A first week for Martian Dreams

1. Move SE's shareable port files into the runtime; SE's suite must stay at 0 failures.
2. The type pass on MD, with the gate after each module.
3. Port `missing_returns.py` and fix COMBAT_Missile and DeleteObj on the host only, checking AX
   in the disassembly.
4. The replay hooks and the replay DOS build, with DGROUP's offsets checked; record `smoke`,
   `walk` and `save`, and replay each twice in DOSBox-X.
5. The first native build, on the shared runtime, to the first conversation.
6. MD's VGA driver in C against the original in Unicorn, then the port against DOS on the three
   sessions.
7. MARTIAN.EXE's character creation and screens, checked as SE's were (section 2).
