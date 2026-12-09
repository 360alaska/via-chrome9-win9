/* VXALTTAB v2.4 (driver .862): ValidateDevice first after Restore in the mode-change case only (REVIEW_861_FRESH 66f: in both, the
 * frames found the context revived and DrawPrimitives2's own revive went untested). VXALTTAB v2.3 (driver .861, REVIEW_859B 60a): resolve's fallback trace (QueryPhases 1087-1095: the noted handles, the keys and the handles
 * their objects hold, the step it ended at), bindings set aside by their handle (1096), revive's last refusal and inputs. VXALTTAB v2.2 (driver .859, REVIEW_858A 57c): a refused SETRENDERTARGET's test, handles and descriptions (QueryPhases 1030-1045) and the
 * handles described from the bound object (1046). VXALTTAB v2.1 (driver .858, REVIEW_857A 55d, REVIEW_857B 56d): every case twice: full screen in the desktop's own mode (Alt+Tab is then
 * no mode change: the generation stays) and at 640x480 in the other depth (Alt+Tab is a mode change); before the loss, after Restore and
 * after the frames, which binding (target, depth) is kept aside and each bound object with its offset (VX_D3D_TestSet 220-227); after each case the first DrawPrimitives2 answer after a binding was kept aside (QueryPhases 1018-1019), the contexts marked lost
 * for a kept binding found unbound (1020) or dropped as released (1021), the driver's last failing callback (VX_D3D_QueryStats) and the
 * HAL events of the case (VX_D3D_QueryEvents: every failing DrawPrimitives2 with its reason).
 * VXALTTAB v2.0 (driver .856): a case whose depth binding lost its object after its frames is WRONG (REVIEW_854B 52b). VXALTTAB v1.9 (driver .855): after each case's frames the context's target and depth objects are printed (REVIEW_854A 51a: the depth's
 * object wiped by the first frame after a revive). VXALTTAB v1.8 (driver .854): revive's last inputs printed (T853: Alt+Tab's depth binding came with neither object nor handle).
 * VXALTTAB v1.7 (driver .853, REVIEW_851A 41d): reason 5's objects and handles printed; the unbinds the offset guard refused and the surfaces found
 * again through the bound object (QueryPhases 944-945). VXALTTAB v1.6 (driver .851, the owner on REVIEW_850B): revive is on for every program (VX_D3D_TestSet 5 gone): each way runs once, judged
 * on its own; a refusal's reason (and depth surfaces revived without depth, QueryPhases 942) printed. VXALTTAB v1.5 (driver .816): reason 10's surfaces printed, reason 11. VXALTTAB v1.4 (driver .815): reason 10. VXALTTAB v1.3 (driver .814): the bindings the mode change freed, kept aside and bound again (QueryPhases 672-673). VXALTTAB v1.2 (driver .813): what the fix judged the restored surfaces on (target, depth, the mode), and no stray line. VXALTTAB v1.1 (driver .812): the fix's refusals and their reason printed. VXALTTAB v1.0 (driver .811; hand-over T1, second pass #1): does a Direct3D 7 program draw again after Alt+Tab?
 * Most games pause when they lose the screen, so a game cannot show it. This program does what a game does, without pausing: full screen
 * at 640x480, a flip chain with a depth buffer, a Direct3D 7 HAL device and a texture in video memory. It draws a frame and reads it
 * back (a green textured square on blue), loses the screen, waits for it to come back, restores every surface (RestoreAllSurfaces),
 * loads the texture again and draws with the SAME device, as a game does. Two ways of losing the screen:
 *   MODE: the program changes the display mode and back (always works, no other window needed);
 *   ALT+TAB: the program presses Alt+Tab itself (out to the window behind it, the MS-DOS Prompt that started it), waits, and Alt+Tab back.
 * Each way runs twice: with the driver as it is (a lost context stays lost unless Direct3D makes a new one) and with .811's fix switched
 * on for this program only (VX_D3D_TestSet 5: the context takes the new mode back once its surfaces are restored). The driver's counters
 * say what Direct3D did: ContextCreate called again or not, how often the driver answered SURFACELOST.
 * Log: VXALTTAB.LOG beside the program. Exit code: 0 drawn right every time, 1 anything else. Copyright (c) 2026 360ALASKA. MIT; see LICENSE. */
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0,0x60,0x97,0x97,0xEA,0x5B}};
static FILE *logf;static HWND wnd;static IDirectDraw7 *dd;static IDirectDrawSurface7 *prim,*back,*zb,*tex;static IDirect3D7 *d3d;static IDirect3DDevice7 *dev;
static DWORD bpp;static DDPIXELFORMAT zpf;static int havez;
static DWORD (WINAPI *qp)(DWORD*,DWORD);static DWORD (WINAPI *tset)(DWORD,DWORD);static DWORD (WINAPI *qstats)(DWORD*);static DWORD (WINAPI *qev)(DWORD*,DWORD);
static DWORD want_bpp,mw=640,mh=480;
typedef struct {float x,y,z,rhw;DWORD c,s;float u,v;} TLV;

static void say(const char *f,...) {char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);if(logf){fputs(b,logf);fflush(logf);}}
static void pump(DWORD ms) {DWORD t0=GetTickCount();MSG m;
 do{while(PeekMessage(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}Sleep(10);}while(GetTickCount()-t0<ms);}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b) {if(m==WM_SETCURSOR){SetCursor(0);return TRUE;}return DefWindowProc(w,m,a,b);}
static HRESULT CALLBACK on_z(LPDDPIXELFORMAT f,LPVOID u) {(void)u;if(f->dwZBufferBitDepth==16&&!f->dwStencilBitDepth){zpf=*f;havez=1;return D3DENUMRET_CANCEL;}if(!havez){zpf=*f;havez=1;}return D3DENUMRET_OK;}
static DWORD raw(DWORD rgb) {return bpp==16?(((rgb>>19)&31)<<11)|(((rgb>>10)&63)<<5)|((rgb>>3)&31):rgb&0xFFFFFFUL;}
static int fill_tex(DWORD rgb) {
 DDSURFACEDESC2 d;DWORD x,y,v=raw(rgb);memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 if(FAILED(IDirectDrawSurface7_Lock(tex,0,&d,DDLOCK_WAIT|DDLOCK_WRITEONLY,0)))return 0;
 for(y=0;y<d.dwHeight;y++)for(x=0;x<d.dwWidth;x++){if(bpp==16)((WORD*)((BYTE*)d.lpSurface+y*d.lPitch))[x]=(WORD)v;else ((DWORD*)((BYTE*)d.lpSurface+y*d.lPitch))[x]=v|0xFF000000UL;}
 IDirectDrawSurface7_Unlock(tex,0);return 1;
}
static int setup(void) {
 HRESULT (WINAPI *create)(GUID *,void **,REFIID,IUnknown *);HMODULE lib;WNDCLASSA wc;DDSURFACEDESC2 s;DDSCAPS2 c;D3DVIEWPORT7 vp;HRESULT hr;HDC dc;
 (void)dc;bpp=want_bpp; /* v2.1: 16, then 32 */
 lib=LoadLibraryA("DDRAW.DLL");create=lib?(HRESULT (WINAPI *)(GUID *,void **,REFIID,IUnknown *))GetProcAddress(lib,"DirectDrawCreateEx"):0;
 if(!create){say("DirectDrawCreateEx not found (DirectX 7 or later is needed)\n");return 0;}
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXALTTAB";RegisterClassA(&wc);
 havez=0;
 wnd=CreateWindowExA(0,"VXALTTAB","VXALTTAB",WS_POPUP|WS_VISIBLE,0,0,(int)mw,(int)mh,0,0,wc.hInstance,0);
 if((hr=create(0,(void**)&dd,&iid_dd7,0))!=DD_OK){say("DirectDrawCreateEx %08lX\n",(DWORD)hr);return 0;}
 if((hr=IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN))!=DD_OK){say("SetCooperativeLevel %08lX\n",(DWORD)hr);return 0;}
 if((hr=IDirectDraw7_SetDisplayMode(dd,mw,mh,bpp,0,0))!=DD_OK){say("SetDisplayMode %lux%lux%lu %08lX\n",mw,mh,bpp,(DWORD)hr);return 0;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_BACKBUFFERCOUNT;s.dwBackBufferCount=1;
 s.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX|DDSCAPS_3DDEVICE|DDSCAPS_VIDEOMEMORY;
 if((hr=IDirectDraw7_CreateSurface(dd,&s,&prim,0))!=DD_OK){say("CreateSurface(flip chain) %08lX\n",(DWORD)hr);return 0;}
 memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_BACKBUFFER;if((hr=IDirectDrawSurface7_GetAttachedSurface(prim,&c,&back))!=DD_OK){say("GetAttachedSurface %08lX\n",(DWORD)hr);return 0;}
 if((hr=IDirectDraw7_QueryInterface(dd,&IID_IDirect3D7,(void**)&d3d))!=DD_OK){say("IDirect3D7 %08lX\n",(DWORD)hr);return 0;}
 IDirect3D7_EnumZBufferFormats(d3d,&IID_IDirect3DHALDevice,on_z,0);
 if(havez){memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;s.dwWidth=mw;s.dwHeight=mh;s.ddsCaps.dwCaps=DDSCAPS_ZBUFFER|DDSCAPS_VIDEOMEMORY;s.ddpfPixelFormat=zpf;
  if(IDirectDraw7_CreateSurface(dd,&s,&zb,0)!=DD_OK||IDirectDrawSurface7_AddAttachedSurface(back,zb)!=DD_OK){say("depth buffer not made: drawn without one\n");if(zb){IDirectDrawSurface7_Release(zb);zb=0;}}}
 if((hr=IDirect3D7_CreateDevice(d3d,&IID_IDirect3DHALDevice,back,&dev))!=D3D_OK){say("CreateDevice(HAL) %08lX\n",(DWORD)hr);return 0;}
 vp.dwX=0;vp.dwY=0;vp.dwWidth=mw;vp.dwHeight=mh;vp.dvMinZ=0;vp.dvMaxZ=1;IDirect3DDevice7_SetViewport(dev,&vp);
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;s.dwWidth=64;s.dwHeight=64;s.ddsCaps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY;
 s.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);IDirectDrawSurface7_GetPixelFormat(back,&s.ddpfPixelFormat);
 if((hr=IDirectDraw7_CreateSurface(dd,&s,&tex,0))!=DD_OK){say("CreateSurface(texture) %08lX\n",(DWORD)hr);return 0;}
 if(!fill_tex(0x00FF00)){say("texture Lock failed\n");return 0;}
 say("full screen %lux%lux%lu, flip chain, %s, Direct3D 7 HAL device, a 64x64 texture in video memory\n",mw,mh,bpp,zb?"depth buffer":"no depth buffer");
 return 1;
}
/* one frame: blue clear, a green textured square in the middle; the back buffer read before the flip. Returns 1 when both pixels are right */
static HRESULT last_hr[4];
static int frame(DWORD *mid,DWORD *edge) {
 TLV v[4];static const float px[4]={220,420,220,420},py[4]={140,140,340,340},tu[4]={0,1,0,1},tv[4]={0,0,1,1};int k;DDSURFACEDESC2 d;
 *mid=*edge=0xFFFFFFFFUL;
 for(k=0;k<4;k++){v[k].x=px[k];v[k].y=py[k];v[k].z=.5f;v[k].rhw=1;v[k].c=0xFFFFFFFFUL;v[k].s=0;v[k].u=tu[k];v[k].v=tv[k];}
 last_hr[0]=IDirect3DDevice7_Clear(dev,0,0,D3DCLEAR_TARGET|(zb?D3DCLEAR_ZBUFFER:0),0xFF0000FFUL,1.0f,0);
 last_hr[1]=IDirect3DDevice7_BeginScene(dev);
 IDirect3DDevice7_SetRenderState(dev,D3DRENDERSTATE_ZENABLE,zb?TRUE:FALSE);IDirect3DDevice7_SetRenderState(dev,D3DRENDERSTATE_LIGHTING,FALSE);
 IDirect3DDevice7_SetTexture(dev,0,tex);
 IDirect3DDevice7_SetTextureStageState(dev,0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);IDirect3DDevice7_SetTextureStageState(dev,0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
 last_hr[2]=IDirect3DDevice7_DrawPrimitive(dev,D3DPT_TRIANGLESTRIP,D3DFVF_XYZRHW|D3DFVF_DIFFUSE|D3DFVF_SPECULAR|D3DFVF_TEX1,v,4,0);
 last_hr[3]=IDirect3DDevice7_EndScene(dev);
 memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 if(SUCCEEDED(IDirectDrawSurface7_Lock(back,0,&d,DDLOCK_WAIT|DDLOCK_READONLY,0))){
  if(bpp==16){*mid=((WORD*)((BYTE*)d.lpSurface+240*d.lPitch))[320];*edge=((WORD*)((BYTE*)d.lpSurface+20*d.lPitch))[20];}
  else{*mid=((DWORD*)((BYTE*)d.lpSurface+240*d.lPitch))[320]&0xFFFFFFUL;*edge=((DWORD*)((BYTE*)d.lpSurface+20*d.lPitch))[20]&0xFFFFFFUL;}
  IDirectDrawSurface7_Unlock(back,0);}
 IDirectDrawSurface7_Flip(prim,0,DDFLIP_WAIT);
 return *mid==raw(0x00FF00)&&*edge==raw(0x0000FF);
}
/* v2.1 (REVIEW_857B 56d a): the context's bindings as the driver holds them: each object with its offset, what is kept aside, the generation */
static void bindings(const char *when) {
 if(!tset)return;
 {DWORD tk=tset(0x221,0),dk=tset(0x220,0),to=tset(0x223,0),dof=tset(0x222,0),kb=tset(0x224,0),kt=tset(0x225,0),kz=tset(0x226,0),g=tset(0x227,0);
  if(kb==0xFFFFFFFFUL&&tk==0xFFFFFFFFUL){say("   %s: no context of this program found (or more than one)\n",when);return;}
  say("   %s: target object %08lX at %08lX, depth object %08lX at %08lX (FFFFFFFF unbound); kept aside: target %s%08lX, depth %s%08lX; %slost; generation %lu\n",when,tk,to,dk,dof,
   (kb&1)?"":"none ",kt,(kb&2)?"":"none ",kz,(kb&4)?"":"not ",g);}
}
static int ph_ok;static DWORD ph0[1104],ph1[1104];
static int phases(DWORD *o) {return qp&&qp(o,1104)==1104;} /* v2.3: 1104 words (.861: 1087-1103) */ /* v2.2: 1083 words (.859: 1030-1046); v2.1: 1026 words (.858: 1018-1025) */ /* v1.8: 964 words (.854: 952-963 revive's last inputs) */ /* v1.7: 946 words (.853: 944 the unbinds the offset guard refused, 945 revives by the bound object); v1.6: 944 words (.851: 942) */ /* v1.3: 674 words (.814) */ /* v1.2: 672 words (.813) */
/* the screen back and every surface restored, then three frames with the same device; 1 when the last is right */
static int recover(DWORD *mid,DWORD *edge,DWORD *waited,int val) { /* v2.4: val, ValidateDevice first (the mode change only, REVIEW_861_FRESH 66f: Alt+Tab keeps DrawPrimitives2's own revive tested) */
 DWORD t0=GetTickCount();HRESULT hr;int k,r=0;
 for(;;){hr=IDirectDraw7_TestCooperativeLevel(dd);if(hr==DD_OK)break;if(GetTickCount()-t0>15000){say("   the screen did not come back in 15 s (TestCooperativeLevel %08lX)\n",(DWORD)hr);return 0;}pump(100);}
 *waited=GetTickCount()-t0;
 bindings("the screen back, before Restore");
 hr=IDirectDraw7_RestoreAllSurfaces(dd);if(hr!=DD_OK)say("   RestoreAllSurfaces %08lX\n",(DWORD)hr);
 bindings("after Restore, before its frames");
 if(val){DWORD np=0;static DWORD q0[1104],q1[1104];int have=phases(q0); /* v2.3 (.861, REVIEW_860A 62k): ValidateDevice before any draw after Restore */
  hr=IDirect3DDevice7_ValidateDevice(dev,&np);
  say("   ValidateDevice first after Restore (.861): %08lX (%lu passes)",(DWORD)hr,np);if(have&&phases(q1))say("; contexts the driver revived there %lu",q1[1097]-q0[1097]);say("\n");}
 if(!fill_tex(0x00FF00))say("   texture Lock after the restore failed\n");
 for(k=0;k<3;k++)r=frame(mid,edge);
 return r;
}
static void teardown(void) {
 if(dev)IDirect3DDevice7_Release(dev);if(tex)IDirectDrawSurface7_Release(tex);if(zb)IDirectDrawSurface7_Release(zb);if(prim)IDirectDrawSurface7_Release(prim);if(d3d)IDirect3D7_Release(d3d);
 if(dd){IDirectDraw7_RestoreDisplayMode(dd);IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL);IDirectDraw7_Release(dd);}if(wnd)DestroyWindow(wnd);
 dev=0;tex=zb=prim=back=0;d3d=0;dd=0;wnd=0;
}
static int run_case(const char *how,int fix) {
 DWORD mid,edge,w=0,a=0,b=0;int r,away=-1;
 ph_ok=phases(ph0);
 bindings("before the loss");
 if(!strcmp(how,"MODE")){const DWORD ow=mw==800?640UL:800UL,oh=mw==800?480UL:600UL;HRESULT h1=IDirectDraw7_SetDisplayMode(dd,ow,oh,bpp,0,0),h2;pump(500);h2=IDirectDraw7_SetDisplayMode(dd,mw,mh,bpp,0,0);if(h1||h2)say("   SetDisplayMode %lux%lu %08lX, back to %lux%lu %08lX\n",ow,oh,(DWORD)h1,mw,mh,(DWORD)h2);}
 else{
  keybd_event(VK_MENU,0,0,0);keybd_event(VK_TAB,0,0,0);keybd_event(VK_TAB,0,KEYEVENTF_KEYUP,0);keybd_event(VK_MENU,0,KEYEVENTF_KEYUP,0);
  pump(3000);away=GetForegroundWindow()!=wnd;
  keybd_event(VK_MENU,0,0,0);keybd_event(VK_TAB,0,0,0);keybd_event(VK_TAB,0,KEYEVENTF_KEYUP,0);keybd_event(VK_MENU,0,KEYEVENTF_KEYUP,0);
  pump(2000);
  if(GetForegroundWindow()!=wnd){ShowWindow(wnd,SW_RESTORE);SetForegroundWindow(wnd);pump(2000);}
 }
 r=recover(&mid,&edge,&w,!strcmp(how,"MODE"));
 if(tset){DWORD dk=tset(0x220,0),tk=tset(0x221,0);say("   after its frames: the context's target object %08lX, depth object %08lX%s\n",tk,dk,(zb&&!dk)?" (WRONG: the depth binding lost its object; REVIEW_854A 51a)":"");if(zb&&!dk)r=0;} /* v1.9 (.855); v2.0 (.856, REVIEW_854B 52b): a lost depth object makes the case wrong, whatever the picture */
 if(ph_ok&&phases(ph1)){a=1;b=1;}
 (void)fix;say("%-7s: %s (middle %06lX, want %06lX; edge %06lX, want %06lX); back after %lu ms%s\n",how,r?"DRAWN RIGHT":"NOT DRAWN",mid,raw(0x00FF00),edge,raw(0x0000FF),w,
  away<0?"":away?"; Alt+Tab left this program":"; WRONG TEST: Alt+Tab did not leave this program (no other window?)");
 say("   last frame: Clear %08lX, BeginScene %08lX, DrawPrimitive %08lX, EndScene %08lX\n",(DWORD)last_hr[0],(DWORD)last_hr[1],(DWORD)last_hr[2],(DWORD)last_hr[3]);
 if(a&&b){say("   the driver: ContextCreate %lu times, DrawPrimitives2 answered SURFACELOST %lu, SetRenderTarget answered SURFACELOST %lu, contexts taken back %lu\n",
  ph1[657]-ph0[657],ph1[654]-ph0[654],ph1[655]-ph0[655],ph1[656]-ph0[656]);
  say("   bindings freed by the mode change and kept aside %lu, bound again after Restore %lu; forgets given up (the queue full) %lu (want 0)\n",ph1[672]-ph0[672],ph1[673]-ph0[673],ph1[488]-ph0[488]); /* v1.3; v1.5: word 488 */
  if(ph1[942]!=ph0[942])say("   revived without its depth surface (destroyed for good) %lu times\n",ph1[942]-ph0[942]);
  say("   unbinds the offset guard refused %lu (.853: a DirectX 7 context never), surfaces found again through the bound object %lu\n",ph1[944]-ph0[944],ph1[945]-ph0[945]); /* v1.7 (.853, REVIEW_851A 41d) */
  if((ph1[659]>>8)!=(ph0[659]>>8)){static const char *const wn[]={"?","the fix not on","the VxD not ready","no surface table","the target's handle has no record","no surface holds the target's handle now","the target not restored","the target's memory not where a target can be","the target not in the current mode","no target bound and none kept aside","the kept surface no longer the kind, size or format it was","the kept surface destroyed for good (DirectDraw no longer lists it)","the target and depth surfaces not valid together"};DWORD r=ph1[659]&0xFF;const DWORD *g=ph1+660;
   say("   revive refused %lu times, the last: %s%s (reason %lu)\n",(ph1[659]>>8)-(ph0[659]>>8),(r&15)<13?wn[r&15]:"?",r>=16?" (for the depth surface)":"",r);
   if((r&15)==8)say("   judged on: target at %08lX pitch %lu %lux%lu format %lu; depth at %08lX pitch %lu %lux%lu format %lu; the mode: %lu bytes usable, primary %lu bytes, %lux%lu, pitch %lu, %lu bpp\n",
    g[0],g[1],g[2]>>16,g[2]&0xFFFF,g[3],g[4],g[5],g[6]>>16,g[6]&0xFFFF,g[7],g[8],g[9],g[10]>>16,g[10]&0xFFFF,g[11]>>8,g[11]&0xFF);
   else if((r&15)==5&&g[9]==0x55)say("   the surface found (%08lX) could not be read\n",g[0]);
   else if((r&15)==5)say("   judged on: the record's object %08lX (holds handle %08lX, flags %08lX), the handle wanted %08lX; the bound object %08lX (holds %08lX, flags %08lX, caps %08lX); the revived target's object %08lX\n",g[0],g[2],g[3],g[1],g[4],g[5],g[6],g[8],g[7]); /* v1.7 (.853) */
   else if((r&15)==10)say("   kept: at %08lX pitch %lu %lux%lu format %lu; now: at %08lX pitch %lu %lux%lu format %lu; caps %08lX\n",g[0],g[1],g[2]>>16,g[2]&0xFFFF,g[3],g[4],g[5],g[6]>>16,g[6]&0xFFFF,g[7],g[8]); /* v1.5 */
   say("   revive's last inputs (v1.8): depth by handle %08lX / object %08lX%s, its description at %08lX format %lu; the context now: depth object %08lX, handle %08lX (its handle noted %08lX, kept %08lX); target by handle %08lX / object %08lX%s\n",
    ph1[952],ph1[953],ph1[956]?" (kept aside)":"",ph1[954],ph1[955],ph1[957],ph1[958],ph1[959],ph1[963],ph1[960],ph1[961],ph1[962]?" (kept aside)":"");}}
 else say("   (the driver's counters not read: a driver before .858)\n");
 if(a&&b){say("   the first DrawPrimitives2 after a binding was kept aside answered %08lX",ph1[1018]);if(ph1[1018]!=0xFFFFFFFFUL){if(ph1[1019]==0xFF000000UL)say(" (at the loss test, before any command)");else say(" (command %lu at offset %lu)",ph1[1019]>>24,ph1[1019]&0xFFFFFFUL);}say("\n");
  if(ph1[1022]!=0xFFFFFFFFUL){say("   the first DrawPrimitives2 that failed after it: %08lX",ph1[1022]);if(ph1[1023]==0xFF000000UL)say(" (at the loss test)");else say(" (command %lu at offset %lu)",ph1[1023]>>24,ph1[1023]&0xFFFFFFUL);
   say(", after %lu that answered DD_OK; the keep-aside set aside %s%s; at the failure a target %s, a depth %s, the context %slost\n",ph1[1024],(ph1[1025]&1)?"the target ":"",(ph1[1025]&2)?"the depth":"",(ph1[1025]&4)?"bound":"unbound",(ph1[1025]&8)?"bound":"unbound",(ph1[1025]&16)?"":"not ");}
  else say("   no DrawPrimitives2 failed after the keep-aside\n");
  if(ph1[1045]!=ph0[1045]){static const char *const why[5]={"?","the target's handle did not resolve","the depth's handle did not resolve","the pair refused (vx_d3d_targets_valid)","a state block recording"};const DWORD *q=ph1+1030;
   say("   SETRENDERTARGET refused %lu times; the last: %s; it named target %lu, depth %lu; the target resolved to %08lX pitch %lu %lux%lu format %lu, the depth to %08lX pitch %lu %lux%lu format %lu (format 0: nothing); the context held target %08lX format %lu, depth %08lX format %lu\n",
    ph1[1045]-ph0[1045],q[0]<5?why[q[0]]:"?",q[1],q[2],q[3],q[4],q[5]>>16,q[5]&0xFFFF,q[6],q[7],q[8],q[9]>>16,q[9]&0xFFFF,q[10],q[11],q[12],q[13],q[14]);} /* v2.2 (.859, REVIEW_858A 57c a) */
  else say("   no SETRENDERTARGET refused\n");
  say("   handles described from the bound object (.859: their record gone) %lu\n",ph1[1046]-ph0[1046]);
  {static const char *const st[10]={"not tried","no object of the bound chains holds the handle","the object found is not listed by DirectDraw","the object found is lost, freed or has no memory","the object found could not be described","?","?","?","?","DESCRIBED (bound)"};const DWORD *q=ph1+1087; /* v2.3 (.861, REVIEW_859B 60a a) */
   say("   the fallback's last try: handle %lu; the context noted target handle %lu, depth handle %lu; its target object %08lX holds handle %lu, its depth object %08lX holds handle %lu; %s%s",q[0],q[1],q[2],q[3],q[5],q[4],q[6],q[7]<10?st[q[7]]:"?",q[8]?"":"\n");
   if(q[8])say(" (object %08lX)\n",q[8]);
   say("   bindings set aside because the destroyed surface held their handle (.861) %lu; revive's last refusal %lu (%lu refusals), its inputs: depth handle %lu object %08lX at %08lX format %lu kept %lu, target handle %lu object %08lX kept %lu\n",
    ph1[1096]-ph0[1096],ph1[659]&0xFF,ph1[659]>>8,ph1[952],ph1[953],ph1[954],ph1[955],ph1[956],ph1[960],ph1[961],ph1[962]);
   say("   revives that found packets still held for the context (REVIEW_860A 62y) %lu, the most held then %lu; held queues dropped because the generation moved (64b) %lu\n",ph1[1099]-ph0[1099],ph1[1100],ph1[1103]-ph0[1103]);}
  say("   contexts marked lost because a kept binding was still unbound %lu; kept bindings dropped as released for good %lu\n",ph1[1020]-ph0[1020],ph1[1021]-ph0[1021]);}
 if(qstats){DWORD d[40];memset(d,0,sizeof(d));d[0]=sizeof(DWORD)*28; /* vx_d3d_diag: cb, version, enabled, creates, dp2, legacy, rs, last_callback 7, last_hr 8, last_opcode 9, last_offset 10, packets 11, dropped 12, drop_why 13, lost_why 14, lost_value 15, lost_count 16 */
  if(qstats(d))say("   the driver's last failing callback %lu (%s) answered %08lX, opcode %lu at offset %lu; the last loss: reason %lX value %08lX (%lu losses since load)\n",d[7],d[7]==1?"ContextCreate":d[7]==2?"DrawPrimitives2":d[7]==5?"ValidateTextureStageState":d[7]==6?"CreateSurfaceEx":"?",d[8],d[9],d[10],d[14],d[15],d[16]);}
 if(qev){static DWORD seen;DWORD o[1+16*6],c,m,first,k;
  if((c=qev(o,sizeof(o)/sizeof(o[0])))!=0&&o[0]!=seen){m=(c-1)/6;first=o[0]-m;
   for(k=0;k<m;k++)if(first+k>=seen)say("   HAL event #%lu: callback %lu answered %08lX, reason %lX: %08lX %08lX %08lX\n",first+k+1,o[1+k*6],o[2+k*6],o[3+k*6],o[4+k*6],o[5+k*6],o[6+k*6]);
   seen=o[0];}}
 return r;
}
int main(void) {
 char path[MAX_PATH],*sl;int k,d,bad=0,ok[2][2];DWORD depths[2],ws[2],hs[2],dw,dh,dbpp;HDC dc;
 GetModuleFileNameA(0,path,sizeof(path));sl=strrchr(path,'\\');if(sl)strcpy(sl+1,"VXALTTAB.LOG");logf=fopen(path,"w");
 say("VXALTTAB v2.4 (driver .862): a Direct3D 7 program after Alt+Tab and after a mode change, drawing again with the same device, in the desktop's mode and at 640x480 in the other depth\n");
 {char dll[MAX_PATH];UINT n=GetSystemDirectoryA(dll,MAX_PATH-16);HMODULE h=0;
  if(n&&n<MAX_PATH-16){strcpy(dll+n,dll[n-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");h=LoadLibraryA(dll);}
  qp=h?(DWORD (WINAPI *)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryPhases"):0;tset=h?(DWORD (WINAPI *)(DWORD,DWORD))GetProcAddress(h,"VX_D3D_TestSet"):0;
  qstats=h?(DWORD (WINAPI *)(DWORD*))GetProcAddress(h,"VX_D3D_QueryStats"):0;qev=h?(DWORD (WINAPI *)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryEvents"):0;}
 dc=GetDC(0);dw=(DWORD)GetDeviceCaps(dc,HORZRES);dh=(DWORD)GetDeviceCaps(dc,VERTRES);dbpp=(DWORD)GetDeviceCaps(dc,BITSPIXEL);ReleaseDC(0,dc);
 if(dbpp!=16&&dbpp!=32)dbpp=16;if(dw<640||dh<480){dw=640;dh=480;}
 depths[0]=dbpp;ws[0]=dw;hs[0]=dh;depths[1]=dbpp==16?32:16;ws[1]=640;hs[1]=480; /* v2.1 (56d c): the desktop's own mode, then 640x480 in the other depth */
 say("the desktop: %lux%lux%lu\n",dw,dh,dbpp);
 for(d=0;d<2;d++){want_bpp=depths[d];mw=ws[d];mh=hs[d];ok[d][0]=ok[d][1]=0;
  say("\n=== %lux%lux%lu (%s) ===\n",mw,mh,want_bpp,d?"Alt+Tab is a mode change":"the desktop's own mode: Alt+Tab is no mode change");
  if(!setup()){say("set-up failed at %lux%lux%lu: nothing tested there\n",mw,mh,want_bpp);teardown();bad=1;continue;}
  {DWORD m,e;int r=0;for(k=0;k<3;k++)r=frame(&m,&e);say("before any loss: %s (middle %06lX, edge %06lX)\n",r?"DRAWN RIGHT":"NOT DRAWN: WRONG (the test itself does not work here)",m,e);if(!r)bad=1;}
  for(k=0;k<2;k++){ok[d][k]=run_case(k?"ALT+TAB":"MODE",1);if(!ok[d][k])bad=1;}
  teardown();pump(1000);}
 say("\n");
 for(d=0;d<2;d++)for(k=0;k<2;k++){const char *how=k?"Alt+Tab":"a mode change";
  if(ok[d][k])say("== %lux%lux%lu, after %s the program draws again with the same device: RIGHT\n",ws[d],hs[d],depths[d],how);
  else say("== %lux%lux%lu, after %s the program does not draw again: WRONG (the lines above name the next fix; send the log)\n",ws[d],hs[d],depths[d],how);}
 say("VXALTTAB: %s\n",bad?"not every case drawn right (see the == lines)":"every case drawn right");
 if(logf)fclose(logf);
 return bad?1:0;
}
