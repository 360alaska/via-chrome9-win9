/* Shared context mirror from JHRobotics/vmhal9x.
 * Copyright (c) 2023 Jaroslav Hensl. MIT; see ../../LICENSE.
 * Final invalid field is a fixed DWORD to match both compilation models.
 */
#ifndef __VMDAHAL32_H__INCLUDED__
#define __VMDAHAL32_H__INCLUDED__

#include "3d_accel.h"

#pragma pack(push)
#pragma pack(1)

typedef struct DDHALMODEINFO2
{
    DWORD	dwWidth;		// width (in pixels) of mode
    DWORD	dwHeight;		// height (in pixels) of mode
    LONG	lPitch;			// pitch (in bytes) of mode
    DWORD	dwBPP;			// bits per pixel
    WORD	wFlags;			// flags
    WORD	wRefreshRate;		// refresh rate
    DWORD	dwRBitMask;		// red bit mask
    DWORD	dwGBitMask;		// green bit mask
    DWORD	dwBBitMask;		// blue bit mask
    DWORD	dwAlphaBitMask;		// alpha bit mask
} DDHALMODEINFO2_t;

typedef struct VMDAHALCB32
{
	LPDDHAL_DESTROYDRIVER             DestroyDriver;
	LPDDHAL_CREATESURFACE             CreateSurface;
	LPDDHAL_CANCREATESURFACE          CanCreateSurface;
	LPDDHALSURFCB_DESTROYSURFACE      DestroySurface;
	LPDDHALSURFCB_FLIP                Flip;
	LPDDHALSURFCB_SETCLIPLIST         SetClipList;
	LPDDHALSURFCB_LOCK                Lock;
	LPDDHALSURFCB_UNLOCK              Unlock;
	LPDDHALSURFCB_BLT                 Blt;
	LPDDHALSURFCB_SETCOLORKEY         SetColorKey;
	LPDDHALSURFCB_ADDATTACHEDSURFACE  AddAttachedSurface;
	LPDDHALSURFCB_GETBLTSTATUS        GetBltStatus;
	LPDDHALSURFCB_GETFLIPSTATUS       GetFlipStatus;
	LPDDHALSURFCB_UPDATEOVERLAY       UpdateOverlay;
	LPDDHALSURFCB_SETOVERLAYPOSITION  SetOverlayPosition;
	LPDDHAL_GETDRIVERINFO             GetDriverInfo;
	LPDDHAL_WAITFORVERTICALBLANK      WaitForVerticalBlank;
	LPDDHAL_SETMODE		                SetMode;
	LPDDHAL_SETEXCLUSIVEMODE          SetExclusiveMode;
	LPDDHAL_FLIPTOGDISURFACE          FlipToGDISurface;
	DWORD                             flags;
} VMDAHALCB32_t;

/* .851 (REVIEW_850B 38f): cb32.flags bit of this driver's own (masked out before DirectDraw sees the flags): the display itself can flip
 * (the HAL found display-start flipping verified); SetExclusiveMode is now registered always */
#ifndef VX_CB32_DISPFLIP
#define VX_CB32_DISPFLIP 0x80000000UL
#endif
#define DISP_MODES_MAX 512

typedef struct VMDAHAL_D3DCAPS
{
	DWORD ddscaps;
	DWORD zcaps;
	DWORD caps2;
	DWORD alpha_const;
	DWORD alpha_pixel;
	DWORD alpha_surface;
} VMDAHAL_D3DCAPS_t;

typedef struct VMDAHAL
{
	DWORD dwSize;
	DWORD vramLinear;
	DWORD vramSize;
	
	DWORD dwWidth;
	DWORD dwHeight;
	DWORD dwBpp;
	DWORD dwPitch;
	
  DDPIXELFORMAT ddpf;
  DDHALINFO     ddHALInfo;
  VIDMEM        vidMem[4];
  
  VMDAHALCB32_t cb32;
  
  DWORD hInstance;
  
  FBHDA_t *pFBHDA32;
  DWORD pFBHDA16;
  DWORD FBHDA_version;
  
  HDC hDC;
  
  DDHALMODEINFO2_t modes[DISP_MODES_MAX];
  DWORD modes_count;
  DWORD custom_mode_id;

  DWORD d3dhal_global;
  DWORD d3dhal_callbacks;
  VMDAHAL_D3DCAPS_t d3dhal_flags;
  DDHAL_DDEXEBUFCALLBACKS d3dhal_exebuffcallbacks;
  
  DWORD invalid;
  /* v10.71: DirectDraw palettes at 8bpp (same layout as vmdahal.h) */
  LPDDHAL_CREATEPALETTE createPalette32;
  LPDDHALPALCB_DESTROYPALETTE destroyPalette32;
  LPDDHALPALCB_SETENTRIES setEntries32;
  LPDDHALSURFCB_SETPALETTE setPalette32;
  struct {DWORD key;DWORD rgb[256];} paletteSlots[8];
  DWORD activePalette;
  LPDDHAL_GETSCANLINE getScanLine32; /* v10.73: set only when registry SCANLINE=1 and the counter answers */
  DWORD vxD3DMode; /* v10.156: ACCEL_D3D as the 32-bit HAL read it (bit 4: pass no execute-buffer table when it is empty) */
  DWORD vxBuilds, vxSetInfo, vxBuiltCaps, vxBuiltSurfCaps; /* v10.150: the DRV's DDCREATEDRIVEROBJECT record (count, last DDHAL_SetInfo result | 0x100 when D3D was advertised, dwCaps, ddsCaps) */
} VMDAHAL_t;
#pragma pack(pop)

#endif

