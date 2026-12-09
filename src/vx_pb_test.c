/* VXPB v1.1 (driver .874, review B of .873: v1.0's 2 and 3 passed on .872 too): 2 fills video memory between create and make-current, so the
 * surfaces must be fitted again (R10-34), and the pbuffer is double-buffered and swapped with no room for a video front (R10-32's copy);
 * 4 (new) loses the primary with a same-mode exclusive set and asks LOST (R10-33: 1).
 * VXPB v1.0 (driver .873): the OpenGL ICD's pbuffers and pixel-format queries, CRITIQUE_R10_869_U2 R10-32 to R10-35, in a small window.
 * 1. wglGetPixelFormatAttribivARB with layer 1: the layer-independent attributes 0x2000-0x2009 (draw to window, acceleration, swap
 *    method...) answered as for layer 0; a layer attribute (colour bits, 0x2014) refused (R10-35; .872 refused them all).
 * 2. A pbuffer asked for at 8192 x 8192 with WGL_PBUFFER_LARGEST_ARB: made at whatever fits; WGL_PBUFFER_WIDTH / HEIGHT must be the size
 *    drawn (a clear, then its last pixel read back blue), and LOST 0 (R10-34: the size fitted again when the surfaces are made).
 * 3. A double-buffered 64 x 48 pbuffer: the back cleared green, SwapBuffers on its DC, the front read back green (R10-32: when the
 *    front could not be made the swap went to the hidden window and the front read black). Then LOST 0 (R10-33).
 * Writes VXPB.LOG beside the program; the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <GL/gl.h>
#include <ddraw.h>
#ifndef GL_FRONT
#define GL_FRONT 0x0404
#endif
static FILE *lf;static int fails;
static void say(const char *f,...) {char t[512];va_list a;va_start(a,f);_vsnprintf(t,sizeof(t)-1,f,a);va_end(a);t[sizeof(t)-1]=0;if(lf){fputs(t,lf);fflush(lf);}}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {return DefWindowProcA(h,m,w,l);}
typedef BOOL (WINAPI *cpf_fn)(HDC,const int*,const FLOAT*,UINT,int*,UINT*);typedef HANDLE (WINAPI *cpb_fn)(HDC,int,int,int,const int*);
typedef HDC (WINAPI *gpd_fn)(HANDLE);typedef int (WINAPI *rpd_fn)(HANDLE,HDC);typedef BOOL (WINAPI *dpb_fn)(HANDLE);typedef BOOL (WINAPI *qpb_fn)(HANDLE,int,int*);
typedef BOOL (WINAPI *gpi_fn)(HDC,int,int,UINT,const int*,int*);
static cpf_fn cpf;static cpb_fn cpb;static gpd_fn gpd;static rpd_fn rpd;static dpb_fn dpb;static qpb_fn qpb;static gpi_fn gpi;
/* a pbuffer of format fmt, w x h (attr: its attributes), current; clear to (r,g,b); after `swap` a SwapBuffers and the front read;
 * reports its size and the pixel at (x,y) (-1: the last one) */
/* v1.1: video memory taken by offscreen surfaces (DirectDraw 7, its own object), so a pbuffer made after must be fitted to what is left */
static const GUID my_IID_DD7={0x15e65ec0,0x3b9c,0x11d2,{0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b}};
static LPDIRECTDRAW7 dd7;static LPDIRECTDRAWSURFACE7 hog[256];static int nhog;
static int dd_open(void) {HMODULE h=LoadLibraryA("DDRAW.DLL");HRESULT (WINAPI *cr)(GUID*,LPVOID*,REFIID,IUnknown*)=h?(HRESULT (WINAPI*)(GUID*,LPVOID*,REFIID,IUnknown*))GetProcAddress(h,"DirectDrawCreateEx"):0;
 return cr&&cr(NULL,(LPVOID*)&dd7,&my_IID_DD7,NULL)==DD_OK;}
static DWORD vfree(void) {DDSCAPS2 c;DWORD t=0,f=0;memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_VIDEOMEMORY|DDSCAPS_LOCALVIDMEM;if(dd7)IDirectDraw7_GetAvailableVidMem(dd7,&c,&t,&f);return f;}
static void hog_fill(DWORD leave) { /* 1 MB surfaces (512 x 512 x 32) until less than leave is free, then smaller */
 DWORD sz=512;IDirectDraw7_SetCooperativeLevel(dd7,NULL,DDSCL_NORMAL);
 while(nhog<256&&sz>=32){DDSURFACEDESC2 d;LPDIRECTDRAWSURFACE7 s=0;if(vfree()<=leave)break;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);d.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;
  d.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN|DDSCAPS_VIDEOMEMORY;d.dwWidth=sz;d.dwHeight=sz;if(IDirectDraw7_CreateSurface(dd7,&d,&s,0)==DD_OK&&s)hog[nhog++]=s;else sz/=2;}}
static void hog_free(void) {while(nhog){nhog--;IDirectDrawSurface7_Release(hog[nhog]);}}
static DWORD fill_before; /* bytes to leave free before the first MakeCurrent (0: no filling) */static int cw0,ch0; /* the size create answered */
static int pb_run(HDC dc,int fmt,int w,int h,const int *attr,float r,float g,float b,int swap,int *pw,int *ph,GLubyte *px,int *lost) {
 HANDLE pb;HDC pdc=0;HGLRC prc=0,orc=wglGetCurrentContext();HDC odc=wglGetCurrentDC();int ok=0;
 *pw=*ph=0;*lost=-1;memset(px,0,4);
 if(!(pb=cpb(dc,fmt,w,h,attr))){say("   wglCreatePbufferARB(%d x %d) failed (%lu)\n",w,h,(unsigned long)GetLastError());return 0;}
 if(!(pdc=gpd(pb))){say("   wglGetPbufferDCARB failed\n");dpb(pb);return 0;}
 qpb(pb,0x2034,pw);qpb(pb,0x2035,ph);cw0=*pw;ch0=*ph;
 if(fill_before){int cw=*pw,ch=*ph;hog_fill(fill_before);say("   created %d x %d; video memory then filled to %lu KB free (%d surfaces)\n",cw,ch,(unsigned long)(vfree()>>10),nhog);}
 if((prc=wglCreateContext(pdc))!=0&&wglMakeCurrent(pdc,prc)){
  qpb(pb,0x2034,pw);qpb(pb,0x2035,ph); /* after the surfaces are made (the first MakeCurrent) */
  glViewport(0,0,*pw,*ph);glClearColor(r,g,b,1);glClear(GL_COLOR_BUFFER_BIT);glFinish();
  if(swap){SwapBuffers(pdc);glReadBuffer(GL_FRONT);}
  glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(*pw>0?*pw-1:0,*ph>0?*ph-1:0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
  ok=glGetError()==GL_NO_ERROR;qpb(pb,0x2036,lost);
  wglMakeCurrent(odc,orc);}
 else say("   no context on the pbuffer's DC (%lu)\n",(unsigned long)GetLastError());
 if(prc)wglDeleteContext(prc);rpd(pb,pdc);dpb(pb);if(!wglGetCurrentContext())wglMakeCurrent(odc,orc);
 return ok;
}
int main(void) {
 WNDCLASSA wc;HWND w;HDC dc;HGLRC rc;PIXELFORMATDESCRIPTOR pfd;int pf;char lp[MAX_PATH],*q;
 GetModuleFileNameA(0,lp,sizeof(lp));q=strrchr(lp,'\\');if(q)strcpy(q+1,"VXPB.LOG");else strcpy(lp,"VXPB.LOG");lf=fopen(lp,"w");
 say("VXPB v1.1 (driver .874): pbuffers (largest fitted at make-current, a double-buffered swap with no room for a video front, lost after a mode set) and layer-independent pixel-format attributes\n");
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXPB";RegisterClassA(&wc);
 w=CreateWindowA("VXPB","VXPB",WS_OVERLAPPEDWINDOW|WS_VISIBLE,20,20,200,150,0,0,wc.hInstance,0);if(!w){say("no window\nFAILED\n");return 1;}dc=GetDC(w);
 memset(&pfd,0,sizeof(pfd));pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=16;pfd.cDepthBits=16;
 pf=ChoosePixelFormat(dc,&pfd);if(!pf||!SetPixelFormat(dc,pf,&pfd)||!(rc=wglCreateContext(dc))||!wglMakeCurrent(dc,rc)){say("no OpenGL context on the window\nFAILED\n");return 1;}
 {PROC si_=wglGetProcAddress("wglSwapIntervalEXT");if(si_)((BOOL (WINAPI*)(int))si_)(0);} /* .883: interval 0 for our own timings (the ICD's default is adaptive now: CRITIQUE_882_RESULTS A5) */
 say("renderer: %s, version %s\n",(const char*)glGetString(GL_RENDERER),(const char*)glGetString(GL_VERSION));
 cpf=(cpf_fn)wglGetProcAddress("wglChoosePixelFormatARB");cpb=(cpb_fn)wglGetProcAddress("wglCreatePbufferARB");gpd=(gpd_fn)wglGetProcAddress("wglGetPbufferDCARB");
 rpd=(rpd_fn)wglGetProcAddress("wglReleasePbufferDCARB");dpb=(dpb_fn)wglGetProcAddress("wglDestroyPbufferARB");qpb=(qpb_fn)wglGetProcAddress("wglQueryPbufferARB");
 gpi=(gpi_fn)wglGetProcAddress("wglGetPixelFormatAttribivARB");
 if(!cpf||!cpb||!gpd||!rpd||!dpb||!qpb||!gpi){say("the WGL_ARB_pbuffer / WGL_ARB_pixel_format functions are missing (not the driver's ICD?)\nFAILED\n");return 1;}
 /* 1 */
 {static const int ind[10]={0x2000,0x2001,0x2002,0x2003,0x2004,0x2005,0x2006,0x2007,0x2008,0x2009};int v0[10],v1[10],k,same=1,a=0x2014,cv=0;BOOL r0,r1,r2;
  r0=gpi(dc,pf,0,10,ind,v0);r1=gpi(dc,pf,1,10,ind,v1);SetLastError(0);r2=gpi(dc,pf,1,1,&a,&cv);
  for(k=0;k<10;k++)if(r0&&r1&&v0[k]!=v1[k])same=0;
  say("1. attributes 2000-2009 with layer 0: %s; with layer 1: %s, %s; colour bits (2014) with layer 1: %s (want refused) %s\n",r0?"answered":"refused",r1?"answered":"refused",
      same?"the same values":"other values",r2?"answered":"refused",r0&&r1&&same&&!r2?"ok":"WRONG");
  if(!(r0&&r1&&same&&!r2))fails++;}
 {static const int ia[]={0x202D,1,0x2010,1,0x2014,15,0},ib[]={0x202D,1,0x2010,1,0x2014,15,0x2011,1,0},la[]={0x2033,1,0};int fa=0,fd=0,pw,ph,lost;UINT n=0;GLubyte px[4];
  if(!cpf(dc,ia,0,1,&fa,&n)||!n){say("2. no pixel format for a pbuffer WRONG\n");fails++;}
  else if(!dd_open())say("2. no DirectDraw 7 to fill video memory: skipped\n");
  else {/* 2 (v1.1): double-buffered, 8192 x 8192 with LARGEST; after create, video memory filled to 3 MB free; make-current must fit the
   * surfaces again (R10-34) and the swap has no room for a video front (R10-32: the back copied by the CPU) */
   int ok;n=0;if(!cpf(dc,ib,0,1,&fd,&n)||!n){fd=0;}
   fill_before=3UL<<20;ok=fd?pb_run(dc,fd,8192,8192,la,0,0,1,1,&pw,&ph,px,&lost):0;fill_before=0;hog_free();
   {const int fitted=pw>0&&ph>0&&(pw<cw0||ph<ch0),good=ok&&pw>0&&ph>0&&px[2]>=240&&px[0]<=16&&px[1]<=16&&lost==0;
    say("2. double-buffered pbuffer 8192 x 8192 with WGL_PBUFFER_LARGEST_ARB: created %d x %d, made %d x %d after video memory was filled%s; swapped, the front's last pixel %02X%02X%02X (want 0000FF); lost %d (want 0) %s\n",
        cw0,ch0,pw,ph,fitted?" (fitted again: R10-34)":" (not smaller: the fill left room, inconclusive for R10-34)",px[0],px[1],px[2],lost,!fd?"(no double-buffered format) WRONG":good?"ok":"WRONG");
    if(!fd||!good)fails++;}}
  n=0;
  if(!cpf(dc,ib,0,1,&fd,&n)||!n)say("3. no double-buffered pixel format for a pbuffer: skipped\n");
  else {/* 3 */
   const int ok=pb_run(dc,fd,64,48,0,0,1,0,1,&pw,&ph,px,&lost);
   const int good=ok&&pw==64&&ph==48&&px[1]>=240&&px[0]<=16&&px[2]<=16&&lost==0;
   say("3. double-buffered pbuffer 64 x 48: the back cleared green, swapped, the front reads %02X%02X%02X (want 00FF00); lost %d (want 0) %s\n",px[0],px[1],px[2],lost,good?"ok":"WRONG");
   if(!good)fails++;}
  /* 4 (v1.1): R10-33: a pbuffer whose surfaces were made, then the primary lost by an exclusive same-mode set (Restore works afterwards:
   * .872 counted only a primary it had to make again): WGL_PBUFFER_LOST_ARB must say 1 */
  if(dd7||dd_open()){HANDLE pb=fa?cpb(dc,fa,64,48,0):0;HDC pdc=pb?gpd(pb):0;HGLRC prc=0;int l0=-1,l1=-1;DDSURFACEDESC2 m;HRESULT hr=0;
   if(pdc&&(prc=wglCreateContext(pdc))!=0&&wglMakeCurrent(pdc,prc)){glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);glFinish();wglMakeCurrent(dc,rc);qpb(pb,0x2036,&l0);
    memset(&m,0,sizeof(m));m.dwSize=sizeof(m);IDirectDraw7_GetDisplayMode(dd7,&m);
    if((hr=IDirectDraw7_SetCooperativeLevel(dd7,w,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN))==DD_OK){hr=IDirectDraw7_SetDisplayMode(dd7,m.dwWidth,m.dwHeight,m.ddpfPixelFormat.dwRGBBitCount,0,0);IDirectDraw7_RestoreDisplayMode(dd7);IDirectDraw7_SetCooperativeLevel(dd7,w,DDSCL_NORMAL);}
    Sleep(500);qpb(pb,0x2036,&l1);
    say("4. a pbuffer's LOST before %d (want 0), after an exclusive set of the same mode (%lux%lu, %08lX) %d (want 1) %s\n",l0,(unsigned long)m.dwWidth,(unsigned long)m.dwHeight,(unsigned long)hr,l1,hr==DD_OK&&l0==0&&l1==1?"ok":hr!=DD_OK?"(the mode set failed: inconclusive)":"WRONG");
    if(hr==DD_OK&&!(l0==0&&l1==1))fails++;}
   else say("4. no pbuffer context: skipped\n");
   if(prc)wglDeleteContext(prc);if(pdc)rpd(pb,pdc);if(pb)dpb(pb);wglMakeCurrent(dc,rc);}}
 if(dd7)IDirectDraw7_Release(dd7);
 wglMakeCurrent(0,0);wglDeleteContext(rc);ReleaseDC(w,dc);DestroyWindow(w);
 say("%s\n",fails?"FAILED":"PASSED");if(lf)fclose(lf);return fails?1:0;
}
