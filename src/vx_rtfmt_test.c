/* VXRTFMT v1.0 (driver .888, R10-294): render-target textures in every colour format under both desktop depths.
 * DirectX 8 asks the driver's format list whether a texture can be a render target in a format other than the display's
 * (D3DFORMAT_OP_OFFSCREEN_RENDERTARGET). Before .888 no format offered it, so CheckDeviceFormat(X8R8G8B8 display, RENDERTARGET, TEXTURE,
 * R5G6B5) failed and games stopped with "missing D3DFMT_R5G6B5".
 * For each desktop depth (640 x 480 at 16 and 32 bits, set for the run and put back after) and each format (A8R8G8B8, X8R8G8B8, R5G6B5):
 * CheckDeviceFormat as a render-target texture must answer D3D_OK; the texture is made (32 x 32, RENDERTARGET, default pool), set as the
 * target with no depth, cleared to 2080C0, its left half drawn 40C020; then the back buffer is drawn from it and read back: left 40C020,
 * right 2080C0 (within the 5-6-5 steps). Writes VXRTFMT.LOG beside the program; the last line says PASSED or FAILED. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

typedef unsigned long U32;
#define VT(o,i) (((void**)(*(void***)(o)))[i])
enum {D3D_REL=2,D3D_MODE=8,D3D_FMTCHECK=10,D3D_CREATEDEV=15};
enum {DEV_PRESENT=15,DEV_BACKBUF=16,DEV_CREATETEX=20,DEV_SETRT=31,DEV_GETRT=32,DEV_BEGIN=34,DEV_END=35,DEV_CLEAR=36,DEV_SETRS=50,DEV_SETTEX=61,
      DEV_SETTSS=63,DEV_DRAWUP=72,DEV_SETVS=76};
enum {TEX_SURF=15,SURF_LOCK=9,SURF_UNLOCK=10};
typedef struct {U32 w,h,refresh,format;} MODE;
typedef struct {U32 bw,bh,bfmt,bcount,ms,swap;HWND wnd;U32 windowed,autoz,zfmt,flags,rate,interval;} PP;
typedef struct {long pitch;void *bits;} LR;
typedef struct {float x,y,z,rhw;U32 c;} VC;
typedef struct {float x,y,z,rhw;float u,v;} VT1;

static FILE *logf;static int fails,skips;
static void say(const char *f,...) {va_list a;va_start(a,f);vprintf(f,a);va_end(a);if(logf){va_start(a,f);vfprintf(logf,f,a);va_end(a);fflush(logf);}}
static void rel(void *o) {if(o)((U32(__stdcall*)(void*))VT(o,D3D_REL))(o);}
static U32 px_of(const unsigned char *row,int x,U32 fmt) {
 if(fmt==23){unsigned short p=((const unsigned short*)row)[x];return ((U32)(p>>11)*255/31)<<16|((U32)((p>>5)&63)*255/63)<<8|((U32)(p&31)*255/31);}
 return ((const U32*)row)[x]&0xFFFFFFUL;}
static int near_c(U32 a,U32 b) {int k;for(k=0;k<24;k+=8){int d=(int)((a>>k)&255)-(int)((b>>k)&255);if(d<0)d=-d;if(d>10)return 0;}return 1;}

static void one_depth(void *(__stdcall *create)(U32),int bpp) {
 static const struct {U32 fmt;const char *name;} tf[3]={{21,"A8R8G8B8"},{22,"X8R8G8B8"},{23,"R5G6B5"}};
 DEVMODE dm;void *d3d;MODE mode;PP pp;HWND wnd;WNDCLASS wc;void *dev=0,*bb=0,*rt=0;HRESULT hr;int k;
 memset(&dm,0,sizeof(dm));dm.dmSize=sizeof(dm);dm.dmPelsWidth=640;dm.dmPelsHeight=480;dm.dmBitsPerPel=bpp;dm.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
 if(ChangeDisplaySettings(&dm,CDS_FULLSCREEN)!=DISP_CHANGE_SUCCESSFUL){say("== %d-bit desktop: the mode could not be set: not run\n",bpp);skips++;return;}
 Sleep(1500);
 d3d=create(220);if(!d3d)d3d=create(120);
 if(!d3d){say("== %d-bit desktop: Direct3DCreate8 failed WRONG\n",bpp);fails++;return;}
 memset(&mode,0,sizeof(mode));((HRESULT(__stdcall*)(void*,U32,void*))VT(d3d,D3D_MODE))(d3d,0,&mode);
 say("== %d-bit desktop: display format %lu\n",bpp,mode.format);
 for(k=0;k<3;k++){hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32))VT(d3d,D3D_FMTCHECK))(d3d,0,1,mode.format,1,3,tf[k].fmt);
  say("  CheckDeviceFormat(display %lu, RENDERTARGET, TEXTURE, %s): %08lX %s\n",mode.format,tf[k].name,(U32)hr,hr?"WRONG":"ok");if(hr)fails++;}
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=DefWindowProc;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXRTFMT";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClass(&wc);
 wnd=CreateWindow("VXRTFMT","VXRTFMT",WS_OVERLAPPED|WS_CAPTION|WS_VISIBLE,40,40,200,220,0,0,wc.hInstance,0);
 memset(&pp,0,sizeof(pp));pp.bw=64;pp.bh=64;pp.bfmt=mode.format;pp.bcount=1;pp.swap=3;pp.wnd=wnd;pp.windowed=1;pp.flags=1; /* a lockable back buffer */
 hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,wnd,0x20,&pp,&dev);
 if(hr||!dev){say("  CreateDevice %08lX WRONG\n",(U32)hr);fails++;DestroyWindow(wnd);rel(d3d);return;}
 ((HRESULT(__stdcall*)(void*,U32,U32))VT(dev,DEV_SETRS))(dev,7,0);((HRESULT(__stdcall*)(void*,U32,U32))VT(dev,DEV_SETRS))(dev,22,1);((HRESULT(__stdcall*)(void*,U32,U32))VT(dev,DEV_SETRS))(dev,137,0);
 ((HRESULT(__stdcall*)(void*,void**))VT(dev,DEV_GETRT))(dev,&bb);
 for(k=0;k<3;k++){void *tx=0,*s=0;VC q[4];VT1 t[4];int j;U32 l=0,r=0;LR lr;
  hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,32,32,1,1,tf[k].fmt,0,&tx);
  if(hr||!tx){say("  %s: CreateTexture 32x32 RENDERTARGET %08lX WRONG\n",tf[k].name,(U32)hr);fails++;continue;}
  if(((HRESULT(__stdcall*)(void*,U32,void**))VT(tx,TEX_SURF))(tx,0,&s)||!s){say("  %s: GetSurfaceLevel failed WRONG\n",tf[k].name);fails++;rel(tx);continue;}
  hr=((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,s,0);
  if(hr){say("  %s: SetRenderTarget %08lX WRONG\n",tf[k].name,(U32)hr);fails++;rel(s);rel(tx);continue;}
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,0xFF2080C0UL,1.0f,0);
  for(j=0;j<4;j++){q[j].x=(j&1)?16.0f:0.0f;q[j].y=(j&2)?32.0f:0.0f;q[j].z=0.5f;q[j].rhw=1.0f;q[j].c=0xFF40C020UL;}
  ((HRESULT(__stdcall*)(void*,U32))VT(dev,DEV_SETVS))(dev,0x44);((HRESULT(__stdcall*)(void*,U32,U32))VT(dev,DEV_SETTEX))(dev,0,0);
  ((HRESULT(__stdcall*)(void*))VT(dev,DEV_BEGIN))(dev);((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VC));((HRESULT(__stdcall*)(void*))VT(dev,DEV_END))(dev);
  ((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,bb,0);rel(s);
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,0xFF000000UL,1.0f,0);
  for(j=0;j<4;j++){t[j].x=(j&1)?64.0f:0.0f;t[j].y=(j&2)?64.0f:0.0f;t[j].z=0.5f;t[j].rhw=1.0f;t[j].u=(j&1)?1.0f:0.0f;t[j].v=(j&2)?1.0f:0.0f;}
  ((HRESULT(__stdcall*)(void*,U32))VT(dev,DEV_SETVS))(dev,0x104);((HRESULT(__stdcall*)(void*,U32,U32))VT(dev,DEV_SETTEX))(dev,0,(U32)tx);
  ((HRESULT(__stdcall*)(void*,U32,U32,U32))VT(dev,DEV_SETTSS))(dev,0,1,2);((HRESULT(__stdcall*)(void*,U32,U32,U32))VT(dev,DEV_SETTSS))(dev,0,2,2); /* COLOROP SELECTARG1, COLORARG1 TEXTURE */
  ((HRESULT(__stdcall*)(void*,U32,U32,U32))VT(dev,DEV_SETTSS))(dev,0,16,1);((HRESULT(__stdcall*)(void*,U32,U32,U32))VT(dev,DEV_SETTSS))(dev,0,17,1); /* point filtering */
  ((HRESULT(__stdcall*)(void*))VT(dev,DEV_BEGIN))(dev);((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,t,sizeof(VT1));((HRESULT(__stdcall*)(void*))VT(dev,DEV_END))(dev);
  ((HRESULT(__stdcall*)(void*,U32,U32))VT(dev,DEV_SETTEX))(dev,0,0);rel(tx);
  if(!((HRESULT(__stdcall*)(void*,LR*,void*,U32))VT(bb,SURF_LOCK))(bb,&lr,0,0x10)){const unsigned char *row=(const unsigned char*)lr.bits+32*lr.pitch;l=px_of(row,12,mode.format);r=px_of(row,52,mode.format);((HRESULT(__stdcall*)(void*))VT(bb,SURF_UNLOCK))(bb);}
  else {say("  %s: the back buffer could not be locked WRONG\n",tf[k].name);fails++;continue;}
  {const int ok=near_c(l,0x40C020UL)&&near_c(r,0x2080C0UL);say("  %s render-target texture: drawn half %06lX (want 40C020), cleared half %06lX (want 2080C0): %s\n",tf[k].name,l,r,ok?"ok":"WRONG");if(!ok)fails++;}}
 rel(bb);rel(dev);DestroyWindow(wnd);rel(d3d);
}

int main(void) {
 char path[MAX_PATH],*p;HMODULE d8;void *(__stdcall *create)(U32);
 GetModuleFileName(0,path,MAX_PATH);p=strrchr(path,'\\');strcpy(p?p+1:path,"VXRTFMT.LOG");logf=fopen(path,"w");
 say("VXRTFMT v1.0 (driver .888, R10-294): render-target textures in A8R8G8B8, X8R8G8B8 and R5G6B5 under 16- and 32-bit desktops\n");
 d8=LoadLibrary("d3d8.dll");create=d8?(void*(__stdcall*)(U32))GetProcAddress(d8,"Direct3DCreate8"):0;
 if(!create){say("d3d8.dll / Direct3DCreate8 not found (DirectX 8 or later is needed)\nFAILED\n");if(logf)fclose(logf);return 1;}
 one_depth(create,16);one_depth(create,32);
 ChangeDisplaySettings(0,0); /* the desktop as it was */
 say("%s (%d WRONG, %d desktop depths not run)\n",fails?"FAILED":skips?"PASSED (in part)":"PASSED",fails,skips);
 if(logf)fclose(logf);return fails?1:0;
}
