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

## Not fixed

Changes that are not corrections of a fault are left out, even where another engine makes them:

- ScummVM's Nuvie lets the farm tools (hoe, scythe, pitchfork, rake, shovel, pick) be readied and
  gives them damage in combat (its `scripts/md/init.lua` and `combat.lua`). In the original they
  are in none of the equipment tables (`SRC/objtype.c`, `STAT_GetEquipSlot`) and none of the weapon
  tables (`WeaponTypes`, `WeaponDamages`): they were never weapons. That is Nuvie's only deliberate
  change for Martian Dreams found; its dreamstuff (`usecode.lua`, use_dreamstuff) moves the thing
  into the holder without a check, as the original does.
