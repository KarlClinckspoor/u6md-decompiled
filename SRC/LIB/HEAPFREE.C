/* flags: -mm -c -O -G */
/* The conventional heap (see HEAP.C): how much of it is free (GAME.EXE 29F0; SE's GAME.EXE 2E29) */

#include "mdport.h"	/* int16, uint16, int32, uint32 (Exhume's portable.h) */

/* an entry of the heap's block table (the table grows down from the top of
   the heap, heapTable is its lowest entry) */
struct heapent {
	int32 addr;	/* +0 linear address of the block */
	int32 info;	/* +4 length (bits 0-19), 40000000h fixed, 80000000h in use */
};

extern int32 heapStart;	/* linear address of the heap */
extern int32 heapLength;	/* its length */
extern int32 heapTable;	/* linear address of the lowest table entry */

extern struct heapent far * pascal LinearToPtr(int32 linear);

/* the total length of the free blocks */
/*C_29F0_0009*/int32 HEAP_totalFree(void)
{
	struct heapent far *e;
	int32 a;
	int32 total;

	total = 0;
	for (a = heapStart + heapLength - 8; a >= heapTable; a -= 8) {
		e = LinearToPtr(a);
		if (!(e->info & 0x80000000L))
			total += e->info & 0xFFFFFL;
	}
	return total;
}

/* the length of the largest free block */
/*C_29F0_0098*/int32 HEAP_largestFree(void)
{
	struct heapent far *e;
	int32 a;
	int32 best;

	best = 0;
	for (a = heapStart + heapLength - 8; a >= heapTable; a -= 8) {
		e = LinearToPtr(a);
		if (!(e->info & 0x80000000L) && (e->info & 0xFFFFFL) > best)
			best = e->info & 0xFFFFFL;
	}
	return best;
}
