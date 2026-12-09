/*****************************************************************************

Copyright (c) 2022  Michal Necasek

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

/* GDI Enable (with ReEnable) and Disable implementation. */

#include "winhack.h"
#include <gdidefs.h>
#include <dibeng.h>
#include <minivdd.h>
#include "minidrv.h"

#include <string.h>

#include "3d_accel.h"
#include "pm16_calls.h"

/* Pretend we have a 208 by 156 mm screen. */
#define DISPLAY_HORZ_MM     208
#define DISPLAY_VERT_MM     156


LPDIBENGINE lpDriverPDevice = 0;    /* This device's PDEV that's passed to GDI. */
WORD wEnabled = 0;                  /* Is this device enabled? */
RGBQUAD FAR *lpColorTable = 0;      /* Current color table. */

static BYTE bReEnabling = 0;        /* Set when re-enabling PDEV. */
static WORD wDIBPdevSize = 0;


/* 1bpp Color Table (non-palettized). */
const DIBColorEntry DIB1ColorTable[] = {
    /* blue  red  green flags */
    { 0   , 0   , 0   , 0          },
    { 0xFF, 0xFF, 0xFF, MAPTOWHITE }
};

/* 4bpp Color Table (non-palettized). */
const DIBColorEntry DIB4ColorTable[] = {
    /* blue  red  green flags */
    { 0   , 0   , 0   , 0          },
    { 0   , 0   , 0x80, 0          },
    { 0   , 0x80, 0   , 0          },
    { 0   , 0x80, 0x80, 0          },
    { 0x80, 0   , 0   , 0          },
    { 0x80, 0   , 0x80, 0          },
    { 0x80, 0x80, 0   , 0          },
    { 0xC0, 0xC0, 0xC0, MAPTOWHITE },
    { 0x80, 0x80, 0x80, MAPTOWHITE },
    { 0   , 0   , 0xFF, 0          },
    { 0   , 0xFF, 0   , MAPTOWHITE },
    { 0   , 0xFF, 0xFF, MAPTOWHITE },
    { 0xFF, 0   , 0   , 0          },
    { 0xFF, 0   , 0xFF, 0          },
    { 0xFF, 0xFF, 0   , MAPTOWHITE },
    { 0xFF, 0xFF, 0xFF, MAPTOWHITE }
};

/* 8bpp Color Table (palettized), first 10 entries. */
const DIBColorEntry DIB8ColorTable1[] = {
    /* blue  red  green flags */
    { 0   , 0   , 0   , 0          },
    { 0   , 0   , 0x80, 0          },
    { 0   , 0x80, 0   , 0          },
    { 0   , 0x80, 0x80, 0          },
    { 0x80, 0   , 0   , 0          },
    { 0x80, 0   , 0x80, 0          },
    { 0x80, 0x80, 0   , 0          },
    { 0xC0, 0xC0, 0xC0, MAPTOWHITE },
    { 0xC0, 0xDC, 0xC0, MAPTOWHITE | NONSTATIC },
    { 0xF0, 0xCA, 0xA6, MAPTOWHITE | NONSTATIC }
};

/* 8bpp Color Table (palettized), all middle entries (10-245). */
const DIBColorEntry DIB8ColorTable2[] = {
    /* blue  red  green flags */
    { 0, 0, 0, NONSTATIC }
};

/* 8bpp Color Table (palettized), last 10 entries (246-255). */
const DIBColorEntry DIB8ColorTable3[] = {
    /* blue  red  green flags */
    { 0xF0, 0xFB, 0xFF, MAPTOWHITE | NONSTATIC },
    { 0xA4, 0xA0, 0xA0, MAPTOWHITE | NONSTATIC },
    { 0x80, 0x80, 0x80, MAPTOWHITE },
    { 0   , 0   , 0xFF, 0          },
    { 0   , 0xFF, 0   , MAPTOWHITE },
    { 0   , 0xFF, 0xFF, MAPTOWHITE },
    { 0xFF, 0   , 0   , 0          },
    { 0xFF, 0   , 0xFF, 0          },
    { 0xFF, 0xFF, 0   , MAPTOWHITE },
    { 0xFF, 0xFF, 0xFF, MAPTOWHITE }
};

/* An undocumented function called by USER to check if display driver
 * contains a more suitable version of a resource.
 * Exported as ordinal 450.
 */
DWORD WINAPI __loadds GetDriverResourceID( WORD wResID, LPSTR lpResType )
{
    if( wResID == OBJ_FONT ) {
        if( wDpi != 96 ) {
            return( 2003 ); /* If DPI is not 96, return fonts120.bin instead. */
        }
    }
    return( wResID );
}

/* Some genius at Microsoft decided that CreateDIBPDevice returns the result
 * in EAX, not DX:AX. This is not at all documented in the Win95 DDK, but it
 * is stated clearly in U.S. Patent 6,525,743 (granted in 2003).
 * We just create a tiny thunk to produce a sane calling convention.
 */
DWORD PASCAL CreateDIBPDeviceX( LPBITMAPINFO lpInfo, LPPDEVICE lpDevice, LPVOID lpBits, WORD wFlags );
#pragma aux CreateDIBPDeviceX = \
    "call   CreateDIBPDevice"   \
    "mov    dx, ax"             \
    "shr    eax, 16"            \
    "xchg   ax, dx"

#pragma code_seg( _INIT )

/* v10.507 (ACCEL_GDIFAST): which open accesses went without the VxD calls (bit k = depth k; DIBENG does not nest them, the stack is for safety) */
static WORD acc_fast, acc_depth;
VOID WINAPI __loadds BeginAccess_VXD( LPPDEVICE lpDevice, WORD wLeft, WORD wTop, WORD wRight, WORD wBottom, WORD wFlags )
{
	VX_SETTLE(); /* v10.425: an asynchronous engine copy (an OpenGL present) is finished before DIBENG touches the screen */
	if(wFlags & CURSOREXCLUDE)
	{
		int f = acc_depth < 16 && VX_fast_begin(); /* .573 (peer review): past the 16 remembered decisions the VxD's way (EndAccess takes it there: a fast begin left the busy word held) */
		if(acc_depth < 16) {if(f) acc_fast |= (WORD)(1U << acc_depth); else acc_fast &= (WORD)~(1U << acc_depth);}
		acc_depth++;
		if(f) vxgt_cnt[5]++;
		else {FBHDA_access_rect(wLeft, wTop, wRight<0xFFFFU?wRight+1:0xFFFFU, wBottom<0xFFFFU?wBottom+1:0xFFFFU); vxgt_cnt[6]++;} /* .729 (review of .723, #8): saturated, no wrap to 0 */
//		FBHDA_access_begin(dflags);
	}
	if(!mouse_vxd)
	{
		DIB_BeginAccess(lpDevice, wLeft, wTop, wRight, wBottom, wFlags);
	}
}

VOID WINAPI __loadds EndAccess_VXD( LPPDEVICE lpDevice, WORD wFlags )
{
	if(!mouse_vxd)
	{
		DIB_EndAccess(lpDevice, wFlags);
	}
	if(wFlags & CURSOREXCLUDE)
	{
		int f = 0;
		if(acc_depth) {acc_depth--; f = acc_depth < 16 && ((acc_fast >> acc_depth) & 1);}
		if(f) VX_fast_end(); else FBHDA_access_end(0);
	}
}


/* GDI calls Enable twice at startup, first to query the GDIINFO structure
 * and then to initialize the video hardware.
 */
UINT WINAPI __loadds Enable( LPVOID lpDevice, UINT style, LPSTR lpDeviceType,
                             LPSTR lpOutputFile, LPVOID lpStuff )
{
    WORD    rc;
    WORD    wPalCnt;

    dbg_printf( "Enable: lpDevice=%WP style=%X bReEnabling=%u wPalettized=%u\n", lpDevice, style, bReEnabling, wPalettized );
    if( !(style & 1) ) {    /* Only test the low bit! */
        LPDIBENGINE     lpEng = lpDevice;
        LPBITMAPINFO    lpInfo;
        WORD            wFlags;

        /* Initialize the PDEVICE. */
        lpDriverPDevice = lpDevice;
        rc = PhysicalEnable();
        if( !rc && bReEnabling && wPhysUntouched ) {
            /* .900 (CRITIQUE_R17A_897 R10-378): a refusal that left the old mode up whole (IsModeOK, or the VxD's FB_VX_MODE_KEPT): the desktop's
             * driver state stays as it is (no PhysicalDisable, no BUSY, wEnabled kept); ReEnable puts its variables back without a second set */
            dbg_printf( "Enable: the mode refused, the old one kept\n" );
            return( 0 );
        }
        if( !rc ) {
            dbg_printf( "Enable: PhysicalEnable failed!\n" );
            wEnabled=0;
            lpEng->deFlags |= BUSY;
            PhysicalDisable();
            return( 0 );
        }
        if( !bReEnabling ) {
            int_2Fh( STOP_IO_TRAP );
        }

        /* Pass down to the DIB engine. */
        DIB_Enable( lpDevice, style, lpDeviceType, lpOutputFile, lpStuff );

        if( wPalettized )
            DIB_SetPaletteTranslateExt( NULL, lpDriverPDevice );

        dbg_printf( "Enable: wBpp=%u wDpi=%u wScreenX=%u wScreenY=%u wDIBPdevSize=%x\n",
                    wBpp, wDpi, wScreenX, wScreenY, wDIBPdevSize );

        /* Fill out the bitmap header. */
        /// @todo Does wDIBPdevSize have to equal sizeof(DIBENGINE)?
        lpInfo = (LPVOID)((LPBYTE)lpDevice + wDIBPdevSize);
        _fmemset( &lpInfo->bmiHeader, 0, sizeof( lpInfo->bmiHeader ) );
        lpInfo->bmiHeader.biSize     = sizeof( lpInfo->bmiHeader );
        lpInfo->bmiHeader.biWidth    = wScreenX;
        lpInfo->bmiHeader.biHeight   = wScreenY;
        lpInfo->bmiHeader.biPlanes   = 1;
        lpInfo->bmiHeader.biBitCount = wBpp;

        /* Set up the color table for non-direct color modes. */
        if( wBpp <= 8 ) {
            DIBColorEntry FAR   *lpDefaultClr;
            /* .900 (CRITIQUE_R17A_897 R10-376): a depth change into 8 bpp (ReEnable, since .891's R10-322) had no table to keep: the area was
             * never filled at 16 or 32 bpp and the DAC was loaded from it (a black or garbage desktop until a palette was realized). The default
             * colours are written at the first Enable and whenever no table is current; an 8 -> 8 size change keeps the palette */
            const int init_pal = !bReEnabling || !lpColorTable;

            switch( wBpp ) {
            case 8:
                lpDefaultClr = DIB8ColorTable1;
                wPalCnt = sizeof( DIB8ColorTable1 );
                break;
            case 4:
                lpDefaultClr = DIB4ColorTable;
                wPalCnt = sizeof( DIB4ColorTable );
                break;
            case 1:
            default:
                lpDefaultClr = DIB1ColorTable;
                wPalCnt = sizeof( DIB1ColorTable );
                break;
            }
            lpColorTable = &lpInfo->bmiColors;

            if( init_pal ) {
                _fmemcpy( lpColorTable, lpDefaultClr, wPalCnt );
                /* For 8bpp, fix up the rest of the palette. */
                if( wBpp == 8 ) {
                    int     i;

                    /* The entries at index 10 to 245 are all the same. */
                    for( i = 10; i < 246; ++i )
                        lpColorTable[i] = DIB8ColorTable2[0];

                    _fmemcpy( &lpColorTable[246], DIB8ColorTable3, sizeof( DIB8ColorTable3 ) );
                }
            }
        }
        else lpColorTable = NULL; /* .900 (R10-376): no colour table at 16 and 32 bpp (a SetPalette there wrote the DAC, the gamma ramp) */

        wFlags = wPDeviceFlags;
        if( wPalettized )
            wFlags |= PALETTIZED;
				/* JH: It looks like CreateDIBPDevice is not needed and you have to only
				 *     fill the LPDIBENGINE structure.
				 */
        lpEng->deType         = TYPE_DIBENG;
        lpEng->deFlags        = wFlags;
        lpEng->deWidth        = wScreenX;
        lpEng->deHeight       = wScreenY;
        lpEng->deWidthBytes   = hda->pitch;
        lpEng->deDeltaScan    = hda->pitch;
        lpEng->dePlanes       = 1;
      	lpEng->deBitsPixel    = (wBpp + 7) & 0xFFF8; // must be multiple of 8
        lpEng->deReserved1    = 0;
        lpEng->delpPDevice    = 0;
        lpEng->deBitsOffset   = hda->surface;
        lpEng->deBitsSelector = ((DWORD)hda->vram_pm16) >> 16;
        lpEng->deBitmapInfo   = lpInfo;
        lpEng->deVersion      = 0x400;
        lpEng->deBeginAccess  = BeginAccess_VXD;
        lpEng->deEndAccess    = EndAccess_VXD;
        /* Program the DAC in non-direct color modes. */
        if( wBpp <= 8 ) {
            switch( wBpp ) {
            case 8:
                wPalCnt = 256;
                break;
            case 4:
                wPalCnt = 16;
                break;
            case 1:
            default:
                wPalCnt = 2;
                break;
            }
            SetRAMDAC_far( 0, wPalCnt, lpColorTable );
        }

        if( !bReEnabling ) {
            if(!HookInt2Fh()) {
                /* v10.330 (review #181): the I/O trapping stopped above is started again, in Disable's order (START_IO_TRAP, PhysicalDisable,
                 * VDD_DRIVER_UNREGISTER); it stayed stopped after this failure */
                wEnabled = 0;
                int_2Fh( START_IO_TRAP );
                PhysicalDisable();
                CallVDD(VDD_DRIVER_UNREGISTER);
                lpEng->deFlags |= BUSY;
                return 0;
            }
        }
        
        wEnabled = 1;
        /* Bind the DIB busy/enabled words for VxD-wide fault fencing. */
        if(VX_accel_bind(&lpEng->deFlags, &wEnabled)==VX2D_LOST) {
            /* .729 (review of .723, #2): rolled back as the HookInt2Fh failure above and Disable do: it returned 0 with INT 2Fh hooked,
             * wEnabled 1 and the VDD still registered */
            wEnabled = 0;
            VX_accel_bind(NULL, NULL);
            if( !bReEnabling ) int_2Fh( START_IO_TRAP ); /* E776 (outside audit, DRV-9): only the trap this call stopped (a re-enable stops none, and its second try never stops it again: the trap stayed on) */
            PhysicalDisable();
            CallVDD(VDD_DRIVER_UNREGISTER);
            if( !bReEnabling ) UnhookInt2Fh();
            lpEng->deFlags |= BUSY;
            return 0;
        }
        DDCreateDriverObject(1); /* .900H (CRITIQUE_R18A R10-444): after the engine bind that can still fail (it published the new mode's
                                  * primary, heap and callbacks to DirectDraw before, then the display was disabled under it) */
        /* .582 (VX800 board, VX2GDI at 640x480x32: none of the host paths ran): the bind makes the VxD forget where this copy of the
         * ACCEL_HOST mask is until the next request carries its address, and a copy left at 0 (a test tool's "all off") makes no
         * request, so it stayed 0 for good. Every bind starts the copy with all classes on: the first request of any class is
         * answered with the live mask (the VxD checks its own before drawing). */
        {extern WORD vx_host_mask; vx_host_mask = 63;}
        {extern DWORD vx_dib_mask; vx_dib_mask = 0x000FFUL;} /* .900L: the eight paths (VXL_ALL; S225, S226 hard-coded, T900J) */ /* .900I: 0x018FF */ /* .900H: S225 - S231 0x800 - 0x20000 (0x700 free) */ /* .899: S146's 0x100 gone (fixed on); .900: S160 - S162 0x100, 0x200, 0x400 (VXL_ALL) */ /* .804: every GDI path of dibcall.c on again (VXH_DIBCTL is a test switch: a tool that ended with paths off) */
        
        return( 1 );
    } else {
        /* Fill out GDIINFO for GDI. */
        LPGDIINFO   lpInfo = lpDevice;
        _fmemset(lpInfo, 0, sizeof(GDIINFO));

        /* Start with passing down to the DIB engine. It will set dpCurves through dpStyleLen. */
        DIB_Enable( lpDevice, style, lpDeviceType, lpOutputFile, lpStuff );

        /* Fill out some static data. Note that some fields are set by the DIB Engine
         * and we don't touch them (curves, lines, polygons etc.).
         */
        lpInfo->dpVersion    = DRV_VERSION;
        lpInfo->dpTechnology = DT_RASDISPLAY;
        lpInfo->dpHorzSize   = DISPLAY_HORZ_MM;
        lpInfo->dpVertSize   = DISPLAY_VERT_MM;
        lpInfo->dpPlanes     = 1;
        //lpInfo->dpCapsFE     = 0;
        lpInfo->dpNumFonts   = 0;

        /* Now set the fields that depend on current mode. */
        lpInfo->dpHorzRes = wScrX;
        lpInfo->dpVertRes = wScrY;

        lpInfo->dpMLoWin.xcoord = DISPLAY_HORZ_MM * 10;
        lpInfo->dpMLoWin.ycoord = DISPLAY_VERT_MM * 10;
        lpInfo->dpMLoVpt.xcoord = wScrX;
        lpInfo->dpMLoVpt.ycoord = -wScrY;

        lpInfo->dpMHiWin.xcoord = DISPLAY_HORZ_MM * 100;
        lpInfo->dpMHiWin.ycoord = DISPLAY_VERT_MM * 100;
        lpInfo->dpMHiVpt.xcoord = wScrX;
        lpInfo->dpMHiVpt.ycoord = -wScrY;

        /* .888 (CRITIQUE_R15A_887 R10-282): the English and twip modes from the same 208 x 156 mm as the metric ones, each axis its own
         * (8.189 x 6.142 inches: 819 x 614 hundredths, 8189 x 6142 thousandths, 11792 x 8844 twips); they were about 2.5 times too large */
        lpInfo->dpELoWin.xcoord = 819;
        lpInfo->dpELoWin.ycoord = 614;
        lpInfo->dpELoVpt.xcoord = wScrX;
        lpInfo->dpELoVpt.ycoord = -wScrY;

        lpInfo->dpEHiWin.xcoord = 8189;
        lpInfo->dpEHiWin.ycoord = 6142;
        lpInfo->dpEHiVpt.xcoord = wScrX; /* .754 (outside review): x positive, y negative, as every other mapping mode here */
        lpInfo->dpEHiVpt.ycoord = -wScrY;

        lpInfo->dpTwpWin.xcoord = 11792; /* .888 (fresh review): 208 mm is 8.18898 in, x 1440 = 11792.1 (the critique gave 11791) */
        lpInfo->dpTwpWin.ycoord = 8844;
        lpInfo->dpTwpVpt.xcoord = wScrX;
        lpInfo->dpTwpVpt.ycoord = -wScrY;

        /* Update more GDIINFO bits. */
        lpInfo->dpLogPixelsX = wDpi;
        lpInfo->dpLogPixelsY = wDpi;
       	lpInfo->dpBitsPixel  = (wBpp + 7) & 0xFFF8; // must be multiple of 8
        lpInfo->dpDCManage   = DC_IgnoreDFNP;
        /* In theory we should set the C1_SLOW_CARD flag since this driver is unaccelerated.
         * This flag disables certain visual effects like "embossed" disabled text or animations.
         * Realistically, software rendering in a VM on a modern system is going to be a lot
         * faster than most mid-1990s graphics cards.
         */
        lpInfo->dpCaps1 |= C1_COLORCURSOR | C1_REINIT_ABLE | C1_BYTE_PACKED | C1_GLYPH_INDEX; /* | C1_SLOW_CARD */;
        if( wBpp > 8 ) lpInfo->dpCaps1 |= C1_GAMMA_RAMP; /* .900H (CRITIQUE_R18A R10-442): no gamma at 8 bits (nothing applies it; DirectDraw's caps leave it out too) */
        lpInfo->dpText |= TC_CP_STROKE | TC_RA_ABLE;


        /* Grab the DIB Engine PDevice size before we add to it. */
        wDIBPdevSize = lpInfo->dpDEVICEsize;
        dbg_printf( "Enable: wDIBPdevSize=%X wScrX=%u wScrY=%u wBpp=%u wDpi=%u wScreenX=%u wScreenY=%u\n",
                    wDIBPdevSize, wScrX, wScrY, wBpp, wDpi, wScreenX, wScreenY );

        lpInfo->dpNumBrushes = -1;  /* Too many to count, always the same.. */

        if( wBpp == 8 ) {
            if( wPalettized ) {
                lpInfo->dpNumPens     = 16;     /* Pens realized by driver. */
                lpInfo->dpNumColors   = 20;     /* Colors in color table. */
                lpInfo->dpNumPalReg   = 256;
                lpInfo->dpPalReserved = 20;
                lpInfo->dpColorRes    = 18;
                lpInfo->dpRaster     |= RC_DIBTODEV + RC_PALETTE + RC_SAVEBITMAP;
            } /* .880 (R10-104): the non-palettized 8 bpp form gone (wPalettized is always set at 8 bpp) */
        } else if( wBpp > 8 ) {
            lpInfo->dpNumPens     = -1;     /* Pens realized by driver. */
            lpInfo->dpNumColors   = -1;     /* Colors in color table. */
            lpInfo->dpNumPalReg   = 0;
            lpInfo->dpPalReserved = 0;
            lpInfo->dpColorRes    = 0;
            lpInfo->dpRaster     |= RC_DIBTODEV | RC_SAVEBITMAP; /* v10.124: SaveScreenBitmap through the engine */
        } else if( wBpp < 8 ) {
            WORD    wCount;

            wCount = 1 << wBpp; /* 2 or 4 for 2 or 16 bpp. */
            lpInfo->dpNumPens     = wCount; /* Pens realized by driver. */
            lpInfo->dpNumColors   = wCount; /* Colors in color table. */
            lpInfo->dpNumPalReg   = 0;
            lpInfo->dpPalReserved = 0;
            lpInfo->dpColorRes    = 0;
            lpInfo->dpRaster     |= RC_DIBTODEV;
        }
        /* .891 (CRITIQUE_890B R10-322): the PDEVICE's size the largest any depth needs (the 8-bit palette's 256 entries; under 8 bpp it was
         * 8 + 4 * 16 at most), whatever the depth now: GDI allocates it once, at the boot depth, and ReEnable changes depth in it */
        lpInfo->dpDEVICEsize += sizeof( BITMAPINFOHEADER ) + 256 * 4;
        
        /* apply changes */
        //DIB_Enable( lpInfo, 1, NULL, NULL, NULL );
        
        dbg_printf( "sizeof(GDIINFO)=%d (%X), dpDEVICEsize=%X\n", sizeof( GDIINFO ), sizeof( GDIINFO ), lpInfo->dpDEVICEsize );
        
        return( sizeof( GDIINFO ) );
    }
}


/* The ReEnable function is called to dynamically change resolution.
 * It must query the new display mode settings and then call Enable.
 * NB: Windows 9x will not dynamically change the color depth, only
 * resolution. Documented in MS KB Article Q127139.
 */
UINT WINAPI __loadds ReEnable( LPVOID lpDevice, LPGDIINFO lpInfo )
{
    WORD    wLastValidBpp  = wBpp;
    WORD    wLastValidX    = wScreenX;
    WORD    wLastValidY    = wScreenY;
    WORD    wLastDpi = wDpi, wLastFreqMin = wFreqMin, wLastFreqMax = wFreqMax, wLastPalettized = wPalettized; /* v10.330 (review #79) */
    WORD    rc;

    dbg_printf( "ReEnable: lpDevice=%WP lpInfo=%WP wScreenX=%u wScreenY=%u\n", lpDevice, lpInfo, wScreenX, wScreenY );

    /* Figure out the new mode. */
    {extern int wLowresOK; wLowresOK++; ReadDisplayConfig(); wLowresOK--;} /* .900B (R10-418): a mode change may be to a DirectDraw-only low-resolution size */
    dbg_printf( "ReEnable: wScreenX=%u wScreenY=%u wBpp=%u\n", wScreenX, wScreenY, wBpp );

    /* .891 (CRITIQUE_890B R10-322): R10-283a's refusal of another colour depth here is gone. Windows 98 changes depth on the fly through
     * ReEnable (ChangeDisplaySettings, DirectDraw's SetDisplayMode), so refusing it stopped every full-screen program whose depth differs
     * from the desktop's. Its worry (an 8-bit palette written past a PDEVICE GDI allocated at a true-colour size) is met by Enable's
     * GDIINFO: dpDEVICEsize is the largest any depth needs, whatever the depth. */

    /* Let Enable know it doesn't need to do everything. */
    bReEnabling = 1;

    /* Don't let the cursor mess with things. */
    DIB_BeginAccess( lpDevice, 0, 0, wScreenX - 1, wScreenY - 1, CURSOREXCLUDE );

    /* Create a new PDevice and set the new mode. Returns zero on failure. */
    rc = Enable( lpDevice, 0, NULL, NULL, NULL );

    /* Drawing the cursor is safe again. */
    DIB_EndAccess( lpDevice, CURSOREXCLUDE );

    if( rc ) {
        /* Enable succeeded, fill out GDIINFO. */
        Enable( lpInfo, 1, NULL, NULL, NULL );
        rc = 1;
    } else {
        dbg_printf( "ReEnable: Enable failed!\n" );
        /* Couldn't set new mode. Try to get the old one back. */
        wScreenX = wLastValidX;
        wScreenY = wLastValidY;
        wScrX = wLastValidX;
        wScrY = wLastValidY;
        wBpp     = wLastValidBpp;
        /* v10.330 (review #79): the rest of what ReadDisplayConfig set back too (the old mode came back with the rejected one's DPI and
         * refresh range) */
        wDpi = wLastDpi; wFreqMin = wLastFreqMin; wFreqMax = wLastFreqMax; wPalettized = wLastPalettized;

        /* .900 (R10-378): the old mode is still up and the driver's state whole: no second Enable (it set the mode again from the BIOS).
         * .900A (R10-384): repainted, as after the second Enable (a mode the VxD set again whole was cleared by the BIOS's set) */
        if(wPhysUntouched) {if(RepaintFunc) RepaintFunc();}
        else if(Enable( lpDevice, 0, NULL, NULL, NULL )) {
            /* Request a repaint only after the old mode was restored. */
            if(RepaintFunc) RepaintFunc();
        }
        rc = 0;
    }

    bReEnabling = 0;
    return( rc );
}

void int_10h( unsigned ax );
#pragma aux int_10h =   \
    "int    10h"        \
    parm [ax];

/* Disable graphics and go back to a text mode. */
UINT WINAPI __loadds Disable( LPVOID lpDevice )
{
    LPDIBENGINE lpEng = lpDevice;

    dbg_printf( "Disable: lpDevice=%WP\n", lpDevice );

    /* Start disabling and mark the PDevice busy. */
    wEnabled = 0;
    VX_accel_bind(NULL, NULL);
    lpEng->deFlags |= BUSY; /// @todo Does this need to be a locked op?

    /* Re-enable I/O trapping before we start setting a standard VGA mode. */
    int_2Fh( START_IO_TRAP );
    
    /* Disable device if needed */
    PhysicalDisable();

    /* Tell VDD we're going away. */
    CallVDD( VDD_DRIVER_UNREGISTER );

    /* Set standard 80x25 text mode using the BIOS. */
    int_10h( 3 );

    /* And unhook INT 2F. */
    UnhookInt2Fh();

    return( 1 );
}
