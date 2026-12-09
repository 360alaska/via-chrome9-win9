/* VXCKFR v1.2 (driver .900M): S234 is always on (T900L: no rim in any format, no time lost; the switch gone): one pass, no A/B; the
 * pictures checked as before (no rim pixel, every block right), the speed only reported.
 * VXCKFR v1.1 (driver .900L): v1.0 with S234's switch on the sixth word's bit 7 (BC 4D00071 / 4D00070: bit 0 is S232's in the main line).
 * VXCKFR v1.0 (driver .900HA, S234 CKA): the colour key's rim, A/B live.
 * A colour-keyed texture drawn magnified with bilinear filtering (a rally game's trees, fences and truss: every cut-out had a rim of the
 * key colour). XP's key test compares the filtered colour with the key, so an edge sample (part key, part texel) is drawn with the key
 * colour in it. S234 draws the texture from a converted copy (alpha 0 at the key, the key's texels in their neighbours' colour) and tests
 * the filtered alpha instead: no key colour is left to filter in.
 * Each pass: a 16 x 16 texture, 4 x 4 blocks of key (yellow-green C0E000) and grey (808080) in a checker, drawn 16 times larger (256 x
 * 256) over blue into an off-screen 3D surface, MAG and MIN LINEAR, COLORKEYENABLE; every pixel read back and sorted: the background
 * (blue), grey, or tinted, with how much of the key colour it carries (t = its share of the way from grey to the key colour). A rim pixel
 * carries more than 10%. Checked too: the middle of every key block is the background and the middle of every grey block grey.
 * Formats R5G6B5, X1R5G5B5 and X8R8G8B8 (the copies' formats; one the driver cannot make is skipped). Then the speed: the same square
 * drawn 400 times a frame, 10 frames, the time read.
 * Order A-B-B-A (A: S234 on, B: off; the switch is SPD888 bit 7 from .900L (bit 0 in .900HA), BC 4D00071 / 4D00070, read at each context made, so each pass makes
 * its device again). Pass: with S234 on, no rim pixel and every block right in every format; with it off the rim is reported (that is
 * the fault the switch removes, not a failure). QueryPhases 1203-1213 per pass (keyed draws from a copy, copies made / remade, no memory,
 * formats not converted, evicted, freed, forgotten, heap functions missing, bytes in use). The switch is put back on at the end.
 * Desktop 16 or 32 bits. Log: VXCKFR.TXT (appended). MIT, 2026, 360ALASKA. */
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0x00,0x60,0x97,0x97,0xEA,0x5B}};
static const GUID iid_d3d7={0xF5049E77UL,0x4861,0x11D2,{0xA4,0x07,0x00,0xA0,0xC9,0x06,0x29,0xA8}};
static const GUID iid_hal={0x84E63DE0UL,0x46AA,0x11CF,{0x81,0x6F,0x00,0x00,0xC0,0x20,0x15,0x6E}};
typedef struct {float x,y,z,rhw;float u,v;} vtx;
#define FVF (D3DFVF_XYZRHW|D3DFVF_TEX1)
#define N 16
#define SZ 256

static FILE *lf;static int fails;static DWORD bpp;
static LPDIRECTDRAW7 dd;static LPDIRECTDRAWSURFACE7 rt;static LPDIRECT3D7 d3;static LPDIRECT3DDEVICE7 dv;
static DWORD (WINAPI *qphases)(DWORD *,DWORD);
static void say(const char *f,...) {static char b[2048];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);if(lf){fputs(b,lf);fflush(lf);}fputs(b,stdout);}
static int key_at(int x,int y) {return ((x/4)+(y/4))&1;}
#define KEYC 0xC0E000UL
#define GREYC 0x808080UL
/* the texture in format f (0 R5G6B5, 1 X1R5G5B5, 2 X8R8G8B8), keyed; NULL when the driver cannot make it */
static LPDIRECTDRAWSURFACE7 texture(int f,DWORD *keyv) {
 DDSURFACEDESC2 s;LPDIRECTDRAWSURFACE7 t=NULL;HRESULT hr;int x,y;DDCOLORKEY k;
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;s.dwWidth=N;s.dwHeight=N;
 s.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);s.ddpfPixelFormat.dwFlags=DDPF_RGB;
 if(f==0){s.ddpfPixelFormat.dwRGBBitCount=16;s.ddpfPixelFormat.dwRBitMask=0xF800;s.ddpfPixelFormat.dwGBitMask=0x07E0;s.ddpfPixelFormat.dwBBitMask=0x001F;}
 else if(f==1){s.ddpfPixelFormat.dwRGBBitCount=16;s.ddpfPixelFormat.dwRBitMask=0x7C00;s.ddpfPixelFormat.dwGBitMask=0x03E0;s.ddpfPixelFormat.dwBBitMask=0x001F;}
 else{s.ddpfPixelFormat.dwRGBBitCount=32;s.ddpfPixelFormat.dwRBitMask=0xFF0000;s.ddpfPixelFormat.dwGBitMask=0xFF00;s.ddpfPixelFormat.dwBBitMask=0xFF;}
 s.ddsCaps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY;
 hr=IDirectDraw7_CreateSurface(dd,&s,&t,NULL);if(FAILED(hr)){say("   texture: CreateSurface %08lX (format skipped)\n",(DWORD)hr);return NULL;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);
 if(FAILED(IDirectDrawSurface7_Lock(t,NULL,&s,DDLOCK_WAIT|DDLOCK_WRITEONLY,NULL))){IDirectDrawSurface7_Release(t);return NULL;}
 for(y=0;y<N;y++)for(x=0;x<N;x++){DWORD c=key_at(x,y)?KEYC:GREYC,r=(c>>16)&255,g=(c>>8)&255,b=c&255,v;
  v=f==0?((r>>3)<<11)|((g>>2)<<5)|(b>>3):f==1?((r>>3)<<10)|((g>>3)<<5)|(b>>3):c;
  if(f==2)((DWORD*)((BYTE*)s.lpSurface+y*s.lPitch))[x]=v;else((WORD*)((BYTE*)s.lpSurface+y*s.lPitch))[x]=(WORD)v;}
 IDirectDrawSurface7_Unlock(t,NULL);
 {DWORD r=(KEYC>>16)&255,g=(KEYC>>8)&255,b=KEYC&255;*keyv=f==0?((r>>3)<<11)|((g>>2)<<5)|(b>>3):f==1?((r>>3)<<10)|((g>>3)<<5)|(b>>3):KEYC;}
 k.dwColorSpaceLowValue=k.dwColorSpaceHighValue=*keyv;hr=IDirectDrawSurface7_SetColorKey(t,DDCKEY_SRCBLT,&k);if(FAILED(hr))say("   SetColorKey %08lX\n",(DWORD)hr);
 return t;
}
static void rs(D3DRENDERSTATETYPE id,DWORD v) {IDirect3DDevice7_SetRenderState(dv,id,v);}
static void ts(DWORD st,D3DTEXTURESTAGESTATETYPE id,DWORD v) {IDirect3DDevice7_SetTextureStageState(dv,st,id,v);}
static int square(int times) {
 vtx v[4];int i,k;HRESULT hr;static const float px[4]={0,SZ,0,SZ},py[4]={0,0,SZ,SZ};
 for(i=0;i<4;i++){v[i].x=px[i];v[i].y=py[i];v[i].z=0.5f;v[i].rhw=1.0f;v[i].u=(i&1)?1.0f:0.0f;v[i].v=(i&2)?1.0f:0.0f;}
 if(FAILED(hr=IDirect3DDevice7_BeginScene(dv))){say("   BeginScene %08lX\n",(DWORD)hr);return 0;}
 for(k=0;k<times;k++)if(FAILED(hr=IDirect3DDevice7_DrawPrimitive(dv,D3DPT_TRIANGLESTRIP,FVF,v,4,0))){say("   DrawPrimitive %08lX\n",(DWORD)hr);IDirect3DDevice7_EndScene(dv);return 0;}
 if(FAILED(hr=IDirect3DDevice7_EndScene(dv))){say("   EndScene %08lX\n",(DWORD)hr);return 0;}
 return 1;
}
static void clear_blue(void) {DDBLTFX f;memset(&f,0,sizeof(f));f.dwSize=sizeof(f);f.dwFillColor=bpp==16?0x001F:0x0000FF;IDirectDrawSurface7_Blt(rt,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&f);}
static DWORD px_at(const DDSURFACEDESC2 *s,int x,int y) {
 if(bpp==16){WORD p=((WORD*)((BYTE*)s->lpSurface+y*s->lPitch))[x];DWORD r=(p>>11)&31,g=(p>>5)&63,b=p&31;return (((r<<3)|(r>>2))<<16)|(((g<<2)|(g>>4))<<8)|((b<<3)|(b>>2));}
 return ((DWORD*)((BYTE*)s->lpSurface+y*s->lPitch))[x]&0xFFFFFFUL;
}
static int near_(DWORD p,DWORD w,int tol) {int k;for(k=0;k<3;k++){int a=(int)((p>>(k*8))&255),b=(int)((w>>(k*8))&255);if(a-b>tol||b-a>tol)return 0;}return 1;}
typedef struct {DWORD bg,grey,tint,rim,maxt,blocks_bad;} res_t;
static int judge(res_t *r) {
 DDSURFACEDESC2 s;int x,y;memset(r,0,sizeof(*r));memset(&s,0,sizeof(s));s.dwSize=sizeof(s);
 if(FAILED(IDirectDrawSurface7_Lock(rt,NULL,&s,DDLOCK_WAIT|DDLOCK_READONLY,NULL)))return 0;
 for(y=0;y<SZ;y++)for(x=0;x<SZ;x++){DWORD p=px_at(&s,x,y);
  if(near_(p,0x0000FF,24))r->bg++;
  else{long dr=(long)((p>>16)&255)-128,dg=(long)((p>>8)&255)-128,db=(long)(p&255)-128,kr=0xC0-128,kg=0xE0-128,kb=0-128;
   long t=(dr*kr+dg*kg+db*kb)*100/(kr*kr+kg*kg+kb*kb);if(t<0)t=0;
   if(near_(p,GREYC,12))r->grey++;else r->tint++;
   if(t>10){r->rim++;if((DWORD)t>r->maxt)r->maxt=(DWORD)t;}}}
 for(y=0;y<N;y+=4)for(x=0;x<N;x+=4){DWORD p=px_at(&s,x*16+32,y*16+32);if(key_at(x,y)?!near_(p,0x0000FF,24):!near_(p,GREYC,12))r->blocks_bad++;}
 IDirectDrawSurface7_Unlock(rt,NULL);return 1;
}
static void qp(DWORD *o) {memset(o,0,1220*4);if(qphases)qphases(o,1214);}
static int make_device(void) {
 D3DVIEWPORT7 vp;HRESULT hr;
 if(dv){IDirect3DDevice7_SetTexture(dv,0,NULL);IDirect3DDevice7_Release(dv);dv=NULL;}
 hr=IDirect3D7_CreateDevice(d3,&iid_hal,rt,&dv);if(FAILED(hr)){say("CreateDevice(HAL): %08lX\n",(DWORD)hr);return 0;}
 vp.dwX=0;vp.dwY=0;vp.dwWidth=SZ;vp.dwHeight=SZ;vp.dvMinZ=0.0f;vp.dvMaxZ=1.0f;IDirect3DDevice7_SetViewport(dv,&vp);
 ts(0,D3DTSS_MAGFILTER,D3DTFG_LINEAR);ts(0,D3DTSS_MINFILTER,D3DTFN_LINEAR);ts(0,D3DTSS_MIPFILTER,D3DTFP_NONE);ts(0,D3DTSS_ADDRESS,D3DTADDRESS_CLAMP);
 ts(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);ts(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);ts(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);ts(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);
 ts(1,D3DTSS_COLOROP,D3DTOP_DISABLE);ts(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);
 rs(D3DRENDERSTATE_ZENABLE,0);rs(D3DRENDERSTATE_CULLMODE,D3DCULL_NONE);rs(D3DRENDERSTATE_LIGHTING,0);rs(D3DRENDERSTATE_ALPHABLENDENABLE,0);
 rs(D3DRENDERSTATE_ALPHATESTENABLE,0);rs(D3DRENDERSTATE_FOGENABLE,0);rs(D3DRENDERSTATE_DITHERENABLE,0);rs(D3DRENDERSTATE_SPECULARENABLE,0);
 rs(D3DRENDERSTATE_COLORKEYENABLE,1);
 return 1;
}
static const char *fname[3]={"R5G6B5","X1R5G5B5","X8R8G8B8"};
static void pass(int on,const char *label) {
 int f;DWORD a[1220],b[1220];
 say("\n-- pass %s: the converted copy (S234, always on)\n",label);
 if(!make_device()){fails++;return;}
 for(f=0;f<3;f++){DWORD keyv;LPDIRECTDRAWSURFACE7 t=texture(f,&keyv);res_t r;DWORD t0,t1;int k,ok;
  if(!t)continue;
  IDirect3DDevice7_SetTexture(dv,0,t);
  qp(a);clear_blue();if(!square(1)||!judge(&r)){fails++;IDirect3DDevice7_SetTexture(dv,0,NULL);IDirectDrawSurface7_Release(t);continue;}qp(b);
  if(on){ok=r.rim==0&&r.blocks_bad==0;if(!ok)fails++;}else ok=r.blocks_bad==0;
  say("%s %-8s key %06lX: background %lu, grey %lu, tinted %lu; RIM (over 10%% key colour) %lu pixels, up to %lu%%; blocks wrong %lu of 16%s\n",
   on?(ok?"PASS":"FAIL"):(ok?"info":"FAIL"),fname[f],keyv,r.bg,r.grey,r.tint,r.rim,r.maxt,r.blocks_bad,on?"":(r.rim?" (the rim S234 removes)":" (no rim even without S234?)"));
  if(qphases)say("   QueryPhases: keyed from a copy %lu; copies made %lu, remade %lu; no memory %lu, format not converted %lu, evicted %lu, freed %lu, forgotten %lu, heap functions missing %lu; bytes in use %lu\n",
   b[1203]-a[1203],b[1205]-a[1205],b[1206]-a[1206],b[1207]-a[1207],b[1208]-a[1208],b[1209]-a[1209],b[1210]-a[1210],b[1211]-a[1211],b[1212]-a[1212],b[1213]);
  if(on&&qphases&&b[1203]==a[1203])say("   (no draw took the copy: see the counters above; 'heap functions missing' means DDRAW.DLL has no VidMemAlloc)\n");
  /* the speed: 400 squares a frame, 10 frames */
  clear_blue();t0=GetTickCount();for(k=0;k<10;k++){if(!square(400))break;{DDSURFACEDESC2 s;memset(&s,0,sizeof(s));s.dwSize=sizeof(s);if(SUCCEEDED(IDirectDrawSurface7_Lock(rt,NULL,&s,DDLOCK_WAIT|DDLOCK_READONLY,NULL)))IDirectDrawSurface7_Unlock(rt,NULL);}}
  t1=GetTickCount()-t0;
  say("   speed: 4,000 magnified keyed squares in %lu ms\n",t1);
  IDirect3DDevice7_SetTexture(dv,0,NULL);IDirectDrawSurface7_Release(t);}
}
typedef HRESULT (WINAPI *CREATEEX)(GUID *,LPVOID *,REFIID,IUnknown *);
int main(void) {
 HMODULE m,hal;CREATEEX cx;HRESULT hr;DDSURFACEDESC2 s;HDC dc;SYSTEMTIME t;
 lf=fopen("VXCKFR.TXT","a");GetLocalTime(&t);
 say("\n==== VXCKFR v1.2 (driver .900M, the colour key's rim: S234 always on) %04u-%02u-%02u %02u:%02u:%02u ====\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
 dc=GetDC(NULL);bpp=dc?(DWORD)GetDeviceCaps(dc,BITSPIXEL):0;if(dc)ReleaseDC(NULL,dc);
 say("desktop %d x %d, %lu bits\n",GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),bpp);
 if(bpp!=16&&bpp!=32){say("Set the desktop to 16 or 32 bit colour.\n");if(lf)fclose(lf);return 1;}
 m=LoadLibraryA("DDRAW.DLL");cx=m?(CREATEEX)GetProcAddress(m,"DirectDrawCreateEx"):NULL;
 say("DDRAW.DLL VidMemAlloc %s, VidMemFree %s (the copies are taken from DirectDraw's heap with them)\n",m&&GetProcAddress(m,"VidMemAlloc")?"present":"MISSING",m&&GetProcAddress(m,"VidMemFree")?"present":"MISSING");
 if(!cx||FAILED(hr=cx(NULL,(LPVOID*)&dd,&iid_dd7,NULL))){say("DirectDrawCreateEx failed (DirectX 7 or later needed)\n");fails++;goto out;}
 hal=LoadLibraryA("VXDDRAW.DLL");if(hal)qphases=(DWORD (WINAPI *)(DWORD *,DWORD))GetProcAddress(hal,"VX_D3D_QueryPhases");
 IDirectDraw7_SetCooperativeLevel(dd,NULL,DDSCL_NORMAL);
 hr=IDirectDraw7_QueryInterface(dd,&iid_d3d7,(void**)&d3);if(FAILED(hr)){say("IDirect3D7: %08lX\n",(DWORD)hr);fails++;goto out;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;s.dwWidth=SZ;s.dwHeight=SZ;s.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN|DDSCAPS_3DDEVICE|DDSCAPS_VIDEOMEMORY;
 hr=IDirectDraw7_CreateSurface(dd,&s,&rt,NULL);if(FAILED(hr)){say("the off-screen 3D surface: %08lX\n",(DWORD)hr);fails++;goto out;}
 pass(1,"1");
out:
 if(dv){IDirect3DDevice7_SetTexture(dv,0,NULL);IDirect3DDevice7_Release(dv);}
 if(rt)IDirectDrawSurface7_Release(rt);if(d3)IDirect3D7_Release(d3);if(dd)IDirectDraw7_Release(dd);
 say("%s. See VXCKFR.TXT.\n",fails?"FAILED":"PASSED");
 if(lf)fclose(lf);
 return fails?1:0;
}
