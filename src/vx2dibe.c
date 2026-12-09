/* VX2DIBE v1.2 (.804; v1.2 .807): the driver's GDI layer (dibcall.c) against Microsoft's DIB engine, in one session, on the board.
 *
 * Every path of the GDI layer can be switched off live (escape 0x8F72, command VXH_DIBCTL; .804 or later). For each case this tool
 * draws the same thing twice over the same background, once with every path on (A, the driver as it ships) and once with all of
 * them off (B, every call drawn by DIBENG), reads the test area back each time (a BitBlt into a DIB section: DIBENG's own copy) and
 * compares the two pixel for pixel. Backgrounds are drawn with the paths off, so both runs start from the same pixels.
 *   DIB      SetDIBitsToDevice and StretchDIBits (1:1, 2x, 3x, 2x1, source rectangles, top-down, clipped, partly outside) from 1, 4, 8-bit,
 *            RLE8, RLE4, 5-5-5, 5-5-5 BITFIELDS, 5-6-5 BITFIELDS, 24-bit, 32-bit and 32-bit BITFIELDS sources; StretchDIBits with
 *            ROPs that read the screen; a DIB section blitted onto the screen.
 *   FILL     PatBlt with solid, hatched (6 styles, opaque and transparent), mono pattern and colour pattern brushes, 11 ROPs, small
 *            and large, brush origins.
 *   COPY     screen to screen BitBlt in every overlap direction with 8 ROPs (some with a brush).
 *   MEM      BitBlt from a 1-bit bitmap, a compatible bitmap and a DIB section of the screen's format, 7 ROPs.
 *   LINE     polylines (short, long, steep, shallow) with R2_COPYPEN, R2_NOTCOPYPEN, R2_BLACK, R2_XORPEN, R2_NOT, R2_MERGEPEN, clipped
 *            by a rectangle and by a region of two rectangles; a dashed pen.
 *   SHAPE    Ellipse, Polygon, RoundRect, Rectangle with R2_XORPEN, R2_NOT, R2_COPYPEN: 0-11 as v1.1 (a solid brush, the Rectangle a
 *            hatch in a random background mode); v1.2 (.807) 12-59 every shape with a hatch OPAQUE and TRANSPARENT and a 1-bit bitmap
 *            brush OPAQUE and TRANSPARENT (Output's filled shapes honour the background mode, PatBlt does not).
 *   TEXT     ExtTextOut opaque (clipped and not), transparent, opaque background mode.
 *   SAVE     a CS_SAVEBITS window shown and hidden over the area (SaveScreenBitmap): the area must come back exactly (A only).
 * Then the timings: each timed case is drawn A and B in turns, three rounds, the best of each kept; "x" = DIBENG's time / ours.
 * The desktop is switched to 8, 16 and 32 bits per pixel at its current resolution (each the board offers) and put back.
 * A difference in the unused top byte of a 32 bpp pixel alone is logged as a note, not a failure (it is not part of the picture).
 * Unattended: run it, read VX2DIBE.TXT (VX2DIBE.RES says RUNNING until it ends, then PASS or FAIL). Esc stops. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <io.h>
#include "vx_hatch_diag.h"

#define AX0 24
#define AY0 24
#define AW 320
#define AH 200
static DWORD mask_all = 0xFFUL; /* .894: every path the driver knows (its reply's all: 0xFF; .894 - .898 0x1FF with S146's bit 0x100), so the runs end with all on */
#define MASK_ALL mask_all

static FILE *lf; static int aborted; static HWND hw; static HDC sdc, mdc; static HBITMAP rbm, rbm_old; static BYTE *rbits; static int rbpp, rpitch;
static BYTE *bufA, *bufB; static DWORD seedv; static int npass, nfail, nskip, nknown, ntop, depth_fail; static const char *known_note;
static long cur_dib = -1; /* what dibi / dibbits hold: a timing case's number, -1 anything else */
static BITMAPINFO *pal8; /* 8 bpp: the system palette as a colour table */

static void logline(const char *fmt, ...)
{
	va_list a;
	if(!lf) return;
	va_start(a, fmt); vfprintf(lf, fmt, a); va_end(a); fflush(lf); _commit(_fileno(lf));
}
static void finish(const char *res) {FILE *f = fopen("VX2DIBE.RES", "w"); if(f) {fprintf(f, "%s\n", res); fclose(f);}}
static int pump(void)
{
	MSG m;
	while(PeekMessage(&m, NULL, 0, 0, PM_REMOVE)) {TranslateMessage(&m); DispatchMessage(&m);}
	if(GetAsyncKeyState(VK_ESCAPE) & 0x8000) aborted = 1;
	return !aborted;
}
static double now(void)
{
	LARGE_INTEGER c, f;
	if(QueryPerformanceFrequency(&f) && f.QuadPart) {QueryPerformanceCounter(&c); return (double)c.QuadPart * 1000000.0 / (double)f.QuadPart;}
	return (double)GetTickCount() * 1000.0;
}
static DWORD rnd(void) {seedv = seedv * 1103515245UL + 12345UL; return (seedv >> 8) & 0xFFFFFFUL;}
static int rndn(int n) {return (int)(rnd() % (DWORD)n);}

/* ---- the driver's path mask */
static int dibctl(DWORD set, vxh_dibctl_reply *r)
{
	vxh_command c; vxh_dibctl_reply tmp;
	c.cb = sizeof(c); c.magic = VXH_MAGIC; c.command = VXH_DIBCTL; c.reserved = set;
	if(!r) r = &tmp;
	memset(r, 0, sizeof(*r));
	return ExtEscape(sdc, VXH_ESCAPE, sizeof(c), (LPCSTR)&c, sizeof(*r), (LPSTR)r) == (int)sizeof(*r) && r->magic == VXH_MAGIC;
}
static void paths(DWORD mask) {dibctl(VXH_DIBCTL_SET | mask, NULL);}

/* ---- the read-back DIB section, in the screen's own format */
static int make_readback(int bpp)
{
	struct {BITMAPINFOHEADER h; DWORD m[256];} bi; void *bits = NULL; int k;
	if(rbm) {SelectObject(mdc, rbm_old); DeleteObject(rbm); rbm = NULL;}
	if(mdc) {DeleteDC(mdc); mdc = NULL;}
	memset(&bi, 0, sizeof(bi)); bi.h.biSize = sizeof(BITMAPINFOHEADER); bi.h.biWidth = AW; bi.h.biHeight = -AH; bi.h.biPlanes = 1; bi.h.biBitCount = (WORD)bpp;
	if(bpp == 16) {bi.h.biCompression = BI_BITFIELDS; bi.m[0] = 0xF800; bi.m[1] = 0x07E0; bi.m[2] = 0x001F;}
	if(bpp == 8)
	{
		PALETTEENTRY pe[256];
		GetSystemPaletteEntries(sdc, 0, 256, pe);
		for(k = 0; k < 256; k++) bi.m[k] = ((DWORD)pe[k].peRed << 16) | ((DWORD)pe[k].peGreen << 8) | pe[k].peBlue;
		bi.h.biClrUsed = 256;
		if(!pal8) pal8 = (BITMAPINFO *)malloc(sizeof(BITMAPINFOHEADER) + 1024);
		memcpy(pal8, &bi, sizeof(BITMAPINFOHEADER) + 1024);
	}
	rbm = CreateDIBSection(sdc, (BITMAPINFO *)&bi, DIB_RGB_COLORS, &bits, NULL, 0);
	if(!rbm || !bits) return 0;
	mdc = CreateCompatibleDC(sdc); rbm_old = (HBITMAP)SelectObject(mdc, rbm);
	rbits = (BYTE *)bits; rbpp = bpp; rpitch = ((AW * bpp / 8) + 3) & ~3;
	return 1;
}
static void grab(BYTE *to)
{
	paths(0);
	GdiFlush();
	BitBlt(mdc, 0, 0, AW, AH, sdc, AX0, AY0, SRCCOPY);
	GdiFlush();
	memcpy(to, rbits, rpitch * AH);
}

/* ---- the background: noise drawn by DIBENG */
static void background(DWORD s)
{
	static BYTE img[AW * AH * 4]; struct {BITMAPINFOHEADER h; DWORD m[256];} bi; int i;
	paths(0);
	seedv = s;
	memset(&bi, 0, sizeof(bi)); bi.h.biSize = sizeof(BITMAPINFOHEADER); bi.h.biWidth = AW; bi.h.biHeight = -AH; bi.h.biPlanes = 1;
	if(rbpp == 8) {memcpy(&bi, pal8, sizeof(BITMAPINFOHEADER) + 1024); bi.h.biWidth = AW; bi.h.biHeight = -AH; bi.h.biBitCount = 8; for(i = 0; i < AW * AH; i++) {int c = rndn(20); img[i] = (BYTE)(c < 10 ? c : 236 + c);}} /* the 20 static colours (the other entries of the default palette are one colour) */
	else {bi.h.biBitCount = 32; for(i = 0; i < AW * AH; i++) ((DWORD *)img)[i] = rnd() & 0xFFFFFF;}
	SetDIBitsToDevice(sdc, AX0, AY0, AW, AH, 0, 0, 0, AH, img, (BITMAPINFO *)&bi, DIB_RGB_COLORS);
	GdiFlush();
}

/* every case starts from the same DC state (a case that reads a setting before it writes it would see the last run's) */
static void reset_dc(HDC dc)
{
	SelectClipRgn(dc, NULL); SetROP2(dc, R2_COPYPEN); SetBkMode(dc, OPAQUE); SetBkColor(dc, RGB(255, 255, 255)); SetTextColor(dc, RGB(0, 0, 0));
	SetBrushOrgEx(dc, 0, 0, NULL); SetPolyFillMode(dc, ALTERNATE); SetStretchBltMode(dc, COLORONCOLOR); SetTextAlign(dc, TA_LEFT | TA_TOP);
	SelectObject(dc, GetStockObject(WHITE_BRUSH)); SelectObject(dc, GetStockObject(BLACK_PEN)); SelectObject(dc, GetStockObject(SYSTEM_FONT));
}

/* ---- comparing */
typedef void (*drawfn)(HDC dc, int arg);
static void compare(const char *name, int arg)
{
	int x, y, n = 0, nx = 0, fx = -1, fy = -1, bpb = rbpp / 8;
	for(y = 0; y < AH; y++)
		for(x = 0; x < AW; x++)
		{
			BYTE *a = bufA + y * rpitch + x * bpb, *b = bufB + y * rpitch + x * bpb;
			if(memcmp(a, b, bpb))
			{
				if(bpb == 4 && !memcmp(a, b, 3)) {nx++; continue;}
				if(!n) {fx = x; fy = y;}
				n++;
			}
		}
	if(!n && !nx) {npass++; logline("  pass  %s/%d\n", name, arg); return;}
	if(!n) {npass++; ntop++; logline("  pass  %s/%d (note: %d pixels differ in the unused top byte only)\n", name, arg, nx); return;}
	if(known_note) {nknown++; logline("  known %s/%d: %d pixels differ (%s)\n", name, arg, n + nx, known_note); return;}
	nfail++; depth_fail++;
	logline("  FAIL  %s/%d: %d pixels differ%s", name, arg, n, nx ? "" : "\n");
	if(nx) logline(" (+%d differ in the top byte only)\n", nx);
	if(n)
	{
		DWORD va = 0, vb = 0;
		memcpy(&va, bufA + fy * rpitch + fx * bpb, bpb); memcpy(&vb, bufB + fy * rpitch + fx * bpb, bpb);
		logline("        first at x=%d y=%d (area): ours %0*lX, DIBENG %0*lX\n", fx, fy, bpb * 2, va, bpb * 2, vb);
	}
}
static void run_case(const char *name, drawfn f, int arg)
{
	DWORD s = 0x804000UL + (DWORD)arg * 7919UL + (DWORD)(name[0] * 31 + name[1]);
	if(!pump()) return;
	background(s); reset_dc(sdc); paths(MASK_ALL); seedv = s ^ 0x5A5A5AUL; f(sdc, arg); GdiFlush(); grab(bufA);
	background(s); reset_dc(sdc); paths(0); seedv = s ^ 0x5A5A5AUL; f(sdc, arg); GdiFlush(); grab(bufB);
	reset_dc(sdc);
	paths(MASK_ALL);
	compare(name, arg);
}

/* ---- DIBs */
enum {F1, F4, F8, FRLE8, FRLE4, F555, F555BF, F565BF, F24, F32, F32BF, NFMT};
static const char *fmtname[NFMT] = {"1-bit", "4-bit", "8-bit", "RLE8", "RLE4", "555", "555BF", "565BF", "24-bit", "32-bit", "32BF"};
static struct {BITMAPINFOHEADER h; DWORD t[256];} dibi;
static BYTE dibbits[600000];
/* a W x H source of format f (H < 0: top-down) with pseudo-random pixels; RLE streams cover every pixel once */
static void make_dib(int f, int W, int H)
{
	int bt = (cur_dib = -1, f == F1) ? 1 : f == F4 || f == FRLE4 ? 4 : f == F8 || f == FRLE8 ? 8 : f <= F565BF ? 16 : f == F24 ? 24 : 32, A = H < 0 ? -H : H, k, x, y;
	DWORD stride = (((DWORD)W * bt + 31) / 32) * 4;
	memset(&dibi, 0, sizeof(dibi));
	dibi.h.biSize = sizeof(BITMAPINFOHEADER); dibi.h.biWidth = W; dibi.h.biHeight = H; dibi.h.biPlanes = 1; dibi.h.biBitCount = (WORD)bt;
	if(bt <= 8) for(k = 0; k < (1 << bt); k++) dibi.t[k] = rnd() | ((rnd() & 255) << 24);
	if(f == F555BF) {dibi.h.biCompression = BI_BITFIELDS; dibi.t[0] = 0x7C00; dibi.t[1] = 0x03E0; dibi.t[2] = 0x001F;}
	if(f == F565BF) {dibi.h.biCompression = BI_BITFIELDS; dibi.t[0] = 0xF800; dibi.t[1] = 0x07E0; dibi.t[2] = 0x001F;}
	if(f == F32BF) {dibi.h.biCompression = BI_BITFIELDS; dibi.t[0] = 0xFF0000; dibi.t[1] = 0xFF00; dibi.t[2] = 0xFF;}
	if(f == FRLE8 || f == FRLE4)
	{
		DWORD o = 0; int n;
		dibi.h.biCompression = f == FRLE8 ? BI_RLE8 : BI_RLE4;
		for(y = 0; y < A; y++)
		{
			for(x = 0; x < W; x += n)
			{
				n = 1 + rndn(30); if(n > W - x) n = W - x;
				if(n >= 3 && (rnd() & 1))
				{
					int nb = f == FRLE8 ? n : (n + 1) / 2;
					dibbits[o++] = 0; dibbits[o++] = (BYTE)n;
					for(k = 0; k < nb; k++) dibbits[o++] = (BYTE)(f == FRLE8 ? rnd() : (rnd() & 0xFF));
					if(nb & 1) dibbits[o++] = 0;
				}
				else {dibbits[o++] = (BYTE)n; dibbits[o++] = (BYTE)rnd();}
			}
			dibbits[o++] = 0; dibbits[o++] = 0;
		}
		dibbits[o - 1] = 1; /* the last end-of-line becomes the end-of-bitmap */
		dibi.h.biSizeImage = o;
		return;
	}
	for(k = 0; k < (int)(stride * A); k++) dibbits[k] = (BYTE)rnd();
}
/* arg = format + NFMT * shape. Shapes: 0 SetDIBitsToDevice, 1 StretchDIBits 1:1, 2 2x, 3 3x from a source rectangle, 4 2x1 (top-down source unless RLE),
 * 5 3x2 partly left of the area and clipped, 6 a clip region of two rectangles (SetDIBitsToDevice and 4x), 7 SRCINVERT and SRCAND */
static const char *dibshape[8] = {"SetDIBits", "1:1", "2x", "3x rect", "2x1 topdown", "3x2 clipped", "region", "ROPs"};
static void draw_dib(HDC dc, int arg)
{
	int f = arg % NFMT, shape = arg / NFMT, W = 37 + rndn(40), H = 23 + rndn(30);
	HRGN rg = NULL;
	if(shape == 4 && f != FRLE8 && f != FRLE4) H = -H;
	make_dib(f, W, H);
	if(shape >= 5)
	{
		rg = CreateRectRgn(AX0 + 10, AY0 + 8, AX0 + 150, AY0 + 90);
		if(shape == 6) {HRGN r2 = CreateRectRgn(AX0 + 160, AY0 + 30, AX0 + 300, AY0 + 180); CombineRgn(rg, rg, r2, RGN_OR); DeleteObject(r2);}
		SelectClipRgn(dc, rg);
	}
	switch(shape)
	{
		case 0: SetDIBitsToDevice(dc, AX0 + 3, AY0 + 5, W, H < 0 ? -H : H, 0, 0, 0, H < 0 ? -H : H, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS); break;
		case 1: StretchDIBits(dc, AX0 + 7, AY0 + 2, W, H, 0, 0, W, H, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS, SRCCOPY); break;
		case 2: StretchDIBits(dc, AX0 + 1, AY0 + 9, W * 2, H * 2, 0, 0, W, H, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS, SRCCOPY); break;
		case 3: StretchDIBits(dc, AX0 + 20, AY0 + 4, (W - 5) * 3, (H - 4) * 3, 3, 2, W - 5, H - 4, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS, SRCCOPY); break;
		case 4: StretchDIBits(dc, AX0 + 5, AY0 + 6, W * 2, (H < 0 ? -H : H), 0, 0, W, H < 0 ? -H : H, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS, SRCCOPY); break;
		case 5: StretchDIBits(dc, AX0 - 9, AY0 + 3, W * 3, H * 2, 0, 0, W, H, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS, SRCCOPY); break;
		case 6: SetDIBitsToDevice(dc, AX0 + 140, AY0 + 50, W, H, 0, 0, 0, H, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS);
		        StretchDIBits(dc, AX0 + 100, AY0 + 20, W * 4, H * 4, 0, 0, W, H, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS, SRCCOPY); break;
		case 7: StretchDIBits(dc, AX0 + 4, AY0 + 4, W, H, 0, 0, W, H, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS, SRCINVERT);
		        StretchDIBits(dc, AX0 + 60, AY0 + 40, W, H, 0, 0, W, H, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS, SRCAND); break;
	}
	if(rg) {SelectClipRgn(dc, NULL); DeleteObject(rg);}
}
/* a DIB section of the screen's format and a 24-bit one, blitted onto the screen (GDI hands these to StretchDIBits or BitBlt) */
static void draw_dibsec(HDC dc, int arg)
{
	struct {BITMAPINFOHEADER h; DWORD m[256];} bi; void *bits = NULL; HBITMAP b; HDC m; int k, bpp = arg ? 24 : rbpp;
	memset(&bi, 0, sizeof(bi)); bi.h.biSize = sizeof(BITMAPINFOHEADER); bi.h.biWidth = 130; bi.h.biHeight = 90; bi.h.biPlanes = 1; bi.h.biBitCount = (WORD)bpp;
	if(bpp == 16) {bi.h.biCompression = BI_BITFIELDS; bi.m[0] = 0xF800; bi.m[1] = 0x07E0; bi.m[2] = 0x001F;}
	if(bpp == 8) memcpy(&bi, pal8, sizeof(BITMAPINFOHEADER) + 1024), bi.h.biWidth = 130, bi.h.biHeight = 90;
	b = CreateDIBSection(dc, (BITMAPINFO *)&bi, DIB_RGB_COLORS, &bits, NULL, 0);
	if(!b) return;
	for(k = 0; k < 130 * 90 * 4 && k < (int)(((130 * bpp / 8) + 3) & ~3) * 90; k++) ((BYTE *)bits)[k] = (BYTE)rnd();
	m = CreateCompatibleDC(dc); SelectObject(m, b);
	BitBlt(dc, AX0 + 9, AY0 + 7, 130, 90, m, 0, 0, SRCCOPY);
	BitBlt(dc, AX0 + 150, AY0 + 70, 120, 80, m, 5, 3, SRCINVERT);
	BitBlt(dc, AX0 + 40, AY0 + 100, 120, 80, m, 0, 0, SRCAND);
	DeleteDC(m); DeleteObject(b);
}

/* ---- fills */
static const DWORD fill_rops[11] = {PATCOPY, PATINVERT, DSTINVERT, BLACKNESS, WHITENESS, 0x00A000C9UL, 0x005F00E9UL, 0x000F0001UL, 0x00500325UL, 0x00FA0089UL, 0x00AA0029UL};
static HBRUSH make_brush(HDC dc, int kind)
{
	static WORD monobits[8]; HBITMAP b; HBRUSH br; int k;
	switch(kind)
	{
		case 0: return CreateSolidBrush(rnd());
		case 1: case 2: case 3: case 4: case 5: case 6: SetBkColor(dc, rnd()); SetBkMode(dc, (rnd() & 1) ? OPAQUE : TRANSPARENT); return CreateHatchBrush(kind - 1, rnd());
		case 7: for(k = 0; k < 8; k++) monobits[k] = (WORD)rnd(); b = CreateBitmap(8, 8, 1, 1, monobits); SetTextColor(dc, rnd()); SetBkColor(dc, rnd()); br = CreatePatternBrush(b); DeleteObject(b); return br;
		default:
		{
			static struct {BITMAPINFOHEADER h; DWORD px[64];} pb; DWORD c1 = rnd(), c2 = rnd();
			memset(&pb, 0, sizeof(pb)); pb.h.biSize = sizeof(BITMAPINFOHEADER); pb.h.biWidth = 8; pb.h.biHeight = 8; pb.h.biPlanes = 1; pb.h.biBitCount = 32;
			for(k = 0; k < 64; k++) pb.px[k] = kind == 8 ? ((rnd() & 1) ? c1 : c2) : rnd();
			return CreateDIBPatternBrushPt(&pb, DIB_RGB_COLORS);
		}
	}
}
static void draw_fill(HDC dc, int arg)
{
	int rop = arg % 11, kind = (arg / 11) % 10, size = arg / 110; HBRUSH br = make_brush(dc, kind), old; int i;
	SetBrushOrgEx(dc, rndn(8), rndn(8), NULL);
	old = (HBRUSH)SelectObject(dc, br);
	for(i = 0; i < 3; i++)
	{
		int w = size ? 60 + rndn(200) : 1 + rndn(20), h = size ? 30 + rndn(140) : 1 + rndn(16);
		PatBlt(dc, AX0 + rndn(AW - w), AY0 + rndn(AH - h), w, h, fill_rops[rop]);
	}
	SelectObject(dc, old); DeleteObject(br); SetBrushOrgEx(dc, 0, 0, NULL);
}

/* ---- screen copies */
static const DWORD copy_rops[8] = {SRCCOPY, SRCINVERT, SRCAND, SRCPAINT, NOTSRCCOPY, MERGECOPY, 0x00B8074AUL, 0x00E20746UL};
static void draw_copy(HDC dc, int arg)
{
	int rop = arg % 8, dir = arg / 8, dx = (dir & 1) ? 17 : -13, dy = (dir & 2) ? 11 : -9; HBRUSH br = make_brush(dc, (arg & 1) ? 0 : 8), old = (HBRUSH)SelectObject(dc, br);
	BitBlt(dc, AX0 + 60 + dx, AY0 + 40 + dy, 180, 110, dc, AX0 + 60, AY0 + 40, copy_rops[rop]);
	SelectObject(dc, old); DeleteObject(br);
}

/* ---- memory bitmaps */
static const DWORD mem_rops[7] = {SRCCOPY, SRCAND, SRCINVERT, SRCPAINT, 0x00BB0226UL, 0x00B8074AUL, NOTSRCERASE};
static void draw_mem(HDC dc, int arg)
{
	int rop = arg % 7, kind = arg / 7; HDC m = CreateCompatibleDC(dc); HBITMAP b; HBRUSH br = make_brush(dc, 0), old; static BYTE mono[200 * 32]; int k;
	if(kind == 0) {for(k = 0; k < (int)sizeof(mono); k++) mono[k] = (BYTE)rnd(); b = CreateBitmap(200, 120, 1, 1, mono); SetTextColor(dc, rnd()); SetBkColor(dc, rnd());}
	else
	{
		struct {BITMAPINFOHEADER h; DWORD px[64];} bi; static DWORD px[200 * 120];
		b = CreateCompatibleBitmap(dc, 200, 120);
		memset(&bi, 0, sizeof(bi)); bi.h.biSize = sizeof(BITMAPINFOHEADER); bi.h.biWidth = 200; bi.h.biHeight = 120; bi.h.biPlanes = 1; bi.h.biBitCount = 32;
		for(k = 0; k < 200 * 120; k++) px[k] = rnd();
		SetDIBits(dc, b, 0, 120, px, (BITMAPINFO *)&bi, DIB_RGB_COLORS);
	}
	SelectObject(m, b); old = (HBRUSH)SelectObject(dc, br);
	BitBlt(dc, AX0 + 7, AY0 + 11, 200, 120, m, 0, 0, mem_rops[rop]);
	BitBlt(dc, AX0 + 150, AY0 + 90, 150, 100, m, 23, 9, mem_rops[rop]);
	SelectObject(dc, old); DeleteObject(br); DeleteDC(m); DeleteObject(b);
}

/* ---- lines */
static const int line_rop2[6] = {R2_COPYPEN, R2_NOTCOPYPEN, R2_BLACK, R2_XORPEN, R2_NOT, R2_MERGEPEN};
static void draw_line(HDC dc, int arg)
{
	int r2 = arg % 6, kind = (arg / 6) % 4, clip = arg / 24, i, n = 2 + rndn(30); POINT p[40]; HPEN pen = CreatePen(kind == 3 ? PS_DASH : PS_SOLID, kind == 3 ? 1 : 0, rnd()), old; HRGN rg = NULL;
	for(i = 0; i < n; i++)
	{
		if(kind == 1 && i) {p[i].x = p[i-1].x + ((rnd() & 1) ? 150 : -150); p[i].y = p[i-1].y + rndn(9) - 4;}
		else if(kind == 2 && i) {p[i].x = p[i-1].x + rndn(9) - 4; p[i].y = p[i-1].y + ((rnd() & 1) ? 120 : -120);}
		else {p[i].x = rndn(AW); p[i].y = rndn(AH);}
		if(p[i].x < 0) p[i].x = 0; if(p[i].x >= AW) p[i].x = AW - 1; if(p[i].y < 0) p[i].y = 0; if(p[i].y >= AH) p[i].y = AH - 1;
		p[i].x += AX0; p[i].y += AY0;
	}
	if(clip)
	{
		rg = CreateRectRgn(AX0 + 30, AY0 + 20, AX0 + 200, AY0 + 150);
		if(clip == 2) {HRGN r2r = CreateRectRgn(AX0 + 210, AY0 + 10, AX0 + 300, AY0 + 190); CombineRgn(rg, rg, r2r, RGN_OR); DeleteObject(r2r);}
		SelectClipRgn(dc, rg);
	}
	old = (HPEN)SelectObject(dc, pen); SetROP2(dc, line_rop2[r2]);
	Polyline(dc, p, n);
	MoveToEx(dc, p[0].x, p[0].y, NULL); LineTo(dc, p[n-1].x, p[n-1].y);
	SetROP2(dc, R2_COPYPEN); SelectObject(dc, old); DeleteObject(pen);
	if(rg) {SelectClipRgn(dc, NULL); DeleteObject(rg);}
}

/* ---- shapes */
/* arg 0-11: rop = arg % 3, shape = arg / 3, brush solid (the Rectangle: a hatch, random background mode). arg 12-59 (v1.2): j = arg - 12,
 * rop = j % 3, shape = (j / 3) % 4, brush = j / 12: 0 hatch OPAQUE, 1 hatch TRANSPARENT, 2 1-bit bitmap OPAQUE, 3 1-bit bitmap TRANSPARENT */
static int shape_kind(int arg) {return arg < 12 ? arg / 3 : ((arg - 12) / 3) % 4;}
static int shape_brush(int arg) {return arg < 12 ? -1 : (arg - 12) / 12;}
static void draw_shape(HDC dc, int arg)
{
	static const int r2[3] = {R2_XORPEN, R2_NOT, R2_COPYPEN}; int rop = arg % 3, kind = shape_kind(arg), bk = shape_brush(arg);
	HBRUSH br = make_brush(dc, bk < 0 ? (kind == 3 ? 2 : 0) : bk < 2 ? 1 + (arg % 6) : 7), ob = (HBRUSH)SelectObject(dc, br); HPEN op = (HPEN)SelectObject(dc, GetStockObject(NULL_PEN));
	POINT pg[5]; int i;
	if(bk >= 0) SetBkMode(dc, (bk & 1) ? TRANSPARENT : OPAQUE);
	SetROP2(dc, r2[rop]);
	switch(kind)
	{
		case 0: Ellipse(dc, AX0 + 10, AY0 + 10, AX0 + 250, AY0 + 170); break;
		case 1: for(i = 0; i < 5; i++) {pg[i].x = AX0 + rndn(AW); pg[i].y = AY0 + rndn(AH);} SetPolyFillMode(dc, (rnd() & 1) ? WINDING : ALTERNATE); Polygon(dc, pg, 5); break;
		case 2: RoundRect(dc, AX0 + 20, AY0 + 30, AX0 + 290, AY0 + 180, 40, 30); break;
		default: Rectangle(dc, AX0 + 15, AY0 + 12, AX0 + 300, AY0 + 160); break;
	}
	SetROP2(dc, R2_COPYPEN); SelectObject(dc, op); SelectObject(dc, ob); DeleteObject(br);
}

/* ---- text */
static void draw_text(HDC dc, int arg)
{
	RECT r; HFONT f = CreateFont(12 + arg * 3, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET, 0, 0, 0, 0, "Arial"), of = (HFONT)SelectObject(dc, f); static const char s[] = "The quick brown fox jumps over the lazy dog 0123456789";
	SetTextColor(dc, rnd()); SetBkColor(dc, rnd());
	r.left = AX0 + 5; r.top = AY0 + 5; r.right = AX0 + 300; r.bottom = AY0 + 60;
	ExtTextOut(dc, AX0 + 10, AY0 + 10, ETO_OPAQUE, &r, s, sizeof(s) - 1, NULL);
	r.left = AX0 + 40; r.top = AY0 + 70; r.right = AX0 + 200; r.bottom = AY0 + 110;
	ExtTextOut(dc, AX0 + 20, AY0 + 75, ETO_OPAQUE | ETO_CLIPPED, &r, s, sizeof(s) - 1, NULL);
	SetBkMode(dc, TRANSPARENT); TextOut(dc, AX0 + 3, AY0 + 120, s, sizeof(s) - 1);
	SetBkMode(dc, OPAQUE); TextOut(dc, AX0 + 3, AY0 + 150, s, sizeof(s) - 1);
	SelectObject(dc, of); DeleteObject(f);
}

/* ---- SaveScreenBitmap: a CS_SAVEBITS window over the area, shown and taken away; the area must come back as it was */
static LRESULT CALLBACK popproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	if(msg == WM_PAINT) {PAINTSTRUCT ps; HDC d = BeginPaint(h, &ps); RECT r; HBRUSH b = CreateSolidBrush(RGB(255, 0, 255)); GetClientRect(h, &r); FillRect(d, &r, b); DeleteObject(b); EndPaint(h, &ps); return 0;}
	return DefWindowProc(h, msg, wp, lp);
}
static void save_case(void)
{
	HWND p; int i;
	background(0x5A5ED); paths(MASK_ALL); grab(bufB); paths(MASK_ALL);
	p = CreateWindowEx(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, "VX2DIBEPOP", "", WS_POPUP, AX0 + 40, AY0 + 30, 200, 120, hw, NULL, GetModuleHandle(NULL), NULL);
	if(!p) {nskip++; logline("  skip  SAVE (no window)\n"); return;}
	ShowWindow(p, SW_SHOWNOACTIVATE); UpdateWindow(p);
	for(i = 0; i < 5; i++) {pump(); Sleep(20);}
	DestroyWindow(p);
	for(i = 0; i < 5; i++) {pump(); Sleep(20);}
	grab(bufA);
	if(!memcmp(bufA, bufB, rpitch * AH)) {npass++; logline("  pass  SAVE (the area came back exactly)\n");}
	else
	{
		/* not saved at all (SaveScreenBitmap declined: USER asks this window to repaint, and it does not): the popup's rectangle is
		 * still the popup's one colour and the rest is untouched. Anything else is a wrong restore. */
		int x, y, bpb = rbpp / 8, declined = 1; BYTE *first = bufA + 30 * rpitch + 40 * bpb;
		for(y = 0; y < AH && declined; y++)
			for(x = 0; x < AW; x++)
			{
				BYTE *a = bufA + y * rpitch + x * bpb, *b = bufB + y * rpitch + x * bpb;
				if(x >= 40 && x < 240 && y >= 30 && y < 150) {if(memcmp(a, first, bpb)) {declined = 0; break;}}
				else if(memcmp(a, b, bpb)) {declined = 0; break;}
			}
		if(declined) {nskip++; logline("  skip  SAVE: the driver did not save the rectangle (declined), so nothing was restored\n");}
		else {nfail++; depth_fail++; logline("  FAIL  SAVE: the area did not come back as it was\n");}
	}
}

/* ---- timing: A and B in turns, three rounds, the best of each */
static void time_case(const char *name, drawfn f, int arg, int reps)
{
	double best[2] = {1e30, 1e30}; int round, ab, k;
	for(round = 0; round < 3 && pump(); round++)
		for(ab = 0; ab < 2; ab++)
		{
			double t0, t1;
			background(0x7777); reset_dc(sdc); paths(ab ? 0 : MASK_ALL); GdiFlush();
			t0 = now();
			for(k = 0; k < reps; k++) {seedv = 0x1234 + k; f(sdc, arg);}
			GdiFlush();
			t1 = now();
			if(t1 - t0 < best[ab]) best[ab] = t1 - t0;
		}
	paths(MASK_ALL);
	logline("  time  %-34s ours %9.1f us  DIBENG %9.1f us  x%.2f\n", name, best[0] / reps, best[1] / reps, best[0] > 0 ? best[1] / best[0] : 0.0);
}
static void t_setdib(HDC dc, int arg) {int f = arg & 15, w = (arg >> 4) & 0x3FF, h = arg >> 14; if(cur_dib != arg) {DWORD s = seedv; make_dib(f, w, h); seedv = s; cur_dib = arg;} SetDIBitsToDevice(dc, AX0, AY0, w, h, 0, 0, 0, h, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS);}
static void t_stretch2(HDC dc, int arg) {if(cur_dib != -2) {DWORD s = seedv; make_dib(F24, 160, 100); seedv = s; cur_dib = -2;} StretchDIBits(dc, AX0, AY0, 320, 200, 0, 0, 160, 100, dibbits, (BITMAPINFO *)&dibi, DIB_RGB_COLORS, SRCCOPY); (void)arg;}
static void t_lines(HDC dc, int arg) {int i; SetROP2(dc, arg ? R2_XORPEN : R2_COPYPEN); for(i = 0; i < 50; i++) {MoveToEx(dc, AX0 + rndn(AW), AY0 + rndn(AH), NULL); LineTo(dc, AX0 + rndn(AW), AY0 + rndn(AH));} SetROP2(dc, R2_COPYPEN);}
static void t_patblt(HDC dc, int arg) {PatBlt(dc, AX0, AY0, 200, 120, arg ? DSTINVERT : PATINVERT);}
static void t_copy(HDC dc, int arg) {BitBlt(dc, AX0 + 10, AY0 + 10, 200, 120, dc, AX0, AY0, SRCCOPY); (void)arg;}

static int run_depth(int bpp)
{
	int i;
	depth_fail = 0;
	if(!make_readback(bpp)) {logline("no read-back section at %d bpp\n", bpp); return 0;}
	logline("\n=== %d bits per pixel\n", bpp);
	for(i = 0; i < NFMT * 8 && !aborted; i++)
	{
		static char nm[48];
		sprintf(nm, "DIB %s %s", fmtname[i % NFMT], dibshape[i / NFMT]);
		run_case(nm, draw_dib, i);
	}
	for(i = 0; i < 2 && !aborted; i++) run_case("DIBSEC", draw_dibsec, i);
	for(i = 0; i < 220 && !aborted; i++) run_case("FILL", draw_fill, i);
	for(i = 0; i < 32 && !aborted; i++) run_case("COPY", draw_copy, i);
	for(i = 0; i < 14 && !aborted; i++) run_case("MEM", draw_mem, i);
	for(i = 0; i < 72 && !aborted; i++) run_case("LINE", draw_line, i);
	for(i = 0; i < 60 && !aborted; i++)
	{
		/* v10.137 (VX2TIP): at 8 bpp the engine's colour-pattern bands equal DIBENG's PatBlts, while DIBENG's own Polygon shifts the
		 * pattern one pixel on its 2-3 pixel spans; a hatch and a dithered colour are colour patterns at 8 bpp. A difference in a curved or
		 * slanted filled shape drawn with R2_XORPEN or R2_NOT there is that one. v1.2 (.807): never a Rectangle (no 2-3 pixel spans: v1.1
		 * hid SHAPE/9 and /10 under this label at 8 bpp), never a TRANSPARENT hatch or bitmap brush (those stay with DIBENG) */
		known_note = (bpp == 8 && i % 3 != 2 && shape_kind(i) != 3 && (shape_brush(i) < 0 || !(shape_brush(i) & 1))) ? "v10.137: DIBENG's own filled shapes shift an 8 bpp colour pattern on 2-3 pixel spans" : NULL;
		run_case("SHAPE", draw_shape, i);
		known_note = NULL;
	}
	for(i = 0; i < 4 && !aborted; i++) run_case("TEXT", draw_text, i);
	if(!aborted) save_case();
	logline(" timings (%d bpp)\n", bpp);
	if(bpp != 8)
	{
		time_case("SetDIBitsToDevice 24-bit 320x200", t_setdib, F24 | (320 << 4) | (200 << 14), 10);
		time_case("SetDIBitsToDevice 555 320x200", t_setdib, F555 | (320 << 4) | (200 << 14), 10);
		time_case("SetDIBitsToDevice 32-bit 320x200", t_setdib, F32 | (320 << 4) | (200 << 14), 10);
		if(bpp == 32) time_case("SetDIBitsToDevice 8-bit 320x200", t_setdib, F8 | (320 << 4) | (200 << 14), 10);
		if(bpp == 32) time_case("SetDIBitsToDevice 1-bit 320x200", t_setdib, F1 | (320 << 4) | (200 << 14), 10);
		time_case("SetDIBitsToDevice 24-bit 32x32", t_setdib, F24 | (32 << 4) | (32 << 14), 200);
		time_case("SetDIBitsToDevice 24-bit 16x16", t_setdib, F24 | (16 << 4) | (16 << 14), 400);
		time_case("StretchDIBits 24-bit 160x100 x2", t_stretch2, 0, 10);
	}
	time_case("50 lines R2_COPYPEN", t_lines, 0, 20);
	time_case("50 lines R2_XORPEN", t_lines, 1, 20);
	time_case("PatBlt PATINVERT 200x120", t_patblt, 0, 50);
	time_case("PatBlt DSTINVERT 200x120", t_patblt, 1, 50);
	time_case("BitBlt screen copy 200x120", t_copy, 0, 50);
	logline(" %d bpp: %s\n", bpp, depth_fail ? "FAIL" : "pass");
	return 1;
}

static LRESULT CALLBACK wproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	if(msg == WM_PAINT) {ValidateRect(h, NULL); return 0;}
	if(msg == WM_ERASEBKGND) return 1;
	return DefWindowProc(h, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cl, int sh)
{
	WNDCLASS wc; DEVMODE orig; int have_orig, depths[3] = {8, 16, 32}, k, i, ran = 0; vxh_dibctl_reply r;
	(void)hp; (void)cl; (void)sh;
	finish("RUNNING");
	lf = fopen("VX2DIBE.TXT", "w");
	logline("VX2DIBE v1.2: the driver's GDI layer against DIBENG, every case drawn with the paths on (ours) and off (DIBENG)\n");
	memset(&wc, 0, sizeof(wc)); wc.lpfnWndProc = wproc; wc.hInstance = hi; wc.lpszClassName = "VX2DIBE"; wc.hCursor = NULL; RegisterClass(&wc);
	wc.lpfnWndProc = popproc; wc.lpszClassName = "VX2DIBEPOP"; wc.style = CS_SAVEBITS; RegisterClass(&wc);
	memset(&orig, 0, sizeof(orig)); orig.dmSize = sizeof(orig);
	have_orig = EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &orig);
	if(!have_orig) {logline("the current mode is not known\n"); finish("FAIL"); return 1;}
	logline("desktop %lux%lux%lu\n", orig.dmPelsWidth, orig.dmPelsHeight, orig.dmBitsPerPel);
	bufA = (BYTE *)malloc(AW * AH * 4); bufB = (BYTE *)malloc(AW * AH * 4);
	for(k = 0; k < 3 && !aborted; k++)
	{
		DEVMODE dm; LONG rc;
		memset(&dm, 0, sizeof(dm)); dm.dmSize = sizeof(dm); dm.dmPelsWidth = orig.dmPelsWidth; dm.dmPelsHeight = orig.dmPelsHeight; dm.dmBitsPerPel = depths[k];
		dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL;
		rc = ChangeDisplaySettings(&dm, 0);
		if(rc != DISP_CHANGE_SUCCESSFUL) {logline("\n=== %d bits per pixel: not offered (%ld), skipped\n", depths[k], (long)rc); continue;}
		Sleep(1500);
		hw = CreateWindowEx(WS_EX_TOPMOST, "VX2DIBE", "VX2DIBE", WS_POPUP | WS_VISIBLE, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), NULL, NULL, hi, NULL);
		for(i = 0; i < 10; i++) {pump(); Sleep(20);}
		sdc = GetDC(hw);
		if(!dibctl(0, &r) || r.build < 804) {logline("the driver does not answer VXH_DIBCTL (build .804 or later needed)\n"); ReleaseDC(hw, sdc); DestroyWindow(hw); break;}
		mask_all = r.all; logline("driver build .%lu, paths %02lX of %02lX\n", r.build, r.mask, r.all);
		run_depth(depths[k]); ran = 1;
		paths(MASK_ALL);
		dibctl(0, &r); logline(" driver counters: %lu DIBs by the CPU (%lu pixels, %lu through the scratch selector, %lu RLE), %lu declined after the format checks\n", r.cpu_dibs, r.cpu_pixels, r.scratch, r.rle, r.declined);
		if(mdc) {SelectObject(mdc, rbm_old); DeleteObject(rbm); DeleteDC(mdc); mdc = NULL; rbm = NULL;}
		ReleaseDC(hw, sdc); DestroyWindow(hw);
	}
	ChangeDisplaySettings(&orig, 0);
	logline("\n%d passed (%d of them with a top-byte note), %d FAILED, %d known differences, %d skipped%s\n", npass, ntop, nfail, nknown, nskip, aborted ? " (stopped with Esc)" : "");
	finish(aborted ? "ABORTED" : (nfail || !ran) ? "FAIL" : "PASS");
	if(lf) fclose(lf);
	return 0;
}
