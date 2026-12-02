/* The fixes of the original's faults and the enhancements (runtime/sys/rtfixes.h): Martian
 * Dreams' bits, in the order of fixes.c's table. Each is off unless the player turns it on
 * (--fixes, or fixes= in mdport.cfg); off, the port plays exactly as DOS does: the game's code
 * tests them only in port-only lines (SRC/mdport.h's MD_FIX, under !__TURBOC__), so the DOS builds
 * never see them. None yet: they come from the sessions (docs/PORT_PLAN.md, Phase H) and from
 * Ultima VI's and Savage Empire's code reviews, where Martian Dreams' code still has their faults. */
#ifndef PORT_FIXES_H
#define PORT_FIXES_H
#include "rtfixes.h"
enum {
	FIX_COUNT,
	FLAG_COUNT = FIX_COUNT  /* no enhancements yet */
};
#endif
