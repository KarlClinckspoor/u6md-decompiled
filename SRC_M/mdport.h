/*
 * Martian Dreams (Worlds of Ultima) - MARTIAN.EXE
 *
 * The project's own macros shared by the DOS build and the native port, kept underneath
 * Exhume's runtime/include/portable.h (int16, uint16, int32, uint32, NEARPTR, ...), as
 * GAME.EXE's SRC/mdport.h. Every C source of MARTIAN.EXE includes it.
 *
 * MARTIAN.EXE's library (SRC_M/LIB) has its own copies of the library sources GAME.EXE links
 * (SRC/LIB: HEAP.C, MEMORY.C, LIB*.C, LZC*.C, emsmerge.c); each copy includes "mdport.h" by name
 * and finds its own program's. Both give the same types.
 *
 * Under Turbo C every one is the original type or tokens, so the DOS build compiles to the
 * same bytes (tools/md/mdbuild.py --target martian checks MARTIAN.EXE).
 */
#ifndef __MDPORT_H__
#define __MDPORT_H__

#include "portable.h"

/*MD_FIX(f): whether the port's fix f of the original's faults is on (port/sys/fixes.h,
  docs/port/FIXES.md), as GAME.EXE's SRC/mdport.h. Used only in lines under #ifndef __TURBOC__,
  so that MARTIAN.EXE's DOS build never sees a fix*/
#ifndef __TURBOC__
#include "../port/sys/fixes.h"
#define MD_FIX(f) ((enhance_on >> (f)) & 1u)
#endif

#endif
