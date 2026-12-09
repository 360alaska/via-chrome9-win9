#include "winhack.h"
#include <gdidefs.h>
#include <dibeng.h>
#include <stddef.h>
#include "3d_accel.h"
#include "vx855_2d.h"
#define O(t,f) (unsigned short)offsetof(t,f)
const unsigned short offs[] = {
 0xA5A5,
 O(DIBENGINE,deType),O(DIBENGINE,deWidth),O(DIBENGINE,deHeight),O(DIBENGINE,deWidthBytes),O(DIBENGINE,dePlanes),O(DIBENGINE,deBitsPixel),
 O(DIBENGINE,deDeltaScan),O(DIBENGINE,deBitsOffset),O(DIBENGINE,deBitsSelector),O(DIBENGINE,deFlags),O(DIBENGINE,deVersion),O(DIBENGINE,deBitmapInfo),
 O(DIBENGINE,deBeginAccess),O(DIBENGINE,deEndAccess),(unsigned short)sizeof(DIBENGINE),
 O(BITMAPINFOHEADER,biSize),O(BITMAPINFOHEADER,biWidth),O(BITMAPINFOHEADER,biHeight),O(BITMAPINFOHEADER,biPlanes),O(BITMAPINFOHEADER,biBitCount),
 O(BITMAPINFOHEADER,biCompression),O(BITMAPINFOHEADER,biSizeImage),O(BITMAPINFOHEADER,biClrUsed),(unsigned short)sizeof(BITMAPINFOHEADER),
 O(DRAWMODE,Rop2),O(DRAWMODE,bkMode),O(DRAWMODE,bkColor),O(DRAWMODE,TextColor),(unsigned short)sizeof(DRAWMODE),
 O(DIB_Brush32,dp32BrushFlags),O(DIB_Brush32,dp32BrushBpp),O(DIB_Brush32,dp32BrushStyle),O(DIB_Brush32,dp32FgColor),O(DIB_Brush32,dp32Hatch),
 O(DIB_Brush32,dp32BgColor),O(DIB_Brush32,dp32BrushMono),O(DIB_Brush32,dp32BrushMask),O(DIB_Brush32,dp32BrushBits),(unsigned short)sizeof(DIB_Brush32),
 O(DIB_Brush8,dp8BrushBits),O(DIB_Pen,dpPenStyle),O(DIB_Pen,dpPenFlags),O(DIB_Pen,dpPenBpp),O(DIB_Pen,dpPenMono),O(DIB_Pen,dpPenColor),
 O(FBHDA_t,width),O(FBHDA_t,height),O(FBHDA_t,bpp),O(FBHDA_t,pitch),O(FBHDA_t,surface),O(FBHDA_t,stride),O(FBHDA_t,vram_pm32),O(FBHDA_t,vram_pm16),
 O(FBHDA_t,rem2),O(FBHDA_t,rem3),O(FBHDA_t,rem4),O(FBHDA_t,res0),O(FBHDA_t,res1),O(FBHDA_t,res2),O(FBHDA_t,res3),(unsigned short)sizeof(FBHDA_t),
 (unsigned short)sizeof(vx2d_request),(unsigned short)sizeof(vx2d_xfer),(unsigned short)sizeof(vx2d_stretch),
 O(BITMAP,bmType),O(BITMAP,bmWidth),O(BITMAP,bmHeight),O(BITMAP,bmWidthBytes),O(BITMAP,bmPlanes),O(BITMAP,bmBitsPixel),O(BITMAP,bmBits),O(BITMAP,bmSegmentIndex),
 0x5A5A };
