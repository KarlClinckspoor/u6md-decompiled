/* Martian Dreams' names for the shared runtime (runtime/include/rtgame.h). */
#include "rtgame.h"
#include "blackbox.h"

#ifndef PORT_VERSION     /* CMakeLists.txt gives it, from RELEASE_NOTES.md; without it F11 has no row */
#define PORT_VERSION 0
#endif

int md_command_wait(void);              /* port/game/gamekeys.c */
int md_command_aimed(int key);

/* the keys that SRC/gameloop.c's GameLoop and SRC/console.c's CON_ReadCommand act on. Not here: Esc
 * (another Pass, and what leaves the choice of a key), the other keys for one command (F10, Ctrl+E, Ctrl+Q, ~), and
 * the debug codes typed with Alt and the keypad, which the port has no way to type */
static const RtCommand commands[] = {
	{"Attack", 'A'},
	{"Talk", 'T'},
	{"Look", 'L'},
	{"Get", 'G'},
	{"Drop", 'D'},
	{"Move", 'M'},
	{"Use", 'U'},
	{"Rest", 'R'},
	{"Combat on/off", 'B'},
	{"Walk up", 0x148},
	{"Walk down", 0x150},
	{"Walk left", 0x14B},
	{"Walk right", 0x14D},
	{"Walk up-left", 0x147},
	{"Walk up-right", 0x149},
	{"Walk down-left", 0x14F},
	{"Walk down-right", 0x151},
	{"Pass", ' '},
	{"Aim (free cursor)", 9},
	{"Party mode", '0'},
	{"Solo mode: member 1", '1'},
	{"Solo mode: member 2", '2'},
	{"Solo mode: member 3", '3'},
	{"Solo mode: member 4", '4'},
	{"Solo mode: member 5", '5'},
	{"Show member 1", 0x13B},
	{"Show member 2", 0x13C},
	{"Show member 3", 0x13D},
	{"Show member 4", 0x13E},
	{"Show member 5", 0x13F},
	{"Next member", '+'},
	{"Previous member", '-'},
	{"Portrait or equipment", '*'},
	{"Show the party", '/'},
	{"Combat mode button", '`'},
	{"Save", 19},
	{"Restore", 18},
	{"Exit", 0x12D},
	{"Sound effects on/off", 26},
	{"Music on/off", 1},
	{"Help on/off", 8},
	{"Show the version", 22},
	{"Right click: attack", 0x11E},
	{"Right click: talk", 0x114},
	{"Right click: look", 0x126},
	{"Right click: get", 0x122},
	{"Right click: drop", 0x120},
	{"Right click: move", 0x132},
	{"Right click: use", 0x116},
	{0, 0}
};

const RtGame rt_game = {
	"md",                                   /* name */
	"Martian Dreams",                       /* title */
	"mdport",                               /* pref_dir */
	"mdport.cfg",                           /* cfg_file */
	"Martian Dreams port settings (F11 in the game)",       /* cfg_heading */
	"MD_DEBUG",                             /* env_debug */
	"Martian Dreams port: settings",        /* settings_title */
	"Your copy of Martian Dreams. Change it with --data PATH (next start).",       /* folder_help */
	"Starts with MARTIAN.EXE: the title, the main menu and the introduction; off goes straight "
		"to the game when there is a character. Next start.",   /* start_menu_help */
	"docs/port/FIXES.md",                   /* fixes_doc */
	"Logs your path, for a map, and keeps every recording. Needs Record sessions. Next start.",     /* journey_help */
	"Inputs go to recordings/. Keeps the newest five, or all with Hero's journey on. Next start.",  /* recording_help */
	bb_open_map,                            /* open_map */
	.game_speed_help = "The game's own waits, in fights, shots and rests: 100% is DOS's pace. The music, the sounds and replays keep theirs.",
	.map_limit_help = "Water, lights and people move once a frame. Off: as before, about 8 a second. 10 to 70: a steady pace.",
	.version = PORT_VERSION,
	.save_size = 0x1D55,                    /* OBJLIST as GAME_Save writes it, at least */
	.save_mark = 0x1D28,                    /* and the byte that says there is a character */
	.commands = commands,
	.command_wait = md_command_wait,
	.command_aimed = md_command_aimed,
};
