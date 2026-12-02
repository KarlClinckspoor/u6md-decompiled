/* flags: -mm -c -O -G */
/*
 * Martian Dreams - MARTIAN.EXE
 * the OSI library: palette fades, fading a picture in and fading colors out (Savage
 * Empire's FADEIN.C and FADEOUT.C in one module, through TM.DRV's entry points; here
 * without the test of the video mode, with a static color list, and they return 0 when
 * they have no memory)
 */
#include "mdport.h"	/* int16, uint16, int32, uint32 (Exhume's portable.h) */

#include <stdlib.h>

struct tSurface {
	uint16 segment;/*+00 segment of the pixels*/
	uint16 *scanlines;/*+02 offset of each line*/
	int16 left, top, right, bottom;/*+04 the clipping window (inclusive)*/
};
struct tRGB { int16 r, g, b; };

/*4230*/extern unsigned char fadeColors[256];/*the colors a picture uses (uninitialised, 256 bytes)*/
extern int (far *drvGetPixel)(struct tSurface *s, int x, int y);/*TM.DRV +1C: the color of a pixel*/
extern void (far *drvCopySurface)(struct tSurface *src, struct tSurface *dst);/*TM.DRV +16: copy a surface's window*/
extern void (far pascal *drvGetPalette)(int index, struct tRGB *c);/*TM.DRV +0A: get a palette entry*/
extern void (far pascal *drvSetPalette)(int index, struct tRGB *c);/*TM.DRV +0C: set a palette entry*/
extern void far VID_waitRetrace(void);
extern int pascal PAL_colorsUsed(struct tSurface *s, unsigned char *out, int n);
extern int pascal FADE_step(int16 *cur, int16 *target, int n);

/*show the picture src on dst, its colors fading in from the color of dst's top left
  pixel: 0 without memory, otherwise 1*/
/*C_0CB7_0001*/int pascal FADE_in(struct tSurface *src, struct tSurface *dst) {
	int count;
	struct tRGB *cur;
	struct tRGB *target;
	struct tRGB rgb;
	int i;

	count = PAL_colorsUsed(src, fadeColors, 256);
	cur = calloc(count, sizeof(struct tRGB));
	target = calloc(count, sizeof(struct tRGB));
	if(!cur || !target)
		return 0;
	(*drvGetPalette)((*drvGetPixel)(dst, dst->left, dst->top), &rgb);
	VID_waitRetrace();
	for(i = 0; i < count; i++) {
		(*drvGetPalette)(fadeColors[i], &cur[i]);
		(*drvSetPalette)(fadeColors[i], &rgb);
		target[i] = rgb;
	}
	VID_waitRetrace();
	(*drvCopySurface)(src, dst);
	while(FADE_step((int16 *)target, (int16 *)cur, count * 3)) {
		VID_waitRetrace();
		for(i = 0; i < count; i++)
			(*drvSetPalette)(fadeColors[i], &target[i]);
	}
	free(target);
	free(cur);
	return 1;
}

/*fade the colors used in s's window to the palette's color "color", waiting delay
  retraces between the steps: 0 without memory, otherwise 1*/
/*C_0CB7_0125*/int pascal FADE_out(struct tSurface *s, int color, int delay) {
	int count;
	struct tRGB *cur;
	struct tRGB *target;
	struct tRGB rgb;
	int i;

	count = PAL_colorsUsed(s, fadeColors, 256);
	cur = calloc(count, sizeof(struct tRGB));
	target = calloc(count, sizeof(struct tRGB));
	if(!cur || !target)
		return 0;
	(*drvGetPalette)(color, &rgb);
	for(i = 0; i < count; i++) {
		(*drvGetPalette)(fadeColors[i], &cur[i]);
		target[i] = rgb;
	}
	while(FADE_step((int16 *)cur, (int16 *)target, count * 3)) {
		if(delay)
			for(i = delay; i--; )
				VID_waitRetrace();
		for(i = 0; i < count; i++)
			(*drvSetPalette)(fadeColors[i], &cur[i]);
	}
	free(target);
	free(cur);
	return 1;
}
