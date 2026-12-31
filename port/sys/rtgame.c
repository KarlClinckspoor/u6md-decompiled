/* Martian Dreams' names for the shared runtime (runtime/include/rtgame.h). */
#include "rtgame.h"
#include "blackbox.h"

#ifndef PORT_VERSION     /* CMakeLists.txt gives it, from RELEASE_NOTES.md; without it F11 has no row */
#define PORT_VERSION 0
#endif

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
};
