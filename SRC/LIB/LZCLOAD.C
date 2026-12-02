/* flags: -mm -c -O -G */
/* compiler: Turbo C++ 1.01 */
/* OSI library: loading a library entry, LZW compressed (type 1, LZC.C) or
   not: LZC_load of Savage Empire's LZC.C (SE's GAME.EXE 2EC5), a module of its
   own in Martian Dreams (GAME.EXE 2AC0; see LZC.C). */

#include "mdport.h"	/* int16, uint16, int32, uint32 (Exhume's portable.h) */
#include <dos.h>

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

extern void far *MEM_alloc(int32 size, int flags);
extern int pascal LIB_open(char far *name, int index, struct libfile *f);
extern void pascal LIB_close(struct libfile *f);
extern int pascal LIB_read(struct libfile *f, void far *buf, int32 n);

extern void far *lzcData;	/* LZC.C: the data loaded */
extern void far * pascal LZC_decompress(struct libfile *f, void far *out, int memflags, char far *work);

/* load entry index of the library name to out, or, if out is NULL, to
   memory allocated with flags memflags; work: a work area for an LZW
   compressed entry, or NULL. Returns the data, NULL on an error (osiError: 8
   the entry is empty, 4 no memory, or as LIB_open, LZC_decompress) */
/*C_2AC0_000D*/void far * pascal LZC_load(char far *name, int index, void far *out, int memflags, char far *work)
{
	void far *p;
	struct libfile f;

	p = 0;
	if (LIB_open(name, index, &f)) {
		switch (f.type) {
		case 1:
			p = LZC_decompress(&f, out, memflags, work);
			break;
		default:
			if (f.length == 0) {
				p = 0;
				osiError = 8;
				break;
			}
			p = out;
			if (p == 0) {
				p = lzcData = MEM_alloc(f.length, memflags);
				if (p == 0)
					osiError = 4;
			}
			if (p != 0) {
				if (!LIB_read(&f, p, f.length))
					p = 0;
			}
		}
		LIB_close(&f);
	}
	return p;
}
