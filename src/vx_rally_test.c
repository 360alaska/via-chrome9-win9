/* VXRALLY v1.0 (start-after-mode-set patch): the rally game's sequence without the game. Three rounds; each ends with the game's menu: a new DirectDraw
 * object, 640x480 at 8 bits, a flip chain of two, the picture drawn by the CPU through Lock alone (no Blt, no engine command) and shown
 * by Flip: a blue screen with a white bar moving from left to right for 4 seconds.
 *   round 1: the menu alone (the control);
 *   round 2: first a "race" at 640x480 16 bits (Direct3D HAL device, 90 cleared frames flipped), everything released, cooperative level
 *            back to normal (the desktop's mode returns), the DirectDraw object released; then the menu;
 *   round 3: the same with the race at 320x240 16 bits (a scaled low-resolution mode); then the menu.
 * After each round, back on the desktop, a question: what did the menu look like? Yes = blue with the bar moving smoothly; No = black
 * (or the old picture); Cancel = it flickered or tore. Before the patch (.900M), round 3's menu was black and round 2's flickered; round 1's was
 * right. Log VXRALLY.TXT. Draws nothing through GDI while a menu runs. Copyright (c) 2026 360ALASKA. MIT; see LICENSE. */
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0x00,0x60,0x97,0x97,0xEA,0x5B}};
static const GUID iid_d3d7={0xF5049E77UL,0x4861,0x11D2,{0xA4,0x07,0x00,0xA0,0xC9,0x06,0x29,0xA8}};
static const GUID iid_hal={0x84E63DE0UL,0x46AA,0x11CF,{0x81,0x6F,0x00,0x00,0xC0,0x20,0x15,0x6E}};
typedef HRESULT (WINAPI *CREATEEX)(GUID *,LPVOID *,REFIID,IUnknown *);
static FILE *lf;static HWND wnd;static CREATEEX cx;static int fails;
static void say(const char *f,...) {static char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);if(lf){fputs(b,lf);fflush(lf);}}
static void pump(void) {MSG m;while(PeekMessage(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}}
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_SETCURSOR){SetCursor(0);return 1;}
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){PAINTSTRUCT ps;BeginPaint(h,&ps);EndPaint(h,&ps);return 0;} /* nothing drawn through GDI */
 return DefWindowProc(h,m,w,l);}
static LPDIRECTDRAW7 open_dd(void) {LPDIRECTDRAW7 dd=0;HRESULT hr;
 if(!cx||FAILED(cx(NULL,(LPVOID*)&dd,&iid_dd7,NULL))){say("   FAIL: DirectDrawCreateEx\n");fails++;return 0;}
 hr=IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_FULLSCREEN|DDSCL_EXCLUSIVE|DDSCL_ALLOWMODEX);
 if(hr!=DD_OK){say("   FAIL: SetCooperativeLevel %08lX\n",(DWORD)hr);fails++;IDirectDraw7_Release(dd);return 0;}
 return dd;}
static void close_dd(LPDIRECTDRAW7 dd) {IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL);IDirectDraw7_Release(dd);}
static int chain(LPDIRECTDRAW7 dd,int d3,LPDIRECTDRAWSURFACE7 *pr,LPDIRECTDRAWSURFACE7 *bk) {DDSURFACEDESC2 d;DDSCAPS2 c;HRESULT hr;
 memset(&d,0,sizeof(d));d.dwSize=sizeof(d);d.dwFlags=DDSD_CAPS|DDSD_BACKBUFFERCOUNT;d.dwBackBufferCount=1;
 d.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX|(d3?DDSCAPS_3DDEVICE:0);
 hr=IDirectDraw7_CreateSurface(dd,&d,pr,0);if(hr!=DD_OK){say("   FAIL: flip chain %08lX\n",(DWORD)hr);fails++;return 0;}
 memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_BACKBUFFER;IDirectDrawSurface7_GetAttachedSurface(*pr,&c,bk);
 if(!*bk){say("   FAIL: no back buffer\n");fails++;IDirectDrawSurface7_Release(*pr);*pr=0;return 0;}
 return 1;}
/* the race: w x h at 16 bits, a Direct3D HAL device on the back buffer, 90 frames cleared (the colour changing) and flipped */
static void race(DWORD w,DWORD h) {
 LPDIRECTDRAW7 dd=open_dd();LPDIRECTDRAWSURFACE7 pr=0,bk=0;LPDIRECT3D7 d3=0;LPDIRECT3DDEVICE7 dv=0;HRESULT hr;int k,n=0;DWORD t0;
 if(!dd)return;
 hr=IDirectDraw7_SetDisplayMode(dd,w,h,16,0,0);say("   race: SetDisplayMode %lux%lu 16: %08lX\n",w,h,(DWORD)hr);
 if(hr!=DD_OK){fails++;close_dd(dd);return;}
 if(chain(dd,1,&pr,&bk)){
  if(IDirectDraw7_QueryInterface(dd,&iid_d3d7,(void**)&d3)==DD_OK&&IDirect3D7_CreateDevice(d3,&iid_hal,bk,&dv)==DD_OK){
   D3DVIEWPORT7 vp;vp.dwX=0;vp.dwY=0;vp.dwWidth=w;vp.dwHeight=h;vp.dvMinZ=0.0f;vp.dvMaxZ=1.0f;IDirect3DDevice7_SetViewport(dv,&vp);
   t0=GetTickCount();
   for(k=0;k<90;k++){
    hr=IDirect3DDevice7_Clear(dv,0,0,D3DCLEAR_TARGET,0xFF000000UL|((DWORD)(k*2)<<8)|0x40UL,1.0f,0);
    if(hr==DD_OK&&IDirect3DDevice7_BeginScene(dv)==DD_OK)IDirect3DDevice7_EndScene(dv);
    if(IDirectDrawSurface7_Flip(pr,0,DDFLIP_WAIT)==DD_OK)n++;pump();}
   say("   race: Direct3D HAL device, %d of 90 frames cleared and flipped in %lu ms\n",n,GetTickCount()-t0);
   IDirect3DDevice7_Release(dv);}
  else {say("   FAIL: no Direct3D HAL device\n");fails++;}
  if(d3)IDirect3D7_Release(d3);
  IDirectDrawSurface7_Release(pr);}
 close_dd(dd);}
/* the menu: 640x480 at 8 bits, drawn by the CPU, shown by flips; no Blt */
static void menu(void) {
 LPDIRECTDRAW7 dd=open_dd();LPDIRECTDRAWSURFACE7 pr=0,bk=0;LPDIRECTDRAWPALETTE pal=0;HRESULT hr;PALETTEENTRY pe[256];DDSURFACEDESC2 d;int k,n=0,i;DWORD t0;
 if(!dd)return;
 hr=IDirectDraw7_SetDisplayMode(dd,640,480,8,0,0);say("   menu: SetDisplayMode 640x480 8: %08lX\n",(DWORD)hr);
 if(hr!=DD_OK){fails++;close_dd(dd);return;}
 if(chain(dd,0,&pr,&bk)){
  for(i=0;i<256;i++){pe[i].peRed=pe[i].peGreen=pe[i].peBlue=(BYTE)i;pe[i].peFlags=0;}
  pe[1].peRed=0;pe[1].peGreen=0;pe[1].peBlue=160;pe[2].peRed=pe[2].peGreen=pe[2].peBlue=255;
  if(IDirectDraw7_CreatePalette(dd,DDPCAPS_8BIT|DDPCAPS_ALLOW256,pe,&pal,0)==DD_OK)IDirectDrawSurface7_SetPalette(pr,pal);
  t0=GetTickCount();
  for(k=0;k<240;k++){
   memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
   if(IDirectDrawSurface7_Lock(bk,0,&d,DDLOCK_WAIT|DDLOCK_WRITEONLY,0)==DD_OK){
    DWORD y;const DWORD x0=(DWORD)((k*5)%600);
    for(y=0;y<480;y++){BYTE *p=(BYTE*)d.lpSurface+y*d.lPitch;memset(p,1,640);memset(p+x0,2,40);}
    IDirectDrawSurface7_Unlock(bk,0);}
   if(IDirectDrawSurface7_Flip(pr,0,DDFLIP_WAIT)==DD_OK)n++;}
  say("   menu: %d of 240 frames drawn by the CPU and flipped in %lu ms\n",n,GetTickCount()-t0);
  if(pal)IDirectDrawPalette_Release(pal);
  IDirectDrawSurface7_Release(pr);}
 close_dd(dd);}
static void ask(int round,const char *what) {
 char t[400];int a;
 RedrawWindow(0,0,0,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_FRAME|RDW_UPDATENOW);
 sprintf(t,"Round %d (%s).\n\nFor the last 4 seconds, what did the screen show?\n\nYes = blue, a white bar moving smoothly to the right\nNo = black, or not that picture\nCancel = that picture, but flickering or tearing",round,what);
 a=MessageBoxA(0,t,"VXRALLY",MB_YESNOCANCEL|MB_ICONQUESTION|MB_SETFOREGROUND|MB_TOPMOST);
 say("round %d (%s): the owner saw: %s\n",round,what,a==IDYES?"RIGHT (blue, the bar moving smoothly)":a==IDNO?"BLACK or the wrong picture: FAIL":"FLICKER or tearing: FAIL");
 if(a!=IDYES)fails++;}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE hp,LPSTR cl,int show)
{
 WNDCLASSA wc;HMODULE m;
 (void)hp;(void)cl;(void)show;
 lf=fopen("VXRALLY.TXT","w");
 say("VXRALLY v1.0 (start-after-mode-set patch): a 640x480 8-bit menu drawn by the CPU and shown by flips, alone, after a 640x480 3D race and after a 320x240 one\n");
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wp;wc.hInstance=hi;wc.lpszClassName="VXRALLY";RegisterClassA(&wc);
 wnd=CreateWindowExA(WS_EX_TOPMOST,"VXRALLY","VXRALLY",WS_POPUP|WS_VISIBLE,0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),0,0,hi,0);
 m=LoadLibraryA("DDRAW.DLL");cx=m?(CREATEEX)GetProcAddress(m,"DirectDrawCreateEx"):NULL;
 ShowCursor(FALSE);
 say("round 1: the menu alone\n");menu();ShowWindow(wnd,SW_HIDE);ShowCursor(TRUE);ask(1,"the menu alone");
 ShowWindow(wnd,SW_SHOW);ShowCursor(FALSE);pump();
 say("round 2: a 640x480 race, then the menu\n");race(640,480);menu();ShowWindow(wnd,SW_HIDE);ShowCursor(TRUE);ask(2,"the menu after a 640x480 race");
 ShowWindow(wnd,SW_SHOW);ShowCursor(FALSE);pump();
 say("round 3: a 320x240 race, then the menu\n");race(320,240);menu();ShowWindow(wnd,SW_HIDE);ShowCursor(TRUE);ask(3,"the menu after a 320x240 race");
 DestroyWindow(wnd);
 say("%s\n",fails?"VXRALLY: FAILED":"VXRALLY: PASSED (the menu shows right alone, after a 640x480 race and after a 320x240 race)");
 if(lf)fclose(lf);return fails?1:0;
}
