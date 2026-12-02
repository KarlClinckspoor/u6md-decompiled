/* VIDPORT.ASM (the CRT status port), VSYNC.ASM and VRETRACE.ASM (the vertical retrace),
 * PALSET.ASM (the whole VGA palette).
 *
 * The waits poll bit 3 of the CRT status port (D_2032, MARTIAN.EXE's crtStatusPort): in the
 * port, sosi_vsync (hw.c) waits on the 70.086 Hz frame grid instead, as U.EXE's port does
 * (u6-decompiled's docs/port/U_OSILIB.md, "The retrace"); sosi_vsync_poll is the assembly's loop
 * on a port reader, for the tests.
 */
#include "mosi.h"

/* VID_initPort (0F29:000A): D_2032 = the word at 0040:0063 (the video controller's base port)
 * with 6 added to its low byte (ADD DL,6: no carry into DH) */
void VID_initPort(void)
{
	uint16 dx = (uint16)(*dos_seg_ptr(0x40, 0x63) | (*dos_seg_ptr(0x40, 0x64) << 8));

	D_2032 = (uint16)((dx & 0xFF00) | ((dx + 6) & 0xFF));
}

/* VID_waitRetrace (07D7:0008): until the retrace bit is off, then until it is on */
void VID_waitRetrace(void)
{
	sosi_vsync(SOSI_VSYNC_WAIT, D_2032);
}

/* VID_inRetrace (07D8:0008): until the retrace bit is on */
void VID_inRetrace(void)
{
	sosi_vsync(SOSI_VSYNC_IN, D_2032);
}

/* the loops of VSYNC.ASM and VRETRACE.ASM; returns the number of reads */
int sosi_vsync_poll(int kind, uint16 port, uint8_t (*inb)(uint16 port))
{
	int n = 0;

	if (kind == SOSI_VSYNC_WAIT)
		while (n++, inb(port) & 8)
			;
	while (n++, !(inb(port) & 8))
		;
	return n;
}

/* PAL_setAll (100B:000A): the 768 bytes of pal shifted right by 2 in place (8 to 6 bits a
 * component), then PAL_setRaw (MARTIAN.EXE's PALSET.ASM; SAVAGE.EXE's does both in one routine) */
void PAL_setAll(unsigned char *pal)
{
	uint16 i;

	for (i = 0; i < 0x300; i++) {
		uint8_t *b = s_far(pal, i);
		*b = (uint8_t)(*b >> 2);
	}
	PAL_setRaw(pal);
}

/* PAL_setRaw (100B:002C): int 10h AX=1012h, DAC registers 0-255 from ES:DX = pal (6 bits a
 * component) */
void PAL_setRaw(unsigned char *pal)
{
	union REGS r;
	struct SREGS s;

	r.x.ax = 0x1012;
	r.x.bx = 0;
	r.x.cx = 0x100;
	r.x.dx = dos_fp_off(pal);
	s.es = dos_fp_seg(pal);
	s.ds = 0;
	int86x(0x10, &r, &r, &s);
}
