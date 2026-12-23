/* The Hero's journey's files (port/game/journey.c writes the log; docs/port/PORT.md). */
#ifndef PORT_JRNFILE_H
#define PORT_JRNFILE_H

#define JOURNEY_FILE "journey.jsonl"    /* beside a recording's RECORD.OUT */

/* --journey FILE: the log goes there, whatever the session is, a replay's too */
void jrn_set_file(const char *file);

/* GAME.EXE is about to run: its log is opened. REC_DIR: the folder of the recording being made,
 * which gets a log, or 0. REPLAY_FILE: the RECORD.OUT being replayed, checked against the log
 * beside it, if there is one, or 0. ARGV0: the port's own. -1 if --journey's file cannot be made */
int jrn_start(const char *rec_dir, const char *replay_file, const char *argv0);

/* GAME.EXE's session ends. CHECK: a replay came to its end by itself, so its recording's log must
 * end here too */
void jrn_end(int check);

/* whether a replay left the journey its recording logged, or stopped before its end */
int jrn_differs(void);

#endif
