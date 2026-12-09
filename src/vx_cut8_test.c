/* VXCUT8 v1.2 (2026-11-25): T7-T9, the game's own screen. VXSMKLOG in Jedi Knight showed SmackToBuffer given buffer 0 on every frame without a
 * new palette: the game's Lock of its screen failed (its lock code leaves the address 0 on any error but DDERR_SURFACELOST, which it retries).
 * The game makes its screen (426280) with caps 0x2218, PRIMARYSURFACE|FLIP|COMPLEX|3DDEVICE and one back buffer, when its 3D mode is on (0x2200
 * without the chain otherwise); T1-T6 used a plain primary. T7: that chain, flipped a few times as a menu does, then the game's sequence on the
 * front buffer; every Lock result that is not DD_OK is logged with its code. T8: the same without the flips. T9: 0x2200, a primary with the
 * 3D flag and no chain.
 * VXCUT8 v1.1 (2026-11-25): T5 and T6 added. v1.0's T2-T4 locked the screen to check it after every frame, and that lock waits for the engine,
 * so a copy still running when the game's next lock starts could not show. T5 and T6 run the game's sequence at full speed with no check until the
 * last frame (then the whole video area once): a block written while an earlier BltFast is still copying, and later undone by it, stays wrong there.
 * VXCUT8 v1.0 (driver .794 line, 2026-11-25): Jedi Knight's cutscene path in DirectDraw at 256 colours, step by step, checked.
 * Read from JKDEMO.EXE (the frame loop at 426C80, Smacker 2.2i's SmackToBuffer + SmackDoFrame): the game runs full-screen 640x480x8 with a primary
 * surface and a 640x300 video-memory surface. A frame WITHOUT a new palette is decoded straight into the locked primary at (x, y): only the changed
 * blocks are written. A frame WITH a new palette (the first frame, scene cuts, fades) does:
 *   1. the work surface ->BltFast(0, 0, primary, video rectangle, DDBLTFAST_WAIT)   (the screen's current picture into the work surface)
 *   2. Lock(work surface, DDLOCK_WAIT), the changed blocks written, Unlock
 *   3. WaitForVerticalBlank, the palette set
 *   4. primary->BltFast(x, y, work surface, its whole rectangle, DDBLTFAST_WAIT)
 * This program does the same with a known picture (4x4 blocks, about one in five changed a frame, a new palette every 8th frame) and checks:
 *   T1  BltFast primary -> work surface alone, 640x300 at 8 bits: every pixel; the columns copied right
 *   T2  the game's sequence with nothing in between (as the game: a race between an engine copy and a CPU write shows here), the screen checked
 *       after each frame
 *   T3  the same with a check after every step (each check locks, so the engine is idle before the next step): if T2 fails and T3 passes, the
 *       driver lets a lock start before an earlier copy has finished
 *   T4  T2 with the video at (0, 90) of the screen (centred, as the game) instead of (0, 0)
 * The work surface is filled with a pattern (0xEE) first, so a part never copied shows. Unattended: run it, read VXCUT8.TXT (VXCUT8.RES says
 * RUNNING until it ends). Esc stops. */
#define COBJMACROS
#define DIRECTDRAW_VERSION 0x0300
#include <windows.h>
#include <ddraw.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <io.h>

#define VW 640
#define VH 300
#define FRAMES 48
typedef HRESULT (WINAPI *CREATE)(GUID *,LPDIRECTDRAW *,IUnknown *);
static FILE *lf; static int aborted; static HWND wnd; static DWORD seed;
static LPDIRECTDRAW dd; static LPDIRECTDRAWSURFACE prim,work; static LPDIRECTDRAWPALETTE pal;
static BYTE vid[VH][VW]; /* what the video area must show */
static BYTE chg[VH/4][VW/4];
static long lockfail; static HRESULT lastfail;

static void logline(const char *fmt,...) {va_list a; if(!lf) return; va_start(a,fmt); vfprintf(lf,fmt,a); va_end(a); fflush(lf); _commit(_fileno(lf));}
static void finish(const char *res) {FILE *f=fopen("VXCUT8.RES","w"); if(f) {fprintf(f,"%s\n",res); fclose(f);}}
static int pump(void) {MSG m; while(PeekMessage(&m,NULL,0,0,PM_REMOVE)) {TranslateMessage(&m); DispatchMessage(&m);} if(GetAsyncKeyState(VK_ESCAPE)&0x8000) aborted=1; return !aborted;}
static DWORD rnd(void) {seed=seed*1103515245UL+12345UL; return seed>>8;}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {if(m==WM_ERASEBKGND) return 1; return DefWindowProc(h,m,w,l);}
static BYTE pic(int x,int y,int f) {return (BYTE)(((x>>2)*7+(y>>2)*13+f*29+((x^y)&3))&0xFF);}
static int hr_ok(const char *what,HRESULT hr) {if(FAILED(hr)) logline("   %s failed: %08lX\n",what,(unsigned long)hr); return SUCCEEDED(hr);}
static void set_palette(int f) {
 PALETTEENTRY pe[256]; int i,k=(f/8)%4+1;
 for(i=0;i<256;i++) {pe[i].peRed=(BYTE)((i*97+31)*k/4); pe[i].peGreen=(BYTE)((i*57+200)*k/4); pe[i].peBlue=(BYTE)((i*151+7)*k/4); pe[i].peFlags=0;}
 IDirectDrawPalette_SetEntries(pal,0,0,256,pe);
}
/* fill a locked surface's rectangle with a value */
static int fill(LPDIRECTDRAWSURFACE s,int x0,int y0,int w,int h,BYTE v) {
 DDSURFACEDESC d; int y;
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d);
 if(!hr_ok("Lock (fill)",IDirectDrawSurface_Lock(s,NULL,&d,DDLOCK_WAIT,NULL))) return 0;
 for(y=0;y<h;y++) memset((BYTE *)d.lpSurface+(size_t)(y0+y)*d.lPitch+x0,v,(size_t)w);
 IDirectDrawSurface_Unlock(s,NULL); return 1;
}
/* compare a surface's rectangle at (x0, y0) with vid; widen the box; returns the wrong pixels (-1: lock failed) */
static long compare(LPDIRECTDRAWSURFACE s,int x0,int y0,int *l,int *t,int *r,int *b,int *goodcols) {
 DDSURFACEDESC d; int x,y,gc=VW; long bad=0;
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d);
 if(!hr_ok("Lock (read)",IDirectDrawSurface_Lock(s,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,NULL))) return -1;
 for(y=0;y<VH;y++) {
  BYTE *p=(BYTE *)d.lpSurface+(size_t)(y0+y)*d.lPitch+x0;
  for(x=0;x<VW;x++) if(p[x]!=vid[y][x]) {bad++; if(x<gc) gc=x; if(x<*l) *l=x; if(y<*t) *t=y; if(x>*r) *r=x; if(y>*b) *b=y;}
 }
 IDirectDrawSurface_Unlock(s,NULL);
 if(goodcols&&gc<*goodcols) *goodcols=gc;
 return bad;
}
/* the changed blocks of frame f into vid and into a locked surface at (x0, y0) */
static int decode(LPDIRECTDRAWSURFACE s,int x0,int y0,int f) {
 DDSURFACEDESC d; int bx,by,x,y;
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d);
 {HRESULT h=IDirectDrawSurface_Lock(s,NULL,&d,DDLOCK_WAIT,NULL); if(FAILED(h)) {if(!lockfail) logline("   Lock (decode) of the %s failed: %08lX\n",s==prim?"screen":"work surface",(unsigned long)h); lockfail++; lastfail=h; return 0;}}
 for(by=0;by<VH/4;by++) for(bx=0;bx<VW/4;bx++) if(chg[by][bx]) for(y=0;y<4;y++) {
  BYTE *p=(BYTE *)d.lpSurface+(size_t)(y0+by*4+y)*d.lPitch+x0+bx*4;
  for(x=0;x<4;x++) p[x]=vid[by*4+y][bx*4+x]=pic(bx*4+x,by*4+y,f);
 }
 IDirectDrawSurface_Unlock(s,NULL); return 1;
}
static int game2(char id,const char *what,int vy,int stepcheck,int each) {
 int f,bx,by,l=VW,t=VH,r=-1,b=-1,badf=0,firstf=-1,gc=VW,sl=VW,st=VH,sr=-1,sb=-1,stepbad=0; long bad=0,n; RECT rc;
 seed=4321; memset(vid,0,sizeof(vid));
 fill(prim,0,0,VW,480,0); fill(work,0,0,VW,VH,0xEE);
 for(f=0;f<FRAMES&&pump();f++) {
  memset(chg,0,sizeof(chg));
  for(by=0;by<VH/4;by++) for(bx=0;bx<VW/4;bx++) if(f==0||rnd()%5==0) chg[by][bx]=1;
  if(f%8==0) { /* a frame with a new palette: the game's four steps */
   SetRect(&rc,0,vy,VW,vy+VH);
   if(!hr_ok("BltFast (screen to work)",IDirectDrawSurface_BltFast(work,0,0,prim,&rc,DDBLTFAST_WAIT|DDBLTFAST_NOCOLORKEY))) return 0;
   if(stepcheck) {n=compare(work,0,0,&sl,&st,&sr,&sb,NULL); if(n) stepbad++;}
   if(!decode(work,0,0,f)) {int x,y; for(by=0;by<VH/4;by++) for(bx=0;bx<VW/4;bx++) if(chg[by][bx]) for(y=0;y<4;y++) for(x=0;x<4;x++) vid[by*4+y][bx*4+x]=pic(bx*4+x,by*4+y,f);}
   if(stepcheck) {n=compare(work,0,0,&sl,&st,&sr,&sb,NULL); if(n) stepbad++;}
   IDirectDraw_WaitForVerticalBlank(dd,DDWAITVB_BLOCKBEGIN,NULL); set_palette(f);
   SetRect(&rc,0,0,VW,VH);
   if(!hr_ok("BltFast (work to screen)",IDirectDrawSurface_BltFast(prim,0,vy,work,&rc,DDBLTFAST_WAIT|DDBLTFAST_NOCOLORKEY))) return 0;
  } else if(!decode(prim,0,vy,f)) { /* as the game: the frame is not drawn */
   int x,y; for(by=0;by<VH/4;by++) for(bx=0;bx<VW/4;bx++) if(chg[by][bx]) for(y=0;y<4;y++) for(x=0;x<4;x++) vid[by*4+y][bx*4+x]=pic(bx*4+x,by*4+y,f); /* what it should have shown */
  }
  if(each||f==FRAMES-1) {
   n=compare(prim,0,vy,&l,&t,&r,&b,&gc); if(n<0) return 0;
   if(n) {badf++; bad+=n; if(firstf<0) firstf=f;}
  }
  if(each) Sleep(10);
 }
 if(aborted) {logline("%c  %s: stopped by Esc\n",id,what); return 0;}
 if(lockfail) logline("   %ld Locks failed (the last %08lX)\n",lockfail,(unsigned long)lastfail);
 lockfail=0;
 if(!badf) logline("%c  %s: PASS (%d frames)\n",id,what,FRAMES);
 else logline("%c  %s: WRONG in %d of %d frames (first frame %d), %ld wrong pixels within x %d-%d, y %d-%d; the first wrong column %d\n",id,what,badf,FRAMES,firstf,bad,l,r,t,b,gc);
 if(stepcheck&&stepbad) logline("   the work surface was wrong after %d steps, within x %d-%d, y %d-%d\n",stepbad,sl,sr,st,sb);
 return badf==0;
}
static int game(char id,const char *what,int vy,int stepcheck) {return game2(id,what,vy,stepcheck,1);}
static int make_screen(DWORD caps,int backbuffers,int flips) {
 DDSURFACEDESC d; int i;
 if(work) {IDirectDrawSurface_Release(work); work=NULL;} if(prim) {IDirectDrawSurface_Release(prim); prim=NULL;}
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d); d.dwFlags=DDSD_CAPS|(backbuffers?DDSD_BACKBUFFERCOUNT:0); d.ddsCaps.dwCaps=caps; d.dwBackBufferCount=backbuffers;
 if(!hr_ok("CreateSurface (screen)",IDirectDraw_CreateSurface(dd,&d,&prim,NULL))) return 0;
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d); IDirectDrawSurface_GetSurfaceDesc(prim,&d);
 logline("   screen made with caps %08lX: it reports caps %08lX, pitch %ld\n",caps,d.ddsCaps.dwCaps,(long)d.lPitch);
 IDirectDrawSurface_SetPalette(prim,pal);
 for(i=0;i<flips;i++) {HRESULT h=IDirectDrawSurface_Flip(prim,NULL,DDFLIP_WAIT); if(FAILED(h)) {logline("   Flip %d failed: %08lX\n",i,(unsigned long)h); break;}}
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d); d.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT; d.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN; d.dwWidth=VW; d.dwHeight=VH;
 return hr_ok("CreateSurface (work 640x300)",IDirectDraw_CreateSurface(dd,&d,&work,NULL));
}
static int t1(void) { /* BltFast primary -> work alone */
 int x,y,l=VW,t=VH,r=-1,b=-1,gc=VW,rows[8]={0}; long n; RECT rc; DDSURFACEDESC d;
 for(y=0;y<VH;y++) for(x=0;x<VW;x++) vid[y][x]=pic(x,y,7);
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d);
 if(!hr_ok("Lock (T1 source)",IDirectDrawSurface_Lock(prim,NULL,&d,DDLOCK_WAIT,NULL))) return 0;
 for(y=0;y<VH;y++) memcpy((BYTE *)d.lpSurface+(size_t)(90+y)*d.lPitch,vid[y],VW);
 logline("   primary: pitch %ld bytes\n",(long)d.lPitch);
 IDirectDrawSurface_Unlock(prim,NULL);
 fill(work,0,0,VW,VH,0xEE);
 SetRect(&rc,0,90,VW,90+VH);
 if(!hr_ok("BltFast (T1)",IDirectDrawSurface_BltFast(work,0,0,prim,&rc,DDBLTFAST_WAIT|DDBLTFAST_NOCOLORKEY))) return 0;
 n=compare(work,0,0,&l,&t,&r,&b,&gc);
 (void)rows;
 if(!n) logline("T1 BltFast 640x300 at 8 bits, screen to work surface: PASS\n");
 else logline("T1 BltFast 640x300 at 8 bits, screen to work surface: WRONG, %ld pixels within x %d-%d, y %d-%d (the first wrong column %d)\n",n,l,r,t,b,gc);
 return n==0;
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int show) {
 WNDCLASSA wc; HMODULE mod; CREATE create; DDSURFACEDESC d; PALETTEENTRY pe[256]; int ok=1;
 lf=fopen("VXCUT8.TXT","w"); finish("RUNNING");
 logline("VXCUT8 v1.2: Jedi Knight's cutscene path (DirectDraw, 640x480 at 256 colours, a 640x300 work surface, BltFast and locks)\n");
 memset(&wc,0,sizeof(wc)); wc.lpfnWndProc=wp; wc.hInstance=hi; wc.lpszClassName="VXCUT8"; RegisterClassA(&wc);
 wnd=CreateWindowExA(WS_EX_TOPMOST,"VXCUT8","VXCUT8",WS_POPUP|WS_VISIBLE,0,0,640,480,NULL,NULL,hi,NULL);
 ShowCursor(FALSE); pump();
 mod=LoadLibraryA("DDRAW.DLL"); create=mod?(CREATE)GetProcAddress(mod,"DirectDrawCreate"):NULL;
 if(!create||!hr_ok("DirectDrawCreate",create(NULL,&dd,NULL))) {finish("FAILED"); return 1;}
 if(!hr_ok("SetCooperativeLevel",IDirectDraw_SetCooperativeLevel(dd,wnd,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN))||
    !hr_ok("SetDisplayMode 640x480x8",IDirectDraw_SetDisplayMode(dd,640,480,8))) {finish("FAILED"); return 1;}
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d); d.dwFlags=DDSD_CAPS; d.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE;
 if(!hr_ok("CreateSurface (primary)",IDirectDraw_CreateSurface(dd,&d,&prim,NULL))) {finish("FAILED"); return 1;}
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d); d.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT; d.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN; d.dwWidth=VW; d.dwHeight=VH;
 if(!hr_ok("CreateSurface (work 640x300)",IDirectDraw_CreateSurface(dd,&d,&work,NULL))) {finish("FAILED"); return 1;}
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d); IDirectDrawSurface_GetSurfaceDesc(work,&d);
 logline("   work surface: %s, pitch %ld bytes\n",(d.ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)?"video memory":"system memory",(long)d.lPitch);
 memset(pe,0,sizeof(pe));
 if(!hr_ok("CreatePalette",IDirectDraw_CreatePalette(dd,DDPCAPS_8BIT|DDPCAPS_ALLOW256,pe,&pal,NULL))) {finish("FAILED"); return 1;}
 IDirectDrawSurface_SetPalette(prim,pal); set_palette(0);
 if(!aborted) ok&=t1();
 if(!aborted) ok&=game('2',"T2 the game's sequence, video at (0, 0), no checks between steps",0,0);
 if(!aborted) ok&=game('3',"T3 the same with a check after every step",0,1);
 if(!aborted) ok&=game('4',"T4 the game's sequence, video at (0, 90)",90,0);
 if(!aborted) ok&=game2('5',"T5 the game's sequence at full speed, video at (0, 0), checked only after the last frame",0,0,0);
 if(!aborted) ok&=game2('6',"T6 the same, video at (0, 90)",90,0,0);
 if(!aborted&&make_screen(DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX|DDSCAPS_3DDEVICE,1,5)) ok&=game2('7',"T7 the game's screen (a flip chain with the 3D flag, flipped 5 times first), video at (0, 90)",90,0,1);
 else if(!aborted) {logline("7  T7: the game's screen could not be made\n"); ok=0;}
 if(!aborted&&make_screen(DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX|DDSCAPS_3DDEVICE,1,0)) ok&=game2('8',"T8 the same chain, never flipped",90,0,1);
 else if(!aborted) {logline("8  T8: the chain could not be made\n"); ok=0;}
 if(!aborted&&make_screen(DDSCAPS_PRIMARYSURFACE|DDSCAPS_3DDEVICE,0,0)) ok&=game2('9',"T9 a primary with the 3D flag, no chain (the game's screen without its 3D mode)",90,0,1);
 else if(!aborted) {logline("9  T9: that screen could not be made\n"); ok=0;}
 if(work) IDirectDrawSurface_Release(work); if(pal) IDirectDrawPalette_Release(pal); if(prim) IDirectDrawSurface_Release(prim);
 IDirectDraw_RestoreDisplayMode(dd); IDirectDraw_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL); IDirectDraw_Release(dd);
 DestroyWindow(wnd); ShowCursor(TRUE);
 logline("%s\n",aborted?"stopped by Esc":ok?"ALL PASS":"SOME WRONG (above)");
 finish(aborted?"STOPPED":ok?"PASS":"WRONG"); if(lf) fclose(lf);
 return ok?0:1;
}
