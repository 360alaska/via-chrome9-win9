/* v10.78: bounded capture of what DIBENG hands the driver for non-solid pattern brush fills (hatches above all). MIT license.
 * Armed and read through ExtEscape(0x8F72) by VX2AUTO; off until armed. It changes nothing about drawing. */
#ifndef VX_HATCH_DIAG_H
#define VX_HATCH_DIAG_H
#include <stdint.h>
#define VXH_ESCAPE 0x8F72
#define VXH_MAGIC 0x31485856UL /* VXH1 */
#define VXH_ARM 1
#define VXH_STOP 2
#define VXH_READ 3
/* (4, VXH_ARM_CALLS, and its tags FBRD STRB DTDV SDIB SCLR PIXL and OUTP: the call capture, deleted in .900A, R17B S166) */
#define VXH_ARM_BLITS 5 /* v10.321: only the calls that put a memory bitmap or a DIB on the screen (BitBlt / StretchBlt from memory, StretchDIBits, DibToDevice; the screen as the destination), one structured record each: */
/* rop = tag; x, y = destination (signed); w, h = destination size; style = sx | sy << 16 (StretchDIBits: sy counted from the bottom); brush_bpp = source bits per pixel;
 * flags = BitBlt / StretchBlt: the source's first word (0 GDI bitmap, 5250 DIB engine) | its deFlags << 16; DIB calls: biCompression | 0x80000000 for a top-down DIB;
 * hatch = the driver's own attempt (FFFF none, 0 declined: DIBENG drew it, 1 drawn, 2 failed, 3 lost); text_color = DIBENG's return value (FFFFFFFF when DIBENG was not called);
 * raw_fg = ROP; raw_bg = StretchBlt / StretchDIBits sw | sh << 16, DibToDevice iScan | cScans << 16; dm_valid = 1 with a clip rectangle, mask[0] = left | top << 16, mask[1] = right | bottom << 16;
 * mono[0] = screen width | height << 16, mono[1] = screen pitch; bits[0] source width, bits[1] source height (signed), bits[2] source row bytes, bits[3] the source bits' linear address,
 * bits[4] the destination's deFlags, bits[5] biClrUsed (DIB calls), bits[6] 1 when the destination is the screen's PDEVICE, bits[7] DIB calls: dw | dh << 16 */
#define VXH_TAG_BBLT 0x544C4242UL /* BitBlt 'BBLT' */
#define VXH_TAG_SBLT 0x544C4253UL /* StretchBlt 'SBLT' */
#define VXH_TAG_XDIB 0x42494458UL /* StretchDIBits 'XDIB' */
#define VXH_TAG_XDTD 0x44544458UL /* DibToDevice 'XDTD' */
#define VXH_DIBCTL 6 /* .804: the driver's GDI path mask (dibcall.c): reserved = VXH_DIBCTL_SET | mask sets it, reserved 0 only reads it; the reply is a vxh_dibctl_reply.
 * Mask bits: 1 engine fills, 2 engine screen copies, 4 host transfers (memory bitmaps and DIBs with screen-reading ROPs), 8 CPU lines, 16 engine spans and polygon bands,
 * 32 ExtTextOut's opaque rectangle on the engine, 64 CPU DIBs (StretchDIBits, SetDIBitsToDevice), 128 SaveScreenBitmap. A bit off sends that class of call to DIBENG. All on at load. */
#define VXH_DIBCTL_SET 0x80000000UL
#define VXH_CAP 32
typedef struct {uint32_t cb,magic,command,reserved;} vxh_command;
typedef struct {
 uint32_t seq,rop,bpp,x,y,w,h;
 uint32_t flags,brush_bpp,style,hatch,raw_fg,raw_bg;
 uint32_t mono[2],mask[2];   /* row k's byte (index k*4 of the brush arrays) is byte k, row 0 lowest */
 uint32_t bits[8];            /* the first 8 realized pixels (bytes, words or dwords by depth) */
 uint32_t dm_valid,bk_mode,text_color,bk_color;
 uint32_t eq64;               /* v10.87: 8bpp, how many of the 64 brush bytes equal the first one */
} vxh_record;
typedef struct {uint32_t cb,magic,abi,count,dropped,active; vxh_record records[VXH_CAP];} vxh_reply;
/* .804 VXH_DIBCTL reply: the mask, every bit the driver knows (all), its build, and the CPU DIB counters (vxgt_cnt 9, 10, 11, 14, 15: DIBs drawn, their pixels, those read through
 * the scratch selector, RLE ones, declined after the format checks) and the VxD's live host mask */
typedef struct {uint32_t cb,magic,mask,all,build,cpu_dibs,cpu_pixels,scratch,rle,declined,host_mask,reserved[5];} vxh_dibctl_reply;
#endif
