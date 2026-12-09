/*****************************************************************************

Copyright (c) 2022  Michal Necasek
              2023  Jaroslav Hensl
Copyright (c) 2026 360ALASKA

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

/* dibcall.c (.804, rebuilt from scratch): the display driver's drawing layer.
 *
 * GDI's drawing calls for the screen come here. Each is drawn by the fastest proven path, and whatever no path of ours takes goes to
 * Microsoft's DIB engine (DIBENG.DLL), unchanged. A path only takes a call when it draws exactly the pixels DIBENG draws; the rules
 * below were measured on the boards against DIBENG (the tool named with each), and VX2DIBE (.804) checks all of them again, ours
 * against DIBENG in one session.
 *
 *   Engine (VxD, VX2D_submit)        fills of every ROP3 without a source (solid, 8x8 colour and mono patterns, hatches), screen to
 *                                     screen copies of every ROP3 (VX2ROP), the opaque rectangle of ExtTextOut, long pen-copy line
 *                                     segments (VX2LINE). Requests the VxD would decline for their size are kept here (the thresholds
 *                                     it publishes in FBHDA res0..res3 / rem2), so no call is made for them.
 *   Host transfers (VxD, VX2D_xfer)  memory bitmaps and DIBs drawn with ROPs that read the screen (staged into video memory and copied
 *                                     by the engine: the CPU reads video memory at about 30 MB/s), span lists and polygon bands with
 *                                     those ROPs, SaveScreenBitmap.
 *   CPU, straight into the screen    solid one-pixel lines (VX2LINE's rule, R2_COPYPEN, R2_NOTCOPYPEN, R2_BLACK, R2_XORPEN, R2_NOT),
 *                                     and (.804) DIBs converted into the 16 and 32 bpp screen: StretchDIBits (1:1 and whole-number
 *                                     enlargements) and SetDIBitsToDevice. These used to go to the VxD (VX2D_stretch), whose classes
 *                                     are switched off by default, so every one of them was a VxD call answered SKIP and then drawn
 *                                     by DIBENG. Now the DRV converts them itself: no VxD call, no page lock, no critical section.
 *   DIBENG                            everything else, through dibthunk.asm's forwarders or DIB_xxx directly.
 *
 * Every path can be switched off live (escape VXH_ESCAPE, command VXH_DIBCTL; not the registry): VX2DIBE draws each case with a path
 * on and off in the same session and compares the pixels and the times. Off sends that class of call to DIBENG.
 *
 * Interfaces this module keeps exactly (other files depend on them): the export names (makefile ordinals), the vx2d_* packets of
 * vx855_2d.h, the capture records of vx_hatch_diag.h (VX2AUTO, VX2GDI read them), vxgt_cnt (VXGTUNE, escape 0x8F74),
 * VX_fast_begin / VX_fast_end (enable.c), vx_host_mask (enable.c, the VxD writes it), vx_text_selector (init.c), the mouse words
 * (init.c, enable.c).
 *
 * The DRV runs with SS != DS (-zu): no near pointer to a local variable anywhere in this file; what the inline assembly reads or
 * writes is static. GDI serialises the calls (Win16Mutex), so the statics are not shared between two calls in flight. MoveCursor runs
 * at interrupt time and touches none of them. */

#include "winhack.h"
#include <gdidefs.h>
#include <dibeng.h>
#include <minivdd.h>
#include <string.h>

#include "minidrv.h"
#include "cursor.h"

#include "3d_accel.h"
#include "dpmi.h"
#include "pm16_calls.h"
#include "vx_hatch_diag.h"

#pragma code_seg( _TEXT )

/* _TEXT's selector, for DriverInit's page lock (init.c): MoveCursor, CheckCursor and the screen-switch hook run at interrupt time
 * from this segment. A real function here, so CS is _TEXT's. Must stay the first function of the segment's interrupt-time code. */
static WORD vx_cs_read(void);
#pragma aux vx_cs_read = "mov ax,cs" value [ax] modify exact [ax];
WORD FAR vx_text_selector(void) {return vx_cs_read();}
/* DGROUP's selector (the row buffers below live there) */
static WORD vx_ds(void);
#pragma aux vx_ds = "mov ax,ds" value [ax] modify exact [ax];

/* ------------------------------------------------------------------------------------------------------------------------------
 * Shared state
 * ------------------------------------------------------------------------------------------------------------------------------ */

void __far* mouse_buf = NULL;
BOOL mouse_vxd = FALSE;

/* The VxD's live ACCEL_HOST mask (host transfer classes: 1 XF_MONO, 2 XF_STAGE from 1-bit, 4 XF_STAGE from colour, 8 SaveScreenBitmap,
 * 16 XF_SPANS, 32 write-only band fills). The VxD writes its value here at every transfer and when a tool changes it; enable.c sets
 * all classes on at every bind. */
WORD vx_host_mask = 30;

/* VXGTUNE's counters (escape 0x8F74, 16 DWORDs): 0 CPU polylines, 1 CPU segments, 2 CPU line pixels, 3 clipped segments, 4 CPU
 * polylines that took the VxD's cursor exclusion, 5 fast DIBENG accesses (enable.c), 6 DIBENG accesses with the calls (enable.c),
 * 7 put-off cursor shows released, 8 polylines left to DIBENG, 9 (.804) DIBs drawn by the CPU, 10 (.804) their pixels, 11 (.804)
 * those whose source needed the scratch selector, 12 long segments sent to the engine, 13 32-bit DIBs onto the 32 bpp screen left
 * to DIBENG (it is as fast), 14 (.804) RLE DIBs drawn by the CPU, 15 (.804) DIBs the CPU path declined after the format checks. */
DWORD vxgt_cnt[16];

/* (.900A, CRITIQUE_R17B_897 S166, the owner's call: dibthunk.asm's call capture, VXH_ARM_CALLS, deleted: an off-by-default diagnostic whose
 * four tools (VX2DTD, VX2PRIM, VX2STRX, VX2SDI2) were in no package; it cost Pixel, Strblt, ScanLR and FastBorder about 20 instructions a
 * call while off) */

RECT vx_empty_rect; /* all zero: ExtTextOut's opaque rectangle once the engine has filled it */

/* .804: the live path mask (VXH_DIBCTL). All on at load. */
#define VXL_FILL    0x0001U /* engine fills (no source) */
#define VXL_COPY    0x0002U /* engine screen-to-screen copies */
#define VXL_HOST    0x0004U /* host transfers: memory bitmaps and DIBs with screen-reading ROPs */
#define VXL_LINES   0x0008U /* CPU lines (and their long segments on the engine) */
#define VXL_SPANS   0x0010U /* span lists and polygon bands on the engine */
#define VXL_TEXT    0x0020U /* ExtTextOut's opaque rectangle on the engine */
#define VXL_CPUDIB  0x0040U /* DIBs converted into the screen by the CPU */
#define VXL_SAVE    0x0080U /* SaveScreenBitmap */
/* (.894's VXL_S146, 0x0100: .899 fixed on, T897 a win on all three boards (+2.4 to +3.9% stretched, the pictures identical): its bit gone) */
/* (.900's S160 - S162, 0x100 - 0x400: hard-coded at .900H, T900G's VXGDIAB: S160 +1.9 / +2.4%, S161 +0.5 / +0.7%, S162 +2.5% at 32 bits,
 * never a loss beyond the noise; their bits stay unused) */
/* .900H (CRITIQUE_R18A), live A/Bs (VXREG AB S225 - S231, VXGDIAB v1.1), each the same pixels, on at load; the mask is a DWORD from .900H: */
/* (.900L: S225 0x800 (the 8-bit line fill by REP STOSD) and S226 0x1000 (2x enlargements by their own loops) hard-coded, T900J: VXGDIAB
 * v1.2's pictures the same as DIBENG on four boards; S226 +5.7 to +10.9% at 32 bits, S225 noise) */
/* (.900H's S227 0x2000: deleted at .900I, T900H 0 +-0.2% at every depth; S228 0x4000, S229 0x8000, S230 0x10000, S231 0x20000:
 * hard-coded at .900I, T900H: the pictures the same, S228 +6% at every depth, S229 +2.8 to +3.8%, S230 +1.4% at 32 bits, S231 +0.9%) */
#define VXL_ALL     0x000FFUL /* .900L: the eight paths; 0x100 - 0x20000 free (S225, S226 hard-coded) */ /* .900I: 0x018FF */
DWORD vx_dib_mask = VXL_ALL; /* not static: enable.c sets every path on again at each Enable (a test tool that died with paths off must not leave them off) */

#define VX_ROP_SRCCOPY 0x00CC0020UL

extern int WINAPI StretchDIBits_fwd(LPPDEVICE,WORD,WORD,WORD,WORD,WORD,WORD,WORD,WORD,WORD,LPVOID,LPBITMAPINFO,LPINT,DWORD,LPBRUSH,LPDRAWMODE,LPRECT);
extern WORD WINAPI DibToDevice_fwd(LPPDEVICE,WORD,WORD,WORD,WORD,LPRECT,LPDRAWMODE,LPVOID,LPBITMAPINFO,LPINT);

/* ------------------------------------------------------------------------------------------------------------------------------
 * Cursor
 * ------------------------------------------------------------------------------------------------------------------------------ */

void WINAPI __loadds MoveCursor(int absX, int absY)
{
	if(wEnabled)
	{
		if(mouse_vxd) mouse_move(absX, absY);
		else DIB_MoveCursorExt(absX, absY, lpDriverPDevice);
	}
}

/* The bytes of a cursor shape as the VxD reads them: the AND mask cbWidth bytes a row, the XOR mask cbWidth bytes a row at 1 bit, else
 * (BitsPixel x cx + 7) / 8 (a 15-bit pixel is a WORD). Shapes over 32x32, of another depth or larger than the shared buffer give 0
 * (hidden; Windows 98 never sends them: DIBENG's Inquire reports 32x32). */
static WORD mouse_cursor_size(CURSORSHAPE __far *c)
{
	DWORD s, cx, cy, cbw, bp;
	if(c->cx <= 0 || c->cy <= 0 || c->cx > 32 || c->cy > 32) return 0;
	cx = (DWORD)(long)c->cx; cy = (DWORD)(long)c->cy; cbw = (DWORD)(long)c->cbWidth; bp = c->BitsPixel;
	if(c->cbWidth < (short)((cx + 7) / 8) || c->cbWidth > 128) return 0;
	if(bp != 1 && bp != 8 && bp != 15 && bp != 16 && bp != 24 && bp != 32) return 0;
	s = cbw * cy;
	if(bp == 1) s += cbw * cy; else s += (bp == 15 ? cx * 2 : (bp * cx + 7) / 8) * cy;
	s += sizeof(CURSORSHAPE);
	if(s > 65000UL) return 0;
	return (WORD)s;
}

WORD WINAPI __loadds SetCursor_driver(CURSORSHAPE __far *lpCursor)
{
	WORD ms;
	if(!wEnabled) return 0;
	if(!mouse_vxd)
	{
		DIB_SetCursorExt(lpCursor, lpDriverPDevice);
		return 1;
	}
	if(lpCursor != NULL && (ms = mouse_cursor_size(lpCursor)) != 0)
	{
		_fmemcpy(mouse_buf, lpCursor, ms);
		return mouse_load() ? 1 : 0;
	}
	mouse_hide();
	return 1;
}

/* Exported as DISPLAY.104 */
void WINAPI __loadds CheckCursor( void )
{
	if(wEnabled && !mouse_vxd) DIB_CheckCursorExt(lpDriverPDevice);
}

/* ------------------------------------------------------------------------------------------------------------------------------
 * Diagnostics (vx_hatch_diag.h). Nothing is recorded unless a tool armed the capture; the record layouts are the tools' ABI.
 * ------------------------------------------------------------------------------------------------------------------------------ */

static vxh_reply vxh_log;

/* the next free record, cleared; NULL (the drop counted) when the log is full */
static vxh_record *vxh_new(void)
{
	vxh_record *p;
	if(vxh_log.count >= VXH_CAP) {vxh_log.dropped++; return NULL;}
	p = &vxh_log.records[(WORD)vxh_log.count];
	_fmemset(p, 0, sizeof(*p));
	p->seq = vxh_log.count++;
	p->bpp = wBpp;
	return p;
}


static void vxh_arm(WORD active)
{
	_fmemset(&vxh_log, 0, sizeof(vxh_log));
	vxh_log.cb = sizeof(vxh_log); vxh_log.magic = VXH_MAGIC; vxh_log.abi = 1; vxh_log.active = active;
}

/* the escape (control.c: VXH_ESCAPE). VXH_DIBCTL (.804): reserved = VXH_DIBCTL_SET | mask sets the path mask, 0 only reads it; the
 * reply is a vxh_dibctl_reply. */
LONG VX_hdiag_control(LPVOID in, LPVOID out)
{
	static vxh_command c;
	if(!in) return 0;
	_fmemcpy(&c, in, sizeof(c));
	if(c.cb != sizeof(c) || c.magic != VXH_MAGIC) return 0;
	if(c.command == VXH_DIBCTL)
	{
		vxh_dibctl_reply __far *r = (vxh_dibctl_reply __far *)out;
		if(c.reserved & ~(VXH_DIBCTL_SET | (DWORD)VXL_ALL)) return 0;
		if(c.reserved & VXH_DIBCTL_SET) vx_dib_mask = c.reserved & VXL_ALL;
		if(r)
		{
			_fmemset(r, 0, sizeof(*r));
			r->cb = sizeof(*r); r->magic = VXH_MAGIC; r->mask = vx_dib_mask; r->all = VXL_ALL; r->build = DRV_VER_BUILD;
			r->cpu_dibs = vxgt_cnt[9]; r->cpu_pixels = vxgt_cnt[10]; r->scratch = vxgt_cnt[11]; r->rle = vxgt_cnt[14]; r->declined = vxgt_cnt[15];
			r->host_mask = vx_host_mask;
		}
		return sizeof(vxh_dibctl_reply);
	}
	if(c.reserved) return 0;
	if(c.command == VXH_ARM) {vxh_arm(1); return 1;}
	if(c.command == VXH_ARM_BLITS) {vxh_arm(4); return 1;}
	if(c.command == VXH_STOP) {vxh_log.active = 0; return 1;}
	if(c.command == VXH_READ && out)
	{
		_fmemcpy(out, &vxh_log, sizeof(vxh_log));
		return sizeof(vxh_log);
	}
	return 0;
}

/* 'TEXT' record per ExtTextOut while armed (VXH_ARM): x,y,w,h the opaque rectangle (0 when none), flags = which conditions held,
 * style = wOptions, hatch = the engine's answer (FFFF no request), raw_fg = a clip rectangle given, colours of the draw mode */
static void vxh_text(WORD cond, WORD opts, WORD rr, LPRECT opaque, LPRECT clip, LPDRAWMODE dm)
{
	vxh_record *p;
	if(!(vxh_log.active & 1) || (p = vxh_new()) == NULL) return;
	p->rop = 0x54584554UL; p->flags = cond; p->style = opts; p->hatch = rr; p->raw_fg = clip ? 1 : 0;
	if(opaque) {p->x = opaque->left; p->y = opaque->top; p->w = opaque->right - opaque->left; p->h = opaque->bottom - opaque->top;}
	if(dm) {p->dm_valid = 1; p->bk_mode = (DWORD)(WORD)dm->bkMode; p->text_color = dm->TextColor; p->bk_color = dm->bkColor;}
}

/* a pattern fill's brush while armed (VXH_ARM); solid brushes only at 8 bpp, the hollow brush at every depth */
static void vxh_brush(WORD x, WORD y, WORD w, WORD h, DWORD rop, LPBRUSH brush, LPDRAWMODE dm)
{
	vxh_record *p; DIB_Brush32 __far *b = (DIB_Brush32 __far *)brush; DIB_Brush8 __far *b8 = (DIB_Brush8 __far *)brush; int k;
	if(!(vxh_log.active & 1) || !brush) return;
	if((b->dp32BrushFlags & COLORSOLID) && wBpp != 8 && b->dp32BrushStyle != BS_HOLLOW) return;
	if((p = vxh_new()) == NULL) return;
	p->rop = rop; p->x = x; p->y = y; p->w = w; p->h = h;
	p->flags = b->dp32BrushFlags; p->brush_bpp = b->dp32BrushBpp; p->style = b->dp32BrushStyle; p->hatch = b->dp32Hatch;
	p->raw_fg = b->dp32FgColor; p->raw_bg = b->dp32BgColor;
	for(k = 0; k < 8; k++)
	{
		p->mono[k>>2] |= (DWORD)b->dp32BrushMono[k*4] << ((k&3)*8);
		p->mask[k>>2] |= (DWORD)b->dp32BrushMask[k*4] << ((k&3)*8);
		p->bits[k] = (wBpp == 8) ? (DWORD)b8->dp8BrushBits[k] : (wBpp == 16) ? (DWORD)((WORD __far *)b->dp32BrushBits)[k] : ((DWORD __far *)b->dp32BrushBits)[k];
	}
	if(dm) {p->dm_valid = 1; p->bk_mode = (DWORD)(WORD)dm->bkMode; p->text_color = dm->TextColor; p->bk_color = dm->bkColor;}
	if(wBpp == 8) for(k = 0; k < 64; k++) if(b8->dp8BrushBits[k] == b8->dp8BrushBits[0]) p->eq64++;
}

static DWORD vx_lin(const void __far *p)
{
	DWORD b = DPMI_GetSegBase((WORD)(((DWORD)p) >> 16));
	if(!b || b == 0xFFFFFFFFUL) return 0;
	return b + (((DWORD)p) & 0xFFFFUL);
}

/* blit capture (VXH_ARM_BLITS): where a memory bitmap or a DIB is put on the screen, and who drew it (vx_hatch_diag.h) */
static vxh_record *vxb_new(DWORD tag, int x, int y, WORD w, WORD h, WORD sx, WORD sy, DWORD rop, LPRECT clip, WORD route, DWORD ret)
{
	vxh_record *p;
	if(!lpDriverPDevice || (p = vxh_new()) == NULL) return NULL;
	p->rop = tag; p->x = (DWORD)(long)x; p->y = (DWORD)(long)y; p->w = w; p->h = h; p->style = (DWORD)sx | ((DWORD)sy << 16);
	p->hatch = route; p->text_color = ret; p->raw_fg = rop;
	if(clip) {p->dm_valid = 1; p->mask[0] = (DWORD)(WORD)clip->left | ((DWORD)(WORD)clip->top << 16); p->mask[1] = (DWORD)(WORD)clip->right | ((DWORD)(WORD)clip->bottom << 16);}
	p->mono[0] = (DWORD)wScreenX | ((DWORD)wScreenY << 16); p->mono[1] = hda ? hda->pitch : 0;
	p->bits[4] = lpDriverPDevice->deFlags; p->bits[6] = 1;
	return p;
}
static void vxb_mem(DWORD tag, LPPDEVICE dst, int dx, int dy, WORD w, WORD h, LPPDEVICE src, WORD sx, WORD sy, DWORD rop, LPRECT clip, DWORD swh, WORD route, DWORD ret)
{
	vxh_record *p; WORD typ;
	if(!(vxh_log.active & 4) || !src || (LPVOID)src == (LPVOID)dst || dst != lpDriverPDevice) return;
	if((p = vxb_new(tag, dx, dy, w, h, sx, sy, rop, clip, route, ret)) == NULL) return;
	p->raw_bg = swh; typ = *(WORD __far *)src; p->flags = typ;
	if(typ == 0)
	{
		BITMAP __far *bm = (BITMAP __far *)src;
		p->brush_bpp = bm->bmBitsPixel; p->bits[0] = (DWORD)bm->bmWidth; p->bits[1] = (DWORD)(long)bm->bmHeight; p->bits[2] = (DWORD)bm->bmWidthBytes; p->bits[3] = vx_lin(bm->bmBits);
	}
	else if(typ == TYPE_DIBENG)
	{
		LPDIBENGINE e = (LPDIBENGINE)src; DWORD b;
		p->flags |= (DWORD)e->deFlags << 16; p->brush_bpp = e->deBitsPixel; p->bits[0] = e->deWidth; p->bits[1] = e->deHeight; p->bits[2] = (DWORD)e->deDeltaScan;
		b = DPMI_GetSegBase(e->deBitsSelector); p->bits[3] = (b && b != 0xFFFFFFFFUL) ? b + e->deBitsOffset : 0;
	}
}
static void vxb_dib(DWORD tag, LPPDEVICE dst, int dx, int dy, WORD w, WORD h, WORD sx, WORD sy, DWORD rop, LPRECT clip, LPVOID bits, LPBITMAPINFO info, DWORD swh, DWORD dwh, WORD route, DWORD ret)
{
	vxh_record *p; LPBITMAPINFOHEADER ih = (LPBITMAPINFOHEADER)info;
	if(!(vxh_log.active & 4) || dst != lpDriverPDevice) return;
	if((p = vxb_new(tag, dx, dy, w, h, sx, sy, rop, clip, route, ret)) == NULL) return;
	p->raw_bg = swh; p->bits[7] = dwh; p->bits[3] = bits ? vx_lin(bits) : 0;
	if(ih && ih->biSize >= 40)
	{
		p->brush_bpp = ih->biBitCount; p->flags = ih->biCompression | ((long)ih->biHeight < 0 ? 0x80000000UL : 0); p->bits[0] = (DWORD)ih->biWidth; p->bits[1] = (DWORD)ih->biHeight;
		p->bits[2] = (DWORD)((((DWORD)((long)ih->biWidth < 0 ? 0 : ih->biWidth) * ih->biBitCount + 31UL) / 32UL) * 4UL); p->bits[5] = ih->biClrUsed;
	}
}

/* (.900A, R17B S166: 'OUTP', the record of an Output call left to DIBENG while VXH_ARM_CALLS was on, gone with the call capture) */

/* ------------------------------------------------------------------------------------------------------------------------------
 * Helpers
 * ------------------------------------------------------------------------------------------------------------------------------ */

/* the screen, drawable now: ours, enabled, in video memory, not fenced (BUSY: the engine was lost), at a depth the engine draws */
static int vx_screen(LPPDEVICE d)
{
	return d && d == (LPPDEVICE)lpDriverPDevice && (wEnabled & 0x7FFFU) && hda && (lpDriverPDevice->deFlags & (VRAM | BUSY)) == VRAM && (wBpp == 8 || wBpp == 16 || wBpp == 32);
}

/* the engine cannot be stopped: the screen is fenced (BUSY) and nothing more is drawn into it, by us or by DIBENG */
static void vx_lost(void) {lpDriverPDevice->deFlags |= BUSY; wEnabled = 0;}

/* a VxD answer as a DDI result: DONE is success; FAILED (the command fired and the engine was reset) is a failure that is never
 * drawn again (an XOR drawn twice is not the picture); LOST fences the screen */
static BOOL vx_answer(WORD r)
{
	if(r == VX2D_LOST) vx_lost();
	return r == VX2D_DONE;
}

/* which operands a ROP3 uses (bit index of the truth table = P<<2 | S<<1 | D) */
static int vx_rop_s(BYTE r) {return ((r ^ (r >> 2)) & 0x33) != 0;}
static int vx_rop_p(BYTE r) {return ((r ^ (r >> 4)) & 0x0F) != 0;}
static int vx_rop_d(BYTE r) {return ((r ^ (r >> 1)) & 0x55) != 0;}
/* a ROP2 (1..16) as the ROP3 that does the same with the pattern as the pen or brush */
static BYTE vx_rop2_as_rop3(int rop2)
{
	BYTE r = (BYTE)(rop2 - 1);
	r = (BYTE)((r & 3) | ((r & 12) << 2));
	return (BYTE)(r | (r << 2));
}

/* the visible rectangle: [l,r) x [t,b) cut by the clip rectangle (if any) and the screen, in vc_*; 0 when nothing is left */
static long vc_l, vc_t, vc_r, vc_b;
static int vx_visible(long l, long t, long r, long b, LPRECT clip)
{
	if(clip)
	{
		if(clip->left > l) l = clip->left;
		if(clip->top > t) t = clip->top;
		if(clip->right < r) r = clip->right;
		if(clip->bottom < b) b = clip->bottom;
	}
	if(l < 0) l = 0;
	if(t < 0) t = 0;
	if(r > (long)wScreenX) r = wScreenX;
	if(b > (long)wScreenY) b = wScreenY;
	vc_l = l; vc_t = t; vc_r = r; vc_b = b;
	return r > l && b > t;
}

/* the colour of a solid brush realized at 16 or 32 bpp: the physical value at 16 bpp, R and B swapped from the COLORREF at 32 bpp
 * (measured: dp32FgColor holds the COLORREF) */
static DWORD vx_brush_color(DWORD c)
{
	if(wBpp == 16) return c & 0xFFFFUL;
	return (c & 0xFF00UL) | ((c & 255UL) << 16) | ((c >> 16) & 255UL);
}

/* the colour of a brush that draws one colour (for the fixed pattern operand of a copy) in vx_pc; 0 = not one colour. A brush whose
 * 64 realized pixels are all the same counts (VX2GDI: a 16 bpp solid brush came without COLORSOLID); a hatch, a hollow brush or a
 * brush made from a 1-bit bitmap never does. At 8 bpp DIBENG fills only the first 4 of a solid brush's 64 bytes (VX2AUTO v2.5). */
static DWORD vx_pc;
static int vx_solid(LPBRUSH brush)
{
	DIB_Brush32 __far *b = (DIB_Brush32 __far *)brush; DIB_Brush8 __far *b8 = (DIB_Brush8 __far *)brush; int k;
	if(!brush || b->dp32BrushStyle == BS_HOLLOW) return 0;
	if(!(b->dp32BrushFlags & COLORSOLID))
	{
		if(wBpp == 8 || b->dp32BrushBpp != (wBpp == 16 ? 20 : 32) || b->dp32BrushStyle == BS_HATCHED || (b->dp32BrushFlags & PATTERNMONO)) return 0;
		if(wBpp == 16)
		{
			WORD __far *pb = (WORD __far *)b->dp32BrushBits;
			for(k = 1; k < 64; k++) if(pb[k] != pb[0]) return 0;
			vx_pc = pb[0];
		}
		else
		{
			DWORD __far *pb = (DWORD __far *)b->dp32BrushBits;
			for(k = 1; k < 64; k++) if(pb[k] != pb[0]) return 0;
			vx_pc = pb[0] & 0x00FFFFFFUL;
		}
		return 1;
	}
	if(wBpp == 8)
	{
		for(k = 1; k < 4; k++) if(b8->dp8BrushBits[k] != b8->dp8BrushBits[0]) return 0;
		vx_pc = b8->dp8BrushBits[0];
		return 1;
	}
	if(b->dp32BrushBpp != (wBpp == 16 ? 20 : 32)) return 0;
	if(wBpp == 16)
	{
		WORD __far *pb = (WORD __far *)b->dp32BrushBits; /* (VX2PROOF: the converted colour; dp32FgColor keeps the COLORREF) */
		if(pb[1] != pb[0]) return 0;
		vx_pc = pb[0];
		return 1;
	}
	vx_pc = vx_brush_color(b->dp32FgColor);
	return 1;
}

/* 1 when the VxD would decline the request for its size alone (its thresholds, published in FBHDA res0..res3 and rem2): no call is
 * made. Same rule as VX2D_submit: force, and (bit 1) ROPs that read the screen, ignore the thresholds; fills at least rem2 rows high
 * go to the engine anyway. Without the VxD's 'VX' tag nothing is kept back. */
static int vx_pre_declined(const vx2d_request *q)
{
	DWORD p = hda->res0, area, min;
	if((p >> 16) != 0x5658UL || (p & 1UL)) return 0;
	if((p & 2UL) && q->op != VX2D_LINE && vx_rop_d((BYTE)q->rop)) return 0;
	if(q->op != VX2D_COPY && q->op != VX2D_LINE && hda->rem2 && q->height >= hda->rem2) return 0;
	area = q->width * q->height;
	min = q->op == VX2D_COPY ? hda->res3 : q->op == VX2D_LINE ? hda->res2 : hda->res1;
	return area < min;
}

/* ------------------------------------------------------------------------------------------------------------------------------
 * Engine requests (VX2D_submit)
 * ------------------------------------------------------------------------------------------------------------------------------ */

static vx2d_request vq; /* the request being built (one at a time: GDI serialises the calls) */

static void vq_init(WORD op, BYTE rop)
{
	_fmemset(&vq, 0, sizeof(vq));
	vq.cb = sizeof(vq); vq.abi = VX2D_ABI; vq.bpp = wBpp;
	vq.dst.pitch = hda->pitch; vq.dst.width = wScreenX; vq.dst.height = wScreenY; vq.src = vq.dst;
	vq.op = op; vq.rop = rop;
}

static WORD vq_send(void)
{
	if(vx_pre_declined(&vq)) return VX2D_SKIP;
	return VX_accel_submit(&vq);
}

/* A fill of (x,y,w,h) with a ROP3 that does not use the source, built into vq. VXF_NOP: the ROP leaves the screen as it is.
 * The brush rules (all measured against DIBENG):
 *   hollow brushes draw nothing whatever their flags (they come flagged COLORSOLID; InstallShield, VXHOLLOW): DIBENG's.
 *   hatches and 1-bit bitmap brushes take their colours from the draw mode; only PATCOPY and PATINVERT were measured with them.
 *   8 bpp: a solid brush's colour is its first byte (the first 4 equal; the other 60 are stale, VX2AUTO v2.5); a colour pattern or a
 *     hatch with a valid mask is the 64 realized bytes (screen-anchored, VX2AUTO v1.5; the background colour shows in TRANSPARENT
 *     mode too, v1.7); a 1-bit bitmap brush is its mono rows with the draw mode's colours (0 bits text colour, 1 bits background).
 *   16/32 bpp: the depth byte of a realized brush is 20 at 16 bpp and 32 at 32 bpp (v10.67e); a solid brush's colour is its first
 *     realized pixel at 16 bpp (VX2PROOF) and the swapped COLORREF at 32 bpp; a 1-bit bitmap brush is a MONO fill with the draw mode's
 *     physical colours (in the engine's order already; all 32 bits at 32 bpp, VX2AUTO v1.9); a colour pattern is MONO when it has
 *     two colours, else COLOR from the 64 realized pixels (the pattern RAM keeps state between commands, VX2PAT: the block goes
 *     through video memory, VX2COL). */
#define VXF_SKIP 0
#define VXF_OK   1
#define VXF_NOP  2
/* .900H (CRITIQUE_R18A S229): a byte's bits reversed (bit 7 to bit 0), built at the first use */
static BYTE vx_rev8[256]; static WORD vx_rev8_ok;
static void vx_rev8_make(void) {WORD i, j; for(i = 0; i < 256; i++) {BYTE r = 0; for(j = 0; j < 8; j++) if(i & (1 << j)) r |= (BYTE)(0x80 >> j); vx_rev8[i] = r;} vx_rev8_ok = 1;}
static WORD vx_fill_build(WORD x, WORD y, WORD w, WORD h, BYTE r3, DWORD rop, LPBRUSH brush, LPDRAWMODE dm)
{
	DIB_Brush32 __far *b = (DIB_Brush32 __far *)brush; DIB_Brush8 __far *b8 = (DIB_Brush8 __far *)brush;
	WORD k, xx, yy, fl, st; BYTE row; DWORD c;
	vq_init(VX2D_FILL, r3);
	vq.dx = x; vq.dy = y; vq.width = w; vq.height = h;
	if(r3 == 0xAA) return VXF_NOP;
	if(!vx_rop_p(r3)) return VXF_OK; /* BLACKNESS, DSTINVERT, WHITENESS */
	vxh_brush(x, y, w, h, rop, brush, dm);
	if(!brush) return VXF_SKIP;
	fl = b->dp32BrushFlags; st = b->dp32BrushStyle;
	if(st == BS_HOLLOW) return VXF_SKIP;
	if(r3 != 0xF0 && r3 != 0x5A && !(fl & COLORSOLID) && (st == BS_HATCHED || (fl & PATTERNMONO))) return VXF_SKIP;
	if(wBpp == 8)
	{
		if(fl & COLORSOLID)
		{
			for(k = 1; k < 4; k++) if(b8->dp8BrushBits[k] != b8->dp8BrushBits[0]) return VXF_SKIP;
			vq.fg = vq.bg = b8->dp8BrushBits[0];
			return VXF_OK;
		}
		if(st == BS_HATCHED && !(fl & MASKVALID)) return VXF_SKIP;
		if((fl & (PATTERNMONO | MONOVALID)) == (PATTERNMONO | MONOVALID))
		{
			if(!dm) return VXF_SKIP;
			{ /* .900H (S229; .900I hard-coded, T900H): the two colours masked once, not per pixel */
				const DWORD cb = dm->bkColor & 0xFFUL, cf = dm->TextColor & 0xFFUL;
				for(yy = 0; yy < 8; yy++) {const BYTE m = b8->dp8BrushMono[yy*4]; for(xx = 0; xx < 8; xx++) vq.pattern[yy*8+xx] = (m & (BYTE)(0x80 >> xx)) ? cb : cf;}
			}
		}
		else
		{
			if(fl & PATTERNMONO) return VXF_SKIP;
			for(k = 0; k < 64; k++) vq.pattern[k] = b8->dp8BrushBits[k];
		}
		vq.op = VX2D_COLOR; vq.fg = vq.bg = vq.pattern[0];
		return VXF_OK;
	}
	if(b->dp32BrushBpp != (wBpp == 16 ? 20 : 32)) return VXF_SKIP;
	vq.fg = vx_brush_color(b->dp32FgColor); vq.bg = vx_brush_color(b->dp32BgColor);
	if(fl & COLORSOLID)
	{
		if(wBpp == 16)
		{
			WORD __far *pb = (WORD __far *)b->dp32BrushBits;
			if(pb[1] != pb[0]) return VXF_SKIP;
			vq.fg = vq.bg = pb[0];
		}
		return VXF_OK;
	}
	if((fl & (PATTERNMONO | MONOVALID)) == (PATTERNMONO | MONOVALID))
	{
		DWORD mask = wBpp == 16 ? 0xFFFFUL : 0xFFFFFFFFUL;
		if(!dm) return VXF_SKIP;
		vq.op = VX2D_MONO; vq.fg = dm->TextColor & mask; vq.bg = dm->bkColor & mask;
		/* .900H (S229; .900I hard-coded, T900H): each row's bits reversed by the table */
		if(!vx_rev8_ok) vx_rev8_make();
		for(yy = 0; yy < 8; yy++) vq.mono[yy/4] |= (DWORD)vx_rev8[(BYTE)~b->dp32BrushMono[yy*4]] << ((3 - (yy & 3)) * 8);
		return VXF_OK;
	}
	if(fl & PATTERNMONO) return VXF_SKIP; /* .880 (CRITIQUE_R12_878 R10-126): a 1-bit brush without MONOVALID left to DIBENG, as at 8 bpp (it was copied from its colour bits) */
	if(st == BS_HATCHED && !(fl & MASKVALID)) return VXF_SKIP;
	{
		/* .900 (CRITIQUE_R17A_897 S160; .900H hard-coded, T900G): one pass: each pixel copied, the first that is not the foreground taken as the background,
		 * a third colour marked; the same fg, bg and choice as the three scans below */
		DWORD p, fg, bg = 0; WORD havebg = 0, more = 0;
		/* .900H (S229; .900I hard-coded, T900H): the colours not looked at once a third is found (the copy goes on) */
		{
			if(wBpp == 16) {const WORD __far *s = (const WORD __far *)b->dp32BrushBits; fg = s[0]; for(k = 0; k < 64; k++) {p = s[k]; vq.pattern[k] = p; if(!more && p != fg) {if(!havebg) {bg = p; havebg = 1;} else if(p != bg) more = 1;}}}
			else {const DWORD __far *s = (const DWORD __far *)b->dp32BrushBits; fg = s[0]; for(k = 0; k < 64; k++) {p = s[k]; vq.pattern[k] = p; if(!more && p != fg) {if(!havebg) {bg = p; havebg = 1;} else if(p != bg) more = 1;}}}
		}
		vq.fg = fg; vq.bg = havebg ? bg : fg;
		if(more) {vq.op = VX2D_COLOR; return VXF_OK;}
	}
	vq.op = VX2D_MONO;
	{ /* .900H (S229; .900I hard-coded, T900H): the foreground hoisted out of the loop */
		const DWORD f = vq.fg; const DWORD *pp = vq.pattern;
		for(yy = 0; yy < 8; yy++, pp += 8)
		{
			row = 0;
			for(xx = 0; xx < 8; xx++) if(pp[xx] == f) row |= (BYTE)(1 << xx);
			vq.mono[yy/4] |= (DWORD)row << ((3 - (yy & 3)) * 8);
		}
	}
	return VXF_OK;
}

/* BitBlt / 1:1 StretchBlt onto the screen by the engine: fills (no source) and copies from the screen itself (every ROP3; a ROP that
 * also uses the pattern takes it as a solid colour only). dx, dy, w, h are the DDI's words; the rectangle must lie on the screen. */
static WORD vx_blit_engine(WORD dx, WORD dy, LPPDEVICE src, WORD sx, WORD sy, WORD w, WORD h, DWORD rop, LPBRUSH brush, LPDRAWMODE dm, LPRECT clip)
{
	BYTE r3 = (BYTE)(rop >> 16);
	if((rop >> 24) || !w || !h) return VX2D_SKIP;
	if(dx >= wScreenX || dy >= wScreenY || w > wScreenX - dx || h > wScreenY - dy) return VX2D_SKIP;
	if(clip && !vx_visible(clip->left, clip->top, clip->right, clip->bottom, NULL)) return VX2D_DONE; /* nothing visible */
	if(vx_rop_s(r3))
	{
		if(!(vx_dib_mask & VXL_COPY) || src != (LPPDEVICE)lpDriverPDevice) return VX2D_SKIP;
		vq_init(VX2D_COPY, r3);
		if(vx_rop_p(r3))
		{
			if(!vx_solid(brush)) return VX2D_SKIP;
			vq.flags |= VX2D_FIXPAT; vq.fg = vq.bg = vx_pc;
		}
		vq.dx = dx; vq.dy = dy; vq.sx = sx; vq.sy = sy; vq.width = w; vq.height = h;
	}
	else
	{
		WORD b;
		if(!(vx_dib_mask & VXL_FILL)) return VX2D_SKIP;
		b = vx_fill_build(dx, dy, w, h, r3, rop, brush, dm);
		if(b == VXF_NOP) return VX2D_DONE;
		if(b != VXF_OK) return VX2D_SKIP;
	}
	if(clip) {vq.flags |= VX2D_CLIP; vq.left = vc_l; vq.top = vc_t; vq.right = vc_r; vq.bottom = vc_b;}
	return vq_send();
}

/* ------------------------------------------------------------------------------------------------------------------------------
 * Host transfers (VX2D_xfer)
 * ------------------------------------------------------------------------------------------------------------------------------ */

static vx2d_xfer vx_xq;

static void vx_xq_init(WORD op)
{
	_fmemset(&vx_xq, 0, sizeof(vx_xq));
	vx_xq.cb = sizeof(vx_xq); vx_xq.abi = VX2D_ABI; vx_xq.op = op; vx_xq.bpp = wBpp; vx_xq.mask_lin = vx_lin(&vx_host_mask);
	vx_xq.mask_out = 0xFFFFFFFFUL; /* 'not written' (a call that never reached the VxD must not set the mask to 0) */
}
static WORD vx_xq_run(void)
{
	WORD r = VX_xfer_submit(&vx_xq);
	if(vx_xq.mask_out < 64) vx_host_mask = (WORD)vx_xq.mask_out;
	return r; /* LOST is the caller's to record (vx_lost): the capture records show the device as it was when the call came */
}

/* a brush that is not one colour (dithered, or made from a colour bitmap) as the pattern operand of a staged blit: its realized pixels
 * as the PATCOPY fill of the same rectangle takes them (VX2D_XF_COLPAT). 0 = the pattern is in vx_xq, else 1 no brush, 2 a kind of
 * brush that stays with DIBENG (solid ones go as a fixed colour, hatches, 1-bit bitmap brushes and hollow brushes are DIBENG's), 3 the
 * fill would not be built */
static WORD vx_mb_rr = 0xFFFF, vx_mb_op;
static WORD vx_colpat(int l, int t, WORD w, WORD h, LPBRUSH brush, LPDRAWMODE dm)
{
	DIB_Brush32 __far *pb = (DIB_Brush32 __far *)brush; WORD b;
	if(!brush) return 1;
	if((pb->dp32BrushFlags & (COLORSOLID | PATTERNMONO)) || pb->dp32BrushStyle == BS_HATCHED || pb->dp32BrushStyle == BS_HOLLOW) return 2;
	b = vx_fill_build((WORD)l, (WORD)t, w, h, 0xF0, 0x00F00000UL, brush, dm);
	vx_mb_rr = b == VXF_OK ? 9 : 0; vx_mb_op = (WORD)vq.op;
	if(b != VXF_OK || (vq.op != VX2D_COLOR && vq.op != VX2D_MONO)) return 3;
	_fmemcpy(&vx_xq.tpl, &vq, sizeof(vq));
	vx_xq.flags |= VX2D_XF_COLPAT;
	return 0;
}

/* 'MBSK' (VXH_ARM): why a blit from a memory bitmap whose ROP uses the pattern was left to DIBENG. style = the exit (numbered as
 * since .595: 1 class off, 2 not drawable, 3 negative extent, 4 ROP, 5-6 GDI bitmap, 7-12 DIB engine bitmap, 13 other source type,
 * 14 no draw mode, 15 class off in the VxD's mask, 16 ROP does not read the screen, 17 mono copy at 8 bpp, 18 source outside the
 * bitmap, 19 no linear address, 20-22 the pattern (vx_colpat's answer + 19)) */
static LPBRUSH vx_mb_brush; static LPPDEVICE vx_mb_src; static DWORD vx_mb_rop;
static WORD vx_mb_skip(WORD n)
{
	vxh_record *p; DIB_Brush32 __far *b = (DIB_Brush32 __far *)vx_mb_brush;
	if(!(vxh_log.active & 1) || !vx_rop_p((BYTE)(vx_mb_rop >> 16)) || (vx_mb_rop >> 24)) return VX2D_SKIP;
	if((p = vxh_new()) == NULL) return VX2D_SKIP;
	p->rop = 0x4B53424DUL; p->style = n;
	if(b) {p->flags = b->dp32BrushFlags; p->brush_bpp = b->dp32BrushBpp; p->hatch = b->dp32BrushStyle;} else p->hatch = 0xFFFFUL;
	if(vx_mb_src) {p->raw_fg = *(WORD __far *)vx_mb_src; if(p->raw_fg == TYPE_DIBENG) p->raw_bg = ((LPDIBENGINE)vx_mb_src)->deFlags;}
	p->bits[0] = vx_mb_rop; p->bits[1] = vx_mb_rr; p->bits[2] = vx_mb_op;
	return VX2D_SKIP;
}

/* BitBlt / 1:1 StretchBlt from a memory bitmap onto the screen through the VxD. A 1-bit GDI bitmap: 0 bits take the draw mode's text
 * colour, 1 bits its background colour (both physical); SRCCOPY is DIBENG's (XF_MONO deleted in .885: no faster than DIBENG), a ROP
 * that reads the screen through the staging block. A bitmap in the screen's own format (a DIB engine
 * bitmap or a DIB section): ROPs that read the screen through the staging block. Everything else (SRCCOPY and the other ROPs that only
 * write) is DIBENG's: it writes as fast as the CPU can. */
static WORD vx_memblit(WORD dx, WORD dy, LPPDEVICE src, WORD sx, WORD sy, WORD w, WORD h, DWORD rop, LPBRUSH brush, LPDRAWMODE dm, LPRECT clip)
{
	BYTE r3 = (BYTE)(rop >> 16); WORD typ, W, H, bpp, sel; DWORD off, base, mask; long stride, nsx, nsy; int mono;
	vx_mb_brush = brush; vx_mb_src = src; vx_mb_rop = rop; vx_mb_rr = 0xFFFF; vx_mb_op = 0;
	if(!(vx_dib_mask & VXL_HOST) || !(vx_host_mask & 7)) return vx_mb_skip(1);
	if((wBpp != 8 && wBpp != 16 && wBpp != 32) || !w || !h) return vx_mb_skip(2);
	if((short)w <= 0 || (short)h <= 0) return vx_mb_skip(3);
	if((rop >> 24) || !vx_rop_s(r3)) return vx_mb_skip(4);
	typ = *(WORD __far *)src;
	if(typ == 0)
	{
		BITMAP __far *bm = (BITMAP __far *)src;
		if(bm->bmPlanes != 1 || bm->bmBitsPixel != 1 || bm->bmSegmentIndex || !bm->bmBits) return vx_mb_skip(5);
		bpp = 1; W = (WORD)bm->bmWidth; H = (WORD)bm->bmHeight; stride = (long)bm->bmWidthBytes;
		sel = (WORD)(((DWORD)bm->bmBits) >> 16); off = ((DWORD)bm->bmBits) & 0xFFFFUL;
		if(off + (DWORD)stride * H > 65536UL) return vx_mb_skip(6);
	}
	else if(typ == TYPE_DIBENG)
	{
		LPDIBENGINE e = (LPDIBENGINE)src;
		if(e->deFlags & (VRAM | OFFSCREEN | BUSY | BANKEDVRAM | BANKEDSCAN | NOT_FRAMEBUFFER)) return vx_mb_skip(7);
		if(e->dePlanes != 1) return vx_mb_skip(8);
		bpp = e->deBitsPixel; W = e->deWidth; H = e->deHeight; stride = (long)e->deDeltaScan; sel = e->deBitsSelector; off = e->deBitsOffset;
		if(bpp == 1) return vx_mb_skip(9); /* a 1-bit DIB engine bitmap takes its colours from its own table: not measured */
		if(bpp != wBpp) return vx_mb_skip(10);
		if(wBpp == 16 && ((e->deFlags ^ lpDriverPDevice->deFlags) & FIVE6FIVE)) return vx_mb_skip(11);
		if(wBpp == 8 && (e->deFlags & SELECTEDDIB)) return vx_mb_skip(12); /* an 8-bit DIB section's indices go through its colour table */
		/* .900 (CRITIQUE_R17A_897 R10-377): background palette translation (DIB_SetPaletteTranslateExt's non-identity table marks the screen's
		 * PDEVICE PALETTE_XLAT): DIBENG translates the indices of a memory -> screen blit, this path copies them as they are. The screen's flag
		 * decides; the source's is tested too */
		if(wBpp == 8 && ((lpDriverPDevice->deFlags | e->deFlags) & PALETTE_XLAT)) return vx_mb_skip(12);
	}
	else return vx_mb_skip(13);
	mono = bpp == 1;
	if(mono && !dm) return vx_mb_skip(14);
	if(mono && r3 == 0xCC) return vx_mb_skip(15); /* .885 (CRITIQUE_884 U104): a mono SRCCOPY is DIBENG's (XF_MONO deleted: no faster, off in every mask) */
	if(!(mono ? (vx_host_mask & 2) : (vx_host_mask & 4))) return vx_mb_skip(15);
	if(!vx_rop_d(r3)) return vx_mb_skip(16);
	/* the visible rectangle; the source moves with it (in 32 bits: a sum past 65535 must not wrap to a small position) */
	if(!vx_visible((long)(short)dx, (long)(short)dy, (long)(short)dx + w, (long)(short)dy + h, clip)) return clip ? VX2D_DONE : VX2D_SKIP;
	nsx = (long)sx + (vc_l - (long)(short)dx); nsy = (long)sy + (vc_t - (long)(short)dy);
	if(nsx < 0 || nsy < 0 || nsx >= (long)W || nsy >= (long)H) return vx_mb_skip(18);
	w = (WORD)(vc_r - vc_l); h = (WORD)(vc_b - vc_t);
	if(w > W - (WORD)nsx || h > H - (WORD)nsy) return vx_mb_skip(18);
	base = DPMI_GetSegBase(sel);
	if(!base || base == 0xFFFFFFFFUL) return vx_mb_skip(19);
	mask = wBpp == 8 ? 0xFFUL : wBpp == 16 ? 0xFFFFUL : 0xFFFFFFFFUL;
	vx_xq_init(VX2D_XF_STAGE);
	vx_xq.rop = r3; vx_xq.dx = (DWORD)vc_l; vx_xq.dy = (DWORD)vc_t; vx_xq.w = w; vx_xq.h = h;
	vx_xq.src_lin = base + off; vx_xq.src_bits = bpp; vx_xq.src_x = (DWORD)nsx; vx_xq.src_y = (DWORD)nsy; vx_xq.src_w = W; vx_xq.src_h = H; vx_xq.src_stride = stride;
	if(mono) {vx_xq.fg = dm->bkColor & mask; vx_xq.bg = dm->TextColor & mask;}
	if(vx_rop_p(r3))
	{
		if(vx_solid(brush)) {vx_xq.flags |= VX2D_XF_FIXPAT; vx_xq.pfg = vx_pc;}
		else {WORD cw = vx_colpat((int)vc_l, (int)vc_t, w, h, brush, dm); if(cw) return vx_mb_skip(19 + cw);}
	}
	return vx_xq_run();
}

/* StretchDIBits 1:1 with a ROP that reads the screen (a blit from a DIB section reaches the driver this way, VX2GDI v1.1): a 32-bit
 * source onto the 32 bpp screen or a 5-6-5 source onto the 16 bpp screen through the staging block. sy counts from the bottom of the
 * picture for both row orders (VX2SDI2). */
static WORD vx_dib_masks(LPBITMAPINFOHEADER h, DWORD r, DWORD g, DWORD b);
static WORD vx_dib_rop(int dx, int dy, WORD w, WORD h, WORD sx, WORD sy, LPVOID bits, LPBITMAPINFO info, LPINT trans, DWORD rop, LPBRUSH brush, LPRECT clip)
{
	LPBITMAPINFOHEADER bh = (LPBITMAPINFOHEADER)info; BYTE r3 = (BYTE)(rop >> 16); long W, Hh, stride; WORD H, t0; DWORD base;
	if(!(vx_dib_mask & VXL_HOST) || !(vx_host_mask & 4) || !bits) return VX2D_SKIP;
	if(wBpp != 16 && wBpp != 32) return VX2D_SKIP;
	if((rop >> 24) || !vx_rop_s(r3) || !vx_rop_d(r3)) return VX2D_SKIP;
	if(bh->biSize < 40 || bh->biSize > 256 || bh->biPlanes != 1 || bh->biBitCount != wBpp || trans) return VX2D_SKIP;
	if(wBpp == 32 && bh->biCompression != 0 && !vx_dib_masks(bh, 0xFF0000UL, 0xFF00UL, 0xFFUL)) return VX2D_SKIP; /* .816 (review): 8-8-8 BITFIELDS is the screen's own format (vx_cpu_dib takes it) */
	if(wBpp == 16 && !vx_dib_masks(bh, 0xF800UL, 0x07E0UL, 0x001FUL)) return VX2D_SKIP;
	W = bh->biWidth; Hh = bh->biHeight;
	if(W <= 0 || W > 4096L || !Hh || Hh > 4096L || Hh < -4096L) return VX2D_SKIP;
	H = (WORD)(Hh < 0 ? -Hh : Hh); stride = ((W * wBpp + 31L) / 32L) * 4L;
	if(sx > (WORD)W || w > (WORD)W - sx || sy > H || h > H - sy) return VX2D_SKIP;
	t0 = (WORD)(H - sy - h); /* the rectangle's first row counted from the top */
	if(!vx_visible(dx, dy, (long)dx + w, (long)dy + h, clip)) return VX2D_DONE;
	sx = (WORD)(sx + (vc_l - dx)); t0 = (WORD)(t0 + (vc_t - dy)); w = (WORD)(vc_r - vc_l); h = (WORD)(vc_b - vc_t);
	base = vx_lin(bits);
	if(!base) return VX2D_SKIP;
	vx_xq_init(VX2D_XF_STAGE);
	vx_xq.rop = r3; vx_xq.dx = (DWORD)vc_l; vx_xq.dy = (DWORD)vc_t; vx_xq.w = w; vx_xq.h = h; vx_xq.src_bits = wBpp;
	vx_xq.src_x = sx; vx_xq.src_y = t0; vx_xq.src_w = (DWORD)W; vx_xq.src_h = H;
	if(Hh < 0) {vx_xq.src_lin = base; vx_xq.src_stride = stride;}
	else {vx_xq.src_lin = base + (DWORD)stride * (H - 1); vx_xq.src_stride = -stride;} /* row 0 = the top row */
	if(vx_rop_p(r3))
	{
		if(vx_solid(brush)) {vx_xq.flags |= VX2D_XF_FIXPAT; vx_xq.pfg = vx_pc;}
		else if(vx_colpat((int)vc_l, (int)vc_t, w, h, brush, NULL)) return VX2D_SKIP;
	}
	{WORD rr = vx_xq_run(); if(rr == VX2D_LOST) vx_lost(); return rr;}
}

/* Output's filled shapes (OS_SCANLINES, OS_POLYSCANLINE) honour the draw mode's background mode, unlike PatBlt (VX2AUTO v1.7: DIBENG's
 * BitBlt paints a hatch's background colour in TRANSPARENT mode too). In TRANSPARENT mode DIBENG's Output draws only the hatch lines,
 * for every ROP2 including R2_NOT, which does not read the brush (.806B VX2DIBE SHAPE/9 and /10: a TRANSPARENT hatched Rectangle with
 * R2_XORPEN or R2_NOT, the 249 of 284 columns between the lines inverted by the engine and left alone by DIBENG, at 8, 16 and 32 bpp).
 * The engine's transparent mono fill is unmeasured against DIBENG and refused at 8 bpp, so these brushes stay with DIBENG: a hatch or
 * a brush made from a 1-bit bitmap in TRANSPARENT mode, and a hollow brush (which draws nothing whatever the ROP). 1 = the engine may
 * draw it. */
static int vx_shape_brush(LPPBRUSH brush, LPDRAWMODE dm)
{
	DIB_Brush32 __far *b = (DIB_Brush32 __far *)brush; /* (style and flags lie at the same place in the brushes of every depth) */
	if(b->dp32BrushStyle == BS_HOLLOW) return 0;
	if(dm->bkMode == TRANSPARENT && !(b->dp32BrushFlags & COLORSOLID) && (b->dp32BrushStyle == BS_HATCHED || (b->dp32BrushFlags & PATTERNMONO))) return 0;
	return 1;
}

/* Output OS_SCANLINES: lpPoints[0].ycoord is the line, the other points are segments (xcoord = first pixel, ycoord = one past the
 * last), filled with the brush and the draw mode's ROP2. Only ROPs that read the screen (DIBENG writes a plain fill as fast as the
 * CPU can): one VxD call for the whole line. 1 drawn, 2 fired and failed (not drawn again), 0 nothing drawn. */
static int vx_spans(WORD wCount, LPPOINT lpPoints, LPPBRUSH brush, LPDRAWMODE dm, LPRECT clip)
{
	PTTYPE __far *pt = (PTTYPE __far *)lpPoints; int rop2, i, y, a, b; WORD n = 0, rr; BYTE r3;
	if(!(vx_dib_mask & VXL_SPANS) || !(vx_host_mask & 16)) return 0;
	if(wCount < 2 || wCount - 1 > VX2D_XF_SPANS_MAX || !pt || !brush || !dm || !vx_shape_brush(brush, dm)) return 0;
	rop2 = dm->Rop2;
	if(rop2 < 1 || rop2 > 16) return 0;
	r3 = vx_rop2_as_rop3(rop2);
	if(!vx_rop_d(r3) || r3 == 0xAA) return 0;
	if(!vx_visible(0, 0, wScreenX, wScreenY, clip)) return 0;
	y = pt[0].ycoord;
	if(y < (int)vc_t || y >= (int)vc_b) return 0;
	vx_xq_init(VX2D_XF_SPANS);
	for(i = 1; i < (int)wCount; i++)
	{
		a = pt[i].xcoord; b = pt[i].ycoord;
		if(a < (int)vc_l) a = (int)vc_l;
		if(b > (int)vc_r) b = (int)vc_r;
		if(a < b) {vx_xq.sp[n*3] = (WORD)y; vx_xq.sp[n*3+1] = (WORD)a; vx_xq.sp[n*3+2] = (WORD)b; n++;}
	}
	if(!n) return 0;
	if(vx_fill_build(vx_xq.sp[1], (WORD)y, (WORD)(vx_xq.sp[2] - vx_xq.sp[1]), 1, r3, (DWORD)r3 << 16, brush, dm) != VXF_OK) return 0;
	_fmemcpy(&vx_xq.tpl, &vq, sizeof(vq)); vx_xq.n = n;
	rr = vx_xq_run();
	if(rr == VX2D_LOST) {vx_lost(); return 2;}
	return rr == VX2D_DONE ? 1 : rr == VX2D_FAILED ? 2 : 0;
}

/* Output OS_POLYSCANLINE (filled shapes and wide pens, between OS_BEGINNSCAN and OS_ENDNSCAN): wCount GDI region scans of WORDs
 * count, top, bottom (exclusive), count x values (pairs: first pixel, one past the last), count again. Each pair is a rectangle filled
 * with the brush and the ROP2. ROPs that read the screen (and write-only ones with the VxD's mask bit 32). */
static int vx_polyscan(WORD wCount, LPPOINT lpPoints, LPPBRUSH brush, LPDRAWMODE dm, LPRECT clip)
{
	WORD __far *p = (WORD __far *)lpPoints; int rop2; WORD n = 0, rr, s, k; BYTE r3;
	if(!(vx_dib_mask & VXL_SPANS) || !(vx_host_mask & 16)) return 0;
	if(!wCount || !p || !brush || !dm || !vx_shape_brush(brush, dm)) return 0;
	rop2 = dm->Rop2;
	if(rop2 < 1 || rop2 > 16) return 0;
	r3 = vx_rop2_as_rop3(rop2);
	if(!vx_rop_d(r3) && !(vx_host_mask & 32)) return 0;
	if(r3 == 0xAA) return 1;
	if(!vx_visible(0, 0, wScreenX, wScreenY, clip)) return 0;
	vx_xq_init(VX2D_XF_SPANS); vx_xq.flags = VX2D_XF_RECTS;
	for(s = 0; s < wCount; s++)
	{
		WORD cnt = p[0]; int top = (int)(short)p[1], bot = (int)(short)p[2];
		if((cnt & 1) || cnt > 192 || p[3+cnt] != cnt) return 0; /* not the scan layout we know */
		if(top < (int)vc_t) top = (int)vc_t;
		if(bot > (int)vc_b) bot = (int)vc_b;
		for(k = 0; k < cnt && top < bot; k += 2)
		{
			int a = (int)(short)p[3+k], b = (int)(short)p[4+k];
			if(a < (int)vc_l) a = (int)vc_l;
			if(b > (int)vc_r) b = (int)vc_r;
			if(a >= b) continue;
			if(n >= 96) return 0;
			vx_xq.sp[n*4] = (WORD)top; vx_xq.sp[n*4+1] = (WORD)a; vx_xq.sp[n*4+2] = (WORD)b; vx_xq.sp[n*4+3] = (WORD)(bot - top); n++;
		}
		p += 4 + cnt;
	}
	if(!n) return 1; /* everything clipped away */
	if(vx_fill_build(vx_xq.sp[1], vx_xq.sp[0], (WORD)(vx_xq.sp[2] - vx_xq.sp[1]), vx_xq.sp[3], r3, (DWORD)r3 << 16, brush, dm) != VXF_OK) return 0;
	_fmemcpy(&vx_xq.tpl, &vq, sizeof(vq)); vx_xq.n = n;
	rr = vx_xq_run();
	if(rr == VX2D_LOST) {vx_lost(); return 2;}
	return rr == VX2D_DONE ? 1 : rr == VX2D_FAILED ? 2 : 0;
}

/* ------------------------------------------------------------------------------------------------------------------------------
 * Direct screen access by the CPU. While the cursor is the hardware one the VxD's exclusion calls are skipped (VX_fast_begin: the
 * busy count goes up before the cursor state is read, so the VxD puts off showing a software cursor until VX_fast_end); otherwise
 * the VxD's exclusion of the rectangle. With DIBENG's own software cursor (no VxD cursor) DIBENG excludes it, as BeginAccess_VXD does.
 * ------------------------------------------------------------------------------------------------------------------------------ */

/* FBHDA rem3 bits 31:16: GDI options published by the VxD (0x8000 | bit 0 CPU lines | bit 1 fast access | ACCEL_CPULINE_MAX/16 << 2
 * | ACCEL_CPULINE_MAXY/16 << 8); bits 15:0 the driver's busy count (written only here). rem4: 'CU' << 16 | bit 0 direct VRAM | bit 1
 * a software cursor is in the screen | bit 2 a show was put off. */
static WORD vx_busy;
#define VX_GDI_FEAT() (((volatile WORD __far *)&hda->rem3)[1])
#define VX_CUR_TAG() (((volatile WORD __far *)&hda->rem4)[1])
#define VX_CUR_LO() (((volatile WORD __far *)&hda->rem4)[0])

void VX_fast_end(void)
{
	if(vx_busy) vx_busy--;
	((volatile WORD __far *)&hda->rem3)[0] = vx_busy;
	if(!vx_busy && (VX_CUR_LO() & 4)) {FBHDA_access_rect(0, 0, 0, 0); FBHDA_access_end(0); vxgt_cnt[7]++;}
}

int VX_fast_begin(void)
{
	if(!hda || (VX_GDI_FEAT() & 0x8002U) != 0x8002U || VX_CUR_TAG() != 0x4355U) return 0;
	vx_busy++; ((volatile WORD __far *)&hda->rem3)[0] = vx_busy; /* busy before the cursor state is read */
	if((VX_CUR_LO() & 3) != 1) {VX_fast_end(); return 0;}
	return 1;
}

static WORD va_fast;
/* [l,r) x [t,b) on the screen; 1 when the fast way was taken */
static WORD vx_access_begin(long l, long t, long r, long b)
{
	VX_SETTLE();
	va_fast = (WORD)VX_fast_begin();
	if(!va_fast) FBHDA_access_rect((DWORD)l, (DWORD)t, (DWORD)r, (DWORD)b);
	if(!mouse_vxd) DIB_BeginAccess((LPPDEVICE)lpDriverPDevice, (WORD)l, (WORD)t, (WORD)(r - 1), (WORD)(b - 1), CURSOREXCLUDE);
	return va_fast;
}
static void vx_access_end(void)
{
	if(!mouse_vxd) DIB_EndAccess((LPPDEVICE)lpDriverPDevice, CURSOREXCLUDE);
	if(va_fast) VX_fast_end(); else FBHDA_access_end(0);
}

/* ------------------------------------------------------------------------------------------------------------------------------
 * CPU lines (VX2LINE, VXGTUNE: 0 pixels differ from DIBENG). n = the major length, m = the minor one, e0 = 2m - n - (1 when Y
 * increases); each of the n pixels is drawn, then e >= 0 takes the minor step and adds 2(m - n), else adds 2m; the major step always;
 * the end point is not drawn. Kinds: 0/1/2 pen copy at 8/16/32 bpp, 3/4/5 XOR.
 * ------------------------------------------------------------------------------------------------------------------------------ */

static DWORD ln_off, ln_n, ln_e, ln_ilt, ln_ige, ln_maj, ln_min, ln_col; static WORD ln_sel, ln_kind;

/* one run of ln_n pixels from ln_off */
static void vx_line_run(void)
{
 _asm {
  .386
  push eax
  push ebx
  push ecx
  push edx
  push esi
  push edi
  push es
  mov ax,[ln_sel]
  mov es,ax
  mov edi,[ln_off]
  mov ecx,[ln_n]
  mov edx,[ln_e]
  mov esi,[ln_maj]
  mov ebx,[ln_min]
  mov eax,[ln_col]
  test ecx,ecx
  jz LDONE
  cmp word ptr [ln_kind],2
  je L32
  cmp word ptr [ln_kind],1
  je L16
  cmp word ptr [ln_kind],5
  je X32
  cmp word ptr [ln_kind],4
  je X16
  cmp word ptr [ln_kind],3
  je X8
 L8:
  mov es:[edi],al
  add edi,esi
  test edx,edx
  js N8
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz L8
  jmp LDONE
 N8:
  add edx,[ln_ilt]
  dec ecx
  jnz L8
  jmp LDONE
 L16:
  mov es:[edi],ax
  add edi,esi
  test edx,edx
  js N16
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz L16
  jmp LDONE
 N16:
  add edx,[ln_ilt]
  dec ecx
  jnz L16
  jmp LDONE
 L32:
  mov es:[edi],eax
  add edi,esi
  test edx,edx
  js N32
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz L32
  jmp LDONE
 N32:
  add edx,[ln_ilt]
  dec ecx
  jnz L32
  jmp LDONE
 X8:
  xor es:[edi],al
  add edi,esi
  test edx,edx
  js Y8
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz X8
  jmp LDONE
 Y8:
  add edx,[ln_ilt]
  dec ecx
  jnz X8
  jmp LDONE
 X16:
  xor es:[edi],ax
  add edi,esi
  test edx,edx
  js Y16
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz X16
  jmp LDONE
 Y16:
  add edx,[ln_ilt]
  dec ecx
  jnz X16
  jmp LDONE
 X32:
  xor es:[edi],eax
  add edi,esi
  test edx,edx
  js Y32
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz X32
  jmp LDONE
 Y32:
  add edx,[ln_ilt]
  dec ecx
  jnz X32
 LDONE:
  pop es
  pop edi
  pop esi
  pop edx
  pop ecx
  pop ebx
  pop eax
 }
}

/* A polyline whose points all lie inside the clip rectangle, segment after segment in one call: each segment's set-up in 32-bit
 * registers and its first pixel where the last one ended (after n major and m minor steps the address is the next point's). A
 * horizontal pen-copy segment is one string store (the same pixels the loop writes, the address left where the loop leaves it; board,
 * VXHLINE: up to 1.92x, 0 pixels differ). Stops at the last point, or before a pen-copy segment long enough for the engine (pl_i is
 * then that segment). */
static WORD pl_pseg, pl_poff, pl_i, pl_last, pl_dyp; static DWORD pl_off, pl_pitch, pl_bpb, pl_lmx, pl_lmy, pl_px, pl_segs;
static void vx_poly_run(void)
{
 _asm {
  .386
  push eax
  push ebx
  push ecx
  push edx
  push esi
  push edi
  push es
  push gs
  mov ax,[ln_sel]
  mov es,ax
  mov ax,[pl_pseg]
  mov gs,ax
  mov edi,[pl_off]
 PSEG:
  mov ax,[pl_i]
  cmp ax,[pl_last]
  jae PEND
  movzx esi,ax
  shl esi,2
  movzx eax,word ptr [pl_poff]
  add esi,eax
  movsx eax,word ptr gs:[esi]
  movsx ecx,word ptr gs:[esi+4]
  sub ecx,eax
  movsx eax,word ptr gs:[esi+2]
  movsx edx,word ptr gs:[esi+6]
  sub edx,eax
  mov esi,[pl_bpb]
  test ecx,ecx
  jns PXP
  neg ecx
  neg esi
 PXP:
  mov ebx,[pl_pitch]
  mov word ptr [pl_dyp],0
  test edx,edx
  jz PYZ
  jns PYP
  neg edx
  neg ebx
  jmp PYZ
 PYP:
  mov word ptr [pl_dyp],1
 PYZ:
  cmp edx,ecx
  jbe PSHAL
  xchg ecx,edx
  xchg esi,ebx
  mov eax,[pl_lmy]
  jmp PLIM
 PSHAL:
  mov eax,[pl_lmx]
 PLIM:
  cmp word ptr [ln_kind],3
  jae PNOLIM
  cmp ecx,eax
  jae PEND
 PNOLIM:
  add edx,edx
  mov [ln_ilt],edx
  mov eax,edx
  sub eax,ecx
  sub eax,ecx
  mov [ln_ige],eax
  sub edx,ecx
  movzx eax,word ptr [pl_dyp]
  sub edx,eax
  add [pl_px],ecx
  inc dword ptr [pl_segs]
  inc word ptr [pl_i]
  cmp dword ptr [ln_ilt],0
  jne PGEN
  cmp word ptr [ln_kind],3
  jae PGEN
  mov eax,[pl_bpb]
  mov word ptr [pl_dyp],0
  cmp esi,eax
  je PHFILL
  neg eax
  cmp esi,eax
  jne PGEN
  mov eax,ecx
  imul eax,[pl_bpb]
  sub edi,eax
  mov edx,edi
  mov word ptr [pl_dyp],1
  add edi,[pl_bpb]
 PHFILL:
  cld
  mov eax,[ln_col]
  cmp word ptr [ln_kind],1
  je PH16
  ja PH32
  ; .900H (CRITIQUE_R18A S225); .900L hard-coded (T900J: the pictures the same as DIBENG on four boards): 8 or more bytes: the byte made a
  ; dword, the head to a 4-byte boundary, REP STOSD, a 0-3 byte tail
  cmp ecx,8
  jb PH8B
  movzx eax,al
  mov ah,al
  mov ebx,eax
  shl ebx,16
  or eax,ebx
 PH8A:
  test edi,3
  jz PH8C
  mov es:[edi],al
  inc edi
  dec ecx
  jmp PH8A
 PH8C:
  mov ebx,ecx
  shr ecx,2
  db 0F3h,067h,066h,0ABh
  mov ecx,ebx
  and ecx,3
 PH8B:
  db 0F3h,067h,0AAh
  jmp PHEND
 PH32:
  db 0F3h,067h,066h,0ABh
  jmp PHEND
 PH16:
  movzx eax,ax /* .888 (CRITIQUE_R15A_887 R10-283f): ln_col's upper half dropped before the pair is built */
  mov ebx,eax
  shl ebx,16
  or eax,ebx
  test edi,2
  jz PH16A
  mov es:[edi],ax
  add edi,2
  dec ecx
 PH16A:
  mov ebx,ecx
  shr ecx,1
  db 0F3h,067h,066h,0ABh
  test bl,1
  jz PHEND
  mov es:[edi],ax
  add edi,2
 PHEND:
  cmp word ptr [pl_dyp],0
  je PSEG
  mov edi,edx
  jmp PSEG
 PGEN:
  mov eax,[ln_col]
  cmp word ptr [ln_kind],2
  je P32
  cmp word ptr [ln_kind],1
  je P16
  cmp word ptr [ln_kind],5
  je Q32
  cmp word ptr [ln_kind],4
  je Q16
  cmp word ptr [ln_kind],3
  je Q8
 P8:
  mov es:[edi],al
  add edi,esi
  test edx,edx
  js P8N
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz P8
  jmp PSEG
 P8N:
  add edx,[ln_ilt]
  dec ecx
  jnz P8
  jmp PSEG
 P16:
  mov es:[edi],ax
  add edi,esi
  test edx,edx
  js P16N
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz P16
  jmp PSEG
 P16N:
  add edx,[ln_ilt]
  dec ecx
  jnz P16
  jmp PSEG
 P32:
  mov es:[edi],eax
  add edi,esi
  test edx,edx
  js P32N
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz P32
  jmp PSEG
 P32N:
  add edx,[ln_ilt]
  dec ecx
  jnz P32
  jmp PSEG
 Q8:
  xor es:[edi],al
  add edi,esi
  test edx,edx
  js Q8N
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz Q8
  jmp PSEG
 Q8N:
  add edx,[ln_ilt]
  dec ecx
  jnz Q8
  jmp PSEG
 Q16:
  xor es:[edi],ax
  add edi,esi
  test edx,edx
  js Q16N
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz Q16
  jmp PSEG
 Q16N:
  add edx,[ln_ilt]
  dec ecx
  jnz Q16
  jmp PSEG
 Q32:
  xor es:[edi],eax
  add edi,esi
  test edx,edx
  js Q32N
  add edi,ebx
  add edx,[ln_ige]
  dec ecx
  jnz Q32
  jmp PSEG
 Q32N:
  add edx,[ln_ilt]
  dec ecx
  jnz Q32
  jmp PSEG
 PEND:
  pop gs
  pop es
  pop edi
  pop esi
  pop edx
  pop ecx
  pop ebx
  pop eax
 }
}

/* a long pen-copy segment on the engine (from ACCEL_CPULINE_MAX pixels shallow, ACCEL_CPULINE_MAXY steep: VXGTUNE v1.1, the engine
 * about 11-16 us a line, the CPU 4.4 us + 25 ns a pixel shallow, 70 ns steep); the VxD clips it. SKIP: the CPU draws it. */
static WORD vx_line_engine(int x0, int y0, int x1, int y1, int n, DWORD c, LPRECT clip)
{
	vq_init(VX2D_LINE, 0xF0);
	vq.fg = vq.bg = c;
	vq.dx = x0; vq.dy = y0; vq.sx = x1; vq.sy = y1; vq.width = n; vq.height = 1;
	if(clip) {vq.flags |= VX2D_CLIP; vq.left = vc_l; vq.top = vc_t; vq.right = vc_r; vq.bottom = vc_b;}
	return VX_accel_submit(&vq);
}

/* 1 = drawn (all of it), 0 = nothing drawn: DIBENG takes the call */
static int vx_cpu_lines(WORD wCount, PTTYPE __far *pt, LPPPEN lpPPen, LPDRAWMODE dm, LPRECT clip)
{
	DIB_Pen __far *pen = (DIB_Pen __far *)lpPPen;
	DWORD mask = (wBpp == 8) ? 0xFFUL : (wBpp == 16) ? 0xFFFFUL : 0xFFFFFFFFUL, col, base;
	long pitch, bpb = wBpp >> 3, lmx, lmy, cl, ct, cr, cb;
	int i, l, t, r, b, kind = (wBpp == 8) ? 0 : (wBpp == 16) ? 1 : 2, inside; /* .888 (R10-277): lost gone (a lost engine ends the call) */
	WORD feat, fx_, fy_;
	if(!(vx_dib_mask & VXL_LINES)) return 0;
	feat = VX_GDI_FEAT();
	if((feat & 0x8001U) != 0x8001U || pen->dpPenStyle != 0) return 0;
	fx_ = (WORD)((feat >> 2) & 63U); fy_ = (WORD)((feat >> 8) & 63U);
	lmx = fx_ == 63 ? 0x7FFFFFFFL : (long)fx_ * 16L; lmy = fy_ == 63 ? 0x7FFFFFFFL : (long)fy_ * 16L; /* 63 = no limit */
	switch(dm->Rop2)
	{
		case 13: col = pen->dpPenColor & mask; break;        /* R2_COPYPEN */
		case 4:  col = (~pen->dpPenColor) & mask; break;     /* R2_NOTCOPYPEN */
		case 1:  col = 0; break;                            /* R2_BLACK */
		case 7:  col = pen->dpPenColor & mask; kind += 3; break; /* R2_XORPEN */
		case 6:  col = mask; kind += 3; break;              /* R2_NOT (.804): XOR with every bit set */
		default: return 0;
	}
	pitch = (long)lpDriverPDevice->deDeltaScan;
	if(pitch <= 0 || !lpDriverPDevice->deBitsSelector) return 0;
	if(!vx_visible(0, 0, wScreenX, wScreenY, clip)) return 0;
	cl = vc_l; ct = vc_t; cr = vc_r; cb = vc_b;
	l = r = pt[0].xcoord; t = b = pt[0].ycoord;
	for(i = 0; i < (int)wCount; i++)
	{
		int x = pt[i].xcoord, y = pt[i].ycoord;
		if(x < 0 || y < 0 || x >= (int)wScreenX || y >= (int)wScreenY) return 0;
		if(i && x == pt[i-1].xcoord && y == pt[i-1].ycoord) return 0; /* a zero-length segment: DIBENG's rule for it was not measured */
		if(x < l) l = x;
		if(x > r) r = x;
		if(y < t) t = y;
		if(y > b) b = y;
	}
	inside = l >= cl && t >= ct && r < cr && b < cb;
	if(l < cl) l = (int)cl;
	if(t < ct) t = (int)ct;
	if(r >= cr) r = (int)cr - 1;
	if(b >= cb) b = (int)cb - 1;
	if(l > r || t > b) {vxgt_cnt[0]++; return 1;} /* every point valid, the whole polyline outside the clip: nothing to draw */
	if(!vx_access_begin(l, t, (long)r + 1, (long)b + 1)) vxgt_cnt[4]++;
	base = lpDriverPDevice->deBitsOffset; ln_sel = lpDriverPDevice->deBitsSelector; ln_col = col; ln_kind = (WORD)kind;
	pl_pseg = (WORD)(((DWORD)(void __far *)pt) >> 16); pl_poff = (WORD)(DWORD)(void __far *)pt; pl_last = (WORD)(wCount - 1);
	pl_pitch = (DWORD)pitch; pl_bpb = (DWORD)bpb; pl_lmx = (DWORD)lmx; pl_lmy = (DWORD)lmy;
	for(i = 0; i + 1 < (int)wCount; i++)
	{
		int x0, y0, x1, y1, ddx, ddy, adx, ady, ym, fx, fy;
		long n, m, e, ilt, ige, xs, ys, cnt;
		if(inside)
		{
			pl_i = (WORD)i; pl_off = base + (DWORD)pt[i].ycoord * (DWORD)pitch + (DWORD)pt[i].xcoord * (DWORD)bpb; pl_segs = 0; pl_px = 0;
			vx_poly_run();
			vxgt_cnt[1] += pl_segs; vxgt_cnt[2] += pl_px; i = (int)pl_i;
			if(i + 1 >= (int)wCount) break;
		}
		x0 = pt[i].xcoord; y0 = pt[i].ycoord; x1 = pt[i+1].xcoord; y1 = pt[i+1].ycoord;
		ddx = x1 - x0; ddy = y1 - y0; adx = ddx < 0 ? -ddx : ddx; ady = ddy < 0 ? -ddy : ddy; ym = ady > adx;
		n = ym ? ady : adx; m = ym ? adx : ady; e = 2*m - n - (ddy > 0 ? 1 : 0); ilt = 2*m; ige = 2*(m - n);
		xs = ddx < 0 ? -bpb : bpb; ys = ddy < 0 ? -pitch : pitch;
		fx = x0; fy = y0; cnt = n;
		if(kind < 3 && n >= (ym ? lmy : lmx))
		{
			WORD rr = vx_line_engine(x0, y0, x1, y1, (int)n, col, clip);
			if(rr == VX2D_DONE) {vxgt_cnt[12]++; continue;}
			/* .888 (CRITIQUE_R15A_887 R10-277): the engine lost mid-polyline: no CPU write into video memory while it may still run (the
			 * VX2D_LOST contract): the bracket ended and the call answered done, so neither the CPU here nor DIBENG draws the rest (GDI is
			 * fenced by vx_lost). SKIP or FAILED: the CPU draws it (a pen copy drawn twice is the same). */
			if(rr == VX2D_LOST) {vx_lost(); vx_access_end(); vxgt_cnt[0]++; return 1;}
		}
		if(x0 < cl || x0 >= cr || x1 < cl || x1 >= cr || y0 < ct || y0 >= cb || y1 < ct || y1 >= cb)
		{
			/* the segment leaves the clip rectangle: its visible pixels are one run, worked out rather than walked. Pixel k (0..n-1)
			 * is k major steps from (x0,y0) and j(k) minor ones; with A = e0 - 2m + 2n (0 <= A < 2n), j(k) = floor((A + 2mk) / 2n)
			 * and the error there is e0 + 2mk - 2n j(k). The clip's major range gives k in [k0, k1], its minor range j in [j0, j1];
			 * j never falls, so k >= ceil((2n j0 - A) / 2m) and k <= floor((2n (j1+1) - A - 1) / 2m). */
			long A = e - ilt + 2*n, M0 = ym ? y0 : x0, m0 = ym ? x0 : y0, Mlo = ym ? ct : cl, Mhi = ym ? cb : cr, mlo = ym ? cl : ct, mhi = ym ? cr : cb, k0, k1, j0, j1, q, jf;
			int sM = ym ? (ddy < 0 ? -1 : 1) : (ddx < 0 ? -1 : 1), sm = ym ? (ddx < 0 ? -1 : 1) : (ddy < 0 ? -1 : 1);
			vxgt_cnt[3]++;
			if(sM > 0) {k0 = Mlo - M0; k1 = Mhi - 1 - M0;} else {k0 = M0 - (Mhi - 1); k1 = M0 - Mlo;}
			if(k0 < 0) k0 = 0;
			if(k1 > n - 1) k1 = n - 1;
			if(sm > 0) {j0 = mlo - m0; j1 = mhi - 1 - m0;} else {j0 = m0 - (mhi - 1); j1 = m0 - mlo;}
			if(j0 < 0) j0 = 0;
			if(k0 > k1 || j1 < j0) continue;
			if(m > 0)
			{
				q = 2*n*j0 - A;
				if(q > 0) {q = (q + ilt - 1) / ilt; if(q > k0) k0 = q;}
				q = (2*n*(j1 + 1) - A - 1) / ilt;
				if(q < k1) k1 = q;
			}
			else if(j0 > 0) continue;
			if(k0 > k1) continue;
			jf = (A + ilt*k0) / (2*n);
			if(ym) {fy = (int)(y0 + sM*k0); fx = (int)(x0 + sm*jf);} else {fx = (int)(x0 + sM*k0); fy = (int)(y0 + sm*jf);}
			e = e + ilt*k0 - 2*n*jf; cnt = k1 - k0 + 1;
		}
		ln_off = base + (DWORD)fy * (DWORD)pitch + (DWORD)fx * (DWORD)bpb; ln_n = (DWORD)cnt; ln_e = (DWORD)e; ln_ilt = (DWORD)ilt; ln_ige = (DWORD)ige;
		ln_maj = (DWORD)(ym ? ys : xs); ln_min = (DWORD)(ym ? xs : ys);
		vx_line_run();
		vxgt_cnt[1]++; vxgt_cnt[2] += (DWORD)cnt;
	}
	vx_access_end();
	vxgt_cnt[0]++;
	return 1;
}

/* ------------------------------------------------------------------------------------------------------------------------------
 * CPU DIBs (.804): StretchDIBits (1:1 or a whole-number enlargement, SRCCOPY) and SetDIBitsToDevice converted straight into the 16 and
 * 32 bpp screen. The colour rules are the ones measured against DIBENG (VX2SDIB, VX2DTD, VX2STRX, VX2STR2; the VxD's stretch used
 * them too):
 *   32 bpp screen   24-bit: the three bytes, top byte 0. 16-bit 5-5-5 and 5-6-5: each 5-bit value v becomes (v<<3) | (7 when odd),
 *                   a 6-bit one (v<<2) | (3 when odd). 1, 4 and 8-bit: the colour table entry, top byte 0. RLE8 and RLE4 too.
 *                   32-bit sources stay with DIBENG (as fast: VXGTUNE, 256x256 0.64 ms).
 *   16 bpp screen   24 and 32-bit: truncated to 5-6-5. 5-5-5: red and green up one bit; green's new low bit is 0 at 1:1 and a copy of
 *   (5-6-5)         the old low bit when enlarged. 5-6-5 sources (the screen's format) and 1, 4, 8-bit and RLE sources stay with
 *                   DIBENG (its palette path rounds the colours its own way, VX2STRX v2.2).
 * Geometry (VX2SDI2, VX2DTD): the source rectangle's y of a StretchDIBits counts from the bottom of the picture for both row orders;
 * every source pixel becomes kx x ky screen pixels (floor mapping); a top-down bitmap only whole (a SetDIBitsToDevice of a top-down
 * bitmap with StartScan/cLines reaches the driver as a StretchDIBits naming rows the buffer does not hold); SetDIBitsToDevice comes
 * for bottom-up bitmaps with the whole bitmap (iScan 0, cScans = height) at the picture's origin, the clip doing the cropping.
 * The source is read through its own selector when its limit covers the rows (LSL), else through one scratch selector set over the
 * rows' linear range (DPMI 0007h/0008h; the bitmap is one linear block, as the VxD read it). RLE streams (one segment, every pixel
 * exactly once: no delta, every row complete, an end-of-bitmap) are checked whole before anything is drawn, then decoded a row at a
 * time.
 * ------------------------------------------------------------------------------------------------------------------------------ */

/* row kernel arguments (statics, read by the assembly) */
static WORD vk_kind, vk_ssel, vk_dsel;
static DWORD vk_n, vk_rows, vk_soff, vk_sstep, vk_doff, vk_dstep, vk_phase, vk_keep, vk_x1, vk_wc; /* .900H (S230): vk_wc the 565 kernels' count */
static DWORD vk_pal[256];            /* 1, 4, 8-bit and RLE sources: the colour table as 32 bpp pixels */
static DWORD vk_tl[256], vk_th[256];  /* 16-bit sources onto 32 bpp: pixel = vk_tl[low byte] | vk_th[high byte] */
static WORD vk_tab_fmt;              /* what vk_tl / vk_th hold: 0 nothing yet, 1 5-5-5, 2 5-6-5 */
#define VK_LINE 2048                 /* the widest visible run of an enlargement (the screen is at most 1920 wide) */
static DWORD vk_bufA[VK_LINE/2+4];   /* an enlargement: the converted source pixels of one row */
static DWORD vk_bufB[VK_LINE];       /* an enlargement: one screen row */
static BYTE vk_rle_row[4096];        /* an RLE row decoded to index bytes */
static WORD vk_scratch;              /* the scratch selector: 0 not allocated yet, 0xFFFF the allocation failed */

#define VK_24_32  1
#define VK_T16_32 2
#define VK_8_32   3
#define VK_4_32   4
#define VK_1_32   5
#define VK_24_16  6
#define VK_32_16  7
#define VK_555_16 8

/* vk_rows rows of vk_n pixels: source vk_ssel:vk_soff (row to row vk_sstep), destination vk_dsel:vk_doff (vk_dstep). The source is
 * read exactly: no byte outside the pixels named. 16 bpp destinations: two pixels a store from a 4-byte boundary. */
static void vk_run_w(void)
{
 _asm {
  .386
  push eax
  push ebx
  push ecx
  push edx
  push esi
  push edi
  push ebp
  push es
  push gs
  mov ax,[vk_dsel]
  mov es,ax
  mov ax,[vk_ssel]
  mov gs,ax
  cmp dword ptr [vk_rows],0
  je WEND
  mov ax,[vk_kind]
 ; .900H (CRITIQUE_R18A S230, live A/B): kinds 12-17 (vk_run picks them by the switch): each runs all its rows itself (the kind looked
 ; at once a bitmap, not once a row); 24, 16 and 8 -> 32 two pixels a step (the 24-bit loads as K1N's: a dword masked, the row's last
 ; pixel exact); 24 and 32 -> 16 with the two pixels' 5-6-5 packs interleaved (the count in vk_wc: every register is in use); the 1-bit
 ; kernel's colour difference (vk_x1) in ECX. The same pixels; no byte outside the row read.
 WDISP:
  cmp ax,12
  je W1R
  cmp ax,13
  je W2R
  cmp ax,14
  je W3R
  cmp ax,15
  je W5R
  cmp ax,16
  je W6R
  cmp ax,17
  je W7R
  jmp WEND
 W1R:
  mov esi,[vk_soff]
  mov edi,[vk_doff]
  mov ecx,[vk_n]
 W1L:
  cmp ecx,3
  jb W1T
  mov eax,gs:[esi]
  mov edx,gs:[esi+3]
  and eax,0FFFFFFh
  and edx,0FFFFFFh
  mov es:[edi],eax
  mov es:[edi+4],edx
  add esi,6
  add edi,8
  sub ecx,2
  jmp W1L
 W1T:
  cmp ecx,2
  jb W1Z
  mov eax,gs:[esi]
  and eax,0FFFFFFh
  mov es:[edi],eax
  add esi,3
  add edi,4
  dec ecx
 W1Z:
  test ecx,ecx
  jz W1N
  movzx eax,byte ptr gs:[esi+2]
  shl eax,16
  mov ax,word ptr gs:[esi]
  mov es:[edi],eax
 W1N:
  mov eax,[vk_sstep]
  add [vk_soff],eax
  mov eax,[vk_dstep]
  add [vk_doff],eax
  dec dword ptr [vk_rows]
  jnz W1R
  jmp WEND
 W2R:
  mov esi,[vk_soff]
  mov edi,[vk_doff]
  mov ecx,[vk_n]
 W2L:
  cmp ecx,2
  jb W2T
  mov edx,gs:[esi]
  movzx ebx,dl
  movzx eax,dh
  mov eax,dword ptr vk_th[eax*4]
  or eax,dword ptr vk_tl[ebx*4]
  shr edx,16
  movzx ebx,dl
  shr edx,8
  mov ebx,dword ptr vk_tl[ebx*4]
  or ebx,dword ptr vk_th[edx*4]
  mov es:[edi],eax
  mov es:[edi+4],ebx
  add esi,4
  add edi,8
  sub ecx,2
  jmp W2L
 W2T:
  test ecx,ecx
  jz W2N
  movzx edx,word ptr gs:[esi]
  movzx ebx,dl
  shr edx,8
  mov eax,dword ptr vk_tl[ebx*4]
  or eax,dword ptr vk_th[edx*4]
  mov es:[edi],eax
 W2N:
  mov eax,[vk_sstep]
  add [vk_soff],eax
  mov eax,[vk_dstep]
  add [vk_doff],eax
  dec dword ptr [vk_rows]
  jnz W2R
  jmp WEND
 W3R:
  mov esi,[vk_soff]
  mov edi,[vk_doff]
  mov ecx,[vk_n]
 W3L:
  cmp ecx,2
  jb W3T
  movzx ebx,byte ptr gs:[esi]
  movzx edx,byte ptr gs:[esi+1]
  mov eax,dword ptr vk_pal[ebx*4]
  mov ebx,dword ptr vk_pal[edx*4]
  mov es:[edi],eax
  mov es:[edi+4],ebx
  add esi,2
  add edi,8
  sub ecx,2
  jmp W3L
 W3T:
  test ecx,ecx
  jz W3N
  movzx ebx,byte ptr gs:[esi]
  mov eax,dword ptr vk_pal[ebx*4]
  mov es:[edi],eax
 W3N:
  mov eax,[vk_sstep]
  add [vk_soff],eax
  mov eax,[vk_dstep]
  add [vk_doff],eax
  dec dword ptr [vk_rows]
  jnz W3R
  jmp WEND
 W5R:
  mov esi,[vk_soff]
  mov edi,[vk_doff]
  mov ebp,[vk_n]
  mov cl,byte ptr [vk_phase]
  movzx ebx,byte ptr gs:[esi]
  inc esi
  shl bl,cl
  mov bh,8
  sub bh,cl
  mov edx,dword ptr [vk_pal]
  mov ecx,dword ptr [vk_x1]
 W5L:
  add bl,bl
  sbb eax,eax
  and eax,ecx
  xor eax,edx
  mov es:[edi],eax
  add edi,4
  dec ebp
  jz W5N
  dec bh
  jnz W5L
  movzx ebx,byte ptr gs:[esi]
  inc esi
  mov bh,8
  jmp W5L
 W5N:
  mov eax,[vk_sstep]
  add [vk_soff],eax
  mov eax,[vk_dstep]
  add [vk_doff],eax
  dec dword ptr [vk_rows]
  jnz W5R
  jmp WEND
 W6R:
  mov esi,[vk_soff]
  mov edi,[vk_doff]
  mov eax,[vk_n]
  mov [vk_wc],eax
  test di,2
  jz W6L
  movzx eax,byte ptr gs:[esi+2]
  shl eax,16
  mov ax,word ptr gs:[esi]
  mov edx,eax
  shr edx,8
  and edx,0F800h
  mov ebx,eax
  shr ebx,5
  and ebx,07E0h
  shr eax,3
  and eax,1Fh
  or eax,edx
  or eax,ebx
  mov es:[edi],ax
  add esi,3
  add edi,2
  dec dword ptr [vk_wc]
  jz W6N
 W6L:
  cmp dword ptr [vk_wc],2
  jb W6T
  mov eax,gs:[esi]
  mov ecx,gs:[esi+2]
  shr ecx,8
  mov ebx,eax
  mov edx,ecx
  shr ebx,8
  shr edx,8
  and ebx,0F800h
  and edx,0F800h
  mov ebp,eax
  shr ebp,5
  and ebp,07E0h
  or ebx,ebp
  mov ebp,ecx
  shr ebp,5
  and ebp,07E0h
  or edx,ebp
  shr eax,3
  shr ecx,3
  and eax,1Fh
  and ecx,1Fh
  or eax,ebx
  or ecx,edx
  shl ecx,16
  or eax,ecx
  mov es:[edi],eax
  add esi,6
  add edi,4
  sub dword ptr [vk_wc],2
  jmp W6L
 W6T:
  cmp dword ptr [vk_wc],0
  je W6N
  movzx eax,byte ptr gs:[esi+2]
  shl eax,16
  mov ax,word ptr gs:[esi]
  mov edx,eax
  shr edx,8
  and edx,0F800h
  mov ebx,eax
  shr ebx,5
  and ebx,07E0h
  shr eax,3
  and eax,1Fh
  or eax,edx
  or eax,ebx
  mov es:[edi],ax
 W6N:
  mov eax,[vk_sstep]
  add [vk_soff],eax
  mov eax,[vk_dstep]
  add [vk_doff],eax
  dec dword ptr [vk_rows]
  jnz W6R
  jmp WEND
 W7R:
  mov esi,[vk_soff]
  mov edi,[vk_doff]
  mov eax,[vk_n]
  mov [vk_wc],eax
  test di,2
  jz W7L
  mov eax,gs:[esi]
  mov edx,eax
  shr edx,8
  and edx,0F800h
  mov ebx,eax
  shr ebx,5
  and ebx,07E0h
  shr eax,3
  and eax,1Fh
  or eax,edx
  or eax,ebx
  mov es:[edi],ax
  add esi,4
  add edi,2
  dec dword ptr [vk_wc]
  jz W7N
 W7L:
  cmp dword ptr [vk_wc],2
  jb W7T
  mov eax,gs:[esi]
  mov ecx,gs:[esi+4]

  mov ebx,eax
  mov edx,ecx
  shr ebx,8
  shr edx,8
  and ebx,0F800h
  and edx,0F800h
  mov ebp,eax
  shr ebp,5
  and ebp,07E0h
  or ebx,ebp
  mov ebp,ecx
  shr ebp,5
  and ebp,07E0h
  or edx,ebp
  shr eax,3
  shr ecx,3
  and eax,1Fh
  and ecx,1Fh
  or eax,ebx
  or ecx,edx
  shl ecx,16
  or eax,ecx
  mov es:[edi],eax
  add esi,8
  add edi,4
  sub dword ptr [vk_wc],2
  jmp W7L
 W7T:
  cmp dword ptr [vk_wc],0
  je W7N
  mov eax,gs:[esi]
  mov edx,eax
  shr edx,8
  and edx,0F800h
  mov ebx,eax
  shr ebx,5
  and ebx,07E0h
  shr eax,3
  and eax,1Fh
  or eax,edx
  or eax,ebx
  mov es:[edi],ax
 W7N:
  mov eax,[vk_sstep]
  add [vk_soff],eax
  mov eax,[vk_dstep]
  add [vk_doff],eax
  dec dword ptr [vk_rows]
  jnz W7R
  jmp WEND
 WEND:
  pop gs
  pop es
  pop ebp
  pop edi
  pop esi
  pop edx
  pop ecx
  pop ebx
  pop eax
 }
}
static void vk_run(void)
{
 const WORD k0 = vk_kind; /* .900H (S230); .900I hard-coded (T900H: the pictures the same, +1.4% at 32 bits): kinds 1, 2, 3, 5, 6 and 7 run
                           * by vk_run_w (as 12-17: an assembly block of their own, a block holds 4 KB at most); 4 and 8 below; put back after.
                           * (.900's S161 kernels K1N, K2N, K6N and the first K3, K5, K7: gone with it) */
 vk_kind = k0 == VK_24_32 ? 12 : k0 == VK_T16_32 ? 13 : k0 == VK_8_32 ? 14 : k0 == VK_1_32 ? 15 : k0 == VK_24_16 ? 16 : k0 == VK_32_16 ? 17 : k0;
 if(vk_kind >= 12) {vk_run_w(); vk_kind = k0; return;}
 _asm {
  .386
  push eax
  push ebx
  push ecx
  push edx
  push esi
  push edi
  push ebp
  push es
  push gs
  mov ax,[vk_dsel]
  mov es,ax
  mov ax,[vk_ssel]
  mov gs,ax
 VROW:
  cmp dword ptr [vk_rows],0
  je VEND
  mov esi,[vk_soff]
  mov edi,[vk_doff]
  mov ecx,[vk_n]
  mov ax,[vk_kind]
  cmp ax,4
  je K4
  cmp ax,8
  je K8
  jmp VEND
 VNEXT:
  mov eax,[vk_sstep]
  add [vk_soff],eax
  mov eax,[vk_dstep]
  add [vk_doff],eax
  dec dword ptr [vk_rows]
  jmp VROW


 K4:
  test byte ptr [vk_phase],1
  jz K4P
  movzx ebx,byte ptr gs:[esi]
  and ebx,15
  mov eax,dword ptr vk_pal[ebx*4]
  mov es:[edi],eax
  inc esi
  add edi,4
  dec ecx
  jz VNEXT
 K4P:
  cmp ecx,2
  jb K4T
  movzx ebx,byte ptr gs:[esi]
  mov edx,ebx
  shr ebx,4
  and edx,15
  mov eax,dword ptr vk_pal[ebx*4]
  mov es:[edi],eax
  mov eax,dword ptr vk_pal[edx*4]
  mov es:[edi+4],eax
  inc esi
  add edi,8
  sub ecx,2
  jmp K4P
 K4T:
  test ecx,ecx
  jz VNEXT
  movzx ebx,byte ptr gs:[esi]
  shr ebx,4
  mov eax,dword ptr vk_pal[ebx*4]
  mov es:[edi],eax
  jmp VNEXT

 K8:
  mov ebp,ecx
  mov edx,[vk_keep]
  test di,2
  jz K8P
  movzx eax,word ptr gs:[esi]
  mov ebx,eax
  and ebx,7FE07FE0h
  shl ebx,1
  mov ecx,eax
  and ecx,edx
  and eax,001F001Fh
  or eax,ebx
  or eax,ecx
  mov es:[edi],ax
  add esi,2
  add edi,2
  dec ebp
  jz VNEXT
 K8P:
  cmp ebp,2
  jb K8T
  mov eax,gs:[esi]
  mov ebx,eax
  and ebx,7FE07FE0h
  shl ebx,1
  mov ecx,eax
  and ecx,edx
  and eax,001F001Fh
  or eax,ebx
  or eax,ecx
  mov es:[edi],eax
  add esi,4
  add edi,4
  sub ebp,2
  jmp K8P
 K8T:
  test ebp,ebp
  jz VNEXT
  movzx eax,word ptr gs:[esi]
  mov ebx,eax
  and ebx,7FE07FE0h
  shl ebx,1
  mov ecx,eax
  and ecx,edx
  and eax,001F001Fh
  or eax,ebx
  or eax,ecx
  mov es:[edi],ax
  jmp VNEXT


 ; (.900I: K3, K5, K6T, K1N, K2N, K6N and K7 gone: S230's vk_run_w runs those kinds)
 VEND:
  pop gs
  pop es
  pop ebp
  pop edi
  pop esi
  pop edx
  pop ecx
  pop ebx
  pop eax
 }
 vk_kind = k0;
}

/* an enlargement's row: the converted source pixels in vk_bufA (4 or 2 bytes each) to ve_total screen pixels in vk_bufB, the first
 * source pixel ve_first times, every other ve_kx times (the last cut at the total) */
static DWORD ve_src, ve_dst, ve_total, ve_first, ve_kx; static WORD ve_bpb;
static void vk_expand(void)
{
 _asm {
  .386
  push eax
  push ebx
  push ecx
  push edx
  push esi
  push edi
  push es
  mov ax,ds
  mov es,ax
  mov esi,[ve_src]
  mov edi,[ve_dst]
  mov ecx,[ve_total]
  mov ebx,[ve_first]
  mov edx,[ve_kx]
  ; .900H (CRITIQUE_R18A S226, live A/B): a 2x enlargement by its own loops: the first source pixel ve_first times as before, then each
  ; pixel two stores at 32 bits or one dword at 16, the last cut at the total. .900L hard-coded (T900J: +5.7 to +10.9% at 32 bits, +1.8 to
  ; +6.0% at 16, the pictures the same as DIBENG)
  cmp edx,2
  jne EGEN
  cmp word ptr [ve_bpb],4
  jne X16
  mov eax,[esi]
  add esi,4
  cmp ebx,ecx
  jbe X32A
  mov ebx,ecx
 X32A:
  sub ecx,ebx
 X32S:
  mov es:[edi],eax
  add edi,4
  dec ebx
  jnz X32S
 X32L:
  cmp ecx,2
  jb X32T
  mov eax,[esi]
  add esi,4
  mov es:[edi],eax
  mov es:[edi+4],eax
  add edi,8
  sub ecx,2
  jmp X32L
 X32T:
  test ecx,ecx
  jz EEND
  mov eax,[esi]
  mov es:[edi],eax
  jmp EEND
 X16:
  mov ax,[esi]
  add esi,2
  cmp ebx,ecx
  jbe X16A
  mov ebx,ecx
 X16A:
  sub ecx,ebx
 X16S:
  mov es:[edi],ax
  add edi,2
  dec ebx
  jnz X16S
 X16L:
  cmp ecx,2
  jb X16T
  movzx eax,word ptr [esi]
  add esi,2
  mov ebx,eax
  shl ebx,16
  or eax,ebx
  mov es:[edi],eax
  add edi,4
  sub ecx,2
  jmp X16L
 X16T:
  test ecx,ecx
  jz EEND
  mov ax,[esi]
  mov es:[edi],ax
  jmp EEND
 EGEN:
  cmp word ptr [ve_bpb],4
  jne E16
 E32:
  mov eax,[esi]
  add esi,4
  cmp ebx,ecx
  jbe E32A
  mov ebx,ecx
 E32A:
  sub ecx,ebx
 E32S:
  mov es:[edi],eax
  add edi,4
  dec ebx
  jnz E32S
  mov ebx,edx
  test ecx,ecx
  jnz E32
  jmp EEND
 E16:
  mov ax,[esi]
  add esi,2
  cmp ebx,ecx
  jbe E16A
  mov ebx,ecx
 E16A:
  sub ecx,ebx
 E16S:
  mov es:[edi],ax
  add edi,2
  dec ebx
  jnz E16S
  mov ebx,edx
  test ecx,ecx
  jnz E16
 EEND:
  pop es
  pop edi
  pop esi
  pop edx
  pop ecx
  pop ebx
  pop eax
 }
}

/* vc_rows copies of vk_bufB's first vc_bytes bytes onto the screen (vk_dsel:vc_doff, row to row vc_dstep): 32-bit string moves from a
 * 4-byte boundary of the screen */
static DWORD vc_bytes, vc_doff, vc_dstep, vc_rows, vc_src;
static void vk_copyrows(void)
{
 _asm {
  .386
  push eax
  push ecx
  push edx
  push esi
  push edi
  push es
  mov ax,[vk_dsel]
  mov es,ax
  cld
 CROW:
  cmp dword ptr [vc_rows],0
  je CEND
  mov esi,[vc_src]
  mov edi,[vc_doff]
  mov ecx,[vc_bytes]
  test di,2
  jz CALN
  db 067h,0A5h
  sub ecx,2
 CALN:
  mov edx,ecx
  shr ecx,2
  db 0F3h,067h,066h,0A5h
  test dl,2
  jz CNXT
  db 067h,0A5h
 CNXT:
  mov eax,[vc_dstep]
  add [vc_doff],eax
  dec dword ptr [vc_rows]
  jmp CROW
 CEND:
  pop es
  pop edi
  pop esi
  pop edx
  pop ecx
  pop eax
 }
}

/* the limit of a selector (LSL), 0 when it cannot be read: lsl_ok tells */
static WORD lsl_sel, lsl_ok; static DWORD lsl_lim;
static void vx_lsl(void)
{
 _asm {
  .386
  push eax
  push ebx
  mov word ptr [lsl_ok],0
  mov dword ptr [lsl_lim],0
  mov bx,[lsl_sel]
  lsl eax,bx
  jnz LSLX
  mov [lsl_lim],eax
  mov word ptr [lsl_ok],1
 LSLX:
  pop ebx
  pop eax
 }
}

/* .806 (the main line's review of the hand-off), .806B: the source is read before the screen is taken (below): its first byte, a byte
 * every 4 KB after it (so every page the rows lie in) and its last byte. A bitmap whose header claims more than the program owns then
 * faults here, with nothing held: inside the bracket the fault would end the program with the driver's busy count raised
 * (VX_fast_begin) and the cursor excluded for good. (.806 read the first and the last byte only: a hole between them still faulted
 * inside the bracket.) The bytes between two rows' pixels belong to the same rows of the bitmap, so reading them is safe. */
static WORD pr_sel; static DWORD pr_a, pr_b;
static void vx_probe(void)
{
 _asm {
  .386
  push eax
  push ebx
  push ecx
  push es
  mov es,[pr_sel]
  mov ebx,[pr_a]
  mov ecx,[pr_b]
 PRL:
  mov al,es:[ebx]
  add ebx,1000h
  jc PRE
  cmp ebx,ecx
  jb PRL
 PRE:
  mov al,es:[ecx]
  pop es
  pop ecx
  pop ebx
  pop eax
 }
}

/* DPMI 0007h / 0008h with the carry flag's answer (1 done) */
static WORD vx_dpmi_base(WORD sel, DWORD base);
#pragma aux vx_dpmi_base = "mov ax,7" "int 31h" "sbb ax,ax" "inc ax" parm [bx] [cx dx] value [ax];
static WORD vx_dpmi_limit(WORD sel, DWORD lim);
#pragma aux vx_dpmi_limit = "mov ax,8" "int 31h" "sbb ax,ax" "inc ax" parm [bx] [cx dx] value [ax];

/* the three BITFIELDS masks of a 16 or 32-bit DIB: at offset 40 for every header form (after a 40-byte BITMAPINFOHEADER, inside a
 * V2..V5 header of 52 or more bytes); 1 when they are r, g, b. The header (and the masks) must lie inside the segment. */
static WORD vx_dib_masks(LPBITMAPINFOHEADER h, DWORD r, DWORD g, DWORD b)
{
	DWORD __far *m;
	if(h->biCompression != 3 || (h->biSize != 40 && h->biSize < 52)) return 0;
	if(((DWORD)h & 0xFFFFUL) + 52UL > 65536UL) return 0;
	m = (DWORD __far *)((BYTE __far *)h + 40);
	return m[0] == r && m[1] == g && m[2] == b;
}

/* vk_tl / vk_th for a 16-bit source onto 32 bpp (fmt 1 5-5-5, 2 5-6-5): red is all in the high byte, blue all in the low byte, and
 * green's bits split, its odd bit (the one that decides the low bits it gets) in the low byte, so each expanded channel is the OR of
 * one part from each byte */
static void vx_tables16(WORD fmt)
{
	WORD i; DWORD v, r, g, gb, b;
	if(vk_tab_fmt == fmt) return;
	for(i = 0; i < 256; i++)
	{
		/* low byte: blue (bits 0-4) and green bits 5-7 (its lowest three, the odd bit among them) */
		v = i; b = v & 31; gb = (v >> 5) & 7;
		b = (b << 3) | ((b & 1) ? 7 : 0);
		if(fmt == 1) g = (gb << 3) | ((gb & 1) ? 7 : 0); else g = (gb << 2) | ((gb & 1) ? 3 : 0);
		vk_tl[i] = (g << 8) | b;
		/* high byte: the rest of green (5-5-5: bits 8-9, its top two; 5-6-5: bits 8-10, its top three) and red */
		v = (DWORD)i << 8;
		if(fmt == 1) {g = ((v >> 5) & 0x18) << 3; r = (v >> 10) & 31;}
		else {g = ((v >> 5) & 0x38) << 2; r = (v >> 11) & 31;}
		r = (r << 3) | ((r & 1) ? 7 : 0);
		vk_th[i] = (r << 16) | (g << 8);
	}
	vk_tab_fmt = fmt;
}

/* RLE: the stream must cover every pixel exactly once (no delta, every row complete when its end-of-line comes, an end-of-bitmap after
 * the last row). Pass 0 checks it, pass 1 decodes it into vk_rle_row a row at a time and hands each finished row (counted from the
 * bottom) to vx_rle_row_done. */
static void vx_rle_row_done(WORD mrow);
static int vx_rle_walk(BYTE __far *s, DWORD n, WORD W, WORD H, WORD bits, int draw)
{
	DWORD i = 0; WORD x = 0, y = 0, k, b0, b1, nb, pad;
	while(i + 2 <= n)
	{
		b0 = s[(WORD)i]; b1 = s[(WORD)i + 1]; i += 2;
		if(b0)
		{
			if(y >= H || x + b0 > W) return 0;
			if(draw)
			{
				{ /* .900H (CRITIQUE_R18A S231; .900I hard-coded, T900H): a run by a string fill (8 bits) or two pixels a store (4 bits) */
					if(bits == 8) _fmemset(vk_rle_row + x, (BYTE)b1, b0);
					else {const WORD pr = (WORD)((b1 >> 4) | ((b1 & 15) << 8)); WORD __far *d = (WORD __far *)(vk_rle_row + x); for(k = 0; k + 1 < b0; k += 2) *d++ = pr; if(k < b0) vk_rle_row[x+k] = (BYTE)(b1 >> 4);}
				}
			}
			x += b0;
		}
		else if(b1 == 0)
		{
			if(x != W || y >= H) return 0;
			if(draw) vx_rle_row_done(y);
			y++; x = 0;
		}
		else if(b1 == 1)
		{
			if(y == H - 1 && x == W) {if(draw) vx_rle_row_done(y); return 1;}
			return y == H && x == 0;
		}
		else if(b1 == 2) return 0;
		else
		{
			nb = bits == 8 ? b1 : (b1 + 1) >> 1; pad = (nb + 1) & ~1U;
			if(i + pad > n || y >= H || x + b1 > W) return 0;
			if(draw)
			{
				{ /* .900H (S231; .900I hard-coded, T900H): an absolute run by a string move (8 bits) or a source byte's two pixels a step (4 bits) */
					if(bits == 8) _fmemcpy(vk_rle_row + x, s + (WORD)i, b1);
					else {const BYTE __far *q = s + (WORD)i; for(k = 0; k + 1 < b1; k += 2) {const BYTE v = *q++; vk_rle_row[x+k] = (BYTE)(v >> 4); vk_rle_row[x+k+1] = (BYTE)(v & 15);} if(k < b1) vk_rle_row[x+k] = (BYTE)(*q >> 4);}
				}
			}
			i += pad; x += b1;
		}
	}
	return 0;
}

/* the plan of the DIB being drawn (vx_cpu_dib); the row helpers below read it */
static long cd_dx, cd_dy;                 /* where the picture's top left corner lands */
static WORD cd_kx, cd_ky, cd_sx, cd_sy0, cd_H, cd_bt, cd_kind, cd_bpb, cd_topdown, cd_one;
static DWORD cd_stride, cd_sbase, cd_c0, cd_pitch, cd_doff0;
static long cd_tlo, cd_thi;               /* the picture rows (from the top) that show */
static DWORD cd_nsrc, cd_vefirst; /* .894 (S146; .899 fixed on): zoom_row's two loop-invariant values, once a DIB */

/* one picture row t (counted from the top) whose source pixels start at ssel:soff (phase = the pixel inside the first byte):
 * converted into vk_bufA (an enlargement) or straight into vk_bufB (kx 1), expanded, and copied to the screen rows it covers */
static void vx_dib_zoom_row(long t, WORD ssel, DWORD soff, DWORD phase)
{
	long y0 = cd_dy + (t - (long)cd_sy0) * cd_ky, y1 = y0 + cd_ky;
	const DWORD nsrc = cd_nsrc; /* .894 (S146; .899 fixed on): worked out once in vx_cpu_dib (an enlargement's: kx 1 does not read it) */
	if(y0 < vc_t) y0 = vc_t;
	if(y1 > vc_b) y1 = vc_b;
	if(y0 >= y1) return;
	vk_kind = cd_kind; vk_ssel = ssel; vk_soff = soff; vk_phase = phase; vk_rows = 1; vk_sstep = 0; vk_dstep = 0;
	vk_dsel = vx_ds();
	if(cd_kx == 1) {vk_n = (DWORD)(vc_r - vc_l); vk_doff = (DWORD)(WORD)(void __near *)vk_bufB; vk_run();}
	else
	{
		vk_n = nsrc; vk_doff = (DWORD)(WORD)(void __near *)vk_bufA; vk_run();
		ve_src = (DWORD)(WORD)(void __near *)vk_bufA; ve_dst = (DWORD)(WORD)(void __near *)vk_bufB; ve_total = (DWORD)(vc_r - vc_l);
		ve_kx = cd_kx; ve_first = cd_vefirst; ve_bpb = cd_bpb;
		vk_expand();
	}
	vk_dsel = lpDriverPDevice->deBitsSelector;
	vc_src = (DWORD)(WORD)(void __near *)vk_bufB; vc_bytes = (DWORD)(vc_r - vc_l) * cd_bpb;
	vc_doff = cd_doff0 + (DWORD)y0 * cd_pitch + (DWORD)vc_l * cd_bpb; vc_dstep = cd_pitch; vc_rows = (DWORD)(y1 - y0);
	vk_copyrows();
}

static void vx_rle_row_done(WORD mrow)
{
	long t = (long)cd_H - 1 - mrow;
	if(t < cd_tlo || t > cd_thi) return;
	if(cd_one)
	{
		long y = cd_dy + (t - (long)cd_sy0);
		vk_kind = VK_8_32; vk_ssel = vx_ds(); vk_soff = (DWORD)(WORD)(void __near *)vk_rle_row + cd_sx + cd_c0; vk_phase = 0;
		vk_n = (DWORD)(vc_r - vc_l); vk_rows = 1; vk_sstep = 0; vk_dstep = 0;
		vk_dsel = lpDriverPDevice->deBitsSelector; vk_doff = cd_doff0 + (DWORD)y * cd_pitch + (DWORD)vc_l * 4;
		vk_run();
	}
	else vx_dib_zoom_row(t, vx_ds(), (DWORD)(WORD)(void __near *)vk_rle_row + cd_sx + cd_c0, 0);
}

/* mode 0, StretchDIBits: sx, sy (from the bottom), sw, sh the source rectangle, kx, ky the enlargement. Mode 1, SetDIBitsToDevice:
 * the whole bitmap (sw, sh ignored), bottom-up only, cScans = its height. DONE drawn, SKIP not touched (DIBENG draws it). */
static WORD vx_cpu_dib(long dx, long dy, WORD kx, WORD ky, WORD sx, WORD sy, WORD sw, WORD sh, LPVOID bits, LPBITMAPINFO info, LPINT trans, LPRECT clip, int mode, WORD cScans)
{
	LPBITMAPINFOHEADER h = (LPBITMAPINFOHEADER)info;
	WORD bt, kind = 0, fmt16 = 0, rle = 0, H, sel, n, k;
	long W, Hh, mlo, mhi;
	DWORD stride, lo, hi, off, lin, lim, comp, rlebytes = 0;
	if(!(vx_dib_mask & VXL_CPUDIB) || !bits || !info) return VX2D_SKIP;
	if(wBpp != 16 && wBpp != 32) return VX2D_SKIP;
	if(wBpp == 16 && !(lpDriverPDevice->deFlags & FIVE6FIVE)) return VX2D_SKIP;
	if((long)lpDriverPDevice->deDeltaScan <= 0 || !lpDriverPDevice->deBitsSelector) return VX2D_SKIP; /* as the CPU lines: a top-down screen through a selector */
	if(((DWORD)info & 0xFFFFUL) + 40UL > 65536UL) return VX2D_SKIP;
	if(h->biSize < 40 || h->biSize > 256 || h->biPlanes != 1) return VX2D_SKIP;
	bt = h->biBitCount; comp = h->biCompression; W = h->biWidth; Hh = h->biHeight;
	if(W <= 0 || W > 4096L || Hh == 0 || Hh > 4096L || Hh < -4096L) return VX2D_SKIP;
	H = (WORD)(Hh < 0 ? -Hh : Hh);
	/* the class */
	if(bt == 32)
	{
		if(comp != 0 && !vx_dib_masks(h, 0xFF0000UL, 0xFF00UL, 0xFFUL)) return VX2D_SKIP;
		if(wBpp == 32) {vxgt_cnt[13]++; return VX2D_SKIP;}
		kind = VK_32_16;
	}
	else if(bt == 24)
	{
		if(comp != 0) return VX2D_SKIP;
		kind = wBpp == 32 ? VK_24_32 : VK_24_16;
	}
	else if(bt == 16)
	{
		if(comp == 0 || vx_dib_masks(h, 0x7C00UL, 0x03E0UL, 0x001FUL)) fmt16 = 1;
		else if(vx_dib_masks(h, 0xF800UL, 0x07E0UL, 0x001FUL)) fmt16 = 2;
		else return VX2D_SKIP;
		if(wBpp == 16) {if(fmt16 != 1) return VX2D_SKIP; kind = VK_555_16;}
		else kind = VK_T16_32;
	}
	else if(bt == 8 || bt == 4 || bt == 1)
	{
		if(wBpp != 32 || trans || h->biClrUsed > (1UL << bt)) return VX2D_SKIP;
		if(comp == 0) kind = bt == 8 ? VK_8_32 : bt == 4 ? VK_4_32 : VK_1_32;
		else if((comp == 1 && bt == 8) || (comp == 2 && bt == 4))
		{
			if(Hh < 0 || !h->biSizeImage || h->biSizeImage > 0xFFFFUL) return VX2D_SKIP;
			rle = 1; rlebytes = h->biSizeImage; kind = VK_8_32;
		}
		else return VX2D_SKIP;
		n = h->biClrUsed ? (WORD)h->biClrUsed : (WORD)(1U << bt);
		if(((DWORD)info & 0xFFFFUL) + h->biSize + (DWORD)n * 4UL > 65536UL) return VX2D_SKIP;
	}
	else return VX2D_SKIP;
	/* the source rectangle */
	if(mode == 1)
	{
		if(Hh < 0 || cScans != H) return VX2D_SKIP;
		sx = 0; sw = (WORD)W; sh = H; sy = 0;
	}
	if(!sw || !sh || sx > (WORD)W || sw > (WORD)W - sx || sy > H || sh > H - sy) return VX2D_SKIP;
	cd_sy0 = (WORD)(H - sy - sh); /* the first source row counted from the top */
	if(Hh < 0 && (cd_sy0 != 0 || sh != H)) return VX2D_SKIP;
	cd_one = kx == 1 && ky == 1;
	if(!vx_visible(dx, dy, dx + (long)sw * kx, dy + (long)sh * ky, clip)) {vxgt_cnt[15]++; return VX2D_SKIP;}
	if(!cd_one && vc_r - vc_l > VK_LINE) {vxgt_cnt[15]++; return VX2D_SKIP;}
	stride = (((DWORD)W * bt + 31UL) / 32UL) * 4UL;
	cd_dx = dx; cd_dy = dy; cd_kx = kx; cd_ky = ky; cd_sx = sx; cd_H = H; cd_bt = bt; cd_kind = kind; cd_bpb = wBpp >> 3;
	cd_topdown = Hh < 0; cd_stride = stride; cd_pitch = (DWORD)lpDriverPDevice->deDeltaScan; cd_doff0 = lpDriverPDevice->deBitsOffset;
	if(cd_one) {cd_c0 = (DWORD)(vc_l - dx); cd_tlo = (long)cd_sy0 + (vc_t - dy); cd_thi = (long)cd_sy0 + (vc_b - 1 - dy);} /* .894 (S146; .899 fixed on): no divide by 1 */
	else
	{
	cd_c0 = (DWORD)((vc_l - dx) / kx);
	cd_tlo = (long)cd_sy0 + (vc_t - dy) / ky; cd_thi = (long)cd_sy0 + (vc_b - 1 - dy) / ky;
	}
	if(!cd_one) {cd_nsrc = (DWORD)(((vc_r - 1 - dx) / kx) - (long)cd_c0 + 1); cd_vefirst = (DWORD)(kx - ((vc_l - dx) - (long)cd_c0 * kx));} /* .894 (S146): vx_dib_zoom_row's, once */
	/* the bytes of the source that are read */
	if(rle) {lo = 0; hi = rlebytes;}
	else
	{
		DWORD c1 = cd_one ? (DWORD)(vc_r - 1 - dx) : (DWORD)((vc_r - 1 - dx) / kx); /* .894 (S146; .899 fixed on) */
		mlo = cd_topdown ? cd_tlo : (long)H - 1 - cd_thi; mhi = cd_topdown ? cd_thi : (long)H - 1 - cd_tlo;
		lo = (DWORD)mlo * stride + (((DWORD)(sx + cd_c0)) * bt) / 8UL;
		hi = (DWORD)mhi * stride + ((((DWORD)(sx + c1) + 1UL) * bt) + 7UL) / 8UL;
	}
	sel = (WORD)(((DWORD)bits) >> 16); off = ((DWORD)bits) & 0xFFFFUL;
	lsl_sel = sel; vx_lsl();
	if(lsl_ok && lsl_lim >= off + hi - 1UL) {vk_ssel = sel; cd_sbase = off;}
	else if(rle) {vxgt_cnt[15]++; return VX2D_SKIP;}
	else
	{
		lin = DPMI_GetSegBase(sel);
		if(!lin || lin == 0xFFFFFFFFUL) {vxgt_cnt[15]++; return VX2D_SKIP;}
		if(!vk_scratch) {vk_scratch = DPMI_AllocLDTDesc(1); if(!vk_scratch) vk_scratch = 0xFFFF;}
		if(vk_scratch == 0xFFFF) {vxgt_cnt[15]++; return VX2D_SKIP;}
		lim = hi - lo - 1UL;
		if(lim > 0xFFFFFUL) lim |= 0xFFFUL;
		if(!vx_dpmi_base(vk_scratch, lin + off + lo) || !vx_dpmi_limit(vk_scratch, lim)) {vxgt_cnt[15]++; return VX2D_SKIP;}
		vk_ssel = vk_scratch; cd_sbase = 0UL - lo; /* offsets below are counted from the bitmap's first byte */
		vxgt_cnt[11]++;
	}
	if(rle && (off + rlebytes > 65536UL || !vx_rle_walk((BYTE __far *)bits, rlebytes, (WORD)W, H, bt, 0))) {vxgt_cnt[15]++; return VX2D_SKIP;}
	/* the colour tables */
	if(bt <= 8)
	{
		DWORD __far *ct = (DWORD __far *)((BYTE __far *)info + h->biSize);
		n = h->biClrUsed ? (WORD)h->biClrUsed : (WORD)(1U << bt);
		for(k = 0; k < n; k++) vk_pal[k] = ct[k] & 0x00FFFFFFUL;
		{const WORD lim = (WORD)(1U << bt); for(; k < lim; k++) vk_pal[k] = 0;} /* .900H: S162 hard-coded (T900G) */ /* .900 (CRITIQUE_R17A_897 S162, live A/B): a 1- or 4-bit
		 * source's kernels read entries 0-1 or 0-15 only: no 240 - 254 stores a blit */
		vk_x1 = vk_pal[0] ^ vk_pal[1];
	}
	if(kind == VK_T16_32) vx_tables16(fmt16);
	vk_keep = (kind == VK_555_16 && !cd_one) ? 0x00200020UL : 0UL;
	if(!rle) {pr_sel = vk_ssel; pr_a = cd_sbase + lo; pr_b = cd_sbase + hi - 1UL; vx_probe();} /* .806 (an RLE stream was read whole by its first pass) */
	/* draw */
	vx_access_begin(vc_l, vc_t, vc_r, vc_b);
	if(rle)
	{
		vx_rle_walk((BYTE __far *)bits, rlebytes, (WORD)W, H, bt, 1);
		vxgt_cnt[14]++;
	}
	else if(cd_one)
	{
		long t0 = cd_tlo, mem0 = cd_topdown ? t0 : (long)H - 1 - t0; DWORD col = sx + cd_c0;
		vk_kind = kind; vk_n = (DWORD)(vc_r - vc_l); vk_rows = (DWORD)(vc_b - vc_t);
		vk_soff = cd_sbase + (DWORD)mem0 * stride + (col * bt) / 8UL; vk_phase = bt == 4 ? (col & 1UL) : bt == 1 ? (col & 7UL) : 0UL;
		vk_sstep = cd_topdown ? stride : 0UL - stride;
		vk_dsel = lpDriverPDevice->deBitsSelector; vk_doff = cd_doff0 + (DWORD)vc_t * cd_pitch + (DWORD)vc_l * cd_bpb; vk_dstep = cd_pitch;
		vk_run();
	}
	else
	{
		long t; DWORD col = sx + cd_c0;
		for(t = cd_tlo; t <= cd_thi; t++)
		{
			long mem = cd_topdown ? t : (long)H - 1 - t;
			vx_dib_zoom_row(t, vk_ssel, cd_sbase + (DWORD)mem * stride + (col * bt) / 8UL, bt == 4 ? (col & 1UL) : bt == 1 ? (col & 7UL) : 0UL);
		}
	}
	vx_access_end();
	vxgt_cnt[9]++; vxgt_cnt[10] += (DWORD)(vc_r - vc_l) * (DWORD)(vc_b - vc_t);
	return VX2D_DONE;
}

/* ------------------------------------------------------------------------------------------------------------------------------
 * The DDI hooks
 * ------------------------------------------------------------------------------------------------------------------------------ */

/* SaveScreenBitmap (USER saves the screen under a menu or another CS_SAVEBITS window): 0 SSB_SAVE, 1 SSB_RESTORE, 2 SSB_DISCARD. The
 * VxD copies the rectangle into its save block in video memory with the engine and back. 0 = not done: USER saves the bits itself or
 * redraws. */
WORD WINAPI __loadds SaveScreenBitmap(LPRECT lpRect, WORD wCommand)
{
	WORD rr;
	if(wCommand > 2 || !vx_screen((LPPDEVICE)lpDriverPDevice)) return 0;
	vx_xq_init(VX2D_XF_SAVE);
	if(wCommand == 2)
	{
		vx_xq.flags = 4;
		rr = vx_xq_run();
		if(rr == VX2D_LOST) vx_lost();
		return rr == VX2D_DONE ? 1 : 0;
	}
	if(!(vx_dib_mask & VXL_SAVE) || !lpRect || !(vx_host_mask & 8)) return 0;
	if(!vx_visible(lpRect->left, lpRect->top, lpRect->right, lpRect->bottom, NULL)) return 0;
	vx_xq.flags = wCommand == 0 ? 1 : 2; vx_xq.dx = (DWORD)vc_l; vx_xq.dy = (DWORD)vc_t; vx_xq.w = (DWORD)(vc_r - vc_l); vx_xq.h = (DWORD)(vc_b - vc_t);
	rr = vx_xq_run();
	if(rr == VX2D_LOST) vx_lost();
	return rr == VX2D_DONE ? 1 : 0;
}

BOOL WINAPI __loadds BitBlt(LPDIBENGINE dst, WORD dx, WORD dy, LPPDEVICE src, WORD sx, WORD sy, WORD w, WORD h, DWORD rop, LPBRUSH brush, LPDRAWMODE dm)
{
	WORD r, tried = 0xFFFF; BOOL ok;
	if(vx_screen((LPPDEVICE)dst))
	{
		if(src && (LPVOID)src != (LPVOID)dst)
		{
			r = vx_memblit(dx, dy, src, sx, sy, w, h, rop, brush, dm, NULL); tried = r;
			if(r != VX2D_SKIP) {vxb_mem(VXH_TAG_BBLT, (LPPDEVICE)dst, (short)dx, (short)dy, w, h, src, sx, sy, rop, NULL, 0, r, 0xFFFFFFFFUL); return vx_answer(r);}
		}
		r = vx_blit_engine(dx, dy, src, sx, sy, w, h, rop, brush, dm, NULL);
		if(r != VX2D_SKIP) return vx_answer(r);
	}
	VX_SETTLE();
	ok = DIB_BitBlt(dst, dx, dy, src, sx, sy, w, h, rop, brush, dm);
	vxb_mem(VXH_TAG_BBLT, (LPPDEVICE)dst, (short)dx, (short)dy, w, h, src, sx, sy, rop, NULL, 0, tried, (DWORD)ok);
	return ok;
}

BOOL WINAPI __loadds StretchBlt(LPPDEVICE dst, WORD dx, WORD dy, WORD dw, WORD dh, LPPDEVICE src, WORD sx, WORD sy, WORD sw, WORD sh, DWORD rop, LPBRUSH brush, LPDRAWMODE dm, LPRECT clip)
{
	WORD r, tried = 0xFFFF; BOOL ok;
	if(dw == sw && dh == sh && (short)dw > 0 && (short)dh > 0 && vx_screen(dst))
	{
		if(src && (LPVOID)src != (LPVOID)dst)
		{
			r = vx_memblit(dx, dy, src, sx, sy, dw, dh, rop, brush, dm, clip); tried = r;
			if(r != VX2D_SKIP) {vxb_mem(VXH_TAG_SBLT, dst, (short)dx, (short)dy, dw, dh, src, sx, sy, rop, clip, (DWORD)sw | ((DWORD)sh << 16), r, 0xFFFFFFFFUL); return vx_answer(r);}
		}
		r = vx_blit_engine(dx, dy, src, sx, sy, dw, dh, rop, brush, dm, clip);
		if(r != VX2D_SKIP) return vx_answer(r);
	}
	VX_SETTLE();
	ok = DIB_StretchBlt(dst, dx, dy, dw, dh, src, sx, sy, sw, sh, rop, brush, dm, clip);
	vxb_mem(VXH_TAG_SBLT, dst, (short)dx, (short)dy, dw, dh, src, sx, sy, rop, clip, (DWORD)sw | ((DWORD)sh << 16), tried, (DWORD)ok);
	return ok;
}

/* StretchDIBits: SRCCOPY 1:1 and whole-number enlargements by the CPU; 1:1 with a ROP that reads the screen through the staging block;
 * the rest DIBENG. A FAILED staged blit (the engine timed out and was reset) is not drawn again; a LOST one fences the screen. */
int WINAPI __loadds StretchDIBits(LPPDEVICE dst, WORD fGet, WORD dx, WORD dy, WORD dw, WORD dh, WORD sx, WORD sy, WORD sw, WORD sh,
 LPVOID bits, LPBITMAPINFO info, LPINT trans, DWORD rop, LPBRUSH brush, LPDRAWMODE dm, LPRECT clip)
{
	WORD r, tried = 0xFFFF; int n;
	if(!fGet && info && (short)dw > 0 && (short)dh > 0 && (short)sw > 0 && (short)sh > 0 && vx_screen(dst))
	{
		if(rop == VX_ROP_SRCCOPY)
		{
			WORD kx = 0, ky = 0;
			if(dw == sw && dh == sh) {kx = 1; ky = 1;} /* .894 (CRITIQUE_R16A_890 S146; .899 fixed on): 1:1 without two remainders and two quotients (16-bit DIVs) */
			else if(!(dw % sw) && !(dh % sh)) {kx = dw / sw; ky = dh / sh;}
			if(kx)
			{
				r = vx_cpu_dib((short)dx, (short)dy, kx, ky, sx, sy, sw, sh, bits, info, trans, clip, 0, 0); tried = r;
				if(r == VX2D_DONE)
				{
					vxb_dib(VXH_TAG_XDIB, dst, (short)dx, (short)dy, dw, dh, sx, sy, rop, clip, bits, info, (DWORD)sw | ((DWORD)sh << 16), (DWORD)dw | ((DWORD)dh << 16), r, 0xFFFFFFFFUL);
					return (int)sh;
				}
			}
		}
		else if(dw == sw && dh == sh)
		{
			r = vx_dib_rop((short)dx, (short)dy, dw, dh, sx, sy, bits, info, trans, rop, brush, clip); tried = r;
			if(r != VX2D_SKIP)
			{
				vxb_dib(VXH_TAG_XDIB, dst, (short)dx, (short)dy, dw, dh, sx, sy, rop, clip, bits, info, (DWORD)sw | ((DWORD)sh << 16), (DWORD)dw | ((DWORD)dh << 16), r, 0xFFFFFFFFUL);
				return r == VX2D_DONE ? (int)sh : 0;
			}
		}
	}
	VX_SETTLE();
	n = StretchDIBits_fwd(dst, fGet, dx, dy, dw, dh, sx, sy, sw, sh, bits, info, trans, rop, brush, dm, clip);
	if(!fGet) vxb_dib(VXH_TAG_XDIB, dst, (short)dx, (short)dy, dw, dh, sx, sy, rop, clip, bits, info, (DWORD)sw | ((DWORD)sh << 16), (DWORD)dw | ((DWORD)dh << 16), tried, (DWORD)(long)n);
	return n;
}

/* SetDIBitsToDevice: the whole bottom-up bitmap by the CPU, the rest DIBENG */
WORD WINAPI __loadds DibToDevice(LPPDEVICE dst, WORD x, WORD y, WORD iScan, WORD cScans, LPRECT clip, LPDRAWMODE dm, LPVOID bits, LPBITMAPINFO info, LPINT trans)
{
	WORD r, tried = 0xFFFF, n;
	if(!iScan && cScans && info && vx_screen(dst))
	{
		r = vx_cpu_dib((short)x, (short)y, 1, 1, 0, 0, 0, 0, bits, info, trans, clip, 1, cScans); tried = r;
		if(r == VX2D_DONE)
		{
			vxb_dib(VXH_TAG_XDTD, dst, (short)x, (short)y, 0, cScans, 0, 0, VX_ROP_SRCCOPY, clip, bits, info, (DWORD)iScan | ((DWORD)cScans << 16), 0, r, 0xFFFFFFFFUL);
			return cScans;
		}
	}
	VX_SETTLE();
	n = DibToDevice_fwd(dst, x, y, iScan, cScans, clip, dm, bits, info, trans);
	vxb_dib(VXH_TAG_XDTD, dst, (short)x, (short)y, 0, cScans, 0, 0, VX_ROP_SRCCOPY, clip, bits, info, (DWORD)iScan | ((DWORD)cScans << 16), 0, tried, (DWORD)n);
	return n;
}

/* ExtTextOut: the opaque rectangle (ETO_OPAQUE: filled with the draw mode's background colour before the text) is a plain fill on the
 * engine when it is large enough; DIBENG then draws the text by the same routine as with its own opaque rectangle (the options stay as
 * GDI sent them: clearing the flag changed the glyph pixels, VX2AUTO v2.1), given an empty rectangle. GDI hands ETO_OPAQUE calls over
 * with option bit 0x100 as well as 0x0002 (VX2AUTO v2.0): either counts. A negative count is an extent query; zero may still fill. */
DWORD WINAPI __loadds ExtTextOut(LPDIBENGINE lpDestDev, WORD wDestXOrg, WORD wDestYOrg, LPRECT lpClipRect, LPSTR lpString, int wCount, LPFONTINFO lpFontInfo,
 LPDRAWMODE lpDrawMode, LPTEXTXFORM lpTextXForm, LPSHORT lpCharWidths, LPRECT lpOpaqueRect, WORD wOptions)
{
	WORD tcond = 0, trr = 0xFFFF; LPRECT topaque = lpOpaqueRect; int ours = vx_screen((LPPDEVICE)lpDestDev);
	if(wOptions & 0x102) tcond |= 1;
	if(lpOpaqueRect) tcond |= 2;
	if(lpDrawMode) tcond |= 4;
	if(wEnabled) tcond |= 8;
	if(lpDestDev == lpDriverPDevice) tcond |= 16;
	if(lpDestDev && lpDestDev == lpDriverPDevice && (lpDestDev->deFlags & VRAM)) tcond |= 32; /* the device checked before it is read */
	if(lpDestDev && lpDestDev == lpDriverPDevice && !(lpDestDev->deFlags & BUSY)) tcond |= 64;
	if(wBpp == 8 || wBpp == 16 || wBpp == 32) tcond |= 128;
	if(ours && (vx_dib_mask & VXL_TEXT) && wCount >= 0 && (wOptions & 0x102) && lpOpaqueRect && lpDrawMode &&
	   vx_visible(lpOpaqueRect->left, lpOpaqueRect->top, lpOpaqueRect->right, lpOpaqueRect->bottom, lpClipRect))
	{
		tcond |= 256;
		vq_init(VX2D_FILL, 0xF0);
		vq.dx = vc_l; vq.dy = vc_t; vq.width = vc_r - vc_l; vq.height = vc_b - vc_t;
		vq.fg = vq.bg = lpDrawMode->bkColor & (wBpp == 16 ? 0xFFFFUL : wBpp == 8 ? 0xFFUL : 0xFFFFFFFFUL);
		trr = vq_send();
		/* LOST: nothing more is drawn; FAILED (reset, idle again): DIBENG fills the rectangle again with the glyphs (a solid fill drawn
		 * twice is the same) */
		if(trr == VX2D_LOST) {vx_lost(); vxh_text(tcond, wOptions, trr, topaque, lpClipRect, lpDrawMode); return 0;}
		if(trr == VX2D_DONE) lpOpaqueRect = (LPRECT)&vx_empty_rect;
	}
	vxh_text(tcond, wOptions, trr, topaque, lpClipRect, lpDrawMode);
	VX_SETTLE();
	return DIB_ExtTextOut(lpDestDev, wDestXOrg, wDestYOrg, lpClipRect, lpString, wCount, lpFontInfo, lpDrawMode, lpTextXForm, lpCharWidths, lpOpaqueRect, wOptions);
}

/* Output: polylines with a solid one-pixel pen by the CPU (long pen-copy segments on the engine), span lists and polygon bands with ROPs
 * that read the screen on the engine, the rest DIBENG. */
WORD WINAPI __loadds Output(LPDIBENGINE lpDestDev, WORD wStyle, WORD wCount, LPPOINT lpPoints, LPPPEN lpPPen, LPPBRUSH lpPBrush, LPDRAWMODE lpDrawMode, LPRECT lpClipRect)
{
	if(vx_screen((LPPDEVICE)lpDestDev))
	{
		if(wStyle == OS_POLYLINE)
		{
			/* the points inside their segment from where they start; a segment holds at most 16384 */
			if(wCount >= 2 && wCount <= 16384 && lpPoints && lpPPen && lpDrawMode && (((DWORD)lpPoints & 0xFFFFUL) + (DWORD)wCount * 4UL) <= 65536UL &&
			   vx_cpu_lines(wCount, (PTTYPE __far *)lpPoints, lpPPen, lpDrawMode, lpClipRect)) return 1;
			vxgt_cnt[8]++;
		}
		else if(wStyle == OS_POLYSCANLINE)
		{
			int k = vx_polyscan(wCount, lpPoints, lpPBrush, lpDrawMode, lpClipRect);
			if(k == 1) return 1;
			if(k == 2) return 0;
		}
		else if(wStyle == OS_SCANLINES)
		{
			int k = vx_spans(wCount, lpPoints, lpPBrush, lpDrawMode, lpClipRect);
			if(k == 1) return 1;
			if(k == 2) return 0;
		}
	}
	VX_SETTLE();
	return DIB_Output(lpDestDev, wStyle, wCount, lpPoints, lpPPen, lpPBrush, lpDrawMode, lpClipRect);
}

BOOL WINAPI __loadds DDIGammaRamp(LPDIBENGINE lpDev, BOOL fGetSet, LPARAM lpGammaRamp)
{
	(void)lpDev;
	if(!lpGammaRamp) return FALSE;
	if(wBpp <= 8 || !(wEnabled & 0x7FFF)) return FALSE; /* .900H (CRITIQUE_R18A R10-442): no gamma at 8 bits (the VxD records the ramp and nothing shows
	                                                    * it) or while switched away; the GDI caps leave C1_GAMMA_RAMP out at 8 bits */
	if(fGetSet) return FBHDA_gamma_set((VOID FBPTR)lpGammaRamp, sizeof(WORD)*256*3);
	return FBHDA_gamma_get((VOID FBPTR)lpGammaRamp, sizeof(WORD)*256*3);
}
