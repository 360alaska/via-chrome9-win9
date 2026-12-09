/* VXBLKF v1.1 (driver .854): the T&L HAL device (the HAL device's runtime kept the blocks itself, T853); a pass needs blocks that reached the
 * driver. VXBLKF v1.0 (driver .853, REVIEW_852A 42b): state blocks' texture filters in a context the driver first takes for a DirectX 8 one.
 * A process that has asked Direct3D 8 for its caps is marked a Direct3D 8 one; a Direct3D 7 device it makes is then taken for a DirectX 8
 * context (its filter values translated) until its first DirectX 7 draw, when the values as sent are put back: in the live state and in
 * every state block recorded meanwhile (.830 B6). Up to .852 the driver noted those blocks in a table of 8: the 9th and later kept the
 * translated values. VXBLKF records 12 blocks before the first draw, each with its own MAGFILTER / MINFILTER / MIPFILTER, then draws,
 * applies each block and reads the driver's live filter state back (VX_D3D_TestSet 0x200-0x202).
 * Log: VXBLKF.LOG beside the program. Exit code: the number of wrong blocks (99: the test could not be made). */
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define BLOCKS 12
static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0,0x60,0x97,0x97,0xEA,0x5B}};
static FILE *logf;static HWND wnd;static IDirectDraw7 *dd;static IDirectDrawSurface7 *prim,*back;static IDirect3D7 *d3d;static IDirect3DDevice7 *dev;
static DWORD bpp;
static DWORD (WINAPI *qp)(DWORD*,DWORD);static DWORD (WINAPI *tset)(DWORD,DWORD);
typedef struct {float x,y,z,rhw;DWORD c;} TLV;
#define VT(o,i) (((void**)(*(void***)(o)))[i])

static void say(const char *f,...) {char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);if(logf){fputs(b,logf);fflush(logf);}}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b) {if(m==WM_SETCURSOR){SetCursor(0);return TRUE;}return DefWindowProc(w,m,a,b);}
/* the driver's translation of a DirectX 8 filter value to DirectX 7's (vx_d3d_dx8.inc dx8_filter): what a block keeps if it is not put back */
static DWORD dx8_filter(DWORD state,DWORD v) {
 if(state==16)return v<=1?1:v==2?2:v==3?5:v==4?3:4;
 if(state==17)return v<=1?1:v==3?3:2;
 if(state==18)return v==0?1:v==1?2:3;
 return v;
}
static DWORD ph0[600],ph1[600];static int ph_ok;
static int phases(DWORD *o) {return qp&&qp(o,600)==600;}
/* Direct3D 8 asked for its caps: the driver marks this process a Direct3D 8 one (DX8S_DXVER, QueryPhases 583) */
static int mark_dx8(void) {
 HMODULE d8=LoadLibraryA("d3d8.dll");void *(__stdcall *create)(UINT);void *o;DWORD caps[80];HRESULT hr;
 create=d8?(void *(__stdcall *)(UINT))GetProcAddress(d8,"Direct3DCreate8"):0;
 if(!create){say("d3d8.dll / Direct3DCreate8 not found (DirectX 8 or later is needed)\n");return 0;}
 o=create(220);if(!o)o=create(120);if(!o){say("Direct3DCreate8 failed\n");return 0;}
 memset(caps,0,sizeof(caps));hr=((HRESULT (__stdcall *)(void*,UINT,UINT,void*))VT(o,13))(o,0,1,caps); /* IDirect3D8::GetDeviceCaps(adapter 0, HAL) */
 ((ULONG (__stdcall *)(void*))VT(o,2))(o);
 say("Direct3D 8 GetDeviceCaps %08lX (marks this process a Direct3D 8 one)\n",(DWORD)hr);
 return 1;
}
static int setup(void) {
 HRESULT (WINAPI *create)(GUID *,void **,REFIID,IUnknown *);HMODULE lib;WNDCLASSA wc;DDSURFACEDESC2 s;DDSCAPS2 c;D3DVIEWPORT7 vp;HRESULT hr;HDC dc;
 dc=GetDC(0);bpp=(DWORD)GetDeviceCaps(dc,BITSPIXEL);ReleaseDC(0,dc);if(bpp!=16&&bpp!=32)bpp=16;
 lib=LoadLibraryA("DDRAW.DLL");create=lib?(HRESULT (WINAPI *)(GUID *,void **,REFIID,IUnknown *))GetProcAddress(lib,"DirectDrawCreateEx"):0;
 if(!create){say("DirectDrawCreateEx not found (DirectX 7 or later is needed)\n");return 0;}
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandleA(0);wc.lpszClassName="VXBLKF";RegisterClassA(&wc);
 wnd=CreateWindowExA(0,"VXBLKF","VXBLKF",WS_POPUP|WS_VISIBLE,0,0,640,480,0,0,wc.hInstance,0);
 if((hr=create(0,(void**)&dd,&iid_dd7,0))!=DD_OK){say("DirectDrawCreateEx %08lX\n",(DWORD)hr);return 0;}
 if((hr=IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN))!=DD_OK){say("SetCooperativeLevel %08lX\n",(DWORD)hr);return 0;}
 if((hr=IDirectDraw7_SetDisplayMode(dd,640,480,bpp,0,0))!=DD_OK){say("SetDisplayMode 640x480x%lu %08lX\n",bpp,(DWORD)hr);return 0;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_BACKBUFFERCOUNT;s.dwBackBufferCount=1;
 s.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE|DDSCAPS_FLIP|DDSCAPS_COMPLEX|DDSCAPS_3DDEVICE|DDSCAPS_VIDEOMEMORY;
 if((hr=IDirectDraw7_CreateSurface(dd,&s,&prim,0))!=DD_OK){say("CreateSurface(flip chain) %08lX\n",(DWORD)hr);return 0;}
 memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_BACKBUFFER;if((hr=IDirectDrawSurface7_GetAttachedSurface(prim,&c,&back))!=DD_OK){say("GetAttachedSurface %08lX\n",(DWORD)hr);return 0;}
 if((hr=IDirectDraw7_QueryInterface(dd,&IID_IDirect3D7,(void**)&d3d))!=DD_OK){say("IDirect3D7 %08lX\n",(DWORD)hr);return 0;}
 /* v1.1 (T853: the HAL device's runtime kept the 12 blocks itself, none reached the driver): the T&L HAL device, whose runtime sends
  * state blocks to the driver (DrawPrimitives2's STATESET); the HAL device only when it cannot be made */
 if((hr=IDirect3D7_CreateDevice(d3d,&IID_IDirect3DTnLHalDevice,back,&dev))==D3D_OK)say("Direct3D 7 T&L HAL device\n");
 else{say("CreateDevice(T&L HAL) %08lX: the HAL device instead\n",(DWORD)hr);if((hr=IDirect3D7_CreateDevice(d3d,&IID_IDirect3DHALDevice,back,&dev))!=D3D_OK){say("CreateDevice(HAL) %08lX\n",(DWORD)hr);return 0;}}
 vp.dwX=0;vp.dwY=0;vp.dwWidth=640;vp.dwHeight=480;vp.dvMinZ=0;vp.dvMaxZ=1;IDirect3DDevice7_SetViewport(dev,&vp);
 say("full screen 640x480x%lu, Direct3D 7 HAL device\n",bpp);
 return 1;
}
static void values(int b,DWORD *v) {v[0]=1+(DWORD)b%5;v[1]=1+(DWORD)(b/5)%3;v[2]=1+(DWORD)(b&1);} /* MAGFILTER 1-5, MINFILTER 1-3, MIPFILTER 1-2 (every block's MIPFILTER is one the translation changes) */
int main(void) {
 char path[MAX_PATH],*sl;DWORD h[BLOCKS],v[3],got[3],k,wrong=0,kept=0,made=0;int b;HRESULT hr;TLV t[3];
 static const char *const sn[3]={"MAGFILTER","MINFILTER","MIPFILTER"};
 GetModuleFileNameA(0,path,sizeof(path));sl=strrchr(path,'\\');if(sl)strcpy(sl+1,"VXBLKF.LOG");logf=fopen(path,"w");
 say("VXBLKF v1.1 (driver .854): %d state blocks recorded before a Direct3D 7 device's first draw, in a process marked a Direct3D 8 one\n",BLOCKS);
 {char dll[MAX_PATH];UINT n=GetSystemDirectoryA(dll,MAX_PATH-16);HMODULE m=0;
  if(n&&n<MAX_PATH-16){strcpy(dll+n,dll[n-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");m=LoadLibraryA(dll);}
  qp=m?(DWORD (WINAPI *)(DWORD*,DWORD))GetProcAddress(m,"VX_D3D_QueryPhases"):0;tset=m?(DWORD (WINAPI *)(DWORD,DWORD))GetProcAddress(m,"VX_D3D_TestSet"):0;}
 if(!tset){say("VXDDRAW.DLL's VX_D3D_TestSet not found: not this driver\n");return 99;}
 if(!mark_dx8()||!setup()){say("RESULT: NOT TESTED\n");return 99;}
 ph_ok=phases(ph0);
 if(tset(0x200,0)==0xFFFFFFFFUL){say("the driver does not read the filter state back (a driver before .853, or not one context in this process): RESULT: NOT TESTED\n");return 99;}
 /* the blocks, before any draw: the device's calls so far are state calls only */
 IDirect3DDevice7_BeginScene(dev);
 for(b=0;b<BLOCKS;b++){h[b]=0;values(b,v);
  if((hr=IDirect3DDevice7_BeginStateBlock(dev))!=D3D_OK){say("BeginStateBlock %d: %08lX\n",b,(DWORD)hr);break;}
  for(k=0;k<3;k++)IDirect3DDevice7_SetTextureStageState(dev,0,(D3DTEXTURESTAGESTATETYPE)(16+k),v[k]);
  if((hr=IDirect3DDevice7_EndStateBlock(dev,&h[b]))!=D3D_OK){say("EndStateBlock %d: %08lX\n",b,(DWORD)hr);break;}
  made++;}
 IDirect3DDevice7_EndScene(dev);
 /* the first DirectX 7 draw: the driver learns the context is a DirectX 7 one and puts the values as sent back */
 for(k=0;k<3;k++){t[k].x=100.0f+200.0f*(k==1);t[k].y=100.0f+200.0f*(k==2);t[k].z=.5f;t[k].rhw=1;t[k].c=0xFFFFFFFFUL;}
 IDirect3DDevice7_BeginScene(dev);
 IDirect3DDevice7_SetRenderState(dev,D3DRENDERSTATE_LIGHTING,FALSE);
 IDirect3DDevice7_DrawPrimitive(dev,D3DPT_TRIANGLELIST,D3DFVF_XYZRHW|D3DFVF_DIFFUSE,t,3,0);
 IDirect3DDevice7_EndScene(dev);
 for(b=0;b<(int)made;b++){values(b,v);
  IDirect3DDevice7_BeginScene(dev);hr=IDirect3DDevice7_ApplyStateBlock(dev,h[b]);
  IDirect3DDevice7_DrawPrimitive(dev,D3DPT_TRIANGLELIST,D3DFVF_XYZRHW|D3DFVF_DIFFUSE,t,3,0); /* (the call that carries the apply to the driver) */
  IDirect3DDevice7_EndScene(dev);
  for(k=0;k<3;k++)got[k]=tset(0x200+k,0);
  {int ok=got[0]==v[0]&&got[1]==v[1]&&got[2]==v[2],tr=1;for(k=0;k<3;k++)if(got[k]!=dx8_filter(16+k,v[k]))tr=0;
   say("block %2d (ApplyStateBlock %08lX): ",b+1,(DWORD)hr);
   for(k=0;k<3;k++)say("%s %lu (set %lu)%s",sn[k],got[k],v[k],k<2?", ":"");
   say(" -> %s\n",ok?"right":tr?"WRONG: the translated values kept (the 42b gap)":"WRONG");
   if(!ok){wrong++;if(tr)kept++;}}}
 if(ph_ok&&phases(ph1))say("the driver: state tokens recorded while the context was taken for a DirectX 8 one %lu (0: WRONG TEST, the blocks did not go the guessed way), contexts found DirectX 7 ones %lu, filter fix-ups %lu\n",
  ph1[585]-ph0[585],ph1[578]-ph0[578],ph1[599]-ph0[599]);
 {const int reached=!ph_ok||ph1[585]!=ph0[585]; /* v1.1: a pass counts only when the blocks went the driver's guessed way */
 say("RESULT: %s (%lu of %lu blocks wrong%s)\n",!made?"NOT TESTED":wrong?"FAIL":!reached?"NOT TESTED (the runtime kept the blocks: none reached the driver)":"PASS",wrong,made,kept?", the translated values kept":"");
 if(made&&!wrong&&!reached)wrong=99;}
 if(h[0])for(b=0;b<(int)made;b++)IDirect3DDevice7_DeleteStateBlock(dev,h[b]);
 IDirect3DDevice7_Release(dev);IDirect3D7_Release(d3d);IDirectDrawSurface7_Release(prim);IDirectDraw7_RestoreDisplayMode(dd);IDirectDraw7_Release(dd);
 if(logf)fclose(logf);
 return !made?99:(int)wrong;
}
