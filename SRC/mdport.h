/*
 * Martian Dreams (Worlds of Ultima) - GAME.EXE
 *
 * The project's own macros shared by the DOS build and the native port, kept underneath
 * Exhume's runtime/include/portable.h (which this file includes, and which defines int16,
 * uint16, int32, uint32, NEARPTR, STACK_JUNK_SET, ...). It is called mdport.h because a
 * project header named portable.h would shadow Exhume's. Every shared source includes it
 * through se.h (the name Martian Dreams' sources kept from Savage Empire's), never Exhume's
 * directly. Savage Empire's SRC/seport.h is the model, and Ultima VI's SRC/u6port.h before it.
 *
 * Under Turbo C every one is the original type or tokens, so the DOS build compiles to the
 * same bytes (tools/md/mdbuild.py checks GAME.EXE). On a modern host int is 32 bits and long
 * 64 (32 on Windows), so the game's integers are written with explicit widths (Exhume's
 * portable.h): int16 for Turbo C's int, uint16 for unsigned, int32 for long, uint32 for
 * unsigned long.
 */
#ifndef __MDPORT_H__
#define __MDPORT_H__

#include "portable.h"

/*GAME_DELAY(n): one of the game's waits that the port's Game speed (F11) makes shorter; at 100% and in
  a replay, TimerDelay(n) as it is (runtime/wou/pit.c). Under Turbo C it is TimerDelay itself, the same
  bytes. The waits that make a sound or keep two apart stay plain TimerDelay's (docs/port/PORT.md)*/
#ifdef __TURBOC__
#define GAME_DELAY TimerDelay
#else
void OSI_gameDelay(uint32_t n);
#define GAME_DELAY(n) OSI_gameDelay(n)
#endif

/*a string literal the game writes into (DOS has no read-only data; a host keeps literals
  read-only): the port gives it a writable copy of its own. Exhume's WRITABLE_STR is a block-scope
  compound literal, which dies with its block; this one is static, so the pointer may outlive the
  block (talk.c keeps it in VarStr[]), hence the project's definition replaces Exhume's on the host
  (the same `s` under Turbo C). md_writable (port/game/rpport.c) notes the copy, for the replay
  dumps' DATA section, which writes it at the literal's DOS offset (the offset comment in front
  of the literal). Ultima VI's u6port.h's*/
#ifndef __TURBOC__
#undef WRITABLE_STR
void md_writable(char *buf, const char *init, unsigned n);
#define WRITABLE_STR(s) ({ static char writable_[] = s; md_writable(writable_, s, sizeof writable_); writable_; })
#endif

/*STACK_JUNK_FILL(a, v): every element of the local array a starts as v, in the replay build and
  the port, where the original reads elements it has not set (DOS: what its stack held; the replay
  build's stack is zero-filled, the port's is the host's). Nothing in the DOS build, so its bytes
  are the same (the gate proves it). Written as a statement after the declarations. Ultima VI's
  u6port.h's*/
#if defined(__TURBOC__) && !defined(REPLAY)
#define STACK_JUNK_FILL(a, v)
#else
#define STACK_JUNK_FILL(a, v) { int stack_junk_i_; \
	for(stack_junk_i_ = 0; stack_junk_i_ < (int)(sizeof(a) / sizeof((a)[0])); stack_junk_i_ ++) \
		(a)[stack_junk_i_] = (v); }
#endif

/*a near pointer kept in an integer (16 bits in DOS): the conversation interpreter keeps string
  pointers on its value stack (talkdr.c's OP_VARSTR), whose elements are longs in DOS; on the host
  they hold the whole pointer. Ultima VI's u6port.h's*/
#ifdef __TURBOC__
typedef int32 NEARLONG;
#define PTR2INT16(p) (int16)p
#else
typedef int64_t NEARLONG;
#define PTR2INT16(p) (intptr_t)(p)
#endif

/*A function the original lets fall off its end while a caller uses the value (tools/md/
  missing_returns.py): Turbo C returns whatever AX holds there, and the host returns garbage.
  AX_RETURN in front of the call whose result AX keeps is `return` on the host and nothing under
  Turbo C (the same bytes, in both DOS builds). AX_KEEP(v, e) is e, and on the host also stores it
  in v, for a function whose AX comes from one of several calls; the host then ends with
  `return v` under #ifndef __TURBOC__. Each use says what AX holds in DOS (docs/REPLAY.md)*/
#ifdef __TURBOC__
#define AX_RETURN
#define AX_KEEP(v, e) (e)
#else
#define AX_RETURN return
#define AX_KEEP(v, e) ((v) = (e))
#endif

/*a use action (use.c's actions table): here, where every file sees it, for the prototypes
  (port/include/portprot.h, tools/md/mkprotos.py)*/
typedef void (*tUseFunc)(int16, int16, int16);

/*DS_FAR(p): a far pointer to the near variable *p (the library's DOS_read and LIB_read take far
  buffers): Turbo C's MK_FP(_DS, p), the same bytes; on the host, where MK_FP is the DOS arena's,
  the pointer itself*/
#ifdef __TURBOC__
#define DS_FAR(p) MK_FP(_DS, p)
#else
#define DS_FAR(p) ((void far *)(p))
#endif

/*MD_FIX(f): whether the port's fix f of the original's faults is on (port/sys/fixes.h,
  docs/port/FIXES.md). Used only in lines under #ifndef __TURBOC__, so that neither DOS build sees
  a fix (GAME.EXE's bytes, the gate, and the replay build's size, which every recording depends
  on, are unchanged); off, the port runs the original lines as DOS does. Ultima VI's U6_FIX*/
#ifndef __TURBOC__
#include "../port/sys/fixes.h"
#define MD_FIX(f) ((enhance_on >> (f)) & 1u)
#endif

/*the DOS bytes at index -1 of two BSS tables, the high byte of the segment of the far pointer
  before each (port/game/dosbytes.c): read and written as DOS does, where the port's [-1] would be
  the top byte of an 8-byte pointer. ObjStatus[-1] is TalkFlagsHi's (CR-006, CR-026),
  AnimFrameShift[-1] OrigShapeType's (CR-005). The port only*/
#ifndef __TURBOC__
unsigned char md_status_m1(void);
void md_set_status_m1(unsigned char v);
void md_set_animshift_m1(unsigned char v);
#endif
/*DOS_ELEM(t, a, n, dosoff, i): byte element i of the n-byte initialised table a at DS:dosoff, as
  type t, where the original reads past the table's end (or before it): DOS then reads the next
  variables in DGROUP, the host other memory. The port reads DOS's byte there (port/game/rpport.c's
  md_dos_byte). Under Turbo C the plain a[i]*/
/*DOS_WORD(a, n, dosoff, i): the same for an int16 table of n entries. DOS_NEARSTR(a, n, dosoff, i):
  for a table of n near pointers to strings, the string DOS's word there points at*/
#ifdef __TURBOC__
#define DOS_ELEM(t, a, n, dosoff, i) (a)[i]
#define DOS_WORD(a, n, dosoff, i) (a)[i]
#define DOS_NEARSTR(a, n, dosoff, i) (a)[i]
#else
const char *md_dos_str(unsigned off);
#define DOS_NEARSTR(a, n, dosoff, i) ((unsigned)(i) < (unsigned)(n) ? (char *)(a)[i] \
	: (char *)md_dos_str((uint16)DOS_WORD((int16 *)0, 0, dosoff, i)))
unsigned char md_dos_byte(unsigned off);
unsigned char *md_dos_byte_at(unsigned off);/*where the port keeps it, for a write (0: not a plain byte)*/
/*(*(a + i), not a[i]: a is a two-dimensional table's first row for some, and UBSan's bounds check
  takes a[i] past the row for a fault)*/
#define DOS_ELEM(t, a, n, dosoff, i) ((unsigned)(i) < (unsigned)(n) ? (t)*((a) + (i)) \
	: (t)md_dos_byte((unsigned)((dosoff) + (i))))
#define DOS_WORD(a, n, dosoff, i) ((unsigned)(i) < (unsigned)(n) ? (a)[i] \
	: (int16)(md_dos_byte((unsigned)((dosoff) + 2 * (i))) | md_dos_byte((unsigned)((dosoff) + 2 * (i) + 1)) << 8))
#endif

/*OBJ_STATUS(o), OBJ_STATUS_AND(o, m): ObjStatus[o] read, and and-ed with m, where o may be -1
  (no object: AddMapObj failed, a map tile targeted). Under Turbo C the plain expressions*/
#ifdef __TURBOC__
#define OBJ_STATUS(o) ObjStatus[o]
#define OBJ_STATUS_AND(o, m) (ObjStatus[o] &= (m))
#else
#define OBJ_STATUS(o) ((o) < 0 ? md_status_m1() : ObjStatus[o])
#define OBJ_STATUS_AND(o, m) ((o) < 0 ? md_set_status_m1((unsigned char)(md_status_m1() & (m))) \
	: (void)(ObjStatus[o] &= (m)))
#endif

#endif
