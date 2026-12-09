/* VXVSYNC v1.0 (driver .883): the OpenGL ICD's swap interval, adaptive vsync (CRITIQUE_882_RESULTS A1-A5).
 * A 640x480 OpenGL window. First the API: WGL_EXT_swap_control_tear in the WGL extension string, a new window's interval (-1, adaptive,
 * the default), wglSwapIntervalEXT(-1), (-4), (-5) refused with ERROR_INVALID_DATA (13) and the interval kept, (7) kept as 4, (0).
 * Then 3 frame rates of work (40, 55, 75 frames a second: the CPU kept busy for 1/fps less the drawing) x intervals 0, 1, -1, 300 frames
 * each after 20 of warm-up: frames a second, a histogram of frame times (2 ms steps), SwapBuffers' time, the scan line when SwapBuffers
 * returned (DirectDraw GetScanLine; in the blank counted apart), the ICD's counts (VXGL_VsyncStats: swaps that waited, shown at once,
 * sleeps, the worst wake-up lateness, the refresh period it measured) and the thread's CPU time in SwapBuffers where Windows gives it.
 * Judged (P the refresh period the ICD measured; a rate within 15% of the refresh is information only):
 *  - interval 1 and -1 never more frames a second than the refresh (+5%);
 *  - work slower than the refresh: -1 at least 15% more frames a second than 1 (the late frame shown at once, not held to the next blank);
 *  - work faster than the refresh: -1 within 10% of the refresh (it waits).
 * Keep the window uncovered. Writes VXVSYNC.TXT next to the program; exit code 0 = PASS. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <GL/gl.h>
#include <ddraw.h>

#define W 640
#define H 480
#define FRAMES 300
#define WARM 20
static FILE *lf;static HWND win;static HDC wdc;static HGLRC rc;static LARGE_INTEGER qf;static int fails;
static BOOL (WINAPI *si)(int);static int (WINAPI *gi)(void);static const char *(WINAPI *xs)(void);
static unsigned long (WINAPI *vst)(unsigned long *,unsigned long);static LPDIRECTDRAW7 dd;static const GUID iid_dd7={0x15e65ec0,0x3b9c,0x11d2,{0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b}};static int sh=H;
static void out(const char *f,...) {char t[700];va_list a;va_start(a,f);_vsnprintf(t,sizeof(t)-1,f,a);va_end(a);t[sizeof(t)-1]=0;if(lf){fputs(t,lf);fflush(lf);}}
static double now_ms(void) {LARGE_INTEGER c;QueryPerformanceCounter(&c);return (double)c.QuadPart*1000.0/(double)qf.QuadPart;}
static void pump(void) {MSG m;while(PeekMessageA(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageA(&m);}}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {if(m==WM_ERASEBKGND)return 1;return DefWindowProcA(h,m,w,l);}
static void draw(int k) {
 glViewport(0,0,W,H);glClearColor((k&1)?0.2f:0.1f,0.3f,0.5f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glColor3f(1,1,1);glBegin(GL_TRIANGLES);{float x=-0.9f+(float)(k%90)*0.02f;glVertex2f(x,-0.2f);glVertex2f(x+0.1f,-0.2f);glVertex2f(x+0.05f,0.2f);}glEnd();
}
static int thread_cpu(double *ms) { /* the thread's kernel+user time; 0 where Windows does not keep it (Windows 98) */
 FILETIME a,b,k,u;if(!GetThreadTimes(GetCurrentThread(),&a,&b,&k,&u))return 0;
 *ms=((double)k.dwLowDateTime+(double)k.dwHighDateTime*4294967296.0+(double)u.dwLowDateTime+(double)u.dwHighDateTime*4294967296.0)/10000.0;return 1;}
static void check(int ok,const char *what) {out("  %s: %s\r\n",what,ok?"ok":"WRONG");if(!ok)fails++;}
static void api(void) {
 int v;BOOL r;DWORD e;const char *x=xs?xs():0;
 out("\r\n== API ==\r\n");
 check(x&&strstr(x,"WGL_EXT_swap_control_tear")!=0,"WGL_EXT_swap_control_tear in the WGL extension string");
 v=gi();out("  a new window's interval: %d\r\n",v);check(v==-1,"a new window's interval is -1 (adaptive)");
 r=si(-1);v=gi();check(r&&v==-1,"wglSwapIntervalEXT(-1) accepted, read back -1");
 r=si(-4);v=gi();check(r&&v==-4,"wglSwapIntervalEXT(-4) accepted, read back -4");
 SetLastError(0);r=si(-5);e=GetLastError();v=gi();out("  (-5): returned %d, error %lu, read back %d\r\n",(int)r,e,v);
 check(!r&&e==ERROR_INVALID_DATA&&v==-4,"wglSwapIntervalEXT(-5) refused with ERROR_INVALID_DATA, interval kept");
 r=si(7);v=gi();check(r&&v==4,"wglSwapIntervalEXT(7) accepted, read back 4");
 r=si(0);v=gi();check(r&&v==0,"wglSwapIntervalEXT(0) accepted, read back 0");
}
/* one run: returns frames a second */
static double run(int fps,int iv,double per) {
 unsigned long s0[6],s1[6];int hist[26],k,inv=0,bands[8],cpu_ok;double work=1000.0/fps,t0,t1,prev,swt=0,swmax=0,c0=0,c1=0,csw=0,rate;
 memset(hist,0,sizeof(hist));memset(bands,0,sizeof(bands));
 si(iv);
 for(k=0;k<WARM;k++){draw(k);SwapBuffers(wdc);}
 memset(s0,0,sizeof(s0));memset(s1,0,sizeof(s1));if(vst)vst(s0,0);
 cpu_ok=thread_cpu(&c0);
 prev=t0=now_ms();
 for(k=0;k<FRAMES;k++){double s,e,ca=0,cb=0;DWORD sl=0;HRESULT hr;
  draw(k);glFlush();
  while(now_ms()-prev<work){} /* the CPU kept busy: the frame's work */
  if(cpu_ok)thread_cpu(&ca);
  s=now_ms();SwapBuffers(wdc);e=now_ms();
  if(cpu_ok){thread_cpu(&cb);csw+=cb-ca;}
  if(dd){hr=IDirectDraw7_GetScanLine(dd,&sl);if(hr==DDERR_VERTICALBLANKINPROGRESS)inv++;else if(hr==DD_OK&&sh>0)bands[sl*8/sh>7?7:sl*8/sh]++;}
  swt+=e-s;if(e-s>swmax)swmax=e-s;
  {int b=(int)((e-prev)/2.0);if(b>25)b=25;if(b<0)b=0;hist[b]++;}
  prev=e;if(!(k&31))pump();}
 t1=now_ms();if(cpu_ok)thread_cpu(&c1);if(vst)vst(s1,0);
 rate=FRAMES*1000.0/(t1-t0);
 out("\r\n-- work %d a second, interval %d: %.1f frames a second; SwapBuffers %.2f ms on average (most %.2f)\r\n",fps,iv,rate,swt/FRAMES,swmax);
 out("   frame times (ms):");for(k=0;k<26;k++)if(hist[k])out(" %s%d-%d:%d",k==25?">=":"",k*2,k*2+2,hist[k]);out("\r\n");
 if(dd){out("   scan line when SwapBuffers returned (eighths of the screen, top first):");for(k=0;k<8;k++)out(" %d",bands[k]);out("; in the blank %d\r\n",inv);}
 if(vst)out("   ICD: waited %lu, shown at once (late) %lu, sleeps %lu, worst wake-up lateness %lu us\r\n",s1[0]-s0[0],s1[1]-s0[1],s1[2]-s0[2],s1[3]);
 if(cpu_ok)out("   CPU in SwapBuffers %.2f ms a frame (thread time %.0f ms over the run)\r\n",csw/FRAMES,c1-c0);
 else out("   CPU in SwapBuffers: not kept by this Windows\r\n");
 (void)per;return rate;
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cl,int cs) {
 static const int fr[3]={40,55,75},ivs[3]={0,1,-1};
 WNDCLASSA wc;PIXELFORMATDESCRIPTOR pfd;RECT r={0,0,W,H};int pf,i,j;char path[MAX_PATH],*s;double rate[3][3],per=0,hz=0;unsigned long st[6];HMODULE g;
 (void)hp;(void)cl;(void)cs;
 GetModuleFileNameA(0,path,sizeof(path));s=strrchr(path,'\\');strcpy(s?s+1:path,"VXVSYNC.TXT");lf=fopen(path,"a");
 QueryPerformanceFrequency(&qf);
 out("\r\nVXVSYNC 1.0: OpenGL swap interval, adaptive vsync\r\n");
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=hi;wc.hCursor=LoadCursor(0,IDC_ARROW);wc.lpszClassName="VXVSYNC";RegisterClassA(&wc);
 AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
 win=CreateWindowA("VXVSYNC","VXVSYNC: keep this window uncovered",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|WS_CLIPSIBLINGS|WS_VISIBLE,40,40,r.right-r.left,r.bottom-r.top,0,0,hi,0);
 if(!win){out("no window\r\n");return 2;}
 SetForegroundWindow(win);pump();Sleep(200);pump();wdc=GetDC(win);
 memset(&pfd,0,sizeof(pfd));pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=24;pfd.cDepthBits=16;
 pf=ChoosePixelFormat(wdc,&pfd);if(!pf||!SetPixelFormat(wdc,pf,&pfd)){out("no pixel format\r\n");return 2;}
 DescribePixelFormat(wdc,pf,sizeof(pfd),&pfd);
 rc=wglCreateContext(wdc);if(!rc||!wglMakeCurrent(wdc,rc)){out("no OpenGL context\r\n");return 2;}
 out("pixel format %d, renderer \"%s\"\r\n",pf,(const char*)glGetString(GL_RENDERER));
 if(pfd.dwFlags&PFD_GENERIC_FORMAT){out("FAIL: the ICD is not drawing this window (Microsoft's generic format)\r\n");return 1;}
 si=(BOOL (WINAPI*)(int))wglGetProcAddress("wglSwapIntervalEXT");gi=(int (WINAPI*)(void))wglGetProcAddress("wglGetSwapIntervalEXT");
 xs=(const char *(WINAPI*)(void))wglGetProcAddress("wglGetExtensionsStringEXT");
 if(!si||!gi){out("FAIL: no wglSwapIntervalEXT / wglGetSwapIntervalEXT\r\n");return 1;}
 g=GetModuleHandleA("VXGL.DLL");vst=g?(unsigned long (WINAPI*)(unsigned long*,unsigned long))GetProcAddress(g,"VXGL_VsyncStats"):0;
 if(!vst)out("note: VXGL_VsyncStats not found (an ICD older than .883): the ICD's counts are not shown\r\n");
 {HMODULE d=LoadLibraryA("DDRAW.DLL");HRESULT (WINAPI *ce)(GUID*,void**,REFIID,IUnknown*)=d?(HRESULT (WINAPI*)(GUID*,void**,REFIID,IUnknown*))GetProcAddress(d,"DirectDrawCreateEx"):0;
  if(!ce||ce(NULL,(void**)&dd,&iid_dd7,NULL)!=DD_OK)dd=0;sh=GetSystemMetrics(SM_CYSCREEN);
  if(!dd)out("note: no DirectDraw 7: the scan line is not shown\r\n");}
 api();
 si(1);for(i=0;i<30;i++){draw(i);SwapBuffers(wdc);} /* the ICD measures the refresh at its first wait */
 if(vst){memset(st,0,sizeof(st));vst(st,0);per=st[4]/1000.0;}
 if(per<=0){double a,b;si(1);draw(0);SwapBuffers(wdc);a=now_ms();for(i=0;i<60;i++){draw(i);SwapBuffers(wdc);}b=now_ms();per=(b-a)/60.0;out("refresh measured here (60 swaps at interval 1)\r\n");}
 hz=per>0?1000.0/per:0;out("refresh period %.3f ms (%.1f Hz)\r\n",per,hz);
 for(i=0;i<3;i++)for(j=0;j<3;j++)rate[i][j]=run(fr[i],ivs[j],per);
 out("\r\n== verdicts ==\r\n");
 for(i=0;i<3;i++){double work=1000.0/fr[i];char t[200];
  for(j=1;j<3;j++){sprintf(t,"work %d, interval %d: %.1f a second, not above the refresh %.1f (+5%%)",fr[i],ivs[j],rate[i][j],hz);check(hz<=0||rate[i][j]<=hz*1.05,t);}
  if(per<=0||(work>per*0.85&&work<per*1.15)){out("  work %d: within 15%% of the refresh: interval -1 %.1f, 1 %.1f, 0 %.1f a second (information)\r\n",fr[i],rate[i][2],rate[i][1],rate[i][0]);continue;}
  if(work>per){sprintf(t,"work %d (slower than the refresh): interval -1 %.1f a second at least 15%% above interval 1 %.1f",fr[i],rate[i][2],rate[i][1]);check(rate[i][2]>=rate[i][1]*1.15,t);}
  else {sprintf(t,"work %d (faster than the refresh): interval -1 %.1f a second within 10%% of the refresh %.1f",fr[i],rate[i][2],hz);check(rate[i][2]>=hz*0.9,t);}}
 si(0);
 out("%s: %d failure(s)\r\n",fails?"FAIL":"PASS",fails);
 if(dd)IDirectDraw7_Release(dd);
 wglMakeCurrent(0,0);wglDeleteContext(rc);ReleaseDC(win,wdc);DestroyWindow(win);if(lf)fclose(lf);
 return fails?1:0;
}
