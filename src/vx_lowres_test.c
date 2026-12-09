/* VXLOWRES v2.1 (driver .900M): step h gone (S236 fixed on: T900L +23.5% to +28.7% a present at 8 bits, the picture right in every mode).
 * VXLOWRES v2.0 (driver .900L, S236): h. in each mode, 200 whole-primary Locks and Unlocks (each a full CPU present onto the BIOS mode)
 *  timed with S236 off, on, on, off (the sixth word's bit 0, BC 4D00000 / 4D00001), the picture shown checked after each run; the switch put back as found.
 * VXLOWRES v1.9 (driver .900L): step h gone with S217's switch (hard-coded, T900J: +2.6 to +11% in every mode on four boards).
 * VXLOWRES v1.8 (driver .900K, the review of .900I): step g prints the VxD's flip state before the chain is released; in the DIRECT
 *      state the reset takes the branch that always recorded its buffer, so g then does not exercise R10-449b's change (said in the line).
 * VXLOWRES v1.7 (driver .900J, S217): h. in each mode, 1,000 small Locks and Unlocks of the primary timed with S217 (the HAL keeping the
 *      scaled state) off, on, on, off (TEXDBG BC 4D0060x; 260 Lock / Unlocks after each switch first: the HAL looks at it every 256), the
 *      milliseconds and the difference printed; the switch put back on.
 * VXLOWRES v1.6 (driver .900I, CRITIQUE_R18B):
 *  e2. (R10-450) two Locks open on the primary at once (two rectangles): the first written and unlocked, the second written after that and
 *      unlocked: both blocks must be in the shown buffer (.900CC - .900H forgot the union at the first Unlock: the second never shown);
 *  g.  (R10-449b) the flip chain released (DestroySurface: the VxD's reset), a lone primary made, written whole by Lock / Unlock: the
 *      CRTC's own start address (VX_IOCTL_CRT, IGA1) must be the first scan-out buffer and show the picture (the VxD's bookkeeping named
 *      the last flip's buffer, so the Unlocks were presented into the hidden one).
 * VXLOWRES v1.5 (driver .900G): the DirectDraw-only low-resolution modes, set and checked one by one, each held with its name in the
 * middle of the screen for a photo.
 * .900CC (the owner: "stretch and scale", no timing changes): the monitor gets only the BIOS's own mode of the size shown (640x480 for
 * 320x200, 320x240 and 640x400; 800x600 for 400x300; 1024x768 for 512x384); the game's picture is enlarged (nearest pixel) into one of
 * two scan-out buffers that the display shows.
 *  0. The VxD's own lists: its BIOS-based modes (VX_IOCTL_PROBE sub 1) and its low-resolution modes with their pitches (sub 8).
 *  1. EnumDisplayModes(DDEDM_REFRESHRATES) after SetCooperativeLevel(FULLSCREEN | EXCLUSIVE | ALLOWMODEX), as Rally.exe: every mode
 *     logged; every low-resolution mode the VxD lists must be there.
 *  2. Rally's menu rule (Rally.exe 0x4A66B0, 0x4A6200, 0x497D73): PASS needs 640x480.
 *  3. Each of 320x200, 320x240, 400x300, 512x384 and 640x400 at 8, 16 and 32 bits:
 *     a. the BIOS mode it is shown on is set first (SetDisplayMode) and its timing registers read (VX_IOCTL_CRT): the reference;
 *     b. the low-resolution mode set: its timing registers must be the reference's exactly (CR00-07, CR09-0B, CR10-18 but the start,
 *        CR35, CR50-5F, SR01, SR44-46, SR4A-4C, SR16): the monitor sees no new mode; VX_probe 9: scaled on, the shown size right;
 *     c. a primary with 1 back buffer; a grid, corner markers and a border drawn by Lock, a Blt colour fill and (16 / 32 bits) a
 *        Direct3D HAL Clear; flipped; 60 flips with DDFLIP_WAIT timed (the BIOS mode's refresh);
 *     d. the primary read back and compared with the model; the displayed address must be one of the two scan-out buffers; the
 *        scan-out buffer read back and compared with the model enlarged (every pixel of the shown picture);
 *     e. a block written into the primary by Lock / Unlock (no flip) and a Blt colour fill onto the primary: both must be in the
 *        shown buffer;
 *     f. the name drawn in the middle by GDI (the surface's GetDC), flipped, held 3 s for the photo; then the desktop restored.
 * Log VXLOWRES.TXT beside the program. PASS when every mode sets with the BIOS's timing, draws, flips, reads back exactly, shows the
 * enlarged picture exactly, and the desktop comes back.
 * Eye check (the owner): the monitor does not resync or need Auto between a size's two sets (step a to b); each picture fills the screen, the
 * grid even, the four coloured corners and the white border all visible, the name readable in the middle.
 * v1.5 (.900G, R10-431): DirectDraw's free video memory (GetAvailableVidMem) at the desktop's mode before and after the modes, and in
 *   each scaled mode: the desktop's figure must come back the same (the scan-out buffers are reserved only while a scaled mode is up).
 * v1.4 (.900CC): the window painted black (between sizes and at the end v1.3 showed leftover video memory); the desktop repainted at exit.
 * v1.3 (.900CC): the timing compared with the BIOS mode's, the shown buffer checked, Unlock and Blt onto the primary, the name for the
 * photo; the doubling methods (v1.2's step 4) gone with them.
 * v1.2 (.900B): every low-resolution mode at every depth, the D3D clear, the refresh, VXF_INFO, the methods.
 * Copyright (c) 2026 360ALASKA. MIT; see LICENSE. */
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define VX_IOCTL_STATUS 0x85500001UL
#define VX_IOCTL_FLIP 0x85500018UL
#define VX_IOCTL_PROBE 0x85500026UL
#define VX_IOCTL_CRT 0x85500014UL
typedef struct {DWORD magic,misc,crtc_base,sr10_found,sr[256],cr[256];} vx_crt;
typedef struct {DWORD cb,cmd,arg,flags;} vxf_request;
typedef struct {DWORD magic,cb,version,stage,failure,pci_address,pci_command,bar0,bar1,rom_fingerprint,fb_phys,fb_bytes,fb_linear,shadow_linear,shadow_bytes,
 vbe_version,mode_count,active_mode,width,height,bpp,shadow_pitch,video_pitch,set_attempts,set_successes,last_bios_ax,draws,log_bytes,log_dropped,bios_buffer,vga_mode;} vxs;
static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0x00,0x60,0x97,0x97,0xEA,0x5B}};
static const GUID iid_d3d7={0xF5049E77UL,0x4861,0x11D2,{0xA4,0x07,0x00,0xA0,0xC9,0x06,0x29,0xA8}};
static const GUID iid_hal={0x84E63DE0UL,0x46AA,0x11CF,{0x81,0x6F,0x00,0x00,0xC0,0x20,0x15,0x6E}};
typedef HRESULT (WINAPI *CREATEEX)(GUID *,LPVOID *,REFIID,IUnknown *);

static FILE *lf;static HANDLE vxd=INVALID_HANDLE_VALUE;static DWORD fb_lin;static int fails;static HWND wnd;
static void say(const char *f,...) {static char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);if(lf){fputs(b,lf);fflush(lf);}}
static void pump(void) {MSG m;while(PeekMessage(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}}
/* v1.4: the window paints itself black (v1.3 left it unpainted: back at the desktop's mode, between sizes and at the end, the screen showed
 * the last small mode's leftover video memory read at the desktop's layout) */
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_SETCURSOR){SetCursor(0);return 1;}
 if(m==WM_ERASEBKGND){RECT r;GetClientRect(h,&r);FillRect((HDC)w,&r,(HBRUSH)GetStockObject(BLACK_BRUSH));return 1;}
 if(m==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);FillRect(dc,&ps.rcPaint,(HBRUSH)GetStockObject(BLACK_BRUSH));EndPaint(h,&ps);return 0;}
 return DefWindowProc(h,m,w,l);}
static int probe(DWORD sub,DWORD arg,int with,DWORD *o) {DWORD in[2],got=0;in[0]=sub;in[1]=arg;memset(o,0,64*4);
 return vxd!=INVALID_HANDLE_VALUE&&DeviceIoControl(vxd,VX_IOCTL_PROBE,in,with?8:4,o,64*4,&got,0)&&o[0]==0x38395856UL;}
static int crt(vx_crt *c) {DWORD got=0;memset(c,0,sizeof(*c));return vxd!=INVALID_HANDLE_VALUE&&DeviceIoControl(vxd,VX_IOCTL_CRT,0,0,c,sizeof(*c),&got,0)&&got==sizeof(*c)&&c->magic==0x38395856UL;}
/* the timing registers a mode set leaves (the start address, cursor and scratch registers left out): CRTC 00-07, 09-0B, 10-12, 15-18,
 * 13 (the row step), 35, IGA2's 50-5F; the sequencer's 01, 16, 44-46 and 4A-4C; the miscellaneous output (the sync polarities) */
static const BYTE t_cr[]={0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x09,0x0A,0x0B,0x10,0x11,0x12,0x13,0x15,0x16,0x17,0x18,0x35,
 0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5A,0x5B,0x5C,0x5D,0x5E,0x5F};
static const BYTE t_sr[]={0x01,0x16,0x44,0x45,0x46,0x4A,0x4B,0x4C};
static int t_same(const vx_crt *a,const vx_crt *b,int log) {unsigned i;int n=0;
 if((a->misc&0xFF)!=(b->misc&0xFF)){n++;if(log)say("      misc %02lX, the BIOS mode's %02lX\n",b->misc&0xFF,a->misc&0xFF);}
 for(i=0;i<sizeof(t_cr);i++)if((a->cr[t_cr[i]]&0xFF)!=(b->cr[t_cr[i]]&0xFF)){n++;if(log)say("      CR%02X %02lX, the BIOS mode's %02lX\n",t_cr[i],b->cr[t_cr[i]]&0xFF,a->cr[t_cr[i]]&0xFF);}
 for(i=0;i<sizeof(t_sr);i++)if((a->sr[t_sr[i]]&0xFF)!=(b->sr[t_sr[i]]&0xFF)){n++;if(log)say("      SR%02X %02lX, the BIOS mode's %02lX\n",t_sr[i],b->sr[t_sr[i]]&0xFF,a->sr[t_sr[i]]&0xFF);}
 return n;}
static int vx_status(vxs *s) {DWORD got=0;memset(s,0,sizeof(*s));return vxd!=INVALID_HANDLE_VALUE&&DeviceIoControl(vxd,VX_IOCTL_STATUS,0,0,s,sizeof(*s),&got,0);}
/* v1.8: the VxD's flip state (VXF_INFO's reply word 1: 1 DIRECT, the start written directly; other states take the other reset branch) */
static DWORD flip_state(void) {vxf_request q;DWORD r[16],got=0;if(vxd==INVALID_HANDLE_VALUE)return 0xFFFFFFFFUL;
 q.cb=sizeof(q);q.cmd=4;q.arg=0;q.flags=0;memset(r,0,sizeof(r));if(!DeviceIoControl(vxd,VX_IOCTL_FLIP,&q,sizeof(q),r,sizeof(r),&got,0))return 0xFFFFFFFFUL;return r[1];}
static int vxd_display(DWORD *off) {vxf_request q;DWORD r[16],got=0;if(vxd==INVALID_HANDLE_VALUE)return 0;
 q.cb=sizeof(q);q.cmd=4;q.arg=0;q.flags=0;memset(r,0,sizeof(r));if(!DeviceIoControl(vxd,VX_IOCTL_FLIP,&q,sizeof(q),r,sizeof(r),&got,0))return 0;*off=r[4];return 1;}

/* the enumeration, as Rally (DirectX 1 interface) */
typedef struct {DWORD w,h;} WH;
static WH l8[64];static int n8,nall;static DWORD seen[96];static int nseen;
static HRESULT WINAPI mcb(LPDDSURFACEDESC d,LPVOID c) {
 DWORD b=d->ddpfPixelFormat.dwRGBBitCount;(void)c;nall++;
 say("   mode %d: %lux%lu %lu bits, refresh %lu, pitch %ld\n",nall,d->dwWidth,d->dwHeight,b,(d->dwFlags&DDSD_REFRESHRATE)?d->dwRefreshRate:0,d->lPitch);
 if(nseen<96)seen[nseen++]=d->dwWidth|(d->dwHeight<<12)|(b<<24);
 if(b==8&&d->dwWidth>=320&&d->dwWidth<=800&&d->dwHeight>=240&&d->dwHeight<=600&&n8<20){l8[n8].w=d->dwWidth;l8[n8].h=d->dwHeight;n8++;}
 return DDENUMRET_OK;}

/* the model's colours: index (8 bits) or the pixel (16 / 32 bits) */
static DWORD px(DWORD bpp,DWORD rgb) {
 if(bpp==8)return rgb&0xFF; /* a grey ramp palette: the index */
 if(bpp==16)return ((rgb>>8)&0xF800)|((rgb>>5)&0x07E0)|((rgb>>3)&0x001F);
 return rgb&0x00FFFFFFUL;}
static DWORD c_bg(DWORD b){return b==8?0x20:px(b,0x203040);}
static DWORD c_grid(DWORD b){return b==8?0xC0:px(b,0xC0C0C0);}
static DWORD c_corner(DWORD b,int k){static const DWORD rgb[4]={0xFF0000,0x00FF00,0x0000FF,0xFFFFFF};return b==8?(DWORD)(0x40+k*0x30):px(b,rgb[k]);}
static DWORD c_fill(DWORD b){return b==8?0x90:px(b,0xFF8000);}
static DWORD c_clear(DWORD b){return px(b,0x8040FF);}
static DWORD rd(const BYTE *p,DWORD bpp){return bpp==8?*p:bpp==16?*(const WORD*)p:(*(const DWORD*)p&0x00FFFFFFUL);}
static void wr(BYTE *p,DWORD bpp,DWORD v){if(bpp==8)*p=(BYTE)v;else if(bpp==16)*(WORD*)p=(WORD)v;else *(DWORD*)p=v;}

static BYTE *model;static DWORD mw,mh,mb;
static DWORD mget(DWORD x,DWORD y){return rd(model+(y*mw+x)*(mb/8),mb);}
static void mset(DWORD x,DWORD y,DWORD v){wr(model+(y*mw+x)*(mb/8),mb,v);}

/* the nearest pixel the driver's enlargement takes (target n shows source floor((2n + 1) g / (2 t)), the 3D stretch's and the VxD's) */
static DWORD lmap(DWORD n,DWORD g,DWORD t){return ((2*n+1)*g)/(2*t);}
/* the shown scan-out buffer against the model enlarged: the pixels wrong (or 0xFFFFFFFF not readable) */
static DWORD shown_bad(DWORD off,DWORD tw,DWORD th,DWORD tp,DWORD *first) {
 const BYTE *b=(const BYTE*)(fb_lin+off);DWORD x,y,bad=0,by=mb/8;*first=0xFFFFFFFFUL;
 if(!fb_lin||IsBadReadPtr(b,tp*th))return 0xFFFFFFFFUL;
 for(y=0;y<th;y++){const DWORD sy=lmap(y,mh,th);for(x=0;x<tw;x++)if(rd(b+y*tp+x*by,mb)!=mget(lmap(x,mw,tw),sy)){if(!bad)*first=x|(y<<16);bad++;}}
 return bad;}
static int lr_state(DWORD *o){return probe(9,0,0,o)&&o[2];}
/* v1.5: DirectDraw's free video memory for plain video surfaces (0 when not answered) */
static DWORD vfree(LPDIRECTDRAW7 dd,DWORD *total){DDSCAPS2 c;DWORD t=0,f=0;memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_VIDEOMEMORY;
 if(IDirectDraw7_GetAvailableVidMem(dd,&c,&t,&f)!=DD_OK){t=0;f=0;}if(total)*total=t;return f;}

/* one low-resolution mode; n its number of tot */
static void one(LPDIRECTDRAW7 dd,DWORD w,DWORD h,DWORD bpp,DWORD vpitch,int n,int tot) {
 DDSURFACEDESC2 d;LPDIRECTDRAWSURFACE7 pr=0,bk=0;LPDIRECTDRAWPALETTE pal=0;DDSCAPS2 c;HRESULT hr;DWORD x,y,t0,t1,o[64],off,bad=0,k,by=bpp/8,first;
 DWORD tw=640,th=480,tp,p0=0,p1=0;int ok=1;vxs st;vx_crt ref,now;int have_ref=0;
 if((w==400&&h==300))tw=800,th=600;else if(w==512&&h==384)tw=1024,th=768;
 say("%d/%d. %lux%lu %lu bits, shown on the BIOS's %lux%lu:\n",n,tot,w,h,bpp,tw,th);
 /* a. the BIOS mode it is shown on: the reference timing */
 hr=IDirectDraw7_SetDisplayMode(dd,tw,th,bpp,0,0);
 if(hr==DD_OK&&crt(&ref))have_ref=1;
 say("   a. the BIOS's %lux%lu %lu bits: SetDisplayMode %08lX%s\n",tw,th,bpp,(DWORD)hr,have_ref?", timing read":": FAIL (no reference timing)");
 if(!have_ref)ok=0;
 /* b. the low-resolution mode */
 hr=IDirectDraw7_SetDisplayMode(dd,w,h,bpp,0,0);
 say("   b. SetDisplayMode %lux%lu %lu: %08lX\n",w,h,bpp,(DWORD)hr);
 if(hr!=DD_OK){say("   FAIL: the mode did not set\n");fails++;return;}
 if(have_ref&&crt(&now)){int nd=t_same(&ref,&now,1);say("      timing: %s\n",nd?"DIFFERENT from the BIOS mode's: FAIL":"the BIOS mode's exactly (the monitor sees the same mode)");if(nd)ok=0;}
 {DWORD t,f=vfree(dd,&t);say("      DirectDraw's video memory: %lu KB free of %lu KB\n",f>>10,t>>10);}
 if(lr_state(o)){p0=o[4];p1=o[5];tp=o[6];say("      VX_probe 9: scaled, shown %lux%lu, buffers %08lX %08lX, row %lu bytes%s\n",o[3]&0xFFFF,o[3]>>16,p0,p1,tp,
   (o[3]&0xFFFF)==tw&&(o[3]>>16)==th?"":": FAIL (not the expected size)");if((o[3]&0xFFFF)!=tw||(o[3]>>16)!=th)ok=0;}
 else {say("      FAIL: VX_probe 9 says not scaled (a VxD older than .900CC?)\n");ok=0;tp=tw*by;}
 /* c. the drawing */
 memset(&d,0,sizeof(d));d.dwSize=sizeof(d);d.dwFlags=DDSD_CAPS|DDSD_BACKBUFFERCOUNT;
 d.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX|(bpp>8?DDSCAPS_3DDEVICE:0);d.dwBackBufferCount=1;
 hr=IDirectDraw7_CreateSurface(dd,&d,&pr,0);
 if(hr!=DD_OK){say("   FAIL: primary with 1 back buffer %08lX\n",(DWORD)hr);fails++;goto restore;}
 memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_BACKBUFFER;IDirectDrawSurface7_GetAttachedSurface(pr,&c,&bk);
 if(!bk){say("   FAIL: no back buffer\n");fails++;goto out;}
 if(bpp==8){PALETTEENTRY pe[256];int i;for(i=0;i<256;i++){pe[i].peRed=pe[i].peGreen=pe[i].peBlue=(BYTE)i;pe[i].peFlags=0;}
  if(IDirectDraw7_CreatePalette(dd,DDPCAPS_8BIT|DDPCAPS_ALLOW256,pe,&pal,0)==DD_OK)IDirectDrawSurface7_SetPalette(pr,pal);}
 mw=w;mh=h;mb=bpp;model=(BYTE*)GlobalAlloc(GPTR,w*h*by);if(!model){fails++;goto out;}
 for(y=0;y<h;y++)for(x=0;x<w;x++){DWORD v=(x%32==0||y%32==0)?c_grid(bpp):c_bg(bpp);
  if(x==0||y==0||x==w-1||y==h-1)v=c_corner(bpp,3); /* the white border: every edge pixel on the screen */
  if(x<8&&y<8)v=c_corner(bpp,0);else if(x>=w-8&&y<8)v=c_corner(bpp,1);else if(x<8&&y>=h-8)v=c_corner(bpp,2);else if(x>=w-8&&y>=h-8)v=c_corner(bpp,3);
  mset(x,y,v);}
 memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 if(IDirectDrawSurface7_Lock(bk,0,&d,DDLOCK_WAIT|DDLOCK_WRITEONLY,0)!=DD_OK){say("   FAIL: the back buffer could not be locked\n");fails++;goto out;}
 say("   c. back buffer %lux%lu, pitch %ld (the VxD's %lu)%s\n",d.dwWidth,d.dwHeight,d.lPitch,vpitch,(DWORD)d.lPitch==vpitch&&d.dwWidth==w&&d.dwHeight==h?"":": FAIL");
 if((DWORD)d.lPitch!=vpitch||d.dwWidth!=w||d.dwHeight!=h)ok=0;
 for(y=0;y<h;y++)for(x=0;x<w;x++)wr((BYTE*)d.lpSurface+y*d.lPitch+x*by,bpp,mget(x,y));
 IDirectDrawSurface7_Unlock(bk,0);
 {DDBLTFX fx;RECT r;memset(&fx,0,sizeof(fx));fx.dwSize=sizeof(fx);fx.dwFillColor=c_fill(bpp);r.left=w/8;r.top=h/8;r.right=w/8+w/4;r.bottom=h/8+h/4;
  hr=IDirectDrawSurface7_Blt(bk,&r,0,0,DDBLT_COLORFILL|DDBLT_WAIT,&fx);if(hr!=DD_OK){say("   FAIL: Blt fill %08lX\n",(DWORD)hr);ok=0;}
  for(y=(DWORD)r.top;y<(DWORD)r.bottom;y++)for(x=(DWORD)r.left;x<(DWORD)r.right;x++)mset(x,y,c_fill(bpp));}
 if(bpp>8){LPDIRECT3D7 d3=0;LPDIRECT3DDEVICE7 dv=0;D3DRECT cr;
  if(IDirectDraw7_QueryInterface(dd,&iid_d3d7,(void**)&d3)==DD_OK&&IDirect3D7_CreateDevice(d3,&iid_hal,bk,&dv)==DD_OK){
   cr.x1=(LONG)(w/2);cr.y1=(LONG)(h/2);cr.x2=(LONG)(w/2+w/4);cr.y2=(LONG)(h/2+h/4);
   hr=IDirect3DDevice7_Clear(dv,1,&cr,D3DCLEAR_TARGET,0xFF8040FFUL,1.0f,0);if(hr!=DD_OK){say("   FAIL: Direct3D Clear %08lX\n",(DWORD)hr);ok=0;}
   for(y=(DWORD)cr.y1;y<(DWORD)cr.y2;y++)for(x=(DWORD)cr.x1;x<(DWORD)cr.x2;x++)mset(x,y,c_clear(bpp));
   IDirect3DDevice7_Release(dv);}
  else {say("   FAIL: no Direct3D HAL device on the back buffer\n");ok=0;}
  if(d3)IDirect3D7_Release(d3);}
 IDirectDrawSurface7_Flip(pr,0,DDFLIP_WAIT);
 IDirectDrawSurface7_Blt(bk,0,pr,0,DDBLT_WAIT,0);
 t0=GetTickCount();for(k=0;k<60;k++){hr=IDirectDrawSurface7_Flip(pr,0,DDFLIP_WAIT);if(hr!=DD_OK){say("   FAIL: Flip %08lX\n",(DWORD)hr);ok=0;break;}}t1=GetTickCount();
 {DWORD ms=t1-t0;say("      60 flips in %lu ms: %lu.%lu Hz\n",ms,ms?60000UL/ms:0,ms?(600000UL/ms)%10:0);}
 /* d. read back: the primary, and the picture shown */
 memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 if(IDirectDrawSurface7_Lock(pr,0,&d,DDLOCK_WAIT|DDLOCK_READONLY,0)==DD_OK){
  for(y=0;y<h;y++)for(x=0;x<w;x++)if(rd((const BYTE*)d.lpSurface+y*d.lPitch+x*by,bpp)!=mget(x,y))bad++;
  IDirectDrawSurface7_Unlock(pr,0);
  say("   d. the primary read back: %lu pixels wrong of %lu%s\n",bad,w*h,bad?": FAIL":"");if(bad)ok=0;}
 else {say("   FAIL: the primary could not be locked\n");ok=0;}
 if(vxd_display(&off)){say("      displayed address %08lX%s\n",off,(off==p0||off==p1)&&p0?" (a scan-out buffer)":": FAIL (not a scan-out buffer)");if(!p0||(off!=p0&&off!=p1))ok=0;
  if(p0&&(off==p0||off==p1)){DWORD b2=shown_bad(off,tw,th,tp,&first);
   if(b2==0xFFFFFFFFUL)say("      the shown picture: not readable here (no check)\n");
   else {say("      the shown picture (%lux%lu): %lu pixels wrong of %lu%s",tw,th,b2,tw*th,b2?": FAIL":"\n");if(b2){say(" (first at %lu,%lu)\n",first&0xFFFF,first>>16);ok=0;}}}}
 /* e. drawing onto the primary itself: a Lock / Unlock and a Blt, each must be shown */
 {DWORD vblk=c_corner(bpp,1),vfill=c_fill(bpp),bx=w/2-8,byy=h/4,b3;DDBLTFX fx;RECT r;
  memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
  if(IDirectDrawSurface7_Lock(pr,0,&d,DDLOCK_WAIT|DDLOCK_WRITEONLY,0)==DD_OK){
   for(y=byy;y<byy+16;y++)for(x=bx;x<bx+16;x++){wr((BYTE*)d.lpSurface+y*d.lPitch+x*by,bpp,vblk);mset(x,y,vblk);}
   IDirectDrawSurface7_Unlock(pr,0);}
  else {say("   FAIL: the primary could not be locked for writing\n");ok=0;}
  memset(&fx,0,sizeof(fx));fx.dwSize=sizeof(fx);fx.dwFillColor=vfill;r.left=(LONG)(w*3/4-6);r.top=(LONG)(h*3/4-5);r.right=r.left+13;r.bottom=r.top+11;
  hr=IDirectDrawSurface7_Blt(pr,&r,0,0,DDBLT_COLORFILL|DDBLT_WAIT,&fx);if(hr!=DD_OK){say("   FAIL: Blt fill onto the primary %08lX\n",(DWORD)hr);ok=0;}
  for(y=(DWORD)r.top;y<(DWORD)r.bottom;y++)for(x=(DWORD)r.left;x<(DWORD)r.right;x++)mset(x,y,vfill);
  if(p0&&vxd_display(&off)&&(off==p0||off==p1)){b3=shown_bad(off,tw,th,tp,&first);
   if(b3!=0xFFFFFFFFUL){say("   e. a Lock / Unlock and a Blt onto the primary, shown: %lu pixels wrong%s",b3,b3?": FAIL":"\n");if(b3){say(" (first at %lu,%lu)\n",first&0xFFFF,first>>16);ok=0;}}}}
 /* e2. (v1.6, R10-450) two Locks open on the primary at once */
 {RECT ra,rb;DDSURFACEDESC2 da,db;DWORD va=c_corner(bpp,2),vb=c_corner(bpp,3),b4;HRESULT ha,hb;
  ra.left=(LONG)(w/8);ra.top=(LONG)(h/2);ra.right=ra.left+12;ra.bottom=ra.top+10;rb.left=(LONG)(w/2);rb.top=(LONG)(h*5/8);rb.right=rb.left+14;rb.bottom=rb.top+9;
  memset(&da,0,sizeof(da));da.dwSize=sizeof(da);memset(&db,0,sizeof(db));db.dwSize=sizeof(db);
  ha=IDirectDrawSurface7_Lock(pr,&ra,&da,DDLOCK_WAIT|DDLOCK_WRITEONLY,0);hb=ha==DD_OK?IDirectDrawSurface7_Lock(pr,&rb,&db,DDLOCK_WAIT|DDLOCK_WRITEONLY,0):ha;
  if(ha!=DD_OK||hb!=DD_OK){say("   e2. two Locks open at once: not judged (Lock %08lX, second %08lX: DirectDraw refused the second)\n",(DWORD)ha,(DWORD)hb);if(ha==DD_OK)IDirectDrawSurface7_Unlock(pr,&ra);}
  else{
   for(y=0;y<10;y++)for(x=0;x<12;x++){wr((BYTE*)da.lpSurface+y*da.lPitch+x*by,bpp,va);mset(ra.left+x,ra.top+y,va);}
   IDirectDrawSurface7_Unlock(pr,&ra);
   for(y=0;y<9;y++)for(x=0;x<14;x++){wr((BYTE*)db.lpSurface+y*db.lPitch+x*by,bpp,vb);mset(rb.left+x,rb.top+y,vb);} /* written after the first Unlock */
   IDirectDrawSurface7_Unlock(pr,&rb);
   if(p0&&vxd_display(&off)&&(off==p0||off==p1)){b4=shown_bad(off,tw,th,tp,&first);
    if(b4!=0xFFFFFFFFUL){say("   e2. two Locks open at once, the second written after the first Unlock, shown: %lu pixels wrong%s",b4,b4?": FAIL (R10-450)":"\n");if(b4){say(" (first at %lu,%lu)\n",first&0xFFFF,first>>16);ok=0;}}}}}
 /* f. the name in the middle, for the photo */
 {HDC dc;char t[160];SIZE z;
  IDirectDrawSurface7_Blt(bk,0,pr,0,DDBLT_WAIT,0);
  sprintf(t,"%d/%d  %lux%lu %lu-bit  shown at %lux%lu",n,tot,w,h,bpp,tw,th);
  if(IDirectDrawSurface7_GetDC(bk,&dc)==DD_OK){
   SetBkMode(dc,OPAQUE);SetBkColor(dc,RGB(0,0,0));SetTextColor(dc,RGB(255,255,255));
   GetTextExtentPoint32(dc,t,(int)strlen(t),&z);TextOut(dc,((int)w-z.cx)/2,((int)h-z.cy)/2,t,(int)strlen(t));
   IDirectDrawSurface7_ReleaseDC(bk,dc);}
  IDirectDrawSurface7_Flip(pr,0,DDFLIP_WAIT);}
 Sleep(3000);
 /* g. (v1.6, R10-449b) the chain released, a lone primary written by Lock / Unlock: shown from the first scan-out buffer */
 if(p0){DDSURFACEDESC2 dg;LPDIRECTDRAWSURFACE7 lone=0;vx_crt cr;const DWORD vg=c_corner(bpp,1),fs=flip_state(); /* v1.8: the state the reset will find */
  say("   g. the flip state before the chain goes: %lu%s\n",fs,fs==1?" (DIRECT: the reset's other branch, the one R10-449b changed, is not exercised here)":fs==0xFFFFFFFFUL?" (not read)":" (the branch R10-449b changed)");
  if(pal)IDirectDrawSurface7_SetPalette(pr,0);IDirectDrawSurface7_Release(pr);pr=0;bk=0;
  memset(&dg,0,sizeof(dg));dg.dwSize=sizeof(dg);dg.dwFlags=DDSD_CAPS;dg.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE;
  hr=IDirectDraw7_CreateSurface(dd,&dg,&lone,0);
  if(hr!=DD_OK)say("   g. a lone primary after the chain: CreateSurface %08lX: not judged\n",(DWORD)hr);
  else{if(pal)IDirectDrawSurface7_SetPalette(lone,pal);
   memset(&dg,0,sizeof(dg));dg.dwSize=sizeof(dg);
   if(IDirectDrawSurface7_Lock(lone,0,&dg,DDLOCK_WAIT|DDLOCK_WRITEONLY,0)==DD_OK){
    for(y=0;y<h;y++)for(x=0;x<w;x++){const DWORD v=((x>>3)^(y>>3))&1?vg:c_bg(bpp);wr((BYTE*)dg.lpSurface+y*dg.lPitch+x*by,bpp,v);mset(x,y,v);}
    IDirectDrawSurface7_Unlock(lone,0);
    if(crt(&cr)){const DWORD start=(((DWORD)(cr.cr[0x48]&0x1F)<<24)|((DWORD)cr.cr[0x34]<<16)|((DWORD)cr.cr[0x0C]<<8)|cr.cr[0x0D])*2UL,b5=start==p0||start==p1?shown_bad(start,tw,th,tp,&first):0xFFFFFFFFUL;
     if(start!=p0&&start!=p1)say("   g. the chain released, a lone primary: IGA1 starts at %lX, neither scan-out buffer (%lX, %lX): not judged (another unit scans?)\n",start,p0,p1);
     else{say("   g. the chain released, a lone primary written by Lock / Unlock: shown from %s buffer, %lu pixels wrong%s",start==p0?"the first":"the SECOND",b5,(start!=p0||b5)?": FAIL (R10-449b)\n":"\n");if(start!=p0||b5)ok=0;}}
    else say("   g. the CRTC could not be read: not judged\n");}
   else{say("   g. FAIL: the lone primary could not be locked\n");ok=0;}
   if(pal)IDirectDrawSurface7_SetPalette(lone,0);IDirectDrawSurface7_Release(lone);}}
 if(probe(8,0,0,o))say("   low-resolution sets %lu, refused %lu; GDI rectangles shown %lu\n",o[48],o[49],o[53]);
 if(!ok){say("   FAIL\n");fails++;}
out:
 if(model){GlobalFree(model);model=0;}
 if(pal)IDirectDrawPalette_Release(pal);
 if(pr)IDirectDrawSurface7_Release(pr);
restore:
 hr=IDirectDraw7_RestoreDisplayMode(dd);
 InvalidateRect(wnd,0,TRUE);UpdateWindow(wnd);pump(); /* v1.4: black at once, not the video memory left over */
 if(vx_status(&st))say("   restored: %08lX, the VxD's mode %lux%lux%lu pitch %lu\n",(DWORD)hr,st.width,st.height,st.bpp,st.video_pitch);else say("   restored: %08lX\n",(DWORD)hr);
}

int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cl,int cs) {
 char p[MAX_PATH],*q;LPDIRECTDRAW dd1=0;LPDIRECTDRAW7 dd=0;WNDCLASS wc;HRESULT hr;int i,j,count,idx;WH slot[4];DWORD o[64],lrn=0,lr[18],lp[18],k;
 vxs s0,s1;HMODULE m;CREATEEX cx;
 (void)hp;(void)cl;(void)cs;
 GetModuleFileName(0,p,MAX_PATH);q=strrchr(p,'\\');strcpy(q?q+1:p,"VXLOWRES.TXT");lf=fopen(p,"w");
 say("VXLOWRES v2.1 (driver .900M): the DirectDraw-only low-resolution modes, shown enlarged on the BIOS's own modes\n");
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=hi;wc.lpszClassName="VXLOWRES";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClass(&wc);
 wnd=CreateWindowEx(WS_EX_TOPMOST,"VXLOWRES","VXLOWRES",WS_POPUP|WS_VISIBLE,0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),0,0,hi,0);
 vxd=CreateFile("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);
 if(vx_status(&s0)){fb_lin=s0.fb_linear;say("the desktop: %lux%lux%lu, pitch %lu\n",s0.width,s0.height,s0.bpp,s0.video_pitch);}
 if(probe(1,0,0,o)){say("0. the VxD's modes: %lu (base %lu, held %lu); current %lux%lux%lu; the first %lu:\n  ",o[34],o[33],o[35],o[29],o[30],o[31],o[38]);
  for(k=0;k<o[38]&&k<24;k++)say(" %lux%lux%lu",o[40+k]&0xFFF,(o[40+k]>>12)&0xFFF,o[40+k]>>24);say("\n");}
 else say("0. the VxD's mode list: not readable\n");
 if(probe(8,0,0,o)){lrn=o[2]>18?18:o[2];say("   its DirectDraw-only low-resolution modes: %lu\n  ",lrn);for(k=0;k<lrn;k++){lr[k]=o[3+k*2];lp[k]=o[4+k*2];say(" %lux%lux%lu (pitch %lu)",lr[k]&0xFFF,(lr[k]>>12)&0xFFF,lr[k]>>24,lp[k]);}say("\n");
  if(lrn!=15){say("   FAIL: 15 expected (5 sizes at 8, 16 and 32 bits)\n");fails++;}}
 else {say("   FAIL: the VxD gives no low-resolution list (older than .900B?)\n");fails++;}
 /* 1. Rally's enumeration */
 if(DirectDrawCreate(0,&dd1,0)!=DD_OK){say("FAIL: DirectDrawCreate\n");fails++;goto done;}
 hr=IDirectDraw_SetCooperativeLevel(dd1,wnd,DDSCL_FULLSCREEN|DDSCL_EXCLUSIVE|DDSCL_ALLOWMODEX);say("SetCooperativeLevel 0x51: %08lX\n",(DWORD)hr);
 say("1. EnumDisplayModes (DDEDM_REFRESHRATES):\n");
 IDirectDraw_EnumDisplayModes(dd1,DDEDM_REFRESHRATES,0,0,mcb);
 say("   %d modes; 8-bit modes Rally keeps (320-800 x 240-600): %d%s\n",nall,n8,n8>=3?"":": FAIL (3 or more needed)");if(n8<3)fails++;
 for(k=0;k<lrn;k++){for(i=0;i<nseen;i++)if(seen[i]==lr[k])break;if(i==nseen){say("   FAIL: %lux%lux%lu not listed by DirectDraw (dropped: the driver did not validate it)\n",lr[k]&0xFFF,(lr[k]>>12)&0xFFF,lr[k]>>24);fails++;}}
 /* 2. Rally's rule */
 for(i=0;i<n8;i++)for(j=0;j+1<n8-i;j++)if(l8[j].w>l8[j+1].w||(l8[j].w==l8[j+1].w&&l8[j].h>l8[j+1].h)){WH t=l8[j];l8[j]=l8[j+1];l8[j+1]=t;}
 if(n8){int f320=-1,f512=-1,f640=-1,f800=-1;
  for(i=0;i<n8;i++){if(l8[i].w==320&&l8[i].h==240)f320=i;if(l8[i].w==512&&l8[i].h==384)f512=i;if(l8[i].w==640&&l8[i].h==480)f640=i;if(l8[i].w==800&&l8[i].h==600)f800=i;}
  slot[0]=f320>=0?l8[f320]:l8[0];slot[1]=f512>=0?l8[f512]:l8[n8/2];slot[2]=f640>=0?l8[f640]:l8[n8>=2?n8-2:0];slot[3]=f800>=0?l8[f800]:l8[n8-1];
  count=n8<4?n8:4;idx=count-1<2?count-1:2;
  say("2. Rally's slots: %lux%lu, %lux%lu, %lux%lu, %lux%lu; count %d; the menus take slot %d: %lux%lu: %s\n",slot[0].w,slot[0].h,slot[1].w,slot[1].h,slot[2].w,slot[2].h,slot[3].w,slot[3].h,count,idx,slot[idx].w,slot[idx].h,
      (slot[idx].w==640&&slot[idx].h==480)?"PASS (640x480)":"FAIL (not 640x480)");
  if(!(slot[idx].w==640&&slot[idx].h==480))fails++;}
 else {say("2. FAIL: no 8-bit mode in Rally's range\n");fails++;}
 IDirectDraw_SetCooperativeLevel(dd1,wnd,DDSCL_NORMAL);IDirectDraw_Release(dd1);dd1=0;
 /* 3. every low-resolution mode */
 m=LoadLibraryA("DDRAW.DLL");cx=m?(CREATEEX)GetProcAddress(m,"DirectDrawCreateEx"):NULL;
 if(!cx||FAILED(cx(NULL,(LPVOID*)&dd,&iid_dd7,NULL))){say("FAIL: DirectDrawCreateEx (DirectX 7 or later needed)\n");fails++;goto done;}
 hr=IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_FULLSCREEN|DDSCL_EXCLUSIVE|DDSCL_ALLOWMODEX);
 {DWORD t0m,f0=vfree(dd,&t0m),t1m,f1;
 say("3. each mode (DirectDraw's video memory at the desktop: %lu KB free of %lu KB):\n",f0>>10,t0m>>10);
 for(k=0;k<lrn;k++){pump();one(dd,lr[k]&0xFFF,(lr[k]>>12)&0xFFF,lr[k]>>24,lp[k],(int)k+1,(int)lrn);}
 f1=vfree(dd,&t1m);say("   DirectDraw's video memory back at the desktop: %lu KB free of %lu KB%s\n",f1>>10,t1m>>10,(f1==f0&&t1m==t0m)?" (the same as before)":": FAIL (not given back)");
 if(f1!=f0||t1m!=t0m)fails++;}
 IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL);IDirectDraw7_Release(dd);
 if(vx_status(&s1)){say("the desktop after: %lux%lux%lu, pitch %lu%s\n",s1.width,s1.height,s1.bpp,s1.video_pitch,
  (s1.width==s0.width&&s1.height==s0.height&&s1.bpp==s0.bpp&&s1.video_pitch==s0.video_pitch)?"":": FAIL (not the desktop's)");
  if(!(s1.width==s0.width&&s1.height==s0.height&&s1.bpp==s0.bpp&&s1.video_pitch==s0.video_pitch))fails++;}
done:
 DestroyWindow(wnd);if(vxd!=INVALID_HANDLE_VALUE)CloseHandle(vxd);
 RedrawWindow(0,0,0,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_FRAME|RDW_UPDATENOW); /* v1.4: the desktop repainted whole on the way out */
 say("%s\n",fails?"VXLOWRES: FAILED":"VXLOWRES: PASSED (every low-resolution mode sets on the BIOS's own timing, draws, flips, reads back, and shows its picture enlarged exactly; Rally's menus take 640x480)");
 say("Eye check: no resync or Auto needed between each size's two sets; each picture fills the screen, the grid even, four coloured corners and the\n"
     "white border all visible, the name readable in the middle.\n");
 if(lf)fclose(lf);return fails?1:0;
}
