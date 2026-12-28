# Fixes of the original game's faults

The native port can correct faults of the original program. Every fix is **off by default**.
Off, the port plays exactly as DOS does, which is what the replay tests prove. A player turns
them on:

    md --fixes all                 # this session
    md --fixes list                # what each one does

or for good, `fixes=all` in `mdport.cfg` in the home folder, or the settings screen's (F11)
**Fixes** tab. A list of names turns on only those; `-name` turns one off; `none` turns them all
off. The machinery (parsing, the settings tabs, a recording's list) is the shared runtime's, as in
Ultima VI's and Savage Empire's ports.

Each fix is a few lines of `SRC/` under `#ifndef __TURBOC__`, guarded by `MD_FIX(FIX_...)`
(`SRC/mdport.h`), and registered in `port/sys/fixes.h` and `fixes.c`. The DOS builds never see a
fix, so the gate and the replay build are unchanged.

## What turning them on changes

| Name | Finding | The original | With the fix |
|---|---|---|---|
| `dreamstuff` | MD-001 (CR-004) | Dreamstuff (type 14Bh) used in a full pack imagines what it holds ("You imagine an M60 machine gun") and puts it in the pack. A pack with 16 items, the dreamstuff among them, refuses it (`SRC/useact2.c`, UseDreamstuff; `InsertObj`'s result is not checked). The thing stays in the dreamstuff, which is deleted with it: the M60 that the hoard gives once, and that the dream needs against Raxachk, is gone. | What the pack refuses falls at the feet of whoever carries the dreamstuff. |
| `hazard-1hp` | MD-002 (CR-008) | The traps (object 1CFh: fire, frost, fire bomb, fragmentation bomb, steam jet, heat ray, freeze ray, acid) do `OSI_rand(1, HP - 2)` damage, meant to leave the victim 1 HP. The guard before it tests NPC 0's hit points instead of the victim's (`SRC/gameloop.c`, TerrainDamage), so a victim at 1 HP gets `OSI_rand(1, -1)`: the bounds are compared unsigned and swapped, the draw goes up to FFFFh, and about half the draws kill. | A victim with less than 2 HP takes nothing from the trap, as the guard meant. |
| `container-spill` | MD-003 (CR-002, CR-003) | A container that is deleted spills what it holds: onto its square when it lies on the map, into its owner otherwise (`SRC/object.c`, DeleteObj). The loop walks the contents with `FindInv`/`NextInv`, whose one cursor the things it calls move: `MoveObj` of a filled bag leaves it on a map object, which ends the loop, and `InsertObj` walks the owner's inventory, leaving it at the end. What comes after is not spilled: it stays linked as the contents of the freed slot, out of the world, and becomes the contents of whatever takes the slot next. A body holding a filled bag, deleted when the party walks away from it (local objects), loses everything after the bag; a carried container that is deleted keeps only its first item. What the owner refuses (16 items, too heavy) is lost the same way. | Everything is spilled. What the owner refuses falls on the map where the owner is. (The canal worm's own loop, which swallows a body's contents, is left as it is.) |
| `dismiss-active` | MD-004 (CR-015; SE-006, U6 CR-017) | Dismissing a companion during combat leaves the index of the member whose turn it is (`Active`) where it was (`SRC/talk.c`, LeaveParty): it then points at the next member, or past the party, where the game takes the party for one in a vehicle (`IN_VEHICLE`): prompts with no name, and a `join` refused. LEAVEPARTY is in the scripts of Spector, Dibbs and Sherman. | The member whose turn it is keeps it. |
| `cable-shock` | MD-005 (FINDINGS, useact1.c) | When the Avatar replaces the power cable without rubber gloves, Spector is told with his talk flag 4 set and afterwards the game does `TalkFlags[2] &= 4` (`SRC/useact1.c`, UseReplaceCable) where `&= ~4` was meant: every other flag of his is wiped (flag 8, shocked before; the flags of the stolen phlogistonite and of meeting him) and flag 4 stays. | Only flag 4 is cleared. |
| `shop-wrap` | MD-006 (CR-007) | A number typed in a conversation wraps at 16 bits (`SRC/objcmd.c`, ParseNumberInput), a value a script computes is cut to 16 bits when stored (`SRC/talkdr.c`, LET), and TAKEOBJ/GIVEOBJ pack the count into the quantity byte of quality << 8 \| quantity: a price of 65550 oxium is 14, a price of 256 or more looks for oxium of another quality and takes nothing, and more than 255 objects come as a few of another quality. Every sale block of the scripts works this way. | Typed numbers saturate at 32767, and a value a script stores at 65535 (a variable reads back unsigned, so everything DOS keeps whole stays as it is): a huge price is not affordable; counts above 255 are taken and given in amounts of at most 255 (a negative count does nothing). |
| `dream-date` | MD-007 (CR-017) | Waking from a dream sets the date to `WakeDay`/`WakeMonth`/`WakeYear` (`SRC/dream.c`, DreamWakeUp), which only DreamSleep sets: after the cliff dream (DreamEnter, the dream machine at quality 3 or a dream lever) the calendar goes back to the last DreamSleep's date, or to 0/0/0. Plant growth and day-dependent schedules and talk then see that date. | DreamEnter sets the wake date as DreamSleep does: the next morning. |
| `full-object-table` | MD-008 (CR-019; SE-008, U6 CR-007) | When the areas being loaded do not fit in the object table (2,815 objects), the rest of the area is dropped (`SRC/object.c`, `__ObjectsDeserialize`), and the next unload or save writes the areas without it. | The objects that do not fit stay in the area's file and are written back with it (cut before a whole object, never between a container and its contents). They are not in the world while the table is that full. |
| `archer-ammo` | MD-009 (SE-007, U6 CR-013) | An actor under the A.I. (a companion in a combat mode other than CMND, a foe) picks its weapon without looking at ammunition (`SRC/combat.c`: `__PickWeapon`, and `COMBAT_PickRangedWeapon` in RANGE). A gun or sling without its rounds, or an empty sprayer or ray gun, is still chosen if it is the best, and `__TryHit` does nothing with it: the turn is lost, every turn. | Such a weapon is passed over (`EnhCanFire`: `__TryHit`'s own tests) and the next best is used, bare hands at the last. In RANGE with none left, the game's own "Spector has no ranged weapons!" says so. The bow is left alone: `__TryHit` lets the A.I. shoot it without arrows. |

## A save that hangs, corrected in the port with the fixes on or off

What `container-spill`'s fault leaves behind can stop the game later. Writing an area,
`__ObjSerialize` (`SRC/object.c`) looks back through the block for each contained thing's container,
with nothing to end the search. If that container is a freed slot that no object of the block has
taken since, the search leaves the block and goes round the segment for ever: the save, or walking
on to another area, hangs. Savage Empire has the same fault (its SE-012).

DOS's behaviour there is no use to anyone, and in the port the search read outside the buffer, so it
now ends at the block's start whatever the fixes. A thing whose container is not there is saved in
the object of the map it follows (`HoldOrphan`; the log says so), or in the inventory if that is a
person or creature. A search that DOS ends, on another object in the freed slot, ends as in DOS: the
session `container-spill` is unchanged. The fix prevents most of these; the canal worm's loop, and a
filled bag inside something that is not a container, still leave some. `rp.py port-orphans` checks
the save; there is no recording of it, since DOS does not get to the end.

## How each is tested

Every fix has a session in `tests/replay/sessions.toml` (its `fix`) that reaches the fault in DOS
(DOSBox-X, the replay build) from a saved game set up with `tools/md/mdsave.py`. `rp.py suite`
then checks, for each session:

- fixes off: the port identical to DOS;
- with the session's own fix, and with `--fixes all`: the run differs from DOS, which is how the
  session shows the fault;
- the sessions with no `fix`: identical to DOS with `--fixes all` too, so no fix acts where it
  should not.

| Session | Shows |
|---|---|
| `dreamstuff` | The Avatar with the pocketwatch, dreamstuff holding an M60 and 14 weapons uses the dreamstuff and saves. DOS's saved game has no M60 anywhere; with the fix it lies at 417,628,0, the Avatar's square. |
| `hazard-1hp` | An acid trap under Spector, at 1 HP; the party passes. DOS: "Acid! Spector falls!" on the first turn. With the fix he lives on at 1 HP (Nellie, who steps onto the trap later, is left at 2 HP of 52, as the trap means). |
| `container-spill` | A local body at 419,628 holds a bag (holding 41h), then 42h and 43h. The party teleports 63 squares east (a debug key) and saves. DOS's saved game: the bag at 419,628, and 42h and 43h saved as the contents of an unrelated object (type 198h at 489,609). With the fix all of them lie at 419,628. |
| `dismiss-active` | Spector and Nellie in CMND mode. Combat; on Nellie's turn she talks to Spector and says "wait" (his script's LEAVEPARTY, then a JOIN). DOS: the following prompts have no name, and Spector is out of the party (his JOIN refused: the party "is in a vehicle"). With the fix: "Nellie Bly>" keeps the turn, and Spector is back, last. |
| `cable-shock` | Pliers, a cable spool and a power cable in the Avatar's inventory, the cable fault set (TalkFlags[0x73] & 4). The Avatar replaces the cable twice. DOS: both times Spector gives his first speech ("If you use rubber gloves...") and a pair of gloves. With the fix the second time: "You really are a glutton for punishment." |
| `shop-wrap` | At Calamity Jane's post with 750 oxium: brown berries, 1311 sets, then 13 sets. DOS: "She takes 14 oxium rocks from you and gives you 26220 brown berries" (108 of quality 66h), then "650 ... 260" taking nothing and giving 4 of quality 1. With the fix: "You can't afford 26220 berries", then 650 oxium for 255 + 5 berries. |
| `dream-date` | A dream lever (quantity 3) by the party and a wake trigger in the cliff dream. Enter, step on the trigger, "You wake up.", save. DOS: the date is 0/0/0 (it was 6/1/1895). With the fix: 7/1/1895. |
| `full-object-table` | 1,560 objects filled into OBJBLKDE (2,031 then) and 900 into OBJBLKCE (1,149); the start window loads CE, DE, CF and DF. The game's save: in DOS DE holds 1,666 and CF and DF nothing (they held 102 and 121). With the fix 2,031, 102 and 121 (366, 101 and 121 objects kept aside, the port's log says). |
| `full-object-table-seen` | The same fill, the party at 390,640 (the window holds the four areas), a debug teleport away to 658,565 (the areas written back) and back to 432,675, where only DE and DF load. DOS: bare ground. With the fix: DF's dead trees and haystack. |
| `archer-ammo` | Spector in RANGE mode with a rifle and no rounds, Nellie in ASSAULT with an empty revolver and a hatchet, and three jumping beans. DOS: Spector says and does nothing. With the fix he "has no ranged weapons!", and Nellie has the hatchet to use. |

## Enhancements

Changes to what the original does by design, not corrections of a fault. Each is **off by default**
and apart from the fixes: `--fixes all` does not turn them on.

    md --enhance all               # this session
    md --enhance get-list,look-tile
    md --enhance list              # what each one does

or `enhance=` in `mdport.cfg`, or the settings screen's **Enhance** tab. They have Ultima VI's names
and do what its port's do, by this game's rules. The code is `SRC/objcmd.c`'s `Enh...` functions and
`PartyAdvance` (`SRC/npctrack.c`), under `#ifndef __TURBOC__` and `MD_FIX(ENH_...)` as the fixes are.

| Name | The original | With it |
|---|---|---|
| `get-list` | Get takes the top thing of a place; the others are reached only by taking or moving it. | On a place with several things the arrow keys step through them, each on a line of its own; Enter or space takes the one shown, Esc none. What nobody can take (a cannon) is listed only when there is nothing else, so what lies on it is got at once. Only where Get can reach. |
| `look-tile` | Look names the top thing. | It also lists all that is there, top first: "Here: 20 pistol rounds, knives (2x) and a shovel." |
| `grouped-finds` | A search names each thing: "a knife, a knife, 5 rifle rounds, a hatchet and a knife". | "knives (3x), 5 rifle rounds and a hatchet". For a body that is got, too. |
| `get-to-bag` | Get puts a thing in the inventory, also while the view shows an open bag. | It goes into that bag, a stack into its like. What the bag cannot hold (Move's rules: containers, 16 things) goes to the inventory; a lit light goes to a hand. |
| `bump-doors` | A closed door blocks the way until it is used. | A straight step into it opens it, and the next goes through. Only those opened by hand (0xDE, 0x98, 0x1A5, 0xB5), never closing one. A locked one says so: the game has no keys. |
| `click-use` | Clicking a thing in the inventory (or Enter on it) readies it, and what has no place to be worn or held "Can't be readied!" | Such a thing goes to the Use command if that has anything for it: a berry is eaten, a cable spool asks for pliers. What can be readied is readied, a torch too. Only at the player's own prompt, not in a conversation. (`SRC/console.c`, CON_getch; Savage Empire's name.) |

Not taken over from Ultima VI: `choose-get`, which `get-list` does better; `click-keys` and
`moonstone-guard`, since Martian Dreams has no keys and no moonstones.

A recording keeps the names of the fixes and enhancements it was played with, and a replay turns
them on by itself. So what a name does must never change: new behaviour gets a new name.

Each has a session of its name in `tests/replay/sessions.toml` (its `enhance`), whose keys are
recorded twice: in DOS (`NAME.rec`), and in the port with the enhancement on (`NAME-on.rec`,
`rp.py port-record`; DOS cannot replay it), each with a golden. `rp.py verify` checks that

- with it off, and with `--fixes all`, the port is identical to DOS;
- DOS's recording with it on differs, so the session does reach it;
- the port's own recording replays identical to its golden: the enhancement still does the same.

## Videos

`tools/md/fixvideos.py` films each fix's session in the port, the fix off on the left and on to the
right, with the music (the left run in the left channel): `build/videos/MD-NNN-name.mp4`. It needs
ffmpeg and ffprobe. `dream-date` has no video, since no screen shows the date. `full-object-table`'s video uses
`full-object-table-seen`, as the plain session's difference is only in the saved files.

## Not fixed

Changes that are not corrections of a fault are left out, even where another engine makes them:

- ScummVM's Nuvie lets the farm tools (hoe, scythe, pitchfork, rake, shovel, pick) be readied and
  gives them damage in combat (its `scripts/md/init.lua` and `combat.lua`). In the original they
  are in none of the equipment tables (`SRC/objtype.c`, `STAT_GetEquipSlot`) and none of the weapon
  tables (`WeaponTypes`, `WeaponDamages`): they were never weapons. That is Nuvie's only deliberate
  change for Martian Dreams found; its dreamstuff (`usecode.lua`, use_dreamstuff) moves the thing
  into the holder without a check, as the original does.

Faults that normal play cannot reach are left as they are in the port too:

- `Talents` has 16 entries (`SRC/gamestat.c`), and the party list (`SRC/status.c`, STAT_ShowParty),
  the reach of a use or a get and the other `Talents[Party[Active]]` tests index it with the NPC's
  number. Only NPCs 2-6 ever join, so it stays in bounds; a party member from NPC 16 up (a saved game
  edited with `mdsave.py party`) reads past the block: DOS reads `Sfx` there, the port other memory,
  and the party list's talent marks differ (found while the shop-wrap session was written).
