# Code review of the decompiled GAME.EXE and MARTIAN.EXE

Reviewed on 2026-12-02. Nothing in the code was changed. The only file the review added is this one.

## 1. What was reviewed

`SRC/*.c` and `SRC/*.h`, with the library C in `SRC/LIB` and `SRC/OSILIB`, hold the C source of
Martian Dreams' `GAME.EXE` (Origin, 1991), recovered by decompilation. `SRC_M/*.c`, `SRC_M/LIB` and
`SRC_M/OSILIB` hold `MARTIAN.EXE`'s: the title, the introduction, character creation and the
endgame. Built with Turbo C++ 1.00 and 1.01 (16-bit `int`, far pointers, packed structs), both trees
rebuild the original executables byte for byte (`tools/md/mdbuild.py`). **What the code does is
therefore what the 1991 game does.** A defect described here is a defect of the original program,
not of the decompilation. No finding gave reason to suspect a decompilation error.

The same C is also compiled natively for 64-bit Windows and Linux by `port/`. The port must behave
exactly like DOS: every recorded session must replay identically in both. Several facts about the
port decide whether a construct is a hazard:

- It builds with `-std=gnu89 -fsigned-char -fwrapv -fno-strict-aliasing -w` (`port/CMakeLists.txt:47`).
  Signed overflow wraps, plain `char` is signed and aliasing is permitted, so those classes of
  undefined behaviour are not hazards here. All warnings are off.
- GAME.EXE's uninitialised data (BSS) is one block, `md_bss`, in DOS order (`port/sys/bss.c`);
  MARTIAN.EXE's is `m_bss` (`port/martian/mbss.c`). A small read or write past a BSS array hits the
  same neighbour as in DOS, except where the neighbour is a pointer: those are 8 bytes on the host
  against 4 in DOS (`bss.c` reserves 8, so the byte just before the next variable is the top byte of
  a host pointer).
- **Initialised** tables (`DirIncrX`, `DirIncrY`, `DirNames`, `DistanceTable`, `MissileAngles`,
  `FurnitureTypes`, ...) are ordinary separate C objects. `port/game/dgroup_port.c` only maps them to
  their DOS offsets for the replay dumps. An out-of-bounds read of such a table reads different
  bytes on the host.
- Blocks from `MEM_alloc` (`ScratchBuf`, `Schedule`, `PathData`, `TileFlag2`, ...) live in the
  runtime's emulated DOS arena, so a small overrun of one reads the same arena bytes as DOS, as long
  as the arena's contents match.
- `STACK_JUNK_SET`/`STACK_JUNK_FILL` (`SRC/mdport.h`) give a fixed value to locals the original
  reads before setting them. Today there is one use: `containerPos.raw[2]` (object.c:1642).
- Functions that fall off their end while a caller uses the value are already handled: each has a
  `return` under `#ifndef __TURBOC__` (FindLoc, SearchArea, PromptUseTarget, COMBAT_Missile, ...). A
  scan of every definition without a value-returning `return` found no other one whose value is
  used, in SRC or SRC_M. `AX_RETURN`/`AX_KEEP` (`mdport.h`) are defined but not used.
- `WRITABLE_STR` (`mdport.h`) exists for literals the game writes into, but no file uses it (CR-001).

## 2. How

Every line of these files was read, in seven parallel passes, each followed by a check by hand of
its findings against the source:

- combat.c;
- object.c, visible.c, canmove.c, egg.c, objtype.c, typetest.c, map.c;
- console.c, status.c, gfx.c, talk.c, talkdr.c;
- npctrack.c, gameloop.c, rest.c, gamestat.c, disk.c;
- objcmd.c, use.c, useact1.c, useact2.c, useact3.c, lever.c, bridge.c, belt.c, barge.c, jet.c,
  power.c, revive.c;
- main.c, music.c, sound.c, cutscene.c, dream.c, dreamobj.c, dreamstg.c, and `SRC/LIB` (HEAP.C,
  HEAPFREE.C, LIBOPEN.C, LIBREAD.C, LIBSEEK.C, LIBSIZE.C, LZC.C, LZCLOAD.C, LZCTYPE.C, MEMORY.C,
  emsmerge.c), `SRC/OSILIB/drvnames.c`;
- `SRC_M`: main.c, music.c, title.c, sprites.c; `SRC_M/LIB`: HEAP.C, HEAPFREE.C, LIBOPEN.C,
  LIBREAD.C, LIBSEEK.C, LIBSIZE.C, LZC.C, LZCLOAD.C, LZCTYPE.C, MEMORY.C, drvdata.c, emsmerge.c,
  palfile.c, screen.c, supertm.c, surface.c, tmdrv.c; `SRC_M/OSILIB`: FADEIN.C, FADESTEP.C,
  PALSAVE.C, PALUSED.C, SHPHIGH.C, VMODE.C; and, for Group B only, `port/martian/*.c` (mbss.c,
  mkeep.c, mrun.c, objhdr.c, tm.c) and `port/martian/osilib/*.c` (calibdrv.c, hw.c, keyb.c, random.c,
  shape.c, text.c, video.c read; events.c and mouse.c skimmed, as MARTIAN does not call them).
  `port/martian/supertm.c` (about 8,100 lines, a mechanical translation of the driver) was skimmed
  for structural hazards, not read line by line.

Headers, `port/sys/bss.c`, `port/game/dgroup_port.c`, the runtime functions that replace the
assembly (`runtime/wou/rand.c`, `osi.c`, `pit.c`, `dosfile.c`, `mouse.c`) and the callers or callees
needed for each finding were read as required. Some findings that depend on data were checked
against the shipped files with read-only scripts: the decoded conversations (`dialogue.json`),
`ANIMDATA`, `MUSIC.LZC`, `SCENETXT`, the initial `SAVEGAME/OBJLIST`, and `GAME.EXE`'s DGROUP bytes.
Nothing was compiled, run or played.

The review looked for two groups of defects:

- **Group A, bugs of the 1991 game.** Wrong logic or operator, off-by-one, wrong variable,
  precedence, missing `break`, inverted test, table indexed past its end, signed/unsigned confusion,
  overflow that changes an outcome, dead code that was meant to run, objects lost or duplicated,
  soft-locks.
- **Group B, hazards for the native port.** Behaviour that differs on a 64-bit host or is undefined
  in C: uninitialised reads not covered by `STACK_JUNK*`, out-of-bounds accesses whose neighbour
  differs on the host, reliance on 16-bit `int` or 2-byte pointers, pointers kept in integers,
  writes into string literals, mismatched declarations between files, busy-waits.

`docs/FINDINGS.md` ("Bugs of the original, kept in the sources"), `docs/MECHANICS.md` and
`docs/GAME_NOTES.md` already record a number of oddities. The **Known** column says where each
finding was already recorded:

- **source**: a comment at the spot (`sic`, or a description);
- **FINDINGS**: `docs/FINDINGS.md`;
- **MECHANICS**: `docs/MECHANICS.md` (or `GAME_NOTES.md`, said so);
- **new**: first recorded here.

### Severity and confidence

- **critical**: crash, corruption of the object lists or the saved game, soft-lock, or loss of a
  quest item.
- **high**: a wrong outcome a player would notice (combat, items, NPCs, quest, economy).
- **medium**: wrong, but minor or rare; or a port divergence from DOS in ordinary play.
- **low**: cosmetic, dead code, latent, or harmless.

Severity rates the consequence. A critical finding can still need a rare trigger, and the trigger
is stated with each one.

- **confirmed**: the code path and its effect were read and verified.
- **likely**: the code path is verified, but the effect also depends on runtime state or data
  that was not observed.
- **possible**: plausible from the code. The finding says what would confirm it.

## 3. Limits

- Nothing was run. Each "likely" or "possible" finding states the in-game or debugger check that
  would settle it. The DOS stack contents behind the uninitialised locals (CR-013, CR-014, CR-020,
  CR-027) were not derived from a disassembly.
- The map data was not scanned. Whether tile 0x6f (CR-005) or hazard 0x1cf (CR-008) lie where the
  party walks, and whether the surface edges are reachable (CR-018), is not settled.
- `port/martian/supertm.c` was only skimmed. The assembly of either program (`*.ASM`) was not
  reviewed, except where a C rewrite was compared with it (`port/martian/osilib/random.c`).
- The recorded sessions (`tests/replay/sessions.toml`: `_chargen`, `smoke`, `walk`, `save`) contain
  no conversation, no combat and no dream. The port's paths through talk, combat and the dream have
  not been compared with DOS by replay, which is why CR-001 can still exist.

## 4. Summary table

| Id | Sev. | Grp | Known | Where | Title |
|---|---|---|---|---|---|
| CR-001 | critical | B | new | talk.c:174; talkdr.c:1103 | Every conversation writes the NPC's name into a string literal (fixed in the port) |
| CR-002 | critical | A | new | object.c:1081; combat.c:2952 | Deleting a container on the map stops spilling after a filled bag: the rest is orphaned |
| CR-003 | critical | A | new | object.c:1085, 702, 897 | Deleting a carried container spills only its first item: the rest is orphaned |
| CR-004 | critical | A | new | useact2.c:1034 | Dreamstuff used in a full pack destroys what it held (the M60) |
| CR-005 | critical | A+B | MECHANICS (question) | dreamobj.c:137 | Tile 0x6f before the dream's lookup writes `AnimFrameShift[-1]`: the `OrigShapeType` pointer |
| CR-006 | critical | A+B | new | useact2.c:729 | Paint sprayed at a map tile reads and clears a bit of `ObjStatus[-1]` (TalkFlagsHi's segment) |
| CR-007 | high | A | new | objcmd.c:363; talkdr.c:809, 275 | Shop quantities wrap at 16 bits and run into the quality byte |
| CR-008 | high | A | MECHANICS (part) | gameloop.c:454, 508 | Hazard 0x1cf kills a victim at 1 HP: guard tests NPC 0, range wraps |
| CR-009 | medium | A | new | npctrack.c:560-666 | Followers pay movement twice per leader step |
| CR-010 | medium | A | new | npctrack.c:1248 | Agrobot and janitor never take a straight step, and crush what is ahead |
| CR-011 | medium | A | new | npctrack.c:1503, 1934 | Path slots leak across a level change and stall the schedules |
| CR-012 | medium | A | new | combat.c:782, 1183 | A spray that kills an airsquid continues in the explosion's hit list |
| CR-013 | medium | A+B | new | combat.c:1745, 1806 | M60 sets the player's frame from an uninitialised `dir` |
| CR-014 | medium | A+B | new | gfx.c:407, 605 | `spr_x`/`spr_y` read before set for a projectile never seen |
| CR-015 | medium | A | new | talk.c:535 | Dismissing a companion in combat leaves `Active` stale |
| CR-016 | medium | A+B | new | sound.c:570 | Looping sound effect plays from a dead stack local |
| CR-017 | medium | A | MECHANICS (cause) | dream.c:302 | Waking from the cliff dream rewinds the calendar |
| CR-018 | medium | A | new | object.c:762, 780 | `SearchArea` skips its last row when x2 is 0x3ff or wraps |
| CR-019 | medium | A | new | object.c:1758, 1865 | Full object block or full table: objects lost on save and load |
| CR-020 | medium | B | source, FINDINGS (DOS) | object.c:1405 | `InsertObj`'s uninitialised `objTyp` is not covered in the port |
| CR-021 | medium | A+B | source, FINDINGS | npctrack.c:1451 | Blocked-next-to-goal test indexes `DirIncrX` with the raw path byte |
| CR-022 | medium | A+B | new | objcmd.c:1309 | Pushing north-west reads `DirIncrX[8]`/`DirIncrY[8]` |
| CR-023 | medium | B | new | gameloop.c:1559, 1575, 1615 | Debug keys keep a pointer in an `int16` and print it with `%s` |
| CR-024 | medium | B | new | port/martian/tm.c:1049; SRC_M/main.c:2083 | TM.DRV +2A is a stub: the cannon shot's trail is not drawn |
| CR-025 | medium | B | new | SRC_M/main.c:1419 | `(movFrame + (unsigned)... - 1) % 7` is 1 in DOS, 3 on the host |
| CR-026 | medium | A+B | new | useact1.c:646; power.c:68; console.c:724 | `ObjStatus[-1] &= ~0x20` when `AddMapObj` fails |
| CR-027 | medium | B | FINDINGS (DOS side) | objcmd.c, useact1.c, useact2.c, main.c, ... | Known uninitialised locals, none covered in the port |
| CR-028 | medium | B | PORT_PLAN (planned) | talkdr.c:330, 571, 665 | Conversation strings kept as `int16`, `lstack[-1]` unguarded |
| CR-029 | medium | A | new | SRC_M/main.c:385 | MARTIAN with a little EMS free stops with "Insufficient memory." |
| CR-030 | low | A | new | combat.c:444, 2925 | `COMBAT_begin` reads `Party[partyIdx]` before the bound test |
| CR-031 | low | A | new | combat.c:1042 | Giant maw kill marks the maw dead, not its tentacles |
| CR-032 | low | A | new | combat.c:2706 | `bits >>= 1` on a negative mask never ends (latent) |
| CR-033 | low | A | new | combat.c:2447, 2501 | Rampage loops lose the `FindLoc` cursor inside `LoseHP` |
| CR-034 | low | A | FINDINGS (cause) | npctrack.c:922 | The `=+` path builder reads past `ScratchBuf` and can spin |
| CR-035 | low | A | new | rest.c:384 | Rest-heal cooldown runs out during the rest itself |
| CR-036 | low | A | MECHANICS (rule) | npctrack.c:1921 | Leader throttle stops `Party[0]`, not the leader |
| CR-037 | low | A | new | npctrack.c:765 | A slide after a blocked diagonal is charged and faced as a diagonal |
| CR-038 | low | A | new | npctrack.c:639 | `pass < 2` is always true: the belt test is dead |
| CR-039 | low | A | new | rest.c:345, 349, 434 | Tent creation failure writes `ObjShapeType[-1]` |
| CR-040 | low | A | new | gameloop.c:1242 | "Everybody within 8 tiles" ignores the level |
| CR-041 | low | A+B | new | npctrack.c:1544, 1600, 1801, 2028 | Small schedule and path slips |
| CR-042 | low | A | new | object.c:1503, 961 | Quantity code given the frame bits; stacks with a frame never merge |
| CR-043 | low | A+B | new | visible.c:206, 229 | Flood fill reads past `DistanceTable[8][8]` |
| CR-044 | low | B | new | egg.c:307-311 | Egg warning can print `DirNames[-1]` |
| CR-045 | low | A | MECHANICS (part) | egg.c:214 | A 0x144 embryo returns before the egg is marked hatched |
| CR-046 | low | A+B | new | object.c (various) | Lineage leftovers: `GiveObj`'s `obj`, reads at -1, `InsertObj` prev < 0 |
| CR-047 | low | A | new | object.c:979, 1153, 2281, 2498; map.c:255 | Small object and map slips |
| CR-048 | low | A+B | new | talkdr.c:389, 401, 788; console.c:2149 | Latent conversation-opcode faults (unused by the shipped scripts) |
| CR-049 | low | A+B | new | status.c:236, 324; gfx.c:452 | Unchecked indexes and 16-bit products in the panels and missiles |
| CR-050 | low | A+B | MECHANICS (part) | talk.c:212, 458, 475; console.c:1237, 1849 | Small talk and console slips |
| CR-051 | low | B | new | useact2.c:587, 594 | `CON_gets(buf, 10)` into `char buf[10]` |
| CR-052 | low | A | new | objcmd.c:1094 | Get on an empty tile searches at `GetX(-1)`, `GetY(-1)` |
| CR-053 | low | A+B | new | useact2.c:1078 | `PrintTileArticle(inner)` given an object number |
| CR-054 | low | A | new | useact3.c:486-493 | Drill deletes a cave-in twice |
| CR-055 | low | A | new | belt.c:94, 139; barge.c:244, 290 | Belts and barges also move double tiles of neighbouring squares |
| CR-056 | low | A | new | status.c:685; objcmd.c:992, 1564 | `STAT_FindEquipSlot` returns 9: `Equipment[9]` is `WeightEquip` |
| CR-057 | low | A | new | useact3.c:617-621 | Watering a stack of seeds makes one plant |
| CR-058 | low | A | new | objcmd.c:1641; useact2.c:937 | Items lost when `AddMapObj` fails |
| CR-059 | low | A | new | sound.c:196 | `SongVolume[13..15]` is 0 |
| CR-060 | low | A | new | SRC/LIB/HEAP.C; SRC_M/LIB/HEAP.C | Heap allocator latent faults |
| CR-061 | low | A | new | LZCTYPE.C; LZC.C; music.c | Library latent faults |
| CR-062 | low | A | GAME_NOTES (code) | dream.c:346 | Waking saves `NPCMode[Party[1]]` |
| CR-063 | low | A | new | SRC_M/main.c:1142 | Esc in the flash scene leaks 10 KB |
| CR-064 | low | A | new | SRC_M/main.c:2079, 2087, 2093 | Esc in intro scene 2 frees `txt` twice |
| CR-065 | low | A | new | SRC_M/main.c:1470, 1480 | Extended keys answer the creation questions |
| CR-066 | low | A | new | SRC_M/main.c:603, 619 | Backspace in the menu plays the introduction |
| CR-067 | low | A+B | new | SRC_M/main.c:680 | Endgame does not check `fopen` |
| CR-068 | low | A | new | SRC_M/main.c:1556, 1795 | Character creation's file handling |
| CR-069 | low | A | new | SRC_M/main.c:553 | 64 KB of the picture buffer leaked at start-up |
| CR-070 | low | A | new | SRC_M/title.c:426 | Tandy: three title letters drawn but never loaded |
| CR-071 | low | A | new | SRC_M/LIB/surface.c:99, 124 | Surface error paths: `<< 8` test, `0x13` for mode 13 |
| CR-072 | low | A | source | SRC/music.c:950; SRC_M/music.c | A failed driver load still hooks int 8 (DOS) |
| CR-073 | low | B | new | port/martian/supertm.c:7915, 7999 | A driver fault leaves the busy word set |
| CR-074 | low | B | new | port/martian (LoadTM) | Adapter letter E/T not forced to VGA |
| CR-075 | low | A | FINDINGS | various | Bugs already listed in FINDINGS, confirmed still present |
| CR-076 | high | A | new | object.c:959; npctrack.c:501 | AddInvObj's `SubMov(owner)` for a container writes past MovePts; on a pointer it hangs DOS |
| CR-077 | medium | B | new | gameloop.c (TerrainDamage) | Two arguments of one call draw random numbers; the host's order differs (fixed in the port) |

Totals of the review itself, CR-001 to CR-075 (the two after them were found later, by recorded
sessions): 6 critical, 2 high, 21 medium, 46 low. By group: 49 in A, 11 in B and 15 in
both. 63 are new; the other 12 were already recorded, at least in part, in a source comment,
`FINDINGS.md`, `MECHANICS.md`, `GAME_NOTES.md` or `PORT_PLAN.md`.

## 5. Findings

Line numbers are those of the current tree. Each code quote is copied from the file.

### 5.1 Critical

#### CR-001: Every conversation writes the NPC's name into a string literal (B, new)
talk.c:174 (`TALK_initTalk`) and talkdr.c:1101-1105 (`TalkDriver`)
```c
VarStr['N' - 0x37] = "Winona Ryder is a really hot babe";/*[n]ame of NPC (a buffer)*/
...
while((opcode = TalkBuf[idx++]) != OP_DESC)
    VarStr['N' - 0x37][idx - 3] = opcode;
VarStr['N' - 0x37][idx - 3] = 0;
```
- **Defect.** The literal is used as the buffer for `$N`. DOS has no read-only data, so this works
  there (MECHANICS:584 notes the literal).
- **Host.** gcc places the literal in `.rodata`/`.rdata`. The first write faults: the port should
  crash at the start of every conversation. `mdport.h` defines `WRITABLE_STR` for exactly this case,
  but no file uses it, and `md_dg_wstrs` in `port/game/dgroup_port.c:2365` is empty.
- **Why nothing caught it.** No recorded session contains a conversation.
- **Confidence.** Confirmed from the code. Talk to any NPC in the port.
- **Port fix.** `WRITABLE_STR(/*DOS offset*/"Winona Ryder is a really hot babe")`, registered for
  the dumps like U6's. Check the other literals the game writes into while there (CR-075 lists none,
  but no systematic search was made).
- **Status (2026-12-02): fixed.** Before the fix, the port replaying a DOS recording of a
  conversation with Spector died with an access violation as the conversation began.
  - The fix: `talk.c` uses `WRITABLE_STR(/*247C*/...)`, and `md_dg_wstrs` has its entry.
  - `exhume.toml` masks `VarStr`'s other slots in the port comparison, as U6's does: `$G` and `$T`
    point at read-only literals, which the port's dumps write as FFFF.
  - The recording is now `rp.py`'s `talk` session, and the port matches DOS on it.

#### CR-002: Deleting a container on the map stops spilling after a filled bag (A, new)
object.c:1081-1095 (`DeleteObj`), with `FindInv`/`NextInv` (611-642), `MoveObj` (1311-1316) and
`OBJ_FindListPos` (400-429); the same loop in combat.c:2952-2958 (`COMBAT_CanalWormGulp`)
```c
for(content = FindInv(objNum); content >= 0; content = NextInv()) {
    LastSpilledObj = content;
    if(GetCoordUse(objNum) == LOCXYZ && IsContainerType(objTyp)) {
        MoveObj(content, GetX(objNum), GetY(objNum), GetZ(objNum));
```
- **Defect.** `FindInv` and `NextInv` leave `InvCursor = Link[content]` before returning
  `content`. When `content` is itself a container with contents, that is its first child. `MoveObj`
  moves the whole subtree to the head of the square (`OBJ_FindListPos(x, y, 1)` gives the object
  before the square's first one), so after the subtree comes a map object. `NextInv` skips the
  children (their owner is not `objNum`), meets that map object (LOCXYZ) and ends the loop.
- **Effect.** Every content after the first non-empty container is not spilled. `Link[prev] =
  Link[objNum]` (1095) then leaves them in the chain, CONTAINED, owned by a freed slot: they vanish
  from the map and from every container. When the slot is reused they belong to the new object.
  `__ObjSerialize`'s container search (around 1656-1660) can then misbehave on unload.
- **Trigger.** Any deletion of a container on the map whose contents include a filled bag followed
  by more items:
  - a monster's body (0x155) holding a filled bag, deleted by `OBJ_PurgeFarLocals` when the party
    walks away, or by `OBJ_ReviveFromBody` when it gives up (1236-1241);
  - a canal worm (0x17b) gulping a body: its own loop (combat.c:2952) has the same fault, and then
    `DeleteObj(KillBody)` spills the rest with this one. Items that should vanish stay.
- **Confidence.** Likely; the code path is confirmed. Confirm in the port: put an item and then a
  filled bag in a monster's body, walk 20 squares away, and walk the chain.
- **Fix sketch.** Call `FindInv(objNum)` again on each pass, as `OBJ_MakeDeadBody` does.

#### CR-003: Deleting a carried container spills only its first item (A, new)
object.c:1085-1086 (`DeleteObj`), with `InsertObj` (1404), `OBJ_InvSlotsUsed` (698-717) and
`OBJ_CountInv` (893-899)
```c
} else if(IsContainerType(objTyp)) {
    InsertObj(content, GetAssoc(objNum), GetCoordUse(objNum));
```
- **Defect.** `InsertObj` calls `OBJ_InvSlotsUsed(..., destNum)`, whose first line is
  `n = OBJ_CountInv(objNum);`, a full `FindInv`/`NextInv` walk of the destination that leaves
  `InvCursor` at -1. `OBJ_InvSlotsUsed` saves and restores the cursor only around its own
  `FindInvType`, not around `OBJ_CountInv`. Back in `DeleteObj`, `NextInv()` returns -1.
- **Effect.** A carried or contained container with two or more items keeps only the first: the
  others are orphaned as in CR-002. If `InsertObj` refuses (16 slots, too heavy), that item is
  orphaned too. `OBJ_InvSlotsUsed` is new in MD, so this is MD's own regression.
- **Trigger.** Whatever deletes a container that is not on the map: `TakeObj` of a container type
  from a script, dreamstg.c:322/340.
- **Confidence.** The code path is confirmed; how often players meet it depends on those callers.
- **Fix sketch.** As CR-002, or save `InvCursor`/`InvOwner` around `OBJ_CountInv`.

#### CR-004: Dreamstuff used in a full pack destroys what it held (A, new)
useact2.c:1027-1038 (`UseDreamstuff`)
```c
if((ObjStatus[obj] & 0x18) == 0)
    MoveObj(inner, GetX(obj), GetY(obj), GetZ(obj));
else
    InsertObj(inner, GetAssoc(obj), ObjStatus[obj] & 0x18);
DeleteObj(obj);
```
- **Defect.** `InsertObj`'s result is not checked. It refuses when 16 slots are used
  (object.c:1405), and the dreamstuff itself still counts. Type 0x14b is not a container, so
  `DeleteObj(obj)` deletes its contents instead of spilling them.
- **Effect.** "You imagine an M60 machine gun" is printed and the gun is gone. The hoard gives the
  M60 once (useact2.c:1012 clears its quality), and the M60 is needed against Raxachk (TalkFlags[0x46]
  & 8): a possible soft-lock of the dream.
- **Trigger.** The dreamer carries 15 unequipped items, takes dreamstuff (the 16th slot) and uses it
  in the pack. The port can differ: the 16-slot test also reads `InsertObj`'s uninitialised
  `objTyp` (CR-020).
- **Confidence.** Likely. Check whether the hoard is reset when the dream is entered again.
- **Fix sketch.** On refusal, drop `inner` at the owner's feet.

#### CR-005: Tile 0x6f before the dream's lookup writes `AnimFrameShift[-1]` (A+B, MECHANICS as a question)
dreamobj.c:133-138 (`DreamAnimFaster`), called from npctrack.c:679-680
```c
AnimFrameShift[DreamAnimEntry] = 4 - DreamAnimSteps;
AnimFrameMask[DreamAnimEntry] = 3 << AnimFrameShift[DreamAnimEntry];
```
- **Defect.** `DreamAnimEntry` is initialised to -1 (dream.c:138) and looked up only by
  `DreamStage25`/`DreamStage40` (dreamstg.c:203, 221). It is not in the saved block. npctrack.c calls
  `DreamAnimFaster` on every leader step onto tile 0x6f, with no dream test; canmove.c:85 and 213 let
  NPC 0 onto that tile.
- **Trigger.** A save made in the cliff stage, restored in a fresh GAME.EXE (the usual way to
  restore), then a step onto tile 0x6f; or any step onto 0x6f before stage 0x25 has run.
- **Effect in DOS.** `AnimFrameShift[-1]` is DS:B50B, the high byte of the segment of the far pointer
  `OrigShapeType` (DS:B508). Writing 3 there moves the pointer: `GAME_Save` then writes 0x200 bytes
  from the wrong memory into the save (console.c:800), and egg.c:163 and object.c:1017 write through
  it. `AnimFrameMask[-1]` is the last byte of `Screen` (DS:323F).
- **Effect in the port.** `bss.c:71-72` puts the 8-byte `OrigShapeType` just before `AnimFrameShift`:
  `[-1]` is the pointer's top byte, so the next use crashes.
- **Confidence.** Possible: the write is confirmed; whether tile 0x6f is reachable in that state was
  not checked (MECHANICS around line 5243 leaves it open). Restore such a save in a fresh run and
  watch DS:B508-B50B.
- **Fix sketch.** Look the entry up in `DreamAnimFaster` when it is negative.

#### CR-006: Paint sprayed at a map tile reads and clears `ObjStatus[-1]` (A+B, new)
useact2.c:724-732 (`UseSprayGun`)
```c
if(on < 0x100 && on >= 0 && t == 0x91) {
    ...
} else if(ObjStatus[on] & 2) {
    ObjStatus[on] &= ~2;
    CON_printf(BecomesVisibleMsg, GetObjectString(on));
```
- **Defect.** The action accepts any target, so a map tile gives `on == -1`, and the second test is
  not guarded.
- **DOS.** `ObjStatus[-1]` is DS:3265, the high byte of the segment of the far pointer `TalkFlagsHi`
  (DS:3262). If its bit 1 is set (a segment of 02xxh, 03xxh, ... 3Axxh ...), the game clears it: the
  pointer moves 8 KB down, and every later access to the flags of NPCs 8-15, and the flags saved and
  loaded (console.c:650, 796), use the wrong memory.
- **Port.** `ObjStatus[-1]` is `md_bss[59]`, the top byte of the 8-byte host `TalkFlagsHi`, always
  0: the port always says "It has no effect." and diverges from DOS whenever the DOS bit is set.
- **Confidence.** The path is confirmed and very easy to reach (spray paint at the ground). The DOS
  outcome depends on where `__MemAlloc` put `TalkFlagsHi`; read DS:3265 in DOSBox.
- **Fix sketch.** `else if(on >= 0 && (ObjStatus[on] & 2))`.

### 5.2 High

#### CR-007: Shop quantities wrap at 16 bits and run into the quality byte (A, new)
objcmd.c:362 (`ParseNumberInput`), talkdr.c:809 (LET into `#n`), talkdr.c:275 and 872-874
(TAKEOBJ/GIVEOBJ), object.c:1529-1530 (`GiveObj`)
```c
value = value * 10 + (str[i] - '0');          /* int16 value */
*pVarInt = parse_factor();                     /* VarInt is int16 */
#define QualQuan(quality, quantity) ((quality) << 8 | (quantity))
```
- **Defect.** The number typed wraps silently, the 32-bit products of the script are cut to 16 bits
  when stored, and the quantity is not masked to a byte before it is combined with the quality.
  `GiveObj` and `TakeObj` then split the word into quality (high byte) and quantity (low byte).
- **Example.** Calamity Jane's berries (NPC 27): `GETINT #0; #1 := 50*#0; #0 := 20*#0; if
  test_obj(1,131) < #1 ...; takeobj(1,131,0,#1); giveobj(1,73,0,#0)`. Typing 1311 gives `#1` =
  65550 mod 65536 = 14 and `#0` = 26220 = 0x666C: 14 oxium are taken, and 108 (0x6C) berries of
  quality 0x66 are given. A price of 256 or more without wrap makes `TakeObj` look for oxium of
  quality 1 and take nothing; a count giving a quantity byte of 0 (64 berries: 0x500) gives nothing.
- **Effect.** Every sale block of the same shape can be cheated or can swallow the money. The same in
  DOS and the port.
- **Confidence.** Likely. The script lines were read from the decoded `dialogue.json`; enter 1311 at
  that prompt to confirm.
- **Fix sketch.** Reject counts above 255 in the scripts' callers, or clamp in `ParseNumberInput`.

#### CR-008: Hazard 0x1cf kills a victim at 1 HP (A, MECHANICS in part)
gameloop.c:454-455 and 508 (`TerrainDamage`), with `OSI_rand` (runtime/wou/rand.c:43-55)
```c
if(HitPoints[0] < 2)
    break;
...
dmg = OSI_rand(1, HitPoints[npc] - 2);
```
- **Defect.** The guard tests actor 0 instead of the victim, and `OSI_rand` compares its bounds
  unsigned and swaps them. For a victim at 1 HP, `OSI_rand(1, -1)` draws from 1..0xFFFF, returned as
  `int16`: about half the draws are positive and kill (negative ones are ignored by `LoseHP`).
- **Effect.** A hazard meant never to kill (damage up to HP - 2) kills any actor other than 0 at 1 HP
  about half the time per `PassTime`, while NPC 0 has 2 HP or more.
- **Confidence.** Confirmed from the code; where 0x1cf objects lie was not checked. MECHANICS (around
  4346 and 4692) notes `HitPoints[0]` as an uncertain slip; the wrap and its lethality are new.
- **Fix sketch.** Test `HitPoints[npc] < 3`.

### 5.3 Medium

**CR-009 (A, new): Followers pay movement twice per leader step.** npctrack.c:560-666
(`MoveFollowers`)
```c
for(pass = 0; pass < 2; pass ++) {
    ...
            MovePts[follower] = savedMovePts;
            SubMov(Party[partyIdx], 5);
```
- **Effect.** The tail runs in both passes, so a follower pays 2 x 5 points per leader step.
  `RunNPCTurns` (1921-1924) stops the leader as soon as a follower has none left, so the party walks
  about half as many steps per game minute as MECHANICS' table says. Ultima VI's CR-056, still
  present (SE has the same code).
- **Confidence.** Confirmed in the code; count steps per `PassTime(1)` in a walk replay to measure it.

**CR-010 (A, new, likely): Agrobot and janitor never take a straight step.** npctrack.c:1248-1275
(`TryStraightMove`)
```c
if(GetType(objNum) == 0x178 || GetType(objNum) == 0x16f) {
    unused = 0;
    for(obj = FindLoc(new_x, new_y, MapZ); obj >= 0; obj = NextLoc()) {
        if(IsCrushableType(GetType(obj)))
            DeleteObj(obj);
    }
} else if(NPC_TryStep(objNum, new_x, new_y)) {
```
- **Effect.** For these two types the move sits in the `else`, so `TryStraightMove` always returns 0.
  They never move in wander, loiter or path modes (only diagonal steps in assault mode), and each try
  deletes every crushable object (bodies, plants, seeds, ...) on the square ahead, quest items lying
  there included.
- **Confidence.** Likely; the intent is the question. Watch an agrobot in a replay.

**CR-011 (A, new): Path slots leak across a level change.** npctrack.c:1503-1516
(`__NewPathIndex`), 1787-1789, 1934
- **Effect.** `RunNPCTurns` skips actors on another level (1934) before the branch that would free
  their slot, so an NPC left walking on the old level keeps its slot until its next schedule hour.
  With all 8 held, `PTH_SearchPaths` returns at once (`if(PTH_Index == 8) return;`) and no NPC on
  the new level reaches its schedule spot. Ultima VI's CR-040; rarer in MD.
- **Confidence.** Confirmed in the code; the effect needs 8 walkers.

**CR-012 (A, new): A spray that kills an airsquid continues in the explosion's list.**
combat.c:782-811 (`COMBAT_Spray`), 1183-1184 (`COMBAT_Kill`), 2991 (`COMBAT_Explode`)
```c
for(hits = MissileSpray(...); *hits >= 0; hits ++) { ... __DoHit(attacker, *hits, ...); }
...
if(MonsterFlags[objCls] & 0x800)
    COMBAT_Explode(KillX, KillY);
```
- **Effect.** `MissileSpray` and `Explosion` return the same static `MissileHitList`. When a spray
  victim dies and is an airsquid (the only class with 0x800), its explosion rewrites the list; the
  spray loop goes on in it. The rest of the spray's victims are spared, and objects the explosion hit
  (party members included) take spray damage again. Shotgun, Belgian combine, heat ray, freeze ray.
- **Confidence.** Confirmed from the code.

**CR-013 (A+B, new): M60 sets the player's frame from an uninitialised `dir`.** combat.c:1745,
1785-1810 (`COMBAT_AttackWithNextWeapon`)
```c
dir = MkDirection(PointerX, PointerY);            /* only when SelectionObj >= 0 */
...
ObjShapeType[0] = (PlayerIsFemale ? 0x18d : 0x18c) | (dir >> 1 << 10);
...
ObjShapeType[0] = (ObjShapeType[1] & 0x3ff) | (dir >> 1 << 3 << 10);
```
- **Effect.** Firing the M60 at an empty square (the normal case at the crystal tiles) leaves `dir`
  unset, and NPC 0's frame is built from stack junk. It stays in `ObjShapeType[0]`, so the port's
  game state diverges from DOS. Even when set, `MkDirection` returns -1 for the centre cell, which
  gives frame 63 while firing.
- **Confidence.** Confirmed. No `STACK_JUNK` covers it.

**CR-014 (A+B, new, possible): `spr_x`/`spr_y` read before set.** gfx.c:407 (`Missiles`), set only
at 539, read at 605-606, 612-613 and 626-627
```c
int16 spr_x[MAX_MISSILES],spr_y[MAX_MISSILES];
...
if(delta_x[dst] > i || (attr & 8))
    GR_SAVE_SPRITE_BG(dst, spr_x[dst], spr_y[dst]);
```
- **Effect.** With `attr & 8` (sprays) every destination is drawn on each step, including one whose
  projectile has never entered the view. The sprite is saved and drawn at stack junk in the work
  segment; the host's junk differs, so a replay diverges. Ultima VI's port fixed the same arrays with
  `STACK_JUNK_FILL(spr_x/spr_y, 0)`.
- **Confidence.** Possible. A spray fired from the edge of the view should show it.

**CR-015 (A, new for MD): Dismissing a companion in combat leaves `Active` stale.** talk.c:535-539
(`LeaveParty`)
```c
for(i = slot; i < PartySize; i ++) {
    Party[i] = Party[i + 1];
    strcpy(Names[i], Names[i + 1]);
}
PartySize --;
```
- **Effect.** If the member whose turn it is (`Active`) dismisses one with a lower slot, `Active ==
  PartySize` afterwards and `IN_VEHICLE` becomes true. Ultima VI's CR-017. LEAVEPARTY is in the
  scripts of Spector, Dibbs and Sherman.
- **Confidence.** Likely; whether talking is allowed in combat was not traced.

**CR-016 (A+B, new): The looping sound effect plays from a dead stack local.** sound.c:570-586
(`MUS_PlayLoopSfx`), music.c:394 (`PlaySound`)
```c
struct tSfxStep step;
...
LoopVoice = PlaySound(&step, 0, 0xff, 0x3f, 2, 0xc);
```
- **Effect.** `PlaySound` keeps the pointer (`v->step = steps`) and the timer's `SfxTick` keeps reading
  the step after the function has returned (and steps on to `v->step + 1` with flag 1). The machine
  sound (object.c:2384) loops from whatever later calls leave there. On the host the stack holds other
  bytes, so the voices and channel tables in the replay dumps diverge whenever a sound card is on.
- **Confidence.** Confirmed in the code. Fix: a `static` step.

**CR-017 (A, MECHANICS for the cause): Waking from the cliff dream rewinds the calendar.**
dream.c:302-304 (`DreamWakeUp`); `WakeDay`/`WakeMonth` are set only by `DreamSleep` (151-158)
```c
Date_D = WakeDay;
Date_M = WakeMonth;
```
- **Effect.** `DreamEnter` (dream.c:236-285) sets no wake date, so waking goes back to the last
  `DreamSleep`'s date, or to 0/0/0 if there was none (the initial save holds 0/0/0). Plant growth
  (gameloop.c:586-594) then jumps a stage or stops for good, and day-of-week schedules and the talk
  variables see the wrong date. MECHANICS states that the last date stays, not the consequences.
- **Confidence.** Confirmed in the code.

**CR-018 (A, new): `SearchArea` skips its last row.** object.c:762-766 and 780
```c
AreaWrapX = 1; xs = 0; xe = 0x3ff;
...
AreaEnd = OBJ_FindListPos((xe + 1) & 0x3ff, ye, 0);
```
- **Effect.** With `xe == 0x3ff` (a rectangle across the x seam, or ending at x 1023) the end key is
  (0, ye), the start of row ye, so that row is never returned. Near the seam: eggs of the area's last
  row do not hatch, the path finder misses obstacles on its last row, tents stay behind, and so on.
- **Confidence.** Confirmed from the code; whether the party reaches the surface seam was not checked.

**CR-019 (A, new for MD): Full object block or full table loses objects.** object.c:1758-1766 (save),
1865-1869 (load)
```c
if(numObj < 0x800) { BLK_OBJNUM(numObj) = obj; __ObjSerialize(obj, numObj++); }
FreeObjCount ++;
```
- **Effect.** On save, contents past entry 0x800 are freed without being written. On load, a full
  table drops the rest of the block (Ultima VI's CR-007), and the next unload saves it without them.
- **Confidence.** Confirmed; needs heavy hoarding.

**CR-020 (B, DOS side known): `InsertObj`'s uninitialised `objTyp`.** object.c:1396-1405
```c
if(numInven >= 0x10 && (coordUse == INVEN || coordUse == CONTAINED) && !QuanType(objTyp)/*sic: not set yet*/ && ...
```
- **Effect.** The DOS bug is known (source, FINDINGS). The port reads host junk, the replay build 0,
  DOS its own stack: whether a 17th item is refused can differ (it matters to CR-004).
- **Fix.** `STACK_JUNK_SET(objTyp, <the DOS value>)` once the DOS value is known.

**CR-021 (A+B, source and FINDINGS): `DirIncrX[info]` with the raw path byte.** npctrack.c:1451
```c
if(((GetX(objNum) + DirIncrX[info]) & 0x3ff) == x && GetY(objNum) + DirIncrY[info] == y & 0x3ff/*sic*/)
```
- **Effect.** `info` is up to 127. DOS reads `DirIncrY` and main.c's data after it; on the host
  `DirIncrX` is its own 8-byte object, so a path that ends blocked three times diverges. Ultima VI's
  CR-045.

**CR-022 (A+B, new): Pushing north-west reads `DirIncrX[8]`/`DirIncrY[8]`.** objcmd.c:1309-1310
```c
sideX2 = (x + DirIncrX[dir + 1]) & 0x3ff;
sideY2 = (y + DirIncrY[dir + 1]) & 0x3ff;
```
- **Effect.** For dir 7 the second side square should be north. DOS reads `DirIncrY[0]` (-1) and
  `DirIncrY[8]`, the low byte of `DirNames[0]` (0xE9, -23): it tests (x-1, y-23). The host reads
  whatever follows each table. A non-pushable object can be moved NW when the west side is blocked,
  and the port decides differently.
- **Confidence.** Index confirmed (main.c:198-199); the DOS byte was read from GAME.EXE.

**CR-023 (B, new): Debug keys keep a pointer in an `int16`.** gameloop.c:1559-1560, 1575-1576,
1615-1616
```c
num2 = (int16)TALK_GetCharName(num);
CON_printf("%s\n", num2);
```
- **Effect.** Harmless in DOS. On the host the pointer is cut to 16 bits and read back by `va_arg(ap,
  char *)` (se.h:60): a crash on debug keys 0xdf, 0xe8 and 0xf2 (TalkFlags[1] & 0x40).
- **Since.** The port's correction called `TALK_GetCharName` twice, and for an NPC without a
  conversation each call prints "Aargh!": one line more than DOS. Found by the session `debug` on
  2026-12-31; the port now calls it once.

**CR-024 (B, new): TM.DRV +2A is a stub in the port.** port/martian/tm.c:1010-1053; called at
SRC_M/main.c:2082-2083
```c
(*tmEntry2A)(&pictureArea, shotPath[i].x, shotPath[i].y - 5, 1, 1, 9);
```
- **Effect.** The port's `TM_2A` (`not_ported()`) draws nothing; tm.c's comment says "nothing calls
  them", which is true of SAVAGE.EXE but not MARTIAN.EXE. Intro scene 2 shows an empty map for about
  5 seconds where DOS draws the cannon shot's path, 13 dots. `port/tests/tm_diff.py` lists 0x2A as
  not ported.
- **Fix.** Port the filled ellipse (driver offset 441F).

**CR-025 (B, new): Character creation's drifting shape picks another frame on the host.**
SRC_M/main.c:1419 (`int movFrame`, 1377)
```c
movFrame = (movFrame + (unsigned)Random(0, 2) - 1) % 7;
```
- **Effect.** With `movFrame` 0 and a 0 drawn, the sum is unsigned -1: 0xFFFF % 7 = 1 in DOS,
  0xFFFFFFFF % 7 = 3 on the host. The frame drawn differs; the random sequence does not. The tests
  miss it because `--clock-tick` stops the animation. (In DOS too it wraps 0 to 1, not 0 to 6.)

**CR-026 (A+B, new): `ObjStatus[-1] &= ~0x20` when `AddMapObj` fails.** useact1.c:646-648
(`UseOpenPod`), power.c:68-69 (`MachineryOn`), console.c:724-725 (`GAME_Load`)
```c
objNum = AddMapObj(0x4d1, 0, 0, GetX(i), (GetY(i) + 1) & 0x3ff, MapZ);
ObjStatus[objNum] &= ~0x20;
```
- **Effect.** `AddMapObj` returns -1 with a full table, or where the square is not loaded. DOS then
  clears bit 5 of `TalkFlagsHi`'s segment byte (as in CR-006, moving the pointer 128 KB); the port
  changes the top byte of a host pointer, which is 0.
- **Confidence.** Code confirmed; the trigger is rare (a crack 0xd0 on the last row of a loaded
  chunk, or a full table).

**CR-027 (B, FINDINGS for the DOS side): Known uninitialised locals, none covered in the port.**
- `obj` in `CmdMove`'s map branch (objcmd.c:1458, `GetObjectString(obj)`): a register; on the host a
  value up to 32767 indexes `ObjShapeType` past the end of `md_bss`. Possible crash.
- `installed` in `UseRadium` (useact1.c:1097, 1128): if the host's junk is 1, the radium is never
  installed and TalkFlags[0x74] & 4 never set: a port-only soft-lock, possible.
- `n` in `UseOxygenatedAir` (useact2.c:1121, 1130): 0x10 or more wastes the air. Divergence.
- `found` in `CmdGet` (objcmd.c:1098): text only. The original `GAME.EXE`, watched in DOSBox-X on
  2026-12-28 (two searches), finds its stack word not 0: "Searching the body, you find , a knife and
  5 rifle rounds." The port and the replay DOS build started it from 0, without the comma; from 1 now.
- `x`, `y` in `PanelDreamMachine` when no 0x121 is in range (useact2.c around 432-481; MECHANICS).
- `key` in `FileErrorHandler` (main.c:315, 340) before the console is up: the junk decides retry or
  give up, so a file error during start-up (`OSI_open("mdpal")`) can hang silently instead (new).
- `cfgString[n..5]` after a short CONFIG.MD (main.c:544, 562-564): parsed from junk (new; the
  shipped file is 11 bytes).
- `inArea` returned by `CON_mouseOffAt` without a mouse (console.c:430-441): harmless, Ultima VI's
  CR-105.
- `obj` returned by `GiveObj` for a non-stackable type and quantity 0 (object.c:1544-1557), used by
  talkdr.c:874 for `#T` (reachable through CR-007).
- **Fix.** `STACK_JUNK_SET` with the DOS value for each, as Ultima VI's port does; the first three
  first.

**CR-028 (B, planned in PORT_PLAN): Conversation strings kept as `int16`.** talkdr.c:571 and 611,
665 and 678; `lstack` at 330
```c
lstack[sidx - 1] = (int16)VarStr[varIdx];
...
inputStr = (int16)VarStr[varIdx];
```
- **Effect.** On the host a string compare or STRSEARCH dereferences a cut pointer. `int32
  lstack[10]` has no slot for OP_DATA's `lstack[sidx - 2]` with one operand (Ultima VI's CR-009).
  `mdport.h` has `NEARLONG`/`PTR2INT16` for this, and docs/PORT_PLAN.md:81 asks for them, but
  talkdr.c does not use them. The shipped scripts use no `$` variable in an if or let, no strsearch
  and no data(), so they do not reach it.

**CR-029 (A, new): MARTIAN with a little EMS free stops with "Insufficient memory."**
SRC_M/main.c:385-405 (`LoadMusic`), 243-256 (`LoadLzcFlags`), SRC_M/LIB/MEMORY.C (`MEM_alloc`)
```c
if(EMS_totalFree() <= 0)
    return 0;
titleSong = LoadLzc4("strx_mus.lzc", 0);
...
if(titleSong == 0 || mddSong11 == 0)
    return 0;
```
- **Effect.** `LoadLzc4` allocates with flags 4 (EMS) and no flag 8, so `MEM_alloc` never falls back
  to conventional memory, and `LoadLzcFlags` calls `Fatal(2, "Insufficient memory.")` on the first
  song that does not fit (about 49 KB in all). With music on and 1-49 KB of EMS free, MARTIAN quits
  before the title instead of running without music. The final test is dead.
- **Confidence.** Confirmed on the code path. A DOSBox with a small EMS limit would show it.

### 5.4 Low

**CR-030 (A, new, likely).** combat.c:444-453 and 2925-2934. `(IsIncapacitated(Party[partyIdx]) ||
IsDraggedUnder(Party[partyIdx])) && partyIdx < PartySize` reads before it tests. When every member
is asleep, paralysed or dragged under (`__DoHit` calls `COMBAT_beginAttacked` before `LoseHP` wakes
the defender), `NPCMode[Party[PartySize]]`, a stale entry, is saved and set to 2. BSS, same in the
port. Ultima VI's CR-073.

**CR-031 (A, new).** combat.c:1038-1049. In the giant maw's kill loop over its tentacles `i`,
`HitPoints[objNum] = 0; SetDead(objNum);` names the maw. The tentacles go to level 6 with shape 0 but
are never marked dead. No visible effect found.

**CR-032 (A, new, latent).** combat.c:2706-2707, `COMBAT_WormBackUp`:
`bits = (tailFrame - 1) * 3 - (1 << (frame >> 1)); for(dir = 0; bits >>= 1; dir += 2);`. If the
head faces a side not in the tail corner's pair, `bits` is negative and the arithmetic shift never
reaches 0: a hang. It needs the head's frame changed without a move (a failed `AddMapObj` at 2848, or
a wake-up restoring `OrigShapeType`).

**CR-033 (A, new, possible).** combat.c:2447-2449 and 2501-2503. The rampage and cape-chase loops
call `LoseHP` inside `FindLoc`/`NextLoc`; `COMBAT_Bleed`'s own `FindLoc` on the same square ends the
outer loop, and a kill (`OBJ_MakeDeadBody`, `Explosion`) restarts it. Which objects on the square are
hit depends on bleeding and kill order.

**CR-034 (A, FINDINGS for the `=+`).** npctrack.c:905-935. After `area_y = +PTH_DirY[dir] & 0x3ff`
the row can only be 0x3ff, 0 or 1. Row 0x3ff reads `ScratchBuf->PTH_map[1023][x]`, about 10 KB past
the 0x7900-byte block; at (x, 1023) with an unvisited (x, 0) the loop stays on the same cell. Same
bytes in the port's arena if the arena matches. Possible hang; instrument `PTH_BuildPath` in a town
replay to settle. **Settled on 2026-12-31: it hangs, in DOS and in the port.** With the party at
122,23 on level 4 and NPC 75h in mode 81h (`npc 0x75 schedindex 0; npc 0x75 mode 0x81`),
`PTH_FindPath` finds a path and `PTH_BuildPath` never ends (seen in the port with a debugger); DOS
stops answering in the same setup, and runs normally without those two settings. Ordinary play seldom
gets there: `PTH_FindPath`'s own slip (`y = WrapDelta(x - area_y)`) puts nearly every goal outside the
area, so the search is not started or finds nothing. So no session can reach `PTH_BuildPath`'s end,
`PTH_ReversePath` or `__DoOnPath`.

**CR-035 (A, new).** rest.c:384-397. `NextSleep = 6` is set before the 3-steps-per-hour loop, and
gameloop.c:897-898 counts it down hourly, so a rest of 6 hours or more wakes with the cooldown over:
back-to-back rests all heal.

**CR-036 (A, MECHANICS states the rule).** npctrack.c:1921-1924. `MovePts[Party[0]] = 0` throttles
member 0, not the leader: while the Avatar is out (`Active != 0`), the acting leader is never held
back.

**CR-037 (A, new).** npctrack.c:765-783 and 811-819. A slide after a blocked diagonal keeps the
diagonal `tmp_dir`: the step costs a diagonal, faces diagonally, and checks the diagonal square for a
chair. Ultima VI's CR-113.

**CR-038 (A, new).** npctrack.c:639. `else if(wasNextTo && (pass < 2 || !onBelt))`: `pass` is 0 or
1, so `onBelt` never matters.

**CR-039 (A, new).** rest.c:341-349 and 434. `tent[4] = AddMapObj(...)` unchecked, then
`ObjShapeType[tent[4]] = ...`: with a full table, `ObjShapeType[-1]` (BSS, same neighbour in the
port). Removal (445-450) takes the first five 0x86 within 6 tiles, not necessarily its own.

**CR-040 (A, new, likely).** gameloop.c:1242-1247. Returning to party mode tests only x and y
distance: a member on another level directly above or below passes and is then left behind.

**CR-041 (A+B, new).** Small schedule and path slips:
- npctrack.c:1544 reads `Schedule[SchedIndex[o] + SchedPointer[o]]` for temporary monsters too (the
  value is unused there; same arena bytes). Ultima VI's CR-123.
- npctrack.c:1600 (AI_SEEKOBJ, set only by data) reads `FurnitureTypes[Leader[o]]`, past an
  initialised table: different bytes on the host, though only the sign is used.
- npctrack.c:1801 `while(PathObject[PTH_Index] && PTH_Index < 8)` reads `PathObject[8]`
  (`PathCounter[0]`), to no effect. The port tests the limit first.
- `PTH_FindPath` reads `PTH_resist` for the squares past the area's edge: with y = 0 the row is 3FFh,
  about 13 KB past the end of `ScratchBuf`. `PTH_Visit` refuses the square, so it has no effect. The
  port reads nothing there (`PTH_RESIST`). Found in Savage Empire.
- npctrack.c:2028 `for(npc = 2; npc < 0xbf; npc ++)`: NPC 0xbf never gets an hourly schedule, while
  `PTH_SearchPaths` covers it. Possible.
- npctrack.c:1311-1313 sets `PassThroughParty` twice and can leave `AvoidHazards` at 1.

**CR-042 (A, new for MD, possible).** object.c:1503 `quanType = QuanType(ObjShapeType[objNum]);`
passes the frame bits: a stackable object with a frame counts as 1, and `TakeObj` then deletes the
whole stack for one unit. `AddInvObj` (961-962) looks for a stack with the frame bits, and tests
`GetQuan(obj) + amount < 0x90` on the whole word, so stacks with a frame or a quality never merge.
Ultima VI's CR-145. Depends on stackables with frames (egg piles take the embryo's frame, egg.c:233).

**CR-043 (A+B, new for MD).** visible.c:206 and 229 index `DistanceTable` (8x8) by `MapDistance`
without a clamp: up to [22][22] from the peer map (gfx.c:1124), and [8][x] from level-3 lights. No
visible effect in DOS; on the host the table is a separate object, so the hidden light values in the
dumps differ. Ultima VI's CR-141.

**CR-044 (B, new, possible).** egg.c:307-311. `dir = MkDirection(...)` can be -1 (egg on the party's
square) and `DirNames[dir]` then reads 8 bytes before an initialised table of pointers on the host. The
offset is also not wrapped, so near the seam the direction is reversed.

**CR-045 (A, MECHANICS for the return).** egg.c:214-215 returns before the egg is marked hatched
(319), so embryos made before the 0x144 one are made again on every area rebuild. Possible; needs
such an egg.

**CR-046 (A+B, new for MD).** Lineage leftovers, all latent:
- `GiveObj`'s uninitialised `obj` (object.c:1544-1557; CR-027). Ultima VI's CR-139.
- Reads at index -1: `FindInv` (615-616), `FindInvOfType`, `FindInvType`, `DeleteObj` with `prev ==
  -1` (1106), `GiveObj` before its `owner < 0` test (1523). All in `md_bss`, same in the port.
  Ultima VI's CR-140.
- `InsertObj` (1452-1454) writes `Link[prev]` without testing `prev < 0`. Ultima VI's CR-136.
- `FreeMonsterCount = 0x3f;` (2401) for 64 slots: slot 0xff is never handed out. Ultima VI's CR-143.

**CR-047 (A, new).** Small object and map slips:
- object.c:979 `if(owner != StatusMember)` compares an object with a party index (940 uses
  `Party[StatusMember]`): an extra or missing weight recompute.
- object.c:1153 `ObjShapeType[owner] == 0x174` includes the frame bits.
- object.c:2281 `if(objX < nearest || objY < nearest)`: not the nearest machine.
- object.c:2498-2500 cactus neighbours `x + DirIncrX[dir]` not masked: no join across the seam.
- map.c:255-257 `(mapId + 1) & 0x3f` steps into the next row when the window's left column is 7:
  extra chunk reloads near x 0x380/0, tiles still right.

**CR-048 (A+B, new, latent).** Conversation opcodes the shipped scripts do not use:
- talkdr.c:401 OP_CANCARRY calls `STAT_ComputeEquipment` without clearing `Equipment[]` first.
- talkdr.c:788 `CON_printf(VarStr[varIdx]);`: typed text as a format string. Ultima VI's CR-054.
- console.c:2149 `CON_PutsRaw(VarStr[varIdx]);` for an unset `$x` is NULL. Ultima VI's CR-053.
- talkdr.c:389-391 OP_WEIGHT's `iparam0 * iparam2 * 10` wraps in DOS, not on the host. CR-124's twin.

**CR-049 (A+B, new, possible).**
- status.c:236-238 `ComModeNames[NPCComMode[objNum] - 2]` without a range check (7 entries; combat
  writes modes up to 0x1b, not shown to reach a member). Ultima VI's CR-107.
- status.c:324 `(TypeWeight[objTyp] * qty) / 10` wraps before the division in DOS only; needs a
  product above 32767, probably unreachable.
- gfx.c:452 `MissileAngles[pY_dst[dst] - tile_y[0] + 7][...]` without a wrap or clamp: across the
  seam or beyond 7 tiles it reads outside an initialised table.

**CR-050 (A+B, MECHANICS in part).** Small talk and console slips:
- talk.c:212-213 tests `ObjStatus[-1]` when the psychic talks to an empty square (MECHANICS:961); the
  port's byte is the top of a host pointer (0), DOS's a segment byte: the message can differ.
- talk.c:458-461 `TALK_GetCharName` searches all 8 `Party[]` slots, stale ones included. CR-127.
- talk.c:475-483 `IsNpcOnScreen` ignores the level. CR-128.
- console.c:1849 `buf[len] = 0` after 50 characters writes `TalkAnswered` past the 50-byte
  `TalkInput`; `$Z` would print a stray glyph.
- console.c:1237-1240 rotates the pointer by `ViewRotation` before target selection: odd rotations
  scale it by about 1.4 and select tiles that are not shown (BSS reads at rows -4 to 14).

**CR-051 (B, new).** useact2.c:587 and 594, `PanelRubyLenses`: `char buf[10]; ... CON_gets(buf,
10);`. `CON_gets` takes 10 characters and then writes `buf[10] = 0` (console.c:1849): a one-byte
stack overrun, undefined on the host. Ultima VI's CR-039.

**CR-052 (A, new, likely latent).** objcmd.c:1094-1095. Get on an empty square calls
`FindNonIgnoredObjAt(-1)`, so `FindLoc` runs at `GetX(-1)`, `GetY(-1)`, the last bytes of
`MapScanlines`: (0, 0) in VGA. An object there would be picked up from across the map (the reach test
uses `SelectionX/Y`). Ultima VI's CR-036.

**CR-053 (A+B, new).** useact2.c:1078 `PrintTileArticle(inner);` passes an object number where line
1032 passes `TILE_FRAME`: the wrong article, and for `inner >= 0x800` a read past the 0x800-byte
`TileFlag2` block.

**CR-054 (A, new).** useact3.c:486-493, `UseDrill`: `if((q = GetQual(o)) == 1) DeleteObj(o); ... if(nt
== -1) DeleteObj(o);`. A cave-in of quality 1 with `nt == -1` is deleted twice: the second time on a
free slot (it walks the chain and reads `Link[-1]`; it can take a stale freed object as content).

**CR-055 (A, new, possible).** belt.c:94-108 and 139-153; barge.c:244-247 and 290-299. `FindLoc`
also returns objects whose double tile covers the square from the east, south or south-east; these
loops do not check `LocPartOffset` (`BargeCanMove` does, barge.c:259), so such objects can be moved
twice or dragged along.

**CR-056 (A, new, harmless in `STAT_Unready`).** status.c:685-694 returns 9 when the object is in none
of slots 0-7, and objcmd.c:992, 1564 and status.c:831 write `Equipment[9] = 0`, which is `WeightEquip`
(bss.c:168-169, same in the port). MD's form of Ultima VI's CR-060. In `STAT_Unready` it is what
taking an object off does: `InsertObj` has refreshed `Equipment[]` without the object by then, so
the slot is 9; `STAT_RefreshInventory` then computes the weight again. The session `equip` runs it,
identical to DOS. The table is declared with 10 words, so that UBSan takes the write for what it is.

**CR-057 (A, new).** useact3.c:617-621. Watering wormsbane seeds sets `ObjShapeType[on] = 0x9d`
on the whole object: a stack of seeds becomes one plant.

**CR-058 (A, new).** objcmd.c:1641-1646 (`CmdMove` "out of") removes the source before `AddInvObj`
and ignores `AddMapObj`'s result; useact2.c:937-940 (`UsePlantSeed`) takes the seed before
`AddMapObj` ("Aargh!"). Items lost with a full table.

**CR-059 (A, new, possible).** sound.c:196-199 `SongVolume[16]` ends with `0, 0, 0`: songs 13-15
(real MIDI in MUSIC.LZC: the underground combat and attack songs, the underground jingle, cut scene
11) set volume 0, silent on a Roland, and the area song after the jingle keeps it. May mean "no
music"; listen on an MT-32 to settle.

**CR-060 (A, new, latent).** The heap (SRC/LIB/HEAP.C, and SRC_M/LIB/HEAP.C, which the port does
not compile):
- When the table has filled the spare area, `HEAP_alloc`/`HEAP_allocTop` take 8 bytes from the
  topmost entry, which can be the block being split, after its length was read. Needs 128 blocks.
- `HEAP_freeEntry` clears only bit 31 (`e->info &= 0x7FFFFFFFL`): free blocks keep the fixed and
  alignment bits, and an exact-fit reuse ORs them in.
- SRC_M/LIB/HEAP.C:116-122: when the 624 KB move is refused, `farfree` resets `heapReady` but leaves
  `heapMovedBytes` set, and `HEAP_shutdown` (134-136) moves memory that was never moved.

**CR-061 (A, new, latent).** LZCTYPE.C calls `lzcLoader40`/`lzcLoader80`, which nothing sets (the
shipped libraries use no such entry type); LZC.C returns without freeing its work buffers on a seek
failure (only when no work area is given); music.c's channel tables (`chanUser[13]`, `chanProgram[11]`,
`drumChan[77]`) can be indexed past their end by MIDI channels 11-16 or high drum notes, which the
shipped songs never use.

**CR-062 (A, GAME_NOTES M23 states the code).** dream.c:346-348 `SavedNPCMode = NPCMode[Party[1]];
NPCMode[1] = 2;` saves the second member's mode (or `NPCMode[0]`, just cleared, when alone).

**CR-063 (A, new).** SRC_M/main.c:1142-1147. Esc during the flash scene frees s0-s4 but not s6
(`fair.lzc` item 4, 10 KB), which the normal path frees (1156). The introduction can be replayed from
the menu, so repeated Escs shrink the heap.

**CR-064 (A+B, new, latent).** SRC_M/main.c:2079, 2087, 2093 (and later) `MEM_free(txt)` after
`txt` was freed at 2070. Benign while nothing has reused that block.

**CR-065 (A, new).** SRC_M/main.c:1470-1471 and 1480-1481 `if((key = tolower(getch())) == 0) key =
(key << 8) + getch();` keeps the bare scan code, so Ctrl-F4, F5, F6 (0x61-0x63) answer a, b, c.

**CR-066 (A, new, may be intended).** SRC_M/main.c:603 and 619. The two-minute idle timeout uses key
code 8, which is also Backspace: Backspace in the menu plays the introduction.

**CR-067 (A+B, new).** SRC_M/main.c:680-682 `fp = fopen("savegame\\objlist", "rb"); if(fread(objList,
0x1cf1, 1, fp) < 1) return 1;`: no NULL test (a crash in the port when the file is missing, with
`martian.exe !`), and `fp` is not closed on the early return.

**CR-068 (A, new).** SRC_M/main.c:1552-1559 return without closing `fd`; 1795-1798 do not check the
`open(..., O_RDWR)`, so a failure loses the new character silently.

**CR-069 (A, new).** SRC_M/main.c:553-554 `BufferSurface(&pictureArea, 0); pictureArea = backBuf;`
loses the 64,000-byte buffer and line table just allocated, for the whole run.

**CR-070 (A, new, likely).** SRC_M/title.c:426-431 skips loading `titleShapes[7..9]` in mode 3
(Tandy), but the scenes still draw them and `PlayTitle` frees them: three letters missing on Tandy.
Possibly deliberate.

**CR-071 (A, new).** SRC_M/LIB/surface.c:99-100 `i = PAL_alloc(...) << 8; if((int32)i == 0xffffL)`
can never be true (-1 becomes 0xFF00). 124-125 `if(vidMode != 0x13) MEM_free(s->pixels)` uses 0x13
(VGA, 19) where the switch above uses `case 13` (EGA, 0Dh): on this error path EGA "frees" an A000
address and VGA leaks.

**CR-072 (A, source).** SRC/music.c:943-953 and SRC_M/music.c's `InitSound` ignore a failed
`LoadSoundDriver`: DOS hooks int 8 to a routine at 0:0 and reads `drvInfo` through NULL. The port's
SRC/music.c returns early (its comment says so); SRC_M/music.c is not compiled into the port.

**CR-073 (B, new).** port/martian/supertm.c:7915-7918 (`STM_02`) and 7999-8002 (`STM_04`): after a
`longjmp(fault)` the entry returns without clearing the busy word (`cs16w(0x0000, 0)` is only at
`out:`), so every later call returns at once and scaled drawing stops for the rest of the run.

**CR-074 (B, new).** The port hands TM.DRV entries 1 and 3 to its VGA-only C drivers whatever the
adapter letter; CONFIG.MD or the command line with E or T gives EGA or Tandy surfaces to them. The
shipped CONFIG.MD says V.

**CR-075 (A, FINDINGS).** Bugs already listed in FINDINGS' "Bugs of the original", confirmed still
present: combat.c:1271 `damage << 1;`, AI_Like/AI_Unfriendly's precedence, COMBAT_RangeToObj's `x /
(x - x)`, COMBAT_FireM60's y; npctrack.c:724 `GetQual(o) != ViewRotation & 7`, 922 `=+`, 1100
`WrapDelta(x - area_y)`, 1451 `== y & 0x3ff`, 1681 `GetFrame(lever | 4)`, ApproachNearestMember;
object.c:1325 terrain effects with relative coordinates, 1405 `QuanType(objTyp)`, 1600 `TakeObj`'s
skip; objcmd.c's ShowPortrait, CmdMove and IsUnlitLightType items; dreamobj.c's pass-out loop;
useact1.c `TalkFlags[2] &= 4` and `installed`; useact2.c's oxygen `n` and action 55; useact3.c's
bucket, lens and telescope; rest.c's double `done = 0`; objtype.c's `MonsterDamage[class]`; egg.c's
quality >= 100. MECHANICS describes many more small oddities that this review confirmed and did not
repeat (combat.c's AI_Range step-away and double TryMoveTo, `loc == 0x16a`, the unreachable thrown
weapon code; objcmd.c's give and Get quality losses; UseOil, UseBed and others).

**CR-076 (A, found by the `dream-20` session).** object.c:959, npctrack.c:501. AddInvObj charges
every owner movement points, `SubMov(owner, 3)`, a container too; SubMov then writes
`MovePts[objNum]` (256 bytes at DS:44C4) for an object above FFh, which in DOS lands on the next
variables. Stage 20 of the dream gives the dreamer a dreamstuff (0x14b, object 1523 in the session)
and puts 0x38 in it: DS:44C4 + 1523 is AreaTiles[24][35], a map tile of the window, 3 lower until
the area is built again. Other containers filled by AddInvObj (an egg's, a script's GIVEOBJ to a
container) do the same at other offsets. Harmless in what was seen (a tile drawn wrong for a while);
any object up to BFFh reaches DS:50C3. The port reproduces DOS's byte (`md_dos_byte_at`,
port/game/rpport.c), since its variables lie apart differently; a fix would charge NPCs only.
Ordinary play does it too: a stack dropped into a bag (`CmdDrop`, session `drop`). What a container's
number reaches, from the memory map: 100h-10Bh the pointers `SchedIndex`, `PathData`, `NPCFlag`;
10Ch-20Bh `DEXTE`; 20Ch-20Fh the pointer `NPCMode`; 210h-84Fh `AreaTiles`; 850h-9DFh
`ScreenScanlines`; 9E0h-9F1h `Party`; 9F2h-9F9h the pointers `Level`, `Schedule`; 9FAh-BFBh
`SchedPointer`; BFCh-BFFh the pointer `ScratchBuf`. For the pointers the port drops the write, so
there it differs from DOS, whose pointer is then off.

**It can hang the game** (seen in DOS on 2026-12-31, recording the whole quest). At the end of Earp's
dream ("All your friends have been killed!") the dollars of a dead friend go into a body, and in that
run the body was object 525 (20Dh): `SubMov(525, 3)` took 3 from DS:46D1, the high byte of the far
pointer `NPCMode`'s offset, which went from 0000h to FD00h. Every A.I. mode was then read from the
wrong place, and `RunNPCTurns` never ended: the game stops there, with the picture on the screen and
no answer to any key. The port, which drops that write, goes on. Whether it happens depends only on
the number the free list gives the body, so on everything made and deleted before; four numbers (20Ch
to 20Fh) reach `NPCMode`, twelve (100h to 10Bh) `SchedIndex`, `PathData` and `NPCFlag`, eight (9F2h to
9F9h) `Level` and `Schedule`, four `ScratchBuf`. The session `quest` holds two knives more, in a
corner of level 2, so that no container gets one of them, and there DOS and the port agree from the
start to the hand-over; the hang itself has no session, since DOS never finishes it. Savage Empire's
AddInvObj has the same line and should be looked at.

**CR-077 (B, found by the `quest` session, fixed in the port).** gameloop.c, `TerrainDamage`. The
traps' bombs and shots start at a random place: `Missiles(MapX + OSI_rand(0, 2) + OSI_rand(0, 2) - 2,
MapY + OSI_rand(0, 4) - 5, ...)`, two arguments of one call that both draw. Turbo C (`-p`) works the
arguments out from the left, so the x draws first; C leaves the order open, and gcc starts from the
right. The port drew y first: the same number of draws, but another starting place, so another flight,
a different number of display ticks and other palette cycling (checkpoint 6308 of `quest`, a heat ray
in a tower). The port now takes the x before the call (`TRAP_BOMB`, `TRAP_SHOT`); under Turbo C the
code is unchanged. No other call in GAME's C has draws in two of its arguments. Where two draws are
added in one expression (`OSI_rand(1, 10) + OSI_rand(1, 10)`) the order does not matter.

### 5.5 Cross-file declarations

The LTO build's list of mismatched declarations in GAME's C, checked one by one. On x86-64 (System V
and Win64) a callee returning `int` and a caller expecting `int16` agree, `int16` arguments are
widened by the caller, and every call here has 4 arguments or fewer (all in registers on Win64). None
of them is a hazard today:

| Name | Where | Mismatch | On the host |
|---|---|---|---|
| DOS_create, DOS_write | barge.c:22-23 against runtime/wou/dosfile.c:134, 150 | `int16`/`int32` against `int`, `int16` handle against `int` | harmless: same sizes or widened, 4 arguments |
| OSI_rand | belt.c:32 and 12 other files against rand.c:43 | `int16(int16, int16)` against `int(int, int)` | harmless: the result fits 16 bits |
| OSI_randomize, OSI_close, MEM_init, MEM_shutdown | main.c:98-139, console.c:137, ... | implicit `int` against `void`/`int16_t` | harmless: the results are not used |
| MEM_alloc, MEM_largestFree, LIB_entrySize, LZC_loadType | main.c, gfx.c, sound.c, cutscene.c against SRC/LIB | `int16` against `int` parameters; `pascal`/`cdecl` are empty on the host (compat.h:34-35) | harmless |
| HookVector | music.c:74 against runtime/wou/pit.c:69 | returns `int` against a function pointer | harmless: the result is never used; `pOld` is `&prevTimer` (a host pointer) or `drvInfo->unk02` (`char[8]`), both 8 bytes |
| MOUSE_SHOW, MOUSE_HIDE | objcmd.c:39-40 and others against runtime/wou/mouse.c | `int16` against `int` | harmless |
| OrigShapeType | dreamstg.c:77, gameloop.c:242 (`uint16 far *`) against `int16 far *` elsewhere | pointee signedness | harmless: only copied |
| PathData, Schedule, ScratchBuf, GrInfo | npctrack.c, main.c, console.c, ... | pointer to different struct or `char` | harmless: all 8-byte pointers |
| Talents | talk.c:100 and others | different bit-field layouts of one `uint16` | harmless: all 2 bytes |
| Screen | console.c:214, cutscene.c:84 (`char`) against `struct tSurface` | only `&Screen` is used there | harmless |
| BaseTile | main.c:172 (`char far *`) against `int16 far *` | main.c only allocates it (678) | harmless |

`port/game/dgroup_port.c` also declares many of these as `extern void f();`, only to take their
addresses: harmless. In MARTIAN's C the extern prototypes of main.c, title.c and sprites.c match their
definitions (in SRC/LIB, SRC/music.c and the port), and `compat.h` packs the structs the port's C
drivers share with them.

### 5.6 Ultima VI's findings in Martian Dreams

For the record, the Ultima VI lineage items that are gone or fixed in MD: `AddObj`'s missing return
(CR-020, fixed at object.c:858); the lens guards (CR-006, no such code); the cache ordering at the
seam (CR-010, the `AreaFirstCol`/`AreaLastCol` scan); the cache after a region load (CR-019, the
window always moves `AreaX/AreaY` with it); the inventory scroll loop (CR-002, `InvenScroll` is
never raised); the weight sentinel 255 (CR-014, gone); the Seance look (CR-018, no Seance); the meals,
guard and night encounters of rest (CR-024 to CR-026, CR-087, gone); thieves, vehicles and red gates
(gone); the drawbridge loop (CR-097, all loops bounded); dropping from the first matching stack
(CR-022, `CmdDrop` works on the selected object).

## 6. Recommendations

### 6.1 Port hazards to cover first

**Status (2026-12-07): all covered**, each as DOS behaves where the host can give it, and both gates
unchanged:
- CR-001 `WRITABLE_STR` (3f23088).
- CR-005, CR-006, CR-026, CR-050's `ObjStatus[-1]`: `port/game/dosbytes.c` reads and writes DOS's
  segment byte and moves the pointer as DOS does (413c11c).
- CR-013, CR-014, CR-020, CR-027: `STACK_JUNK` (413c11c).
- CR-016 a static step; CR-021, CR-022, CR-041, CR-043, CR-049's `MissileAngles`: `DOS_ELEM` and
  `DOS_WORD` read DOS's next bytes (rpport.c's `md_dos_byte`); CR-023, CR-028 as Ultima VI's port;
  CR-025 a 16-bit sum (95597b1).
- CR-024 TM.DRV +2A ported, checked by `tm_diff.py`; CR-073 the busy word cleared after a fault;
  CR-044 an empty name; CR-049's `ComModeNames` past its end through `DOS_NEARSTR`.

1. **CR-001 (the `$N` literal).** Every conversation. `WRITABLE_STR` it, and record a session with a
   conversation, a purchase and a combat, which would also have caught it.
2. **CR-005 and CR-006 (writes at index -1 next to host pointers).** On the host they smash the top
   byte of an 8-byte pointer: a crash, where DOS corrupts quietly. Guard them under `#ifndef
   __TURBOC__` while still reproducing the DOS write into a shadow of the DOS bytes, or fix them
   (CR-005 is a plain bug). CR-026 and CR-050's `ObjStatus[-1]` are the same kind.
3. **CR-027, CR-013, CR-014, CR-020 (uninitialised locals).** Only one `STACK_JUNK_SET` exists. The
   radium (`installed`) can soft-lock the port alone; `CmdMove`'s `obj` can read past `md_bss`.
4. **CR-016 (the looping sound's dead local).** Make the step static on the host, or give it the DOS
   bytes, before sessions with sound are compared.
5. **CR-021, CR-022, CR-043, CR-049, CR-041 (reads past initialised tables).** Lay `DirIncrX`,
   `DirIncrY`, `DirNames`, `DistanceTable` and `MissileAngles` out contiguously in DOS order, as
   Ultima VI's review recommended.
6. **CR-023, CR-028 (pointers in `int16`).** Use `PTR2INT16`/`NEARLONG` in talkdr.c and the debug
   keys, and give `lstack` its slot below index 0.
7. **CR-024, CR-025, CR-073 (MARTIAN).** Port TM.DRV +2A; a `(uint16)` host branch for `movFrame`;
   clear the busy word on a fault.

### 6.2 Original bugs worth an optional fix flag

- object loss: CR-002, CR-003 (the `DeleteObj` spill loops), CR-004 (dreamstuff), CR-019;
- economy: CR-007 (shop wrap);
- deaths and movement: CR-008 (hazard 0x1cf), CR-009 (followers pay twice), CR-010 (crushers),
  CR-011 (path slots), CR-012 (spray and airsquid);
- the dream: CR-005, CR-017 (wake date);
- MARTIAN: CR-029 (small EMS).

Some findings may be design rather than bugs: CR-010 (crushers that do not move), CR-035 (rest
cooldown), CR-059 (silent songs), CR-066 (Backspace), CR-070 (Tandy letters).

### 6.3 Areas that deserve a second pass

- **The global inventory and location cursors** (`InvCursor`, `LocCursor`, `AreaCursor`). CR-002,
  CR-003, CR-033 and FINDINGS' `TakeObj` skip all come from a callee reusing a cursor its caller is
  walking. A debug-build checker that walks the chain after every command would find more.
- **The map data**: whether tile 0x6f, hazard 0x1cf and the surface seam are reachable (CR-005,
  CR-008, CR-018).
- **Writable literals and other string writes**: CR-001 was found by reading; a host build with
  literals in a read-only section and a conversation session would show any other.
- **`port/martian/supertm.c`**, which was only skimmed, and the assembly of both programs.
- **In-game confirmation** of the "likely" and "possible" critical and high findings: CR-002,
  CR-004, CR-005, CR-006, CR-007.
