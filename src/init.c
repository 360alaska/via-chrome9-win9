/*****************************************************************************

Copyright (c) 2022  Michal Necasek
              2023  Philip Kelley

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

/* Display driver module initialization. */

#include "winhack.h"
#include <gdidefs.h>
#include <dibeng.h>
#include <minivdd.h>
#include "minidrv.h"
#include <configmg.h>
#include <string.h> /* .880 (R10-105): _fmemset */

#include "pm16_calls.h"
#include "3d_accel.h"

/* GlobalSmartPageLock is a semi-undocumented function. Not officially
 * documented but described in KB Article Q180586. */
/* Microsoft KB 180586 documents no return value for this API. */
VOID WINAPI GlobalSmartPageLock( HGLOBAL hglb );

WORD    wScrX       = 640;  /* Current X resolution. */
WORD    wScrY       = 480;  /* Current Y resolution. */
WORD    wDpi        = 96;   /* Current DPI setting. */
WORD    wBpp        = 16;   /* Initial supported color depth. */
WORD    wPalettized = 0;    /* Non-zero if palettized. */
WORD    wFreqMin    = 0;    /* Frame refresh rate (Hz) */
WORD    wFreqMax    = 0;

WORD    OurVMHandle   = 0;  /* The current VM's ID. */
DWORD   VDDEntryPoint = 0;  /* The VDD entry point. */

/* On Entry:
 * EAX    = Function code (VDD_GET_DISPLAY_CONFIG)
 * EBX    = This VM's handle
 * ECX    = Size of DISPLAYINFO structure
 * EDX    = Zero to tell VDD to try virtualizing
 * ES:EDI = Pointer to DISPLAYINFO structure to be
 *          filled
 *
 * On Return:
 * EAX    = Return code (0 = succeess, -1 = failed)
 */
extern DWORD CallVDDGetDispConf( WORD Function, WORD wDInfSize, LPVOID pDInf );
#pragma aux CallVDDGetDispConf =    \
    ".386"                          \
    "movzx  eax, ax"                \
    "movzx  ecx, cx"                \
    "movzx  ebx, OurVMHandle"       \
    "movzx  edi, di"                \
    "xor    edx, edx"               \
    "call   dword ptr VDDEntryPoint"\
    "mov    edx, eax"               \
    "shr    edx, 16"                \
    parm [ax] [cx] [es di] modify [bx cx si di es]; /* .885 (CRITIQUE_884 R10-222): what the Main VDD's entry may change, as CallVDDRegister (.836) */
/* phkelley:               ^^^^^^^^^^^
 * This was a bug in the upstream driver where bx was being trashed.
 * v10.330 (review #81): EDX = 0 before the call, as the entry's contract above says (it held whatever the caller left; DX:AX is the
 * result, written after the call).
 */

#pragma code_seg( _INIT )

/* Read the display settings from SYSTEM.INI or Registry.
 */
void ReadDisplayConfig( void )
{
    WORD        wX, wY;
    UINT        bIgnoreRegistry;
    MODEDESC    mode;

    /* Get the DPI, default to 96. */
    wDpi = GetPrivateProfileInt( "display", "dpi", 96, "system.ini" );
    if( wDpi < 48 || wDpi > 480 ) wDpi = 96; /* .888 (CRITIQUE_R15A_887 R10-283c): dpi=0 in SYSTEM.INI with none in the registry gave GDI 0 pixels an
                                             * inch; .900 (CRITIQUE_R17A_897 R10-382): above 32767 GDIINFO's signed dpLogPixels went negative: 48 - 480 kept */

    /* Get X and Y resolution. */
    wX = GetPrivateProfileInt( "display", "x_resolution", wScrX, "system.ini" );
    wY = GetPrivateProfileInt( "display", "y_resolution", wScrY, "system.ini" );
    wScrX=wX;
    wScrY=wY;

    /* Get the bits per pixel. */
    wBpp = GetPrivateProfileInt( "display", "bpp", wBpp, "system.ini" );

    /* Get refresh rate */
    wFreqMin = 0;
    wFreqMax = GetPrivateProfileInt( "display", "refreshRate", 0, "system.ini" );
    if(wFreqMax >= 0x8000) /* negative */
    {
    	wFreqMax = 0;
    }
    if(wFreqMax > 0)
    {
    	wFreqMin = wFreqMax-1;
    }

    dbg_printf( "SYSTEM.INI: %ux%u %ubpp %udpi\n", wX, wY, wBpp, wDpi );

    bIgnoreRegistry = GetPrivateProfileInt( "display", "IgnoreRegistry", 0, "system.ini" );

    if( !bIgnoreRegistry ) {
        DISPLAYINFO DispInfo;
        DWORD       dwRc;

        _fmemset( &DispInfo, 0, sizeof( DispInfo ) ); /* .880 (CRITIQUE_R12_878 R10-105): nothing left over from the stack */
        dwRc = CallVDDGetDispConf( VDD_GET_DISPLAY_CONFIG, sizeof( DispInfo ), &DispInfo );
        /* .880 (R10-105): stale data (RETURNED_DATA_IS_STALE) is not used: SYSTEM.INI's values stay */
        if( (dwRc != VDD_GET_DISPLAY_CONFIG) && !dwRc && !(DispInfo.diInfoFlags & RETURNED_DATA_IS_STALE) ) {
            /* Call succeeded, use the data. */
            if(!(DispInfo.diInfoFlags & REGISTRY_RESOLUTION_NOT_VALID)) {
                wScrX = DispInfo.diXRes;
                wScrY = DispInfo.diYRes;
            }
            if(!(DispInfo.diInfoFlags & REGISTRY_BPP_NOT_VALID))
                wBpp = DispInfo.diBpp;

            dbg_printf( "Registry: %ux%u %ubpp %udpi\n", DispInfo.diXRes, DispInfo.diYRes, DispInfo.diBpp, DispInfo.diDPI );
            
            if((DispInfo.diInfoFlags & (MONITOR_INFO_NOT_VALID | MONITOR_INFO_DISABLED_BY_USER | MONITOR_DEVNODE_NOT_ACTIVE)) == 0) /* .880 (R10-105): and the monitor's devnode active */
            {
            	if((DispInfo.diInfoFlags & REFRESH_RATE_MAX_ONLY) != 0)
            	{
            		wFreqMax = DispInfo.diRefreshRateMax;
            		wFreqMin = wFreqMax > 0 ? wFreqMax-1 : 0; /* v10.330 (review #137): a maximum of 0 (the default rate) clears the minimum system.ini gave */
            	}
            	else
            	{
            		wFreqMax = DispInfo.diRefreshRateMax;
            		wFreqMin = DispInfo.diRefreshRateMin;
            	}
            }

            /* DPI might not be set, careful. .880 (R10-105): nor valid (REGISTRY_DPI_NOT_VALID) */
            if( DispInfo.diDPI && !(DispInfo.diInfoFlags & REGISTRY_DPI_NOT_VALID) )
                wDpi = DispInfo.diDPI;
                if( wDpi < 48 || wDpi > 480 ) wDpi = 96; /* .900 (R10-382): the VDD's as SYSTEM.INI's */
        } else {
            dbg_printf( "VDD_GET_DISPLAY_CONFIG failed, dwRc=%lX\n",dwRc );
        }
    }

    mode.xRes = wScrX;
    mode.yRes = wScrY;
    mode.bpp  = wBpp;
    
    dbg_printf( "Entry: %ux%u\n", wScrX, wScrY);

    if( !FixModeInfo( &mode ) ) {
        /* Values were changed. */
        wScrX = mode.xRes;
        wScrY = mode.yRes;
        wBpp  = mode.bpp;
    }
    
    dbg_printf( "After fix: %ux%u %u bpp\n", wScrX, wScrY, wBpp);

    /* .880 (CRITIQUE_R12_878 R10-104): 8 bpp is always palettized (as every Windows 98 driver); SYSTEM.INI's palettized=0 is gone (it left
     * entries 10-245 black: no fixed 256-colour table behind it) */
    wPalettized = ( wBpp == 8 );
}

#define VDD_ID      10  /* Virtual Display Driver ID. */
#define CONFIGMG_ID 51  /* Configuration Manager Driver ID. */

/* Get Device API Entry Point. .888 (CRITIQUE_R15B_888 R10-288): ES:DI cleared first: with no VxD answering, INT 2Fh 1684h leaves them
 * as they were, read as an entry point (0 is "none"). */
void __far *int_2F_GetEP( unsigned ax, unsigned bx );
#pragma aux int_2F_GetEP =  \
    "xor    di,di"          \
    "mov    es,di"          \
    "int    2Fh"            \
    parm [ax] [bx] value [es di] modify [es di];

/* Get "magic number" (current Virtual Machine ID) for VDD calls. */
WORD int_2F_GetVMID( unsigned ax );
#pragma aux int_2F_GetVMID =    \
    "int    2Fh"                \
    parm [ax] value [bx];

/* Read CS directly. The based-pointer idiom creates a phantom FAR_DATA
 * segment with Open Watcom 2.0, leaving an invalid NE segment relocation. */
WORD GetCodeSelector(void);
#pragma aux GetCodeSelector = "mov ax,cs" value [ax] modify exact [ax];

/* This is a standard DLL entry point. Note that DS is already set
 * to point to this DLL's data segment on entry.
 */

#pragma aux DriverInit parm [cx] [di] [es si]

UINT FAR DriverInit( UINT cbHeap, UINT hModule, LPSTR lpCmdLine )
{
    dbg_printf( "DriverInit: ENTER\n" );

    /* Lock the code segment. */
    GlobalSmartPageLock( GetCodeSelector() );
    { extern WORD FAR vx_text_selector(void); GlobalSmartPageLock( vx_text_selector() ); } /* .728: and _TEXT (interrupt-time code: the cursor, the screen-switch hook) */

    /* Query the entry point of the Virtual Display Device. */
    VDDEntryPoint = (DWORD)int_2F_GetEP( 0x1684, VDD_ID );
    if(!VDDEntryPoint) return 0;

    /* Obtain the "magic number" needed for VDD calls. */
    OurVMHandle = int_2F_GetVMID( 0x1683 );

    dbg_printf( "DriverInit: VDDEntryPoint=%WP, OurVMHandle=%x\n", VDDEntryPoint, OurVMHandle );
    
    /* Read the display configuration before doing anything else. */
    ReadDisplayConfig();

		/* connect to 32bit RING-0 driver */
		if(!VXD_VM_connect())
		{
			dbg_printf("VXD connect failure!\n");
			return 0;
		}
		
		dbg_printf("VXD connect success!\n");
		FBHDA_setup(&hda, &hda_linear);
		
		if(hda == NULL)
		{
			dbg_printf("DriverInit: failed to get FBHDA!\n");
			return 0;
		}

		mouse_buffer(&mouse_buf);
		if(mouse_buf != NULL)
		{
			dbg_printf("VXD mouse ON\n");
			mouse_vxd = TRUE;
		}
		
    return( 1 );    /* Success. */
}
