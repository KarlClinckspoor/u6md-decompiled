/* SRC_M/OBJHDR.ASM in C: MARTIAN.EXE's game state block, the 62h bytes that end
 * savegame\objlist (GAME.EXE's gamestat.c from IsOnQuest up to WakeYear) with their initial values,
 * and the unused word after them (D_0C22). CreateCharacter (main.c) reads the file over objList and
 * this block and writes both back. PlayerIsFemale (DS:0BF6) and AvatarPortrait (0BF7) are bytes of
 * the block, as in DOS: aliases at +36h and +37h. Renamed M_* like every name of MARTIAN.EXE's
 * (mport.h, force-included). */
#include <stdint.h>

#define STR2_(x) #x
#define STR_(x) STR2_(x)
#if defined(__APPLE__)
#define SYM_(n) "_" STR_(n)
#else
#define SYM_(n) STR_(n)
#endif

/*0BC0*/unsigned char gameState[0x64] = {
	0x00, 0x00, 0x00, 0x08, 0x06, 0x01, 0x67, 0x07, 0x00, 0x07, 0x98, 0x01,
	0x70, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x01, 0xFF, 0x00, 0xFF,
	0x00,	/*0BF6 PlayerIsFemale: the avatar is a woman*/
	0x00	/*0BF7 AvatarPortrait: nonzero, a character exists (GAME.EXE: its portrait)*/
	/* the rest 0, and D_0C22 (a word, not used) */
};

__asm__(".globl " SYM_(PlayerIsFemale) "\n.set " SYM_(PlayerIsFemale) ", " SYM_(gameState) " + 0x36");
__asm__(".globl " SYM_(AvatarPortrait) "\n.set " SYM_(AvatarPortrait) ", " SYM_(gameState) " + 0x37");
