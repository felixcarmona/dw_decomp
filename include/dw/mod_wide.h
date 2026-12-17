#ifndef DW_MOD_WIDE_H
#define DW_MOD_WIDE_H
/*
 * MOD (wide view): Horizon Play's emulator core can offer a wider picture (docs/player.md): 1024x1024 of
 * VRAM, a display width of its own and texture pages below line 512. The game asks for it once at boot
 * (modWideDetect); on a console and on every other emulator the answer is no and nothing changes.
 * With it the frame buffers sit at (0,512) and (0,752), MOD_SCREEN_W wide, and every tile of a screen's
 * background stays in VRAM (the window is the whole map: MOD_WIN_COLS x MOD_WIN_ROWS).
 */
#include <sys/types.h>
#include <dw/types.h>

extern int16_t MOD_WIDE_W;	/* 0: the console's 320; else the picture's width */
extern int16_t MOD_SCREEN_W;	/* 320 or MOD_WIDE_W */
extern int16_t MOD_SCREEN_HALF;
extern int8_t MOD_WIN_COLS;	/* the background's tile window in VRAM: 4x3, or the whole map */
extern int8_t MOD_WIN_ROWS;

#define MOD_EDGE (MOD_SCREEN_HALF - 160)	/* how far each side edge is from the console's: 0 without the wide picture */

void modWideDetect(void);
void modWideDisplay(void);	/* tells the core the width (after every GPU reset) */
void modWideWindow(void);	/* MOD_WIN_COLS/ROWS and MAP_TILE_X/Y for the loaded map and its camera */
void modWideTileSlot(int32_t index, int16_t *x, int16_t *y);
u_short modWideTPage(int32_t x, int32_t y);
#endif
