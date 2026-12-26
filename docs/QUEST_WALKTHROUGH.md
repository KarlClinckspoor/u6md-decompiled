# The quest, from the ending back

What Martian Dreams needs done to finish it: items, conversations, triggers. Traced from the
conversation scripts, the engine's code (`MECHANICS.md`) and the starting object files, then checked
by playing it: every step below was done in the replay in `build/quest-replay/` (its notes are in
`JOURNEY_NOTES.md` there), unless the step says otherwise. That replay teleports between
places, so the ways there were mostly not walked.

Coordinates are map tiles (x, y, level): level 0 is the surface, 1, 4 and 5 are underground, 2 is
the dream world, 3 is Raxachk's dream. **[H]** (hard): the game enforces it. **[S]** (story): only
a clue, or the order the story means. Words in `code` are what to say; flags are NPC:flag.

## 1. The ending

Talk to Carnegie at (157, 189, 4), in the mine under Olympus Mons, with **three barrels of
phlogistonite** (0xEF) in the party and Raxachk shot (70:3) **[H]**. He takes the barrels one by
one; the third runs event 9, the ending.

- **Nothing else is tested there.** His script does not ask whether he got his iron ore, for
  instance. Finishing without the steps marked [S] was not tried.
- Never kill Legrande (59) or Nathaniel (54): either death sets the murder flag (59:1), and Carnegie
  and others then refuse to talk.
- The barrels are heavy. The replay gave one to Chsheket.

## 2. Raxachk's end [H]

Cut scene 9 makes the three barrels, two squares west of the dreamer's body: at (913, 673-675, 0)
when the dream machine of Argyre was used. It plays when a shot of the **M60** (0x139) hits Raxachk
in the dream, at (121, 22, 3). Backwards from there:

1. **The M60** lies in Raxachk's hoard, (121, 25, 3).
2. **The hoard's door**, (122, 26, 3), opens with a switch in the wall at (120, 26, 3). The switch
   could only be picked out after eating the third kind of berry, which shows things through walls.
3. **The berries** lie in the dreamstuff at (138, 24, 3) and (110, 19, 3).
4. **Three combats** for Raxachk's entertainment. He offers them for `job`, `plans`, `phlo`, `give`,
   `ente`, `y`:

| Combat | What worked |
|---|---|
| Jumping beans | A machete from the dreamstuff |
| Ammonoids, in the cave by (122, 12, 3) | Fight them one at a time in a narrow passage. Won twice by hand without the elephant gun, holding (122, 234, 3) and (123, 239, 3), from a save with the dreamer healed to 144 hit points. The replay used the gun instead, fetched from the maw's arena with a teleport: a player cannot, since that arena opens only once this combat is won |
| The giant maw | Shoot it while it is still buried (below). The replay did it the hard way: the tentacles first, then the maw from five squares away. A defeat only sends the dreamer back |

   **The maw, buried.** It wakes, and brings up its 10 to 30 tentacles, only when the dreamer stands
   next to it: x 133-136, y 21-24. Stay out of that square, and it never fights back.

   1. The elephant gun is in the dreamstuff at (135, 25, 3): take it from (135, 26) or (136, 25). Its
      rounds come from the first combat's dreamstuff.
   2. The third kind of berry is in the dreamstuff at (138, 24, 3): take it from (139, 24) or (139, 25).
   3. From (130, 23), eat the berries: the maw shows as an outline. Shoot at (135, 23), five squares
      east. Shots hit without the berries too, but step 4 needs them.
   4. When critical it flees, still buried and harmless, where an awake maw stays put. Follow the
      outline and finish it, aiming at its lower right square. It stopped by the east wall, at (138, 23).

   Tested in the port from an edited save (the dreamer put at (130, 23) with the gun, rounds and the
   third talent): one fight followed to the kill, 13 shots and no hit points lost. The walk in steps
   1 and 2 follows from the wake-up rule (`COMBAT_AI_HiddenInSand`, `COMBAT_RangeToObj`).

   A published walkthrough agrees with this order of combats, and also takes the gun and the berries
   without waking the maw, by the reach that the second combat's berries give.

5. **Nosfentor**, the Shadowlord of Cowardice: say `test`. His corridor repeats, and lets the dreamer
   through only at 4 hit points or fewer.
6. **Astaroth**: say `test`. Use the elixir from the dreamstuff at (27, 19, 3) on the wounded
   Martian Tarpch, (22, 14, 3).
7. **Faulinei**, the Shadowlord of Falsehood: say `test`. Tell the false Spector, Shartek at
   (44, 16, 3), that he is a `liar`. The way on is at (59, 17, 3). The clue, from a published
   walkthrough: the false one has a Martian's reflection in the mirror.

## 3. Into Raxachk's dream [H]

Sit in the dream machine of Argyre, (915, 675, 0), and have another member use its panel at
(917, 673, 0) with **setting 3**. Setting 3 works only once the real Rasputin has been met (70:0): say `name` to
him in Argyre, near (916, 645, 0). He is there, in place of the possessed one, after **cut scene
8**. Before it, the replay had Segal say what he makes of the metal bodies (51:3) **[S]**.

### Cut scene 8: Chsheket's human skin

The rubber sprayer is at (73, 58, 4), its panel at (76, 58, 4) **[H]**:

1. Chsheket, in her metal body, stands under the sprayer.
2. Rubber: a crate at (77, 59, 4).
3. Flesh colour: Sarah Bernhardt, near (700, 470, 0), tells of cosmetics (`cosm`, `berr`). Bring
   her rouge berries from (877, 631, 0) and she makes a jar of pigment.
4. Another member uses the panel.

### The sea gate of Argyre [S]

The way in by water. The replay teleported in Argyre, so it did not need the door, but opened it:

1. The clue: look at the broken strap at the 1893 capsule, (579, 634, 0). It is there once the canals
   run (cut scene 7).
2. A microscope from the laboratory at Hellas, (210, 620, 0).
3. Roosevelt, `clue`, `y`: he takes both and knows the culprit (56:2).
4. Peary, `ball`, then Carnegie, `cannonball`, `y`: steel cannonballs.
5. The cannon barge at (999, 531, 0) sails to the gate at (937, 651, 0). Two shots open it (65:2).
   It lies in mid-canal, but its lever is set east: once the canals run and someone is near, it sails
   to the canal's end by itself. Board it there, from (1008, 532, 0).

## 4. Chsheket's metal body [H]

Cut scene 12: the metal woman, with a heartstone, on the seat of a dream machine that works. Chsheket
moves into her and joins.

1. **The metal woman** (0x11F) is in the polar lab, by (122, 21, 4).
2. **The heartstone** (0x1AA): the robot Cutter, by (133, 27, 4), makes it from an azurite
   (`fashion`). He first needs radium, which a broken robot there still holds.
3. **The azurite** (0x1A9) is Hearst's, (659, 470, 0). He wants a photograph for it.
4. **The photograph**: the camera is at (613, 474, 0), with an ambush beside it. Melies, awake in
   Elysium at (298, 404, 0), develops its plate (`plate`, `developed`, `y`).

## 5. The iron ore [S]

Carnegie wants ore for the great cannon: `iron`, once it stands by him (58:2). The ending does not
test it.

1. **The drill:** a crate at (194, 470, 0) and a drill cart at (194, 468, 0), in the workshop of
   Syrtis Major. Put them together with the wrench.
2. **The mine:** in at (203, 465, 0), out at (195, 113, 1). The rail car is at (203, 474, 0).
3. **The turntable:** its switch at (196, 100, 1) is loose. Fasten it with the wrench.
4. **The vein** is at (202, 97, 1). Drill, and shovel seven loads into the car.
5. **The big barge of Hellas**, the one with rails on its deck, carries the car from Syrtis Major to
   the Olympus dock at (635, 513, 0). The drawbridge of Hellas must be retracted first: lever at
   (170, 633, 0).
6. **The mine of Olympus Mons:** in at (635, 497, 0), out at (179, 226, 4). Its turntable is at
   (179, 195, 4), with another loose switch at (180, 196, 4). Then west to (164, 195, 4).

Sail by day: the nights are cold enough to kill.

## 6. The canals [H for sailing]

1. **Cut scene 7:** the main valve at (18, 44, 4) starts the canals. It needs the water pressure of
   cut scene 6.
2. **Cut scene 6:** the control panel at (958, 265, 0) turns the lenses on the ice. It asks for the
   alignment of the sun: enter the time on the clock. All three towers must work:

| Tower | What is wrong | The cure |
|---|---|---|
| Middle, (669, 278, 0) | The lens is broken | Take it to Tiffany in Elysium, (284, 398, 0), and tell him `broken`, `y` |
| Western, (283, 275, 0) | The tracking motor is broken | Edison repairs it, (707, 462, 0) |
| Eastern, (958, 262, 0) | Overgrown with vines | A spray gun from Elysium, weed killer from Argyre |

Tiffany and Melies can only help once they are awake.

## 7. Waking the dreamers: cut scene 10 [H]

Tekapesh, near (309, 393, 0) in Elysium, gives the humans their bodies back when all of this is done:

1. **All eight prisoners are free** in the dream (32:4):

| Prisoner | Machine | What frees them |
|---|---|---|
| Wells | Hellas | Kill the six invisible monsters |
| Lenin | Hellas | Burn the 253 rubles with a candle |
| Tiffany | Hellas | Draw the minotaur out of the shop with the cape: the switch opens the door |
| Carver | Hellas | Keep the seedling from the worms until it is grown |
| Melies | Elysium | Oil on the rusted hatch |
| Lowell | Elysium | A hand mirror, used across the canal from him |
| Clemens | Elysium | 25 pages of his manuscript |
| Earp | Elysium | Beat the proto-Martians, then outbid Clanton for the grey stallion: 36 dollars |

   What the replay's teleports skipped in these dreams:

   - **Wells:** his gun is in a bag behind a wall. Eat the berries at (117, 33, 2) in the maze, then
     take the bag from (91, 34, 2). Some squares of the maze turn the controls ("You feel dizzy").
   - **Tiffany:** the shop is reached on foot from the start. The switch inside opens its other door.
   - **Lowell:** take the winged shoes at (199, 154, 2) from (202, 155, 2) and wear them. They make the
     missing step at (201, 155, 2).
   - **Clemens:** his barge reaches every sandbar with a page.

2. **Prektesh's body.** Tekapesh wants proof of good faith: the body of Prektesh, who tried the
   transfer and died of it. Bring it, then say `better`, `y`.
3. **Cut scene 5** kills Prektesh. Put a grown Martian body on the seat of the Hellas machine and use
   the panel, after Prektesh has agreed in the dream: (53, 172, 2).
4. **The body** grows from a seed, in the greenhouse of Hellas, (211, 611, 0). Plant it, water it,
   and open the pod when it is ripe. The replay looked at it on 14, 18 and 22 January.
5. **The seed** is in the vault at (221, 619, 0). Lamp oil frees the rusted door.
6. **Water:** the canals are still dry, so dig ice at the edge of the ice cap, (665, 262, 0).

## 8. The dream machine of Hellas [H]

At (171, 611, 0), its panel at (173, 609, 0). It needs three things and the power:

| Part | Where from |
|---|---|
| Radium in the power unit | The deep mine under Olympus, (126, 228, 4). Hold it with tongs and carry it in a lead box; Madame Curie has both |
| A control panel | A loose, broken one at (146, 66, 4), in the machines under Olympus behind Legrande's door. Edison rewires it, (707, 462, 0) |
| The headgear on its hook | The machine itself |

Legrande lets you into the machine room once he hears of his brother Jean, who is in the deep mine at
(132, 231, 4). Dr. Blood cures radium poisoning.

The replay took its panel from a store at (43, 61, 1). A player cannot: nothing leads into that part of
the map. Edison takes almost any panel; the plain ones in the power plant, such as (19, 89, 5), are
fastened and need the wrench first.

The hero takes the seat and another member works the panel. Settings below 2 lead to the prisoners of
Hellas, setting 2 to those of Elysium. Inside, talking to yourself ends the dream.

## 9. The power [H]

1. **Underground** (cut scene 2): in the plant at (38, 98, 5), put the conveyor belt on the bare
   rollers, then shovel coal onto it for the furnace. The belt lies broken in the plant; Trippet
   mends it, near (716, 455, 0) in Olympus (`belt`, `y`).
2. **On the surface** (cut scene 3): the towers' cable at (988, 470, 0). Use pliers and a cable
   spool, **wearing rubber gloves**.

## 10. Supplies

- **The capsule's hold**, at the start: tools, shovel, wrench, guns, knives, warm clothes.
- **Oxium** to breathe: the bin in the power plant, (76, 91, 5). Its door opens only once the
  underground power is on, so start the furnace first; the way in is at (951, 452, 0).
- **A tent:** camp at night. The whole party must be warm.
- **The time:** waking from Raxachk's dream sets the clock to the wake-up date of the last ordinary
  dream, which may be days back: only `DreamSleep` renews that date.

## 11. Clues, not requirements [S]

- Segal's briefings, Marcus of Hellas, and the murder's solution.
- Rasputin while Raxachk possesses him, and Xaktsesh. The replay did not talk to them.

## Order that works

The capsule, the power, Curie and the radium, Jean and Legrande, the control panel, the Hellas
machine, Wells, Lenin, Tiffany, Carver, the seed, Melies, Lowell, Clemens, Earp, Prektesh, Tekapesh,
the lenses, the canals, Hearst's photograph, the heartstone, Chsheket, the iron ore, the clue and the
cannonballs, the sea gate, the sprayer, Segal, Rasputin, Raxachk's dream, Carnegie. The replay takes
2,912 turns, of which about 1,200 are the ore's voyage, and reaches 24 January 1895 on the clock; it
began on the 6th.
