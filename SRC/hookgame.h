/* hookgame.h: the original tokens of Exhume's record and replay hooks for GAME.EXE
   (exhume/runtime/include/portable.h includes this file first, and the DOS build stages it
   beside the sources, so it keeps an 8.3 name). Savage Empire's SRC/hookgame.h is the model
   (and Ultima VI's before it); the ids keep their numbers where the value means the same.

   In the DOS build each hook is the original tokens, so GAME.EXE's bytes are the same
   (tools/md/mdbuild.py). Compiled with -DREPLAY (the replay DOS build) and in the port, KEY(a)
   is rp_key(a) and RECORDED(id, x) is rp_value(id, x): the value the game read, recorded, or
   the recorded one, replayed.

   In use: the key reads (console.c's CON_getch, main.c's wait after a disk error, useact2.c's
   keys played on the music room's instrument), every value GAME.EXE's C reads from outside the
   program (the time of day that seeds the random generator, the DOS version), the conventional
   heap's size (LIB/HEAP.C's farcoreleft()), the music player's musicStopped, which its timer
   interrupt sets, and what the assembly library measures: the delay loop's calibration and the
   memory size that OSI_lowInit takes (RECORD_VAR in main.c). The replay build's mouse passes its
   reset through rp_value (RV_MOUSE_RESET, RV_MOUSE_NBTN); its polls are replay.c's MOUSE and
   BUTTONS streams.

   Not recorded: what the expanded memory manager reports (EMSINIT.ASM), which the port's
   emulated EMM gives as the replay build's DOSBox-X does (runtime/wou/ems.c). */
#define HOOK_KEY_ARG                    /* the key read takes an argument: KEY(a) */
#define ORIG_KEY(a)     KBD_GetKey(a)
#define HOOK_RECORDED                   /* RECORDED(id, x), replay.c's rp_value */

/* The ids of the recorded values (a byte each in the recording, checked on replay). */
#define RV_SEED         1   /* main: gettime()'s second word (seconds and hundredths), the seed */
#define RV_FARCORE      2   /* LIB/HEAP.C's HEAP_init: farcoreleft(), the DOS memory the heap takes
                               whole (it moves with the replay build's own size and its overlay
                               buffer) */
#define RV_DOSVER_MAJOR 3   /* DISK_init: int 21h AH=30h, AL */
#define RV_DOSVER_MINOR 4   /*            and AH */
/*                      5-9    Savage Empire's drive queries: Martian Dreams' DISK_init asks none */
#define RV_CPUSPEED     10  /* main, after OSI_lowInit: CpuSpeed, the delay loop calibration */
#define RV_MEMSIZE      11  /*            and MemorySizeKB, int 12h's memory size (LOW.ASM; read nowhere) */
#define RV_MOUSE_RESET  12  /* MOUSE_INIT (MOUSERP.ASM): int 33h AX=0, AX (0: no mouse) */
#define RV_MOUSE_NBTN   13  /*            and BX (the number of buttons) */
#define RV_TIME_HM      14  /* main: gettime()'s first word (minutes and hours), read nowhere */
/*                      15     Savage Empire's music marker: Martian Dreams' game does not read it */
#define RV_MUSIC_STOPPED 16 /* sound.c's MUS_PlaySong: musicStopped, which the music player's timer
                               interrupt sets when a song ends: each read */
/* MOUSERP.ASM repeats RV_MOUSE_RESET and RV_MOUSE_NBTN as EQUs (MASM reads no C header). */

/* A recorded value of int size: rp_value takes and gives a long, and Turbo C would push
   that long to a function with no prototype, so the hook casts it back. RECORDED alone is
   for a long. */
#if defined(__TURBOC__) && !defined(REPLAY)
#define RECORDED16(id, x) (x)
#else
#define RECORDED16(id, x) ((int16)RECORDED(id, x))
#endif

/* HOOK_EXEC(): a statement, `HOOK_EXEC();`, where GAME is about to run MARTIAN.EXE (main.c, no
   character yet; cutscene.c's GameEnd, the ending): nothing in the DOS build (the gate proves it), and in
   the replay build and the port Exhume's rp_exec, which ends a recording or a replay there
   with a last dump, as the stop key does (in DOS the exec would replace the program before
   replay.c writes its last chunks) */
#if defined(__TURBOC__) && !defined(REPLAY)
#define HOOK_EXEC()
#else
void far rp_exec(void);
#define HOOK_EXEC() rp_exec()
#endif

/* RECORD_VAR(id, lv): a statement, `RECORD_VAR(RV_CPUSPEED, CpuSpeed);`, for a variable that
   the program set from outside (OSI_lowInit's timing loop and int 12h, gettime): nothing in the
   DOS build (an empty statement, no code; the gate proves it), and in the replay build and the
   port the variable recorded, or set to its recorded value. */
#if defined(__TURBOC__) && !defined(REPLAY)
#define RECORD_VAR(id, lv)
#else
#define RECORD_VAR(id, lv) ((lv) = RECORDED(id, (lv)))
#endif

/* HOOK_JOURNEY(event): a statement, `HOOK_JOURNEY(JRN_SAVE);`, where the port's Hero's journey
   log (port/game/journey.c) takes the party's place: nothing in both DOS builds (an empty
   statement, no code; the gate proves it). It only reads the game's variables, so a replay
   with the log and one without are the same. The names in journey.c follow this order. */
#ifdef __TURBOC__
#define HOOK_JOURNEY(event)
#else
enum {
	JRN_START,      /* GameLoop begins */
	JRN_TURN,       /* the other actors had their turns: the player is asked again */
	JRN_SAVE,
	JRN_RESTORE,    /* the player restored (GAME_Save's own reload of the game is not one) */
	JRN_TELEPORT,   /* after PartyTeleport, and where the game moves the dreamer itself: the new place */
	JRN_LEVEL,      /* after GoThroughEntrance (stairs, caves, the chambers' device): the new place */
	JRN_DREAM,      /* a dream begins: the dreamer's first place in it */
	JRN_WAKE,       /* awake again: the party's place */
	JRN_DEATH,      /* the party is overcome, not in a dream: where */
	JRN_RESURRECT,  /* after ResurrectParty */
	JRN_ENDING,     /* the game is won: MARTIAN.EXE's ending follows */
	JRN_WAKING      /* not logged: DreamWakeUp begins, whose DreamTrigger(0) teleports the dreamer nowhere */
};
void md_journey(int event);
#define HOOK_JOURNEY(event) md_journey(event)
#endif
