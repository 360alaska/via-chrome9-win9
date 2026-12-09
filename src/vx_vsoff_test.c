/* VXVSOFF v1.0 (driver .888, R10-295): the VSYNCOFF setting. With it on, every DirectX display flip is made as a one-frame DDFLIP_NOVSYNC
 * flip and OpenGL's SwapBuffers never waits for the blank; WaitForVerticalBlank still waits.
 * The setting is switched for the test through the VxD's override (BC 4E10003 on, 4E10002 off; 4E10004 at the end gives the registry's
 * value back), so the machine's own registry is not changed. Each setting runs in a fresh copy of this program (/child), since a program
 * takes the setting when it starts:
 *  DD: 640x480x16 full screen, a flip chain, 120 flips with DDFLIP_WAIT (no NOVSYNC asked) drawing nothing: flips a second; then 30
 *      WaitForVerticalBlank(BLOCKBEGIN): the time between them.
 *  GL: a 320x240 OpenGL window, wglSwapIntervalEXT(1), 200 SwapBuffers of a clear: swaps a second.
 * Judged: GL with VSYNCOFF off at most the refresh + 10%, on more than 1.3 x the refresh; DD flips with it on not slower than off (above the
 * refresh only where the chip makes tear flips: shown, not judged); WaitForVerticalBlank within 15% of the refresh period either way.
 * Writes VXVSOFF.LOG beside the program; the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <GL/gl.h>
#include <ddraw.h>

static FILE *logf;static int fails;static LARGE_INTEGER qf;
static void say(const char *f,...) {va_list a;va_start(a,f);vprintf(f,a);va_end(a);if(logf){va_start(a,f);vfprintf(logf,f,a);va_end(a);fflush(logf);}}
static double now_ms(void) {LARGE_INTEGER c;QueryPerformanceCounter(&c);return (double)c.QuadPart*1000.0/(double)qf.QuadPart;}
static void pump(void) {MSG m;while(PeekMessageA(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageA(&m);}}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l) {if(m==WM_ERASEBKGND)return 1;return DefWindowProcA(h,m,w,l);}
static const GUID iid_dd7={0x15e65ec0,0x3b9c,0x11d2,{0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b}};
static DWORD vxd_bc(DWORD code,DWORD *o8) {HANDLE v=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD in[2],got=0;int ok;
 if(v==INVALID_HANDLE_VALUE)return 0;in[0]=0xBC;in[1]=code;memset(o8,0,32);ok=DeviceIoControl(v,0x85500022UL,in,8,o8,32,&got,0)&&(o8[0]&0xFF)==0xBC&&o8[1]==code;CloseHandle(v);return ok;}

/* the children: their results in a line of numbers in VXVSOFF.TMP */
static int child_dd(FILE *r) {
 LPDIRECTDRAW7 dd=0;LPDIRECTDRAWSURFACE7 fr=0,bk=0;DDSURFACEDESC2 sd;DDSCAPS2 cp;HWND w;WNDCLASSA wc;double a,fl,vb;int k;DWORD hz=0;
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXVSOFFD";RegisterClassA(&wc);
 w=CreateWindowA("VXVSOFFD","VXVSOFF",WS_POPUP|WS_VISIBLE,0,0,640,480,0,0,wc.hInstance,0);
 {HMODULE m=LoadLibraryA("ddraw.dll");HRESULT (WINAPI *cx)(GUID*,void**,const GUID*,IUnknown*)=m?(HRESULT (WINAPI *)(GUID*,void**,const GUID*,IUnknown*))GetProcAddress(m,"DirectDrawCreateEx"):0;
  if(!cx||cx(0,(void**)&dd,&iid_dd7,0)!=DD_OK)return 1;}
 if(IDirectDraw7_SetCooperativeLevel(dd,w,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN)!=DD_OK||IDirectDraw7_SetDisplayMode(dd,640,480,16,0,0)!=DD_OK)return 2;
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);sd.dwFlags=DDSD_CAPS|DDSD_BACKBUFFERCOUNT;sd.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX;sd.dwBackBufferCount=1;
 if(IDirectDraw7_CreateSurface(dd,&sd,&fr,0)!=DD_OK)return 3;
 memset(&cp,0,sizeof(cp));cp.dwCaps=DDSCAPS_BACKBUFFER;if(IDirectDrawSurface7_GetAttachedSurface(fr,&cp,&bk)!=DD_OK)return 4;
 IDirectDraw7_GetMonitorFrequency(dd,&hz);
 for(k=0;k<20;k++){pump();IDirectDrawSurface7_Flip(fr,0,DDFLIP_WAIT);}
 a=now_ms();for(k=0;k<120;k++){pump();IDirectDrawSurface7_Flip(fr,0,DDFLIP_WAIT);}fl=120.0*1000.0/(now_ms()-a);
 IDirectDraw7_WaitForVerticalBlank(dd,DDWAITVB_BLOCKBEGIN,0);a=now_ms();for(k=0;k<30;k++)IDirectDraw7_WaitForVerticalBlank(dd,DDWAITVB_BLOCKBEGIN,0);vb=(now_ms()-a)/30.0;
 fprintf(r,"%lu %.2f %.3f\n",hz,fl,vb);
 IDirectDraw7_RestoreDisplayMode(dd);IDirectDrawSurface7_Release(fr);IDirectDraw7_Release(dd);DestroyWindow(w);return 0;
}
static int child_gl(FILE *r) {
 PIXELFORMATDESCRIPTOR pf;HWND w;WNDCLASSA wc;HDC dc;HGLRC rc;int k,f;double a,sw;BOOL (WINAPI *si)(int);
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXVSOFFG";RegisterClassA(&wc);
 w=CreateWindowA("VXVSOFFG","VXVSOFF OpenGL",WS_OVERLAPPED|WS_CAPTION|WS_VISIBLE,40,40,328,268,0,0,wc.hInstance,0);dc=GetDC(w);
 memset(&pf,0,sizeof(pf));pf.nSize=sizeof(pf);pf.nVersion=1;pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=16;pf.cDepthBits=16;
 f=ChoosePixelFormat(dc,&pf);if(!f||!SetPixelFormat(dc,f,&pf))return 1;rc=wglCreateContext(dc);if(!rc||!wglMakeCurrent(dc,rc))return 2;
 si=(BOOL (WINAPI *)(int))wglGetProcAddress("wglSwapIntervalEXT");if(!si||!si(1))return 3;
 for(k=0;k<20;k++){pump();glClearColor((float)(k&1),0.2f,0.4f,1);glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(dc);}
 a=now_ms();for(k=0;k<200;k++){pump();glClearColor((float)(k&1),0.2f,0.4f,1);glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(dc);}sw=200.0*1000.0/(now_ms()-a);
 fprintf(r,"%.2f\n",sw);
 wglMakeCurrent(0,0);wglDeleteContext(rc);ReleaseDC(w,dc);DestroyWindow(w);return 0;
}
static int run_child(const char *self,const char *what,char *line,int n) {
 char cmd[MAX_PATH+40],tmp[MAX_PATH],*p;STARTUPINFOA si;PROCESS_INFORMATION pi;DWORD code=99;FILE *f;
 strcpy(tmp,self);p=strrchr(tmp,'\\');strcpy(p?p+1:tmp,"VXVSOFF.TMP");DeleteFileA(tmp);
 _snprintf(cmd,sizeof(cmd)-1,"\"%s\" /child %s",self,what);cmd[sizeof(cmd)-1]=0;
 memset(&si,0,sizeof(si));si.cb=sizeof(si);
 if(!CreateProcessA(0,cmd,0,0,FALSE,0,0,0,&si,&pi))return -1;
 if(WaitForSingleObject(pi.hProcess,60000)!=WAIT_OBJECT_0)TerminateProcess(pi.hProcess,98);
 GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hProcess);CloseHandle(pi.hThread);
 line[0]=0;if((f=fopen(tmp,"r"))!=0){if(!fgets(line,n,f))line[0]=0;fclose(f);}DeleteFileA(tmp);
 return (int)code;
}

int main(int argc,char **argv) {
 char self[MAX_PATH],path[MAX_PATH],*p,ln[128];DWORD o[8];int v,rcd,rcg;double gl[2]={0,0},fl[2]={0,0},vb[2]={0,0};unsigned long hz=0;
 QueryPerformanceFrequency(&qf);GetModuleFileNameA(0,self,MAX_PATH);
 if(argc>=3&&!strcmp(argv[1],"/child")){FILE *r;strcpy(path,self);p=strrchr(path,'\\');strcpy(p?p+1:path,"VXVSOFF.TMP");r=fopen(path,"w");if(!r)return 97;
  v=!strcmp(argv[2],"dd")?child_dd(r):child_gl(r);fclose(r);return v;}
 strcpy(path,self);p=strrchr(path,'\\');strcpy(p?p+1:path,"VXVSOFF.LOG");logf=fopen(path,"w");
 say("VXVSOFF v1.0 (driver .888, R10-295): the VSYNCOFF setting (DirectX flips as NOVSYNC, OpenGL swaps without the blank wait; WaitForVerticalBlank kept)\n");
 if(!vxd_bc(0x4E10000UL,o)){say("the VxD does not answer the VSYNCOFF query (a driver before .888?)\nFAILED\n");if(logf)fclose(logf);return 1;}
 say("the registry's VSYNCOFF: %lu (in effect %lu)\n",o[3],o[2]);
 for(v=0;v<2;v++){vxd_bc(v?0x4E10003UL:0x4E10002UL,o);say("== VSYNCOFF %s (in effect %lu)\n",v?"on":"off",o[2]);
  rcd=run_child(self,"dd",ln,sizeof(ln));
  if(rcd||sscanf(ln,"%lu %lf %lf",&hz,&fl[v],&vb[v])!=3){say("  DD: the child failed (exit %d) WRONG\n",rcd);fails++;}
  else say("  DD: %lu Hz; 120 flips with DDFLIP_WAIT: %.1f a second; WaitForVerticalBlank every %.2f ms\n",hz,fl[v],vb[v]);
  rcg=run_child(self,"gl",ln,sizeof(ln));
  if(rcg||sscanf(ln,"%lf",&gl[v])!=1){say("  GL: the child failed (exit %d) WRONG\n",rcg);fails++;}
  else say("  GL: 200 swaps at interval 1: %.1f a second\n",gl[v]);}
 vxd_bc(0x4E10004UL,o);say("the override cleared: VSYNCOFF in effect %lu (the registry's %lu)\n",o[2],o[3]);
 if(hz>=40){const double per=1000.0/(double)hz;int k;
  if(gl[0]>0){int ok=gl[0]<=hz*1.10;say("GL off: %.1f swaps a second against %lu Hz (want at most +10%%): %s\n",gl[0],hz,ok?"ok":"WRONG");if(!ok)fails++;}
  if(gl[1]>0){int ok=gl[1]>hz*1.30;say("GL on: %.1f swaps a second against %lu Hz (want above 1.3 x): %s\n",gl[1],hz,ok?"ok":"WRONG");if(!ok)fails++;}
  if(fl[0]>0&&fl[1]>0){int ok=fl[1]>=fl[0]*0.97;say("DD: flips a second off %.1f, on %.1f (%s the refresh with it on: tear flips %s) : %s\n",fl[0],fl[1],fl[1]>hz*1.3?"above":"at",fl[1]>hz*1.3?"made":"not made on this chip or mode",ok?"ok":"WRONG");if(!ok)fails++;}
  for(k=0;k<2;k++)if(vb[k]>0){int ok=vb[k]>per*0.85&&vb[k]<per*1.15;say("WaitForVerticalBlank with VSYNCOFF %s: %.2f ms against %.2f (want within 15%%): %s\n",k?"on":"off",vb[k],per,ok?"ok":"WRONG");if(!ok)fails++;}}
 else say("the refresh rate was not read (%lu Hz): rates shown, not judged\n",hz);
 say("%s\n",fails?"FAILED":"PASSED");
 if(logf)fclose(logf);return fails?1:0;
}
