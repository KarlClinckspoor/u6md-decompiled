/* rpport.h: the port's bindings for Exhume's runtime/replay/replay.c, which SRC/rpgame.h includes
   in place of its DOS ones when the compiler is not Turbo C. Savage Empire's port/include/rpport.h
   is the model: the same streams and the same dump as the replay DOS build, read from the port's
   own C, so that a session recorded in DOS replays here call for call and both write STATE.OUT in
   one format (Exhume's tools/replay.py compare).

   The names, the stop key and the order of the sections are rpgame.h's; what differs is where the
   port keeps things:
   - the key read is runtime/wou/kbd.c's KBD_GetKey; the mouse poll runtime/wou/mouse.c's
     wou_mouse_poll, which keeps x, y and the buttons in wou_mouse_regs as MOUSERP.ASM keeps them in
     its code segment; the key state and the joystick are bytes nothing changes;
   - the random state is runtime/wou/rand.c's two words (wou_rand_seed);
   - DS:4..30h and the vector table are stand-ins (port/game/rpport.c);
   - the files (rpport.c): REPLAY.IN the recording given, RECORD.OUT and STATE.OUT in the session's
     folder.

   The dump: GSTA (gamestat.c's block), DATA and BSS (DGROUP in DOS's layout, written from the
   port's globals by port/game/rpport.c's md_rp_dgroup), HEAP (the conventional heap in the DOS
   arena), SEGS, STAK (zeros: the DOS build's stack measure), RAND, NULL, CNTS, PAL and SCRN. */
#ifndef RPPORT_H
#define RPPORT_H

#include "mdport.h"
#include <stdint.h>

#ifndef RP_FAR_STORAGE
#define RP_FAR_STORAGE
#endif

#define RP_MAGIC_TAG    RP_TAG('M', 'D', 'G', 'R')

int KBD_GetKey(int keepLastOnly);
#define RP_KEY_READ(a)  KBD_GetKey(a)
#define RP_STOP_SCAN    0x43
#define RP_STOP_KEY(r)  ((r) == 0x143)

extern unsigned char md_rp_keystate[1];
#define RP_KEYSTATE     md_rp_keystate
#define RP_KEYSTATE_LEN 1

extern int16_t wou_mouse_regs[3];
void wou_mouse_poll(void);
#define RP_MOUSE_READ() wou_mouse_poll()
#define RP_MOUSE_DX     (wou_mouse_regs[0])
#define RP_MOUSE_DY     (wou_mouse_regs[1])
#define RP_BUTTONS_READ() (wou_mouse_regs[2])

extern int16_t md_rp_joy[4];
#define RP_JOY_READ()   ((void)0)
#define RP_JOYB_READ()  ((void)0)
#define RP_JOY_X        (md_rp_joy[0])
#define RP_JOY_Y        (md_rp_joy[1])
#define RP_JOYB_0       (md_rp_joy[2])
#define RP_JOYB_1       (md_rp_joy[3])

uint32_t wou_rand_seed(void);
#define RP_RAND_SEED()  wou_rand_seed()

#define RP_NULL_SUM_FROM 4
#define RP_NULL_SUM     0x0E40

/* main.c's rp_md_shutdown as the port has it: the temporary object blocks deleted (they are in
   SAVEGAME, which the runs compare); the rest is the port's exit's */
void md_port_rp_shutdown(void);
#define RP_SHUTDOWN()   md_port_rp_shutdown()

#define RP_TICK_US      54925UL
#define RP_PIT_DIVISOR  0xFFFFu
extern uint32_t md_rp_clock;            /* read by no hook */
#define RP_CLOCK        md_rp_clock

int md_rp_open_in(const char *name);
int md_rp_open_out(const char *name, int flags);
#define RP_OPEN_IN(name)        md_rp_open_in(name)
#define RP_OPEN_OUT(name, fl)   md_rp_open_out(name, fl)

/* replay.c's port-only references: the session's fixes (none yet), no cheats */
extern uint32_t enhance_on;
char *enhance_names(uint32_t mask, char *buf, int n);
int cheat_scripted(void);
int bc_open_host(const char *name, int flags, int mode);

/* ---- the dump ---- */

extern unsigned char IsOnQuest;
extern int16_t GameStateEnd;
extern int16_t OSI_Started;
unsigned char *md_rp_heap(uint32_t *len);          /* rpport.c: the conventional heap, or 0 */
const unsigned char *md_rp_screen(unsigned char pal[768]);

#define RP_LEVEL        (OSI_Started != 0)
#define RP_NSECTIONS(full, level, fb) (7 + ((level) ? 2 : 0) + ((full) ? 2 : 0))

#define RP_MD_GSTA() do { \
        section(RP_TAG('G', 'S', 'T', 'A'), (unsigned)((unsigned char *)&GameStateEnd - &IsOnQuest)); \
        dump_far(&IsOnQuest, (unsigned)((unsigned char *)&GameStateEnd - &IsOnQuest)); \
    } while (0)

/* DATA (DS:0000..3231) and BSS (DS:3232..F377): DGROUP's image in DOS's layout (rpport.c) */
#define MD_DG_DATA 0x3232u
#define MD_DG_SIZE 0xF378u
const uint8_t *md_rp_dgroup(void);
#define RP_MD_DGROUP() do { \
        const uint8_t *rp_dg_ = md_rp_dgroup(); \
        section(RP_TAG('D', 'A', 'T', 'A'), MD_DG_DATA); \
        dump_far((void *)rp_dg_, MD_DG_DATA); \
        section(RP_TAG('B', 'S', 'S', ' '), MD_DG_SIZE - MD_DG_DATA); \
        dump_far((void *)(rp_dg_ + MD_DG_DATA), MD_DG_SIZE - MD_DG_DATA); \
    } while (0)

#define RP_MD_HEAP() do { \
        uint32_t rp_n_ = 0; unsigned char *rp_h_ = md_rp_heap(&rp_n_); \
        section(RP_TAG('H', 'E', 'A', 'P'), rp_h_ ? rp_n_ : 0); \
        if (rp_h_) dump_far(rp_h_, rp_n_); \
    } while (0)

/* SEGS: the port's DGROUP is segment 0 (rpport.c writes near data's far pointers and code
 * segments counted from it), and the heap's segment in the DOS arena, DOS's own */
unsigned md_rp_heap_seg(void);
#define RP_MD_SEGS() do { \
        section(RP_TAG('S', 'E', 'G', 'S'), 4); \
        dump_word(0); dump_word(md_rp_heap_seg()); \
    } while (0)

#define RP_MD_STAK() do { \
        section(RP_TAG('S', 'T', 'A', 'K'), 6); \
        dump_word(0); dump_word(0); dump_word(0); \
    } while (0)

#define RP_MD_SCREEN() do { \
        static unsigned char rp_pal_[768]; \
        const unsigned char *rp_scr_ = md_rp_screen(rp_pal_); \
        section(RP_TAG('P', 'A', 'L', ' '), 768); \
        dump_bytes(rp_pal_, 768); \
        section(RP_TAG('S', 'C', 'R', 'N'), 64000U); \
        dump_far((unsigned char *)rp_scr_, 64000U); \
    } while (0)

#define RP_DUMP(full, level, fb) do { \
        if (level) RP_MD_GSTA(); \
        RP_MD_DGROUP(); \
        if (level) RP_MD_HEAP(); \
        RP_MD_SEGS(); \
        RP_MD_STAK(); \
        dump_rand(); \
        dump_null(); \
        dump_counts(); \
        if (full) RP_MD_SCREEN(); \
    } while (0)

#endif
