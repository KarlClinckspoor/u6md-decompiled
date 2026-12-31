/* MARTIAN.EXE in the port: the Turbo C library calls its C makes that GAME.EXE's does not (Savage
 * Empire's port/savage/srun.c is the model, Ultima VI's port/u/osilib/conio.c and urun.c before
 * it). Not renamed: GAME.EXE's port has none of these names (mport.h maps time, clock, gettime,
 * delay, open, read, write, close, fopen, fread and fclose to the m_ functions here, for
 * MARTIAN.EXE's sources only). MARTIAN.EXE's keys are read live (not recorded).
 *
 * kbhit, getch: Turbo C's are DOS functions 0Bh (input status: -1 when a character is there) and
 * 07h (a character, no echo). DOS takes the BIOS word (int 16h AH=0) and gives its ASCII byte; for
 * a key without one (ASCII 0; E0h, the enhanced keyboard's grey keys) it gives 0 and keeps the scan
 * code for the next call: the next getch returns it at once, and kbhit says a character is there.
 * Both are poll points: the platform pumped (which presents the screen), the busy-poll throttle of
 * runtime/wou/timer.c. */
#include "osi.h"
#include "plat.h"
#include "dosint.h"
#include "dosmem.h"
#include "dosfs.h"
#include "vgadac.h"
#include "video.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>

/* the host's own calls here, not mport.h's mapping of MARTIAN.EXE's */
#undef time
#undef clock
#undef gettime
#undef delay
#undef open
#undef read
#undef write
#undef close
#undef fopen
#undef fread
#undef fclose

static int pending = -1;   /* the scan code of an extended key, for the next getch */
static uint16_t ahead;     /* a word taken by kbhit, for getch */

/* --feed-dos SCRIPT (tests): KEYFEED.COM's mode dos (tools/md/keyfeed.py) in the port. SCRIPT is
 * "GAP:BYTE ..." (decimal, hex), keyfeed.parse_keys(..., 'dos')'s entries. kbhit says "a key"
 * once it has been asked GAP times since the last key was read (counting the "no"s), getch gives
 * the byte at once; a key without ASCII is two entries, 0 then the scan code. An entry of 100h is
 * no key: that kbhit dumps the screen (--dump-screens) and says "no" too. So the port is
 * typed at the polls DOS was, whatever the host's speed. With the script used up, the keyboard is
 * the host's (KEYFEED says "no key" for ever then: a test ends before). */
static struct { uint16_t gap, b; } *feed;
#define FEED_POLL_MS 25    /* --video: a poll's time, as GAME.EXE's (runtime/wou/timer.c) */
static int feed_n, feed_i, feed_cnt;

void m_set_feed(const char *script)
{
	const char *p = script;
	int cap = 0;

	while (p && *p) {
		char *e;
		unsigned long g, b;
		while (*p == ' ')
			p++;
		if (!*p)
			break;
		g = strtoul(p, &e, 10);
		if (*e != ':')
			break;
		b = strtoul(e + 1, &e, 16);
		if (feed_n == cap) {
			cap = cap ? cap * 2 : 64;
			feed = realloc(feed, (size_t)cap * sizeof *feed);
		}
		feed[feed_n].gap = (uint16_t)g;
		feed[feed_n++].b = (uint16_t)b;
		p = e;
	}
}

/* --dump-screens FILE (tests): at each key read from the feed, before it is given, and at each
 * entry of the feed that is no key, the screen
 * (A000:0000, 64000 bytes) and the DAC (768 bytes, 6 bits each) appended to FILE, as KEYFEED.COM's
 * dump does in DOS (tools/md/keyfeed.py; rp.py martian-screens compares the two) */
static const char *dump_path;

void m_set_dump(const char *path)
{
	FILE *f = fopen(path, "wb");
	if (f)
		fclose(f);
	dump_path = path;
}

static void dump_screen(void)
{
	FILE *f;
	if (!dump_path || !(f = fopen(dump_path, "ab")))
		return;
	fwrite(dos_mk_fp(0xA000, 0), 1, 64000, f);
	fwrite(vga_palette, 1, 768, f);
	fclose(f);
}

static uint16_t take_key(void)
{
	return plat_key_available() ? plat_key_get() : 0;
}

int kbhit(void)
{
	plat_pump();
	if (feed_i < feed_n) {
		if (feed_cnt >= feed[feed_i].gap) {
			if (feed[feed_i].b != 0x100)
				return -1;
			dump_screen();
			feed_i++;
			feed_cnt = 0;
			return 0;
		}
		feed_cnt++;
		return 0;
	}
	if (pending >= 0 || ahead) {
		osi_poll_idle(1);
		return -1;
	}
	ahead = take_key();
	osi_poll_idle(ahead != 0);
	return ahead ? -1 : 0;
}

int getch(void)
{
	uint16_t w;
	uint8_t al;

	if (feed_i < feed_n) {
		/* --video (a live run): a key read by getch without kbhit's polls first waits out what
		 * is left of its gap, FEED_POLL_MS a poll, so that the video shows the screen it is
		 * typed at. Without --video, as KEYFEED.COM: at once */
		while (video_recording() && feed_cnt < feed[feed_i].gap && !plat_quit_requested()) {
			plat_sleep_ms(FEED_POLL_MS);
			plat_pump();
			feed_cnt++;
		}
		plat_pump();
		dump_screen();
		feed_cnt = 0;
		return (uint8_t)feed[feed_i++].b;
	}
	if (pending >= 0) {
		w = (uint16_t)pending;
		pending = -1;
		return w;
	}
	for (;;) {
		if (ahead) {
			w = ahead;
			ahead = 0;
			break;
		}
		plat_pump();
		w = take_key();
		if (w)
			break;
		plat_sleep_ms(1);
	}
	osi_poll_idle(1);
	al = (uint8_t)w;
	if (al == 0xE0 && (w >> 8) != 0)
		al = 0;
	if (al == 0) {
		pending = (uint8_t)(w >> 8);
		return 0;
	}
	return al;
}

/* control-break (main's ctrlbrk(Quit), setcbrk(0)): the window's close button ends the program
 * (plat_quit_requested) */
void ctrlbrk(int (*handler)(void))
{
	(void)handler;
}

int setcbrk(int value)
{
	return value;
}

/* the vertical retrace: wait for the next frame of a fixed 70.086 Hz grid (Ultima VI's port's
 * frame clock), pumping the platform, so that loops paced by it keep the original's speed
 * (TM.DRV's dissolve, +2C) */
void m_wait_retrace(void)
{
	uint64_t now = plat_real_ms();
	uint64_t frame = now * 70086u / 1000000u;
	uint64_t next_ms = ((frame + 1) * 1000000u + 70085u) / 70086u;

	plat_pump();
	while ((now = plat_real_ms()) < next_ms) {
		if (next_ms - now > 1)
			plat_sleep_ms(1);
	}
}

/* ---- the clock ----
 * Turbo C's time() is getdate (int 21h 2Ah) and gettime (2Ch) turned into seconds (dostounix);
 * gettime is 2Ch. The port's DOS clock is runtime/wou/dosint.c's (the host's, or --date's fixed
 * one). --clock-tick N (tests) makes the fixed one go on as KEYFEED.COM's tick does
 * (tools/md/keyfeed.py): a second every N calls of 2Ch, the seconds carried into the minutes and
 * the hours, never into a new day. MARTIAN.EXE's Calibrate waits for time() to change and counts
 * calls until it changes again: N - 1, in every run (rp.py chargen's tick, 3000: machineSpeed 1).
 * clock() is the BIOS's tick count (int 1Ah) since the program started, 18.2 a second: here from
 * the port's millisecond clock. */
static unsigned clock_tick;          /* 0: the clock as dosint.c gives it */
static unsigned tick_calls;          /* calls of 2Ch since the last second */
static int tick_set;                 /* the time of day below is taken */
static uint8_t tick_h, tick_m, tick_s, tick_hund;

void m_set_clock_tick(unsigned n)
{
	clock_tick = n;
}

static void time_2ch(uint8_t *h, uint8_t *m, uint8_t *s, uint8_t *hund)
{
	if (!clock_tick) {
		dos_time_live(h, m, s, hund);
		return;
	}
	if (!tick_set) {
		dos_time_live(&tick_h, &tick_m, &tick_s, &tick_hund);
		tick_hund = 0;
		tick_set = 1;
	}
	if (++tick_calls >= clock_tick) {
		tick_calls = 0;
		if (++tick_s >= 60) {
			tick_s = 0;
			if (++tick_m >= 60) {
				tick_m = 0;
				tick_h++;         /* (no new day) */
			}
		}
	}
	*h = tick_h;
	*m = tick_m;
	*s = tick_s;
	*hund = tick_hund;
}

void m_gettime(struct time *t)
{
	uint8_t h, m, s, hund;

	time_2ch(&h, &m, &s, &hund);
	t->ti_hour = h;
	t->ti_min = m;
	t->ti_sec = s;
	t->ti_hund = hund;
}

/* days from 1970-01-01 to y-m-d (the civil calendar) */
static int32_t days_from_civil(int y, unsigned m, unsigned d)
{
	int32_t era;
	unsigned yoe, doy, doe;

	y -= m <= 2;
	era = (y >= 0 ? y : y - 399) / 400;
	yoe = (unsigned)(y - era * 400);
	doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + (int32_t)doe - 719468;
}

/* Turbo C's time(): seconds since 1970 of the date and time of day (Borland's dostounix also
 * takes off its time zone, 5 hours by default: MARTIAN.EXE only compares times, so the port's
 * seconds are UTC's) */
int32_t m_time(int32_t *t)
{
	uint16_t y;
	uint8_t mo, d, wd, h, m, s, hund;
	int32_t v;

	dos_date_live(&y, &mo, &d, &wd);
	time_2ch(&h, &m, &s, &hund);
	v = days_from_civil(y, mo, d) * 86400 + h * 3600 + m * 60 + s;
	if (t)
		*t = v;
	return v;
}

/* clock(): BIOS ticks since the start (1193180 / 65536 a second). With --clock-tick, 0: KEYFEED's
 * int 1Ah gives the count of the starting time of day and never moves it (tools/md/keyfeed.py), so
 * what MARTIAN.EXE times with clock() (CreateCharacter's text cursor, the dialogue's animation) is
 * the DOS run's */
static uint32_t clock_start_ms;
static int clock_started;

int32_t m_clock(void)
{
	uint32_t ms;

	if (clock_tick)
		return 0;
	if (!clock_started) {
		clock_started = 1;
		clock_start_ms = plat_ms();
	}
	ms = plat_ms() - clock_start_ms;
	return (int32_t)((uint64_t)ms * 1193180u / 65536000u);
}

/* delay(ms): Turbo C's calibrated loop; here a wait that pumps the platform */
void m_delay(unsigned ms)
{
	uint32_t end = plat_ms() + ms;

	for (;;) {
		uint32_t now;
		plat_pump();
		now = plat_ms();
		if ((int32_t)(end - now) <= 0 || plat_quit_requested())
			break;
		plat_sleep_ms(end - now > 2 ? 2 : end - now);
	}
}

/* ---- files: Turbo C's handle calls and stdio's, as DOS does them (the port's DOS file system,
 * runtime/sys/dosfs.c: the game folder, the home folder's SAVEGAME over it). CreateCharacter
 * reads and writes savegame\objlist with open, read, write, close; Endgame reads it with fopen,
 * fread, fclose. A DOS handle is a small number, as in DOS (-1 on failure). */
int m_open(const char *path, int flags, ...)
{
	int16_t h;

	if (dosfs_open(path, flags & 3, &h) != 0)
		return -1;
	return h;
}

int m_read(int fd, void *buf, unsigned len)
{
	uint16_t done;

	if (dosfs_read((int16_t)fd, buf, (uint16_t)len, &done) != 0)
		return -1;
	return done;
}

int m_write(int fd, const void *buf, unsigned len)
{
	uint16_t done;

	if (dosfs_write((int16_t)fd, buf, (uint16_t)len, &done) != 0)
		return -1;
	return done;
}

int m_close(int fd)
{
	return dosfs_close((int16_t)fd) != 0 ? -1 : 0;
}

/* fopen, to read (palfile.c's palettes, Endgame's savegame\objlist): the host's stream on the file
 * the DOS name resolves to (the home folder's SAVEGAME over the game folder, dosfs.c); fseek, fread
 * and fclose are then the host's */
FILE *m_fopen(const char *path, const char *mode)
{
	const char *host;

	if (mode[0] != 'r' || strchr(mode, '+')) {
		plat_log("MARTIAN: fopen(%s, %s): only reading is ported", path, mode);
		return 0;
	}
	host = dosfs_host_path(path);
	return host ? fopen(host, "rb") : 0;
}
