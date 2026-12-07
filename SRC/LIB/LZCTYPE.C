/* flags: -mm -c -O -G */
/* compiler: Turbo C++ 1.01 */
/* OSI library: loading a library entry by the type in its offset's high
   byte (see LIBSIZE.C): LZW compressed (LZC.C), stored, or through one of
   two loaders set by the program (GAME.EXE 2AAA). Martian Dreams' variant of
   Savage Empire's LZC_load (LZCLOAD.C). */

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
extern int16 lzcAnyType;	/* LZC.C: LZC_decompress takes any type without bits C0h */
extern void far * pascal LZC_decompress(struct libfile *f, void far *out, int memflags, char far *work);

typedef void far *(*tLoader)(struct libfile *f, void far *out, int memflags, char far *work);

/*2EB8*/tLoader lzcLoader40 = 0;	/* loads the entries of type 40h (with other bits) */
/*2EBC*/tLoader lzcLoader80 = 0;	/* loads the entries of type 80h (with other bits) */

/* load entry index of the library name to out, or, if out is NULL, to
   memory allocated with flags memflags; work: a work area for an LZW
   compressed entry, or NULL. The type's bits C0h choose: 0 LZW compressed,
   40h lzcLoader40, 80h lzcLoader80; C0h, or no other bit set, stored.
   Returns the data, NULL on an error (osiError: 8 the entry is empty, 4 no
   memory, or as LIB_open, LZC_decompress) */
/*C_2AAA_000D*/void far * pascal LZC_loadType(char far *name, int16 index, void far *out, register int16 memflags, char far *work)
{
	void far *p;
	struct libfile f;
	register int kind;

	p = 0;
	if (LIB_open(name, index, &f)) {
		kind = f.type & 0xC0;
		if (!(f.type & 0xFF3F))
			kind = 0xC0;
		switch (kind) {
		case 0:
			lzcAnyType++;
			p = LZC_decompress(&f, out, memflags, work);
			lzcAnyType--;
			break;
		case 0x40:
			p = (*lzcLoader40)(&f, out, memflags, work);
			break;
		case 0x80:
			p = (*lzcLoader80)(&f, out, memflags, work);
			break;
		case 0xC0:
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
			break;
		}
		LIB_close(&f);
	}
	return p;
}
