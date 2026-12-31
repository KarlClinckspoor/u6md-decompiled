/* replaces C0M.OBJ's start-up: the port's main (Savage Empire's port/sys/portmain.c is the model).
 * It finds the game, sets up the files and replay.c's mode, opens the window and runs GAME.EXE's
 * own main (renamed game_main by compat.h).
 *
 *   md [--data DIR] [--home DIR] [--record DIR] [--dos-replay FILE] [--replay NAME] [--hidden] [--scale N]
 *      [--fullscreen] [--no-aspect] [--no-integer] [--no-audio] [--screenshot FILE] [--run-ms N]
 *      [--keys SCRIPT] [--cpuspeed N] [--game] [--game-args ARGS] [--game-arg ARG] [--date DATE]
 *      [--no-recording] [--recording] [--journey FILE] [--help]
 *
 * It starts with MARTIAN.EXE (port/martian: the title, the introduction, the menu, character
 * creation, the ending), which runs GAME.EXE, as in DOS. Each
 * GAME.EXE session is recorded (the black box, port/sys/blackbox.c). */
#include "dosfs.h"
#include "dosmem.h"
#include "dosint.h"
#include "osi.h"
#include "fixes.h"
#include "rtfixes.h"
#include "plat.h"
#include "hostfs.h"
#include "overlay.h"
#include "savekeep.h"
#include "settings.h"
#include "gfx/mcga.h"
#include "video.h"
#include "blackbox.h"
#include "jrnfile.h"
#include "session.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int game_main(int argc, char **argv);
void md_rp_set_off(void);
void md_rp_set_record(const char *dir);
void md_rp_set_replay(const char *file, const char *out_dir);
void md_rp_set_watch(const char *file, const char *out_dir);
void md_rp_set_blackbox(const char *file);

static uint8_t font[2048];
static const char *screenshot_path;
static int hidden;
static uint32_t run_ms;	/* --run-ms: end the session after this long (tests) */
static char game_home[1100];
void port_exit(int code);

/* the folder the game's writes go to and its reads look in first (rpport.c's files too) */
const char *md_game_home(void)
{
	return game_home;
}

/* files that mark the game folder */
static const char *const marks[] = {"MAPTILES.VGA", "MDPAL", "BASETILE", "OBJTILES.VGA", "SYSTEM.LZC", 0};

static int is_game_folder(const char *dir)
{
	int i;
	if (!dir || !dir[0] || !hostfs_is_dir(dir))
		return 0;
	if (dosfs_init(dir, plat_home_dir()) != 0)
		return 0;
	for (i = 0; marks[i]; i++)
		if (!dosfs_exists(marks[i]))
			return 0;
	return 1;
}

static const char *find_game(const char *given)
{
	static const char *const guesses[] = {
		".", "MARTIAN", "gamedata/MARTIAN", "gamedata", "..", "../gamedata/MARTIAN",
#ifdef _WIN32
		"C:\\GOG Games\\Worlds of Ultima - Martian Dreams\\MARTIAN",
		"C:\\Program Files (x86)\\GOG Galaxy\\Games\\Worlds of Ultima - Martian Dreams\\MARTIAN",
#endif
		0};
	static char buf[1100];
	const char *env = getenv("MD_DATA");
	int i;
	if (given)
		return is_game_folder(given) ? given : 0;
	if (env && is_game_folder(env))
		return env;
	if (settings.data[0] && is_game_folder(settings.data))
		return settings.data;
	for (i = 0; guesses[i]; i++)
		if (is_game_folder(guesses[i]))
			return guesses[i];
	for (i = 0; guesses[i]; i++) {
		hostfs_join(buf, sizeof buf, plat_base_dir(), guesses[i]);
		if (is_game_folder(buf))
			return buf;
	}
	return 0;
}

/* The two programs in one process, as DOS runs them one after the other (Savage Empire's
 * port/sys/portmain.c): MARTIAN.EXE (port/martian, its names M_*) runs GAME.EXE (the main menu's
 * execl); GAME.EXE runs MARTIAN.EXE without a character (main.c) and for the ending (cutscene.c,
 * "martian.exe !"). An exec jumps back to main, which runs the program asked for, from a fresh DOS
 * arena, with its command line. A recording or a replay is GAME.EXE's alone: an exec ends it. */
enum { PROG_MARTIAN, PROG_GAME };
int M_main(int argc, char **argv);
static jmp_buf prog_jmp;
static int next_prog = -1;
static int next_argc;
static char next_args[8][128];
static char *next_argv[9];
static int session_only_game;          /* --dos-replay, --record: GAME.EXE alone */
static int cut_short;                  /* --run-ms ended the run */
static int exit_on_exec;               /* --exit-on-exec: an exec ends the run (tests) */
static int exec_limit, exec_count;     /* --exec-limit N: the Nth exec ends the run (tests) */

void kbd_set_feed(const char *script); /* runtime/wou/kbd.c: KEYFEED's mode bios (GAME's KBD_GetKey) */
extern int wou_ems_alloc_follows;      /* runtime/wou/ems.c */
void m_set_feed(const char *script);   /* port/martian/mrun.c: its mode dos (MARTIAN's kbhit, getch) */
void m_set_dump(const char *path);     /* port/martian/mrun.c: the screen at each fed key */
void m_set_clock_tick(unsigned n);     /* port/martian/mrun.c: KEYFEED's tick of the fixed clock */

/* Each program starts with its data as DOS loads it, as it was before the first program ran:
 * GAME.EXE's whole DGROUP (port/game/rpport.c's md_dg_keep, over the replay dumps' table: its
 * initialised data, its BSS and the shared library's: music.c, LZC.C, HEAP.C, whose initial values
 * are the same in both programs), MARTIAN.EXE's own variables (mkeep.c, from
 * port/tools/gen_martian.py), both BSS blocks zeroed (C0's start-up) and the port's C of the
 * library's assembly (ems.c, pit.c, dosfile.c). 0 keeps that data at the start, 1 gives it back at
 * an exec. What stands for the machine stays as the program before left it: the EMM's pages, the
 * interrupt vectors, the AdLib chip, the files. */
extern uint8_t md_bss[], m_bss[];
extern const unsigned md_bss_size, m_bss_size;
void ems_program_reset(void);
void pit_program_reset(void);
void dosfile_program_reset(void);
void md_dg_keep(int restore);          /* port/game/rpport.c: GAME.EXE's DGROUP (its whole table) */
void m_program_data(int restore);      /* port/martian/mkeep.c: MARTIAN.EXE's own variables */

static void program_data(int restore)
{
	md_dg_keep(restore);
	m_program_data(restore);
	if (restore) {
		memset(md_bss, 0, md_bss_size);
		memset(m_bss, 0, m_bss_size);
		ems_program_reset();
		pit_program_reset();
		dosfile_program_reset();
	}
}

static int is_prog(const char *path, const char *name)
{
	const char *b = path, *p;
	for (p = path; *p; p++)
		if (*p == '\\' || *p == '/' || *p == ':')
			b = p + 1;
	for (; *b && *name; b++, name++)
		if ((*b >= 'a' && *b <= 'z' ? *b - 32 : *b) != (*name >= 'a' && *name <= 'z' ? *name - 32 : *name))
			return 0;
	return *b == 0 && *name == 0;
}

static void on_exec(const char *path, int argc, const char *const *argv)
{
	int i, prog;

	if (is_prog(path, "GAME.EXE"))
		prog = PROG_GAME;
	else if (is_prog(path, "MARTIAN.EXE"))
		prog = PROG_MARTIAN;
	else {
		plat_log("the game asked to run %s, which the port does not have: it fails as in DOS", path);
		return;
	}
	if (exec_limit && ++exec_count >= exec_limit) {
		plat_log("exec %d: %s, the run ends (--exec-limit)", exec_count, prog == PROG_GAME ? "GAME.EXE" : "MARTIAN.EXE");
		port_exit(0);
	}
	if (session_only_game || exit_on_exec) {
		plat_log("the game asked to run %s: a recording or a replay ends there", path);
		port_exit(0);
	}
	/* the black box: GAME.EXE's session ends here; a GAME.EXE to come is recorded by a new
	 * process (port/sys/blackbox.c) */
	bb_close(0);
	jrn_end(0);
	if (prog == PROG_GAME && bb_enabled())
		bb_restart_game(argc, (char **)argv);
	/* argv: the program's own name (DOS gives the program its path as argv[0], whatever execl's
	 * arg0: MARTIAN.EXE's execl("game.exe", 0) passes none), then the arguments */
	{
		static char tmp[8][128];
		int n = 1;
		for (i = 1; i < argc && i < 8 && argv[i]; i++, n++)
			snprintf(tmp[i], sizeof tmp[i], "%s", argv[i]);
		snprintf(next_args[0], sizeof next_args[0], "%s", prog == PROG_GAME ? "GAME.EXE" : "MARTIAN.EXE");
		next_argv[0] = next_args[0];
		for (i = 1; i < n; i++) {
			memcpy(next_args[i], tmp[i], sizeof next_args[i]);
			next_argv[i] = next_args[i];
		}
		next_argc = n;
		next_argv[next_argc] = 0;
	}
	next_prog = prog;
	longjmp(prog_jmp, 1);
}

static void write_screenshot(const char *path)
{
	/* a 320x200 8-bit BMP of what is on the screen */
	static uint8_t px[320 * 200], pal[768];
	FILE *f;
	uint8_t hdr[54 + 1024];
	int y, i;
	uint32_t size = 54 + 1024 + 320 * 200;
	if (plat_video_capture(px, pal) != 0 || !(f = fopen(path, "wb")))
		return;
	memset(hdr, 0, sizeof hdr);
	hdr[0] = 'B'; hdr[1] = 'M';
	hdr[2] = (uint8_t)size; hdr[3] = (uint8_t)(size >> 8); hdr[4] = (uint8_t)(size >> 16);
	hdr[10] = (uint8_t)(54 + 1024); hdr[11] = (uint8_t)((54 + 1024) >> 8);
	hdr[14] = 40; hdr[18] = 0x40; hdr[19] = 1; hdr[22] = 200; hdr[26] = 1; hdr[28] = 8;
	hdr[47] = 1;	/* 256 colours */
	for (i = 0; i < 256; i++) {
		hdr[54 + i * 4 + 2] = (uint8_t)(pal[i * 3] << 2 | pal[i * 3] >> 4);
		hdr[54 + i * 4 + 1] = (uint8_t)(pal[i * 3 + 1] << 2 | pal[i * 3 + 1] >> 4);
		hdr[54 + i * 4 + 0] = (uint8_t)(pal[i * 3 + 2] << 2 | pal[i * 3 + 2] >> 4);
	}
	fwrite(hdr, 1, sizeof hdr, f);
	for (y = 199; y >= 0; y--)
		fwrite(px + y * 320, 1, 320, f);
	fclose(f);
}

/* Called by the game's exit (compat.h renames exit to port_exit), and by replay.c's at the end of
 * a replay or a --record session. */
void port_exit(int code)
{
	bb_close(0);
	/* a replay the player closed, or --run-ms ended, did not reach the end of its log */
	jrn_end(osi_replaying() && !plat_quit_requested() && !cut_short);
	if (!code && jrn_differs())
		code = 3;
	if (screenshot_path)
		write_screenshot(screenshot_path);
	video_pump();	/* the frames up to the end */
	video_close();
	plat_shutdown();
	session_end();
	exit(code);
}

/* --keys "MS:KEY MS:KEY ...": keys typed at those times (tests), each one once the game has taken
 * the one before (KBD_GetKey(1) keeps only the last key). KEY: a character, or up down left right
 * enter esc space bksp tab, f1..f12, ^x for Ctrl+x. */
static const char *key_script;
static const char scan_row[] = "1234567890-=\0\0qwertyuiop[]\0\0asdfghjkl;'`\0\\zxcvbnm,./";

static uint16_t bios_word(const char *k, size_t n)
{
	static const struct { const char *name; uint16_t w; } named[] = {
		{"up", 0x4800}, {"down", 0x5000}, {"left", 0x4B00}, {"right", 0x4D00},
		{"enter", 0x1C0D}, {"esc", 0x011B}, {"space", 0x3920}, {"bksp", 0x0E08}, {"tab", 0x0F09},
		{0, 0}};
	int i;
	if (n == 1) {
		char c = *k, lc = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c);
		for (i = 0; i < (int)sizeof scan_row - 1; i++)
			if (scan_row[i] && scan_row[i] == lc)
				return (uint16_t)((i + 2) << 8 | (unsigned char)c);
		return (unsigned char)c;
	}
	for (i = 0; named[i].name; i++)
		if (strlen(named[i].name) == n && !strncmp(named[i].name, k, n))
			return named[i].w;
	if (n == 2 && k[0] == '^') {
		uint16_t w = bios_word(k + 1, 1);
		return (uint16_t)((w & 0xff00) | ((w & 0x1f)));
	}
	if (n >= 2 && (k[0] == 'f' || k[0] == 'F')) {
		int f = atoi(k + 1);
		if (f >= 1 && f <= 10)
			return (uint16_t)((0x3A + f) << 8);
		if (f == 11 || f == 12)
			return (uint16_t)((0x57 + f - 11) << 8);
	}
	return 0;
}

static void run_key_script(void)
{
	while (key_script && *key_script) {
		const char *p = key_script, *colon, *end;
		unsigned long at;
		while (*p == ' ')
			p++;
		if (!*p) {
			key_script = 0;
			return;
		}
		at = strtoul(p, 0, 10);
		if (plat_real_ms() < at || plat_key_available())
			return;
		colon = strchr(p, ':');
		if (!colon) {
			key_script = 0;
			return;
		}
		end = strchr(colon + 1, ' ');
		if (!end)
			end = colon + 1 + strlen(colon + 1);
		plat_push_key(bios_word(colon + 1, (size_t)(end - colon - 1)));
		key_script = end;
	}
}

#ifdef _WIN32
/* a crash on Windows: the exception, its address and the return addresses on the stack, as offsets
 * into md.exe, in mdport.log (addr2line -f -e md.exe 0xOFFSET names them) */
static LONG WINAPI on_crash(EXCEPTION_POINTERS *e)
{
	uintptr_t base = (uintptr_t)GetModuleHandleA(0), lo, hi;
	IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
	int i, n = 0;

	lo = base;
	hi = base + nt->OptionalHeader.SizeOfImage;
	plat_log("crash: exception %08lX at %p (md.exe at %p)", (unsigned long)e->ExceptionRecord->ExceptionCode,
		e->ExceptionRecord->ExceptionAddress, (void *)base);
#ifdef _WIN64
	{
		/* the words on the crashed stack that point into md.exe: its return addresses (and some
		 * stale ones) */
		uintptr_t *sp = (uintptr_t *)e->ContextRecord->Rsp;
		plat_log("crash: rip md.exe+0x%llx", (unsigned long long)(e->ContextRecord->Rip - base));
		for (i = 0; i < 512 && n < 24; i++)
			if (sp[i] >= lo && sp[i] < hi) {
				plat_log("crash:   [rsp+%x] md.exe+0x%llx", i * 8, (unsigned long long)(sp[i] - base));
				n++;
			}
	}
#endif
	return EXCEPTION_CONTINUE_SEARCH;
}
#endif

static void usage(void)
{
	printf("Martian Dreams, native port\n\n"
		"  --data DIR          the game folder (remembered)\n"
		"  --home DIR          where settings and saved games go (the game runs there)\n"
		"  --record DIR        record this session into DIR, with the dumps; F9 ends it (tests)\n"
		"  --dos-replay FILE   replay a RECORD.OUT (of the replay DOS build, or the port's) from the\n"
		"                      saved game in --home, writing STATE.OUT there (tests)\n"
		"  --replay NAME       watch a recording: a folder of recordings/ in the home folder, or a\n"
		"                      path (also the settings screen's Replay tab); your own saved game\n"
		"                      is not touched\n"
		"  --no-recording      no black box recording this time (each GAME.EXE session goes\n"
		"                      to recordings/ in the home folder, all kept, or the newest\n"
		"                      five with the Hero's journey off)\n"
		"  --journey FILE      write the Hero's journey (where the party is on every turn) to FILE,\n"
		"                      of a replay too: --dos-replay FILE --hidden --journey FILE\n"
		"  --recording         the black box even with the test options (--feed, --feed-dos, ...)\n"
		"  --hidden            no window (replays, tests)\n"
		"  --screenshot FILE   write the screen as a BMP when the game ends\n"
		"  --video FILE        the session as a video (ffmpeg, or MD_FFMPEG), at the game's pace\n"
		"  --run-ms N          end the session after N ms (tests)\n"
		"  --keys SCRIPT       type keys at given times (tests): \"1500:up 2000:a\"\n"
		"  --speed N           of a replay: 1, 2, 4, 8 times the game's pace, or 0 for as fast as\n"
		"                      possible (--replay starts at 1, --dos-replay at 0)\n"
		"  --cpuspeed N        CpuSpeed, the delay loop's calibration (tests: DOS's under DOSBox-X)\n"
		"  --fixes LIST        fix the original game's faults: all, none, or names (--fixes list);\n"
		"                      off by default (fixes= in mdport.cfg, or the settings screen)\n"
		"  --enhance LIST      changes to the original's design: all, none, or names (--enhance\n"
		"                      list); off by default (enhance= in mdport.cfg, or the settings screen)\n"
		"  --feed SCRIPT       keys typed at GAME.EXE's polls, KEYFEED's mode bios: \"GAP:AX ...\" (tests)\n"
		"  --game              start with GAME.EXE (a saved game with a character), not MARTIAN.EXE\n"
		"  --feed-dos SCRIPT   keys typed at MARTIAN.EXE's polls, its mode dos: \"GAP:BYTE ...\" (tests)\n"
		"  --exit-on-exec      end the run where one program would run the other (tests)\n"
		"  --exec-limit N      end the run at the Nth time one program runs the other (tests)\n"
		"  --dump-screens FILE the screen and DAC at each key of --feed-dos, appended to FILE (tests)\n"
		"  --game-args ARGS    the first program's command line (GAME.EXE's in tests: a recording's;\n"
		"                      N, no music card; MARTIAN.EXE's: X, no introduction)\n"
		"  --game-arg ARG      one argument of the first program, after --game-args's; again for\n"
		"                      more (a black box recording's args.txt)\n"
		"  --date DATE         a fixed clock, \"YYYY-MM-DD[ HH:MM[:SS[.hh]]]\" (time 12:00 if left out);\n"
		"                      it seeds the random generator\n"
		"  --clock-tick N      with --date, the clock goes on a second every N reads of the time\n"
		"                      (MARTIAN.EXE's; KEYFEED's tick, tests)\n"
		"  --scale N, --fullscreen, --no-aspect, --no-integer, --no-audio\n"
		"F11 opens the settings screen in the game.\n");
}

static void pump_hook_chain(void);
static void overlay_idle(void);

/* whether the saved game has a character: AvatarPortrait, in the state at OBJLIST's end. Without
 * one GAME.EXE only sends the player to MARTIAN.EXE (main.c) */
static int has_character(void)
{
	int16_t h;
	uint32_t pos;
	uint16_t got = 0;
	uint8_t portrait = 0;
	if (dosfs_open("SAVEGAME\\OBJLIST", 0, &h) != 0)
		return 0;
	if (dosfs_seek(h, 0, 0x1D28, &pos) == 0)
		dosfs_read(h, &portrait, 1, &got);
	dosfs_close(h);
	return got == 1 && portrait != 0;
}

int main(int argc, char **argv)
{
	const char *data = 0, *home = 0, *record = 0, *dos_replay = 0, *watch = 0;
	int restarted = 0;
	int audio = 1, i;
	int scale = 0, fullscreen = -1, aspect = -1, integer = -1;
	PlatConfig cfg;
	const char *game;
	char *game_args = 0;
	const char *game_arg[6];
	int n_game_arg = 0, recording = -1, test_run = 0, speed = -1;
	int start_game = 0;
	const char *fixes_opt = 0, *enhance_opt = 0, *video_path = 0;

	for (i = 1; i < argc; i++) {
		const char *a = argv[i];
#define ARG (i + 1 < argc ? argv[++i] : (usage(), exit(2), (char *)0))
		if (!strcmp(a, "--data")) data = ARG;
		else if (!strcmp(a, "--home")) home = ARG;
		else if (!strcmp(a, "--record")) record = ARG;
		else if (!strcmp(a, "--dos-replay")) dos_replay = ARG;
		else if (!strcmp(a, "--replay")) watch = ARG;
		else if (!strcmp(a, "--restarted")) restarted = 1;	/* the port's own (blackbox.c) */
		else if (!strcmp(a, "--hidden")) hidden = 1;
		else if (!strcmp(a, "--screenshot")) screenshot_path = ARG;
		else if (!strcmp(a, "--video")) video_path = ARG;
		else if (!strcmp(a, "--scale")) scale = atoi(ARG);
		else if (!strcmp(a, "--fullscreen")) fullscreen = 1;
		else if (!strcmp(a, "--no-aspect")) aspect = 0;
		else if (!strcmp(a, "--no-integer")) integer = 0;
		else if (!strcmp(a, "--no-audio")) audio = 0;
		else if (!strcmp(a, "--keys")) key_script = ARG;
		else if (!strcmp(a, "--speed")) speed = atoi(ARG);
		else if (!strcmp(a, "--cpuspeed")) osi_cpu_speed = (uint16_t)strtoul(ARG, 0, 0);
		else if (!strcmp(a, "--run-ms")) run_ms = (uint32_t)atol(ARG);
		else if (!strcmp(a, "--game-args")) game_args = ARG;
		else if (!strcmp(a, "--game-arg")) {
			const char *v = ARG;
			if (n_game_arg < 6)
				game_arg[n_game_arg++] = v;
		}
		else if (!strcmp(a, "--no-recording")) recording = 0;
		else if (!strcmp(a, "--recording")) recording = 1;
		else if (!strcmp(a, "--journey")) jrn_set_file(ARG);
		else if (!strcmp(a, "--game")) start_game = 1;
		else if (!strcmp(a, "--feed-dos")) { m_set_feed(ARG); test_run = 1; }
		else if (!strcmp(a, "--exit-on-exec")) { exit_on_exec = 1; test_run = 1; }
		else if (!strcmp(a, "--exec-limit")) { exec_limit = atoi(ARG); test_run = 1; }
		else if (!strcmp(a, "--dump-screens")) { m_set_dump(ARG); test_run = 1; }
		else if (!strcmp(a, "--clock-tick")) m_set_clock_tick((unsigned)atoi(ARG));
		else if (!strcmp(a, "--fixes") || !strcmp(a, "--enhance")) {
			int kind = !strcmp(a, "--fixes") ? KIND_FIX : KIND_ENHANCE;
			const char *v = ARG;
			if (!strcmp(v, "list")) {
				fixes_list(stdout, kind);
				return 0;
			}
			if (kind == KIND_FIX)
				fixes_opt = v;
			else
				enhance_opt = v;
		}
		else if (!strcmp(a, "--feed")) { kbd_set_feed(ARG); test_run = 1; }
		else if (!strcmp(a, "--date")) {
			const char *d = ARG;
			if (dos_set_fixed_clock(d) != 0) { fprintf(stderr, "--date: not a date: %s\n", d); return 2; }
		}
		else if (!strcmp(a, "--help") || !strcmp(a, "-h")) { usage(); return 0; }
		else { fprintf(stderr, "unknown option %s\n", a); usage(); return 2; }
#undef ARG
	}

#ifdef _WIN32
	SetUnhandledExceptionFilter(on_crash);
#endif
	md_rp_set_off();
	settings_defaults();
	snprintf(game_home, sizeof game_home, "%s", home ? home : plat_home_dir());
	hostfs_mkdirs(game_home);
	settings_load(game_home);
	/* the black box: the player's sessions, not the tests' or a replay's */
	bb_init(!record && !dos_replay && !watch && (recording == 1 || (!test_run && (recording < 0 ? settings.recording : recording))),
		game_home, argc, argv, md_rp_set_blackbox);
	{
		char logp[1100];
		hostfs_join(logp, sizeof logp, game_home, "mdport.log");
		plat_log_to(logp);
	}
	if (watch) {	/* a replay like --dos-replay's, in a temporary home, without the dumps */
		const char *temp, **args;
		int n;
		dos_replay = session_begin_replay(watch, &temp, &args, &n);
		if (!dos_replay)
			return 2;
		snprintf(game_home, sizeof game_home, "%s", temp);
		for (i = 0; i < n && n_game_arg < 6; i++)
			game_arg[n_game_arg++] = args[i];
	}
	memset(&cfg, 0, sizeof cfg);
	cfg.scale = scale ? scale : settings.scale;
	cfg.fullscreen = fullscreen >= 0 ? fullscreen : settings.fullscreen;
	cfg.aspect = aspect >= 0 ? aspect : settings.aspect;
	cfg.integer_scale = integer >= 0 ? integer : settings.integer_scale;
	cfg.audio = audio && !hidden && !video_path;	/* --video renders the music itself (video.c) */
	cfg.volume = settings.sound ? settings.volume : 0;
	cfg.hidden = hidden;
	cfg.title = "Martian Dreams";
	if (plat_init(&cfg) != 0)
		return 1;
	session_set_config(&cfg, !video_path);	/* (a video has the music at its full volume) */

	game = find_game(data);
#ifdef _WIN32
	if (!game && !hidden) {
		/* a folder picker (Windows; SDL2 has none elsewhere), as Ultima VI's port */
		const char *pick;
		plat_message(data ? "Martian Dreams' files are not in the folder given with --data. Choose the "
			"folder of your Martian Dreams (the one with GAME.EXE, MAPTILES.VGA, MDPAL, ...)."
			: "Choose the folder of your Martian Dreams (the one with GAME.EXE, MAPTILES.VGA, MDPAL, ...).");
		pick = plat_choose_folder("The folder of Martian Dreams");
		if (pick && is_game_folder(pick)) {
			game = pick;
			data = pick;
		}
	}
#endif
	if (!game) {
		plat_message("Martian Dreams' files were not found. Start the port with --data <the game "
			"folder> (the folder with GAME.EXE, MAPTILES.VGA, MDPAL, ...).");
		plat_shutdown();
		return 1;
	}
	if (data || !settings.data[0] || strcmp(settings.data, game)) {
		snprintf(settings.data, sizeof settings.data, "%s", game);
		settings_save();
	}

	{
		/* the fixes and enhancements (fixes.h): set before the game starts, for the whole run.
		 * A replay has those its recording names (format 5; a DOS recording has none) and, for
		 * tests, those of --fixes and --enhance; otherwise the settings' fixes= and enhance=,
		 * then the options */
		uint32_t m = 0;
		if (dos_replay && fixes_from_recording(dos_replay, &m) != 0)
			return 2;
		if ((!dos_replay && (fixes_parse(settings.fixes, &m, KIND_FIX) != 0 ||
				fixes_parse(settings.enhance, &m, KIND_ENHANCE) != 0)) ||
				(fixes_opt && fixes_parse(fixes_opt, &m, KIND_FIX) != 0) ||
				(enhance_opt && fixes_parse(enhance_opt, &m, KIND_ENHANCE) != 0))
			return 2;
		enhance_on = m;
		fixes_log();
	}
	if (dosfs_init(settings.data, game_home) != 0) {
		fprintf(stderr, "cannot use the game folder %s\n", settings.data);
		return 1;
	}
	dosmem_init();
	/* DOS's memory as the replay build sees it under tests/replay/dosbox-x.conf: HEAP_init takes
	 * farcoreleft() whole (recorded, RV_FARCORE; live, the replay build's figure, 55E50h in
	 * tests/replay's recordings), which the port then gives where DOS did (port/game/rpport.c's
	 * md_heap_place), and reads the BIOS's memory size at 0040:0013, 640 KB. */
	dos_farcore_cap = 0x55E50;
	dos_base[0x413] = 0x80;
	dos_base[0x414] = 0x02;
	wou_ems_alloc_follows = 1;	/* Martian Dreams' EMSALLOC.ASM (runtime/wou/ems.c) */
	{
		static uint8_t black[320 * 200], pal[768];
		int16_t h;
		uint16_t got = 0;
		if (dosfs_open("MDPAL", 0, &h) == 0) {
			dosfs_read(h, pal, sizeof pal, &got);
			dosfs_close(h);
		}
		plat_video_source(black, pal);
		overlay_init(font);
	}
	if (!dos_replay && !record)
		savekeep_open(game_home);
	plat_set_pump_hook(pump_hook_chain);
	overlay_set_idle_hook(overlay_idle);

	/* after a save that was cut short, the screen offers the one before */
	if (((!hidden && overlay_show_backup()) || settings.settings_at_start) && !restarted && !dos_replay && !record && !test_run)
		overlay_run_modal();

	if (watch)
		md_rp_set_watch(dos_replay, game_home);
	else if (dos_replay)
		md_rp_set_replay(dos_replay, game_home);
	else if (record)
		md_rp_set_record(record);
	osi_set_replay(dos_replay != 0);
	if (dos_replay)
		osi_set_replay_speed(speed >= 0 ? speed : watch ? 1 : 0);
	dos_set_exec_handler(on_exec);
	dos_exit_hook = port_exit;
	if (video_path && video_open(video_path) != 0)
		exit(1);

	/* The first program: MARTIAN.EXE, as in DOS (the title, the introduction, the menu, character
	 * creation; it runs GAME.EXE), or with --game, with "Main menu at start" off when there is a
	 * character, and always for a recording or a replay, GAME.EXE.
	 * Its command line: none (CONFIG.MD then picks the cards: VGA, the mouse, AdLib, whose driver
	 * is runtime/wou/strax.c), or --game-args, split at its spaces as DOS splits a command line (a
	 * replay's: the DOS recording's, rp.py's args.txt; N, no music card; MARTIAN.EXE's: X, no
	 * introduction) */
	session_only_game = dos_replay || record;
	if (!settings.start_menu && !test_run && has_character())
		start_game = 1;
	next_prog = start_game || session_only_game ? PROG_GAME : PROG_MARTIAN;
	snprintf(next_args[0], sizeof next_args[0], "%s", next_prog == PROG_GAME ? "GAME.EXE" : "MARTIAN.EXE");
	next_argv[0] = next_args[0];
	next_argc = 1;
	if (game_args) {
		const char *p = game_args;
		while (*p && next_argc < 8) {
			size_t n;
			while (*p == ' ')
				p++;
			n = strcspn(p, " ");
			if (!n)
				break;
			snprintf(next_args[next_argc], sizeof next_args[next_argc], "%.*s", (int)n, p);
			next_argv[next_argc] = next_args[next_argc];
			next_argc++;
			p += n;
		}
	}
	for (i = 0; i < n_game_arg && next_argc < 8; i++) {
		snprintf(next_args[next_argc], sizeof next_args[next_argc], "%s", game_arg[i]);
		next_argv[next_argc] = next_args[next_argc];
		next_argc++;
	}
	next_argv[next_argc] = 0;
	if (next_prog == PROG_GAME)
		bb_start(next_argc, next_argv);
	program_data(0);
	if (setjmp(prog_jmp)) {
		/* an exec: the next program from a fresh DOS arena, as DOS loads it */
		dosmem_reset();
		dos_base[0x413] = 0x80;
		dos_base[0x414] = 0x02;
		program_data(1);
	}
	/* farcoreleft() as DOS gives each program: GAME.EXE's 55E50h (the replay build's, see above);
	 * MARTIAN.EXE loads 27AC0h bytes less than that build (both EXE headers: load image 1BAD0h
	 * against 43590h, no extra paragraphs, the stack at the image's end), so 27AC0h more is
	 * free: 7D910h */
	dos_farcore_cap = next_prog == PROG_GAME ? 0x55E50 : 0x7D910;
	{
		char line[600];
		int k;
		snprintf(line, sizeof line, "running %s", next_argv[0]);
		for (k = 1; k < next_argc; k++)
			snprintf(line + strlen(line), sizeof line - strlen(line), " %s", next_argv[k]);
		plat_log("%s", line);
	}
	if (next_prog == PROG_GAME && jrn_start(bb_journey_dir(), dos_replay, argv[0]) != 0)
		port_exit(1);
	if (next_prog == PROG_GAME)
		port_exit(game_main(next_argc, next_argv));
	port_exit(M_main(next_argc, next_argv));
	return 0;
}

/* "Take over" (session.c): the game is the player's from here, and may run MARTIAN.EXE */
void session_left_replay(void)
{
	session_only_game = 0;
}

/* the overlay's pump hook runs first, then the timer's interrupt (the music, runtime/wou/pit.c), then
 * the test options */
extern void overlay_pump_hook(void);
void wou_timer_pump(void);
const void *mcga_info_ptr(void);       /* port/gfx/mcga.c: the tGr block */
/* while the settings screen is open its loop pumps the platform without the chain below (the pump
 * hook is not re-entered): the test options still run (--keys, --run-ms) */
static void overlay_idle(void)
{
	run_key_script();
	if (run_ms && plat_real_ms() >= run_ms) {
		cut_short = 1;
		port_exit(0);
	}
}

static void pump_hook_chain(void)
{
	static int have_font;
	/* the settings screen draws with the game's own 8x8 font, SYSTEM.LZC entry 3 (taken once
	 * main.c has loaded it, the tGr block's font, 128 characters) */
	if (!have_font) {
		const void *f = ((const struct McgaInfo *)mcga_info_ptr())->font;
		if (f) {
			memcpy(font, f, 1024);
			have_font = 1;
		}
	}
	overlay_pump_hook();
	video_pump();	/* --video, live play */
	wou_timer_pump();
	run_key_script();
	if (run_ms && plat_real_ms() >= run_ms) {
		cut_short = 1;
		port_exit(0);
	}
	if (plat_quit_requested())
		port_exit(0);
}
