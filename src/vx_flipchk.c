/* VXFLIPCHK v1.1: a CPU-drawn DirectDraw menu as Colin McRae Rally's front end draws it (640x480, a flip chain, every frame drawn
 * through Locks, only the parts that changed redrawn, a flip every frame), with every buffer's contents and the display address
 * checked after every flip.
 *
 * The game (Rally.exe, read from its code and VXD3DMON on .900): no Direct3D and no Blt in the menu; 40-47 Locks a frame; a flip
 * every frame; 847 Locks waited for the old front. The photos: old copies of the menu's items left behind, and the screen alternating
 * between a right and a wrong picture. That is what a program sees when the buffer a Lock hands back, or the one the display shows,
 * does not follow DirectDraw's swap of the chain's buffers.
 *
 * Cases: 8 and 16 bits a pixel; one and two back buffers; flips with DDFLIP_WAIT, and with DDFLIP_WAIT | DDFLIP_NOVSYNC. 240 frames each.
 * Every frame:
 *   1. Lock the back buffer. Its address names the buffer. Before drawing, check that the buffer still holds exactly what this test
 *      last drew into it (a stamp row and a band holding a sprite at that frame's place, background elsewhere): "buffer changed".
 *   2. Check that the buffer is the one a chain of B+1 buffers gives back this frame (the frame it last held is f-(B+1), as a game
 *      that counts frames assumes): "out of turn".
 *   3. Redraw only what changed: the old sprite erased, the new one drawn, the stamp written (as the menu's slide-in does).
 *   4. Flip. Then ask the VxD which byte offset it displays (VXF_INFO) and compare with the buffer just drawn: "display wrong".
 * A second band is drawn by lots of small Locks of the back buffer (as the game's 40 Locks a frame), to repeat the Lock pattern.
 * Output VXFLIPCHK.TXT beside the program. PASS when every count is 0.
 * v1.1: the window has no background (v1.0 had a black one: each mode change made GDI paint it into the buffer at offset 0, which the
 *   test then found changed: a fault of the test, not of the driver).
 * Copyright (c) 2026 360ALASKA. MIT; see LICENSE. */
#include <windows.h>
#include <ddraw.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

typedef unsigned long U32;
#define VX_IOCTL_STATUS 0x85500001UL
#define VX_IOCTL_FLIP 0x85500018UL
typedef struct {U32 cb,cmd,arg,flags;} vxf_request;
typedef struct {U32 magic,cb,version,stage,failure,pci_address,pci_command,bar0,bar1,rom_fingerprint,fb_phys,fb_bytes,fb_linear,shadow_linear,shadow_bytes,
 vbe_version,mode_count,active_mode,width,height,bpp,shadow_pitch,video_pitch,set_attempts,set_successes,last_bios_ax,draws,log_bytes,log_dropped,bios_buffer,vga_mode;} vxs;

static FILE *logf;static HWND wnd;static HANDLE vxd=INVALID_HANDLE_VALUE;static U32 fb_lin;static int fails;
static void say(const char *f,...) {static char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);if(logf){fputs(b,logf);fflush(logf);}}
static void pump(void) {MSG m;while(PeekMessage(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}}
static LRESULT CALLBACK wp(HWND w,UINT m,WPARAM a,LPARAM b) {if(m==WM_SETCURSOR){SetCursor(0);return 1;}if(m==WM_ERASEBKGND)return 1;if(m==WM_PAINT){PAINTSTRUCT ps;BeginPaint(w,&ps);EndPaint(w,&ps);return 0;}return DefWindowProc(w,m,a,b);}
static int vxd_display(U32 *off) {
 vxf_request q;U32 r[16],got=0;if(vxd==INVALID_HANDLE_VALUE)return 0;
 q.cb=sizeof(q);q.cmd=4;q.arg=0;q.flags=0;memset(r,0,sizeof(r));
 if(!DeviceIoControl(vxd,VX_IOCTL_FLIP,&q,sizeof(q),r,sizeof(r),&got,0))return 0;*off=r[4];return 1;
}

#define W 640
#define H 480
#define STAMP_Y 0
#define BAND_Y 200
#define BAND_H 32
#define SPR_W 48
#define PIECE_Y 300
#define NSLOT 4
static U32 bpp,c_bg,c_spr,c_piece;
static U32 sx(int f) {return (U32)(16+((f*12)%(W-SPR_W-32)));}
static void put(unsigned char *row,U32 x,U32 c) {if(bpp==8)row[x]=(unsigned char)c;else((unsigned short*)row)[x]=(unsigned short)c;}
static U32 get(const unsigned char *row,U32 x) {return bpp==8?row[x]:((const unsigned short*)row)[x];}
/* the band: background everywhere, the sprite at sx(f) */
static void band_draw_full(unsigned char *p,long pitch,int f) {U32 x,y;for(y=0;y<BAND_H;y++){unsigned char *r=p+(BAND_Y+y)*pitch;for(x=0;x<W;x++)put(r,x,(f>=0&&x>=sx(f)&&x<sx(f)+SPR_W)?c_spr:c_bg);}}
static void band_erase(unsigned char *p,long pitch,int f) {U32 x,y;if(f<0)return;for(y=0;y<BAND_H;y++){unsigned char *r=p+(BAND_Y+y)*pitch;for(x=sx(f);x<sx(f)+SPR_W;x++)put(r,x,c_bg);}}
static void band_sprite(unsigned char *p,long pitch,int f) {U32 x,y;for(y=0;y<BAND_H;y++){unsigned char *r=p+(BAND_Y+y)*pitch;for(x=sx(f);x<sx(f)+SPR_W;x++)put(r,x,c_spr);}}
static U32 band_bad(const unsigned char *p,long pitch,int f) {U32 x,y,bad=0;for(y=0;y<BAND_H;y++){const unsigned char *r=p+(BAND_Y+y)*pitch;for(x=0;x<W;x++){U32 want=(f>=0&&x>=sx(f)&&x<sx(f)+SPR_W)?c_spr:c_bg;if(get(r,x)!=want)bad++;}}return bad;}
static void stamp_put(unsigned char *p,int f) {U32 x;for(x=0;x<32;x++)put(p+STAMP_Y,x,((U32)f>>(x&15))&1?c_spr:c_bg);}
static int stamp_get(const unsigned char *p) {U32 x,v=0;for(x=0;x<16;x++)if(get(p+STAMP_Y,x)==c_spr)v|=1UL<<x;for(x=16;x<32;x++)if((get(p+STAMP_Y,x)==c_spr)!=((v>>(x-16))&1))return -2;return (int)v;}

static void run(LPDIRECTDRAW dd,U32 depth,U32 backs,U32 flipflags,const char *name) {
 DDSURFACEDESC sd;LPDIRECTDRAWSURFACE prim=0,back=0;LPDIRECTDRAWPALETTE pal=0;DDSCAPS caps;HRESULT hr;int f,k,i;
 struct {U32 addr;int last;} slot[NSLOT];int nslot=0;
 U32 changed=0,outturn=0,dispwrong=0,dispunk=0,lockfail=0,flipfail=0,bad_px=0,locks=0,waited=0;double t0,tl=0;
 LARGE_INTEGER qf,a,b2;QueryPerformanceFrequency(&qf);
 hr=IDirectDraw_SetDisplayMode(dd,W,H,depth);if(hr){say("== %s: SetDisplayMode(640,480,%lu): %08lX, not run\n",name,depth,(U32)hr);return;}
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);sd.dwFlags=DDSD_CAPS|DDSD_BACKBUFFERCOUNT;sd.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX;sd.dwBackBufferCount=backs;
 hr=IDirectDraw_CreateSurface(dd,&sd,&prim,0);if(hr){say("== %s: CreateSurface(flip chain, %lu back): %08lX, not run\n",name,backs,(U32)hr);fails++;return;}
 caps.dwCaps=DDSCAPS_BACKBUFFER;hr=IDirectDrawSurface_GetAttachedSurface(prim,&caps,&back);if(hr){say("== %s: GetAttachedSurface: %08lX\n",name,(U32)hr);fails++;goto out;}
 bpp=depth;
 if(depth==8){PALETTEENTRY pe[256];for(i=0;i<256;i++){pe[i].peRed=(BYTE)i;pe[i].peGreen=(BYTE)(255-i);pe[i].peBlue=(BYTE)(i*7);pe[i].peFlags=0;}
  pe[10].peRed=40;pe[10].peGreen=60;pe[10].peBlue=120;pe[200].peRed=250;pe[200].peGreen=220;pe[200].peBlue=30;pe[201].peRed=220;pe[201].peGreen=30;pe[201].peBlue=30;
  if(!IDirectDraw_CreatePalette(dd,DDPCAPS_8BIT|DDPCAPS_ALLOW256,pe,&pal,0))IDirectDrawSurface_SetPalette(prim,pal);c_bg=10;c_spr=200;c_piece=201;}
 else {c_bg=0x2A0F;c_spr=0xFEE0;c_piece=0xF8C3;}
 /* every buffer of the chain drawn whole once, in turn, so each holds a known frame: buffer k holds frame k-(B+1) (none drawn: -1) */
 for(k=0;k<(int)backs+1;k++){
  memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);
  if(IDirectDrawSurface_Lock(back,0,&sd,DDLOCK_WAIT,0)){lockfail++;continue;}
  {unsigned char *p=(unsigned char*)sd.lpSurface;U32 y;for(y=0;y<H;y++)memset(p+y*sd.lPitch,depth==8?(int)c_bg:0,W*depth/8);
   if(depth!=8)for(y=0;y<H;y++){U32 x;for(x=0;x<W;x++)put(p+y*sd.lPitch,x,c_bg);}
   band_draw_full(p,sd.lPitch,-1);stamp_put(p,0xFFFF);
   if(nslot<NSLOT){slot[nslot].addr=(U32)p;slot[nslot].last=-1;nslot++;}}
  IDirectDrawSurface_Unlock(back,0);
  if(IDirectDrawSurface_Flip(prim,0,DDFLIP_WAIT))flipfail++;
 }
 t0=GetTickCount();
 for(f=0;f<240;f++){
  unsigned char *p;int si=-1,last;
  pump();
  memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);
  QueryPerformanceCounter(&a);hr=IDirectDrawSurface_Lock(back,0,&sd,DDLOCK_WAIT,0);QueryPerformanceCounter(&b2);
  tl+=(double)(b2.QuadPart-a.QuadPart)*1000.0/(double)qf.QuadPart;locks++;
  if(hr){lockfail++;IDirectDrawSurface_Flip(prim,0,DDFLIP_WAIT);continue;}
  p=(unsigned char*)sd.lpSurface;
  for(k=0;k<nslot;k++)if(slot[k].addr==(U32)p)si=k;
  if(si<0){if(nslot<NSLOT){si=nslot++;slot[si].addr=(U32)p;slot[si].last=-1;}else{changed++;si=0;}say("   %s: frame %d: a buffer not in the chain's list (%08lX)\n",name,f,(U32)p);}
  last=slot[si].last;
  {int st=stamp_get(p);U32 bb=band_bad(p,sd.lPitch,last);
   if(st!=(last<0?0xFFFF:last)||bb){changed++;bad_px+=bb;if(changed<=8)say("   %s: frame %d: buffer %08lX should hold frame %d; its stamp reads %d, %lu band pixels differ\n",name,f,(U32)p,last,st,bb);}}
  if(f>=(int)backs+1&&last!=f-(int)(backs+1)){outturn++;if(outturn<=8)say("   %s: frame %d: buffer %08lX last held frame %d, the chain's turn says %d\n",name,f,(U32)p,last,f-(int)(backs+1));}
  /* redraw only what changed: as the game, from the frame the buffer last held */
  band_erase(p,sd.lPitch,last);band_sprite(p,sd.lPitch,f);stamp_put(p,f);slot[si].last=f;
  IDirectDrawSurface_Unlock(back,0);
  /* the game's many small Locks: eight pieces of a second band, each its own Lock of a rectangle */
  for(i=0;i<8;i++){RECT rc;rc.left=40+i*70;rc.top=PIECE_Y;rc.right=rc.left+60;rc.bottom=PIECE_Y+24;
   memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);
   QueryPerformanceCounter(&a);hr=IDirectDrawSurface_Lock(back,&rc,&sd,DDLOCK_WAIT,0);QueryPerformanceCounter(&b2);
   tl+=(double)(b2.QuadPart-a.QuadPart)*1000.0/(double)qf.QuadPart;locks++;
   if(hr){lockfail++;continue;}
   {U32 x,y;for(y=0;y<24;y++)for(x=0;x<60;x++)put((unsigned char*)sd.lpSurface+y*sd.lPitch,x,((x+y+f)&8)?c_piece:c_bg);}
   IDirectDrawSurface_Unlock(back,0);}
  hr=IDirectDrawSurface_Flip(prim,0,flipflags);
  if(hr==DDERR_WASSTILLDRAWING){waited++;hr=IDirectDrawSurface_Flip(prim,0,DDFLIP_WAIT);}
  if(hr){flipfail++;if(flipfail<=4)say("   %s: frame %d: Flip %08lX\n",name,f,(U32)hr);continue;}
  {U32 off;if(!vxd_display(&off)||!fb_lin)dispunk++;
   else if(off!=(U32)p-fb_lin){dispwrong++;if(dispwrong<=8)say("   %s: frame %d: the display shows offset %08lX, the buffer just drawn is at %08lX\n",name,f,off,(U32)p-fb_lin);}}
 }
 say("== %s: 240 frames in %.1f s; buffers seen %d; changed behind the test's back %lu (%lu band pixels); out of turn %lu; display wrong %lu%s; Lock failures %lu, Flip failures %lu; %lu Locks, %.3f ms each on average\n",
     name,(GetTickCount()-t0)/1000.0,nslot,changed,bad_px,outturn,dispwrong,dispunk?" (the display not readable)":"",lockfail,flipfail,locks,locks?tl/locks:0.0);
 if(changed||outturn||dispwrong||lockfail||flipfail)fails++;
out:
 if(pal){IDirectDrawSurface_SetPalette(prim,0);IDirectDrawPalette_Release(pal);}
 if(back)IDirectDrawSurface_Release(back);
 if(prim)IDirectDrawSurface_Release(prim);
}

int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int sh) {
 char path[MAX_PATH],*q;WNDCLASS wc;HMODULE h;HRESULT (WINAPI *create)(GUID*,LPDIRECTDRAW*,IUnknown*);LPDIRECTDRAW dd=0;HRESULT hr;
 static const U32 dep[2]={16,8},bk[2]={1,2},fl[2]={DDFLIP_WAIT,DDFLIP_WAIT|0x00000008UL};int a,b,c;
 (void)hp;(void)cmd;(void)sh;
 GetModuleFileName(0,path,MAX_PATH);q=strrchr(path,'\\');strcpy(q?q+1:path,"VXFLIPCHK.TXT");logf=fopen(path,"w");
 say("VXFLIPCHK v1.1: a CPU-drawn DirectDraw menu (partial redraws, a flip a frame) with every buffer and the display address checked\n");
 vxd=CreateFile("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);
 if(vxd!=INVALID_HANDLE_VALUE){vxs s;U32 got=0;memset(&s,0,sizeof(s));if(DeviceIoControl(vxd,VX_IOCTL_STATUS,0,0,&s,sizeof(s),&got,0))fb_lin=s.fb_linear;say("the driver's VxD: frame buffer at %08lX\n",fb_lin);}
 else say("the VIA Chrome9 VxD does not answer: the display address is not checked\n");
 h=LoadLibrary("ddraw.dll");create=h?(void*)GetProcAddress(h,"DirectDrawCreate"):0;
 if(!create||create(0,&dd,0)||!dd){say("DirectDrawCreate failed\n");if(logf)fclose(logf);return 1;}
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=hi;wc.lpszClassName="VXFLIPCHK";wc.hbrBackground=0;RegisterClass(&wc);
 wnd=CreateWindowEx(WS_EX_TOPMOST,"VXFLIPCHK","VXFLIPCHK",WS_POPUP|WS_VISIBLE,0,0,W,H,0,0,hi,0);
 hr=IDirectDraw_SetCooperativeLevel(dd,wnd,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN);if(hr){say("SetCooperativeLevel: %08lX\n",(U32)hr);fails++;}
 else for(a=0;a<2;a++)for(b=0;b<2;b++)for(c=0;c<2;c++){char n[96];sprintf(n,"%lu bits, %lu back buffer%s, %s",dep[a],bk[b],bk[b]>1?"s":"",c?"WAIT|NOVSYNC":"WAIT");run(dd,dep[a],bk[b],fl[c],n);}
 IDirectDraw_RestoreDisplayMode(dd);IDirectDraw_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL);IDirectDraw_Release(dd);
 DestroyWindow(wnd);if(vxd!=INVALID_HANDLE_VALUE)CloseHandle(vxd);
 say("%s\n",fails?"FAILED: see the counts above":"PASS: every buffer held what was drawn into it, in turn, and the display showed the buffer just flipped");
 if(logf)fclose(logf);
 return fails?1:0;
}
