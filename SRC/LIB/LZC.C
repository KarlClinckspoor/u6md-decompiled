/* flags: -mm -c -O -G */
/* compiler: Turbo C++ 1.01 */
/* OSI library: decompressing an LZW compressed library entry (see LZW.ASM):
   LZC_decompress of Savage Empire's LZC.C (SE's GAME.EXE 2EC5). In Martian Dreams
   LZC.C is three modules, linked apart: this one (GAME.EXE 2A70), LZCTYPE.C (2AAA,
   loading by the entry types of LIBSIZE.C) and LZCLOAD.C (2AC0, SE's
   LZC_load); LIBSIZE.C sits between the first two. A compressed entry starts
   with the length of its data (a long). The decompression needs a work area
   of 3020h bytes: the dictionary (3000h) and an input buffer (400h, which may
   overlap the end of it); lzcWorkArea, if set, is one to use. */

#include "mdport.h"	/* int16, uint16, int32, uint32 (Exhume's portable.h) */

#include <dos.h>
#include <stdlib.h>

/* an open library entry (LIBOPEN.C) */
struct libfile {
	int16 handle;	/* +00 */
	int16 last;	/* +02 1: the last entry (it ends at the end of the file) */
	int16 count;	/* +04 entries in the library */
	int16 type;	/* +06 the offset's high byte (see LIBSIZE.C) */
	int32 start;	/* +08 offset of the entry in the file */
	int32 pos;	/* +0C position in the entry */
	int32 length;	/* +10 */
};

extern int16 osiError;  /* error code of the file routines */
extern int16 lzwNoRefill;  /* LZW.ASM: stop when the input runs out */
extern int16 lzwFile;  /* LZW.ASM: the file */
extern uint16 lzwDictSeg;    /* LZW.ASM: segment of the dictionary */
extern char far *lzwOut;	/* LZW.ASM: output */
extern char far *lzwIn;	/* LZW.ASM: input buffer */
extern uint16 lzwInSize;    /* LZW.ASM: its length */
extern int16 lzwBitPos;  /* LZW.ASM: bit offset */

extern void far *EMS_map(void far *p);
extern void LZW_decompress(void);
extern void far *MEM_alloc(int32 size, int flags);
extern void MEM_free(void far *p);
extern int pascal LIB_open(char far *name, int index, struct libfile *f);
extern void pascal LIB_close(struct libfile *f);
extern int pascal LIB_read(struct libfile *f, void far *buf, int32 n);
extern int32 pascal LIB_seek(struct libfile *f, int32 offset, int whence);
extern char far * pascal NormalizePtr(char far *p);

/*2EAC*/char far *lzcWorkArea = 0;	/* a work area to use (3020h bytes) */
/*2EB0*/void far *lzcData = 0;	/* the data loaded */
/*2EB4*/uint16 lzcWorkInSize = 0;	/* the length of the input buffer in it (0: 400h) */
/*2EB6*/int16 lzcAnyType = 0;	/* nonzero: LZC_decompress takes any type without bits C0h */

/* decompress the open entry f (type 1, or, while lzcAnyType is set, any type
   without bits C0h) to out, or, if out is NULL, to memory
   allocated with flags memflags (MEM_alloc); work: a work area or NULL.
   Returns the data, NULL on an error (osiError: 6 not compressed, 1 and 2 no
   memory for the work area, 5 seek error, 4 no memory for the data) */
/*C_2A70_000C*/void far * pascal LZC_decompress(register struct libfile *f, void far *out, register int memflags, char far *work)
{
	char far *tbl;
	char far *buf1;
	char far *buf2;
	char allocated;
	int32 len;
	void far *result;

	allocated = 0;
	result = 0;
	lzcData = 0;
	if (lzcAnyType) {
		if (f->type & 0xC0) {
			osiError = 6;
			return 0;
		}
	} else if (f->type != 1) {
		osiError = 6;
		return 0;
	}
	if (work == 0 && lzcWorkArea != 0) {
		work = lzcWorkArea;
		lzcWorkInSize = 0;
	}
	if (work == 0) {
		/* near memory first (tested and freed as near pointers) */
		buf1 = (char *)malloc(0x3020);
		buf2 = (char *)malloc(0x410);
#ifndef __TURBOC__
		/* the host (MARTIAN.EXE's loads, which give no work area; Savage Empire's LZC.C):
		   malloc's failure is NULL. FP_OFF of a host block outside the DOS arena is its offset
		   in a window of its own, 0 for some, which the test below took for a failure: the
		   game heap's MEM_alloc then, where DOS uses the near heap, and buf1 leaked */
		if (buf1 == 0 || buf2 == 0) {
			if (buf1 != 0)
				free((char *)buf1);
			if (buf2 != 0)
				free((char *)buf2);
#else
		if (FP_OFF(buf1) == 0 || FP_OFF(buf2) == 0) {
			if (FP_OFF(buf1) != 0)
				free((char *)buf1);
			if (FP_OFF(buf2) != 0)
				free((char *)buf2);
#endif
			allocated = 1;
			buf1 = MEM_alloc(0x3000L, 0x22);
			if (buf1 == 0) {
				osiError = 1;
				return 0;
			}
			buf2 = MEM_alloc(0x400L, 0x22);
			if (buf2 == 0) {
				MEM_free(buf1);
				osiError = 2;
				return 0;
			}
		}
		tbl = NormalizePtr(buf1);
		lzwIn = NormalizePtr(buf2);
		lzwInSize = 0x400;
	} else {
		tbl = NormalizePtr(work);
		lzwInSize = 0x400;
		len = 0x3020;
		lzwIn = work + len;
		lzwIn = NormalizePtr(lzwIn);
		if (lzcWorkInSize)
			lzwInSize = lzcWorkInSize;
	}
	lzwFile = f->handle;
	lzwNoRefill = 0;
	lzwBitPos = 0;
	lzwDictSeg = FP_SEG(tbl);
	if (FP_OFF(tbl))
		lzwDictSeg++;
#ifndef __TURBOC__
	/* the host: a near malloc's buffer is the host's, not the DOS arena's (DGROUP's heap in DOS):
	   LZW.ASM's port (runtime/wou/lzw.c) takes the dictionary by pointer, at the next paragraph as
	   here, and the input buffer as it is */
	{
		extern unsigned char *lzwDictHost;
		extern long dos_linear(const volatile void *p);
		lzwDictHost = dos_linear(tbl) < 0 ? (unsigned char *)(((uintptr_t)tbl + 15) & ~(uintptr_t)15) : 0;
	}
#endif
	if (LIB_seek(f, 0L, 0) == -1L) {
		osiError = 5;
		return 0;
	}
	if (out == 0) {
		if (LIB_read(f, DS_FAR(&len), 4L)) {
			lzcData = MEM_alloc(len, memflags);
			if (lzcData == 0)
				osiError = 4;
		}
	} else {
		if (LIB_seek(f, 4L, 0) == -1L) {
			osiError = 5;
			return 0;
		}
		lzcData = out;
	}
	result = lzcData;
	if (!LIB_read(f, lzwIn, lzwInSize))
		result = 0;
	lzwOut = EMS_map(result);
	if (result)
		LZW_decompress();
	if (work == 0) {
		if (allocated) {
			MEM_free(buf2);
			MEM_free(buf1);
		} else {
			free((char *)buf2);
			free((char *)buf1);
		}
	}
	return result;
}
