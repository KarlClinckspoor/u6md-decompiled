/* The fixes of the original's faults and the enhancements (runtime/sys/rtfixes.h): Martian
 * Dreams' bits, in the order of fixes.c's table. Each is off unless the player turns it on
 * (--fixes, or fixes= in mdport.cfg); off, the port plays exactly as DOS does: the game's code
 * tests them only in port-only lines (SRC/mdport.h's MD_FIX, under !__TURBOC__), so the DOS builds
 * never see them. docs/port/FIXES.md: each, what the original does, and the session that shows it. */
#ifndef PORT_FIXES_H
#define PORT_FIXES_H
#include "rtfixes.h"
enum {
	FIX_DREAMSTUFF,         /* MD-001 (CR-004): dreamstuff used in a full pack drops what it held */
	FIX_HAZARD_1HP,         /* MD-002 (CR-008): hazard 1CFh leaves a victim at 1 HP alive */
	FIX_CONTAINER_SPILL,    /* MD-003 (CR-002, CR-003): a deleted container spills all it holds */
	FIX_DISMISS_ACTIVE,     /* MD-004 (CR-015, SE-006): the member whose turn it is keeps it */
	FIX_CABLE_SHOCK,        /* MD-005: Spector keeps his flags after the cable shock (&= ~4) */
	FIX_SHOP_WRAP,          /* MD-006 (CR-007): talk numbers saturate, objects in amounts <= 255 */
	FIX_DREAM_DATE,         /* MD-007 (CR-017): the cliff dream sets the wake date */
	FIX_FULL_OBJECT_TABLE,  /* MD-008 (CR-019, SE-008): what does not fit the table stays in its file */
	FIX_ARCHER_AMMO,        /* MD-009 (U6 CR-013, SE-007): no gun without rounds is picked for a turn */
	FIX_COUNT,
	/* the enhancements (--enhance): what the original does by design, done otherwise. Ultima VI's
	 * names. A recording keeps the names it was played with: never change what one does */
	ENH_GET_LIST = FIX_COUNT, /* Get on a place with several things: choose which */
	ENH_LOOK_TILE,          /* Look lists everything on the place */
	ENH_GROUPED_FINDS,      /* a search names identical things once, with their count */
	ENH_GET_TO_BAG,         /* Get fills the bag open in the inventory view */
	ENH_BUMP_DOORS,         /* walking into a closed gate opens it */
	ENH_CLICK_USE,          /* a thing that cannot be readied is used when it is clicked */
	FLAG_COUNT
};
#endif
