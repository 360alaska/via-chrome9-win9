/* VXSMK8 v1.0 (2026-11-25): Jedi Knight's cutscene playback with the game's own Smacker library and a real video, checked frame by frame.
 * VXCUT8 (the game's DirectDraw steps with a made-up picture) and VXPAL8 (the GDI path) pass on the driver, yet the game's cutscenes and the RAD
 * player show wrong blocks. This plays a real Smacker file through SMACKW32.DLL the way JKDEMO.EXE does (its frame loop at 426C80):
 *   a frame without a new palette: Lock(primary), SmackToBuffer(left 0, top y, pitch 640, height 480, the primary's memory), SmackDoFrame, Unlock;
 *   a frame with a new palette: work->BltFast(0, 0, primary, video rectangle), Lock(work), SmackToBuffer(0, 0, 640, video height), SmackDoFrame,
 *   Unlock, WaitForVerticalBlank, the palette set, primary->BltFast(0, y, work, whole rectangle); then SmackNextFrame.
 * A second handle on the same file decodes every frame into ordinary memory (the reference). After each frame the video area of the screen is
 * compared with the reference, index for index.
 *   Run 1: as the game, the screen checked after every frame (each check waits for the engine)
 *   Run 2: as the game at full speed, checked every 16th frame and after the last
 *   Run 3: as run 1, but every frame decoded into the work surface and copied (no decoding into the primary): tells the two paths apart
 * Needs SMACKW32.DLL and a Smacker file in its folder: VXSMK8 [file.smk] (default SPLASH.SMK). Writes VXSMK8.TXT (VXSMK8.RES says RUNNING until it
 * ends). Esc stops. */
#define COBJMACROS
#define DIRECTDRAW_VERSION 0x0300
#include <windows.h>
#include <ddraw.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <io.h>

typedef HRESULT (WINAPI *CREATE)(GUID *,LPDIRECTDRAW *,IUnknown *);
typedef BYTE *(WINAPI *SOPEN)(const char *,DWORD,DWORD);
typedef void (WINAPI *STOBUF)(BYTE *,DWORD,DWORD,DWORD,DWORD,void *,DWORD);
typedef DWORD (WINAPI *SDOFRAME)(BYTE *);
typedef void (WINAPI *SNEXT)(BYTE *);
typedef void (WINAPI *SCLOSE)(BYTE *);
static SOPEN s_open; static STOBUF s_tobuf; static SDOFRAME s_do; static SNEXT s_next; static SCLOSE s_close;
/* the Smack structure as JKDEMO.EXE reads it: width at 4, height at 8, frames at 0x0C, NewPalette at 0x68, Palette (768 bytes) at 0x6C,
 * the current frame at 0x374 */
#define SW(s) (*(DWORD *)((s)+4))
#define SH(s) (*(DWORD *)((s)+8))
#define SFRAMES(s) (*(DWORD *)((s)+0x0C))
#define SNEWPAL(s) (*(DWORD *)((s)+0x68))
#define SPAL(s) ((BYTE *)((s)+0x6C))

static FILE *lf; static int aborted; static HWND wnd;
static LPDIRECTDRAW dd; static LPDIRECTDRAWSURFACE prim,work; static LPDIRECTDRAWPALETTE pal;
static BYTE *ref; static DWORD vw,vh; static int shown;
static void logline(const char *fmt,...) {va_list a; if(!lf) return; va_start(a,fmt); vfprintf(lf,fmt,a); va_end(a); fflush(lf); _commit(_fileno(lf));}
static void finish(const char *res) {FILE *f=fopen("VXSMK8.RES","w"); if(f) {fprintf(f,"%s\n",res); fclose(f);}}
static int pump(void) {MSG m; while(PeekMessage(&m,NULL,0,0,PM_REMOVE)) {TranslateMessage(&m); DispatchMessage(&m);} if(GetAsyncKeyState(VK_ESCAPE)&0x8000) aborted=1; return !aborted;}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {if(m==WM_ERASEBKGND) return 1; return DefWindowProc(h,m,w,l);}
static int hr_ok(const char *what,HRESULT hr) {if(FAILED(hr)) logline("   %s failed: %08lX\n",what,(unsigned long)hr); return SUCCEEDED(hr);}
static void set_palette(BYTE *s) {
 PALETTEENTRY pe[256]; BYTE *p=SPAL(s); int i;
 for(i=0;i<256;i++) {pe[i].peRed=p[i*3]; pe[i].peGreen=p[i*3+1]; pe[i].peBlue=p[i*3+2]; pe[i].peFlags=0;}
 IDirectDrawPalette_SetEntries(pal,0,0,256,pe);
}
static long compare(int vy,int f,int *l,int *t,int *r,int *b) {
 DDSURFACEDESC d; DWORD x,y; long bad=0;
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d);
 if(!hr_ok("Lock (read)",IDirectDrawSurface_Lock(prim,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,NULL))) return -1;
 for(y=0;y<vh;y++) {
  BYTE *p=(BYTE *)d.lpSurface+(size_t)(vy+y)*d.lPitch, *q=ref+(size_t)y*vw;
  for(x=0;x<vw;x++) if(p[x]!=q[x]) {
   bad++; if((int)x<*l) *l=x; if((int)y<*t) *t=y; if((int)x>*r) *r=x; if((int)y>*b) *b=y;
   if(shown<5) {shown++; logline("   frame %d: wrong pixel x %lu y %lu: %u on the screen, %u decoded\n",f,x,y,p[x],q[x]);}
  }
 }
 IDirectDrawSurface_Unlock(prim,NULL);
 return bad;
}
static int lock_decode(LPDIRECTDRAWSURFACE s,BYTE *smk,DWORD top,DWORD height) {
 DDSURFACEDESC d;
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d);
 if(!hr_ok("Lock (decode)",IDirectDrawSurface_Lock(s,NULL,&d,DDLOCK_WAIT,NULL))) return 0;
 s_tobuf(smk,0,top,vw,height,d.lpSurface,0); /* the game passes width x bytes as the pitch */
 s_do(smk);
 IDirectDrawSurface_Unlock(s,NULL); return 1;
}
static int run(int id,const char *what,const char *file,int every,int allwork) {
 BYTE *g,*r; DWORD f,n; int vy,l,t,rr,b,badf=0,firstf=-1,palf=0,badpal=0; long bad=0,k; RECT rc; DDSURFACEDESC d;
 g=s_open(file,0,(DWORD)-1); r=s_open(file,0,(DWORD)-1);
 if(!g||!r) {logline("%d  %s: %s could not be opened\n",id,what,file); return 0;}
 vw=SW(g); vh=SH(g); n=SFRAMES(g); vy=(int)(480-vh)/2; if(vy<0) vy=0;
 if(vw!=640||vh>480) {logline("%d  %s: the video is %lux%lu (this test takes 640 wide, up to 480 high)\n",id,what,vw,vh); s_close(g); s_close(r); return 0;}
 ref=(BYTE *)malloc((size_t)vw*vh); memset(ref,0,(size_t)vw*vh); shown=0; l=vw; t=vh; rr=-1; b=-1;
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d);
 if(hr_ok("Lock (clear)",IDirectDrawSurface_Lock(prim,NULL,&d,DDLOCK_WAIT,NULL))) {DWORD y; for(y=0;y<480;y++) memset((BYTE *)d.lpSurface+(size_t)y*d.lPitch,0,640); IDirectDrawSurface_Unlock(prim,NULL);}
 if(hr_ok("Lock (work)",IDirectDrawSurface_Lock(work,NULL,&d,DDLOCK_WAIT,NULL))) {DWORD y; for(y=0;y<vh;y++) memset((BYTE *)d.lpSurface+(size_t)y*d.lPitch,0xEE,vw); IDirectDrawSurface_Unlock(work,NULL);}
 for(f=0;f<n&&pump();f++) {
  int newpal=SNEWPAL(g)?1:0;
  s_tobuf(r,0,0,vw,vh,ref,0); s_do(r); /* the reference */
  if(newpal||allwork) {
   SetRect(&rc,0,vy,vw,vy+vh);
   if(!hr_ok("BltFast (screen to work)",IDirectDrawSurface_BltFast(work,0,0,prim,&rc,DDBLTFAST_WAIT|DDBLTFAST_NOCOLORKEY))) break;
   if(!lock_decode(work,g,0,vh)) break;
   if(newpal) {IDirectDraw_WaitForVerticalBlank(dd,DDWAITVB_BLOCKBEGIN,NULL); set_palette(g); palf++;}
   SetRect(&rc,0,0,vw,vh);
   if(!hr_ok("BltFast (work to screen)",IDirectDrawSurface_BltFast(prim,0,vy,work,&rc,DDBLTFAST_WAIT|DDBLTFAST_NOCOLORKEY))) break;
  } else if(!lock_decode(prim,g,vy,480)) break;
  if(!every||(f%every)==0||f==n-1) {
   k=compare(vy,(int)f,&l,&t,&rr,&b); if(k<0) break;
   if(k) {badf++; bad+=k; if(firstf<0) firstf=(int)f; if(newpal) badpal++;}
  }
  s_next(g); s_next(r);
 }
 s_close(g); s_close(r); free(ref); ref=NULL;
 if(aborted) {logline("%d  %s: stopped by Esc\n",id,what); return 0;}
 if(!badf) logline("%d  %s: PASS (%lu frames, %d with a new palette)\n",id,what,n,palf);
 else logline("%d  %s: WRONG in %d of the frames checked (first frame %d; %d of them frames with a new palette), %ld wrong pixels within x %d-%d, y %d-%d of the %lux%lu video; %d frames with a new palette in all\n",id,what,badf,firstf,badpal,bad,l,rr,t,b,vw,vh,palf);
 return badf==0;
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cmd,int show) {
 WNDCLASSA wc; HMODULE mod,sm; CREATE create; DDSURFACEDESC d; PALETTEENTRY pe[256]; int ok=1; char file[MAX_PATH];
 lf=fopen("VXSMK8.TXT","w"); finish("RUNNING");
 logline("VXSMK8 v1.0: Jedi Knight's cutscene playback with SMACKW32.DLL and a real video (DirectDraw, 640x480 at 256 colours)\n");
 while(*cmd==' ') cmd++;
 strncpy(file,*cmd?cmd:"SPLASH.SMK",sizeof(file)-1); file[sizeof(file)-1]=0;
 { char *e=file+strlen(file); while(e>file&&e[-1]==' ') *--e=0; }
 sm=LoadLibraryA("SMACKW32.DLL");
 if(sm) {s_open=(SOPEN)GetProcAddress(sm,"_SmackOpen@12"); s_tobuf=(STOBUF)GetProcAddress(sm,"_SmackToBuffer@28"); s_do=(SDOFRAME)GetProcAddress(sm,"_SmackDoFrame@4"); s_next=(SNEXT)GetProcAddress(sm,"_SmackNextFrame@4"); s_close=(SCLOSE)GetProcAddress(sm,"_SmackClose@4");}
 if(!sm||!s_open||!s_tobuf||!s_do||!s_next||!s_close) {logline("SMACKW32.DLL (with SmackOpen, SmackToBuffer, SmackDoFrame, SmackNextFrame, SmackClose) must be in this folder\n"); finish("FAILED"); return 1;}
 logline("   video: %s\n",file);
 memset(&wc,0,sizeof(wc)); wc.lpfnWndProc=wp; wc.hInstance=hi; wc.lpszClassName="VXSMK8"; RegisterClassA(&wc);
 wnd=CreateWindowExA(WS_EX_TOPMOST,"VXSMK8","VXSMK8",WS_POPUP|WS_VISIBLE,0,0,640,480,NULL,NULL,hi,NULL);
 ShowCursor(FALSE); pump();
 mod=LoadLibraryA("DDRAW.DLL"); create=mod?(CREATE)GetProcAddress(mod,"DirectDrawCreate"):NULL;
 if(!create||!hr_ok("DirectDrawCreate",create(NULL,&dd,NULL))) {finish("FAILED"); return 1;}
 if(!hr_ok("SetCooperativeLevel",IDirectDraw_SetCooperativeLevel(dd,wnd,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN))||
    !hr_ok("SetDisplayMode 640x480x8",IDirectDraw_SetDisplayMode(dd,640,480,8))) {finish("FAILED"); return 1;}
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d); d.dwFlags=DDSD_CAPS; d.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE;
 if(!hr_ok("CreateSurface (primary)",IDirectDraw_CreateSurface(dd,&d,&prim,NULL))) {finish("FAILED"); return 1;}
 memset(&d,0,sizeof(d)); d.dwSize=sizeof(d); d.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT; d.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN; d.dwWidth=640; d.dwHeight=480;
 if(!hr_ok("CreateSurface (work)",IDirectDraw_CreateSurface(dd,&d,&work,NULL))) {finish("FAILED"); return 1;}
 memset(pe,0,sizeof(pe));
 if(!hr_ok("CreatePalette",IDirectDraw_CreatePalette(dd,DDPCAPS_8BIT|DDPCAPS_ALLOW256,pe,&pal,NULL))) {finish("FAILED"); return 1;}
 IDirectDrawSurface_SetPalette(prim,pal);
 if(!aborted) ok&=run(1,"as the game, checked after every frame",file,1,0);
 if(!aborted) ok&=run(2,"as the game at full speed, checked every 16th frame",file,16,0);
 if(!aborted) ok&=run(3,"every frame through the work surface and BltFast, checked after every frame",file,1,1);
 if(work) IDirectDrawSurface_Release(work); if(pal) IDirectDrawPalette_Release(pal); if(prim) IDirectDrawSurface_Release(prim);
 IDirectDraw_RestoreDisplayMode(dd); IDirectDraw_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL); IDirectDraw_Release(dd);
 DestroyWindow(wnd); ShowCursor(TRUE);
 logline("%s\n",aborted?"stopped by Esc":ok?"ALL PASS":"SOME WRONG (above)");
 finish(aborted?"STOPPED":ok?"PASS":"WRONG"); if(lf) fclose(lf);
 return ok?0:1;
}
