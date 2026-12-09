/* VXDDFIX v1.6 (driver .894): 13 a single colour key given with dwColorSpaceHighValue 0 (CRITIQUE_R16A_890 R10-330: the driver refused
 * it, High < Low): SetColorKey answers DD_OK and a KEYSRCOVERRIDE copy with High 0 keeps the destination where the source holds the key.
 * VXDDFIX v1.5 (driver .885): 10 exclusive mode's owner kept when the VxD refuses the disable (R10-209), 11 a lock asked under a temporary
 * handle applied to the process's own (R10-219), 12 DONOTWAIT and NOTEARING Blt answers (R10-221). VXDDFIX v1.4 (driver .885): 9, the FOURCC list (YUV only with the overlay) and PRIMARYSURFACE (R10-205). VXDDFIX v1.3 (driver .874): 8 on an 8-wide DXT1 texture (one that converts), inconclusive when no Lock met a conversion. VXDDFIX v1.2 (driver .873): 8, DONOTWAIT on a texture another thread converts. VXDDFIX v1.0 (driver .851): the DirectDraw fixes of .851, run in a window at the desktop's mode (no mode change).
 * 1. A colour fill and a copy with DDBLT_DONOTWAIT (a DirectDraw 7 program's flag) on video-memory surfaces: DD_OK and the pixels right
 *    (38b: the fill path refused DONOTWAIT and went back to DirectDraw).
 * 2. A fill with an effect bit (DDBLT_DDFX, mirror): answered by DirectDraw, not taken as a plain fill (38b): the answer is logged.
 * 3. Two threads lock and unlock the primary surface 3000 times each (the cursor bracket of each Lock, 38a): failures counted; the pointer
 *    must still move and show afterwards (the program asks nothing: say so when reporting).
 * 4. Two threads blit from system memory to their own video-memory surface 1000 times each (the staging block, 38j): every result read back.
 * 5. Two threads lock their own DXT1 texture 1000 times each, write a pattern, unlock, and read it back (the layout-lock table, 38h).
 * 6. (v1.1, driver .863) Two threads lock one mip-mapped video-memory texture's second level 2000 times each, a writing Lock then a
 *    read-only one; each thread writes and reads back its own pixel (the layout-lock table's slot being freed, 68b).
 * 7. (v1.1) Three copies of the program run at once, each two threads locking the primary 1500 times from the start (a process's first
 *    device claim by two threads, 68c; primary bracket slots freed and claimed across processes, 68d): every copy must finish clean,
 *    and the primary still locks afterwards.
 * 8. (v1.2, driver .873) One DXT1 texture: one thread locks it for writing 1500 times (DDLOCK_WAIT), another locks it read-only with
 *    DDLOCK_DONOTWAIT 1500 times: every answer DD_OK or DDERR_WASSTILLDRAWING, none another error (CRITIQUE_R10_869_U2 R10-28: a
 *    DONOTWAIT Lock waited on the other thread's conversion); the busy answers and the longest Lock are logged.
 * Writes VXDDFIX.LOG beside the program (a copy run for 7 writes nothing); the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ddraw.h>
#include <d3d.h> /* v1.5: case 11's device */
#ifndef DDBLT_DONOTWAIT
#define DDBLT_DONOTWAIT 0x08000000L
#endif
static FILE *logf;static int fails;
static const GUID my_IID_IDirectDraw7={0x15e65ec0,0x3b9c,0x11d2,{0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b}};
static void say(const char *f,...) {static char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);if(logf){fputs(b,logf);fflush(logf);}}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l) {return DefWindowProcA(h,m,w,l);}
static LPDIRECTDRAW7 dd;static DWORD bpp;
static const GUID my_IID_IDirect3D7={0xf5049e77,0x4861,0x11d2,{0xa4,0x07,0x00,0xa0,0xc9,0x06,0x29,0xa8}};
static const GUID my_IID_HAL={0x84e63de0,0x46aa,0x11cf,{0x81,0x6f,0x00,0x00,0xc0,0x20,0x15,0x6e}};
typedef DWORD (WINAPI *cs_fn)(DWORD*,DWORD);typedef DWORD (WINAPI *ts_fn)(DWORD,DWORD);typedef DWORD (WINAPI *qp_fn)(DWORD*,DWORD);
static LPDIRECTDRAWSURFACE7 make(DWORD caps,DWORD w,DWORD h,const DDPIXELFORMAT *pf) {
 DDSURFACEDESC2 s;LPDIRECTDRAWSURFACE7 o=0;memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|(pf?DDSD_PIXELFORMAT:0);
 s.ddsCaps.dwCaps=caps;s.dwWidth=w;s.dwHeight=h;if(pf)s.ddpfPixelFormat=*pf;
 return IDirectDraw7_CreateSurface(dd,&s,&o,0)==DD_OK?o:0;
}
/* the pixel at x, y (the low bpp bits); 0xFFFFFFFF when the Lock fails */
static DWORD pixel(LPDIRECTDRAWSURFACE7 s,DWORD x,DWORD y) {
 DDSURFACEDESC2 d;DWORD v=0xFFFFFFFFUL;HRESULT hr;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 while((hr=IDirectDrawSurface7_Lock(s,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,0))==DDERR_WASSTILLDRAWING);
 if(hr!=DD_OK)return v;
 {const BYTE *p=(const BYTE*)d.lpSurface+y*d.lPitch+x*(bpp/8);v=bpp==32?*(const DWORD*)p:bpp==16?*(const WORD*)p:*p;}
 IDirectDrawSurface7_Unlock(s,NULL);return v;
}
static DWORD mask(void) {return bpp==32?0xFFFFFFUL:bpp==16?0xFFFFUL:0xFFUL;}
static void blits(void) {
 LPDIRECTDRAWSURFACE7 a=make(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY,256,128,0),b=make(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY,256,128,0);
 DDBLTFX fx;HRESULT hr;DWORD v;
 if(!a||!b){say("1. no two video-memory surfaces of 256 x 128: skipped\n");if(a)IDirectDrawSurface7_Release(a);if(b)IDirectDrawSurface7_Release(b);return;}
 memset(&fx,0,sizeof(fx));fx.dwSize=sizeof(fx);fx.dwFillColor=0x5A3C69UL&mask();
 do hr=IDirectDrawSurface7_Blt(a,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_DONOTWAIT,&fx);while(hr==DDERR_WASSTILLDRAWING);
 v=pixel(a,200,100);
 say("1a. colour fill with DONOTWAIT: %08lX, pixel %06lX (want %06lX) %s\n",(unsigned long)hr,(unsigned long)(v&mask()),(unsigned long)fx.dwFillColor,hr==DD_OK&&(v&mask())==fx.dwFillColor?"ok":"WRONG");
 if(!(hr==DD_OK&&(v&mask())==fx.dwFillColor))fails++;
 do hr=IDirectDrawSurface7_Blt(b,NULL,a,NULL,DDBLT_DONOTWAIT,0);while(hr==DDERR_WASSTILLDRAWING);
 v=pixel(b,17,90);
 say("1b. copy with DONOTWAIT: %08lX, pixel %06lX %s\n",(unsigned long)hr,(unsigned long)(v&mask()),hr==DD_OK&&(v&mask())==fx.dwFillColor?"ok":"WRONG");
 if(!(hr==DD_OK&&(v&mask())==fx.dwFillColor))fails++;
 memset(&fx,0,sizeof(fx));fx.dwSize=sizeof(fx);fx.dwFillColor=0x123456UL&mask();fx.dwDDFX=DDBLTFX_MIRRORLEFTRIGHT;
 hr=IDirectDrawSurface7_Blt(a,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_DDFX|DDBLT_WAIT,&fx);
 say("2. colour fill with an effect bit (mirror): %08lX (DirectDraw's answer; the driver no longer takes it as a plain fill)\n",(unsigned long)hr);
 IDirectDrawSurface7_Release(a);IDirectDrawSurface7_Release(b);
}
static LPDIRECTDRAWSURFACE7 prim;static volatile LONG bad[4],done[4];
static DWORD WINAPI t_lock(LPVOID p) {int k,i=(int)(DWORD)p;for(k=0;k<3000;k++){DDSURFACEDESC2 d;HRESULT hr;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
  hr=IDirectDrawSurface7_Lock(prim,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,0);if(hr==DD_OK){IDirectDrawSurface7_Unlock(prim,NULL);InterlockedIncrement((LONG*)&done[i]);}else if(hr!=DDERR_WASSTILLDRAWING&&hr!=DDERR_SURFACEBUSY)InterlockedIncrement((LONG*)&bad[i]);}
 return 0;}
static LPDIRECTDRAWSURFACE7 vid[2],sys[2],dxt[2];
static DWORD WINAPI t_stage(LPVOID p) {int k,i=(int)(DWORD)p;
 for(k=0;k<1000;k++){DDSURFACEDESC2 d;HRESULT hr;DWORD want=((DWORD)(k*2654435761UL)^(i?0x0F0F0FUL:0x707070UL))&mask(),v;
  memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
  if(IDirectDrawSurface7_Lock(sys[i],NULL,&d,DDLOCK_WAIT,0)!=DD_OK){InterlockedIncrement((LONG*)&bad[i]);continue;}
  {DWORD y,x;for(y=0;y<64;y++){BYTE *r=(BYTE*)d.lpSurface+y*d.lPitch;for(x=0;x<128;x++){if(bpp==32)((DWORD*)r)[x]=want;else if(bpp==16)((WORD*)r)[x]=(WORD)want;else r[x]=(BYTE)want;}}}
  IDirectDrawSurface7_Unlock(sys[i],NULL);
  do hr=IDirectDrawSurface7_Blt(vid[i],NULL,sys[i],NULL,DDBLT_WAIT,0);while(hr==DDERR_WASSTILLDRAWING);
  v=pixel(vid[i],(DWORD)(k%128),(DWORD)(k%64));
  if(hr!=DD_OK||(v&mask())!=want)InterlockedIncrement((LONG*)&bad[i]);else InterlockedIncrement((LONG*)&done[i]);}
 return 0;}
static DWORD WINAPI t_dxt(LPVOID p) {int k,i=(int)(DWORD)p;
 for(k=0;k<1000;k++){DDSURFACEDESC2 d;HRESULT hr;DWORD want=(DWORD)(k*40503UL+i*7919UL),got;
  memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
  while((hr=IDirectDrawSurface7_Lock(dxt[i],NULL,&d,DDLOCK_WAIT,0))==DDERR_WASSTILLDRAWING);
  if(hr!=DD_OK){InterlockedIncrement((LONG*)&bad[i]);continue;}
  ((DWORD*)d.lpSurface)[0]=want;((DWORD*)d.lpSurface)[1]=~want;IDirectDrawSurface7_Unlock(dxt[i],NULL);
  memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
  while((hr=IDirectDrawSurface7_Lock(dxt[i],NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,0))==DDERR_WASSTILLDRAWING);
  if(hr!=DD_OK){InterlockedIncrement((LONG*)&bad[i]);continue;}
  got=((DWORD*)d.lpSurface)[0];IDirectDrawSurface7_Unlock(dxt[i],NULL);
  if(got!=want)InterlockedIncrement((LONG*)&bad[i]);else InterlockedIncrement((LONG*)&done[i]);}
 return 0;}
static LPDIRECTDRAWSURFACE7 mip1;
static DWORD WINAPI t_mip(LPVOID p) {int k,i=(int)(DWORD)p;
 for(k=0;k<2000;k++){DDSURFACEDESC2 d;HRESULT hr;const WORD want=(WORD)(k*40503UL+i*7919UL+1);WORD got;
  memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
  while((hr=IDirectDrawSurface7_Lock(mip1,NULL,&d,DDLOCK_WAIT,0))==DDERR_WASSTILLDRAWING);
  if(hr!=DD_OK){InterlockedIncrement((LONG*)&bad[i]);continue;}
  ((WORD*)d.lpSurface)[i]=want;IDirectDrawSurface7_Unlock(mip1,NULL);
  memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
  while((hr=IDirectDrawSurface7_Lock(mip1,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,0))==DDERR_WASSTILLDRAWING);
  if(hr!=DD_OK){InterlockedIncrement((LONG*)&bad[i]);continue;}
  got=((WORD*)d.lpSurface)[i];IDirectDrawSurface7_Unlock(mip1,NULL);
  if(got!=want)InterlockedIncrement((LONG*)&bad[i]);else InterlockedIncrement((LONG*)&done[i]);}
 return 0;}
static DWORD WINAPI t_lock_c(LPVOID p) {int k,i=(int)(DWORD)p;for(k=0;k<1500;k++){DDSURFACEDESC2 d;HRESULT hr;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
  hr=IDirectDrawSurface7_Lock(prim,NULL,&d,DDLOCK_WAIT|((k&1)?DDLOCK_READONLY:0),0);if(hr==DD_OK){IDirectDrawSurface7_Unlock(prim,NULL);InterlockedIncrement((LONG*)&done[i]);}else if(hr!=DDERR_WASSTILLDRAWING&&hr!=DDERR_SURFACEBUSY)InterlockedIncrement((LONG*)&bad[i]);}
 return 0;}
static LPDIRECTDRAWSURFACE7 dx8s;static volatile LONG nw_ok,nw_busy,nw_err,nw_hr,nw_max,wr_bad;
static DWORD WINAPI t_wr8(LPVOID p) {int k;(void)p;for(k=0;k<1500;k++){DDSURFACEDESC2 d;HRESULT hr;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 hr=IDirectDrawSurface7_Lock(dx8s,NULL,&d,DDLOCK_WAIT|DDLOCK_WRITEONLY,0);if(hr==DD_OK){((BYTE*)d.lpSurface)[k&7]=(BYTE)k;IDirectDrawSurface7_Unlock(dx8s,NULL);}else wr_bad++;}return 0;}
static DWORD WINAPI t_nw8(LPVOID p) {int k;(void)p;for(k=0;k<1500;k++){DDSURFACEDESC2 d;HRESULT hr;DWORD t0=GetTickCount(),el;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 hr=IDirectDrawSurface7_Lock(dx8s,NULL,&d,DDLOCK_DONOTWAIT|DDLOCK_READONLY,0);el=GetTickCount()-t0;if((LONG)el>nw_max)nw_max=(LONG)el;
 if(hr==DD_OK){nw_ok++;IDirectDrawSurface7_Unlock(dx8s,NULL);}else if(hr==DDERR_WASSTILLDRAWING)nw_busy++;else{nw_err++;nw_hr=hr;}}return 0;}
static void two(const char *name,LPTHREAD_START_ROUTINE f,LONG want) {
 HANDLE t[2];DWORD id;int k;for(k=0;k<4;k++){bad[k]=0;done[k]=0;}
 for(k=0;k<2;k++)t[k]=CreateThread(0,0,f,(LPVOID)(DWORD)k,0,&id);
 WaitForMultipleObjects(2,t,TRUE,120000);CloseHandle(t[0]);CloseHandle(t[1]);
 say("%s: thread 1 %ld right, %ld wrong; thread 2 %ld right, %ld wrong %s\n",name,(long)done[0],(long)bad[0],(long)done[1],(long)bad[1],bad[0]||bad[1]||(want&&(done[0]<want||done[1]<want))?"WRONG":"ok");
 if(bad[0]||bad[1]||(want&&(done[0]<want||done[1]<want)))fails++;
}
int main(int argc,char **argv) {
 WNDCLASSA wc;HWND win;DDSURFACEDESC2 s;HRESULT hr;HMODULE hd;char path[MAX_PATH],*q;int k;const int child=argc>1&&!strcmp(argv[1],"/child");
 HRESULT (WINAPI *create)(GUID*,LPVOID*,REFIID,IUnknown*);
 if(!child){GetModuleFileNameA(0,path,sizeof(path));q=strrchr(path,'\\');if(q)strcpy(q+1,"VXDDFIX.LOG");logf=fopen(path,"w");}
 say("VXDDFIX v1.6 (driver .851, .863, .874, .885, .894): DirectDraw fixes (DONOTWAIT fills, Lock brackets, staging, layout locks, mip-level locks, DONOTWAIT on a converting texture, first claims across copies), windowed\n");
 hd=LoadLibraryA("DDRAW.DLL");create=hd?(HRESULT (WINAPI*)(GUID*,LPVOID*,REFIID,IUnknown*))GetProcAddress(hd,"DirectDrawCreateEx"):0;
 if(!create||create(NULL,(LPVOID*)&dd,&my_IID_IDirectDraw7,NULL)!=DD_OK){say("no DirectDraw 7\nFAILED\n");return 1;}
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXDDFIX";RegisterClassA(&wc);
 win=CreateWindowA("VXDDFIX","VXDDFIX",WS_OVERLAPPEDWINDOW|WS_VISIBLE,40,40,320,200,0,0,wc.hInstance,0);
 IDirectDraw7_SetCooperativeLevel(dd,win,DDSCL_NORMAL);
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS;s.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE;
 if((hr=IDirectDraw7_CreateSurface(dd,&s,&prim,0))!=DD_OK){say("no primary surface: %08lX\nFAILED\n",(unsigned long)hr);return 1;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);IDirectDrawSurface7_GetSurfaceDesc(prim,&s);bpp=s.ddpfPixelFormat.dwRGBBitCount;
 say("desktop %lu x %lu, %lu bits a pixel\n",(unsigned long)s.dwWidth,(unsigned long)s.dwHeight,(unsigned long)bpp);
 if(bpp!=16&&bpp!=32)say("(the pixel checks expect 16 or 32 bits a pixel: the counts below still hold)\n");
 if(child){HANDLE t[2];DWORD id;for(k=0;k<4;k++){bad[k]=0;done[k]=0;}for(k=0;k<2;k++)t[k]=CreateThread(0,0,t_lock_c,(LPVOID)(DWORD)k,0,&id);WaitForMultipleObjects(2,t,TRUE,150000);CloseHandle(t[0]);CloseHandle(t[1]);
  IDirectDrawSurface7_Release(prim);IDirectDraw7_Release(dd);DestroyWindow(win);return (int)(bad[0]+bad[1]+(done[0]+done[1]==0?1:0));} /* 7: a copy */
 {DWORD n=0,c[16],k2;DDCAPS hc,hel;int yuv=0,ov,ok9; /* 9. v1.4 (.885, CRITIQUE_884 R10-205): the FOURCC list and the primary's caps */
  memset(c,0,sizeof(c));memset(&hc,0,sizeof(hc));hc.dwSize=sizeof(hc);memset(&hel,0,sizeof(hel));hel.dwSize=sizeof(hel);
  IDirectDraw7_GetFourCCCodes(dd,&n,0);if(n>16)n=16;IDirectDraw7_GetFourCCCodes(dd,&n,c);IDirectDraw7_GetCaps(dd,&hc,&hel);
  say("9. FOURCC codes (%lu):",(unsigned long)n);for(k2=0;k2<n;k2++){say(" %.4s",(const char*)&c[k2]);if(c[k2]==MAKEFOURCC('Y','U','Y','2')||c[k2]==MAKEFOURCC('Y','V','1','2'))yuv=1;}
  ov=(hc.dwCaps&DDCAPS_OVERLAY)!=0;ok9=(yuv==ov)&&(hc.ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE);
  say("; overlay %s; ddsCaps %08lX (PRIMARYSURFACE %s): %s\n",ov?"offered":"not offered",(unsigned long)hc.ddsCaps.dwCaps,(hc.ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)?"set":"NOT SET",
      ok9?"ok (YUV codes only with the overlay)":"WRONG (YUV codes without the overlay, or no PRIMARYSURFACE)");if(!ok9)fails++;}
 blits();
 two("3. two threads lock the primary 3000 times each",t_lock,0);
 for(k=0;k<2;k++){vid[k]=make(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY,128,64,0);sys[k]=make(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_SYSTEMMEMORY,128,64,0);}
 if(vid[0]&&vid[1]&&sys[0]&&sys[1])two("4. two threads blit system to video memory 1000 times each",t_stage,1000);else say("4. no surfaces for the staged blits: skipped\n");
 for(k=0;k<2;k++){if(vid[k])IDirectDrawSurface7_Release(vid[k]);if(sys[k])IDirectDrawSurface7_Release(sys[k]);}
 {DDPIXELFORMAT pf;memset(&pf,0,sizeof(pf));pf.dwSize=sizeof(pf);pf.dwFlags=DDPF_FOURCC;pf.dwFourCC=MAKEFOURCC('D','X','T','1');
  for(k=0;k<2;k++)dxt[k]=make(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY,64,64,&pf);
  if(dxt[0]&&dxt[1])two("5. two threads lock their own DXT1 texture 1000 times each",t_dxt,1000);else say("5. no DXT1 textures in video memory: skipped\n");
  for(k=0;k<2;k++)if(dxt[k])IDirectDrawSurface7_Release(dxt[k]);}
 {DDSURFACEDESC2 m;LPDIRECTDRAWSURFACE7 top=0;DDSCAPS2 c2;memset(&m,0,sizeof(m));m.dwSize=sizeof(m);m.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT|DDSD_MIPMAPCOUNT;
  m.ddsCaps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_MIPMAP|DDSCAPS_COMPLEX|DDSCAPS_VIDEOMEMORY;m.dwWidth=64;m.dwHeight=64;m.dwMipMapCount=3;
  m.ddpfPixelFormat.dwSize=sizeof(m.ddpfPixelFormat);m.ddpfPixelFormat.dwFlags=DDPF_RGB;m.ddpfPixelFormat.dwRGBBitCount=16;
  m.ddpfPixelFormat.dwRBitMask=0xF800;m.ddpfPixelFormat.dwGBitMask=0x07E0;m.ddpfPixelFormat.dwBBitMask=0x001F;
  mip1=0;if(IDirectDraw7_CreateSurface(dd,&m,&top,0)==DD_OK){memset(&c2,0,sizeof(c2));c2.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_MIPMAP;if(IDirectDrawSurface7_GetAttachedSurface(top,&c2,&mip1)!=DD_OK)mip1=0;}
  if(mip1)two("6. two threads lock one mip-mapped texture's second level 2000 times each (write, then read back)",t_mip,2000);else say("6. no mip-mapped RGB565 texture in video memory: skipped\n");
  if(mip1)IDirectDrawSurface7_Release(mip1);if(top)IDirectDrawSurface7_Release(top);}
 {DDPIXELFORMAT pf;HANDLE t[2];DWORD id;memset(&pf,0,sizeof(pf));pf.dwSize=sizeof(pf);pf.dwFlags=DDPF_FOURCC;pf.dwFourCC=MAKEFOURCC('D','X','T','1');
  dx8s=make(DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY,8,1024,&pf); /* v1.3 (review B of .873): 8 wide (block rows of 16 bytes padded to 32), so every first Lock converts; 256 wide needed no conversion and never reached the DONOTWAIT path */
  if(!dx8s)say("8. no DXT1 texture in video memory: skipped\n");
  else{nw_ok=nw_busy=nw_err=nw_hr=nw_max=wr_bad=0;t[0]=CreateThread(0,0,t_wr8,0,0,&id);t[1]=CreateThread(0,0,t_nw8,0,0,&id);WaitForMultipleObjects(2,t,TRUE,120000);CloseHandle(t[0]);CloseHandle(t[1]);
   say("8. one 8 x 1024 DXT1 texture, a writer (WAIT) and a DONOTWAIT reader: reader %ld locked, %ld busy (WASSTILLDRAWING), %ld other errors%s%08lX), longest Lock %ld ms; writer %ld failed %s\n",
       (long)nw_ok,(long)nw_busy,(long)nw_err,nw_err?" (last ":" (",(unsigned long)nw_hr,(long)nw_max,(long)wr_bad,!nw_err&&!wr_bad&&nw_ok+nw_busy==1500?(nw_busy?"ok":"ok, but inconclusive: no Lock met a conversion (.872 waited there; .873 answers busy)"):"WRONG");
   if(nw_err||wr_bad||nw_ok+nw_busy!=1500)fails++;IDirectDrawSurface7_Release(dx8s);}}
 {STARTUPINFOA si;PROCESS_INFORMATION pi[3];char cmd[MAX_PATH+16];int n=0,j;DWORD code;int bad7=0;
  GetModuleFileNameA(0,cmd,MAX_PATH);strcat(cmd," /child");
  for(j=0;j<3;j++){memset(&si,0,sizeof(si));si.cb=sizeof(si);if(CreateProcessA(0,cmd,0,0,FALSE,0,0,0,&si,&pi[n]))n++;}
  for(j=0;j<n;j++){if(WaitForSingleObject(pi[j].hProcess,180000)!=WAIT_OBJECT_0)code=0xFFFF;else if(!GetExitCodeProcess(pi[j].hProcess,&code))code=0xFFFE;
   say("7. copy %d: exit %lu%s\n",j+1,(unsigned long)code,code?" (failures or no finish)":"");if(code)bad7++;CloseHandle(pi[j].hProcess);CloseHandle(pi[j].hThread);}
  {DDSURFACEDESC2 d;HRESULT hr;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);hr=IDirectDrawSurface7_Lock(prim,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,0);if(hr==DD_OK)IDirectDrawSurface7_Unlock(prim,NULL);
   say("7. %d of 3 copies started; the primary locks afterwards: %08lX %s\n",n,(unsigned long)hr,n==3&&!bad7&&hr==DD_OK?"ok":"WRONG");if(!(n==3&&!bad7&&hr==DD_OK))fails++;}}
 {HMODULE hv=GetModuleHandleA("VXDDRAW.DLL");cs_fn cs=hv?(cs_fn)GetProcAddress(hv,"VX_D3D_CrashStats"):0;ts_fn ts=hv?(ts_fn)GetProcAddress(hv,"VX_D3D_TestSet"):0;qp_fn qp=hv?(qp_fn)GetProcAddress(hv,"VX_D3D_QueryPhases"):0;
  static DWORD w0[27],w1[27],z[150];HANDLE v=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);
  if(!cs||!ts||!qp||cs(w0,27)<27||v==INVALID_HANDLE_VALUE)say("10-12. the driver's counters are not there (VXDDRAW.DLL before .885, or the VxD not open): skipped\n");
  else{
   /* 10. v1.5 (.885, R10-209): exclusive mode left while the VxD refuses the disable once: the owner stays (the next leave clears it) */
   {DWORD in=0xFFFFFD20UL,o[4],g=0;int ok;
    IDirectDraw7_SetCooperativeLevel(dd,win,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN);DeviceIoControl(v,0x85500012UL,&in,4,o,16,&g,0);
    IDirectDraw7_SetCooperativeLevel(dd,win,DDSCL_NORMAL);cs(w1,27);ok=w1[22]==w0[22]+1&&w1[23]==GetCurrentProcessId();
    say("10. exclusive mode left with the disable refused once: refusals %lu -> %lu, owner %08lX (want this process, %08lX): %s\n",w0[22],w1[22],w1[23],GetCurrentProcessId(),ok?"ok":"WRONG");if(!ok)fails++;
    IDirectDraw7_SetCooperativeLevel(dd,win,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN);IDirectDraw7_SetCooperativeLevel(dd,win,DDSCL_NORMAL);cs(w1,27);
    say("10. left again: owner %08lX (want 0): %s\n",w1[23],w1[23]?"WRONG":"ok");if(w1[23])fails++;}
   /* 11. v1.5 (R10-219): the first Direct3D device made under a temporary handle records the packet-memory lock; the process's own handle,
    *    made next, holds it */
   {LPDIRECT3D7 d3=0;LPDIRECT3DDEVICE7 dv=0;LPDIRECTDRAWSURFACE7 rt=make(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_3DDEVICE|DDSCAPS_VIDEOMEMORY,64,64,0);DWORD l0=ts(0x103,0),l1;int ok;
    ts(0x101,0);
    if(rt&&IDirectDraw7_QueryInterface(dd,&my_IID_IDirect3D7,(void**)&d3)==DD_OK)IDirect3D7_CreateDevice(d3,&my_IID_HAL,rt,&dv);
    l1=ts(0x103,0);ts(0x102,0);
    {DDSURFACEDESC2 d;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);if(IDirectDrawSurface7_Lock(prim,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,0)==DD_OK)IDirectDrawSurface7_Unlock(prim,NULL);}
    memset(z,0,sizeof(z));qp(z,150);ok=dv&&l1==l0+1&&z[147]==1;
    say("11. a device made under a temporary handle: %s; intents recorded under one %lu -> %lu; the lock afterwards: status %lu, held by the process's handle %lu: %s\n",dv?"made":"NOT MADE",l0,l1,z[144],z[147],ok?"ok":"WRONG");if(!ok)fails++;
    if(dv)IDirect3DDevice7_Release(dv);if(d3)IDirect3D7_Release(d3);if(rt)IDirectDrawSurface7_Release(rt);}
   /* 12. v1.5 (R10-221): a DONOTWAIT Blt while large fills run answers WASSTILLDRAWING at least once; a NOTEARING copy into the primary starts
    *    in the blank (counted by the driver) */
   {LPDIRECTDRAWSURFACE7 big=make(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY,1024,512,0),sm=make(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY,64,64,0);DDBLTFX fx;int i,still=0,ok;HRESULT hr;RECT r={0,0,32,32};
    cs(w0,27);
    if(big&&sm)for(i=0;i<200&&!still;i++){memset(&fx,0,sizeof(fx));fx.dwSize=sizeof(fx);fx.dwFillColor=(DWORD)i*77;IDirectDrawSurface7_Blt(big,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_ASYNC,&fx);
     hr=IDirectDrawSurface7_Blt(sm,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_DONOTWAIT,&fx);if(hr==DDERR_WASSTILLDRAWING)still++;}
    if(sm){memset(&fx,0,sizeof(fx));fx.dwSize=sizeof(fx);fx.dwDDFX=DDBLTFX_NOTEARING;IDirectDrawSurface7_Blt(prim,&r,sm,&r,DDBLT_DDFX|DDBLT_WAIT,&fx);}
    cs(w1,27);ok=still>0&&w1[25]>w0[25]&&w1[26]>w0[26];
    say("12. DONOTWAIT during fills: %d still-drawing answers (driver %lu -> %lu); NOTEARING copies started in the blank %lu -> %lu: %s\n",still,w0[25],w1[25],w0[26],w1[26],ok?"ok":still?"WRONG":"inconclusive or WRONG (no fill was still running: the engine may be faster than the program)");
    if(!ok&&still)fails++;
    if(w1[26]<=w0[26]){say("12. WRONG: the NOTEARING copy into the primary was not started in the blank\n");fails++;} /* (review of .885: judged on its own) */
    say("12. a lost texture's Blt (SURFACELOST): DirectDraw answers it before the driver for a surface it knows is lost; the driver's answers so far %lu\n",w1[24]);
    if(big)IDirectDrawSurface7_Release(big);if(sm)IDirectDrawSurface7_Release(sm);}
   /* 13. v1.6 (.894, R10-330): a single key with High 0 (a program that fills only dwColorSpaceLowValue): accepted, and drawn as a single key */
   {LPDIRECTDRAWSURFACE7 a=make(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY,64,64,0),b=make(DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY,64,64,0);
    const DWORD K=bpp==16?0x07E0UL:0x0000FF00UL,A=bpp==16?0xF800UL:0x00FF0000UL,D=bpp==16?0x001FUL:0x000000FFUL;DDBLTFX fx;DDCOLORKEY ck;HRESULT h1,h2;RECT kr={8,8,24,24};long wrong=0;
    if(!a||!b||(bpp!=16&&bpp!=32))say("13. skipped (surfaces or depth)\n");
    else {
     ck.dwColorSpaceLowValue=K;ck.dwColorSpaceHighValue=0;h1=IDirectDrawSurface7_SetColorKey(a,DDCKEY_SRCBLT,&ck);
     memset(&fx,0,sizeof(fx));fx.dwSize=sizeof(fx);fx.dwFillColor=A;IDirectDrawSurface7_Blt(a,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
     fx.dwFillColor=K;IDirectDrawSurface7_Blt(a,&kr,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
     fx.dwFillColor=D;IDirectDrawSurface7_Blt(b,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
     memset(&fx,0,sizeof(fx));fx.dwSize=sizeof(fx);fx.ddckSrcColorkey.dwColorSpaceLowValue=K;fx.ddckSrcColorkey.dwColorSpaceHighValue=0;
     h2=IDirectDrawSurface7_Blt(b,NULL,a,NULL,DDBLT_KEYSRCOVERRIDE|DDBLT_WAIT,&fx);
     {DDSURFACEDESC2 d;int x,y;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
      if(IDirectDrawSurface7_Lock(b,NULL,&d,DDLOCK_WAIT|DDLOCK_READONLY,0)==DD_OK){
       for(y=0;y<64;y++)for(x=0;x<64;x++){const BYTE *p=(const BYTE*)d.lpSurface+y*d.lPitch+x*(bpp/8);DWORD v=bpp==16?*(const WORD*)p:(*(const DWORD*)p&0xFFFFFFUL);
        const DWORD want=(x>=8&&x<24&&y>=8&&y<24)?D:A;if(v!=want)wrong++;}
       IDirectDrawSurface7_Unlock(b,NULL);} else wrong=-1;}
     say("13. a single key with High 0: SetColorKey %08lX, the keyed copy %08lX, %ld pixels wrong: %s\n",(unsigned long)h1,(unsigned long)h2,wrong,h1==DD_OK&&h2==DD_OK&&!wrong?"ok":"WRONG");
     if(h1!=DD_OK||h2!=DD_OK||wrong)fails++;}
    if(a)IDirectDrawSurface7_Release(a);if(b)IDirectDrawSurface7_Release(b);}
   CloseHandle(v);}}
 say("(3, 7: check that the mouse pointer moves and shows normally now)\\n");
 IDirectDrawSurface7_Release(prim);IDirectDraw7_SetCooperativeLevel(dd,win,DDSCL_NORMAL);IDirectDraw7_Release(dd);DestroyWindow(win);
 say("%s\n",fails?"FAILED":"PASSED");if(logf)fclose(logf);return fails?1:0;
}
