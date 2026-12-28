/* The Hero's journey: a log of where the party was on every turn, with the events along the way
 * (docs/port/PORT.md, "The Hero's journey"). Ultima VI's port/game/journey.c is the model. The game
 * calls md_journey through SRC/hookgame.h's HOOK_JOURNEY, which is nothing in the DOS builds;
 * port/sys/jrnfile.c says where the log goes. Compiled with the game's sources, for the game's own
 * variables.
 *
 * It only reads. Nothing here may change the game, or a replay would leave its recording:
 *   - no random draw (wou_rand_seed reads the generator's state, it draws nothing);
 *   - none of the game's searches: FindLoc, NextLoc, FindInv and NextInv keep their place in
 *     globals that the caller may be using;
 *   - no value read through replay.c's hooks (KEY, RECORDED).
 *
 * The log is JSON, one array a line, after a header that names the fields. Each entry ends with
 * the random generator's state, which every fight, wandering and idle animation moves: two runs
 * with the same entries played the same game. So a replay of a recording that has a log is
 * checked against it, entry by entry, and says where it first differs. */
#include <stdio.h>
#include <string.h>
#pragma pack(1)     /* compat.h's packing, which an Apple header may have reset */
#include "se.h"

/* the game's own variables, as its sources declare them */
extern struct coord ObjPos[];
extern uint16 ObjShapeType[];
extern unsigned char Party[], PartySize, Active;
extern char InCombat, SoloMember;
extern int16 MapX, MapY, MapZ;
extern int16 Date_Y;
extern unsigned char Date_M, Date_D, Time_H, Time_M;
#define GetType(i) (ObjShapeType[i] & 0x3ff)
#define GetX(i) ((*(int16 *)&(ObjPos[i].raw[0]))&0x3ff)
#define GetY(i) (((*(int16 *)&(ObjPos[i].raw[1]))>>2)&0x3ff)
#define GetZ(i) (ObjPos[i].raw[2] >> 4)

uint32_t wou_rand_seed(void);
void plat_log(const char *fmt, ...);

static const char *const names[] = {	/* hookgame.h's JRN_ values */
	"start", "turn", "save", "restore", "teleport", "level", "dream", "wake",
	"death", "resurrect", "ending"
};

static FILE *out, *against;
static char out_name[1200], header[200];
static int begun, differs, ended;       /* ended: the replay is past the recording's log */
static int waking;                      /* from JRN_WAKING to JRN_WAKE */
static const char *name_of(int event)
{
	/* a new game's first session: character creation leaves the calendar at this minute, and a
	 * saved game's is later. "Open in Cartographer" joins the sessions back to it */
	if (event == JRN_START && Date_Y == 1895 && Date_M == 1 && Date_D == 6 && Time_H == 8 && Time_M == 0)
		return "new";
	return names[event];
}

static unsigned long turn, entries;     /* entries: those checked against it */

/* WRITE: the log to make, or 0. AGAINST: the log of the recording being replayed, or 0.
 * BUILD: this program's identity, for the header. -1 if WRITE cannot be made */
int md_journey_open(const char *write, const char *compare, const char *build)
{
	snprintf(header, sizeof header, "{\"journey\":1,\"game\":\"md\",\"build\":\"%s\",\"fields\":"
		"[\"turn\",\"event\",\"x\",\"y\",\"z\",\"time\",\"type\",\"party\",\"rng\"]}\n", build);
	begun = differs = ended = waking = 0;
	turn = entries = 0;
	against = compare ? fopen(compare, "rb") : 0;
	if (write) {
		FILE *f = fopen(write, "rb");
		if (f) {	/* never over another log: it may be the recording's only one */
			fclose(f);
			plat_log("journey: %s exists already; not overwritten", write);
		} else if (!(out = fopen(write, "wb")))
			plat_log("journey: cannot write %s", write);
		if (!out) {
			if (against)
				fclose(against);
			against = 0;
			return -1;
		}
		snprintf(out_name, sizeof out_name, "%s", write);
	}
	return 0;
}

/* a line written at once, so that a crash loses nothing */
static void put_line(const char *s)
{
	if (out) {
		fputs(s, out);
		fflush(out);
	}
}

static void begin(void)
{
	char line[256];
	begun = 1;
	put_line(header);
	if (against && (!fgets(line, sizeof line, against) || strncmp(line, "{\"journey\":1,", 13))) {
		plat_log("journey: the recording's log is not one this build reads; the replay is not checked");
		fclose(against);
		against = 0;
	} else if (against && strcmp(line, header))
		plat_log("journey: the recording was made by another build of the port");
}

/* the object the party is where: in a dream, the dreamer (object 0, in the place after the party's
 * last); in combat, where the control passes from member to member, the Avatar; otherwise the
 * member the player leads with */
static int leader(void)
{
	int a = Active;
	if (a > PartySize)
		a = 0;
	if (InCombat && SoloMember < 0 && a != PartySize)
		a = 0;
	return Party[a];
}

void md_journey(int event)
{
	char s[160], rec[256];
	int o, x, y, z;
	if (!out && !against)
		return;
	if (event == JRN_WAKING)
		waking = 1;
	else if (event == JRN_WAKE)
		waking = 0;
	if (waking)
		return;
	if (!begun)
		begin();
	if (event == JRN_TURN)
		turn++;
	o = leader();
	x = GetX(o);
	y = GetY(o);
	z = GetZ(o);
	if (event == JRN_DEATH) {	/* the dead leader's object need not be on the map: the view's centre */
		x = MapX;
		y = MapY;
		z = MapZ;
	}
	snprintf(s, sizeof s, "[%lu,\"%s\",%d,%d,%d,\"%04u-%02u-%02u %02u:%02u\",%d,%d,%lu]\n", turn, name_of(event),
		x, y, z, (unsigned)Date_Y, (unsigned)Date_M, (unsigned)Date_D,
		(unsigned)Time_H, (unsigned)Time_M, (int)GetType(o), (int)PartySize, (unsigned long)wou_rand_seed());
	put_line(s);
	if (against && !differs && !ended) {
		/* the log may end within a turn, where the window was closed or the port crashed; the
		 * replay plays that turn out, up to the first key the recording does not have */
		if (!fgets(rec, sizeof rec, against))
			ended = 1;
		else if (event == JRN_START && !strncmp(rec, "[0,\"start\",", 11) && !strncmp(s, "[0,\"new\",", 9) &&
				!strcmp(rec + 11, s + 9))
			entries++;	/* logged before "new" was told from "start" */
		else if (strcmp(rec, s)) {
			differs = 1;
			plat_log("journey: THE REPLAY DIFFERS from its recording at turn %lu\n  recorded %s  replayed %s",
				turn, rec, s);
		} else
			entries++;
	}
}

/* the end of the log. CHECK: the replay came to its end by itself, so the recording's log must
 * end here too. Returns 1 if the replay differed */
int md_journey_close(int check)
{
	char rec[256];
	int r;
	if (against && check && !differs) {
		if (!begun || (!ended && fgets(rec, sizeof rec, against))) {
			differs = 1;
			plat_log("journey: THE REPLAY STOPPED EARLY, after %lu entries of its recording's log", entries);
		} else
			plat_log("journey: the replay matches its recording, %lu entries", entries);
	}
	if (against)
		fclose(against);
	if (out) {
		fclose(out);
		if (!begun)	/* no game was played (no character yet): no log */
			remove(out_name);
	}
	against = out = 0;
	r = differs;
	differs = 0;
	return r;
}
