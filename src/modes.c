/*****************************************************************************

Copyright (c) 2022  Michal Necasek
              2023  Philip Kelley
              2023-2024 Jaroslav Hensl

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

/* Display driver mode management. */


#include "winhack.h"
#include <gdidefs.h>
#include <dibeng.h>
#include <valmode.h>
#include <minivdd.h>

#include "minidrv.h"
#include "boxv.h"

#include "3d_accel.h"

#include "drvlib.h"
#include "dpmi.h"

#include <string.h> /* _fmemset */
#include <stdlib.h> /* abs */

WORD wScreenX       = 0;
WORD wScreenY       = 0;
WORD BitBltDevProc  = 0;
WORD wPDeviceFlags  = 0;

/* FBHDA structure pointers */
FBHDA_t __far * hda = NULL;
DWORD hda_linear = 0;

 WORD    wScreenPitchBytes = 0;  /* Current scanline pitch. */

/* On Entry:
 * EAX   = Function code (VDD_DRIVER_REGISTER)
 * EBX   = This VM's handle
 * ECX   = Size of all visible scanlines in bytes
 * EDX   = Zero to tell VDD to try virtualizing
 * ES:DI = Pointer to function called when switching
 *         back from fullscreen.
 *
 * On Return:
 * EAX   = Amount of video memory used by VDD in bytes,
 *         or function code if VDD call failed.
 */
WORD wVDDRegFails; /* .885 (R10-224b): VDD_DRIVER_REGISTER calls the VDD refused */
extern DWORD CallVDDRegister( WORD Function, WORD wPitch, WORD wHeight, void _far *fRHR );
#pragma aux CallVDDRegister =       \
    ".386"                          \
    "movzx  eax, ax"                \
    "movzx  edx, dx"                \
    "mul    edx"                    \
    "mov    ecx, eax"               \
    "movzx  eax, bx"                \
    "movzx  ebx, OurVMHandle"       \
    "xor    edx, edx"               \
    "call   dword ptr VDDEntryPoint"\
    "mov    edx, eax"               \
    "shr    edx, 16"                \
    parm [bx] [ax] [dx] [es di]     \
    value [dx ax]                   \
    modify [bx cx si di es]; /* .836 (advisor, HANDOFF_827): the burst writes BX and CX and the VDD's entry may change SI, DI and ES; Watcom was told none of them */


#pragma code_seg( _INIT );

/* .900B (R10-418): the DirectDraw-only low-resolution sizes (the VxD shows them enlarged on the BIOS's 640x480, 800x600 or 1024x768: vxd_vesa.c VX_lowres_scale) */
int wLowresOK;
static int IsLowres( WORD x, WORD y )
{
    return (x == 320 && (y == 200 || y == 240)) || (x == 400 && y == 300) || (x == 512 && y == 384) || (x == 640 && y == 400);
}

/* Take a mode descriptor and change it to be a valid
 * mode if it isn't already. Return zero if mode needed
 * fixing (wasn't valid).
 */
WORD FixModeInfo( LPMODEDESC lpMode )
{
    WORD    rc = 1; /* Assume valid mode. */

    /* First validate bits per pixel. */
    switch( lpMode->bpp ) {
    case 8:
    case 15:
    case 16:
    case 24:
    case 32:
        break;
    default:
        lpMode->bpp = 8;    /* Default to 8 bpp. */
        rc = 0;             /* Mode wasn't valid. */
    }

    /* Validate mode. If resolution is under 640x480 in
     * either direction, force 640x480.
     * .900B (R10-418): the DirectDraw-only low-resolution sizes pass while wLowresOK is set (ValidateMode and PhysicalEnable through
     * IsModeOK, and ReEnable's ReadDisplayConfig: ChangeDisplaySettings, DirectDraw's SetDisplayMode); the boot's ReadDisplayConfig keeps
     * the floor, so the desktop never comes up in one.
     */
    if( (lpMode->xRes < 640 || lpMode->yRes < 480) && !(wLowresOK && IsLowres( lpMode->xRes, lpMode->yRes )) )
    {
        lpMode->xRes = 640; /* Force 640x480. */
        lpMode->yRes = 480;
        rc = 0;             /* Mode wasn't valid. */
    }

    return( rc );
}


/* Return non-zero if given mode is supported. */
static int IsModeOK( WORD wXRes, WORD wYRes, WORD wBpp )
{
    MODEDESC    mode;
    WORD        ok;

    mode.bpp  = wBpp;
    mode.xRes = wXRes;
    mode.yRes = wYRes;

    /* If mode needed fixing, it's not valid. .900B (R10-418): a low-resolution size is valid here (the VxD answers whether it can be set) */
    wLowresOK++; ok = FixModeInfo( &mode ); wLowresOK--;
    if( !ok )
        return( 0 );



		if(!VESA_validmode(wXRes, wYRes, wBpp))
		{
			return 0;
		}

    return( 1 );
}


/* Clear the visible screen by setting it to all black (zeros).
 * JH: off-screen region to the right is not affected
 */
static void ClearVisibleScreen( void )
{
	FBHDA_clean();
}

/* Set the currently configured mode (wXRes/wYRes) in hardware.
 * If bFullSet is non-zero, then also reinitialize globals.
 * When re-establishing a previously set mode (e.g. coming
 * back from fullscreen), bFullSet will be zero.
 * NB: BPP won't change at runtime.
 */
static int SetDisplayMode( WORD wXRes, WORD wYRes, int bFullSet )
{
    dbg_printf( "SetDisplayMode: wXRes=%u wYRes=%u\n", wXRes, wYRes );

    /* Inform the VDD that the mode is about to change. */
    CallVDD( VDD_PRE_MODE_CHANGE );



		hda->flags &= ~FB_VX_MODE_KEPT;
		if(!VESA_setmode(wXRes, wYRes, wBpp, wFreqMin, wFreqMax))
		{
            CallVDD( VDD_POST_MODE_CHANGE );
            if( !(hda->flags & FB_VX_MODE_KEPT) ) VESA_HIRES_disable(); /* .885 (review of R10-201): a refusal with the mode before set again whole keeps the desktop's driver state */
			return 0;
		}

    if( bFullSet ) {
        wScreenX = hda->width;
        wScreenY = hda->height;
        wScreenPitchBytes = hda->pitch;

        BitBltDevProc     = NULL;       /* No acceleration implemented. */

        wPDeviceFlags     = MINIDRIVER | VRAM; /* .885 (CRITIQUE_884 U105): OFFSCREEN dropped, a false claim inherited from VMDisp9x (nothing here or in
                                                * DIBENG uses offscreen regions; the HAL owns the memory past the screen). Board check: desktop and GDI */
        if( wBpp == 16 ) {
            wPDeviceFlags |= FIVE6FIVE; /* Needed for 16bpp modes. */
        }

        /* Offscreen regions could be calculated here. We do not use those. */
    }
    CallVDD( VDD_POST_MODE_CHANGE );
    return( 1 );
}


/* Forward declaration. */
void __far RestoreDesktopMode( void );

/* .900 (CRITIQUE_R17A_897 R10-378): 1 when PhysicalEnable's failure touched nothing: IsModeOK refused, or the VxD refused the mode and set the
 * one before again whole (FB_VX_MODE_KEPT). Enable then returns without tearing the desktop down, and ReEnable without a second mode set */
int wPhysUntouched;
/* .900A (CRITIQUE_R17B_897 R10-384): the VxD refused the mode and set the one before again whole (the mode on the screen is the desktop's):
 * every caller of SetDisplayMode treats it as the hardware untouched */
static int mode_kept( void ) {return (hda->flags & FB_VX_MODE_KEPT) != 0;}

int PhysicalEnable( void )
{
    DWORD   dwRegRet;
    
    wPhysUntouched = 0;
    dbg_printf("PhysicalEnable: continue with %ux%u\n", wScrX, wScrY);
    if( !IsModeOK( wScrX, wScrY, wBpp ) ) {
        /* Can't find mode, oopsie. */
        dbg_printf( "PhysicalEnable: Mode not valid! wScrX=%u wScrY=%u wBpp=%u\n", wScrX, wScrY, wBpp );
        wPhysUntouched = 1; /* .900 (R10-378) */
        return( 0 );
    }

    if( !SetDisplayMode( wScrX, wScrY, 1 ) ) {
        /* This is not good. */
        dbg_printf( "PhysicalEnable: SetDisplayMode failed! wScrX=%u wScrY=%u wBpp=%u\n", wScrX, wScrY, wBpp );
        wPhysUntouched = mode_kept(); /* .900 (R10-378): the old mode is up, whole */
        return( 0 );
    }
    
    /* NB: Currently not used. DirectDraw would need the segment base. */
    /* JH: we need it for FIFO (SVGA) or direct FB rendering, but retuned by AllocLinearSelector in one CALL */
    //dwScreenFlatAddr = DPMI_GetSegBase( ScreenSelector );   /* Not expected to fail. */

    dbg_printf( "PhysicalEnable: RestoreDesktopMode is at %WP\n", RestoreDesktopMode );
    dwRegRet = CallVDDRegister( VDD_DRIVER_REGISTER, wScreenPitchBytes, wScreenY, RestoreDesktopMode );
    /* .885 (CRITIQUE_884 R10-224b): not fatal, but counted (it decides whether the VDD calls RestoreDesktopMode) */
    if( dwRegRet == VDD_DRIVER_REGISTER ) wVDDRegFails++; /* .888 (CRITIQUE_R15A_887 R10-281): the VDD answers the function code itself on a failure (it counted every success) */
    


    /* VDD registration may change video state. Check this mode set too. */
    /* .900H (CRITIQUE_R18A R10-441): the first set succeeded, so a refusal here that kept "the mode before" kept the NEW mode, whole (as
     * RestoreDesktopMode takes it): success, not "the old mode untouched" (.900A R10-384 set wPhysUntouched, and ReEnable then put the old
     * size and depth back over the new mode; at boot Enable failed without unregistering the VDD) */
    if(!SetDisplayMode(wScrX,wScrY,0) && !mode_kept()) {
        VESA_HIRES_disable();
        CallVDD(VDD_DRIVER_UNREGISTER);
        return 0;
    }

    /* Let the VDD know that the mode changed. */
    CallVDD( VDD_SAVE_DRIVER_STATE );

    ClearVisibleScreen();

    return( 1 );    /* All good. */
}


/* Check if the requested mode can be set. Return yes, no (with a reason),
 * or maybe.                                                           .
 * Must be exported by name, recommended ordinal 700.
 * NB: Can be called when the driver is not the current display driver.
 */
#pragma aux ValidateMode loadds;    /* __loadds not operational due to prototype in valmode.h */
UINT WINAPI __loadds ValidateMode( DISPVALMODE FAR *lpValMode )
{
    UINT        rc = VALMODE_YES;

    if( !lpValMode ) return( VALMODE_NO_UNKNOWN ); /* E776 (outside audit, DRV-18) */
    //dbg_printf( "ValidateMode: X=%u Y=%u bpp=%u\n", lpValMode->dvmXRes, lpValMode->dvmYRes, lpValMode->dvmBpp );
    do {


            /* Check if we have PCI VESA card */
            if(!VESA_valid())
            {
              rc = VALMODE_NO_WRONGDRV;
              break;
            }

        if( !IsModeOK( lpValMode->dvmXRes, lpValMode->dvmYRes, lpValMode->dvmBpp ) ) {
            rc = VALMODE_NO_UNKNOWN; /* .900H (CRITIQUE_R18A R10-446): was NOMEM for every refusal (Display Properties told the user to free
                                    * memory for a size or depth the driver does not have); the VxD's list does not say which refusals are memory */
        }
    } while( 0 );

    //dbg_printf( "ValidateMode: rc=%u\n", rc );
    return( rc );
}

void PhysicalDisable(void)
{
    VESA_HIRES_disable();
}

#pragma code_seg( _TEXT );

/* Called by the VDD in order to restore the video state when switching back
 * to the system VM. Function is in locked memory (_TEXT segment).
 * NB: Must reload DS, but apparently need not save/restore DS.
 */
#pragma aux RestoreDesktopMode loadds;
void __far RestoreDesktopMode( void )
{
    dbg_printf( "RestoreDesktopMode: %ux%u, wBpp=%u\n", wScreenX, wScreenY, wBpp );

    /* Set the current desktop mode again. */
    if(!lpDriverPDevice) { wEnabled=0; return; }
    if(!SetDisplayMode( wScreenX, wScreenY, 0 ) && !mode_kept()) { /* .900A (CRITIQUE_R17B_897 R10-384): a refusal that set the desktop's mode
        * again whole (its timing check failing where it passed at boot) carries on as a success: the desktop was left dead until the next change */
        lpDriverPDevice->deFlags |= BUSY;
        wEnabled=0;
        VESA_HIRES_disable();
        return;
    }

    /* Reprogram the DAC if relevant. */
    if( wBpp <= 8 ) {
        UINT    wPalCnt;

        switch( wBpp ) {
        case 8:
            wPalCnt = 256;
            break;
        case 4:
            wPalCnt = 16;
            break;
        default:
            wPalCnt = 2;
            break;
        }
        SetRAMDAC_far( 0, wPalCnt, lpColorTable );
    }

    /* Clear the busy flag. Quite important. */
    lpDriverPDevice->deFlags &= ~BUSY;

    /* v10.73: the VDD calls this routine directly when the system VM comes back, and nothing else turned GDI drawing on again afterwards
     * (only SwitchToFgnd did): wEnabled stayed 0 and every GDI call silently went to the DIB engine. Candidate cause of the "GDI acceleration switched off" boot. */
    wEnabled = 1;

    /* Poke the VDD now that everything is restored. */
    CallVDD( VDD_SAVE_DRIVER_STATE );

    ClearVisibleScreen();
}

