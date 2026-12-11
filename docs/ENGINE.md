# Engine breakdown: Martian Dreams (MS-DOS, Origin Systems 1991, GOG release)

How the two programs of *Worlds of Ultima: Martian Dreams* work as software: the build, the
boot through MARTIAN.EXE into GAME.EXE, the turn loop and its timing, memory, the map and
objects, drawing, keyboard and mouse, sound, files, conversations, the creatures' A.I., the
random numbers and the overlays. The sources are `SRC/` (GAME.EXE, 77 modules, 17 of them
overlaid) and `SRC_M/` (MARTIAN.EXE, 72 modules), which rebuild both executables byte for byte
([../README.md](../README.md)).

This document covers Martian Dreams only. The repository also carries
[../SE-WRITEUP.md](../SE-WRITEUP.md) (the Savage Empire decompilation's write-up) and
[../U6-LESSONS-DECOMPILATION.md](../U6-LESSONS-DECOMPILATION.md) (Ultima VI's), but not Savage
Empire's sources; Savage Empire's engine is described with its own decompilation.

The rules of the game (formulas, chances, tables, quest flags) are in
[MECHANICS.md](MECHANICS.md) and are linked, not repeated. The engine compared with Savage
Empire's, point by point, and the bugs kept in the sources are in [FINDINGS.md](FINDINGS.md).
The layout of both executables, their modules and the data files are in [MAP.md](MAP.md). How
the engine was reused from Ultima VI through Savage Empire is in
[ENGINE_EVOLUTION.md](ENGINE_EVOLUTION.md). What the decompilation taught is in
[../MD-WRITEUP.md](../MD-WRITEUP.md). The rules of the sources are in
[../SRC/DECOMP.md](../SRC/DECOMP.md) and [../SRC_M/DECOMP.md](../SRC_M/DECOMP.md).

**Nothing in this document was checked in the running game.** The repository's docs on `main`
describe no play session; the byte-identical build is the only test the sources have been put
to ([../README.md](../README.md) "Building"). Everything below is read from the sources and
their comments.

Conventions:
- A citation is `file` `Function`, with the original address that the source keeps in the
  comment before each function: `C_SSSS_OOOO` is segment:offset in GAME.EXE or MARTIAN.EXE
  (for an overlay, the stub segment and the offset inside the overlay, MAP.md "GAME.EXE").
  Assembly routines carry the address in their `PROC` comment (`LIB/PIT.ASM` `TimerDelay`
  26D3:0104). A data address is a DS offset written `D_1DB6` or `/*1DB6*/`, as in the sources.
- Paths without a folder are in `SRC/`; MARTIAN.EXE's are written `SRC_M/...`.
- **(inferred)** marks a conclusion drawn from the code but not stated in it or in the
  repository's docs. **(outside knowledge)** marks a claim that rests on facts outside this
  repository.
- Numbers are written as the sources write them (`0x...` in C, `...h` in assembly).

---

## 1. Program structure and build

### Two programs

| Program | Role | Sources | Notes |
|---|---|---|---|
| `MARTIAN.EXE` | what the player starts: configuration, title, opening, introduction, character creation, credits, the endgame | `SRC_M/`, 72 modules | no overlays, links `EMU.LIB` and `MATHM.LIB` (SRC_M/DECOMP.md), cdecl |
| `GAME.EXE` | the game | `SRC/`, 77 modules | 17 VROOMM overlays, compiled `-mm -p` (pascal) by default |

The two programs hand control to each other with `execl` (section 2), and share only files:
`config.md`, `savegame\objlist`, `md.tim` and `strax.drv` (MAP.md "Data files").

### Build chain

| Step | Tool | Evidence |
|---|---|---|
| compile | Turbo C++ 1.00 (`TCC`), and 1.01 for the library C files that name it (`/* compiler: Turbo C++ 1.01 */`, for example `LIB/MEMORY.C`, `LIB/HEAP.C`, `music.c`) | README "Building", MD-WRITEUP "Turbo C++ 1.00 and 1.01 in one program" |
| assemble | MASM 3.0, standing in for TASM | README "Building" |
| link | TLINK 3.0: `TLINK /m /i SEGORDER C0M <modules> BSS, ULTIMA, ULTIMA, OVERLAY CM`, overlaid modules between `/o` and `/o-` | SRC/DECOMP.md, MAP.md "GAME.EXE" |
| check | `tools/md/mdbuild.py` (whole program, sha1 against the GOG file), `tools/md/mdcheck.py` (module by module) | README "Building" |

The tools run in headless DOSBox. The game and the Borland and Microsoft tools are not in the
repository (README "What you need").

### Link order and segments

`SRC/modules.txt` and `SRC_M/modules.txt` list the modules in link order with their code
segment, length and data range. In GAME.EXE the resident game modules come first (`main.c`
02CD, `barge.c`, `objcmd.c`, `combat.c`, `gfx.c` 0E1A, `gameloop.c` 120E, `map.c` 1534,
`npctrack.c` 170D, `object.c` 1B09, `sound.c` 1FA9, `console.c` 2238, `use.c` 2597...), then
the 17 overlaid modules (stub segments 2F52-2FA1), then Origin's libraries `OSILIB/` (files,
keyboard, mouse, low-level start-up, random numbers) and `LIB/` (timer, memory, EMS, LZW, LZC
libraries) and `music.c`. Two modules hold only far data: `MSGS.ASM` (the far messages,
segment 2BB4) and `MONSDATA.ASM` (the monster tables, segment 2DE5); `gamestat.c` holds only
the game state block (`SRC/modules.txt`).

The memory map of the file (run-time library at 0663, overlay manager `_OVRTEXT_` at 2B21E, the
stubs at 2F520, the `FBOV` block after the MZ image) is in [../SRC/DECOMP.md](../SRC/DECOMP.md)
and [MAP.md](MAP.md) "GAME.EXE"; it is not repeated here.

### The common header

Every GAME.EXE C module includes `se.h`, which carries over Savage Empire's names, types and
the `GR_` macros (section 6). Each C file starts with its compiler flags
(`/* flags: -d -mm -p -c -Z -O -y */`) and a header comment naming its segment, its origin in
Savage Empire or Ultima VI, and what changed (for example `map.c`, `object.c`, `talkdr.c`).

---

## 2. Boot sequence

### MARTIAN.EXE

`SRC_M/main.c` `main` (C_04FE_0797):

1. `setcbrk(0)` and `ctrlbrk(Quit)`: Ctrl-Break leaves through `Quit`.
2. `Calibrate` (C_04FE_001D) measures the machine; it calls `sqrt`, which is likely why the
   launcher links the floating point libraries **(inferred)**;
   `SeedRandom` seeds the launcher's generator (section 15).
3. `config.md` then the command line go through `ParseConfig` (C_04FE_06C6). The letters
   and their meaning are in the table below.
4. The video mode is set only for 13h and 0Dh; `LoadSuperTM` (`SRC_M/LIB/supertm.c`,
   C_1024_000B) loads the graphics driver `TM.DRV`, then `SUPERTM.DRV` (kind 4 is loaded as 2).
5. The fonts (`fonts.lzc`) and the sound (`md.tim`) are loaded.
6. With `!` (`endgameOnly`) it plays the endgame and the credits and stops. Otherwise the
   title (`PlayTitle`), the opening (`Intro`) and the menu (`mdmenu.lzc`). The menu replays
   the opening after 120 seconds without a key.
7. Menu choices: the introduction (`PlayIntro`), character creation (`CreateCharacter`),
   play, the credits (`ScrollCredits`). "Play" fades out, sets text mode, shuts the sound and
   the heaps down and runs `execl("game.exe", 0)`. Keys 5, 11h and 12Dh leave the menu.

`execl("game.exe", 0)` passes no arguments at all, not even the program name, so GAME.EXE
reads its configuration from `config.md` alone when started this way **(inferred)**.

### GAME.EXE

`main.c` `main` (C_02CD_0942) does all of the start-up in one function:

| Step | What | Where |
|---|---|---|
| 1 | `gettime`, `MEM_init(8)`, `OSI_randomize(now[1])`, then `OSI_rand(0,2)` called `now[1]` times | section 15 |
| 2 | `config.md` (6 characters) then each argument through `cfg_parse` | C_02CD_086B |
| 3 | `LzcWorkBuf = MEM_alloc(0x3500, 2)`, the LZW work area; `InitError` (C_02CD_000D, exit code 3) if it fails | |
| 4 | `DISK_init` (`disk.c` C_2F5B_005D: the null drive callback, the DOS version), `OSI_lowInit` | section 16 |
| 5 | `OSI_ErrorHandler = FileErrorHandler` (C_02CD_0228) | section 9 |
| 6 | the scan-line tables for the adapter (VGA A000h 320 bytes a line; EGA A000h 40, with `MapSurface` at A200h; Tandy B800h) | |
| 7 | the mouse (`mdcursor.ptr`), `InitGraphicsDriver` (`gfx.c` C_0E1A_0013), `LoadPalette` (C_02CD_05F7, `mdpal`), the font (`system.lzc` entry 3) | section 6 |
| 8 | the four text windows: [0] 0,0-39,24; [1] 23,1-38,13; [2] 2,3-19,18; [3] 23,16-38,23 | |
| 9 | `ShowMainScreen` (C_02CD_0509: `mdscreen.lzc` entries 0 and 2), `MUS_InitDriver` | section 8 |
| 10 | the fixed tables through `__MemAlloc` (section 4) | |
| 11 | `OBJ_InitLists`, `AllocPaperDoll`, `InitGraphicsData` (C_02CD_02D2), `MAP_InitChunkCache` | |
| 12 | `GAME_Load` (`console.c` C_2238_04B1) | section 9 |
| 13 | no portrait in the save (`AvatarPortrait == 0`): "You must first create a character.", then `execl("martian.exe","martian.exe",0L)` | |
| 14 | `GameLoop` (`gameloop.c` C_120E_1B3A), then the shutdown | section 3 |

`cfg_parse` letters, compared with MARTIAN.EXE's `ParseConfig`:

| Letter | GAME.EXE `cfg_parse` | MARTIAN.EXE `ParseConfig` |
|---|---|---|
| `V` | `GrAdapter = 0` (VGA) | `videoAdapter = 0` |
| `E` | `GrAdapter = 1` (EGA) | `videoAdapter = 1` |
| `T` | `GrAdapter = 2` (Tandy) | `videoAdapter = 3` |
| `M`, `K` | mouse on, off | the same |
| `N` | no music (`soundCard = 0`) | no music |
| `A` | `soundCard = 2` (AdLib) | `soundCard = 2` |
| `R` | `soundCard = 1` (Roland) | `soundCard = 1` |
| `P` | `soundCard = 3` (the third driver, timer at 7680 Hz) | no music, like `N` |
| `$` | `GrDriverOption = 1` | not read |
| `X` | not read | skip the opening |
| `!` | not read | endgame only |

The card names come from `music.c`'s comment on `soundCard` (D_2B4E) and from
`MUS_InitDriver` ("Initializing Roland..."). The two programs disagree on `T` and `P`; see
section 19.

`main` prepares scan-line tables for CGA (adapter 3) and Hercules (adapter 4) too, and
`InitGraphicsDriver` maps adapter 4 to driver entry 3, but `cfg_parse` only ever sets
`GrAdapter` to 0, 1 or 2, so those paths cannot be reached from the configuration
**(inferred)**.

`InitGraphicsData` gives all the memory still free, less 10h, to the graphics driver
(`GR_INIT_MEMORY`) and loads `animdata` and `tileflag`.

### Leaving and coming back

GAME.EXE leaves `GameLoop` on code 12Dh (Ctrl-E, Ctrl-Q, Alt-X), shuts down and exits. At the
end of the game `cutscene.c` runs `execl("martian.exe", "martian.exe", "!", 0L)`
(`SRC/cutscene.c` line 640), which is MARTIAN.EXE's endgame-only start. `PaletteAnimation`
(C_02CD_064E) cycles the colours E0h-FBh and FFh; it is called from the idle loop (section 3).

---

## 3. Main loop and timing

### The turn loop

`gameloop.c` `GameLoop` (C_120E_1B3A) is a `do ... while(ch != 0x12D)` loop. Each pass:

1. Reads a command code from the console (`console.c` `CON_ReadCommand`, C_2238_20AD,
   section 7).
2. Runs the command: the letter keys A T L G D M U R map to command codes 81h-87h and 89h;
   B is 88h; Ctrl-S 0AAh; the digits 0-9 pick the party member or solo mode; 80h is a step
   (MECHANICS.md "Objects and commands" for what each command does).
3. The end of turn, unless the code was 12Dh:
   - the "disk full" choice: `DiskFullChoice == 'R'` runs `GAME_Restore`, `'G'` runs
     `GAME_Save` (gameloop.c around line 1814; section 9),
   - `RunNPCTurns` (`npctrack.c` C_170D_3A6D): every other creature acts,
   - the combat outcome song when a fight was just won or lost (`MUS_CombatOutcomeSong`).

Other keys handled in `GameLoop`: Esc, space and 8Fh pass; Ctrl-R restores; Ctrl-Z toggles
the sound effects; Ctrl-A the music (only with EMS); Ctrl-H help; Ctrl-V the version. Saving
(Ctrl-S) is refused while `IsArmageddon` is set or in combat, and runs `GAME_Save` followed by
`GAME_Restore` (MECHANICS.md "Time, rest, stats and levels").

The debug keys (codes 0D5h-0FCh) work only when `TalkFlags[1] & 0x40`; otherwise 0F2h shows
the time and position, 0D5h prints "old, worn-out magic word", 0FCh prints the free tile memory
("%dK free for tiles") and the rest answer "Are you a god?" (MECHANICS.md "Debug keys").

### Who moves when

The game is turn based: nothing in the world moves while the console waits for a key, except
the animations of the idle loop (below). `RunNPCTurns` is a scheduler by movement points:

- It looks only at creatures inside a window around the party; the coordinate mask is 0FFh
  underground and 3FFh on the surface (the surface map wraps; section 5).
- It repeatedly picks the creature with the best ratio of `MovePts` to DEX (one with
  `MovePts` at least its DEX goes at once) and lets it act (`NPC_TakeTurn`, C_170D_2C12,
  section 11), until a player-controlled character (mode 2, command) has to act.
- Followers move only with their leader; actors that walk off the area are frozen
  (the comment before `RunNPCTurns`).
- When every creature has spent its points a new round starts: each gets its DEX in points
  again and `PassTime(1)` advances the clock one minute.

`InitNPCTracker` (C_170D_3D71) resets this state after a load.

### The clock

`PassTime` (C_120E_0A47) is where time-driven work happens. For each call with minutes it
moves the barges, jets, growing plants and wormsbane in the area, then for each NPC handles
air, burning lights, cold and status effects wearing off, one roll per minute. It then adds
the minutes to a calendar of 60 minutes, 24 hours, 28 days and 12 months; each hour that
passes uses up the party's air bottles (type 83h), sets the frames of the objects of type
0E4h, counts `DrunkCounter` down and calls `UpdateSchedules` (C_170D_3D9D). Last it sets
`AmbientLight` from the time of day: it climbs from 400 minutes (`(j - 400) / 10 + 2`) and
falls from 1040 to 1080 minutes (`(1080 - j) / 10 + 2`), is 7 in between, and 0 at night and
underground; below 4, a light carried by the party raises it to that light's level. The
light is not recomputed in the dream (`GameFlags & 0x10`) (`gameloop.c` lines 890-980). The game rules
for rest and time are in MECHANICS.md "Time, rest, stats and levels".

### Real time

There is no frame rate in the game code. Four mechanisms touch real time:

| Mechanism | Where | Rate |
|---|---|---|
| the idle loop of the prompt | `console.c` `CON_prompt` (C_2238_1303) | as fast as the machine: each poll of `KBD_GetKey` with no key calls `DisplayTick` and `PaletteAnimation` when `AnimateAtPrompt` is set |
| the timer interrupt for music | `music.c` `InitSound` (C_2710_1666), `LIB/PIT.ASM` `SetTimerRate` (26D3:00A3) | 60 Hz (`0x3c`), or 7680 Hz (`0x1e00`) for sound card 3 |
| fixed waits | `LIB/PIT.ASM` `TimerDelay` (26D3:0104), called from `rest.c`, `talk.c`, `sound.c`, `combat.c`, `map.c` | counts the timer chip's counter 0 |
| MARTIAN.EXE's waits | `SRC_M/main.c` `Pause` (C_04FE_0630), `SRC_M/events.asm` | the launcher's own timer hook |

`DisplayTick` (C_120E_0221) advances the tile animations (`AnimateTiles`, C_120E_0009) and
redraws the map window. Nothing in the game code limits how often it runs, so the speed of the
water and fire animations at the prompt depends on the CPU and on the graphics driver
**(inferred)**; the driver code is not in the repository (section 6).

`timerInt` in `LIB/PIT.ASM` (26D3:0086) calls the old BIOS handler only when its running sum
overflows, so the BIOS clock keeps its 18.2 Hz while the timer runs faster (the comment above
`timerInt`).

`OSILIB/LOW.ASM` `measureCpuSpeed` computes `CpuSpeed` at start-up, but its only reader is
`OSILIB/DELAY.ASM` `OSI_delay_init`, which nothing calls, and no C source calls `OSI_delay`:
the CPU speed measurement is dead code in GAME.EXE **(inferred)** from a search of the sources.

---

## 4. Memory and data structures

### Fixed tables

`main` allocates the fixed tables with `__MemAlloc` in one block of code (`main.c` lines
649-668):

| Table | Bytes | Use |
|---|---|---|
| `TerrainType`, `TileFlag`, `TileFlag2`, `BaseTile` | 800h each | per tile and per type properties, the first tile of each type |
| `TypeWeight` | 400h | weights |
| `Schedule` | 3000 | the NPC schedules |
| `NPCMode`, `TalkFlagsHi`, `NPCComMode`, `SchedIndex`, `Leader`, `NPCFlag`, `Level`, `PathData` | 100h each | one byte or entry per NPC |
| `OrigShapeType` | 200h | each NPC's original shape |
| `ChunkIndexBuf` | 600h | the map's chunk indexes (section 5) |
| `ScratchBuf` | 7900h | see below |

### ScratchBuf, one buffer with five uses

`ScratchBuf` (`main.c` lines 166-175 and 666-673) is 7900h bytes, the size of a 176x176 map
picture. The sources give it five jobs:

| Use | Name | Where |
|---|---|---|
| the map window's back buffer | `GrInfo->pWorkBuf` | `main.c`; `gameloop.c` `DrawMapWindow` |
| the current conversation script, and books | `TalkBuf` (same pointer) | `gfx.c` `LoadConversation` (C_0E1A_16F2) |
| portraits, backgrounds, dream pictures, `look.lzc` | `ScratchBufHigh` = `ScratchBuf` + 36B0h | `gfx.c` lines 942-967 |
| the serialized objects of one map area (800h entries of 8 bytes, object numbers at +4000h) | | `object.c` (section 9) |
| the path search work area (`t40x40`) | | `npctrack.c` line 170 |

`LoadConversation` refuses a script of 36B0h bytes or more, so a script never reaches the
pictures in `ScratchBufHigh` (`gfx.c` lines 1000-1020). The other uses rely on not being
needed at the same time **(inferred)**: for example, drawing the map rewrites the buffer that
held the conversation script.

### Objects

All objects live in parallel arrays indexed by object number (`object.c` header):
`ObjStatus`, `ObjPos` (packed x, y, z or the container), `ObjShapeType` (type | frame << 10),
`Amount` (quantity | quality << 8) and `Link`.

| Numbers | What |
|---|---|
| 000h-0FFh | NPCs and creatures; 0C0h-0FFh are temporary monster slots with their own free list |
| 100h | the head of the main list, never a real object |
| 101h-BFFh | ordinary objects, with a free list |

`Link` chains every loaded object into one list from `Link[0x100]`, map objects sorted by
(y, x), the contents of a container or NPC after their owner. `ObjStatus & 0x18` gives where
an object is: 00h on the map, 08h in a container, 10h in an inventory, 18h equipped.
`MapObjPtr` caches the first object of each square of the 40x40 area. Per-NPC tables
(`NPCMode`, `NPCComMode`, `Level`...) are indexed by the same numbers.

### The game state block

`gamestat.c` is data only: the state block at DS 1672h-16D6h, 64h bytes, saved whole in
`savegame\objlist` (section 9). Its defaults are 8:00 on 6 January 1895, `MapX` 198h,
`MapY` 270h, `InCombat` 1. `Talents` packs the talents four bits each. Two words, D_1682 and
D_16D8, are never used (`gamestat.c` comments).

### Text windows

A text window is Ultima VI's `tClipInfo`, 9 bytes: origin, size, cursor, colours and attribute
flags (`combat.c`, `console.c` headers). `CON_setClip` selects one; the file error handler
borrows window 3 (section 9).

---

## 5. World representation

### The ground

`map.c` header (segment 1534):

- `chunks`: 8x8-tile blocks of 64 bytes, referenced by a 12-bit index.
- `map`: the chunk indexes, two per three bytes.
- The surface (z = 0) is 1024x1024 tiles, split into 8x8 superchunks of 16x16 chunks (180h
  bytes of indexes each). Only a 2x2 window of superchunks is kept in `ChunkIndexBuf`.
- The five other levels (z = 1-5) are 32x32 chunks each (600h bytes), loaded whole;
  `MAP_LoadChunkIndexes` (C_1534_00C4) reads level z at offset `z*0x600 + 0x5a00`.
- The 40x40 tiles around the party (`AreaTiles`, origin `AreaX`, `AreaY`) are rebuilt by
  `MAP_BuildArea` (C_1534_02DC) from an LRU cache of 16 chunks. `AreaX = (MapX - 0x10) & 0x3f8`.
  When the area moves, the eggs of the new area may hatch (`EGG_hatchArea`, section 13).
- `MAP_LoadAround` (C_1534_056F), `getChunkIdxAt` (C_1534_0F91) and `GetTileAtXYZ`
  (C_1534_1072) read a tile anywhere.

### The map wraps

New in Martian Dreams: the surface wraps around at 1024 tiles (Mars is a globe). Sums of
coordinates are masked with `& 0x3ff`, differences go through `WrapDelta` (C_1534_1101) and
distances through `MapDistance` (C_1534_1129). `MAP_BuildArea` records where the 40x40 area
crosses the edge (`AreaFirstCol`, `AreaLastCol`, `AreaFirstRow`, `AreaLastRow`), and the
object code scans `MapObjPtr` in map order to cope (`map.c` and `object.c` headers). Every
module that adds coordinates had to be changed for this; FINDINGS.md "The map" lists them and
the places that were missed are in its "Bugs" section (the `npctrack.c` items).

### Objects on the map

Only the 2x2 outdoor areas of 128x128 tiles near the party, or the current underground level,
are in memory; the rest of the objects are in files (section 9). `LoadNewRegions`
(C_1B09_3851) swaps areas as the party moves, `OBJ_LoadDungeon` (C_1B09_3794) loads a level.

### Moving between places

`map.c` also moves the whole party: gathering (`PartyEnter`), spreading out (`PartyExit`),
teleports, cave entrances (`GoThroughEntrance`, one table of (x, y, z) by quality) and
`ResurrectParty` after a death (`map.c` header; the rules are in MECHANICS.md "The map and
machinery").

---

## 6. Rendering

### The driver model

The game never touches video memory for the map: it calls a graphics driver loaded from
`system.lzc`. `gfx.c` `InitGraphicsDriver` (C_0E1A_0013) loads the entry for the adapter
(adapter 4 uses entry 3), starts it with `GR_INIT(GrDriverParam[adapter] + GrDriverOption)`
(the table holds 13h, 0Dh, 09h, B800h, B000h; the `$` letter adds 1) and fills in its
callbacks: `DiskConfirm` (C_0E1A_000C, empty), `LoadFileGr`, and the OSI open, read and close
routines (`gfx.c` lines 255-270).

The driver is called through the far pointer `GrDriver`, whose offset is the entry number.
The `GR_` macros name the entries (`gameloop.c` lines 42-60, `se.h`):

| Entry | Macro | Use |
|---|---|---|
| 00h | init | start the driver |
| 03h | shutdown | |
| 06h, 09h, 12h | colour, pixel, fill rectangle | status area, sky bar |
| 24h, 27h | init palette, cycle palette | `LoadPalette`, `PaletteAnimation` |
| 2Ah | `GR_INIT_MEMORY` | the tile memory (`InitGraphicsData`) |
| 2Dh, 42h | put tile to screen, `GR_PUT_TILE` | map tiles |
| 30h | `GR_DRAW_BITMAP` | portraits, screens, command marks |
| 33h, 36h, 39h | define, draw sprite, save sprite background | the mouse pointer |
| 45h, 48h | copy to screen, fade to screen | showing the map window |

The driver code itself is not in the repository, and `MAPTILES.VGA`, `OBJTILES.VGA`,
`MASKTYPE.VGA` and `TILEINDX.VGA` are named by no source (MAP.md "Data files"). How tiles are
stored, masked and drawn is therefore outside what the repository shows **(inferred)**.

`OSILIB/drvnames.c` names `CGA.DRV`, `EGA.DRV`, `T1K.DRV`, `HER.DRV`, `MCG.DRV` for
`OSILIB/DRVLOAD.ASM` `OSI_loadDriver`, but nothing calls `OSI_loadDriver`; the drivers come
from `system.lzc` instead (MAP.md; section 16).

### The map window

`gameloop.c` `DrawMapWindow` (C_120E_0084) draws 11x11 tiles into the back buffer: for each
cell the ground tile `Tile_11x11[j][i]` with `GR_PUT_TILE`, then the cell's stack of object
tiles from `Obj_11x11` and `CellObjNext`, built by `object.c` `ShowObject` (C_1B09_3C3D).
The visible part of the 176x176 buffer is 8..167 by 16..159 (`DrawMapWindow`). It then copies
or fades the buffer to the screen (entries 45h, 48h). The mouse is served between cells
(`MOUSE_SERVE`).

### Sight and light

`visible.c` `VIS_UpdateView` (C_1157_0312) decides which squares are seen. It marks in the
area flags what each object does to sight and light (bits: 03h light level, 04h background,
08h wall, 10h window, 20h opaque, 40h queued, 80h visible), then runs a breadth-first flood
fill (`VIS_FloodFill`, C_1157_0118) from the party and from every visible light. Squares never
reached are drawn as tile 0FFh (hidden), reached but unlit ones as tile 10Ch (darkness); walls
seen from one side get a variant tile. Martian Dreams keeps the brightest light instead of
the sum, and a talent or `XRayView` shows the whole view lit (`visible.c` header).

### The rest of the screen

`gfx.c` draws the status area, the portraits (`mdfaces.lzc` on `mdback.lzc`), the dream
pictures (`mdream.lzc`), the paper doll (`mdinv.lzc`) and the sky bar (`DrawSkyBar`,
C_0E1A_11FA: rectangle 20h,2 to 8Fh,0Ch, clock frames `Time_H % 12 + 0x1a0`). The command
marks come from `mdscreen.lzc` entry 2. FINDINGS.md "Status display, graphics and sound" lists
what changed from Savage Empire.

### MARTIAN.EXE

The launcher has its own driver pair, `TM.DRV` and `SUPERTM.DRV`, loaded by
`SRC_M/LIB/supertm.c` `LoadSuperTM`, which takes the entry points from the driver's header
and hands it `EMS_map`. Its scenes are pictures from LZC libraries (MAP.md "MARTIAN.EXE").

---

## 7. Input

### Keyboard

`OSILIB/KBD.ASM` `KBD_GetKey` (1005:000C) reads the BIOS (int 16h). With its flag set it drains
the buffer and keeps the last key. Extended keys come back as 1xxh scan codes.

`console.c` `CON_ReadCommand` (C_2238_20AD) turns keys and mouse clicks into command codes:

- arrow keys become 80h plus a direction (`AdvanceDir`), turned by `ViewRotation`,
- Alt plus a letter picks the default command,
- the command letters and Ctrl keys are handled in `GameLoop` (section 3).

`CON_prompt` (C_2238_1303) shows the animated cursor and runs the idle animations while it
polls. `CON_WaitKeyOrClick` (C_2238_2069) and `CON_getch` (C_2238_28CC) wait for a single
key; `DISK_full` uses `CON_getch` (section 9).

`console.c`'s header lists the command codes 80h-0A9h and the text window attribute flags.

### Mouse

`OSILIB/MOUSE.ASM` talks to the mouse driver through int 33h. The game polls it
(`MOUSE_SERVE`) inside drawing loops and in `CON_ReadCommand`; there is no mouse interrupt
handler in GAME.EXE **(inferred)** from the use of `MOUSE_SERVE`.

### Ctrl-Break and Ctrl-C

`OSILIB/LOW.ASM` `OSI_lowInit` (2674:0002) hooks int 23h with `CtrlBreakInt`, which returns
with the carry clear, so Ctrl-Break does not stop GAME.EXE. MARTIAN.EXE instead calls
`setcbrk(0)` and routes Ctrl-Break to `Quit`, and `SRC_M/events.asm` watches Esc, Alt-X and
Ctrl-Alt-Del itself.

---

## 8. Sound

Sound has two layers: Origin's MIDI player `music.c` (Turbo C++ 1.01, shared with MARTIAN.EXE
in its own copy `SRC_M/music.c`) and the game side `sound.c`.

### The driver

`music.c` `LoadSoundDriver` (C_2710_1500) loads `strax.drv` entry `soundCard - 1` and the
timbre bank (`md.tim` in GAME.EXE), takes ten entry points from the driver's header (init,
load timbres, shutdown, timer, note, controller, pitch bend, program and two more), and gives
the driver two callbacks: `HookVector` and `LoopDelay`. If there is no timbre bank for a card
other than the Roland, it drops the driver and turns sound off.

`InitSound` (C_2710_1666) calls the driver's program entry for 10-26 with fixed values when
the card is 2 (AdLib), sets the timer rate (60 Hz, or
7680 Hz for card 3), and hooks int 8 twice: `SoundTimer` (C_2710_12E1, the MIDI sequencer, an
interrupt function) and the driver's own timer entry.

### Songs and effects

`sound.c` `MUS_InitDriver` (C_1FA9_0002) starts the music; songs need EMS ("Initializing
Roland..." is printed for the Roland). `MUS_LoadSongs` (C_1FA9_009D) loads the 16 songs of
`music.lzc` into EMS (`MEM_alloc` flag 4). The songs are standard MIDI (`MThd`, `MTrk`),
parsed by `music.c`. There are 56 sound effects; some, like the melodies in `sound.c` around
line 653, are timed with `TimerDelay`. Ctrl-A (music) works only with EMS, Ctrl-Z toggles the
effects (section 3). What plays when is in FINDINGS.md "Status display, graphics and sound".

### Giving the timer back

`LIB/PIT.ASM` keeps a list of the vectors it took over (`tHook`, `HookVector` 26D3:000C) and
`UnhookAll` (26D3:0185) gives them back in reverse order at exit.

---

## 9. File I/O and formats

### The OSI file layer

All file access goes through Origin's OSI routines (`LIB/OSIOPEN.ASM`, `OSIREAD.ASM`,
`OSIWRITE.ASM`, `OSISEEK.ASM`, `OSICREAT.ASM`, `OSILIB/OSI_FILE.ASM`). On an error they call
`OSI_ErrorHandler` with `OSI_ErrorCode` (a DOS error, or -1 for a short read or write) and
`OSI_ErrorFunc` (1 open, 2 close, 3 create, 4 delete, 5 read, 6 write, 7 rename, 8 copy).
Clearing the code means retry (`main.c` comment before `FileErrorHandler`).

`main.c` `FileErrorHandler` (C_02CD_0228):

- a short read with `IgnoreShortRead` set, and deleting a missing file, are not errors,
- a short write calls `DISK_full` (below),
- anything else prints "DISK ERROR!!!! Function: %d, error: %d, file: " in text window 3 and
  waits for a key; Ctrl-C or Esc gives up, any other key retries.

The critical error interrupt (int 24h) is hooked by `OSI_lowInit`: `CritErrorInt` sets
`CriticalError` and fails the call, so DOS never shows "Abort, Retry, Fail" (`OSILIB/LOW.ASM`).

### LZC libraries

The `.lzc` files are Origin libraries; plain files such as `chunks`, `map`, `basetile` and the
save are read whole or in parts with `OSI_read` (MAP.md "Data files" lists them all). `LIB/LIBOPEN.C` `LIB_open`
(C_2ACF_000B) and `LIB/LIBSIZE.C` `LIB_entrySize` (C_2AA2_0009) read the format: a long
length, then a table of offsets whose high byte gives the entry's type. Entries are stored or
LZW-compressed; `LIB/LZW.ASM` decodes 9- to 12-bit codes with 256 as clear and 257 as end.
`LIB/LZC.C` and `LIB/LZCTYPE.C` pick the loader by type (`LZC_load`, `LZC_loadType`), using
`LzcWorkBuf` (3500h bytes) as the work area.

### The saved game

The save is the folder `savegame\`:

| File | Writer, reader | Contents |
|---|---|---|
| `objlist` | `console.c` `GAME_Save` (C_2238_0CBE), `GAME_Load` (C_2238_04B1) | the schedule, base tile and object list arrays, 1CF1h bytes in all, then the 64h-byte state block |
| `objblkXY` | `object.c` | the objects of one area: a word count, then 8 bytes per object |
| `objblkXY.tmp` | `object.c` `OBJ_WriteBlockFile` (C_1B09_2D18) | the area written when the party left it, not yet saved |
| `objblkXY.bak` | none | the name is built in `object.c` (`__Bak_file`), whose comment says ".bak is never used" |

The letters XY are `(areaId & 7) + 'A'` and `(areaId >> 3) + 'A'` for the 64 surface areas,
and `'A' + z - 1`, `'I'` for the levels 1-5 (`object.c`). When the party leaves an area its
objects are serialized through `ScratchBuf` into the `.tmp` file; saving
(`OBJ_CommitBlocks`, C_1B09_3A9A) renames each pending `.tmp` over the real file, and
`OBJ_DeleteTmpBlocks` (C_1B09_2CD2) drops them on a restore.

`GAME_Save` writes `MovePts` twice and `GAME_Load` reads it twice (`console.c` lines 642-643,
788-789). `GAME_Load` syncs the machinery's animations and
objects with the talk flags `TalkFlags[0x73] & 4` and `TalkFlags[0x76] & 0x20`, `0x40`.
`GAME_Save` clears `TalkFlags[0x76] & 0x20` and `TalkFlags[0x73] & 0x10` in memory after
writing them. `GAME_Restore` (C_2238_0416) reloads everything (MECHANICS.md "Time, rest,
stats and levels").

MARTIAN.EXE's character creation writes the same `objlist`: 1CF1h bytes, then only 62h bytes
of the state block (`SRC_M/OBJHDR.ASM`; MAP.md "MARTIAN.EXE").

### Disk full

`disk.c` `DISK_full` (C_2F5B_000C) asks "Disk full. Do you want to Save the game and
continue, or Restore your last saved game?" and leaves 'S' or 'R' in `DiskFullChoice`
(D_1DB6). Then:

- `object.c` `OBJ_WriteBlockFile` writes nothing more on 'R', and on 'S' renames every pending
  `.tmp` file over the real one, writes the current area straight to its real file and sets
  `DiskFullChoice = 'G'` (`object.c` lines 1670-1710).
- At the end of the turn `GameLoop` runs `GAME_Restore` on 'R' and `GAME_Save` on 'G'.

So 'S' does lead to a save when the disk fills while an area block is written. A short write
anywhere else leaves 'S', which the end of turn ignores. MECHANICS.md says the answer "saves
nothing" (section 19).

Also: after `DISK_full`, `FileErrorHandler` tests `key`, which only the other branch sets
(`main.c` lines 330-343) **(inferred)**: whether the write is retried after "disk full"
depends on what that variable happens to hold.

### Other files

`config.md`, the tables (`basetile`, `schedule`, `tileflag`, `animdata`), the conversations
(`talk.lzc`), `look.lzc`, the cut scenes (`MIDGAME1.LZC` to `MIDGAMED.LZC`), `mdtext.lzc` and
`MDMAP.LZC`, and the barge dump `brg` that `barge.c` writes: MAP.md "Data files" gives each
with the module that reads it.

---

## 10. Conversation and scripting

### The interpreter

`talkdr.c` (overlay 2F88) is Ultima VI's conversation interpreter by way of Savage Empire's.
`TalkDriver` (C_2F88_1932) runs a script loaded into `TalkBuf` by `LoadConversation`
(`gfx.c`; the script number comes from `ConversationNum`, C_0E1A_16AA). From the header of
`talkdr.c`:

- bytes below 80h are text, printed as is; bytes from 80h up are opcodes (`OP_...`),
- layout: `OP_SCRIPT_MARK` npc name `OP_DESC` description, `OP_MAIN` statements, then a loop
  of input (`OP_ASKTOP`, `OP_GET...`) and keyword blocks (`OP_KEY "kw1,kw2" OP_RES ...
  OP_ENDRES`),
- expressions are postfix and end with `OP_END_OF_FACTOR` or `OP_LET_VALUE`; `parse_factor`
  evaluates them on a small stack of longs; constants come after `OP_BYTE`, `OP_WORD`,
  `OP_ADDRESS`,
- variables `#0-#9`, `#A-#Z` (`VarInt`) and `$0-$9`, `$A-$Z` (`VarStr`),
- 16 flags per NPC: bits 0-7 in `TalkFlags[npc]`, 8-15 in `TalkFlagsHi[npc]`.

The opcodes kept from Ultima VI include `OP_GETHORSE`, `OP_HORSED` and `OP_REST`
(`talkdr.c` defines); the header lists what Savage Empire and Martian Dreams changed.

### Entry points and events

`talk.c` (overlay 2F83): `TALK_talkTo` (C_2F83_0167) is the Talk command (objects, psychic
impressions, waking from the dream); `TALK_initTalk` (C_2F83_0000) sets the script variables
(`$G $N $P $T`, `#A #D #E ...`) and calls `TalkDriver`; `OP_EVENT` (0D1h) calls `TALK_Event`
(C_2F83_0D2A), which can leave an event number for `TALK_talkTo` to run afterwards.

### The talk flags as the game's state

The talk flags are the only story state; the engine reads a few of them itself (for example
the debug keys' `TalkFlags[1] & 0x40`, the machinery's `TalkFlags[0x73]` and `[0x76]`).
MECHANICS.md "Conversations and quest state" lists every flag the engine touches.
`tools/md/dialogue_export.py` decodes the scripts to `dialogue.json` (README "Dialogue").

---

## 11. Creature A.I.

### Modes

Each NPC has a mode byte (`NPCMode`, and `NPCComMode` in combat). `npctrack.c`'s header lists
the scheduling modes: 0 motionless, 1 follow, 2 command, 80h schedule, 81h find a path, 82h seek
an object, 83h on a path, 84h and 85h blocked, 86h failed, 91h sleep.

`NPC_TakeTurn` (C_170D_2C12) dispatches on the mode: 04h Range, 06h Berserk, 08h and 0A0h
Assault, 0Eh Immobile, 07h, 09h, 1Bh and 9Fh Retreat, 0Ah Like, 0Bh Unfriendly, 98h brawl,
95h talk when near, 96h converse, 83h-85h follow a path (`__DoOnPath`), 82h the path to a piece
of furniture, 0Ch and 8Fh wander, 90h and 94h loiter, 99h-9Bh the coal worker; a creature with
`ObjStatus & 0x80` goes berserk whatever its mode (`npctrack.c` lines 1546-1625). Martian
Dreams' own combat modes (the crushers, the giant maw, the rockworms, the
oxium thief) are in `combat.c` (its header). The behaviour of each mode is in MECHANICS.md
"Combat".

### Schedules

`UpdateSchedules` (C_170D_3D9D) runs every hour for the NPCs 2-0BEh that are not in the party
or in combat. NPC n's entries are `Schedule[SchedPointer[n]]` up to `SchedPointer[n+1] - 1`,
and `SchedIndex[n]` is the current one. An entry's time byte holds the hour in bits 0-4 and
the weekday in bits 5-7 (0: every day); the NPC is sent there in mode 81h (find a path). MECHANICS.md
"Time, rest, stats and levels" has the rules.

### Path finding

`PTH_FindPath` (C_170D_1C4B) searches a path inside the 40x40 area, using `ScratchBuf` as its
work area (section 4). `PTH_SearchPaths` (C_170D_3685) serves up to 8 path slots and does at
most 3 teleports and 3 searches per call, so long searches are spread over turns.
`PathObject[8]` records the NPC following each slot, and `__NewPathIndex` (C_170D_2B6C)
allocates one. When no search was needed, NPCs whose search failed (mode 86h) are put back to
81h for another try (the comment before `PTH_SearchPaths`). `CheckActiveMember` (C_170D_3781) keeps the
party's active member valid.

---

## 12. Rules engine implementation

The rules are C code keyed by object type numbers, not data. `use.c` dispatches the Use
command to actions spread over three overlays (`useact1.c`, `useact2.c`, `useact3.c`, each
around 2000h bytes of new code); `objcmd.c` holds the other commands; `combat.c` derives the
attributes and resolves attacks (`__TryHit -> __AttackTest -> __DoHit -> LoseHP`, `combat.c`
header); `rest.c` levels up; `egg.c`, `barge.c`, `belt.c`, `bridge.c`, `lever.c`, `power.c`,
`jet.c` drive single features; `dream.c`, `dreamobj.c`, `dreamstg.c` the dream.

The monster statistics are far tables in `MONSDATA.ASM` (segment 2DE5), read as
`MonsterStr[class + 1]` and so on (`combat.c` lines 50-60). `objtype.c` and `typetest.c` hold
the type predicates.

ENGINE_EVOLUTION.md H2 "Game rules lived in C, keyed by type numbers" discusses this design;
MECHANICS.md has the rules themselves. This document does not repeat them.

---

## 13. Creature generation (eggs)

`egg.c` (segment 1649): an egg is an invisible object (type 1D2h) whose contents are the
creatures to make, one object per type, the quantity being the maximum. The egg's quantity is
its chance to hatch in percent and its quality the time of day and alignment. Eggs hatch when
their area is built (`EGG_hatchArea`, called from `MAP_BuildArea`), once until their "hatched"
bit (40h) is cleared. `EGG_generate` makes one creature with random attributes from the class
tables. The rules, and the egg of quality 100 or more that never hatches, are in the `egg.c`
header, MECHANICS.md and FINDINGS.md "Bugs".

---

## 14. Memory management and overlays

### Two heaps

`LIB/MEMORY.C` puts two heaps behind one interface, `MEM_alloc`, `MEM_free`, `MEM_reset`. The
flags of a call choose: 4 the EMS heap first (else the conventional one), 8 the other one too
if the first fails, 10h passed on to the conventional heap. Martian Dreams' `MEM_alloc` sets
up the conventional heap if needed (header of `LIB/MEMORY.C`).

| Heap | Source | How |
|---|---|---|
| conventional | `LIB/HEAP.C`, `HEAPFREE.C` | one block from `farmalloc` at start; linear addresses (`LinearToPtr`, `PtrToLinear`); a table of 8-byte entries at the top that grows down; on a 624 KB machine the heap stops at 98000h and what is above moves to 9C000h |
| EMS | `LIB/EMSINIT.ASM`, `EMSALLOC.ASM`, `EMSFREE.ASM`, `EMSMAP.ASM` | finds `EMMXXXX0` (EMS 3.0 or later), takes all free pages after a reserve, gives out blocks with 4-byte headers |

An EMS block is a "virtual" far pointer with segment C000h-FFFFh. `EMS_isVirtual` tests the
segment; `EMS_map` maps its four logical pages into the page frame and returns a real pointer
(`LIB/EMSMAP.ASM`). `MEM_free` (C_2A04_012F) tells the heaps apart by `segment & 0xC000`. Code
that holds an EMS pointer must map it before each use, and a later map can invalidate an
earlier one, since `emsMapped` remembers only the last **(inferred)**.

What lives where: the songs in EMS (section 8); the fixed tables and `ScratchBuf` in
conventional memory via `__MemAlloc`; the graphics driver's tile memory takes everything left
(section 2).

### Overlays

GAME.EXE uses Borland's VROOMM overlays (`OVERLAY.LIB`, linked from Turbo C++ 1.00). The 17
overlaid modules are `belt.c`, `revive.c`, `bridge.c`, `disk.c`, `dream.c`, `dreamobj.c`,
`dreamstg.c`, `lever.c`, `power.c`, `cutscene.c`, `rest.c`, `jet.c`, `talk.c`, `talkdr.c`,
`useact1.c`, `useact2.c`, `useact3.c` (`SRC/modules.txt`). Each has a stub segment: `int 3Fh`,
its place in the `FBOV` block, and one 5-byte entry per public function; calls go to the stub
entries and the overlay manager loads the code (MAP.md "GAME.EXE", MD-WRITEUP.md "Overlays").

The choice follows a pattern: features used now and then (the dream, the cut scenes, the
machinery, resting, talking, the Use actions) are overlaid, while the map, objects, drawing,
combat and the turn loop stay resident **(inferred)** from the module list.
ENGINE_EVOLUTION.md H5 "Memory pressure forced restructuring" discusses why.

No source sets the size of the overlay buffer; it is whatever `OVERLAY.LIB`'s default gives
**(inferred)** from a search for `_ovrbuffer`.

---

## 15. Random numbers

GAME.EXE: `OSILIB/RAND.ASM`.

| Routine | Address | What |
|---|---|---|
| `RandNext` | | x' = x * 10003h mod 2^32, computed as seed * 3 plus the low word shifted up 16; the result is the high word |
| `OSI_rand(lo, hi)` | 26CE:0027 | a number from lo to hi: the remainder of a DIV by the range |
| `OSI_randomize(v)` | 26CE:004C | seed1 = v \| 1 |

The seeds start as seed1 = 1, seed2 = 0. `main` seeds with the seconds word of the time of day
and then throws away that many numbers (section 2).

MARTIAN.EXE: `SRC_M/LIB/RANDOM.ASM` has the same generator with its own seed (`_randomSeed`
87654321h), `Random` (0E58:001F) and `SeedRandom` (0E58:0043).

A multiplier of 10003h is a weak generator (its low bits have short periods); taking the
high word avoids the worst of it **(outside knowledge)**. Where the game uses `OSI_rand` is in
MECHANICS.md, rule by rule.

---

## 16. Copy protection and platform specifics

### Copy protection

A text search of `SRC/` and `SRC_M/` for "protection", "manual", "codeword" and similar finds
only armour protection: neither program has a copy protection check in its sources. The
repository's docs do not mention one either.

### DOS specifics

| What | Where |
|---|---|
| int 23h (Ctrl-Break) ignored, int 24h (critical error) failed silently | `OSILIB/LOW.ASM` `OSI_lowInit` |
| int 8 sped up and chained, given back at exit | `LIB/PIT.ASM` |
| int 16h keyboard, int 33h mouse | `OSILIB/KBD.ASM`, `OSILIB/MOUSE.ASM` |
| int 12h for the memory size, used by `measureCpuSpeed` | `OSILIB/LOW.ASM` |
| the DOS version (int 21h function 30h) | `disk.c` `DISK_init` |
| EMS through `EMMXXXX0` | `LIB/EMSINIT.ASM` |
| the 624 KB machine case | `LIB/HEAP.C` |
| `execl` between the two programs | `SRC_M/main.c`, `main.c`, `cutscene.c` |

No floppy handling is left: `disk.c` says `DISK_IsInDrive`, `DISK_ScanDrive` and
`DISK_confirm`'s body are gone, and the "DISK 1"... names (`DiskNames`) are unused.

### Leftovers

`OSILIB/CLIP.ASM` and `OSILIB/DRVLOAD.ASM` are linked but never called (CLIP's own header says
so). `TileDamage` (C_120E_029B) is empty. `lzcLoader40` and `lzcLoader80` in
`LIB/LZCTYPE.C` are never set by any source. FINDINGS.md "Leftovers" lists the rest.

---

## 17. Lineage

Martian Dreams is the third game on this engine: Ultima VI (1990), Savage Empire (1990),
Martian Dreams (1991). Nearly every module header names its Savage Empire and Ultima VI
ancestor and its GAME.EXE segment there (for example `map.c`: "Ultima VI's map.c, by way of
Savage Empire's: SE GAME.EXE 08CB").

| Layer | Lineage | Source |
|---|---|---|
| OSI and LIB libraries | Savage Empire's, mostly unchanged (`EMSMAP.ASM` "unchanged", `PIT.ASM`) | headers |
| map, objects, sight, talk | Ultima VI's through Savage Empire's, reworked for the wrapping map | headers of `map.c`, `object.c`, `visible.c`, `talkdr.c` |
| combat | Savage Empire's, reworked, with new A.I. modes | `combat.c` header |
| dream, machinery, Use actions | new | `dream*.c`, `belt.c`, `useact*.c` headers |
| overlays | new in Martian Dreams' GAME.EXE | MD-WRITEUP.md "Overlays" |

The full comparison is in [FINDINGS.md](FINDINGS.md) and the history and its lessons in
[ENGINE_EVOLUTION.md](ENGINE_EVOLUTION.md). The decompilation of Savage Empire, whose tools
`tools/md/` was forked from, is summarised in [../SE-WRITEUP.md](../SE-WRITEUP.md).

---

## 18. How the engine differs from Ultima VI and Savage Empire

Section 17 gives the lineage in one table. Two documents already compare the engines:
[FINDINGS.md](FINDINGS.md) sets Martian Dreams (MD) against Savage Empire (SE) point by
point, and [ENGINE_EVOLUTION.md](ENGINE_EVOLUTION.md) follows the code from Ultima VI (U6)
through SE to MD and asks why it changed. Neither puts the three engines side by side by
subsystem, so this section does. The rules a player notices are compared in
[MECHANICS.md](MECHANICS.md) "How the rules differ from Ultima VI and Savage Empire".

How to read the tables:

- A citation in the U6 column is a file of `..\u6-decompiled`, in the SE column a file of
  `..\u6se-decompiled`, in the MD column a file of this repository:
  `SRC/object.c:FindLoc` is the function `FindLoc` in that repository's `SRC/object.c`.
- (from DOCNAME) marks a value taken from a document and not checked in the code for this
  section; FINDINGS.md and ENGINE_EVOLUTION.md are this repository's, "U6 ENGINE.md" and
  "SE ENGINE.md" are the other two repositories' `docs/ENGINE.md`. **(inferred)** marks a
  conclusion.

### Programs and build

| Subject | Ultima VI | Savage Empire | Martian Dreams |
|---|---|---|---|
| Programs | four: a launcher with no source, `U.EXE` (menu, introduction, character creation), `GAME.EXE`, `END.EXE` (from U6 ENGINE.md); GAME.EXE runs `end.exe` or `ultima6.exe` (`SRC/main.c:LaunchEndGame`, `main`) | two: `SAVAGE.EXE` does all but the game and runs `GAME.EXE` (`SRC_S/main.c:StartGame`); GAME.EXE runs `savage.exe` back (`SRC/main.c:main`, `SRC/objcmd.c:Cutscene5`) | two, as in SE: `MARTIAN.EXE` runs `game.exe` (`SRC_M/main.c:main`); GAME.EXE runs `martian.exe` with no character (`SRC/main.c:main`) and `martian.exe !` for the end (`SRC/cutscene.c:GameEnd`) |
| Compiler | Turbo C 2.0 (`SRC/MAKEFILE`) | Turbo C++ 1.00; the run-time library has 1.01's heap and `findfirst` modules added (from SE FINDINGS.md "Build") | Turbo C++ 1.00 for the game, 1.01 for Origin's library C files; `CM.LIB` unmodified (FINDINGS.md "Executables and build") |
| Game modules | 19 C game modules (`SRC/u6.lnk`) | U6's 19, in U6's order (`SRC/modules.txt`; ENGINE_EVOLUTION.md 1.2) | 37 C game modules; SE's `objcmd.c` split into `objcmd.c`, `objtype.c`, `use.c`, `useact1-3.c` and `cutscene.c`; new modules for the dream and the machinery (`SRC/modules.txt`) |
| Overlays | none (from U6 ENGINE.md section 13) | none (from SE ENGINE.md section 13) | 17 modules, 66,603 bytes, Borland's VROOMM (`SRC/modules.txt`; section 14) |
| Far data | `monsdata.c` and `msgs.c` compiled in the huge model, one far segment each (`SRC/MAKEFILE`) | the same, with class FAR_DATA (from SE FINDINGS.md "Build") | assembly: `SRC/MSGS.ASM` and `SRC/MONSDATA.ASM`, one paragraph-aligned segment each; `use.c`'s two tables are C |
| Size | not compared here | GAME.EXE 270,016 bytes (from FINDINGS.md "Executables and build") | GAME.EXE 341,712 bytes, 511 resident and 158 overlaid functions (from FINDINGS.md "Executables and build") |

All three GAME.EXEs are medium model with pascal calling (`-p`) for the game code.

### Libraries, memory and files

| Subject | Ultima VI | Savage Empire | Martian Dreams |
|---|---|---|---|
| Library | the OSI library only: file layer, LZW, mouse, timer, speaker sound (`SRC/OSILIB/`) | a new shared library for both programs: EMS and conventional heaps, `.lzc` libraries, MIDI music, the timer (`SRC_S/LIB/`, `SRC_S/music.c`) | SE's library, a little later: EMS heap compaction (`SRC/LIB/EMSNEXT.ASM`, `SRC/LIB/emsmerge.c`) and LZC split into `LZC.C`, `LZCTYPE.C`, `LZCLOAD.C` (`SRC/LIB/`) |
| Allocation | a bump allocator that never frees, no EMS (`SRC/main.c:__MemAlloc`) | `MEM_alloc` over two heaps; GAME.EXE puts only the songs in EMS (`SRC_S/LIB/MEMORY.C`; from SE ENGINE.md section 13) | the same two heaps; `MEM_free` compacts the EMS heap and `MEM_alloc` sets up the conventional heap if needed (`SRC/LIB/MEMORY.C`) |
| Near data | uninitialised game data ends near DS ECCA (from ENGINE_EVOLUTION.md 1.2) | near DS EEB2 (from ENGINE_EVOLUTION.md 1.2) | near DS F24E (from ENGINE_EVOLUTION.md 1.2); the graphics driver still gets all the memory left (`SRC/main.c:InitGraphicsData`) |
| Data files | separate files, LZW-compressed when needed (`SRC/main.c:LoadFile`, `SRC/OSILIB/INFLATE.ASM`) | `.lzc` libraries of entries (`SRC_S/LIB/LZC.C`) | `.lzc` libraries, loaded by entry type (`SRC/LIB/LZCTYPE.C`) |
| Graphics driver | one file per adapter, `U6MCGA.DRV` and the others (`SRC/gfx.c:InitGraphicsDriver`) | an entry of `system.lzc` (`SRC/gfx.c:InitGraphicsDriver`) | an entry of `system.lzc`, as in SE (`SRC/gfx.c:InitGraphicsDriver`) |
| Floppy disks | eight logical disks, found by `u6.<n>` files (`SRC/disk.c:DISK_confirm`) | three floppies, eight logical disks (`SRC/disk.c:DISK_confirm`) | none: `DISK_confirm` is gone and an empty function is left (`SRC/disk.c:DISK_Unused`) |
| Random numbers | multiplier 65539, seeded once from 12 bits of the time (from U6 ENGINE.md section 14) | the same generator; U6's time-seed routine is gone, `main` seeds from `gettime` and throws that many numbers away (from SE ENGINE.md section 14) | the same as SE (`SRC/OSILIB/RAND.ASM`; section 15) |
| Sound | PC speaker effects and six music drivers; a song lives in the conversation buffer (from U6 ENGINE.md section 8) | MIDI through `strax.drv`, 18 songs in EMS, 34 effects (from SE ENGINE.md section 8) | MIDI through `strax.drv`, 16 songs in EMS, 56 effects, looping machine sounds (`SRC/sound.c:MUS_InitDriver`, `MUS_LoadSongs`; section 8) |

None of the three has copy protection code (U6 ENGINE.md section 15, SE ENGINE.md section
15, section 16 here).

### World and objects

| Subject | Ultima VI | Savage Empire | Martian Dreams |
|---|---|---|---|
| Coordinates | masked with `MapCoordMask`, 0x3ff on the surface, 0xff underground (`SRC/map.c:MAP_BuildArea`) | the same (`SRC/map.c:MAP_BuildArea`) | the same mask, but the 40x40 area may cross the map's edge (`AreaFirstCol`, `SRC/map.c:MAP_BuildArea`) and differences go through `SRC/map.c:WrapDelta` and `MapDistance`; the wrap spellings occur 90 times in SE's C and 506 times in MD's (from ENGINE_EVOLUTION.md 1.5) |
| Levels | 0 surface, 1-4 underworld, 5 the gargoyle land (from U6 ENGINE.md section 5) | the surface and 5 underground levels (from SE ENGINE.md section 5) | 0-5 with 2 and 3 also the dream, plus the pseudo-level 6, "nowhere" (MECHANICS.md "Levels (MapZ)") |
| Temporary monster slots | 0xe0-0xff (`SRC/object.c:OBJ_PurgeFarLocals`) | 0xc0-0xff (`SRC/object.c:OBJ_PurgeFarLocals`) | 0xc0-0xff, as in SE (`SRC/object.c:OBJ_PurgeFarLocals`) |
| Creatures of several squares | made of several objects with a head (`SRC/object.c:OBJ_getHead`, `OBJ_MoveCreatureParts`) | the same (`SRC/object.c:OBJ_getHead`, `OBJ_MoveCreatureParts`) | gone; double tiles found by `FindLoc`'s four cursors (`SRC/object.c:FindLoc`), and linked worms whose parts hold the head's number (FINDINGS.md "What was removed") |
| Story state in the engine | `TalkFlags[...]` read or written 11 times in the C (from ENGINE_EVOLUTION.md 1.5) | 58 times (from ENGINE_EVOLUTION.md 1.5) | 327 times, in 24 files (from ENGINE_EVOLUTION.md 1.5); the machines' power and the canals are talk flags (FINDINGS.md "Machinery") |

The same in all three: the object record (position word, type and frame, status, quality,
quantity), the `objblkXY` area files, the `chunks` and `map` files, the schedules and the
11x11 view inside a 40x40 area (ENGINE_EVOLUTION.md 1.4; section 5).

### Rendering and input

| Subject | Ultima VI | Savage Empire | Martian Dreams |
|---|---|---|---|
| Light on a square | the lights reaching it are added (`SRC/visible.c:VIS_FloodFill`) | added (`SRC/visible.c:VIS_FloodFill`); a light tile spreads (2 x level) - 1 squares (`SRC/visible.c:VIS_UpdateView`) | the brightest one is kept (`SRC/visible.c:VIS_FloodFill`); a light tile spreads level + 1 squares (`SRC/visible.c:VIS_UpdateView`) |
| Darkness tile | 0x1bc (`SRC/tile.h:TIL_DARKNESS`, `SRC/gfx.c:RedrawForeground`) | 0x1bc (`SRC/gfx.c:RedrawForeground`) | 0x10c (`SRC/gfx.c:RedrawForeground`) |
| Portrait background | none: the portrait is drawn alone (`SRC/gfx.c:DrawPortrait`) | by place and time of day, from `bkgrnd.lzc` (`SRC/gfx.c:PortraitBg`) | by NPC, from a table (`SRC/gfx.c:PortraitBgs`, `DrawPortrait`) |
| Command codes from 0x81 | Attack, Cast, Talk, Look, Get, Drop, Move, Use, Rest, Combat (`SRC/cmd.h`) | Move, Get, Drop, Use, Talk, Look, Attack, Rest, Combat (`SRC/gameloop.c:CommandNames`) | Attack, Talk, Look, Get, Drop, Move, Use, Combat, then "REST" with no case in `GameLoop` and a dead "CAST" (`SRC/gameloop.c:CommandNames`) |
| View rotation | none | none | `ViewRotation` turns the direction keys and pointer, not the drawing (FINDINGS.md "The map") |

### Conversation, A.I. and the saved game

| Subject | Ultima VI | Savage Empire | Martian Dreams |
|---|---|---|---|
| Interpreter | `talkdr.c`, 8 flags per NPC, opcodes with karma and item selection (`SRC/talkdr.c`) | U6's, without those three opcodes, with `OP_EVENT` and 16 flags per NPC (`SRC/talkdr.c`, header) | SE's, 99% the same code by the similarity measure, now an overlay (from ENGINE_EVOLUTION.md 1.3; FINDINGS.md "Talk") |
| Scripted events | none | `TALK_Event` in `SRC/talkdr.c` | `TALK_Event` moved to `SRC/talk.c`, 31 events |
| Scripts on disk | `converse.a` and `converse.b` (`SRC/gfx.c:LoadConversation`) | `talk.lzc` (`SRC/gfx.c:LoadConversation`) | `talk.lzc`, by a conversation number per NPC (`SRC/gfx.c:LoadConversation`) |
| A.I. modes | 33 case labels in the dispatcher (`SRC/npctrack.c:NPC_TakeTurn`) | 28 (`SRC/npctrack.c:NPC_TakeTurn`) | 45: worms, the sand creature, the oxium thief, the coal workers, the dream's creatures (`SRC/npctrack.c:NPC_TakeTurn`; `SRC/dreamobj.c:AI_SeekSeed`) |
| Game state block | karma, wind, spell timers, moonstones, the powder keg (`SRC/gamestat.c`) | U6's fields still there (`SRC/gamestat.c`) | those removed; talents, the player's sex, the dream's stage and wake date, `AvatarNotSolid` added (`SRC/gamestat.c`) |
| Actor tables in the save | `MovePts` written once (`SRC/console.c:GAME_Save`) | adds the second byte of talk flags and writes `MovePts` twice (`SRC/console.c:GAME_Save`) | the same as SE (`SRC/console.c:GAME_Save`; open question 7 in section 19) |

### What this shows

**(inferred)** The layers that know nothing about a particular game changed least: the
conversation interpreter, the object and map formats, the random number generator. SE
replaced the library under them (EMS, `.lzc`, MIDI) but kept U6's module layout. MD kept
SE's library and data formats and reorganised the modules, mostly along the line between
code that runs every turn and code that can be overlaid. ENGINE_EVOLUTION.md argues this at
length, with figures for how much code carried over at each step.

---

## 19. Open questions and disagreements

| # | Question | Evidence |
|---|---|---|
| 1 | MECHANICS.md says "Save the game and continue" after a full disk "saves nothing", because the end of turn tests 'R' and 'G'. But `OBJ_WriteBlockFile` turns 'S' into 'G' after renaming the pending `.tmp` files, so a save does run when the disk fills while an area block is written; only a short write elsewhere leaves 'S' unhandled. FINDINGS.md "Bugs" does not list either reading. | MECHANICS.md lines 818-819; `object.c` lines 1670-1710; `gameloop.c` around line 1814; section 9 |
| 2 | `FileErrorHandler` tests `key` after the "disk full" branch, which never sets it. Whether the failed write is retried is undefined in the source. | `main.c` lines 316-343 |
| 3 | `TimerDelay`'s comment says the counter counts 1193182 steps a second, but its C callers say "2383 per millisecond", about twice that. In mode 3 the 8253 counts down by two, which would explain the C comment **(outside knowledge)**; the real length of each wait is not settled in the repository. | `LIB/PIT.ASM` comment before `TimerDelay`; `rest.c` line 43, `map.c`, `combat.c` line 202 |
| 4 | The two programs read `config.md` differently: `T` is Tandy adapter 2 in GAME.EXE but 3 in MARTIAN.EXE; `P` picks sound card 3 in GAME.EXE but turns music off in MARTIAN.EXE. Whether the setup program ever writes these letters is not shown. | `main.c` `cfg_parse`; `SRC_M/main.c` `ParseConfig` |
| 5 | CGA and Hercules have scan-line tables and a driver mapping, but no configuration letter reaches them. | `main.c` `main`, `cfg_parse`; `gfx.c` `InitGraphicsDriver` |
| 6 | MARTIAN.EXE writes 62h of the 64h bytes of the state block, so `DreamStage` (the last word) keeps whatever the file held. | `SRC_M/OBJHDR.ASM`; MAP.md "MARTIAN.EXE" |
| 7 | `GAME_Save` writes the 100h bytes of `MovePts` twice and `GAME_Load` reads them twice, so the save holds a dead copy. Whether a slot for another table was meant there is not known. | `console.c` lines 642-643 and 788-789 |
| 8 | `object.c` keeps the name `savegame\objblkaa.bak` and sets its letters, but its own comment says ".bak is never used": a leftover of a backup scheme **(inferred)**. | `object.c` lines 300 and 2128 |
| 9 | How fast the idle animations run depends on the CPU and the graphics driver, whose code is not in the repository; the game code has no throttle. | `console.c` `CON_prompt`; `gameloop.c` `DisplayTick`; MAP.md "Data files" |
| 10 | The overlay buffer size is not set by any source, and the `.VGA` tile files are named by no source; both depend on code outside the repository (`OVERLAY.LIB`, the drivers). | `SRC/modules.txt`; MAP.md "Data files" |
| 11 | The uses of `ScratchBuf` overlap by design. A case where two of them are live at once (for example a path search during a conversation) would corrupt one; none was found, but the sources were not searched for it exhaustively. | section 4 |
| 12 | `PTH_FindPath` computes `y = WrapDelta(x - area_y)`, marked `/*sic*/`: the y offset of the path area comes from x. Its effect on pathing near the map edge is not described. | `npctrack.c` C_170D_1C4B; FINDINGS.md "Bugs" |
| 13 | `CpuSpeed` is measured at start-up and never used (`OSI_delay_init` and `OSI_delay` are not called). | `OSILIB/LOW.ASM`, `OSILIB/DELAY.ASM` |
| 14 | `LIB/LZCTYPE.C` calls `lzcLoader40` or `lzcLoader80` for entries of type 40h or 80h; its comment says the program sets them, but no source does, so such an entry would call a null pointer. Presumably no shipped file has those types **(inferred)**. | `LIB/LZCTYPE.C` lines 34-64 |
