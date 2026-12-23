/* replaces nothing: where GAME.EXE's Hero's journey log (port/game/journey.c) goes, and which one
 * a replay is checked against (jrnfile.h). Ultima VI's port/sys/session.c is the model. */
#include "jrnfile.h"
#include "hostfs.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

/* port/game/journey.c */
int md_journey_open(const char *write, const char *against, const char *build);
int md_journey_close(int check);

static const char *asked;       /* --journey */
static int differs;

void jrn_set_file(const char *file) { asked = file; }
int jrn_differs(void) { return differs; }

/* this program's file, or 0 where the system does not say */
static FILE *open_self(const char *argv0)
{
#if defined(_WIN32)
	char exe[1100];
	DWORD n = GetModuleFileNameA(NULL, exe, sizeof exe);
	(void)argv0;
	return n && n < sizeof exe ? fopen(exe, "rb") : 0;
#elif defined(__linux__)
	(void)argv0;
	return fopen("/proc/self/exe", "rb");
#else
	return fopen(argv0, "rb");
#endif
}

/* which build this is, for the log's header: a hash (FNV-1a, 64 bits) of the program's own file,
 * since a recording is only sure to replay exactly on the build that made it */
static const char *build_id(const char *argv0)
{
	static char id[17];
	static unsigned char buf[65536];
	uint64_t h = 0xcbf29ce484222325ull;
	size_t n, i;
	FILE *f = open_self(argv0);
	if (!f)
		return "unknown";
	while ((n = fread(buf, 1, sizeof buf, f)) > 0)
		for (i = 0; i < n; i++)
			h = (h ^ buf[i]) * 0x100000001b3ull;
	fclose(f);
	snprintf(id, sizeof id, "%08lx%08lx", (unsigned long)(h >> 32), (unsigned long)(h & 0xffffffffu));
	return id;
}

int jrn_start(const char *rec_dir, const char *replay_file, const char *argv0)
{
	static char write[1300], against[1300];
	const char *w = asked, *a = 0;
	if (replay_file) {
		const char *s = strrchr(replay_file, '/'), *b = strrchr(replay_file, '\\');
		size_t n;
		if (!s || (b && b > s))
			s = b;
		n = s ? (size_t)(s + 1 - replay_file) : 0;
		if (snprintf(against, sizeof against, "%.*s" JOURNEY_FILE, (int)n, replay_file) < (int)sizeof against &&
				hostfs_exists(against))
			a = against;
	} else if (!w && rec_dir) {
		hostfs_join(write, sizeof write, rec_dir, JOURNEY_FILE);
		w = write;
	}
	if (!w && !a)
		return 0;
	/* a log that cannot be made stops only a run that was asked for one */
	return md_journey_open(w, a, build_id(argv0)) != 0 && asked ? -1 : 0;
}

void jrn_end(int check)
{
	if (md_journey_close(check))
		differs = 1;
}
