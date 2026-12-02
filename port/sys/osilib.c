/* Martian Dreams' library routines the shared runtime (runtime/wou) does not have, in C: those
 * Savage Empire's library lacks and that are Martian Dreams' alone (its OSICREAT, OSIWRITE and
 * EMSNEXT are in runtime/wou, as library routines either game may link).
 *
 * VIDRESET.ASM: OSI_resetVideo sets the video mode saved in StartVideoMode (D_2A7A), if one was.
 * CLIP.ASM saves it, and GAME.EXE calls none of CLIP.ASM's routines, so StartVideoMode stays -1
 * and OSI_resetVideo (talk.c, the end of the game) does nothing; the port's exit restores the
 * screen anyway. */
#include <stdint.h>

int16_t StartVideoMode = -1;

void OSI_resetVideo(void)
{
	if (StartVideoMode == -1)
		return;
	/* the BIOS's int 10h AH=0: only CLIP.ASM's routines set a mode to restore, which GAME.EXE
	   does not call */
}
