/* Martian Dreams' fixes and enhancements (fixes.h, docs/port/FIXES.md): the table the runtime's
 * parsing reads (runtime/sys/rtfixes.c), in the order of fixes.h's bits. */
#include "fixes.h"

const RtFlag rt_flags[FLAG_COUNT] = {
	{"dreamstuff", "MD-001", "imagining from dreamstuff in a full pack drops the thing at your feet (it vanished)"},
};
const int rt_fix_count = FIX_COUNT, rt_flag_count = FLAG_COUNT;
