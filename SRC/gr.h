/*
 * Martian Dreams (Worlds of Ultima) - GAME.EXE
 * The graphic driver's entry points (system.lzc's driver, loaded by gfx.c's InitGraphicsDriver):
 * GrDriver is its far pointer, whose offset selects the entry. Savage Empire's gr.h is the model;
 * the modules each defined the macros they used (console.c, gameloop.c, gfx.c, main.c, status.c),
 * the same ones, gathered here.
 *
 * Under Turbo C each macro is the original tokens (the modules' own definitions, which the gate
 * proves unchanged). The native port's driver is C (port/gfx/mcga.c: Martian Dreams' VGA driver,
 * system.lzc entry 0, stored, 13844 bytes), called directly; wou_gr_entry keeps the entry number
 * DOS keeps in GrDriver's offset word, for the replay dumps.
 */
#ifndef __GR_H__
#define __GR_H__

#ifdef __TURBOC__
/*init driver (video mode or segment + GrDriverOption), returns struct tGr far **/
#define GR_INIT(a)                         (GrDriver.iii.ofs = 0x00, (struct tGr far *)(*GrDriver.f)(a))
/*restore video mode before exit/exec*/
#define GR_SHUTDOWN()                      (GrDriver.iii.ofs = 0x03, (*GrDriver.f)())
/*drawing color*/
#define GR_SET_COLOR(c)                    (GrDriver.iii.ofs = 0x06, (*GrDriver.f)(c))
/*plot point*/
#define GR_PUT_PIXEL(x,y)                  (GrDriver.iii.ofs = 0x09, (*GrDriver.f)(x,y))
/*fill rectangle x0,y0,x1,y1*/
#define GR_FILL_RECT(x0,y0,x1,y1)          (GrDriver.iii.ofs = 0x12, (*GrDriver.f)(x0,y0,x1,y1))
/*move rectangle vertically by dy (text scroll)*/
#define GR_SCROLL_RECT_Y(x0,y0,x1,y1,dy)   (GrDriver.iii.ofs = 0x15, (*GrDriver.f)(x0,y0,x1,y1,dy))
#define GR_PUT_CHAR(ch,x,y)                (GrDriver.iii.ofs = 0x1e, (*GrDriver.f)(ch,x,y))
#define GR_INIT_PALETTE()                  (GrDriver.iii.ofs = 0x24, (*GrDriver.f)())
#define GR_CYCLE_PALETTE(a)                (GrDriver.iii.ofs = 0x27, (*GrDriver.f)(a))
#define GR_INIT_MEMORY(seg,size)           (GrDriver.iii.ofs = 0x2a, (*GrDriver.f)(seg,size))
#define GR_PUT_TILE_SCREEN(tile,x,y)       (GrDriver.iii.ofs = 0x2d, (*GrDriver.f)(tile,x,y))
/*draw a bitmap on a surface (surface, x, y, bitmap, 0): the mouse pointer's entry*/
#define GR_DRAW_BITMAP(s,x,y,p,c)          (GrDriver.iii.ofs = 0x30, (*GrDriver.f)(s,x,y,p,c))
/*(slot, tile, rotation, pivotX, pivotY) build a rotated sprite*/
#define GR_DEFINE_SPRITE(i,a,b,c,d)        (GrDriver.iii.ofs = 0x33, (*GrDriver.f)(i,a,b,c,d))
/*draw sprite slot at x,y in the back buffer (also puts a saved background back)*/
#define GR_DRAW_SPRITE(i,x,y)              (GrDriver.iii.ofs = 0x36, (*GrDriver.f)(i,x,y))
/*save the back buffer under x,y into a sprite slot*/
#define GR_SAVE_SPRITE_BG(i,x,y)           (GrDriver.iii.ofs = 0x39, (*GrDriver.f)(i,x,y))
#define GR_PUT_TILE(tile,x,y)              (GrDriver.iii.ofs = 0x42, (*GrDriver.f)(tile,x,y))
#define GR_COPY_TO_SCREEN(x0,y0,x1,y1,x,y) (GrDriver.iii.ofs = 0x45, (*GrDriver.f)(x0,y0,x1,y1,x,y))
#define GR_FADE_TO_SCREEN(x0,y0,x1,y1,x,y) (GrDriver.iii.ofs = 0x48, (*GrDriver.f)(x0,y0,x1,y1,x,y))
#define GR_SET_ANIM_FRAME(a,b)             (GrDriver.iii.ofs = 0x4b, (*GrDriver.f)(a,b))

#else
/*the native port: the driver is C, called directly*/
#include "../port/gfx/mcga.h"
extern unsigned short wou_gr_entry;
#define GR_INIT(a)                         (wou_gr_entry = 0x00, mcga_attach_image(GrDriver.p, 13844), (struct tGr *)GRDRV_00(a))
#define GR_SHUTDOWN()                      (wou_gr_entry = 0x03, GRDRV_03())
#define GR_SET_COLOR(c)                    (wou_gr_entry = 0x06, GRDRV_06(c))
#define GR_PUT_PIXEL(x,y)                  (wou_gr_entry = 0x09, GRDRV_09(x,y))
#define GR_FILL_RECT(x0,y0,x1,y1)          (wou_gr_entry = 0x12, GRDRV_12(x0,y0,x1,y1))
#define GR_SCROLL_RECT_Y(x0,y0,x1,y1,dy)   (wou_gr_entry = 0x15, GRDRV_15(x0,y0,x1,y1,dy))
#define GR_PUT_CHAR(ch,x,y)                (wou_gr_entry = 0x1E, GRDRV_1E(ch,x,y))
#define GR_INIT_PALETTE()                  (wou_gr_entry = 0x24, GRDRV_24())
#define GR_CYCLE_PALETTE(a)                (wou_gr_entry = 0x27, GRDRV_27(a))
#define GR_INIT_MEMORY(seg,size)           (wou_gr_entry = 0x2A, GRDRV_2A(seg,size))
#define GR_PUT_TILE_SCREEN(tile,x,y)       (wou_gr_entry = 0x2D, GRDRV_2D(tile,x,y))
#define GR_DRAW_BITMAP(s,x,y,p,c)          (wou_gr_entry = 0x30, GRDRV_30(s,x,y,p,c))
#define GR_DEFINE_SPRITE(i,a,b,c,d)        (wou_gr_entry = 0x33, GRDRV_33(i,a,b,c,d))
#define GR_DRAW_SPRITE(i,x,y)              (wou_gr_entry = 0x36, GRDRV_36(i,x,y))
#define GR_SAVE_SPRITE_BG(i,x,y)           (wou_gr_entry = 0x39, GRDRV_39(i,x,y))
#define GR_PUT_TILE(tile,x,y)              (wou_gr_entry = 0x42, GRDRV_42(tile,x,y))
#define GR_COPY_TO_SCREEN(x0,y0,x1,y1,x,y) (wou_gr_entry = 0x45, GRDRV_45(x0,y0,x1,y1,x,y))
#define GR_FADE_TO_SCREEN(x0,y0,x1,y1,x,y) (wou_gr_entry = 0x48, GRDRV_48(x0,y0,x1,y1,x,y))
#define GR_SET_ANIM_FRAME(a,b)             (wou_gr_entry = 0x4B, GRDRV_4B(a,b))
#endif

#endif
