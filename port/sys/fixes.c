/* Martian Dreams' fixes and enhancements (fixes.h): the table the runtime's parsing reads
 * (runtime/sys/rtfixes.c), in the order of fixes.h's bits. None yet: one empty entry, which
 * rt_flag_count (0) keeps out of reach, since C has no array of no elements. */
#include "fixes.h"

const RtFlag rt_flags[FLAG_COUNT + 1] = {
	{"", "", ""},
};
const int rt_fix_count = FIX_COUNT, rt_flag_count = FLAG_COUNT;
