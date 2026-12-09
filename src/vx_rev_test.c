/* VXREV v1.4 (driver .899, T897): 5b counts a refused wglCopyContext into the current context as right (WGL forbids that copy;
 * Microsoft's opengl32 refused it on every board); 5c copies into a context current nowhere (the allowed form) and draws with the copied
 * colour. VXREV v1.3 (driver .894): 5 (before 3) wglShareLists with the source current in another thread refused (CRITIQUE_R16C_890 R10-355), and
 * wglCopyContext into the context current here: a triangle drawn red before the copy (its vertices still in Mesa's buffer) stays red after
 * a copy of another context's green current colour (R10-358: the destination's pending vertices flushed first).
 * VXREV v1.2 (driver .822): 4 (run before 3, which may end the program) the Mesa fixes a program can read back: the spot direction
 * under a scaled modelview (Mesa 7.3: by the modelview, normalised; it was by the inverse transpose), glPopAttrib's clip-plane enables
 * (7.4.1: each plane its own bit), a viewport of width 0 (7.4.3: legal), glIsTexture on a deleted name, a name bound by glBindTexture
 * deleted and bound again (the shared-lock paths of .822).
 * VXREV v1.1 (driver .821; v1.0 on .820: test 3 hung on the VX900 and faulted on the VX855, its log saying neither which thread nor
 * where): 2 counts the Presents the 3D engine stretched (QueryPhases 721) with the 2D engine's copies; 3 runs twice, first with the
 * drawing thread binding only textures that exist (3a), then as v1.0 (3b: names already deleted bound too, each such bind a new texture
 * made by the drawing thread). Each thread keeps the GL call it is in and its loop count; a thread that does not finish, or a fault in
 * any thread, prints them with the OpenGL driver's lock state (VXGL_LockState: who holds the engine, list and Mesa locks, who waits for
 * which) and ends the program there, the contexts left alone (v1.0 deleted them under the stuck thread: the VX855's second fault).
 * VXREV v1.0 (driver .820): the outside review of 818B, the parts a program can show. Three tests, a window each; about a minute.
 *  1 B1/B2: the VxD's replies into memory not yet touched. One thread fills a window with GDI (PatBlt) over and over; another asks the VxD
 *    for its 2D statistics, a 2D control answer, the 3D readiness record (whose query may now lift a give-up, under the 3D lock) and a
 *    probe, each into a buffer just reserved and committed but never touched (the first write to it is a page-in). Before .820 the VxD
 *    wrote those replies under its engine lock; a page-in there waits for the system critical section GDI holds first: a deadlock. Both
 *    threads must finish (a watchdog reports HANG after 40 s).
 *  2 B5: a windowed Direct3D 8 program's Present, stretched (a 256x256 back buffer into a 320x240 window) and clipped (a small window over
 *    its corner). Before .820 every such Blt (DDBLT_PRESENTATION) was refused by the driver and copied by DirectDraw on the processor.
 *    Shown: the time a Present takes, the 2D engine's DirectDraw copies during the run, the HAL's presentation counts (QueryPhases 497-498),
 *    and the picture: the window's middle the cleared colour, the corner under the small window that window's colour.
 *  3 B4: OpenGL from two threads with shared lists: one makes, binds, loads and deletes textures (2,000 of them); the other draws with the
 *    names the first just made. Before .820 a texture's teardown changed the shared tables outside the engine lock. Both threads must
 *    finish without a fault (a watchdog reports HANG after 60 s).
 * Log: VXREV.LOG beside the program. Exit code: 0 all right, 1 anything wrong. Copyright (c) 2026 360ALASKA. MIT; see LICENSE. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <GL/gl.h>

typedef unsigned long U32;
static FILE *logf;static int fails;
static void say(const char *f,...) {char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);fputs(b,stdout);if(logf){fputs(b,logf);fflush(logf);}}
static void pump(void) {MSG m;while(PeekMessage(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {return DefWindowProc(h,m,w,l);}
static HWND mkwin(const char *t,int x,int y,int w,int h,DWORD ex) {
 RECT r;r.left=0;r.top=0;r.right=w;r.bottom=h;AdjustWindowRect(&r,WS_OVERLAPPED|WS_CAPTION,FALSE);
 return CreateWindowEx(ex,"VXREV",t,WS_OVERLAPPED|WS_CAPTION|WS_VISIBLE,x,y,r.right-r.left,r.bottom-r.top,0,0,GetModuleHandle(0),0);}

/* ---- 1 ---- */
static volatile LONG stop1,gdi_n,ask_n,ask_bad;static HWND w1;
static DWORD WINAPI gdi_thread(LPVOID u) {
 HDC dc=GetDC(w1);int k=0;(void)u;
 while(!stop1){HBRUSH b=CreateSolidBrush(RGB((k*37)&255,(k*91)&255,(k*13)&255));HGDIOBJ o=SelectObject(dc,b);PatBlt(dc,0,0,320,240,PATCOPY);SelectObject(dc,o);DeleteObject(b);k++;InterlockedIncrement((LPLONG)&gdi_n);}
 ReleaseDC(w1,dc);return 0;}
static DWORD WINAPI ask_thread(LPVOID u) {
 HANDLE v=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD t0=GetTickCount(),got;(void)u;
 if(v==INVALID_HANDLE_VALUE){InterlockedIncrement((LPLONG)&ask_bad);return 0;}
 while(GetTickCount()-t0<15000){
  static const DWORD codes[4]={0x85500016UL,0x85500012UL,0x85500020UL,0x85500026UL};int k;
  for(k=0;k<4;k++){unsigned char *p=(unsigned char*)VirtualAlloc(0,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);DWORD in[2];
   if(!p)continue;in[0]=k==1?0xFFFFFE50UL:6;in[1]=0; /* 2D control: the identity query (answers 'VXD3', changes nothing); probe sub 6 (the cursor's state, read under FBHDA_lock: B1) */
   got=0;if(!DeviceIoControl(v,codes[k],k==0||k==2?0:in,k==0||k==2?0:(k==3?8:4),p+4096*(1+k),k==1?16:k==3?256:4096-64,&got,0))InterlockedIncrement((LPLONG)&ask_bad);
   VirtualFree(p,0,MEM_RELEASE);InterlockedIncrement((LPLONG)&ask_n);}}
 CloseHandle(v);return 0;}
static void test1(void) {
 HANDLE a,b;DWORD id,ra,rb;
 say("1. the VxD's replies into memory never touched, with GDI filling a window meanwhile (15 s)\n");
 w1=mkwin("VXREV 1: GDI and the VxD",20,20,320,240,0);pump();
 a=CreateThread(0,0,gdi_thread,0,0,&id);b=CreateThread(0,0,ask_thread,0,0,&id);
 rb=WaitForSingleObject(b,40000);stop1=1;ra=WaitForSingleObject(a,10000);
 say("   GDI fills %ld, VxD requests %ld (%ld refused)\n",gdi_n,ask_n,ask_bad);
 if(rb!=WAIT_OBJECT_0||ra!=WAIT_OBJECT_0){say("   HANG: a thread did not finish (requests %s, GDI %s)\n",rb==WAIT_OBJECT_0?"done":"stuck",ra==WAIT_OBJECT_0?"done":"stuck");fails++;}
 else if(!ask_n||ask_bad){say("   WRONG: the VxD did not answer every request\n");fails++;}
 else say("   right: both finished\n");
 DestroyWindow(w1);pump();
}

/* ---- 2 ---- */
#define VT(o,i) (((void**)(*(void***)(o)))[i])
typedef HRESULT (__stdcall *F0)(void*);
typedef struct {U32 bw,bh,bfmt,bcount,ms,swap;HWND wnd;U32 windowed,autoz,zfmt,flags,rate,interval;} PP;
typedef struct {U32 w,h,refresh,format;} MODE;
static U32 stats_ddraw(void) {HANDLE v=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);U32 s[32],r=0;DWORD got=0;
 if(v==INVALID_HANDLE_VALUE)return 0;memset(s,0,sizeof(s));if(DeviceIoControl(v,0x85500016UL,0,0,s,sizeof(s),&got,0))r=s[13];CloseHandle(v);return r;} /* vx2d_stats.ddraw */
static void test2(void) {
 HMODULE d8=LoadLibrary("d3d8.dll"),h;void *(__stdcall *create)(U32);void *d3d,*dev=0;PP pp;MODE mode;HRESULT hr;HWND top;int k;
 DWORD (WINAPI *qp)(DWORD*,DWORD)=0;static DWORD q0[723],q1[723];U32 e0,e1,t0,t1,mid,corner;HDC sdc;POINT pt;
 say("2. a windowed Direct3D 8 Present, stretched (256x256 into 320x240) and clipped (a window over its corner)\n");
 create=d8?(void*(__stdcall*)(U32))GetProcAddress(d8,"Direct3DCreate8"):0;
 if(!create||!(d3d=create(220))){say("   not run: Direct3D 8 is not installed\n");return;}
 h=GetModuleHandleA("VXDDRAW.DLL");if(!h){char dll[MAX_PATH];UINT n=GetSystemDirectoryA(dll,MAX_PATH-16);if(n&&n<MAX_PATH-16){strcpy(dll+n,dll[n-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");h=LoadLibraryA(dll);}}
 qp=h?(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryPhases"):0;
 memset(&mode,0,sizeof(mode));((HRESULT(__stdcall*)(void*,U32,MODE*))VT(d3d,8))(d3d,0,&mode);
 w1=mkwin("VXREV 2: Direct3D 8 Present",40,40,320,240,0);
 top=mkwin("over",40+GetSystemMetrics(SM_CXFIXEDFRAME),40+GetSystemMetrics(SM_CYCAPTION)+GetSystemMetrics(SM_CYFIXEDFRAME),64,48,WS_EX_TOPMOST|WS_EX_TOOLWINDOW);
 {HDC d=GetDC(top);RECT r;HBRUSH b=CreateSolidBrush(RGB(255,255,0));GetClientRect(top,&r);FillRect(d,&r,b);DeleteObject(b);ReleaseDC(top,d);}
 pump();
 memset(&pp,0,sizeof(pp));pp.bw=256;pp.bh=256;pp.bfmt=mode.format;pp.bcount=1;pp.swap=1 /* DISCARD */;pp.wnd=w1;pp.windowed=1;
 hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,15))(d3d,0,1,w1,0x20,&pp,&dev);
 if(hr||!dev){say("   CreateDevice: %08lX: not run\n",(U32)hr);fails++;((F0)VT(d3d,2))(d3d);DestroyWindow(top);DestroyWindow(w1);return;}
 if(qp&&qp(q0,723)!=723)qp=0;e0=stats_ddraw();t0=GetTickCount();
 for(k=0;k<200;k++){((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,36))(dev,0,0,1,0xFF2060C0UL,1.0f,0);
  ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,15))(dev,0,0,0,0);if(!(k&15))pump();}
 t1=GetTickCount();e1=stats_ddraw();if(qp&&qp(q1,723)!=723)qp=0;
 Sleep(100);pump();
 sdc=GetDC(0);pt.x=160;pt.y=120;ClientToScreen(w1,&pt);mid=GetPixel(sdc,pt.x,pt.y);pt.x=20;pt.y=20;ClientToScreen(w1,&pt);corner=GetPixel(sdc,pt.x,pt.y);ReleaseDC(0,sdc);
 say("   200 Presents in %lu ms (%lu.%lu ms each); 2D engine DirectDraw copies during them: %lu",t1-t0,(t1-t0)/200,((t1-t0)%200)/20,e1-e0);
 if(qp)say("; presentation Blts seen by the driver %lu (last ones %lu)",(U32)(q1[497]-q0[497]),(U32)(q1[498]-q0[498]));
 say("\n   the window's middle %06lX (want 2060C0 as BGR C06020), the corner under the small window %06lX (want yellow 00FFFF)\n",mid,corner);
 if((mid&0xF0F0F0UL)!=(0xC06020UL&0xF0F0F0UL)){say("   WRONG: the Present's picture\n");fails++;}
 if((corner&0xF0F0F0UL)!=0x00F0F0UL){say("   WRONG: the Present drew over the window on top (the clip list)\n");fails++;}
 if(qp)say("   stretched by the 3D engine %lu (with a clip list %lu), not taken by it %lu\n",(U32)(q1[721]-q0[721]),(U32)(q1[428]-q0[428]),(U32)(q1[722]-q0[722]));
 /* v1.1: a stretched Present is the 3D engine's (VX_D3D_stretch_n), a same-size one the 2D engine's: either is the driver's own copy */
 {U32 eng=e1-e0+(qp?(U32)(q1[721]-q0[721]):0);if(eng<150){say("   WRONG: the Presents were not copied by the engines (%lu of 200)\n",eng);fails++;}
  else say("   right: the engines copied %lu of 200\n",eng);}
 ((F0)VT(dev,2))(dev);((F0)VT(d3d,2))(d3d);DestroyWindow(top);DestroyWindow(w1);pump();
}

/* ---- 4 ---- */
static void test4(void) {
 HWND w;HDC dc;HGLRC g;PIXELFORMATDESCRIPTOR pfd;int pf,bad=0;GLfloat d[4],want[3]={0.0f,0.24253563f,0.97014250f};GLint vp[4];GLuint t;
 say("4. Mesa fixes read back: the spot direction under glScale, glPopAttrib's clip planes, a viewport of width 0, glIsTexture, a rebind\n");
 w=mkwin("VXREV 4: Mesa",40,40,128,128,0);dc=GetDC(w);
 memset(&pfd,0,sizeof(pfd));pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=16;
 pf=ChoosePixelFormat(dc,&pfd);SetPixelFormat(dc,pf,&pfd);g=wglCreateContext(dc);
 if(!g||!wglMakeCurrent(dc,g)){say("   not run: no OpenGL context\n");fails++;if(g)wglDeleteContext(g);ReleaseDC(w,dc);DestroyWindow(w);return;}
 {PROC si_=wglGetProcAddress("wglSwapIntervalEXT");if(si_)((BOOL (WINAPI*)(int))si_)(0);} /* .883: interval 0 for our own timings (the ICD's default is adaptive now: CRITIQUE_882_RESULTS A5) */
 say("   %s %s\n",(const char*)glGetString(GL_RENDERER),(const char*)glGetString(GL_VERSION));
 {static const GLfloat dir[3]={0.0f,1.0f,1.0f};int k;
  glMatrixMode(GL_MODELVIEW);glLoadIdentity();glScalef(1.0f,1.0f,4.0f);glLightfv(GL_LIGHT0,GL_SPOT_DIRECTION,dir);glLoadIdentity();
  glGetLightfv(GL_LIGHT0,GL_SPOT_DIRECTION,d);
  for(k=0;k<3;k++)if(d[k]-want[k]>0.001f||want[k]-d[k]>0.001f)bad|=1;
  say("   spot direction (0,1,1) under glScalef(1,1,4): %.4f %.4f %.4f (want 0 0.2425 0.9701)%s\n",d[0],d[1],d[2],bad&1?" WRONG":"");}
 {GLboolean e0,e1,e2;
  glDisable(GL_CLIP_PLANE1);glDisable(GL_CLIP_PLANE2);glEnable(GL_CLIP_PLANE0);glPushAttrib(GL_TRANSFORM_BIT);glDisable(GL_CLIP_PLANE0);glEnable(GL_CLIP_PLANE2);glPopAttrib();
  e0=glIsEnabled(GL_CLIP_PLANE0);e1=glIsEnabled(GL_CLIP_PLANE1);e2=glIsEnabled(GL_CLIP_PLANE2);glDisable(GL_CLIP_PLANE0);
  if(!e0||e1||e2)bad|=2;
  say("   clip planes 0 1 2 after glPopAttrib: %d %d %d (want 1 0 0)%s\n",e0,e1,e2,bad&2?" WRONG":"");}
 {glViewport(0,0,0,0);glGetIntegerv(GL_VIEWPORT,vp);if(vp[2]||vp[3])bad|=4;
  say("   glViewport(0,0,0,0): %ld x %ld (want 0 x 0)%s\n",(long)vp[2],(long)vp[3],bad&4?" WRONG":"");glViewport(0,0,128,128);}
 {GLboolean a,b,c2;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);a=glIsTexture(t);glDeleteTextures(1,&t);b=glIsTexture(t);
  glBindTexture(GL_TEXTURE_2D,t);c2=glIsTexture(t);glBindTexture(GL_TEXTURE_2D,0);glDeleteTextures(1,&t);
  if(!a||b||!c2||glGetError()!=GL_NO_ERROR)bad|=8;
  say("   glIsTexture: bound %d, deleted %d, bound again %d (want 1 0 1), no GL error%s\n",a,b,c2,bad&8?": WRONG":"");}
 if(bad)fails++;else say("   right\n");
 wglMakeCurrent(0,0);wglDeleteContext(g);ReleaseDC(w,dc);DestroyWindow(w);pump();
}

/* ---- 3 ---- */
static HWND gw[2];static HGLRC gc[2];static volatile LONG stop3,made,drawn,live_only;static volatile GLuint names[8];
static volatile LONG step[2],iter[2];static volatile DWORD tid[2];static CRITICAL_SECTION slots;
static const char *const stepn[]={"-","wglMakeCurrent","glGenTextures","glBindTexture","glTexParameteri","glTexImage2D","glBegin..glEnd","glDeleteTextures","SwapBuffers","glFinish","wglMakeCurrent(0)","finished"};
#define ST(w,n) (step[w]=(n))
static DWORD WINAPI gl_maker(LPVOID u) {
 HDC dc=GetDC(gw[0]);int k;static unsigned char img[64*64*4];(void)u;tid[0]=GetCurrentThreadId();
 ST(0,1);if(!wglMakeCurrent(dc,gc[0])){ReleaseDC(gw[0],dc);return 1;}
 for(k=0;k<2000&&!stop3;k++){GLuint t;int i;iter[0]=k;
  for(i=0;i<64*64*4;i++)img[i]=(unsigned char)(k*7+i);
  ST(0,2);glGenTextures(1,&t);ST(0,3);glBindTexture(GL_TEXTURE_2D,t);ST(0,4);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  ST(0,5);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,img);
  ST(0,6);glEnable(GL_TEXTURE_2D);glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2f(-1,-1);glTexCoord2f(1,0);glVertex2f(1,-1);glTexCoord2f(1,1);glVertex2f(1,1);glTexCoord2f(0,1);glVertex2f(-1,1);glEnd();
  if(live_only){GLuint old=0;EnterCriticalSection(&slots);if(k>=4){old=names[(k-4)&7];names[(k-4)&7]=0;}names[k&7]=t;LeaveCriticalSection(&slots);
   if(old){ST(0,7);glDeleteTextures(1,&old);}} /* 3a: the slot emptied before the name goes: the drawing thread binds it only while it exists */
  else {names[k&7]=t;if(k>=4){GLuint old=names[(k-4)&7];ST(0,7);glDeleteTextures(1,&old);}}
  InterlockedIncrement((LPLONG)&made);
  if(!(k&15)){ST(0,8);SwapBuffers(dc);}}
 ST(0,9);glFinish();ST(0,10);wglMakeCurrent(0,0);ReleaseDC(gw[0],dc);ST(0,11);return 0;}
static DWORD WINAPI gl_drawer(LPVOID u) {
 HDC dc=GetDC(gw[1]);int k=0;(void)u;tid[1]=GetCurrentThreadId();
 ST(1,1);if(!wglMakeCurrent(dc,gc[1])){ReleaseDC(gw[1],dc);return 1;}
 while(!stop3){GLuint t;iter[1]=k;
  if(live_only){EnterCriticalSection(&slots);t=names[k&7];if(t){ST(1,3);glBindTexture(GL_TEXTURE_2D,t);}LeaveCriticalSection(&slots);}
  else {t=names[k&7];ST(1,3);glBindTexture(GL_TEXTURE_2D,t);}
  ST(1,6);glEnable(GL_TEXTURE_2D);glBegin(GL_TRIANGLES);glTexCoord2f(0,0);glVertex2f(-1,-1);glTexCoord2f(1,0);glVertex2f(1,-1);glTexCoord2f(0,1);glVertex2f(-1,1);glEnd();
  k++;InterlockedIncrement((LPLONG)&drawn);if(!(k&31)){ST(1,8);SwapBuffers(dc);}}
 ST(1,9);glFinish();ST(1,10);wglMakeCurrent(0,0);ReleaseDC(gw[1],dc);ST(1,11);return 0;}
/* the OpenGL driver's locks (VXGL.DLL VXGL_LockState, .821): who holds and who waits */
static const char *who(U32 t) {static char b[4][40];static int i;i=(i+1)&3;
 if(!t)return "free";if(t==tid[0])return "the texture thread";if(t==tid[1])return "the drawing thread";if(t==GetCurrentThreadId())return "the main thread";
 sprintf(b[i],"thread %08lX",t);return b[i];}
static void locks(void) {
 HMODULE g=GetModuleHandle("VXGL.DLL");U32 (__stdcall *ls)(U32*,U32)=g?(U32(__stdcall*)(U32*,U32))GetProcAddress(g,"VXGL_LockState"):0;U32 o[34];int k;
 static const char *const wn[7]={"?","the engine lock","the list lock","GenTexturesLock","the shared state's Mutex","its TexMutex","another Mesa lock (a texture's or a table's)"};
 int w;
 for(w=0;w<2;w++)say("   %s (%08lX): in %s, loop %ld\n",w?"the drawing thread":"the texture thread",tid[w],stepn[step[w]<12?step[w]:0],iter[w]);
 if(!ls||ls(o,34)!=34||o[0]!=0x4C4B3031UL){say("   the OpenGL driver's lock state: not available (VXGL.DLL before .821)\n");return;}
 say("   locks: the engine %s (depth %lu), the list %s (depth %lu), GenTexturesLock %s, Mutex %s, TexMutex %s; waits since the load %lu, a lock taken again by its holder %lu\n",
  who(o[1]),o[2],who(o[3]),o[4],who(o[5]),who(o[6]),who(o[7]),o[8],o[9]);
 for(k=0;k<8;k++)if(o[10+k*3])say("   waiting: %s for %s (%08lX)\n",who(o[10+k*3]),wn[o[11+k*3]<7?o[11+k*3]:0],o[12+k*3]);
}
/* a fault in any thread: where, then the threads and the locks, then the program ends (TerminateProcess: no library's detach runs) */
static LONG WINAPI fault(EXCEPTION_POINTERS *x) {
 HMODULE g=GetModuleHandle("VXGL.DLL");U32 a=(U32)x->ExceptionRecord->ExceptionAddress;
 say("   FAULT %08lX at %08lX (VXGL.DLL+%lX) in %s",(U32)x->ExceptionRecord->ExceptionCode,a,g&&a>=(U32)g?a-(U32)g:0,who(GetCurrentThreadId()));
 if(x->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION&&x->ExceptionRecord->NumberParameters>=2)say(", %s %08lX",x->ExceptionRecord->ExceptionInformation[0]?"writing":"reading",(U32)x->ExceptionRecord->ExceptionInformation[1]);
 say("; ESP %08lX, the stack: ",(U32)x->ContextRecord->Esp);
 {const U32 *sp=(const U32*)x->ContextRecord->Esp;int k,n=0;for(k=0;k<256&&n<12;k++){U32 v;if(IsBadReadPtr(sp+k,4))break;v=sp[k];if(g&&v>(U32)g&&v<(U32)g+0x400000UL){say("+%lX ",v-(U32)g);n++;}}}
 say("(VXGL.DLL offsets)\n");
 locks();fails++;say("FAILED: %d wrong (VXREV stopped at the fault)\n",fails);if(logf)fflush(logf);
 TerminateProcess(GetCurrentProcess(),2);return EXCEPTION_EXECUTE_HANDLER;}
static int run3(int live) {
 HANDLE a,b;DWORD id,ra,rb,ea=0,eb=0;int k;
 live_only=live;stop3=0;made=0;drawn=0;for(k=0;k<8;k++)names[k]=0;step[0]=step[1]=0;iter[0]=iter[1]=0;
 say("3%c. %s\n",live?'a':'b',live?"the drawing thread binds only textures that exist (the slot emptied before a name is deleted)":"as v1.0: names already deleted bound too (each a new texture made by the drawing thread)");
 a=CreateThread(0,0,gl_maker,0,0,&id);b=CreateThread(0,0,gl_drawer,0,0,&id);
 ra=WaitForSingleObject(a,60000);stop3=1;rb=WaitForSingleObject(b,10000);
 if(ra==WAIT_OBJECT_0)GetExitCodeThread(a,&ea);if(rb==WAIT_OBJECT_0)GetExitCodeThread(b,&eb);
 say("   textures made %ld, draws %ld\n",made,drawn);
 if(ra!=WAIT_OBJECT_0||rb!=WAIT_OBJECT_0){say("   HANG: %s did not finish\n",ra!=WAIT_OBJECT_0&&rb!=WAIT_OBJECT_0?"neither thread":ra!=WAIT_OBJECT_0?"the texture thread":"the drawing thread");
  locks();fails++;say("FAILED: %d wrong (VXREV stopped at the hang; the contexts are left: deleting them under a stuck thread faults)\n",fails);if(logf)fflush(logf);
  TerminateProcess(GetCurrentProcess(),3);}
 if(ea||eb||made<2000){say("   WRONG: a thread could not make its context current (%lu %lu) or stopped early\n",ea,eb);fails++;return 0;}
 say("   right: both finished\n");return 1;
}
static void test3(void) {
 PIXELFORMATDESCRIPTOR pfd;int k;
 say("3. OpenGL from two threads with shared lists: textures made and deleted on one, drawn on the other (2,000 textures, twice)\n");
 InitializeCriticalSection(&slots);
 for(k=0;k<2;k++){HDC dc;int pf;gw[k]=mkwin(k?"VXREV 3: drawing":"VXREV 3: textures",40+k*280,40,256,256,0);dc=GetDC(gw[k]);
  memset(&pfd,0,sizeof(pfd));pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=16;
  pf=ChoosePixelFormat(dc,&pfd);SetPixelFormat(dc,pf,&pfd);gc[k]=wglCreateContext(dc);ReleaseDC(gw[k],dc);}
 pump();
 if(!gc[0]||!gc[1]){say("   not run: no OpenGL context\n");fails++;return;}
 if(!wglShareLists(gc[0],gc[1])){say("   WRONG: wglShareLists failed\n");fails++;}
 if(run3(1))(void)run3(0);
 for(k=0;k<2;k++){wglDeleteContext(gc[k]);DestroyWindow(gw[k]);}pump();
}

static HGLRC t5_ctx;static HDC t5_dc;static volatile LONG t5_state;
static DWORD WINAPI t5_holder(LPVOID p) {(void)p;if(!wglMakeCurrent(t5_dc,t5_ctx)){t5_state=-1;return 1;}t5_state=1;while(t5_state==1)Sleep(5);wglMakeCurrent(0,0);t5_state=3;return 0;}
static void test5(void) {
 PIXELFORMATDESCRIPTOR pfd;HWND w;HDC dc;int pf,k;HGLRC a,b;HANDLE t;DWORD id;BOOL r;GLubyte px[4]={0,0,0,0};
 say("5. (.894) wglShareLists with the source current in another thread (R10-355); wglCopyContext into the current context (R10-358); v1.4: into one current nowhere\n");
 w=mkwin("VXREV 5",40,40,128,128,0);dc=GetDC(w);
 memset(&pfd,0,sizeof(pfd));pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=16;
 pf=ChoosePixelFormat(dc,&pfd);SetPixelFormat(dc,pf,&pfd);a=wglCreateContext(dc);b=wglCreateContext(dc);pump();
 if(!a||!b){say("   not run: no OpenGL context\n");fails++;if(a)wglDeleteContext(a);if(b)wglDeleteContext(b);ReleaseDC(w,dc);DestroyWindow(w);return;}
 t5_ctx=a;t5_dc=dc;t5_state=0;t=CreateThread(0,0,t5_holder,0,0,&id);
 for(k=0;k<400&&t5_state==0;k++)Sleep(5);
 if(t5_state!=1){say("   5a not run: the other thread could not make its context current\n");fails++;}
 else {r=wglShareLists(a,b);say("   5a. wglShareLists, the source current in another thread: %s (want refused)\n",r?"done":"refused");if(r)fails++;}
 if(t5_state==1)t5_state=2;WaitForSingleObject(t,5000);CloseHandle(t);
 wglMakeCurrent(dc,a);glColor3f(0.0f,1.0f,0.0f);glFinish();
 wglMakeCurrent(dc,b);glViewport(0,0,128,128);glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
 glColor3f(1.0f,0.0f,0.0f);glBegin(GL_TRIANGLES);glVertex2f(-1.0f,-1.0f);glVertex2f(3.0f,-1.0f);glVertex2f(-1.0f,3.0f);glEnd(); /* not flushed: the vertices wait in Mesa's buffer */
 r=wglCopyContext(a,b,GL_CURRENT_BIT);
 glFinish();glReadBuffer(GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(64,64,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
 {const DWORD e=r?0:GetLastError(); /* v1.4 (.899, T897 on all three boards): WGL says the destination must not be current to any thread, and
  * Microsoft's opengl32 refuses it before the driver is asked (the ICD refuses only a context current in another thread, ERROR_BUSY): a
  * refusal is right here; R10-358's point is the triangle drawn before the call (the destination's own pending vertices) */
 say("   5b. wglCopyContext into the current context: %s (error %lu; WGL forbids it: refused or done both right); the triangle drawn before it: %02X %02X %02X (want red: FF 00 00)\n",
  r?"done":"refused",(unsigned long)e,px[0],px[1],px[2]);}
 if(px[0]<0xF0||px[1]>0x0F||px[2]>0x0F)fails++;
 /* v1.4: 5c, the copy WGL allows: into a context current nowhere. a's current colour (green, set above) copied into b, then b made current
  * and a triangle drawn without a colour of its own: green */
 wglMakeCurrent(0,0);r=wglCopyContext(a,b,GL_CURRENT_BIT);
 {GLubyte q[4]={0,0,0,0};wglMakeCurrent(dc,b);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
  glBegin(GL_TRIANGLES);glVertex2f(-1.0f,-1.0f);glVertex2f(3.0f,-1.0f);glVertex2f(-1.0f,3.0f);glEnd();glFinish();glReadPixels(64,64,1,1,GL_RGBA,GL_UNSIGNED_BYTE,q);
  say("   5c. wglCopyContext into a context current nowhere: %s (error %lu); drawn with the copied colour: %02X %02X %02X (want done, green: 00 FF 00)\n",
   r?"done":"refused",(unsigned long)(r?0:GetLastError()),q[0],q[1],q[2]);
  if(!r||q[1]<0xF0||q[0]>0x0F||q[2]>0x0F)fails++;}
 wglMakeCurrent(0,0);wglDeleteContext(a);wglDeleteContext(b);ReleaseDC(w,dc);DestroyWindow(w);pump();
}

int main(void) {
 char path[MAX_PATH],*s;WNDCLASS wc;
 GetModuleFileName(0,path,sizeof(path));s=strrchr(path,'\\');if(s)strcpy(s+1,"VXREV.LOG");else strcpy(path,"VXREV.LOG");logf=fopen(path,"w");
 say("VXREV v1.4 (driver .822, .894, .899): the outside review of 818B (B1/B2, B5, B4), the Mesa patches, wglShareLists and wglCopyContext\n");SetUnhandledExceptionFilter(fault);
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXREV";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);wc.style=CS_OWNDC;RegisterClass(&wc);
 test1();test2();test4();test5();test3(); /* v1.2: 4 before 3 (3 may end the program); v1.3: 5 too */
 say("%s: %d wrong\n",fails?"FAILED":"PASSED",fails);
 if(logf)fclose(logf);
 return fails!=0;
}
