/* flags: -mm -c -O -G */
/* compiler: Turbo C++ 1.01 */
/* OSI library: opening one entry of a library file (Savage Empire's LIBOPEN.C,
   SE's GAME.EXE 2E94; here GAME.EXE 2ACF, and the buffers are passed as DS far pointers). A library
   starts with its length (a long), then the offset of each entry (a long: the
   high byte is the entry's type); the first offset tells how many there are. */

#include "mdport.h"	/* int16, uint16, int32, uint32 (Exhume's portable.h) */

/* an open library entry */
struct libfile {
	int16 handle;	/* +00 */
	int16 last;	/* +02 1: the last entry (it ends at the end of the file) */
	int16 count;	/* +04 entries in the library */
	int16 type;	/* +06 the offset's high byte (see LIBSIZE.C) */
	int32 start;	/* +08 offset of the entry in the file */
	int32 pos;	/* +0C position in the entry */
	int32 length;	/* +10 */
};

#include <dos.h>
#pragma inline	/* Origin compiled this module through the assembler: its fixups are in code order */

extern int16 osiError;	/* error code of the file routines */

extern int pascal DOS_open(char far *name);
extern void pascal DOS_close(int handle);
extern int32 pascal DOS_read(int handle, int32 pos, int32 size, void far *buf);
extern int32 pascal DOS_seek(int handle, int32 pos, int whence);

/* open entry index of the library name into f; 1 if done (0: osiError = 3 if
   there is no such entry) */
/*C_2ACF_000B*/int pascal LIB_open(char far *name, int index, struct libfile *f)
{
	int count;
	int type;
	int32 filesize;
	int32 first;
	int32 pos;
	int32 end;
	int32 start;
	int handle;

	handle = DOS_open(name);
	if (handle == -1)
		goto fail;
	if (!DOS_read(handle, 0L, 4L, DS_FAR(&filesize)))
		goto fail;
	if (!DOS_read(handle, 4L, 4L, DS_FAR(&first)))
		goto fail;
	/* through a near pointer: the original computes the long difference
	   (add/adc) and keeps its low word, where an int cast gives dec ax */
#ifdef __TURBOC__
	count = (int)(void near *)(first / 4 - 1);
#else
	/* the host: the low word, as Turbo C's int keeps it (the first offset's high byte is its
	   type, so the long can be negative: MDCURSOR.PTR's C1000008h gives 1) */
	count = (int16)(first / 4 - 1);
#endif
	if (index >= count) {
		osiError = 3;
		goto fail;
	}
	pos = (index + 1) * 4U;
	if (!DOS_read(handle, pos, 4L, DS_FAR(&start)))
		goto fail;
	/* the type is the offset's high byte (written with the pseudo-registers:
	   xor ah,ah, and AH stored back as the 0) */
#ifdef __TURBOC__
	_AL = ((unsigned char *)&start)[3];
	_AH ^= _AH;
	type = _AX;
	((unsigned char *)&start)[3] = _AH;
#else
	type = ((unsigned char *)&start)[3];
	((unsigned char *)&start)[3] = 0;
#endif
	f->last = 0;
	if (count - 1 == index) {
		end = filesize;
		f->last = 1;
	} else {
		pos += 4;
		if (!DOS_read(handle, pos, 4L, DS_FAR(&end)))
			goto fail;
		((unsigned char *)&end)[3] = 0;
	}
	filesize = end - start;
	if (!DOS_seek(handle, start, 0))
		goto fail;
	f->handle = handle;
	f->count = count;
	f->type = type;
	f->start = start;
	f->pos = 0;
	f->length = filesize;
	return 1;
fail:
	DOS_close(handle);
	return 0;
}

/* close the library entry */
/*C_2ACF_017C*/void pascal LIB_close(struct libfile *f)
{
	DOS_close(f->handle);
}
