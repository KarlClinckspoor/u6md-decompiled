/* The DOS bytes the game reaches at index -1 of a BSS table, where a far pointer lies before the
 * table in DGROUP (docs/CODE_REVIEW.md, CR-005, CR-006, CR-026). In DOS the byte at [-1] is the
 * high byte of that pointer's segment. In the port the pointer is 8 bytes and [-1] is its top
 * byte, always 0 and fatal to change. These functions give the game DOS's byte, and move the
 * pointer as a write to it moves DOS's.
 *
 * The pointers are the game's heap blocks, normalised as DOS holds them (the replay dumps write
 * them with dos_fp_seg and dos_fp_off, and match DOS's), so the segment here is DOS's. A null
 * pointer is 0000:0000. A moved pointer points where DOS's would, anywhere in the first megabyte
 * of the arena. */
#include <stdint.h>
#include "dosmem.h"

extern char *TalkFlagsHi;       /* DS:3262, before ObjStatus (DS:3266) */
extern int16_t *OrigShapeType;  /* DS:B508, before AnimFrameShift (DS:B50C) */

static uint8_t seg_hi(const void *p)
{
	return p ? (uint8_t)(dos_fp_seg(p) >> 8) : 0;
}

static void *with_seg_hi(const void *p, uint8_t v)
{
	uint16_t seg = p ? dos_fp_seg(p) : 0, off = p ? dos_fp_off(p) : 0;
	return dos_mk_fp((uint16_t)(v << 8 | (seg & 0xFF)), off);
}

/* ObjStatus[-1]: the high byte of TalkFlagsHi's segment */
uint8_t md_status_m1(void) { return seg_hi(TalkFlagsHi); }
void md_set_status_m1(uint8_t v) { TalkFlagsHi = (char *)with_seg_hi(TalkFlagsHi, v); }

/* AnimFrameShift[-1]: the high byte of OrigShapeType's segment */
void md_set_animshift_m1(uint8_t v) { OrigShapeType = (int16_t *)with_seg_hi(OrigShapeType, v); }
