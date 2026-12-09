/* VXDDPAL v1.1 (driver .888): the DAC check takes the 8-bit DAC's 12 34 56 (this chip's DAC is 8 bits; v1.0 wanted six-bit 04 0D 15 only:
 * T887 on the VX900 read 12 34 56 and failed: a tester fault) or a six-bit DAC's value, and says which.
 * VXDDPAL v1.0 (driver .885, CRITIQUE_884 U103): palette slots after crashed 8-bit games. The HAL keeps eight hardware palette slots,
 * keyed by the palette object; only DestroyPalette frees one. Nine times, a copy of this program (/child) sets 640 x 480 x 8 full screen,
 * makes a 256-colour palette, attaches it to the primary and ends with ExitProcess, releasing nothing (a crash). Then this program makes
 * one more palette the same way and reads the HAL's slot count (VX_D3D_TestSet 0x104: slots in use | slots taken back from ended owners
 * << 8), and checks that SetEntries reaches the DAC (the colour read back from the screen through GetPixel of a filled primary is not
 * the DAC's, so the DAC is read through the VGA ports instead: 3C7h / 3C9h).
 * Judged: the last palette gets a slot (fewer than 8 in use before it, or slots taken back), and entry 1 set to 12 34 56 reads back from
 * the DAC as 12 34 56 >> 2 (six bits). Writes VXDDPAL.LOG beside the program; the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <conio.h>
#include <ddraw.h>
static FILE *logf;
static const GUID my_IID_IDirectDraw7={0x15e65ec0,0x3b9c,0x11d2,{0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b}};
typedef DWORD (WINAPI *ts_fn)(DWORD,DWORD);
static void say(const char *f,...) {static char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);if(logf){fputs(b,logf);fflush(logf);}}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l) {return DefWindowProcA(h,m,w,l);}
/* one 8-bit full-screen palette on the primary; the objects are returned (the child never releases them) */
static int pal_up(HWND win,LPDIRECTDRAW7 *pdd,LPDIRECTDRAWSURFACE7 *pprim,LPDIRECTDRAWPALETTE *ppal,BYTE seed) {
 HMODULE hd=LoadLibraryA("DDRAW.DLL");HRESULT (WINAPI *create)(GUID*,LPVOID*,REFIID,IUnknown*)=hd?(HRESULT (WINAPI*)(GUID*,LPVOID*,REFIID,IUnknown*))GetProcAddress(hd,"DirectDrawCreateEx"):0;
 DDSURFACEDESC2 s;PALETTEENTRY pe[256];int k;
 *pdd=0;*pprim=0;*ppal=0;
 if(!create||create(NULL,(LPVOID*)pdd,&my_IID_IDirectDraw7,NULL)!=DD_OK||!*pdd)return 1;
 if(IDirectDraw7_SetCooperativeLevel(*pdd,win,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN)!=DD_OK||IDirectDraw7_SetDisplayMode(*pdd,640,480,8,0,0)!=DD_OK)return 2;
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS;s.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE;
 if(IDirectDraw7_CreateSurface(*pdd,&s,pprim,0)!=DD_OK)return 3;
 for(k=0;k<256;k++){pe[k].peRed=(BYTE)(k+seed);pe[k].peGreen=(BYTE)(k*3);pe[k].peBlue=(BYTE)(255-k);pe[k].peFlags=0;}
 if(IDirectDraw7_CreatePalette(*pdd,DDPCAPS_8BIT|DDPCAPS_ALLOW256,pe,ppal,0)!=DD_OK)return 4;
 if(IDirectDrawSurface7_SetPalette(*pprim,*ppal)!=DD_OK)return 5;
 return 0;
}
int main(int argc,char **argv) {
 WNDCLASSA wc;HWND win;LPDIRECTDRAW7 dd;LPDIRECTDRAWSURFACE7 prim;LPDIRECTDRAWPALETTE pal;char path[MAX_PATH],*q;int k,r,bad=0,started=0;
 const int child=argc>1&&!strcmp(argv[1],"/child");HMODULE hv;ts_fn ts;DWORD s0,s1,s2;
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXDDPAL";RegisterClassA(&wc);
 win=CreateWindowA("VXDDPAL","VXDDPAL",WS_POPUP|WS_VISIBLE,0,0,640,480,0,0,wc.hInstance,0);
 if(child){r=pal_up(win,&dd,&prim,&pal,(BYTE)GetCurrentProcessId());Sleep(200);ExitProcess((UINT)r);} /* a crash: nothing released */
 GetModuleFileNameA(0,path,sizeof(path));q=strrchr(path,'\\');if(q)strcpy(q+1,"VXDDPAL.LOG");logf=fopen(path,"w");
 say("VXDDPAL v1.1 (driver .888, U103): palette slots after crashed 8-bit games\n");
 {HMODULE hd=LoadLibraryA("DDRAW.DLL");(void)hd;}
 hv=LoadLibraryA("VXDDRAW.DLL");ts=hv?(ts_fn)GetProcAddress(hv,"VX_D3D_TestSet"):0;
 if(!ts){say("VXDDRAW.DLL's VX_D3D_TestSet not there\nFAILED\n");return 1;}
 s0=ts(0x104,0);say("before: %lu slots in use, %lu taken back\n",s0&255,s0>>8);
 for(k=0;k<9;k++){STARTUPINFOA si;PROCESS_INFORMATION pi;char cmd[MAX_PATH+16];DWORD code=0xFFFF;
  GetModuleFileNameA(0,cmd,MAX_PATH);strcat(cmd," /child");memset(&si,0,sizeof(si));si.cb=sizeof(si);
  if(!CreateProcessA(0,cmd,0,0,FALSE,0,0,0,&si,&pi)){say("copy %d not started\n",k+1);continue;}
  started++;if(WaitForSingleObject(pi.hProcess,30000)!=WAIT_OBJECT_0)code=0xFFFE;else GetExitCodeProcess(pi.hProcess,&code);
  CloseHandle(pi.hProcess);CloseHandle(pi.hThread);s1=ts(0x104,0);
  say("copy %d ended (%lu: 0 its palette was set): %lu slots in use, %lu taken back\n",k+1,code,s1&255,s1>>8);Sleep(300);}
 s1=ts(0x104,0);
 r=pal_up(win,&dd,&prim,&pal,7);s2=ts(0x104,0);
 say("this program's palette: %s (%d); slots in use %lu -> %lu, taken back %lu -> %lu\n",r?"NOT SET":"set",r,s1&255,s2&255,s1>>8,s2>>8);
 if(r||((s1&255)>=8&&(s2>>8)==(s1>>8)))bad++;
 if(!r){PALETTEENTRY e;BYTE c[3];e.peRed=0x12;e.peGreen=0x34;e.peBlue=0x56;e.peFlags=0;IDirectDrawPalette_SetEntries(pal,0,1,1,&e);
  _outp(0x3C7,1);c[0]=(BYTE)_inp(0x3C9);c[1]=(BYTE)_inp(0x3C9);c[2]=(BYTE)_inp(0x3C9);
  {const int d8=c[0]==0x12&&c[1]==0x34&&c[2]==0x56,d6=c[0]==(0x12>>2)&&c[1]==(0x34>>2)&&c[2]==(0x56>>2);
   say("SetEntries: entry 1 in the DAC %02X %02X %02X (want 12 34 56 with an 8-bit DAC or 04 0D 15 with a six-bit one): %s\n",c[0],c[1],c[2],d8?"ok, 8 bits":d6?"ok, six bits":"WRONG");
   if(!d8&&!d6)bad++;}}
 say("verdict: %s\n",(s1&255)<8&&!(s1>>8)?"DirectDraw's clean-up freed the crashed copies' slots (U103: no leak)":(s2>>8)>(s1>>8)?"the slots leaked and the driver took them back (U103's fix at work)":"see above");
 if(pal)IDirectDrawPalette_Release(pal);if(prim)IDirectDrawSurface7_Release(prim);
 if(dd){IDirectDraw7_RestoreDisplayMode(dd);IDirectDraw7_SetCooperativeLevel(dd,win,DDSCL_NORMAL);IDirectDraw7_Release(dd);}
 say("%s\n",bad||started<9?"FAILED":"PASSED");if(logf)fclose(logf);DestroyWindow(win);return bad||started<9;
}
