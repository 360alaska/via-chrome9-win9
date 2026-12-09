/* VXCRASH v1.6 (.878, the second review): run v's canaries lockable render targets, the check texture managed and white. VXCRASH v1.5 (.878): run v (by name only, CRASHV.BAT), bad vertices through the driver's T&L (RESPONSE_878 94f). VXCRASH v1.4 (.853): run h (by name only), a give-up's owner when a program draws by SUBMITN alone (REVIEW_852B 43a). VXCRASH v1.3 (.832): run g benched at the second hang (the first give-up is strike 1). VXCRASH v1.2 (.831B): run g (by name only, GUARD.BAT), the give-up guard: strikes, the bench by handle, the backstop (parts a-e of
 * the advisor's GIVEUP_GUARD_831B); a-emu selectable by name (the name loop stopped at six).
 * VXCRASH v1.1 (.740; T739 on all three boards: run a-emu failed before anything crashed): with DirectDraw's acceleration off the child
 * asked for its depth buffer in video memory (DDERR_NOZBUFFERHW): the emulation runs use the software device's set-up (system memory),
 * as the second programs did; a second program whose front-buffer lock is refused (T739: 887601B3, DDERR_CANTLOCKSURFACE) logs what DCI
 * gives for the screen (the emulation reaches the primary through the display driver's DCI answer), for the driver's fix.
 * VXCRASH v1.0 (.736): crashes a full-screen Direct3D 7 program on demand and checks that the next program can still go full screen
 * (the crash write-up of .733: after GTA3 crashed, no full-screen program started until a reboot; SetCooperativeLevel answered
 * DDERR_HWNDALREADYSET and 3DMark D3DERR_DRIVERINTERNALERROR).
 *
 * Runs (each one a child program that is crashed, then the checks below):
 *   a      between frames, by an unhandled null write (as GTA3 died)
 *   b      mid-scene: between BeginScene and EndScene with draws queued
 *   c      inside a driver call: another thread faults while the main thread is in a DrawPrimitives2 (the callback lock held)
 *   d      as c, with the child made token 1 first (a process the driver's DLL never attached in: VX_D3D_TestSet 0x100)
 *   a-sw   as a, the child drawing with Direct3D's software RGB device: the driver's Direct3D callbacks never run, its DirectDraw ones do
 *   e      (v1.1) the child takes a 3D give-up on its own handle (as after a refused recovery) and dies: the next programs must have 3D
 *          again (the speed list's AD: the engine given back once the give-up's owner has gone)
 *   a-emu  as a, with DirectDraw's hardware acceleration off (HKLM\Software\Microsoft\DirectDraw EmulationOnly = 1, dxdiag's switch) for
 *          the run only: the driver's callbacks out entirely. The old value is put back after the run, and at the next start of
 *          VXCRASH if a run never finished (VXCRASH_OLD beside it holds the old value).
 * After each crash: the parent waits for the child to end (a wait over 2 s is logged; 60 s: it is ended), reads what the driver holds
 * (VXDDRAW.DLL's VX_D3D_CrashStats: the callback lock's holder, the held draws' process, the display start's owner, destroy and
 * exclusive-mode counts), then runs a second program 3 times (SetCooperativeLevel exclusive full screen, 640x480x16, a flip chain with
 * Z, a device, a frame drawn, flipped and read back) and a Direct3D 8 full-screen device once. Every step of every process is written to
 * VXCRASH.LOG as it happens (opened, written and closed: a stall leaves the last step), with its process ID and window.
 * Pass: every second program goes full screen and draws, with no step over 2 s; the Direct3D 8 device is created (hardware runs).
 * Command line: the runs to do (default all six); "dialog" keeps Windows' fault dialog (default off: SEM_NOGPFAULTERRORBOX, so the
 * child ends at once; with the dialog it ends when the dialog is closed, as GTA3 did). */
#define COBJMACROS
#define DIRECTDRAW_VERSION 0x0700
#define DIRECT3D_VERSION 0x0700
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "vx_native3d.h" /* v1.4: vx3dn_packet's size (run h's SUBMITN) */
#define VER "VXCRASH v1.6"
/* Open Watcom declares IID_IDirectDraw7 but its dxguid.lib omits it (as VXDX7); DirectDrawCreateEx from ddraw.dll */
static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0,0x60,0x97,0x97,0xEA,0x5B}};
static HRESULT ddcreate(LPDIRECTDRAW7 *dd) {
 HMODULE m=LoadLibrary("ddraw.dll");HRESULT (WINAPI *c)(GUID*,void**,REFIID,IUnknown*)=m?(HRESULT (WINAPI*)(GUID*,void**,REFIID,IUnknown*))GetProcAddress(m,"DirectDrawCreateEx"):0;
 return c?c(0,(void**)dd,&iid_dd7,0):DDERR_UNSUPPORTED;
}
static char logpath[MAX_PATH],exepath[MAX_PATH];
static HWND wnd;
static void say(const char *fmt,...) {
 char b[1024];va_list a;int n;FILE *f;SYSTEMTIME t;GetLocalTime(&t);
 n=sprintf(b,"%02d:%02d:%02d.%03d [%08lX] ",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,GetCurrentProcessId());
 va_start(a,fmt);_vsnprintf(b+n,sizeof(b)-n-1,fmt,a);va_end(a);b[sizeof(b)-1]=0;
 f=fopen(logpath,"a");if(f){fputs(b,f);fflush(f);fclose(f);}
 fputs(b,stdout);fflush(stdout);
}
/* VXDDRAW.DLL's exports (the driver's DLL; loaded already in a DirectDraw process, else loaded here) */
typedef DWORD (WINAPI *FSTATS)(DWORD*,DWORD);typedef DWORD (WINAPI *FTSET)(DWORD,DWORD);
static FSTATS stats_fn;static FTSET tset_fn;
static void dll(void) {
 HMODULE m=GetModuleHandle("VXDDRAW.DLL");if(!m)m=LoadLibrary("VXDDRAW.DLL");
 if(m){stats_fn=(FSTATS)GetProcAddress(m,"VX_D3D_CrashStats");tset_fn=(FTSET)GetProcAddress(m,"VX_D3D_TestSet");}
}
static int stats(DWORD *w) {memset(w,0,22*4);return stats_fn&&stats_fn(w,22)==22;}
static void show_stats(const char *when) {
 DWORD w[22];
 if(!stats(w)){say("%s: VX_D3D_CrashStats not found (VXDDRAW.DLL of .736 or later needed)\n",when);return;}
 say("%s: lock holder token %lu (process %08lX, thread %08lX, held %lu ms); refusals %lu, takeovers %lu; held draws' process %08lX\n",
  when,w[0],w[1],w[2],w[3],w[4],w[5],w[6]);
 say("   destroy calls %lu / destroy-all %lu / DestroyDDLocal %lu; queued %lu, done from the queue %lu, queue full %lu; reclaimed %lu\n",
  w[7],w[8],w[9],w[10],w[11],w[12],w[13]);
 say("   live contexts %lu, surface tables %lu; exclusive enters %lu, leaves %lu, leftovers given back %lu (last enter %08lX, leave %08lX); display start owner %08lX\n",
  w[14],w[15],w[16],w[17],w[18],w[19],w[20],w[21]);
 if(w[0]&&w[3]>2000)say("   the lock has been held over 2 s\n");
}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM a,LPARAM b) {if(m==WM_SETCURSOR){SetCursor(0);return 1;}return DefWindowProc(h,m,a,b);}
static void make_window(const char *title) {
 WNDCLASS c;memset(&c,0,sizeof(c));c.lpfnWndProc=wp;c.hInstance=GetModuleHandle(0);c.lpszClassName="VXCRASH";c.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
 RegisterClass(&c);wnd=CreateWindowEx(WS_EX_TOPMOST,"VXCRASH",title,WS_POPUP|WS_VISIBLE,0,0,640,480,0,0,c.hInstance,0);
}
static void pump(void) {MSG m;while(PeekMessage(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}}
typedef struct {float x,y,z,rhw;DWORD c,s;float u,v;} TLV;
static void tri(TLV *v,float cx,float cy,float r,DWORD c) {
 static const float co[3]={0.0f,-0.8660254f,0.8660254f},si[3]={-1.0f,0.5f,0.5f};int k;
 for(k=0;k<3;k++){v[k].x=cx+r*co[k];v[k].y=cy+r*si[k];v[k].z=0.5f;v[k].rhw=1;v[k].c=c;v[k].s=0;v[k].u=v[k].v=0;}
}
/* the full-screen set-up both programs make. dev_rgb: Direct3D's software device. Returns 0 at the first failing step, logged with its
 * time; a step over 2 s is logged as a stall (*slow set). */
typedef struct {LPDIRECTDRAW7 dd;LPDIRECTDRAWSURFACE7 front,back,z;LPDIRECT3D7 d3d;LPDIRECT3DDEVICE7 dev;} FS;
static int slow;
static int step(const char *what,HRESULT hr,DWORD t0) {
 DWORD ms=GetTickCount()-t0;
 say("   %-52s %08lX%s (%lu ms)\n",what,(DWORD)hr,hr==DDERR_HWNDALREADYSET?" DDERR_HWNDALREADYSET":hr==DDERR_EXCLUSIVEMODEALREADYSET?" DDERR_EXCLUSIVEMODEALREADYSET":
  hr==DDERR_WASSTILLDRAWING?" DDERR_WASSTILLDRAWING":"",ms);
 if(ms>2000){slow=1;say("   ^ over 2 s\n");}
 return SUCCEEDED(hr);
}
static int fs_open(FS *f,int dev_rgb) {
 DDSURFACEDESC2 s;DDSCAPS2 caps;DWORD t;D3DVIEWPORT7 vp;memset(f,0,sizeof(*f));
 say("   window %08lX\n",(DWORD)wnd);
 t=GetTickCount();if(!step("DirectDrawCreateEx",ddcreate(&f->dd),t))return 0;
 t=GetTickCount();if(!step("SetCooperativeLevel(EXCLUSIVE, FULLSCREEN)",IDirectDraw7_SetCooperativeLevel(f->dd,wnd,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN),t))return 0;
 t=GetTickCount();if(!step("SetDisplayMode(640, 480, 16)",IDirectDraw7_SetDisplayMode(f->dd,640,480,16,0,0),t))return 0;
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_BACKBUFFERCOUNT;s.dwBackBufferCount=1;
 s.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX|DDSCAPS_3DDEVICE; /* the software device draws into it as well */
 t=GetTickCount();if(!step("CreateSurface(primary + 1 back buffer)",IDirectDraw7_CreateSurface(f->dd,&s,&f->front,0),t))return 0;
 memset(&caps,0,sizeof(caps));caps.dwCaps=DDSCAPS_BACKBUFFER;
 t=GetTickCount();if(!step("GetAttachedSurface(back buffer)",IDirectDrawSurface7_GetAttachedSurface(f->front,&caps,&f->back),t))return 0;
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;s.dwWidth=640;s.dwHeight=480;
 s.ddsCaps.dwCaps=DDSCAPS_ZBUFFER|(dev_rgb?DDSCAPS_SYSTEMMEMORY:DDSCAPS_VIDEOMEMORY); /* the software device's Z in system memory */s.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);
 s.ddpfPixelFormat.dwFlags=DDPF_ZBUFFER;s.ddpfPixelFormat.dwZBufferBitDepth=16;s.ddpfPixelFormat.dwZBitMask=0xFFFF;
 t=GetTickCount();if(!step("CreateSurface(Z 16, 640x480)",IDirectDraw7_CreateSurface(f->dd,&s,&f->z,0),t))return 0;
 t=GetTickCount();if(!step("AddAttachedSurface(Z to the back buffer)",IDirectDrawSurface7_AddAttachedSurface(f->back,f->z),t))return 0;
 t=GetTickCount();if(!step("QueryInterface(IDirect3D7)",IDirectDraw7_QueryInterface(f->dd,&IID_IDirect3D7,(void**)&f->d3d),t))return 0;
 t=GetTickCount();if(!step(dev_rgb?"CreateDevice(RGB, back buffer)":"CreateDevice(HAL, back buffer)",
  IDirect3D7_CreateDevice(f->d3d,dev_rgb?&IID_IDirect3DRGBDevice:&IID_IDirect3DHALDevice,f->back,&f->dev),t))return 0;
 memset(&vp,0,sizeof(vp));vp.dwWidth=640;vp.dwHeight=480;vp.dvMaxZ=1;IDirect3DDevice7_SetViewport(f->dev,&vp);
 IDirect3DDevice7_SetRenderState(f->dev,D3DRENDERSTATE_ZENABLE,TRUE);IDirect3DDevice7_SetRenderState(f->dev,D3DRENDERSTATE_LIGHTING,FALSE);
 IDirect3DDevice7_SetRenderState(f->dev,D3DRENDERSTATE_CULLMODE,D3DCULL_NONE);
 return 1;
}
static void fs_close(FS *f) {
 if(f->dev)IDirect3DDevice7_Release(f->dev);if(f->d3d)IDirect3D7_Release(f->d3d);if(f->z)IDirectDrawSurface7_Release(f->z);
 if(f->front)IDirectDrawSurface7_Release(f->front);
 if(f->dd){IDirectDraw7_RestoreDisplayMode(f->dd);IDirectDraw7_SetCooperativeLevel(f->dd,wnd,DDSCL_NORMAL);IDirectDraw7_Release(f->dd);}
}
static HRESULT frame(FS *f,DWORD bg,DWORD fg,int tris,int end) {
 static TLV v[3*1000];int k;HRESULT hr;
 for(k=0;k<tris;k++)tri(v+3*k,320.0f+(float)((k*37)%200-100),240.0f+(float)((k*53)%160-80),60.0f+(float)(k%40),fg);
 if(FAILED(hr=IDirect3DDevice7_Clear(f->dev,0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,bg,1.0f,0)))return hr;
 if(FAILED(hr=IDirect3DDevice7_BeginScene(f->dev)))return hr;
 for(k=0;k<tris;k+=100)if(FAILED(hr=IDirect3DDevice7_DrawPrimitive(f->dev,D3DPT_TRIANGLELIST,D3DFVF_TLVERTEX,v+3*k,3*(tris-k<100?tris-k:100),0)))break;
 if(!end)return hr;
 if(SUCCEEDED(hr))hr=IDirect3DDevice7_EndScene(f->dev);else IDirect3DDevice7_EndScene(f->dev);
 if(SUCCEEDED(hr))hr=IDirectDrawSurface7_Flip(f->front,0,DDFLIP_WAIT);
 return hr;
}
static volatile LONG crash_now;static volatile DWORD main_tid;
static void die(const char *how) {say("   crashing now: %s\n",how);*(volatile int*)0=0x0BADF00D;}
/* case c / d: a thread that faults the moment the main thread holds the driver's callback lock */
static DWORD WINAPI crasher(void *a) {
 DWORD w[22],end=GetTickCount()+10000,me=GetCurrentProcessId(),n=0;(void)a;
 SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_TIME_CRITICAL);
 while(!crash_now)Sleep(1);
 while(GetTickCount()<end){n++;if(stats(w)&&w[0]&&w[1]==me&&w[2]==main_tid)die("a second thread, while the main thread is inside a driver callback (the lock held)");}
 say("   the main thread was not caught inside a callback in 10 s (%lu looks)\n",n);die("a second thread (the lock not caught held)");
 return 0;
}
static int child(const char *cs) {
 FS f;int k,rgb=strstr(cs,"sw")!=0||strstr(cs,"emu")!=0;char c=cs[0];HRESULT hr; /* v1.1: emu too */
 make_window("VXCRASH child");dll();
 say("child, run %s: process %08lX, window %08lX\n",cs,GetCurrentProcessId(),(DWORD)wnd);
 if(c=='d'){DWORD n=tset_fn?tset_fn(0x100,0):0xFFFFFFFFUL;say("   made token 1 (VX_D3D_TestSet 0x100): %lu entries cleared%s\n",n,tset_fn?"":" (VX_D3D_TestSet not found)");}
 if(!fs_open(&f,rgb)){say("   the child could not go full screen: nothing to crash\n");fs_close(&f);return 3;}
 for(k=0;k<30;k++){pump();if(FAILED(hr=frame(&f,0xFF000040UL,0xFF00C000UL,200,1))){say("   frame %d: %08lX\n",k,(DWORD)hr);break;}}
 say("   30 frames drawn and flipped\n");
 if(c=='a'){frame(&f,0xFF000040UL,0xFF00C000UL,200,1);die("between frames (an unhandled null write)");}
 if(c=='b'){frame(&f,0xFF000040UL,0xFFC0C000UL,1000,0);die("mid-scene (after BeginScene, 1000 triangles queued, before EndScene)");}
 if(c=='e'){HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);DWORD in[2],o[8],got=0;in[0]=0xBC;in[1]=0x4500000UL;memset(o,0,sizeof(o)); /* v1.1 run e */
  if(h!=INVALID_HANDLE_VALUE)DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);
  say("   took a 3D give-up on its own handle (TEXDBG BC 4500000): given up %lu\n",o[2]);
  die("with the engine given up (the speed list's AD: the next program must have 3D again)");}
 {DWORD tid;main_tid=GetCurrentThreadId();CreateThread(0,0,crasher,0,0,&tid);InterlockedExchange(&crash_now,1);
  for(;;){pump();frame(&f,0xFF400000UL,0xFF00C0C0UL,1000,1);}}
}
/* v1.1: what DCI gives for the screen (DCIMAN32: DCIOpenProvider, DCICreatePrimary, DCIBeginAccess), logged when the front lock is refused */
typedef struct {DWORD dwSize,dwDCICaps,dwCompression,dwMask[3],dwWidth,dwHeight;LONG lStride;DWORD dwBitCount,dwOffSurface;WORD wSelSurface,wReserved;
 DWORD dwReserved1,dwReserved2,dwReserved3;void *BeginAccess,*EndAccess,*DestroySurface;} dci_info;
static void dci_probe(void) {
 HMODULE m=LoadLibraryA("DCIMAN32.DLL");HDC (WINAPI *op)(void);void (WINAPI *cl)(HDC);int (WINAPI *cr)(HDC,dci_info**);
 int (WINAPI *be)(dci_info*,int,int,int,int);void (WINAPI *en)(dci_info*);void (WINAPI *de)(dci_info*);HDC dc;dci_info *d=0;int rc;
 if(!m){say("   DCI: DCIMAN32.DLL not loaded\n");return;}
 op=(HDC (WINAPI*)(void))GetProcAddress(m,"DCIOpenProvider");cl=(void (WINAPI*)(HDC))GetProcAddress(m,"DCICloseProvider");
 cr=(int (WINAPI*)(HDC,dci_info**))GetProcAddress(m,"DCICreatePrimary");be=(int (WINAPI*)(dci_info*,int,int,int,int))GetProcAddress(m,"DCIBeginAccess");
 en=(void (WINAPI*)(dci_info*))GetProcAddress(m,"DCIEndAccess");de=(void (WINAPI*)(dci_info*))GetProcAddress(m,"DCIDestroy");
 if(!op||!cl||!cr||!be||!en||!de){say("   DCI: DCIMAN32.DLL lacks an export\n");FreeLibrary(m);return;}
 dc=op();say("   DCI: DCIOpenProvider %08lX\n",(DWORD)dc);if(!dc){FreeLibrary(m);return;}
 rc=cr(dc,&d);say("   DCI: DCICreatePrimary %d, surface %08lX\n",rc,(DWORD)d);
 {DWORD e[10];HDC sd=GetDC(0);memset(e,0,sizeof(e));
  if(ExtEscape(sd,0x8F73,0,0,sizeof(e),(LPSTR)e)>0)say("   DCI: the driver's record (escape 8F73): creates %lu, DIB engine %ld, form %lu, offset %08lX selector %04lX, written selector %04lX offset %08lX\n",
   e[0],(long)e[1],e[4],e[6],e[7],e[8],e[9]);ReleaseDC(0,sd);}
 if(rc>=0&&d&&!IsBadReadPtr(d,sizeof(*d))){int r2;
  say("   DCI: %lux%lu, %lu bpp, stride %ld, caps %08lX, offset %08lX, selector %04X\n",d->dwWidth,d->dwHeight,d->dwBitCount,d->lStride,d->dwDCICaps,d->dwOffSurface,d->wSelSurface);
  r2=be(d,0,0,(int)d->dwWidth,(int)d->dwHeight);say("   DCI: DCIBeginAccess (whole screen) %d\n",r2);if(r2>=0)en(d);de(d);}
 cl(dc);FreeLibrary(m);
}
/* the second program: full screen, a red triangle, flipped, the front buffer read back. Exit code 0 pass, 10 + the step failed, 9 slow. */
static int second(int n,int rgb) {
 FS f;int ok=0;HRESULT hr;DWORD t;
 make_window("VXCRASH second program");
 say("second program %d: process %08lX, window %08lX\n",n,GetCurrentProcessId(),(DWORD)wnd);
 if(fs_open(&f,rgb)) {
  TLV v[3];DDSURFACEDESC2 s;tri(v,320,240,200,0xFFFF0000UL);
  t=GetTickCount();hr=IDirect3DDevice7_Clear(f.dev,0,0,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0xFF0000FFUL,1.0f,0);
  if(SUCCEEDED(hr))hr=IDirect3DDevice7_BeginScene(f.dev);
  if(SUCCEEDED(hr)){hr=IDirect3DDevice7_DrawPrimitive(f.dev,D3DPT_TRIANGLELIST,D3DFVF_TLVERTEX,v,3,0);IDirect3DDevice7_EndScene(f.dev);}
  if(step("a frame (Clear, BeginScene, DrawPrimitive, EndScene)",hr,t)) {
   t=GetTickCount();if(step("Flip",IDirectDrawSurface7_Flip(f.front,0,DDFLIP_WAIT),t)) {
    memset(&s,0,sizeof(s));s.dwSize=sizeof(s);t=GetTickCount();
    if(step("Lock(front, read)",IDirectDrawSurface7_Lock(f.front,0,&s,DDLOCK_WAIT|DDLOCK_READONLY,0),t)) {
     WORD in=*(WORD*)((BYTE*)s.lpSurface+250*s.lPitch+320*2),out=*(WORD*)((BYTE*)s.lpSurface+8*s.lPitch+8*2);
     IDirectDrawSurface7_Unlock(f.front,0);
     ok=(in>>11)>=28&&((in>>5)&63)<4&&(in&31)<4&&(out&31)>=28&&(out>>11)<4;
     say("   read back: inside %04X (red F800), outside %04X (blue 001F): %s\n",in,out,ok?"right":"WRONG");}
    else dci_probe();}}
 }
 fs_close(&f);DestroyWindow(wnd);
 if(!ok){say("second program %d: FAILED\n",n);return 10;}
 if(slow){say("second program %d: drew, but a step took over 2 s\n",n);return 9;}
 say("second program %d: passed\n",n);return 0;
}
/* Direct3D 8: full-screen 640x480 R5G6B5 with D16, a clear and a Present (vtable indices as VXAB) */
#define VT(o,i) (((void**)(*(void***)(o)))[i])
typedef struct {DWORD bw,bh,bfmt,bcount,ms,swap;HWND wnd;DWORD windowed,autoz,zfmt,flags,rate,interval;} PP8;
static int d3d8(void) {
 HMODULE m;void *(WINAPI *create)(UINT);void *d,*dev=0;PP8 pp;HRESULT hr;DWORD t;
 make_window("VXCRASH Direct3D 8");
 say("Direct3D 8 program: process %08lX, window %08lX\n",GetCurrentProcessId(),(DWORD)wnd);
 m=LoadLibrary("d3d8.dll");create=m?(void*(WINAPI*)(UINT))GetProcAddress(m,"Direct3DCreate8"):0;
 if(!create){say("   d3d8.dll not found: skipped\n");DestroyWindow(wnd);return 0;}
 d=create(220);if(!d)d=create(120);if(!d){say("   Direct3DCreate8 failed\n");DestroyWindow(wnd);return 11;}
 memset(&pp,0,sizeof(pp));pp.bw=640;pp.bh=480;pp.bfmt=23;pp.bcount=1;pp.swap=1;pp.wnd=wnd;pp.windowed=0;pp.autoz=1;pp.zfmt=80;
 t=GetTickCount();hr=((HRESULT(WINAPI*)(void*,UINT,DWORD,HWND,DWORD,PP8*,void**))VT(d,15))(d,0,1,wnd,0x20,&pp,&dev);
 say("   CreateDevice(HAL, full screen 640x480 R5G6B5, D16) %08lX%s (%lu ms)\n",(DWORD)hr,hr==(HRESULT)0x88760827L?" D3DERR_DRIVERINTERNALERROR":"",GetTickCount()-t);
 if(SUCCEEDED(hr)&&dev){
  t=GetTickCount();hr=((HRESULT(WINAPI*)(void*,DWORD,const void*,DWORD,DWORD,float,DWORD))VT(dev,36))(dev,0,0,3,0xFF00FF00UL,1.0f,0);
  if(SUCCEEDED(hr))hr=((HRESULT(WINAPI*)(void*,const void*,const void*,HWND,const void*))VT(dev,15))(dev,0,0,0,0);
  say("   Clear and Present %08lX (%lu ms)\n",(DWORD)hr,GetTickCount()-t);
  ((ULONG(WINAPI*)(void*))VT(dev,2))(dev);}
 ((ULONG(WINAPI*)(void*))VT(d,2))(d);DestroyWindow(wnd);
 return SUCCEEDED(hr)?0:11;
}
/* EmulationOnly for run a-emu; VXCRASH_OLD keeps the value it had (0xFFFFFFFF: none) until it is put back */
static const char ddkey[]="Software\\Microsoft\\DirectDraw";
static void emu_restore(void) {
 HKEY k;DWORD old,n=4,ty;
 if(RegOpenKeyEx(HKEY_LOCAL_MACHINE,ddkey,0,KEY_ALL_ACCESS,&k)!=ERROR_SUCCESS)return;
 if(RegQueryValueEx(k,"VXCRASH_OLD",0,&ty,(BYTE*)&old,&n)==ERROR_SUCCESS){
  if(old==0xFFFFFFFFUL)RegDeleteValue(k,"EmulationOnly");else RegSetValueEx(k,"EmulationOnly",0,REG_DWORD,(BYTE*)&old,4);
  RegDeleteValue(k,"VXCRASH_OLD");say("EmulationOnly put back (%s)\n",old==0xFFFFFFFFUL?"none":old?"1":"0");}
 RegCloseKey(k);
}
static int emu_set(void) {
 HKEY k;DWORD old=0xFFFFFFFFUL,n=4,ty,one=1;
 if(RegCreateKeyEx(HKEY_LOCAL_MACHINE,ddkey,0,0,0,KEY_ALL_ACCESS,0,&k,0)!=ERROR_SUCCESS)return 0;
 if(RegQueryValueEx(k,"EmulationOnly",0,&ty,(BYTE*)&old,&n)!=ERROR_SUCCESS)old=0xFFFFFFFFUL;
 RegSetValueEx(k,"VXCRASH_OLD",0,REG_DWORD,(BYTE*)&old,4);RegSetValueEx(k,"EmulationOnly",0,REG_DWORD,(BYTE*)&one,4);RegCloseKey(k);return 1;
}
static DWORD spawn(const char *args,DWORD *pid,int dialog) {
 char cmd[MAX_PATH+64];STARTUPINFO si;PROCESS_INFORMATION pi;DWORD t0,code=0xFFFFFFFFUL,r,warned=0;
 sprintf(cmd,"\"%s\" %s%s",exepath,args,dialog?" dialog":"");memset(&si,0,sizeof(si));si.cb=sizeof(si);
 if(!CreateProcess(0,cmd,0,0,FALSE,0,0,0,&si,&pi)){say("CreateProcess(%s) failed: %lu\n",args,GetLastError());return 0xFFFFFFFEUL;}
 *pid=pi.dwProcessId;t0=GetTickCount();
 for(;;){r=WaitForSingleObject(pi.hProcess,500);if(r==WAIT_OBJECT_0)break;
  if(!warned&&GetTickCount()-t0>(dialog?30000UL:10000UL)){warned=1;say("   process %08lX (%s) has not ended after %lu s%s\n",pi.dwProcessId,args,(GetTickCount()-t0)/1000,dialog?" (close the fault dialog)":"");}
  if(GetTickCount()-t0>(dialog?300000UL:60000UL)){say("   process %08lX ended by VXCRASH after %lu s\n",pi.dwProcessId,(GetTickCount()-t0)/1000);TerminateProcess(pi.hProcess,99);WaitForSingleObject(pi.hProcess,5000);break;}}
 GetExitCodeProcess(pi.hProcess,&code);
 if(GetTickCount()-t0>2000&&args[0]!='/')say("   (it took %lu ms to end)\n",GetTickCount()-t0);
 CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
 return code;
}
static int run(const char *cs,int dialog) {
 char a[64];DWORD pid,code,t0;int k,fails=0,rgb=strstr(cs,"sw")||strstr(cs,"emu");
 say("== run %s\n",cs);
 if(strstr(cs,"emu")){if(!emu_set()){say("   EmulationOnly could not be set: run skipped\n");return 1;}say("   EmulationOnly = 1 for this run (the second programs use the RGB device: no hardware device then)\n");}
 show_stats("before");
 sprintf(a,"/child %s",cs);t0=GetTickCount();code=spawn(a,&pid,dialog);
 say("the child %08lX ended: exit code %08lX%s after %lu ms\n",pid,code,code==0xC0000005UL?" (access violation, as intended)":"",GetTickCount()-t0);
 Sleep(500);show_stats("after the crash");
 for(k=1;k<=3;k++){sprintf(a,"/second %d%s",k,rgb?" sw":"");code=spawn(a,&pid,0);if(code){fails++;say("   second program %d (%08lX): exit code %lu\n",k,pid,code);}Sleep(300);}
 code=spawn("/d3d8",&pid,0);if(code&&!strstr(cs,"emu")){fails++;say("   the Direct3D 8 program failed\n");}
 {HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);DWORD in[2],o[8],got=0;in[0]=0xBC;in[1]=0x450;memset(o,0,sizeof(o)); /* v1.1: AD's counts */
  if(h!=INVALID_HANDLE_VALUE){DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);CloseHandle(h);}
  say("   3D give-ups: owners gone %lu, given back %lu, resets that failed %lu; given up now %lu\n",o[2],o[3],o[4],o[6]);
  if(cs[0]=='e'&&(o[3]<1||o[6])){fails++;say("   run e: 3D was not given back after its owner died\n");}}
 show_stats("after the second programs");
 if(strstr(cs,"emu"))emu_restore();
 say("== run %s: %s\n\n",cs,fails?"FAILED":"passed");
 return fails;
}
/* v1.2 (.831B, the advisor's GIVEUP_GUARD_831B): run g, the give-up guard, with the driver's fake give-up (TEXDBG BC 4500000, owned by
 * the asking handle) and readiness questions (VX_IOCTL_3DN_INFO, which lift). About 4 minutes; nothing is crashed or drawn. Parts:
 *  a  one program, two give-ups, the second right after its lift: given back after the first; at the second (its second strike) benched,
 *     and a second program asking 2.5 s later gets 3D back (the bench is that program's alone)
 *  b  the benched program closes and starts again (a new handle): not benched
 *  c  two programs taking turns: each benched at its own second strike
 *  e  one give-up, 31 s of running, another: not benched (the count started again at 1); a third at once: benched
 *  d  a program that exits and starts again after each give-up (a new handle each time): from the fifth give-up in 60 s the lift waits
 *     longer each time (4, 8 s), the backstop
 * Between parts the test waits 61 s so the 60 s give-up count starts empty. */
static HANDLE vx_open(void) {return CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);}
static void vx_giveup(HANDLE h) {DWORD in[2],o[8],got=0;in[0]=0xBC;in[1]=0x4500000UL;memset(o,0,sizeof(o));DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);}
static void vx_ad(HANDLE h,DWORD *o) {DWORD in[2],got=0;in[0]=0xBC;in[1]=0x450;memset(o,0,32);DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);}
static DWORD vx_gave_up(HANDLE h) {DWORD o[8];vx_ad(h,o);return o[6];}
static DWORD vx_benched(HANDLE h) {DWORD o[8];vx_ad(h,o);return o[7];}
static void vx_info(HANDLE h) {static DWORD b[64];DWORD got=0;DeviceIoControl(h,0x85500020UL,NULL,0,b,sizeof(b),&got,0);}
static void vx_guard(HANDLE h,DWORD *o) {DWORD in[2],got=0;in[0]=0xBC;in[1]=0x451;memset(o,0,32);DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);}
/* a give-up by h, then 2.5 s, then h asks: 1 when 3D was given back (globally) */
static int gu_cycle(HANDLE h) {vx_giveup(h);vx_info(h);if(!vx_gave_up(h))return -1;Sleep(2500);vx_info(h);return !vx_gave_up(h);}
static int run_guard(void) {
 HANDLE h,h2,hb;int k,fails=0,r;DWORD g[8];
 say("== run g: the give-up guard (.831B): strikes, the bench, the backstop; about 4 minutes, nothing drawn\n");
 if((h=vx_open())==INVALID_HANDLE_VALUE){say("   the driver does not answer\n== run g: FAILED\n\n");return 1;}
 /* a */
 for(k=0;k<2;k++){r=gu_cycle(h);
  if(k<1){say("   a: give-up %d: given back %d, benched %lu (want 1, 0)\n",k+1,r,vx_benched(h));if(r!=1||vx_benched(h))fails++;}
  else{h2=vx_open();vx_info(h2);say("   a: give-up 2 (second strike): benched %lu (want 1); another program: given up %lu, benched %lu (want 0, 0)\n",vx_benched(h),vx_gave_up(h2),vx_benched(h2));
   if(!vx_benched(h)||vx_gave_up(h2)||vx_benched(h2))fails++;CloseHandle(h2);}}
 /* b */
 CloseHandle(h);h=vx_open();vx_info(h);say("   b: closed and started again: benched %lu (want 0)\n",vx_benched(h));if(vx_benched(h))fails++;CloseHandle(h);
 say("   (61 s for the 60 s count)\n");Sleep(61000);
 /* c */
 h=vx_open();h2=vx_open();
 for(k=0;k<2;k++){int ra=gu_cycle(h),rb;DWORD ba=vx_benched(h);rb=gu_cycle(h2);
  say("   c: turn %d: first program given back %d benched %lu, second given back %d benched %lu (want benched at turn 2 only)\n",k+1,ra,ba,rb,vx_benched(h2));
  if(ba!=(DWORD)(k==1)||vx_benched(h2)!=(DWORD)(k==1))fails++;}
 CloseHandle(h);CloseHandle(h2);
 say("   (61 s for the 60 s count)\n");Sleep(61000);
 /* e */
 h=vx_open();r=gu_cycle(h);say("   e: give-up 1: given back %d; 31 s of running\n",r);Sleep(31000);
 r=gu_cycle(h);say("   e: give-up 2 after 31 s: given back %d, benched %lu (want 1, 0)\n",r,vx_benched(h));if(r!=1||vx_benched(h))fails++;
 r=gu_cycle(h);say("   e: give-up 3 at once: benched %lu (want 1: give-up 2 started the count again at 1)\n",vx_benched(h));if(!vx_benched(h))fails++;CloseHandle(h);
 say("   (61 s for the 60 s count)\n");Sleep(61000);
 /* d */
 hb=vx_open();
 for(k=0;k<6;k++){DWORD t0,ms;h=vx_open();vx_giveup(h);CloseHandle(h);t0=GetTickCount();
  do{Sleep(100);vx_info(hb);}while(vx_gave_up(hb)&&GetTickCount()-t0<70000UL);ms=GetTickCount()-t0;vx_guard(hb,g);
  say("   d: give-up %d by a program that then exits: 3D back after %lu ms; give-ups in 60 s %lu, delay for all %lu ms\n",k+1,ms,g[4],g[3]);
  if(k<4&&ms>1500)fails++;if(k==4&&(ms<3500||ms>6000))fails++;if(k==5&&(ms<7500||ms>10000))fails++;}
 CloseHandle(hb);
 say("== run g: %s\n\n",fails?"FAILED":"passed");
 return fails;
}
/* v1.4 (.853, REVIEW_852B 43a): run h (by name only), a give-up's owner when the program draws by SUBMITN alone. Program A asks (INFO), program
 * B asks and closes (the driver's last 3D handle cleared), then A sends a SUBMITN only (one empty packet: refused, nothing drawn) and a
 * give-up is taken as one found outside a request (GDI, a mode set: TEXDBG BC 4500001, owned by the last handle that made a 3D request).
 * A then closes: up to .852 SUBMITN did not count as a 3D request, so the give-up had no owner (lifted only when the next program asked,
 * and no strike for A); now it is A's: A's close counts as its owner gone (AD's count, BC 450 word 2). */
static int run_owner(void) {
 HANDLE a,b,c;DWORD o0[8],o1[8],in[2],got=0,res[2];static vx3dn_packet pk;int fails=0;
 say("== run h: a give-up's owner when a program draws by SUBMITN alone (.853), a few seconds, nothing drawn\n");
 if((a=vx_open())==INVALID_HANDLE_VALUE){say("   the driver does not answer\n== run h: FAILED\n\n");return 1;}
 vx_info(a);b=vx_open();vx_info(b);CloseHandle(b);
 memset(&pk,0,sizeof(pk));res[0]=res[1]=0;DeviceIoControl(a,VX_IOCTL_3DN_SUBMITN,&pk,sizeof(pk),res,8,&got,0);
 say("   A's SUBMITN (one empty packet): %08lX, %lu done (refused: want not 0, 0)\n",res[0],res[1]);
 in[0]=0xBC;in[1]=0x4500001UL;memset(o0,0,sizeof(o0));DeviceIoControl(a,0x85500022UL,in,8,o0,32,&got,0);
 vx_ad(a,o0);say("   the give-up taken as one outside a request: given up %lu (want 1); owners gone so far %lu\n",o0[6],o0[2]);
 if(!o0[6]){say("   WRONG TEST: no give-up (a driver before .853?)\n== run h: FAILED\n\n");CloseHandle(a);return 1;}
 CloseHandle(a);Sleep(500);
 c=vx_open();vx_ad(c,o1);
 say("   A closed: give-ups whose owner has gone %lu (want %lu: A owned it; up to .852 %lu, no owner)\n",o1[2],o0[2]+1,o0[2]);
 if(o1[2]!=o0[2]+1)fails++;
 vx_info(c);Sleep(2500);vx_info(c);vx_ad(c,o1);if(o1[6])say("   3D still given up after another program asked: %lu\n",o1[6]);CloseHandle(c);
 say("== run h: %s\n\n",fails?"FAILED":"passed");
 return fails;
}
/* v1.5 (.878, RESPONSE_878 94f): run v (by name only, CRASHV.BAT; never in QUICK or ALL): vertices no T&L should send, through the
 * driver's T&L on a hardware-vertex-processing device (SPD878: its vertices go into the HAL's slots unchecked by the VxD, made safe in
 * the copy). Untransformed XYZ | TEX1 triangles (a 10 x 10 grid and a single triangle each case) with NaN, infinities, 1e30, -1e30 and
 * denormals in the positions and in the texture coordinates. After each case: a frame drawn right (the engine still answers, the state
 * still right) and every step under 2 s. At the end: four video-memory textures filled with a pattern before the cases still hold it
 * (nothing drawn outside the target). Pass: every check frame right, no slow step, every pattern intact. */
static void *bv_dev;static DWORD bv_fmt;
typedef HRESULT (WINAPI *BV0)(void*);typedef HRESULT (WINAPI *BV1)(void*,DWORD);typedef HRESULT (WINAPI *BV2)(void*,DWORD,DWORD);typedef HRESULT (WINAPI *BV3)(void*,DWORD,DWORD,DWORD);
typedef struct {long pitch;void *bits;} BVLR;
/* v1.6 (.878, the second review: Direct3D 8 refuses LockRect on a D3DPOOL_DEFAULT texture, VXDX8 v1.9's lesson): the canaries are lockable
 * render targets in the back buffer's format (video memory, locked where they are), the pattern written and compared in that format; the
 * check frame's texture is a managed one filled solid white (the pattern never read FFFFFF) */
static DWORD bv_bpp(void) {return bv_fmt>=23&&bv_fmt<=25?2UL:4UL;}
static DWORD bv_mask(void) {return bv_fmt==21?0xFFFFFFFFUL:bv_fmt==23||bv_fmt==25?0xFFFFUL:bv_fmt==24?0x7FFFUL:0xFFFFFFUL;}
static DWORD bv_pat(DWORD c,DWORD x,DWORD y) {return (c^(x*0x01010101UL)^(y<<16)^(y<<5))&bv_mask();}
static DWORD bv_get(const BVLR *lr,DWORD x,DWORD y) {const char *r=(const char*)lr->bits+y*lr->pitch;return (bv_bpp()==2?((const WORD*)r)[x]:((const DWORD*)r)[x])&bv_mask();}
static int bv_canary(void **t,DWORD c) {BVLR lr;DWORD x,y;HRESULT hr;
 hr=((HRESULT(WINAPI*)(void*,UINT,UINT,DWORD,DWORD,BOOL,void**))VT(bv_dev,25))(bv_dev,64,64,bv_fmt,0,TRUE,t); /* CreateRenderTarget: lockable */
 if(hr||!*t){say("   canary %08lX not made (CreateRenderTarget %08lX): one pattern fewer\n",c,(DWORD)hr);*t=0;return 0;}
 if(((HRESULT(WINAPI*)(void*,BVLR*,const void*,DWORD))VT(*t,9))(*t,&lr,0,0)){say("   canary %08lX not locked: one pattern fewer\n",c);((ULONG(WINAPI*)(void*))VT(*t,2))(*t);*t=0;return 0;}
 for(y=0;y<64;y++){char *r=(char*)lr.bits+y*lr.pitch;for(x=0;x<64;x++)if(bv_bpp()==2)((WORD*)r)[x]=(WORD)bv_pat(c,x,y);else((DWORD*)r)[x]=bv_pat(c,x,y);}
 ((HRESULT(WINAPI*)(void*))VT(*t,10))(*t);return 1;}
static int bv_same(void *t,DWORD c) {BVLR lr;DWORD x,y,bad=0;
 if(((HRESULT(WINAPI*)(void*,BVLR*,const void*,DWORD))VT(t,9))(t,&lr,0,0x10))return 0; /* READONLY */
 for(y=0;y<64;y++)for(x=0;x<64;x++)if(bv_get(&lr,x,y)!=bv_pat(c,x,y))bad++;((HRESULT(WINAPI*)(void*))VT(t,10))(t);return bad==0;}
static int bv_white(void **t) {BVLR lr;DWORD x,y;
 if(((HRESULT(WINAPI*)(void*,UINT,UINT,UINT,DWORD,DWORD,DWORD,void**))VT(bv_dev,20))(bv_dev,64,64,1,0,21,1,t)||!*t)return 0; /* A8R8G8B8, D3DPOOL_MANAGED */
 if(((HRESULT(WINAPI*)(void*,UINT,BVLR*,const void*,DWORD))VT(*t,16))(*t,0,&lr,0,0))return 0;
 for(y=0;y<64;y++)for(x=0;x<64;x++)((DWORD*)((char*)lr.bits+y*lr.pitch))[x]=0xFFFFFFFFUL;((HRESULT(WINAPI*)(void*,UINT))VT(*t,17))(*t,0);return 1;}
static DWORD bv_pixel(int x,int y) {void *bb=0;BVLR lr;DWORD v=0xFFFFFFFFUL;
 if(((HRESULT(WINAPI*)(void*,UINT,DWORD,void**))VT(bv_dev,16))(bv_dev,0,0,&bb)||!bb)return v;
 if(!((HRESULT(WINAPI*)(void*,BVLR*,const void*,DWORD))VT(bb,9))(bb,&lr,0,0x10)){ /* 16-bit formats (23 R5G6B5, 24-25 X1R5G5B5): white reads FFFF / 7FFF */
  if(bv_fmt>=23&&bv_fmt<=25){WORD w=((WORD*)((char*)lr.bits+y*lr.pitch))[x];v=(bv_fmt==23?w==0xFFFF:(w&0x7FFF)==0x7FFF)?0xFFFFFFUL:w;}else v=((DWORD*)((char*)lr.bits+y*lr.pitch))[x]&0xFFFFFFUL;
  ((HRESULT(WINAPI*)(void*))VT(bb,10))(bb);}
 ((ULONG(WINAPI*)(void*))VT(bb,2))(bb);return v;}
static int bv_draw(const float *v,DWORD n) { /* n triangles of XYZ | TEX1 (5 floats a vertex) */
 HRESULT hr;((BV0)VT(bv_dev,34))(bv_dev);hr=((HRESULT(WINAPI*)(void*,DWORD,UINT,const void*,UINT))VT(bv_dev,72))(bv_dev,4,n,v,20);((BV0)VT(bv_dev,35))(bv_dev);return SUCCEEDED(hr);}
static int run_badverts(void) {
 HMODULE m;void *(WINAPI *create)(UINT);void *d,*tx=0,*cn[4]={0,0,0,0};PP8 pp;HRESULT hr;DWORD t,k,fails=0,mode[4];
 static float v[600*5];static const DWORD badw[]={0x7FC00000UL,0x7F800000UL,0xFF800000UL,0x7149F2CAUL,0xF149F2CAUL,0x000116C2UL,0x80000001UL,0xFFFFFFFFUL};
 static const char *const badn[]={"NaN","+inf","-inf","1e30","-1e30","a denormal","-denormal","all bits"};
 say("== run v (.878): bad vertices through the driver's T&L (hardware vertex processing; SPD878's slots)\n");
 make_window("VXCRASH run v");
 m=LoadLibrary("d3d8.dll");create=m?(void*(WINAPI*)(UINT))GetProcAddress(m,"Direct3DCreate8"):0;
 if(!create){say("   d3d8.dll not found: skipped\n");DestroyWindow(wnd);return 0;}
 d=create(220);if(!d){say("   Direct3DCreate8 failed\n");DestroyWindow(wnd);return 1;}
 ((HRESULT(WINAPI*)(void*,UINT,DWORD*))VT(d,8))(d,0,mode);bv_fmt=mode[3];
 memset(&pp,0,sizeof(pp));pp.bw=256;pp.bh=256;pp.bfmt=mode[3];pp.bcount=1;pp.swap=3;pp.wnd=wnd;pp.windowed=1;pp.flags=1;
 bv_dev=0;hr=((HRESULT(WINAPI*)(void*,UINT,DWORD,HWND,DWORD,PP8*,void**))VT(d,15))(d,0,1,wnd,0x40,&pp,&bv_dev);
 say("   CreateDevice (HAL, hardware vertex processing, 256 x 256 windowed, format %lu): %08lX\n",mode[3],(DWORD)hr);
 if(FAILED(hr)||!bv_dev){((ULONG(WINAPI*)(void*))VT(d,2))(d);DestroyWindow(wnd);say("== run v: FAILED (no hardware-vertex-processing device)\n\n");return 1;}
 for(k=0;k<4;k++)bv_canary(&cn[k],0xA5000000UL+k*0x111111UL); /* v1.6: a canary that cannot be made is noted, not a failure of the vertices */
 if(!bv_white(&tx)){say("   the white texture not made\n");fails++;}
 ((BV2)VT(bv_dev,50))(bv_dev,137,0);((BV2)VT(bv_dev,50))(bv_dev,7,0);((BV2)VT(bv_dev,50))(bv_dev,22,1); /* lighting, Z off; cull none */
 ((BV2)VT(bv_dev,61))(bv_dev,0,(DWORD)tx);((BV3)VT(bv_dev,63))(bv_dev,0,1,2);((BV3)VT(bv_dev,63))(bv_dev,0,2,2); /* SELECTARG1 TEXTURE */
 ((BV1)VT(bv_dev,76))(bv_dev,0x102); /* XYZ | TEX1 */
 for(k=0;k<sizeof(badw)/sizeof(badw[0])*7;k++){DWORD b=badw[k%8],where=k/8,i,j,n=0;
  /* the grid: 10 x 10 cells, two triangles each, x y in -0.9 .. 0.9, z 0.5, u v 0 .. 1; one word of every 7th vertex made bad: where 0-2 x y z,
   * 3-4 u v, 5 x and u, 6 every word */
  for(j=0;j<10;j++)for(i=0;i<10;i++){static const int cx[6]={0,1,0,1,1,0},cy[6]={0,0,1,0,1,1};int q;
   for(q=0;q<6;q++){float *p=v+(n*6+q)*5;p[0]=-0.9f+0.18f*(i+cx[q]);p[1]=-0.9f+0.18f*(j+cy[q]);p[2]=0.5f;p[3]=(i+cx[q])/10.0f;p[4]=(j+cy[q])/10.0f;
    if(((n*6+q)%7)==3){DWORD *w=(DWORD*)p;if(where==6){w[0]=w[1]=w[2]=w[3]=w[4]=b;}else if(where==5){w[0]=b;w[3]=b;}else w[where==3?3:where==4?4:where]=b;}}
   n++;}
  t=GetTickCount();
  ((HRESULT(WINAPI*)(void*,DWORD,const void*,DWORD,DWORD,float,DWORD))VT(bv_dev,36))(bv_dev,0,0,1,0xFF202020UL,1.0f,0);
  bv_draw(v,200);bv_draw(v+((k*3)%590)*5,1);
  ((HRESULT(WINAPI*)(void*,const void*,const void*,HWND,const void*))VT(bv_dev,15))(bv_dev,0,0,0,0);pump();
  /* the check frame: a quad of the white texture over the whole target */
  {static float ok[6*5];static const float qx[6]={-1,1,-1,1,1,-1},qy[6]={-1,-1,1,-1,1,1};int q;DWORD px;
   for(q=0;q<6;q++){ok[q*5]=qx[q];ok[q*5+1]=qy[q];ok[q*5+2]=0.5f;ok[q*5+3]=(qx[q]+1)/2;ok[q*5+4]=(1-qy[q])/2;}
   ((HRESULT(WINAPI*)(void*,DWORD,const void*,DWORD,DWORD,float,DWORD))VT(bv_dev,36))(bv_dev,0,0,1,0xFF000000UL,1.0f,0);
   bv_draw(ok,2);px=bv_pixel(128,128);
   if(px!=0xFFFFFFUL||GetTickCount()-t>2000){say("   case %2lu (%s in %s): check frame %06lX (want FFFFFF), %lu ms WRONG\n",k,badn[k%8],where==6?"every word":where==5?"x and u":where==4?"v":where==3?"u":where==2?"z":where==1?"y":"x",px,GetTickCount()-t);fails++;}
   else say("   case %2lu (%s in %s): drawn, the check frame right, %lu ms\n",k,badn[k%8],where==6?"every word":where==5?"x and u":where==4?"v":where==3?"u":where==2?"z":where==1?"y":"x",GetTickCount()-t);}}
 for(k=0;k<4;k++)if(cn[k]&&!bv_same(cn[k],0xA5000000UL+k*0x111111UL)){say("   canary %lu changed: something was drawn outside the target WRONG\n",k);fails++;}
 if(stats_fn){DWORD z[1130];DWORD (WINAPI *qp)(DWORD*,DWORD)=(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(GetModuleHandle("VXDDRAW.DLL"),"VX_D3D_QueryPhases");
  if(qp&&qp(z,1130)==1130)say("   the driver: slots %s, %lu slot packets, %lu vertices written to slots\n",z[1129]?"on":"off",z[1122],z[1124]);}
 ((BV2)VT(bv_dev,61))(bv_dev,0,0);for(k=0;k<4;k++)if(cn[k])((ULONG(WINAPI*)(void*))VT(cn[k],2))(cn[k]);if(tx)((ULONG(WINAPI*)(void*))VT(tx,2))(tx);
 ((ULONG(WINAPI*)(void*))VT(bv_dev,2))(bv_dev);((ULONG(WINAPI*)(void*))VT(d,2))(d);DestroyWindow(wnd);
 say("== run v: %s\n\n",fails?"FAILED":"passed");return fails!=0;
}
int main(int argc,char **argv) {
 char *p;int k,dialog=0,fails=0,any=0;static const char *const all[]={"a","b","c","d","e","a-sw","a-emu"};
 GetModuleFileName(0,exepath,sizeof(exepath));strcpy(logpath,exepath);p=strrchr(logpath,'\\');if(p)strcpy(p+1,"VXCRASH.LOG");else strcpy(logpath,"VXCRASH.LOG");
 for(k=1;k<argc;k++)if(!stricmp(argv[k],"dialog"))dialog=1;
 if(argc>=3&&!strcmp(argv[1],"/child")){if(!dialog)SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);return child(argv[2]);}
 if(argc>=2&&!strcmp(argv[1],"/second"))return second(argc>=3?atoi(argv[2]):0,argc>=4&&!strcmp(argv[3],"sw"));
 if(argc>=2&&!strcmp(argv[1],"/d3d8"))return d3d8();
 {FILE *f=fopen(logpath,"w");if(f)fclose(f);}
 say(VER": crashes a full-screen Direct3D 7 program and checks the next program can still go full screen\n");
 {HANDLE v=CreateFile("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD in=0x75,o[8],got=0;memset(o,0,sizeof(o));
  if(v!=INVALID_HANDLE_VALUE){if(DeviceIoControl(v,0x85500022UL,&in,4,o,32,&got,0))say("the VxD's build: .%lu\n",o[1]%1000UL);CloseHandle(v);}}
 dll();emu_restore();
 for(k=1;k<argc;k++){int j;for(j=0;j<7;j++)if(!stricmp(argv[k],all[j])){any=1;fails+=run(all[j],dialog)!=0;} /* v1.2: a-emu selectable (the loop stopped at 6) */
  if(!stricmp(argv[k],"g")){any=1;fails+=run_guard()!=0;}
  if(!stricmp(argv[k],"h")){any=1;fails+=run_owner()!=0;}
  if(!stricmp(argv[k],"v")){any=1;fails+=run_badverts()!=0;}} /* v1.5 (.878): run v, by name only (CRASHV.BAT) */
 if(!any)for(k=0;k<6;k++)fails+=run(all[k],dialog)!=0; /* run g only by name (about 4 minutes): GUARD.BAT */
 say("%s\n",fails?"VXCRASH: FAILED (see the runs above)":"VXCRASH: every run passed");
 return fails?2:0;
}
