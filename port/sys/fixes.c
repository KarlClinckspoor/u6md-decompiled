/* Martian Dreams' fixes and enhancements (fixes.h, docs/port/FIXES.md): the table the runtime's
 * parsing reads (runtime/sys/rtfixes.c), in the order of fixes.h's bits. */
#include "fixes.h"

const RtFlag rt_flags[FLAG_COUNT] = {
	{"dreamstuff", "MD-001", "imagining from dreamstuff in a full pack drops the thing at your feet (it vanished)"},
	{"hazard-1hp", "MD-002", "the fire, frost, acid and bomb traps never kill (at 1 HP they killed half the time)"},
	{"container-spill", "MD-003", "a body or bag that goes away leaves all it held (after a filled bag, the rest vanished)"},
	{"dismiss-active", "MD-004", "dismissing a companion in combat keeps the turn with the right member"},
	{"cable-shock", "MD-005", "after a cable shock Spector remembers it (and what else he knew)"},
	{"shop-wrap", "MD-006", "trade counts and prices do not wrap around (no cheap or vanishing purchases)"},
	{"dream-date", "MD-007", "waking from the cliff dream keeps the calendar (the next morning, not 0/0/0)"},
	{"full-object-table", "MD-008", "objects that do not fit the object table stay in their area's file, not lost"},
	{"archer-ammo", "MD-009", "companions and foes pass over a gun without rounds (they did nothing, turn after turn)"},
	{"get-list", "", "Get on a place with several things: the arrow keys choose which, Enter takes it"},
	{"look-tile", "", "Look on a place with several things also lists them all, repeats as (2x), (3x)"},
	{"grouped-finds", "", "searching a body or a container lists identical things once: \"knives (2x)\""},
	{"get-to-bag", "", "Get puts the thing in the bag open in the inventory view, not beside it"},
	{"bump-doors", "", "walking into a closed door, gate or hatch opens it, if it opens by hand"},
	{"click-use", "", "clicking a thing in the inventory that can't be readied uses it, if it has a use"},
};
const int rt_fix_count = FIX_COUNT, rt_flag_count = FLAG_COUNT;
