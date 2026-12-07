/* flags: -mm -c -O -G */
/* compiler: Turbo C++ 1.01 */
/* Memory: the two heaps together, the EMS heap (EMSINIT, EMSALLOC, EMSFREE,
   EMSMAP) and the conventional one (HEAP, HEAPFREE) (Savage Empire's
   MEMORY.C, SE's GAME.EXE 2E3C; here 2A04; with Martian Dreams' changes: MEM_alloc sets up
   the conventional heap if needed, MEM_free compacts the EMS heap, MEM_size
   is new).
   The flags of each call say which: 4 the EMS heap first (else the
   conventional one), 8 the other one too if the first fails; 10h is passed
   on to the conventional heap. */

#include "mdport.h"	/* int16, uint16, int32, uint32 (Exhume's portable.h) */

extern int EMS_init(void);
extern void EMS_reset(void);
extern void EMS_shutdown(void);
extern void far *EMS_alloc(int32 size);
extern void EMS_free(void far *p);
extern void far *EMS_map();
extern void pascal EMS_merge(void far *p);	/* merges free EMS blocks */
extern int32 emsMapped;
extern int32 EMS_totalFree(void);
extern int32 EMS_largestFree(void);
extern void HEAP_reset(int flags);
extern int HEAP_init(void);
extern void HEAP_shutdown(void);
extern void far *HEAP_alloc(int32 size, int flags);
extern void HEAP_free(void far *p);
extern int32 HEAP_size(void far *p);
extern int16 heapReady;
#ifndef __TURBOC__
extern int EMS_isVirtual(void far *p);	/* the port's (runtime/wou/ems.c) */
extern void *EMS_mappedPtr(void);
#endif
extern int32 HEAP_totalFree(void);
extern int32 HEAP_largestFree(void);

/* empty the heap(s): everything allocated is freed */
/*C_2A04_0005*/void MEM_reset(int flags)
{
	if (flags & 4)
		EMS_reset();
	else
		HEAP_reset(flags);
	if (flags & 8) {
		if (flags & 4)
			HEAP_reset(flags);
		else
			EMS_reset();
	}
}

/* set up the heap(s) */
/*C_2A04_003F*/int MEM_init(int16 flags)
{
	if (flags & 4)
		EMS_init();
	else
		HEAP_init();
	if (flags & 8) {
		if (flags & 4)
			HEAP_init();
		else
			EMS_init();
	}
	return 1;
}

/* give the heap(s) back */
/*C_2A04_0076*/void MEM_shutdown(int16 flags)
{
	if (flags & 4)
		EMS_shutdown();
	else
		HEAP_shutdown();
	if (flags & 8) {
		if (flags & 4)
			HEAP_shutdown();
		else
			EMS_shutdown();
	}
}

/* allocate size bytes; NULL if there is not enough memory */
/*C_2A04_00AA*/void far *MEM_alloc(int32 size, int16 flags)
{
	void far *p;

	if (!heapReady)
		HEAP_init();
	if (flags & 4)
		p = EMS_alloc(size);
	else
		p = HEAP_alloc(size, flags);
	if (p == 0 && (flags & 8)) {
		if (flags & 4)
			p = HEAP_alloc(size, flags);
		else
			p = EMS_alloc(size);
	}
	return p;
}

/* free what MEM_alloc allocated (an EMS pointer has segment C000h-FFFFh) */
/*C_2A04_012F*/void MEM_free(void far *p)
{
#ifdef __TURBOC__
	if ((((unsigned)((uint32)p >> 16)) & 0xC000) == 0xC000) {
#else
	/* the host: the port's EMS heap gives virtual pointers of its own (runtime/wou/ems.c), which it
	   tells apart; the conventional heap's are the DOS arena's, below C000h */
	if (EMS_isVirtual(p)) {
#endif
		EMS_free(p);
		EMS_merge(p);
	} else
		HEAP_free(p);
}

/* the usable length of the block p points into */
/*C_2A04_0168*/int32 MEM_size(void far *p)
{
	int32 len;
	int32 saved;
	int32 far *q;

#ifdef __TURBOC__
	if ((((unsigned)((uint32)p >> 16)) & 0xC000) == 0xC000) {
		saved = emsMapped;
		q = EMS_map(p);
		len = q[-1] & 0xFFFFFFFEL;
		EMS_map(saved);
		return len;
	}
#else
	/* the host: as MEM_free; the mapping saved as the port's pointer (emsMapped is DOS's words) */
	if (EMS_isVirtual(p)) {
		void *savedPtr = EMS_mappedPtr();
		q = EMS_map(p);
		len = q[-1] & 0xFFFFFFFEL;
		EMS_map(savedPtr);
		return len;
	}
#endif
	return HEAP_size(p);
}

/* the total free memory */
/*C_2A04_01DA*/int32 MEM_totalFree(int flags)
{
	int32 n;

	n = 0;
	if (flags & 4)
		n += EMS_totalFree();
	else
		n += HEAP_totalFree();
	if (flags & 8) {
		if (flags & 4)
			n += HEAP_totalFree();
		else
			n += EMS_totalFree();
	}
	return n;
}

/* the largest block that can be allocated */
/*C_2A04_022F*/int32 MEM_largestFree(int16 flags)
{
	int32 ems;
	int32 conv;

	ems = conv = 0;
	if ((flags & 4) || (flags & 8))
		ems = EMS_largestFree();
	if (!(flags & 4) || (flags & 8))
		conv = HEAP_largestFree();
	return ems > conv ? ems : conv;
}
