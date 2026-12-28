/* The port's side of Exhume's replay.c (port/include/rpport.h, the bindings): what the bindings
 * call that the port has to supply. Compiled with the game's sources (se.h, compat.h), since it
 * reads the game's own variables. Savage Empire's port/game/rpport.c is the model. */
#include <fcntl.h>
#include <string.h>
#include <stdio.h>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#pragma pack(1)     /* compat.h's packing, which an Apple header may have reset */
#include "se.h"
#include "dosmem.h"

#ifndef O_BINARY
#define O_BINARY 0
#endif

uint32_t wou_rand_seed(void);

unsigned char md_rp_keystate[1];
int16_t md_rp_joy[4];
uint32_t md_rp_clock;

/* the session sets them (md_rp_set_replay, md_rp_set_record, below): the recording read as
 * replay.c's REPLAY.IN, and the folder the other files go to */
const char *md_rp_replay_path;
static const char *md_rp_out_dir;
const char *md_game_home(void);

/* replay.c's port-only references: enhance_on and enhance_names are the fixes' (runtime/sys/
 * rtfixes.c); no cheats (test set-ups go through the saved game instead) */
int cheat_scripted(void) { return 0; }
int bc_open_host(const char *name, int flags, int mode) { return open(name, flags | O_BINARY, mode); }

/* dump_screen's (rpport.h's RP_DUMP writes PAL and SCRN itself and never calls it) */
const unsigned char *vga_plane(int p) { static unsigned char z[0x10000]; (void)p; return z; }
unsigned char vga_reg_crtc(int i) { (void)i; return 0; }
void vga_get_dac(unsigned char rgb6[768]) { memset(rgb6, 0, 768); }
uint32 port_rand_seed(void) { return wou_rand_seed(); }

/* NULL's stand-ins: DS:0..30h as Turbo C++ 1.00's C0 leaves it in GAME.EXE (four zero bytes, its
 * copyright and the start of "Null pointer assignment", which sum from DS:4 to 0E40h,
 * RP_NULL_SUM), and a vector table of zeros. The port has neither; tools/replay.py checks NULL in
 * each build alone. */
unsigned char *port_null_copy(int far_table)
{
	static unsigned char ds0[0x31] =
		"\0\0\0\0Turbo C++ - Copyright 1990 Borland Intl.\0Null";
	static unsigned char ivt[0x400];
	return far_table ? ivt : ds0;
}

/* PAL and SCRN as the DOS build's RP_MD_SCREEN reads them: the DAC through ports 3C7h/3C9h and
 * A000:0000 while the game has the VGA in mode 13h (port/gfx/mcga.c); before, what DOS's text mode
 * 3 holds there (Ultima VI's rpport.c: the EGA's 64 colours in the DAC, A000:0000 reading FFh) */
int mcga_mode13(void);
unsigned char *mcga_screen(void);
const unsigned char *md_rp_screen(unsigned char pal[768])
{
	static unsigned char text_frame[64000];
	int i;
	if (mcga_mode13()) {
		outportb(0x3C7, 0);
		for (i = 0; i < 768; i++)
			pal[i] = inportb(0x3C9);
		return mcga_screen();
	}
	memset(pal, 0, 768);
	for (i = 0; i < 64; i++) {
		pal[i * 3 + 0] = (unsigned char)((i & 4 ? 0x2A : 0) + (i & 0x20 ? 0x15 : 0));
		pal[i * 3 + 1] = (unsigned char)((i & 2 ? 0x2A : 0) + (i & 0x10 ? 0x15 : 0));
		pal[i * 3 + 2] = (unsigned char)((i & 1 ? 0x2A : 0) + (i & 0x08 ? 0x15 : 0));
	}
	memset(text_frame, 0xFF, sizeof text_frame);
	return text_frame;
}

/* the conventional heap HEAP_init took (LIB/HEAP.C's heapBlock, heapLength bytes), in the DOS
 * arena, as DOS's dump holds it: the graphics driver's block with the driver's own state, which
 * the port's C driver keeps apart (port/gfx/mcga.c's drv[], at DOS's offsets in the driver's
 * segment, and the tGr block at CS:0052 in DOS's layout). Ultima VI's rpport.c's GDRV. */
extern void far *heapBlock;
extern int32 heapLength;
const uint8_t *mcga_drv_mem(void);
void mcga_dos_info(uint8_t *d, void (*put_far)(uint8_t *, const void *),
                   void (*put_code)(uint8_t *, const void *));
static void dg_put_far(uint8_t *d, const void *p);
static void dg_put_code(uint8_t *d, const void *f);
extern union tHandler GrDriver;
unsigned char *md_rp_heap(uint32_t *len)
{
	static uint8_t *buf;
	static uint32_t cap;
	uint32_t n = (uint32_t)heapLength, top, i;
	long hl, dl;
	if (!heapBlock) {
		*len = 0;
		return 0;
	}
	if (n > cap) {
		uint8_t *p = (uint8_t *)realloc(buf, n);
		if (!p) {                       /* no memory: said, and the dump goes without its heap */
			fprintf(stderr, "md: no memory for the heap's dump (%lu bytes)\n", (unsigned long)n);
			*len = 0;
			return 0;
		}
		buf = p;
		cap = n;
	}
	memcpy(buf, heapBlock, n);
	*len = n;
	hl = dos_linear(heapBlock);
	dl = GrDriver.p ? dos_linear(GrDriver.p) : -1;
	if (dl < hl || dl >= hl + (long)n)
		return buf;
	/* the driver's block, in HEAP.C's table at the top (8-byte entries from the top down: the
	 * block's linear address, its length in bits 0-19); the overlay ends with the block */
	top = (uint32_t)(dl - hl) + 0x10000u;
	for (i = n - 8; i >= 8; i -= 8) {
		uint32_t a = (uint32_t)(buf[i] | buf[i + 1] << 8 | buf[i + 2] << 16 | (uint32_t)buf[i + 3] << 24);
		uint32_t l = (uint32_t)(buf[i + 4] | buf[i + 5] << 8 | (buf[i + 6] & 0x0F) << 16);
		if (a < (uint32_t)hl || a >= (uint32_t)hl + n)
			break;
		if (a <= (uint32_t)dl && (uint32_t)dl < a + l) {
			top = a + l - (uint32_t)hl;
			break;
		}
	}
	{
		uint32_t o = (uint32_t)(dl - hl), m = (top < n ? top : n) - o;
		if (m > 0x10000u)
			m = 0x10000u;
		memcpy(buf + o, mcga_drv_mem(), m);
		if (o + 0x52 + 0x34 <= n)
			mcga_dos_info(buf + o + 0x52, dg_put_far, dg_put_code);
	}
	return buf;
}

/* SEGS' second word: the heap's segment, as FP_SEG gives it in DOS (farmalloc's pointer has
 * offset 4: Borland's header), 0 before HEAP_init */
unsigned md_rp_heap_seg(void)
{
	return heapBlock ? (unsigned)(dos_linear(heapBlock) >> 4) : 0;
}

/* LIB/HEAP.C's HEAP_init takes farcoreleft() whole with farmalloc. DOS gives that block ending at
 * 9FFE4h, wherever the program ends (Savage Empire's measure in the replay build's DOSBox-X); the
 * port's arena gives it at the same place, so the heap's block table and every far block are
 * DOS's, byte for byte. size: the value HEAP_init got, recorded or replayed (RV_FARCORE). */
#define MD_DOS_HEAP_END 0x9FFE4UL
void md_heap_place(int32 size)
{
	uint32_t data = (uint32_t)(MD_DOS_HEAP_END - (uint32_t)size);
	dosmem_set_heap(data - 4, 4);
}

/* main.c's rp_md_shutdown (the replay DOS build's): the temporary object blocks deleted from
 * SAVEGAME, which the runs compare; the music, the timer and the video mode are the port's exit's */
void md_port_rp_shutdown(void)
{
	OBJ_DeleteTmpBlocks();
}

/* replay.c's other files (STATE.OUT, RECORD.OUT, TRACE.OUT): in the session's folder, else in the
 * folder the game runs in */
static void home_path(char *out, size_t n, const char *name)
{
	const char *h = md_rp_out_dir ? md_rp_out_dir : md_game_home();
	snprintf(out, n, "%s/%s", h && h[0] ? h : ".", name);
}

int md_rp_open_in(const char *name)
{
	char p[1100];
	if (!strcmp(name, "REPLAY.IN")) {
		if (!md_rp_replay_path)
			return -1;
		return open(md_rp_replay_path, O_RDONLY | O_BINARY);
	}
	home_path(p, sizeof p, name);
	return open(p, O_RDONLY | O_BINARY);
}

int md_rp_open_out(const char *name, int flags)
{
	char p[1100];
	home_path(p, sizeof p, name);
	return open(p, flags | O_BINARY, 0644);
}

/* replay.c's mode, which the port's main chooses before the game starts (replay.c: RP_OFF 0,
 * RP_RECORD 1, RP_REPLAY 2) */
extern int16 rp_request;
extern int16 rp_blackbox;
void md_rp_set_off(void)
{
	rp_request = 0;
	rp_blackbox = 0;
}
void md_rp_set_record(const char *dir)
{
	md_rp_out_dir = dir;
	rp_request = 1;
	rp_blackbox = 0;
}
/* the black box (port/sys/blackbox.c): RECORD.OUT at file, a host path, no dumps, no stop key */
extern const char *rp_blackbox_name;
void md_rp_set_blackbox(const char *file)
{
	md_rp_out_dir = 0;
	rp_blackbox_name = file;
	rp_request = 1;
	rp_blackbox = 1;
}
void md_rp_set_replay(const char *file, const char *out_dir)
{
	md_rp_replay_path = file;
	md_rp_out_dir = out_dir;
	rp_request = 2;
	rp_blackbox = 0;
}

/* the same, for the player to watch: no dumps */
void md_rp_set_watch(const char *file, const char *out_dir)
{
	md_rp_set_replay(file, out_dir);
	rp_blackbox = 1;
}

/* portable.h's FAR_COPY, which replay.c's dump_far copies through: the port's far pointers are
 * host pointers already */
void port_far_copy(void *dst, const void *src, unsigned n)
{
	memcpy(dst, src, n);
}

/* ---- DGROUP in DOS's layout (the DATA and BSS sections) ----
 *
 * port/game/dgroup_port.c (port/tools/gen_dgroup.py) lists each DOS byte range the port has a
 * counterpart for; this writes them into one image of DS:0..F377, every pointer in DOS's form.
 * What the table leaves out stays 0 (exhume.toml masks those ranges, each with its reason),
 * except DS:0..30h, C0's copyright, which is the same constant as the NULL section's stand-in.
 * Savage Empire's port/game/rpport.c. */
#include <stdlib.h>
#include "dgs.h"
#ifndef MD_DG_SIZE
#define MD_DG_SIZE 0xF378u       /* rpport.h's: DGROUP's size, DS:0..F377 */
#endif

extern const struct dg_ent md_dg_ents[];
extern const unsigned md_dg_nents;
extern const struct dg_fn md_dg_fns[];
extern const unsigned md_dg_nfns;
extern const struct dg_fn *const md_dg_sfns[];
extern const unsigned md_dg_nsfns[];
extern const struct dg_wstr md_dg_wstrs[];

static uint8_t dg_img[MD_DG_SIZE];
struct dg_span { const uint8_t *p; uint32_t n; uint16_t off; };
static struct dg_span *dg_spans;
static unsigned dg_nspans;

static void put16(uint8_t *d, uint16_t v) { d[0] = (uint8_t)v; d[1] = (uint8_t)(v >> 8); }

/* the port's writable copies of literals (mdport.h's WRITABLE_STR), noted when the game makes
 * them, with the literal's DOS offset (md_dg_wstrs) */
#define DG_MAX_WSTR 16
static struct { char *buf; unsigned n; uint16_t off; } dg_wstr[DG_MAX_WSTR];
static unsigned dg_nwstr;

void md_writable(char *buf, const char *init, unsigned n)
{
	unsigned i;
	for (i = 0; i < dg_nwstr; i++)
		if (dg_wstr[i].buf == buf)
			return;
	for (i = 0; md_dg_wstrs[i].init; i++)
		if (!strcmp(md_dg_wstrs[i].init, init) && dg_nwstr < DG_MAX_WSTR) {
			dg_wstr[dg_nwstr].buf = buf;
			dg_wstr[dg_nwstr].n = n;
			dg_wstr[dg_nwstr++].off = md_dg_wstrs[i].off;
			return;
		}
}

/* the host ranges the image's plain bytes come from, to place a near pointer */
static void dg_init(void)
{
	unsigned i;
	if (dg_spans)
		return;
	dg_spans = (struct dg_span *)calloc(md_dg_nents, sizeof *dg_spans);
	for (i = 0; i < md_dg_nents; i++) {
		const struct dg_ent *e = &md_dg_ents[i];
		if (e->kind == K_BYTES) {
			dg_spans[dg_nspans].p = (const uint8_t *)e->p;
			dg_spans[dg_nspans].n = e->len;
			dg_spans[dg_nspans++].off = e->off;
		} else if (e->kind == K_SBYTES) {
			dg_spans[dg_nspans].p = (const uint8_t *)e->ref->p;
			dg_spans[dg_nspans].n = e->ref->n < e->len ? e->ref->n : e->len;
			dg_spans[dg_nspans++].off = e->off;
		}
	}
}

/* a host pointer into the near data as its DOS offset; 0 if it is none of the table's */
static int dg_near_of(const void *p, uint16_t *off)
{
	const uint8_t *q = (const uint8_t *)p;
	unsigned i;
	for (i = 0; i < dg_nwstr; i++)
		if (q >= (const uint8_t *)dg_wstr[i].buf && q < (const uint8_t *)dg_wstr[i].buf + dg_wstr[i].n) {
			*off = (uint16_t)(dg_wstr[i].off + (q - (const uint8_t *)dg_wstr[i].buf));
			return 1;
		}
	for (i = 0; i < dg_nspans; i++)
		if (q >= dg_spans[i].p && q < dg_spans[i].p + dg_spans[i].n) {
			*off = (uint16_t)(dg_spans[i].off + (q - dg_spans[i].p));
			return 1;
		}
	return 0;
}

static void dg_put_near(uint8_t *d, const void *p)
{
	uint16_t off;
	if (!p)
		put16(d, 0);
	else if (dg_near_of(p, &off))
		put16(d, off);
	else
		put16(d, 0xFFFF);              /* a string literal or other host memory */
}

/* the music driver: music.c's pointers into STRAX.DRV's loaded entry, DOS's segment:offset there
 * (MK_FP(FP_SEG(drvCode), header word)); the port's entries are runtime/wou/strax.c's functions,
 * its struct tDrvInfo strax.c's own (CS:0014 in DOS) */
extern uint16 far *drvCode;
static int dg_music(uint8_t *d, const void *p)
{
	static const struct { const void *f; int w; } ent[] = {
		{(const void *)STRAX_init, 1}, {(const void *)STRAX_loadBank, 2}, {(const void *)STRAX_shutdown, 3},
		{(const void *)STRAX_timer, 4}, {(const void *)STRAX_note, 5}, {(const void *)STRAX_controller, 6},
		{(const void *)STRAX_pitchBend, 7}, {(const void *)STRAX_program, 8}, {(const void *)STRAX_setPort, 9},
	};
	long l;
	unsigned i;
	uint16_t seg;
	if (!drvCode || !p)
		return 0;
	l = dos_linear(drvCode);
	seg = (uint16_t)(l >> 4);
	for (i = 0; i < sizeof ent / sizeof ent[0]; i++)
		if (p == ent[i].f) {
			put16(d, drvCode[ent[i].w]);
			put16(d + 2, seg);
			return 1;
		}
	if (p == STRAX_init()) {
		put16(d, 0x14);
		put16(d + 2, seg);
		return 1;
	}
	/* into the loaded entry (STRAX.DRV's AdLib entry is 3838 bytes in Savage Empire) */
	if (dos_linear(p) >= l && dos_linear(p) < l + 3838) {
		put16(d, (uint16_t)(dos_linear(p) - (long)seg * 16));
		put16(d + 2, seg);
		return 1;
	}
	return 0;
}

int EMS_isVirtual(void far *p);
const void *mcga_info_ptr(void);
static void dg_put_far(uint8_t *d, const void *p)
{
	long l;
	uint16_t off;
	if (!p) {
		put16(d, 0);
		put16(d + 2, 0);
		return;
	}
	if (dg_music(d, p))
		return;
	if (p == mcga_info_ptr() && GrDriver.p) {
		/* the tGr block (GrInfo): DOS's is in the graphics driver's segment at offset 52h */
		l = dos_linear(GrDriver.p);
		put16(d, (uint16_t)(0x52 + (l & 15)));
		put16(d + 2, (uint16_t)(l >> 4));
		return;
	}
	if (EMS_isVirtual((void far *)p)) {  /* an EMS virtual pointer: its segment and offset kept whole */
		uint64_t v = (uint64_t)(uintptr_t)p;
		put16(d, (uint16_t)v);
		put16(d + 2, (uint16_t)(v >> 16));
		return;
	}
	l = dos_linear(p);
	if (l >= 0) {                       /* the DOS arena: normalised, as FP_SEG and FP_OFF */
		put16(d, (uint16_t)(l & 15));
		put16(d + 2, (uint16_t)(l >> 4));
	} else if (dg_near_of(p, &off)) {   /* the near data: DGROUP, which is segment 0 here */
		put16(d, off);
		put16(d + 2, 0);
	} else {
		put16(d, 0xFFFF);
		put16(d + 2, 0xFFFF);
	}
}

static void dg_put_code(uint8_t *d, const void *f)
{
	unsigned i, t;
	if (dg_music(d, f))
		return;
	for (i = 0; f && i < md_dg_nfns; i++)
		if (md_dg_fns[i].f == f) {
			put16(d, md_dg_fns[i].off);
			put16(d + 2, md_dg_fns[i].seg);
			return;
		}
	for (t = 0; f && md_dg_sfns[t]; t++)
		for (i = 0; i < md_dg_nsfns[t]; i++)
			if (md_dg_sfns[t][i].f == f) {
				put16(d, md_dg_sfns[t][i].off);
				put16(d + 2, md_dg_sfns[t][i].seg);
				return;
			}
	put16(d, f ? 0xFFFF : 0);
	put16(d + 2, f ? 0xFFFF : 0);
}

/* union tHandler GrDriver: the entry number of the graphics driver's last call (gr.h's port branch
 * keeps it in wou_gr_entry, as DOS's call leaves it in the offset word) and the driver's segment */
extern unsigned short wou_gr_entry;
static void dg_put_handler(uint8_t *d, const void *base, unsigned short entry)
{
	long l = base ? dos_linear(base) : -1;
	put16(d, entry);
	put16(d + 2, l >= 0 ? (uint16_t)(l >> 4) : 0);
}

const uint8_t *md_rp_dgroup(void)
{
	unsigned i, k, n;
	dg_init();
	memset(dg_img, 0, sizeof dg_img);
	memcpy(dg_img, port_null_copy(0), 0x31);
	/* a writable literal: its text until the game has made the copy (DOS's is in place from the
	 * start), then the copy */
	for (i = 0; md_dg_wstrs[i].init; i++)
		memcpy(dg_img + md_dg_wstrs[i].off, md_dg_wstrs[i].init, strlen(md_dg_wstrs[i].init) + 1);
	for (i = 0; i < dg_nwstr; i++)
		memcpy(dg_img + dg_wstr[i].off, dg_wstr[i].buf, dg_wstr[i].n);
	for (i = 0; i < md_dg_nents; i++) {
		const struct dg_ent *e = &md_dg_ents[i];
		uint8_t *d = dg_img + e->off;
		switch (e->kind) {
		case K_BYTES:
			memcpy(d, e->p, e->len);
			break;
		case K_FAR:
			dg_put_far(d, *(void *const *)e->p);
			break;
		case K_NEAR:
			dg_put_near(d, *(void *const *)e->p);
			break;
		case K_CODE:
			dg_put_code(d, *(void *const *)e->p);
			break;
		case K_RAND: {
			uint32_t s = wou_rand_seed();
			put16(d, (uint16_t)s);
			put16(d + 2, (uint16_t)(s >> 16));
			break;
		}
		case K_SBYTES:
			memcpy(d, e->ref->p, e->ref->n < e->len ? e->ref->n : e->len);
			break;
		case K_HGR:
			dg_put_handler(d, *(void *const *)e->p, wou_gr_entry);
			break;
		case K_SNEAR:
		case K_SFAR:
			n = e->ref->n / sizeof(void *);
			for (k = 0; k < n && (k + 1) * (e->kind == K_SNEAR ? 2u : 4u) <= e->len; k++) {
				const void *p = ((void *const *)e->ref->p)[k];
				if (e->kind == K_SNEAR)
					dg_put_near(d + 2 * k, p);
				else
					dg_put_far(d + 4 * k, p);
			}
			break;
		}
	}
	return dg_img;
}

/* DS:off's byte as DOS holds it now (SRC/mdport.h's DOS_BYTE): for the game's reads past the end
 * of an initialised table, which in DOS land on the next variable and on the host on whatever the
 * compiler put there (docs/CODE_REVIEW.md, CR-021, CR-022, CR-041, CR-043, CR-049). A byte of an
 * byte of the table's spans (initialised arrays, and the BSS's, DOS's offsets mapped to md_bss) is
 * read in place; anything else (a pointer) from the image the dumps build (md_rp_dgroup), a slow
 * path only these rare reads take. */
unsigned char md_dos_byte(unsigned off)
{
	unsigned i;
	off &= 0xFFFF;
	dg_init();
	for (i = 0; i < dg_nspans; i++)
		if (off >= dg_spans[i].off && off < dg_spans[i].off + dg_spans[i].n)
			return dg_spans[i].p[off - dg_spans[i].off];
	if (off < MD_DG_SIZE)
		return md_rp_dgroup()[off];
	return 0;                           /* the stack, above DGROUP's end: not modelled */
}

/* where the port keeps DS:off's byte, for the game's writes past the end of a table (SRC/mdport.h's
 * md_dos_byte_at: SubMov's MovePts[objNum] for an object above FFh, docs/CODE_REVIEW.md CR-076). DOS's
 * write lands on the next variable; the port's variables lie apart differently (its far pointers
 * are 8 bytes). Only a byte of the plain spans is writable here; 0 for anything else (a pointer:
 * the write is dropped) */
unsigned char *md_dos_byte_at(unsigned off)
{
	unsigned i;
	off &= 0xFFFF;
	dg_init();
	for (i = 0; i < dg_nspans; i++)
		if (off >= dg_spans[i].off && off < dg_spans[i].off + dg_spans[i].n)
			return (unsigned char *)dg_spans[i].p + (off - dg_spans[i].off);
	return 0;
}

/* the string at DS:off as DOS holds it (SRC/mdport.h's DOS_NEARSTR: a near pointer read past a
 * table of strings): up to its 0, or 255 characters; the stack reads as "" */
const char *md_dos_str(unsigned off)
{
	static char buf[256];
	unsigned i;
	for (i = 0; i < sizeof buf - 1 && (buf[i] = (char)md_dos_byte(off + i)) != 0; i++)
		;
	buf[i] = 0;
	return buf;
}

/* GAME.EXE's DGROUP as DOS loads it, for a run of GAME.EXE after another program in the same
 * process (port/sys/portmain.c's program_data): every entry of the table above, each object as
 * the host keeps it, kept before the first program runs (0) and given back at an exec (1). The
 * literals the game writes into get their text back; the random generator its state (main
 * seeds it anew anyway) */
void osi_rand_state(uint16_t *lo, uint16_t *hi);
void osi_rand_set_state(uint16_t lo, uint16_t hi);

static size_t dg_keep_size(const struct dg_ent *e, const void **from)
{
	switch (e->kind) {
	case K_BYTES:
		*from = e->p;
		return e->p ? e->len : 0;
	case K_FAR: case K_NEAR: case K_CODE: case K_HGR:
		*from = e->p;
		return e->p ? sizeof(void *) : 0;
	case K_SBYTES: case K_SNEAR: case K_SFAR:
		*from = e->ref ? e->ref->p : 0;
		return e->ref && e->ref->p ? e->ref->n : 0;
	}
	*from = 0;
	return 0;
}

void md_dg_keep(int restore)
{
	static uint8_t *saved;
	static uint16_t rlo, rhi;
	size_t total = 0, at = 0, n;
	const void *from;
	unsigned i, j;

	for (i = 0; i < md_dg_nents; i++)
		total += dg_keep_size(&md_dg_ents[i], &from);
	if (!restore) {
		free(saved);
		saved = malloc(total ? total : 1);
		if (!saved)
			return;
		for (i = 0; i < md_dg_nents; i++)
			if ((n = dg_keep_size(&md_dg_ents[i], &from)) != 0) {
				memcpy(saved + at, from, n);
				at += n;
			}
		osi_rand_state(&rlo, &rhi);
		return;
	}
	if (!saved)
		return;
	for (i = 0; i < md_dg_nents; i++)
		if ((n = dg_keep_size(&md_dg_ents[i], &from)) != 0) {
			memcpy((void *)from, saved + at, n);
			at += n;
		}
	osi_rand_set_state(rlo, rhi);
	for (i = 0; i < dg_nwstr; i++)
		for (j = 0; md_dg_wstrs[j].init; j++)
			if (md_dg_wstrs[j].off == dg_wstr[i].off) {
				memcpy(dg_wstr[i].buf, md_dg_wstrs[j].init, dg_wstr[i].n);
				break;
			}
}
