/*****************************************************************************

Copyright (c) 2024 Jaroslav Hensl <emulator@emulace.cz>

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

*****************************************************************************/

#include "winhack.h"
#include "vmm.h"
#include "vxd.h"

#include "vxd_lib.h"
#include "3d_accel.h"

#include "cursor.h"


#include "wram.h"
#include "code32.h"
#include "vx85598.h"

extern FBHDA_t *hda;

static void *mouse_buffer_mem = NULL;
volatile unsigned long vx_cursor_gen = 0; /* v10.105 */

#define CUR_MIN_SIZE (32*32*4)

#include "vxd_strings.h"

#include "vxd_mouse_conv.h"

void *mouse_buffer()
{
	if(mouse_buffer_mem == NULL)
	{
		mouse_buffer_mem = (void*)_PageAllocate(RoundToPages(MOUSE_BUFFER_SIZE), PG_SYS, 0, 0, PAGE_ALLOC_MIN, PAGE_ALLOC_MAX, NULL, PAGEFIXED|PAGEUSEALIGN);
	}
	
	return mouse_buffer_mem;
}

/* .843 (REVIEW_841K 10a 2): the hot spot's change count, odd while mouse_load writes it, so a move reads the visibility and both spots
 * as one set (one move placed by the old x spot and the new y spot) */
static volatile DWORD spot_gen;

static void mouse_notify_accel()
{
	if(!hda) return; /* .843 (10a 3): before FBHDA_init, or after it failed */
	hda->flags |= FB_MOUSE_NO_BLIT;
}

DWORD vx_cursor_bits = 1; /* v10.330 (review #173): the loaded shape's XOR bits a pixel (vxd_vesa.c's 8bpp hardware-cursor colours) */

BOOL mouse_load()
{
	DWORD ms = 0;
	void *andmask_ptr;
	void *xormask_ptr;
	CURSORSHAPE *cur;
	DWORD cbw;
	LONG x, y;
	
	//dbg_printf(dbg_mouse_load);
	
	if(!mouse_buffer_mem || !wram) return FALSE; /* .843 (10a 3) */
		

	cur = (CURSORSHAPE*)mouse_buffer_mem;
	/* v10.139 (review F04): the expanded masks hold 32x32 pixels; anything else (Windows 98 never sends it: DIBENG's Inquire reports 32x32) is refused before conversion */
	if(cur->cx <= 0 || cur->cy <= 0 || cur->cx > CURSOR_DMAX || cur->cy > CURSOR_DMAX || cur->cbWidth < (cur->cx + 7) / 8 || cur->cbWidth > 128 || /* v10.302 (review): the row length bounded here too (the DRV caps it) */
		(cur->BitsPixel != 1 && cur->BitsPixel != 8 && cur->BitsPixel != 15 && cur->BitsPixel != 16 && cur->BitsPixel != 24 && cur->BitsPixel != 32)) return FALSE;
	
	/* erase cursor if present */
	FBHDA_access_begin(FBHDA_ACCESS_MOUSE_MOVE);

	/* check and alocate/resize buffer */
	ms = (cur->cx * cur->cy * 4);
	if(ms < CUR_MIN_SIZE)
		ms = CUR_MIN_SIZE;


	x = wram->regs.s.cursor_x + wram->regs.s.cursor_spotx;
	y = wram->regs.s.cursor_y + wram->regs.s.cursor_spoty;

	/* v10.330 (review #146): the hot spot kept inside the shape (Windows' are; a larger one moved the cursor by it) */
	spot_gen++; /* .843: odd */
	wram->regs.s.cursor_spotx = cur->xHotSpot < 0 ? 0 : cur->xHotSpot >= cur->cx ? cur->cx - 1 : cur->xHotSpot;
	wram->regs.s.cursor_spoty = cur->yHotSpot < 0 ? 0 : cur->yHotSpot >= cur->cy ? cur->cy - 1 : cur->yHotSpot;

	wram->regs.s.cursor_x = x - wram->regs.s.cursor_spotx;
	wram->regs.s.cursor_y = y - wram->regs.s.cursor_spoty;
	wram->regs.s.cursor_w = cur->cx;
	wram->regs.s.cursor_h = cur->cy;

	andmask_ptr = (void*)(cur + 1);
	xormask_ptr = (void*)(((BYTE*)andmask_ptr) + cur->cbWidth*cur->cy);

	/* AND mask (always 1bpp) */
	expandmask(cur, cur->cbWidth, andmask_ptr, wram->cursor.andmask, 1);
	
	/* XOR mask (1bpp or screen bpp) */
	if(cur->BitsPixel == 1)
	{
		expandmask(cur, cur->cbWidth, xormask_ptr, wram->cursor.xormask, 1);
	}
	else
	{
		cbw = CURSOR_XOR_ROW(cur->BitsPixel, cur->cx); /* v10.279 (review): 15-bit rows are cx WORDs (expandmask15 reads them so); they were sized and stepped 15 bits a pixel */
		expandmask(cur, cbw, xormask_ptr, wram->cursor.xormask, cur->BitsPixel);
	}
	
	vx_cursor_bits = cur->BitsPixel;
	wram->regs.s.cursor_empty = cursor_is_empty();
	wram->regs.s.cursor_visible  = !wram->regs.s.cursor_empty;
	vx_cursor_gen++; /* v10.105: a new shape: the hardware cursor image is rebuilt on the next show */
	spot_gen++; /* .900L (R18_900K P03 B4): even again only once the position, the size, the masks, the visibility and the image's generation
	             * are all written (it turned even after the hot spot alone: a fast move between used the new hot spot with the old position) */
	
	//dbg_printf(dbg_mouse_status, mouse_valid, mouse_visible, mouse_empty);
	
	//dbg_printf(dbg_cursor_empty, mouse_empty);

	/* blit new cursor */
	FBHDA_access_end(FBHDA_ACCESS_MOUSE_MOVE);
	
	mouse_notify_accel();
	
	return TRUE;
}

/* v10.253: the hardware cursor's position-only path (vxd_vesa.c) */
BOOL VESA_cursor_fast_move(LONG x, LONG y);
static void mouse_move_impl(int x, int y);
void mouse_move(int x, int y)
{
	DWORD g, vis;
	LONG sx, sy;
	if(!wram) return; /* .843 (10a 3) */
	g = spot_gen; vis = wram->regs.s.cursor_visible; sx = wram->regs.s.cursor_spotx; sy = wram->regs.s.cursor_spoty;
	if((g & 1) || g != spot_gen)
	{
		/* .843 (10a 2): mouse_load was changing the hot spot: the three read and the move made inside one access bracket */
		FBHDA_access_begin(FBHDA_ACCESS_MOUSE_MOVE);
		wram->regs.s.cursor_x = x - wram->regs.s.cursor_spotx;
		wram->regs.s.cursor_y = y - wram->regs.s.cursor_spoty;
		FBHDA_access_end(FBHDA_ACCESS_MOUSE_MOVE);
		return;
	}
	if(vis && VESA_cursor_fast_move(x - sx, y - sy)) return;
	mouse_move_impl(x, y);
}
static void mouse_move_impl(int x, int y)
{
	//dbg_printf(dbg_mouse_move, x, y);
	
	
	if(wram->regs.s.cursor_visible)
	{
		FBHDA_access_begin(FBHDA_ACCESS_MOUSE_MOVE);
		wram->regs.s.cursor_x = x - wram->regs.s.cursor_spotx;
		wram->regs.s.cursor_y = y - wram->regs.s.cursor_spoty;
		FBHDA_access_end(FBHDA_ACCESS_MOUSE_MOVE);
	}
	else
	{
		DWORD g = spot_gen;
		LONG cx = x - wram->regs.s.cursor_spotx, cy = y - wram->regs.s.cursor_spoty;
		if(!(g & 1) && g == spot_gen) {wram->regs.s.cursor_x = cx; wram->regs.s.cursor_y = cy;}
		if((g & 1) || g != spot_gen) /* .900L (R18_900K P03 B5): tested again after the store too (a mouse_load between the test and the store
		                              * left the position made from the old hot spot): the bracket's move then */
		{
			FBHDA_access_begin(FBHDA_ACCESS_MOUSE_MOVE); /* .843 (10a 2) */
			wram->regs.s.cursor_x = x - wram->regs.s.cursor_spotx;
			wram->regs.s.cursor_y = y - wram->regs.s.cursor_spoty;
			FBHDA_access_end(FBHDA_ACCESS_MOUSE_MOVE);
		}
	}
}

void mouse_hide()
{
	//dbg_printf(dbg_mouse_hide);
	
	if(!wram) return; /* .843 (10a 3) */
	FBHDA_access_begin(FBHDA_ACCESS_MOUSE_MOVE);
	wram->regs.s.cursor_visible = 0;
	FBHDA_access_end(FBHDA_ACCESS_MOUSE_MOVE);
	
	mouse_notify_accel();
}

void mouse_invalidate()
{
	//dbg_printf(dbg_mouse_invalidate);
	
	
	if(!wram) return; /* .843 (10a 3) */
	wram->regs.s.cursor_empty   = 0;
	wram->regs.s.cursor_visible = 0;
	mouse_notify_accel();
}

