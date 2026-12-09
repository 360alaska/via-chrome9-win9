/* VXPSQ v1.9 (driver .870, REVIEW_868B 79a, 79b): R (J with the DP3 results read back in the ALU), S (L with the texel copied to r1 first),
 * T (L without _bx2, a plain 0000FF normal map); default letters the safe ones; a letter that may hang runs alone (VXPSQ <letter> /a, the
 * log appended), waiting up to 8 s for the engine's lift after the last one's hang. */
/* VXPSQ v1.5 (driver .862, REVIEW_861_FRESH 66b, 66i): form I with the identity rows and E = 1 0 1 (it used G's flipped rows and was
 * judged as the identity; N.E never passed 0.63); the letters upper-cased once. VXPSQ v1.4 (driver .861, REVIEW_859B 60b): forms G and H, texm3x3spec's two halves: G (G1) E's program with four no-op ALU instructions before
 * the TEXLD (01/95 = 40: a TEXLD starting after the seventh instruction), H (G2) spec's eight instructions as the driver compiles them (DP3 r2.x y z,
 * DP3 r2.w N.E, DP3_d2 r3.w N.N, MUL r2.xyz by .www, MAD slot.xyz E -r3.www r2, then the cube TEXLD) with N read from slot 0 in place of t0's
 * texel. VXPSQ v1.3 (driver .858): form F, four coordinate sets of four floats (texm3x3vspec; on the VX900 under TEXDBG BC 46E0001); the KILL mode gone (the VxD takes TEXKILL on every chip). VXPSQ v1.1 (driver .856): KILL 1 / 0. VXPSQ v1.0 (driver .855): pixel-program probes for the missing pixel shader forms (the owner, 2026-12-01: 3DMark 2001's ocean and lake
 * water; PLAN_SPEED part 27's probes a and d). Each form is a packet sent straight to the VxD (VX_IOCTL_3DN_SUBMIT, as VX3DM1), drawn into a
 * 64 x 64 DirectDraw render target in video memory and read back by Lock, so the probe runs on every chip (the VxD's own packer writes
 * the set-up, the vertex words and the units, the VX900's included): only the pixel program and its schedule are the probe's.
 *   A  control: a cube map on unit 0 sampled at the vertices' interpolated s t r (the fixed-function cube, XP's T150), MOV oC0, r0:
 *      s runs -1 to +1 left to right, t is small, r = 0.6, so the left of the triangle is the -X face (green), the middle +Z (magenta),
 *      the right +X (red)
 *   B  the same lookup from coordinates the ALU wrote: MOV T0.xyz, t0, then the cube TEXLD from slot 0 (the dependent read of texbem,
 *      with three components into a cube): texm3x3tex's last step. Explicit schedule: start in the ALU, 01/95 bit 0 hands over to the
 *      TAU, 01/93 bit 0 back
 *   C  texm3x3's shape: three DP3s into T0.x, T0.y, T0.z (t0 against the rows of a matrix in c0-c2 that turns x around), then the cube
 *      TEXLD: the left and right faces change places (+X left, -X right), the middle stays +Z
 *   D  texkill on this chip (.855-.857 under TEXDBG BC 46B0001 on the VX900; .858: taken on every chip): VXPSP
 *      form M's TEXKILL 304001B1 with MOV oC0, v0 and u = x / 64 - 0.25: the triangle's pixels left of x = 16 killed (the cleared colour
 *      stays), the rest red / green / blue toward the corners
 *   E  (v1.1, .856) C with the matrix rows interpolated: the wide vertex form (pre.on 4) carries four coordinate sets of three, t0 the
 *      direction and t1-t3 the rows; the DP3s read t1-t3 (bank 3) instead of c0-c2. As C if the engine takes four 3D sets
 *   G  (v1.4, .861) E with four no-op ALU instructions (MOV r2, v0) between the DP3s and the TEXLD, 01/95 = 40: as E if a TEXLD may start
 *      after the seventh instruction
 *   I  (v1.5, .862: the identity rows, as H; REVIEW_861_FRESH 66b) H with E = 1 0 1 (N.E = s + 0.6, up to 1.4: a middle value past 1)
 *   H  (v1.4, .861) texm3x3spec's eight instructions (the driver's words; N from slot 0, the rows identity, E = c0 = 0 0 1): the cube read
 *      along (N.E) N - (N.N / 2) E = (0.6 s, 0.6 t, 0.18 - (s s + t t) / 2): +Z in the middle, -X / +X left and right
 * Run it from PROBE.BAT, not QUICK.BAT: a form may hang the engine (VXHANG beside it). VXPSQ <letters> runs only those forms.
 * Log: VXPSQ.LOG beside the program. Exit code: the number of forms NOT as expected (99: nothing could be tested). */
#define WIN32_LEAN_AND_MEAN
#define DIRECTDRAW_VERSION 0x0700
#include <windows.h>
#include <ddraw.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "vx_native3d.h"

static FILE *lf;static HANDLE vxd=INVALID_HANDLE_VALUE;static vx3dn_info info;
static IDirectDraw7 *dd;static IDirectDrawSurface7 *rt,*cube,*face[6],*plain,*nmap,*nblue;static HWND wnd;
static DWORD vlin,vsize,rt_off,rt_pitch,rt_fmt,cube_off[6],plain_off,nmap_off,nblue_off; /* v1.9: nblue, 0000FF: N = 0 0 1 read plain (T) */ /* v1.6: nmap, a one-colour normal map (8080FF: _bx2 about 0 0 1) */static int rt16;
static void say(const char *f,...) {char b[1500];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);fputs(b,stdout);if(lf){fputs(b,lf);fflush(lf);}}
static DWORD fb(float f) {DWORD b;memcpy(&b,&f,4);return b;}
static int ioctl3(DWORD c,const void *p,DWORD n,void *out,DWORD z) {DWORD got=0;return DeviceIoControl(vxd,c,(void*)p,n,out,z,&got,0)&&got==z;}
/* the faces' colours (RGB 8:8:8): +X red, -X green, +Y blue, -Y yellow, +Z magenta, -Z cyan */
static const DWORD fcol[6]={0xFF0000UL,0x00FF00UL,0x0000FFUL,0xFFFF00UL,0xFF00FFUL,0x00FFFFUL};
static const char *const fname[6]={"+X","-X","+Y","-Y","+Z","-Z"};
static WORD c565(DWORD c) {return (WORD)((((c>>19)&31)<<11)|(((c>>10)&63)<<5)|((c>>3)&31));}
static DWORD offset_of(IDirectDrawSurface7 *s,DWORD *pitch,int fill,DWORD colour) {
 DDSURFACEDESC2 d;DWORD o=0xFFFFFFFFUL,x,y;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 if(FAILED(IDirectDrawSurface7_Lock(s,0,&d,DDLOCK_WAIT,0)))return o;
 if((DWORD)d.lpSurface>=vlin&&(DWORD)d.lpSurface-vlin<vsize)o=(DWORD)d.lpSurface-vlin;
 if(pitch)*pitch=(DWORD)d.lPitch;
 if(fill)for(y=0;y<d.dwHeight;y++)for(x=0;x<d.dwWidth;x++)((WORD*)((BYTE*)d.lpSurface+y*d.lPitch))[x]=c565(colour);
 IDirectDrawSurface7_Unlock(s,0);return o;
}
static int setup(void) {
 HRESULT (WINAPI *create)(GUID *,void **,REFIID,IUnknown *);HMODULE lib,hal;DWORD (WINAPI *vram)(DWORD *,DWORD *);DDSURFACEDESC2 s;HRESULT hr;int k;
 static const GUID iid_dd7={0x15E65EC0UL,0x3B9C,0x11D2,{0xB9,0x2F,0,0x60,0x97,0x97,0xEA,0x5B}};
 static const DWORD caps2[6]={DDSCAPS2_CUBEMAP_POSITIVEX,DDSCAPS2_CUBEMAP_NEGATIVEX,DDSCAPS2_CUBEMAP_POSITIVEY,DDSCAPS2_CUBEMAP_NEGATIVEY,DDSCAPS2_CUBEMAP_POSITIVEZ,DDSCAPS2_CUBEMAP_NEGATIVEZ};
 lib=LoadLibraryA("DDRAW.DLL");create=lib?(HRESULT (WINAPI *)(GUID *,void **,REFIID,IUnknown *))GetProcAddress(lib,"DirectDrawCreateEx"):0;
 if(!create){say("DirectDrawCreateEx not found\n");return 0;}
 wnd=CreateWindowExA(0,"STATIC","VXPSQ",WS_POPUP,0,0,8,8,0,0,GetModuleHandleA(0),0);
 if((hr=create(0,(void**)&dd,&iid_dd7,0))!=DD_OK){say("DirectDrawCreateEx %08lX\n",(DWORD)hr);return 0;}
 IDirectDraw7_SetCooperativeLevel(dd,wnd,DDSCL_NORMAL);
 {char p[MAX_PATH];UINT n=GetSystemDirectoryA(p,MAX_PATH-16);hal=0;if(n&&n<MAX_PATH-16){strcpy(p+n,p[n-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");hal=LoadLibraryA(p);}}
 vram=hal?(DWORD (WINAPI *)(DWORD *,DWORD *))GetProcAddress(hal,"VX_DD_Vram"):0;
 if(!vram||!vram(&vlin,&vsize)){say("VXDDRAW.DLL's VX_DD_Vram not found: not this driver\n");return 0;}
 /* the render target: 64 x 64 in the desktop's format, video memory, 3D */
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;s.dwWidth=64;s.dwHeight=64;s.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN|DDSCAPS_3DDEVICE|DDSCAPS_VIDEOMEMORY;
 if((hr=IDirectDraw7_CreateSurface(dd,&s,&rt,0))!=DD_OK){say("CreateSurface(render target) %08lX\n",(DWORD)hr);return 0;}
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);IDirectDrawSurface7_GetSurfaceDesc(rt,&s);rt16=s.ddpfPixelFormat.dwRGBBitCount==16;rt_fmt=rt16?VX3DN_RGB565:VX3DN_XRGB8888;
 rt_off=offset_of(rt,&rt_pitch,0,0);
 /* the cube map: 32 x 32 R5G6B5 faces, each one solid colour */
 memset(&s,0,sizeof(s));s.dwSize=sizeof(s);s.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT;s.dwWidth=32;s.dwHeight=32;
 s.ddsCaps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_COMPLEX|DDSCAPS_VIDEOMEMORY;s.ddsCaps.dwCaps2=DDSCAPS2_CUBEMAP|DDSCAPS2_CUBEMAP_ALLFACES;
 s.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);s.ddpfPixelFormat.dwFlags=DDPF_RGB;s.ddpfPixelFormat.dwRGBBitCount=16;
 s.ddpfPixelFormat.dwRBitMask=0xF800;s.ddpfPixelFormat.dwGBitMask=0x07E0;s.ddpfPixelFormat.dwBBitMask=0x001F;
 if((hr=IDirectDraw7_CreateSurface(dd,&s,&cube,0))!=DD_OK){say("CreateSurface(cube map) %08lX\n",(DWORD)hr);return 0;}
 for(k=0;k<6;k++){DDSCAPS2 c;memset(&c,0,sizeof(c));c.dwCaps=DDSCAPS_TEXTURE;c.dwCaps2=caps2[k];
  if(!k){face[0]=cube;IDirectDrawSurface7_AddRef(cube);}
  else if((hr=IDirectDrawSurface7_GetAttachedSurface(cube,&c,&face[k]))!=DD_OK){say("the cube's %s face: %08lX\n",fname[k],(DWORD)hr);return 0;}
  cube_off[k]=offset_of(face[k],0,1,fcol[k]);}
 /* a plain 64 x 64 R5G6B5 texture (form D's coordinate unit's stand-in surface) */
 s.dwWidth=64;s.dwHeight=64;s.ddsCaps.dwCaps=DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY;s.ddsCaps.dwCaps2=0;
 if((hr=IDirectDraw7_CreateSurface(dd,&s,&plain,0))!=DD_OK){say("CreateSurface(texture) %08lX\n",(DWORD)hr);return 0;}
 plain_off=offset_of(plain,0,1,0x808080UL);
 if((hr=IDirectDraw7_CreateSurface(dd,&s,&nmap,0))!=DD_OK){say("CreateSurface(normal map) %08lX\n",(DWORD)hr);return 0;}
 nmap_off=offset_of(nmap,0,1,0x8080FFUL); /* v1.6 (.866, REVIEW_865B 71e) */
 if((hr=IDirectDraw7_CreateSurface(dd,&s,&nblue,0))!=DD_OK){say("CreateSurface(plain normal map) %08lX\n",(DWORD)hr);return 0;}
 nblue_off=offset_of(nblue,0,1,0x0000FFUL); /* v1.9 (.870, REVIEW_868B 79a T) */
 say("video memory at %08lX (%lu bytes); render target at %08lX pitch %lu (%s); cube faces at",vlin,vsize,rt_off,rt_pitch,rt16?"R5G6B5":"X8R8G8B8");
 for(k=0;k<6;k++)say(" %08lX",cube_off[k]);say("; texture at %08lX\n",plain_off);
 if(rt_off==0xFFFFFFFFUL||plain_off==0xFFFFFFFFUL||nmap_off==0xFFFFFFFFUL||nblue_off==0xFFFFFFFFUL){say("a surface is not in video memory\n");return 0;}
 for(k=0;k<6;k++)if(cube_off[k]==0xFFFFFFFFUL){say("a cube face is not in video memory\n");return 0;}
 return 1;
}
static void base(vx3dn_packet *p) {
 memset(p,0,sizeof(*p));p->cb=sizeof(*p);p->abi=VX3DN_ABI;p->arm=VX3DN_ARM;p->generation=info.generation;
 p->target.offset=rt_off;p->target.pitch=rt_pitch;p->target.width=64;p->target.height=64;p->target.format=rt_fmt;
 p->clip.right=64;p->clip.bottom=64;p->z_func=8;p->write_mask=15;
}
static DWORD submit(vx3dn_packet *p) {DWORD r=VX3DN_LOST;if(!ioctl3(VX_IOCTL_3DN_SUBMIT,p,sizeof(*p),&r,4))return 0xFFFFFFFFUL;return r;}
static DWORD clear(void) {static vx3dn_packet p;base(&p);p.op=VX3DN_CLEAR;p.clear_flags=VX3DN_CLEAR_TARGET;p.clear_color=0xFF202020UL;return submit(&p);}
/* the triangle (2,2) (62,2) (2,62); per vertex s = (x - 32) / 30, t = (y - 32) / 150, r = 0.6 */
static const float vx[3]={2,62,2},vy[3]={2,2,62};
static float vs(int k) {return (vx[k]-32.0f)/30.0f;}
static float vt(int k) {return (vy[k]-32.0f)/150.0f;}
static void tri(vx3dn_packet *p,int cubeuv) {
 int k;static const DWORD col[3]={0xFFFF0000UL,0xFF00FF00UL,0xFF0000FFUL};
 p->op=VX3DN_DRAW;p->vertex_count=3;
 for(k=0;k<3;k++){p->vertices[k].x=fb(vx[k]);p->vertices[k].y=fb(vy[k]);p->vertices[k].z=fb(0.5f);p->vertices[k].rhw=fb(1.0f);p->vertices[k].color=col[k];
  if(cubeuv){p->tex.uv[k][0]=fb(vs(k));p->tex.uv[k][1]=fb(vt(k));p->stages.q[k]=fb(0.6f);}
  else{p->tex.uv[k][0]=fb(vx[k]/64.0f-0.25f);p->tex.uv[k][1]=fb(vy[k]/64.0f);}}
}
static void cube_unit(vx3dn_packet *p) {
 int k;p->tex.enable=1;p->tex.surface.offset=cube_off[0];p->tex.surface.pitch=64;p->tex.surface.width=32;p->tex.surface.height=32;p->tex.surface.format=VX3DN_TEX_RGB565;
 p->tex.filter=VX3DN_FILTER_POINT;p->tex.address_u=1;p->tex.address_v=1;p->tex.mode=1;p->mip.levels=1;p->mip.aniso=1; /* (mode 1 and anisotropy 1, as the core sends a single texture: the VxD's checks) */
 p->stages.units=0;p->stages.layout=VX3DN_LAYOUT_CUBE; /* (units 0: the texture alone) */for(k=0;k<6;k++)p->stages.face[k]=cube_off[k];
}
static void ins(uint32_t *w,DWORD w0,DWORD w1,DWORD w2,DWORD w3) {w[0]=w0;w[1]=w1;w[2]=w2;w[3]=w3;}
static int read_rt(DWORD *img) { /* 64 x 64, RGB 8:8:8 */
 DDSURFACEDESC2 d;int x,y;memset(&d,0,sizeof(d));d.dwSize=sizeof(d);
 if(FAILED(IDirectDrawSurface7_Lock(rt,0,&d,DDLOCK_WAIT|DDLOCK_READONLY,0)))return 0;
 for(y=0;y<64;y++)for(x=0;x<64;x++){DWORD c;
  if(rt16){WORD v=((WORD*)((BYTE*)d.lpSurface+y*d.lPitch))[x];c=((DWORD)((v>>11)&31)*255/31)<<16|((DWORD)((v>>5)&63)*255/63)<<8|((DWORD)(v&31)*255/31);}
  else c=((DWORD*)((BYTE*)d.lpSurface+y*d.lPitch))[x]&0xFFFFFFUL;
  img[y*64+x]=c;}
 IDirectDrawSurface7_Unlock(rt,0);return 1;
}
static int near_rgb(DWORD a,DWORD b,int tol) {int k;for(k=0;k<24;k+=8){int d=(int)((a>>k)&255)-(int)((b>>k)&255);if(d<-tol||d>tol)return 0;}return 1;}
static int inside(int x,int y) {return x>=4&&y>=4&&x+y<=60;}
static float hE[3]; /* v1.4: H / I's E (c0) */
static DWORD want_all; /* v1.6: J-L, every pixel inside this colour */
static DWORD ov90;static int letter; /* v1.8: O-Q, the 01/90 word put over L / N / M's; (.868, fresh review): the letter as asked in its own name (the form's bad-pixel counter `shown` held it: no form listed its bad pixels) */
static int form(int f) {
 static vx3dn_packet p;static DWORD img[64*64];DWORD r0,r1;int x,y,good=0,bad=0,shown=0;const char *what="";int flip=0,wide_n=0;
 base(&p);want_all=0xFFFFFFFFUL;
 /* v1.8 (.868, REVIEW_867B 77b: N changed two things from L, its B source and 01/90 bit 0): O = L with 01/90 1800F alone, P = N with
  * 01/90 1800E, Q = M with 01/90 1800F; if O draws, the fault is 01/90 bit 0 in the driver's spec / vspec set-up */
 {const int was=f;ov90=0;if(f=='O'){f='L';ov90=0x1800FUL;}else if(f=='P'){f='N';ov90=0x1800EUL;}else if(f=='Q'){f='M';ov90=0x1800FUL;}else if(f=='R')f='J';else if(f=='S'||f=='T'||f=='U')f='L';else if(f=='W'||f=='X')f='M';letter=was;}
 switch(f){
  case 'A':what="control: the cube on unit 0 at the interpolated s t r (fixed-function), MOV oC0, r0";cube_unit(&p);tri(&p,1);
   p.shader.count=1;ins(p.shader.words,0x01C00530UL,0x301C0053UL,0x00F20005UL,0x000D0820UL);break;
  case 'B':what="MOV T0.xyz, t0 (the ALU writes the slot), then the cube TEXLD from it: start in the ALU, 01/95 = 1, 01/93 = 1";cube_unit(&p);tri(&p,1);
   p.shader.count=2;ins(p.shader.words,0x01C00530UL,0x301C0053UL,0x0072C005UL,0x000D0420UL);ins(p.shader.words+4,0x01C00530UL,0x301C0053UL,0x00F20005UL,0x000D0820UL);
   p.stages.ps=1;p.stages.h90=0x58001UL;p.stages.h91=1;p.stages.h93=1;p.stages.h95=1;p.stages.ntau=1;p.stages.tau[0]=0x301001B0UL;break;
  case 'C':what="DP3 T0.x, t0, c0; DP3 T0.y, t0, c1; DP3 T0.z, t0, c2 (c0 = -1 0 0, c1 = 0 1 0, c2 = 0 0 1), then the cube TEXLD: left and right faces change places";
   cube_unit(&p);tri(&p,1);flip=1;
   p.shader.count=4; /* A = t0 (bank 3, slot 0, .xyz0), B = c_n (bank 2, slot 20h + n, .xyz0); the third reads t0 for the last time (w2 bit 17) */
   ins(p.shader.words,0x01C00530UL,0x500A0055UL,0x0010C005UL,0x00020420UL);
   ins(p.shader.words+4,0x01C00530UL,0x500A1055UL,0x0020C005UL,0x00020420UL);
   ins(p.shader.words+8,0x01C00530UL,0x500A2055UL,0x0042C005UL,0x00020420UL);
   ins(p.shader.words+12,0x01C00530UL,0x301C0053UL,0x00F20005UL,0x000D0820UL);
   p.stages.ps=1;p.stages.h90=0x58001UL;p.stages.h91=1;p.stages.h93=1;p.stages.h95=4;p.stages.ntau=1;p.stages.tau[0]=0x301001B0UL;
   p.stages.nkc=3;{int k;for(k=0;k<3;k++){int j;p.stages.kc_reg[k]=0x20+k;for(j=0;j<4;j++)p.stages.kc[k][j]=fb(j==k?(k==0?-1.0f:1.0f):0.0f);}}break;
  case 'D':what="TEXKILL 304001B1 (VXPSP M's word), MOV oC0, v0, u = x / 64 - 0.25: x < 16 killed, the rest red / green / blue";
   p.tex.enable=1;p.tex.surface.offset=plain_off;p.tex.surface.pitch=128;p.tex.surface.width=64;p.tex.surface.height=64;p.tex.surface.format=VX3DN_TEX_RGB565;
   p.tex.filter=VX3DN_FILTER_POINT;p.tex.address_u=1;p.tex.address_v=1;p.tex.mode=1;p.mip.levels=1;p.mip.aniso=1;p.stages.units=0;tri(&p,0);
   p.shader.count=1;ins(p.shader.words,0x01C00530UL,0x301C0053UL,0x00F04005UL,0x000D0820UL);
   p.stages.ps=1;p.stages.h90=0x118000UL;p.stages.h91=1;p.stages.h93=1;p.stages.h95=0;p.stages.ntau=1;p.stages.tau[0]=0x304001B1UL;break;
  case 'E':what="C with its matrix rows interpolated (.856's wide vertex form: four coordinate sets of three; t1 = -1 0 0, t2 = 0 1 0, t3 = 0 0 1 at every vertex): DP3 T0.x, t0, t1; DP3 T0.y, t0, t2; DP3 T0.z, t0, t3, then the cube TEXLD: texm3x3pad, texm3x3pad, texm3x3tex";
   cube_unit(&p);tri(&p,1);flip=1;
   {int k;static const float row[3][3]={{-1,0,0},{0,1,0},{0,0,1}};p.pre.on=VX3DN_PRE_WIDE;p.stages.s3=(4UL<<8)|(2UL<<12)|(2UL<<14)|(2UL<<16)|(2UL<<18); /* 4 sets of 3: 18 words a vertex */
    for(k=0;k<3;k++){uint32_t *w=p.pre.w+k*18;int r,j;w[0]=p.vertices[k].x;w[1]=p.vertices[k].y;w[2]=p.vertices[k].z;w[3]=p.vertices[k].rhw;w[4]=p.vertices[k].color;w[5]=0;
     w[6]=fb(vs(k));w[7]=fb(vt(k));w[8]=fb(0.6f);for(r=0;r<3;r++)for(j=0;j<3;j++)w[9+3*r+j]=fb(row[r][j]);}}
   p.shader.count=4; /* as C, source B now t1-t3 (bank 3, slots 1-3, each read once: fire bit w1 21) */
   ins(p.shader.words,0x01C00530UL,0x502C1055UL,0x0010C005UL,0x00020420UL);
   ins(p.shader.words+4,0x01C00530UL,0x502C2055UL,0x0020C005UL,0x00020420UL);
   ins(p.shader.words+8,0x01C00530UL,0x502C3055UL,0x0042C005UL,0x00020420UL);
   ins(p.shader.words+12,0x01C00530UL,0x301C0053UL,0x00F20005UL,0x000D0820UL);
   p.stages.ps=1;p.stages.h90=0x5800FUL;p.stages.h91=1;p.stages.h93=1;p.stages.h95=4;p.stages.ntau=1;p.stages.tau[0]=0x301001B0UL;break; /* 01/90 bits 0-3: slots 0-3 read by the ALU */
  case 'F':what="(v1.3, .858) four coordinate sets of FOUR (texm3x3vspec's eye vector in w): MOV T0.x, t1.w; MOV T0.y, t2.w; MOV T0.z, t3.w (the rows' w carry -s, t, 0.6), then the cube TEXLD: as C (+X left, -X right)";
   cube_unit(&p);tri(&p,1);flip=1;
   {int k;p.pre.on=VX3DN_PRE_WIDE;p.stages.s3=(4UL<<8)|(3UL<<12)|(3UL<<14)|(3UL<<16)|(3UL<<18); /* 4 sets of 4: 22 words a vertex */
    for(k=0;k<3;k++){uint32_t *w=p.pre.w+k*22;int r;w[0]=p.vertices[k].x;w[1]=p.vertices[k].y;w[2]=p.vertices[k].z;w[3]=p.vertices[k].rhw;w[4]=p.vertices[k].color;w[5]=0;
     w[6]=fb(vs(k));w[7]=fb(vt(k));w[8]=fb(0.6f);w[9]=fb(1.0f);for(r=0;r<3;r++){w[10+4*r]=0;w[11+4*r]=0;w[12+4*r]=0;}
     w[13]=fb(-vs(k));w[17]=fb(vt(k));w[21]=fb(0.6f);}}
   p.shader.count=4; /* A = t_r (bank 3, slot r, .wwww, read once: w2 bit 17), written to slot 0's x, y, z; then MOV oC0, r0 after the cube read */
   ins(p.shader.words,0x01C00530UL,0xB01C0053UL,0x0012C16DUL,0x000D0420UL);
   ins(p.shader.words+4,0x01C00530UL,0xB01C0053UL,0x0022C26DUL,0x000D0420UL);
   ins(p.shader.words+8,0x01C00530UL,0xB01C0053UL,0x0042C36DUL,0x000D0420UL);
   ins(p.shader.words+12,0x01C00530UL,0x301C0053UL,0x00F20005UL,0x000D0820UL);
   p.stages.ps=1;p.stages.h90=0x5800EUL;p.stages.h91=1;p.stages.h93=1;p.stages.h95=4;p.stages.ntau=1;p.stages.tau[0]=0x301001B0UL;break;
  case 'G':what="(v1.4, .861, REVIEW_859B 60b G1) E with four no-op ALU instructions (MOV r2, v0) before the TEXLD, 01/95 = 40 (the TEXLD after the seventh instruction): as E";
  case 'I':
  case 'H':
   cube_unit(&p);tri(&p,1);if(f=='G')flip=1;else if(f=='H'){what="(v1.4, .861, REVIEW_859B 60b G2) texm3x3spec's eight instructions as the driver compiles them (N from slot 0, rows identity, E = c0 = 0 0 1): the cube along (N.E) N - (N.N / 2) E";wide_n=1;hE[0]=0;hE[1]=0;hE[2]=1;}
   else{what="(v1.5, .862, REVIEW_860A 62x, REVIEW_861_FRESH 66b) H with E = c0 = 1 0 1: N.E = s + 0.6 reaches 1.4 on the right (a middle value past 1: is it held to 1?)";wide_n=1;hE[0]=1;hE[1]=0;hE[2]=1;}
   {int k;static const float row[2][3][3]={{{-1,0,0},{0,1,0},{0,0,1}},{{1,0,0},{0,1,0},{0,0,1}}};p.pre.on=VX3DN_PRE_WIDE;p.stages.s3=(4UL<<8)|(2UL<<12)|(2UL<<14)|(2UL<<16)|(2UL<<18);
    for(k=0;k<3;k++){uint32_t *w=p.pre.w+k*18;int r,j;w[0]=p.vertices[k].x;w[1]=p.vertices[k].y;w[2]=p.vertices[k].z;w[3]=p.vertices[k].rhw;w[4]=p.vertices[k].color;w[5]=0;
     w[6]=fb(vs(k));w[7]=fb(vt(k));w[8]=fb(0.6f);for(r=0;r<3;r++)for(j=0;j<3;j++)w[9+3*r+j]=fb(row[f!='G'][r][j]);}}
   if(f=='G'){p.shader.count=8; /* E's three DP3s, four MOV r2, v0 (a temporary nothing reads), E's TEXLD */
    ins(p.shader.words,0x01C00530UL,0x502C1055UL,0x0010C005UL,0x00020420UL);
    ins(p.shader.words+4,0x01C00530UL,0x502C2055UL,0x0020C005UL,0x00020420UL);
    ins(p.shader.words+8,0x01C00530UL,0x502C3055UL,0x0042C005UL,0x00020420UL);
    {int k;for(k=3;k<7;k++)ins(p.shader.words+4*k,0x01C00530UL,0x301C0053UL,0x00F04005UL,0x000D00A0UL);}
    ins(p.shader.words+28,0x01C00530UL,0x301C0053UL,0x00F20005UL,0x000D0820UL);}
   else{p.shader.count=8; /* the driver's .860 texm3x3spec words (tests/ps_host's dump) but: the DP3s' B = slot 0 (bank 3, .xyz0, no _bx2; read last on the third), the MAD writes slot 0, MOV oC0, r0 */
    ins(p.shader.words,0x01C00530UL,0x500C0055UL,0x0012C105UL,0x000200A0UL);
    ins(p.shader.words+4,0x01C00530UL,0x500C0055UL,0x0022C205UL,0x000200A0UL);
    ins(p.shader.words+8,0x01C00530UL,0x502C0055UL,0x0042C305UL,0x000200A0UL);
    ins(p.shader.words+12,0x01C00530UL,0x500A0055UL,0x00800205UL,0x000200A0UL); /* DP3 r2.w, r2, c0 */
    ins(p.shader.words+16,0x01C00530UL,0x50002055UL,0x00800205UL,0x0002A0E0UL); /* DP3_d2 r3.w, r2, r2 */
    ins(p.shader.words+20,0x0140B6D0UL,0x300026DBUL,0x00700205UL,0x000000A0UL); /* MUL r2.xyz, r2, r2.www */
    ins(p.shader.words+24,0x82020530UL,0x302036DBUL,0x0070A005UL,0x00000420UL); /* MAD slot0.xyz, c0, -r3.www, r2 */
    ins(p.shader.words+28,0x01C00530UL,0x301C0053UL,0x00F20005UL,0x000D0820UL);
    p.stages.nkc=1;p.stages.kc_reg[0]=0x20;p.stages.kc[0][0]=fb(hE[0]);p.stages.kc[0][1]=fb(hE[1]);p.stages.kc[0][2]=fb(hE[2]);p.stages.kc[0][3]=fb(0.0f);}
   p.stages.ps=1;p.stages.h90=0x5800FUL;p.stages.h91=1;p.stages.h93=1;p.stages.h95=0x40;p.stages.ntau=1;p.stages.tau[0]=0x301001B0UL;break;
  /* v1.6 (.866, REVIEW_865B 71e: VXPSQ H draws spec's words right but VXDX8's texm3x3spec draws nothing): the driver's own packets
   * (tests/test_861.py's host core, word for word): unit 0 the normal map (tex t0: TAU 301001B0), unit 1 the cube (TAU 311111B1 from
   * slot 1), 01/90 1800E, 91 3, 93 3, the wide form A9400 (set 0 two floats, the rows three each)
   *   J  texm3x3tex as the driver sends it (01/95 = 4): rows (z, y, x), N 0 0 1: +X red everywhere (VXDX8's case: the control)
   *   K  J with four MOV r2, v0 before the cube read, 01/95 = 40 (G's position with the driver's two TAU words): +X red
   *   L  texm3x3spec as the driver sends it (01/95 = 40, eight instructions, E = c0 = 0.8 0 0.6 in slot 20h): rows the identity: -X green */
  /* v1.7 (.867, REVIEW_866B 75a: vspec hung the engine on the VX800 and VX855; L drew nothing without a hang)
   *   N  L's two-TAU set-up with H's N: the DP3s read N from interpolated slot 0 (0 0 1 at every vertex, no _bx2) instead of the
   *      TAU-loaded texel; E = c0 = 0.8 0 0.6, rows the identity: -X green. N right and L not: the TAU-loaded N (_bx2 on B) is spec's fault
   *   M  texm3x3vspec exactly as the driver sends it (s3 FD400: four-float rows, the eye vector 1 0 1.8 in their w; 01/95 = 200; eleven
   *      words): +Z magenta. Run last (it may hang the engine: VXHANG watches) */
  case 'N':case 'M':
   {int k,r,j;static const float rows[3][3]={{1,0,0},{0,1,0},{0,0,1}};static const float ew[3]={1.0f,0.0f,1.8f};const int vs=f=='M';
    what=vs?"(v1.7, .867, 75a) texm3x3vspec exactly as the driver sends it (four-float rows, eye 1 0 1.8 in their w, 01/95 = 200): +Z magenta everywhere (may hang: run last)":
           "(v1.7, .867, 75a) L's two-TAU set-up with N from interpolated slot 0 (H's DP3s): -X green everywhere";
    want_all=vs?0xFF00FFUL:0x00FF00UL;
    p.tex.enable=1;p.tex.surface.offset=nmap_off;p.tex.surface.pitch=128;p.tex.surface.width=64;p.tex.surface.height=64;p.tex.surface.format=VX3DN_TEX_RGB565;
    p.tex.filter=VX3DN_FILTER_POINT;p.tex.address_u=2;p.tex.address_v=2;p.tex.mode=1;p.mip.levels=1;p.mip.aniso=1;
    p.stages.units=2;p.stages.set[0]=0;p.stages.set[1]=1;p.stages.unit[0].surface.offset=cube_off[0];p.stages.unit[0].surface.pitch=64;p.stages.unit[0].surface.width=32;
    p.stages.unit[0].surface.height=32;p.stages.unit[0].surface.format=VX3DN_TEX_RGB565;p.stages.unit[0].filter=VX3DN_FILTER_POINT;p.stages.unit[0].address_u=2;p.stages.unit[0].address_v=2;
    p.stages.umip[0]=1;p.stages.ulayout[0]=1;for(k=0;k<6;k++)p.stages.uface[0][k]=cube_off[k];
    tri(&p,0);p.pre.on=VX3DN_PRE_WIDE;
    if(vs){p.stages.s3=0xFD400UL; /* set 0 two floats, the rows four: 20 words a vertex */
     for(k=0;k<3;k++){uint32_t *w=p.pre.w+k*20;w[0]=p.vertices[k].x;w[1]=p.vertices[k].y;w[2]=p.vertices[k].z;w[3]=p.vertices[k].rhw;w[4]=p.vertices[k].color;w[5]=0;
      w[6]=fb(0.25f);w[7]=fb(0.5f);for(r=0;r<3;r++){for(j=0;j<3;j++)w[8+4*r+j]=fb(rows[r][j]);w[11+4*r]=fb(ew[r]);}}
     p.shader.count=11;
     ins(p.shader.words,0x51C00530UL,0x50000055UL,0x0010C105UL,0x000200A0UL);ins(p.shader.words+4,0x51C00530UL,0x50000055UL,0x0020C205UL,0x000200A0UL);
     ins(p.shader.words+8,0x51C00530UL,0x50200055UL,0x0040C305UL,0x000200A0UL);ins(p.shader.words+12,0x01C00530UL,0xB01C0053UL,0x0012C16DUL,0x000D00E0UL);
     ins(p.shader.words+16,0x01C00530UL,0xB01C0053UL,0x0022C26DUL,0x000D00E0UL);ins(p.shader.words+20,0x01C00530UL,0xB01C0053UL,0x0042C36DUL,0x000D00E0UL);
     ins(p.shader.words+24,0x01C00530UL,0x50003055UL,0x00800205UL,0x000200A0UL);ins(p.shader.words+28,0x01C00530UL,0x50002055UL,0x00800205UL,0x0002A0E0UL);
     ins(p.shader.words+32,0x0140B6D0UL,0x300026DBUL,0x00700205UL,0x000000A0UL);ins(p.shader.words+36,0x82020530UL,0x300036DBUL,0x00720305UL,0x00000460UL);
     ins(p.shader.words+40,0x01C00530UL,0x301C0053UL,0x00F20105UL,0x000D1820UL);
     p.stages.h90=0x1800EUL;p.stages.h95=0x200UL;}
    else{p.stages.s3=(4UL<<8)|(2UL<<12)|(2UL<<14)|(2UL<<16)|(2UL<<18); /* four sets of three: slot 0 carries N = 0 0 1 */
     for(k=0;k<3;k++){uint32_t *w=p.pre.w+k*18;w[0]=p.vertices[k].x;w[1]=p.vertices[k].y;w[2]=p.vertices[k].z;w[3]=p.vertices[k].rhw;w[4]=p.vertices[k].color;w[5]=0;
      w[6]=0;w[7]=0;w[8]=fb(1.0f);for(r=0;r<3;r++)for(j=0;j<3;j++)w[9+3*r+j]=fb(rows[r][j]);}
     p.shader.count=8; /* L's words, the DP3s' B slot 0 (bank 3, plain) as H */
     ins(p.shader.words,0x01C00530UL,0x500C0055UL,0x0012C105UL,0x000200A0UL);ins(p.shader.words+4,0x01C00530UL,0x500C0055UL,0x0022C205UL,0x000200A0UL);
     ins(p.shader.words+8,0x01C00530UL,0x502C0055UL,0x0042C305UL,0x000200A0UL);ins(p.shader.words+12,0x01C00530UL,0x500A0055UL,0x00800205UL,0x000200A0UL);
     ins(p.shader.words+16,0x01C00530UL,0x50002055UL,0x00800205UL,0x0002A0E0UL);ins(p.shader.words+20,0x0140B6D0UL,0x300026DBUL,0x00700205UL,0x000000A0UL);
     ins(p.shader.words+24,0x82020530UL,0x302036DBUL,0x0070A005UL,0x00000460UL);ins(p.shader.words+28,0x01C00530UL,0x301C0053UL,0x00F20105UL,0x000D1820UL);
     p.stages.nkc=1;p.stages.kc_reg[0]=0x20;p.stages.kc[0][0]=fb(0.8f);p.stages.kc[0][1]=fb(0.0f);p.stages.kc[0][2]=fb(0.6f);p.stages.kc[0][3]=fb(0.0f);
     p.stages.h90=0x1800FUL;p.stages.h95=0x40UL;}
    p.stages.ps=1;p.stages.h91=3;p.stages.h93=3;p.stages.ntau=2;p.stages.tau[0]=0x301001B0UL;p.stages.tau[1]=0x311111B1UL;}
   if(letter=='W'){ /* v2.1 (.873, REVIEW_871C 84c): VIA's own 3DMark 2001 vspec program (XP's T05, 14 instructions) on M's packet: the plain
    * normal (the 0000FF texture: N = 0 0 1, no _bx2), the eye in the rows' w; R = 2 (N.E) / (N.N) N - E = (-1, 0, 1.8): +Z magenta */
    static const DWORD t5[56]={0x01C00530,0xB01C0053,0x0010C16D,0x000D0C20, 0x01C00530,0xB01C0053,0x0020C26D,0x000D0C20, 0x01C00530,0xB01C0053,0x0040C36D,0x000D0C20,
     0x01C00530,0x40000054,0x0012C105,0x04020420, 0x01C00530,0x40000054,0x0022C205,0x00020420, 0x01C00530,0x40000054,0x0042C305,0x00020420,
     0x01C00530,0x400C0054,0x0010C005,0x00020C60, 0x01C00530,0x4000C054,0x0020C005,0x00020C60, 0x01C00530,0x001C0053,0x00100D00,0x04060C60,
     0x0140B6D0,0x0000D249,0x00100D00,0x00002C60, 0x0140B6D0,0x3000D000,0x00F0C005,0x00000C60, 0x020C0538,0x30140924,0x00F20D05,0x00000420,
     0x01C00530,0x501C0053,0x00720005,0x000D0820, 0x01C00530,0xB01C0053,0x008040B6,0x040D0820};int q;
    p.tex.surface.offset=nblue_off;p.shader.count=14;for(q=0;q<56;q++)p.shader.words[q]=t5[q];p.stages.nkc=0;
    p.stages.h90=0x1800EUL;p.stages.h91=1;p.stages.h93=3;p.stages.h95=0x800UL;p.stages.tau[0]=0x201001B0UL;p.stages.tau[1]=0x311001B1UL; /* VIA's unit 3 word 331001B3 as unit 1: 311001B1 */
    want_all=0xFF00FFUL;what="(v2.1, .873, REVIEW_871C 84c W) VIA's 3DMark 2001 vspec words (XP T05) on M's packet, the plain 0000FF normal: +Z magenta everywhere";}
   if(letter=='X'){ /* v2.2 (.875, the advisor on 87a.1): VIA's texm3x3vspec with _bx2 (XP's T04, 16 words, then MOV oC0, r0) on M's packet as
    * sent (the FF8080FF normal: N = 0 0 1 after _bx2), c22 at 16h for the MAD x2 words, 01/95 8000: +Z magenta. Run alone before VXDX8 PS */
    static const DWORD t4[68]={0x01C00530,0xB01C0053,0x0010C16D,0x000D0C20, 0x01C00530,0xB01C0053,0x0020C26D,0x000D0C20, 0x01C00530,0xB01C0053,0x0040C36D,0x000D0C20,
     0x01C00530,0x301C0053,0x00F00005,0x000D0C60, 0x00962490,0x30140924,0x00F00D05,0x00002CA0, 0x00962490,0x30140924,0x00F00D05,0x00002CE0,
     0x01C00530,0x4000E054,0x0012C105,0x00020CA0, 0x01C00530,0x4020F054,0x0022C205,0x00020CA0, 0x00962490,0x30140924,0x00F00D05,0x00002C60,
     0x01C00530,0x4000D054,0x0042C305,0x00020CA0, 0x01C00530,0x4000E054,0x00100E05,0x00020420, 0x01C00530,0x4000C054,0x00200E05,0x00020C60,
     0x01C00530,0x001C0053,0x0010C000,0x04060C60, 0x0140B6D0,0x0000D249,0x00100D00,0x00002C60, 0x0140B6D0,0x3000D000,0x00F20E05,0x00000C60,
     0x020C0538,0x30140924,0x00F20D05,0x00000420, 0x01C00530,0x301C0053,0x00F20005,0x000D0820};int q;
    p.shader.count=17;for(q=0;q<68;q++)p.shader.words[q]=t4[q];
    p.stages.nkc=1;p.stages.kc_reg[0]=0x16;p.stages.kc[0][0]=0x3EA2F984UL;p.stages.kc[0][1]=0xBF000000UL;p.stages.kc[0][2]=0x3EE8BA2EUL;p.stages.kc[0][3]=0;
    p.stages.h90=0x1800EUL;p.stages.h91=1;p.stages.h93=3;p.stages.h95=0x8000UL;p.stages.tau[0]=0x201001B0UL;p.stages.tau[1]=0x311001B1UL;
    want_all=0xFF00FFUL;what="(v2.2, .875) VIA's vspec with _bx2 (XP T04, 16 words and the MOV) on M's packet: +Z magenta everywhere";}
   break;
  case 'J':case 'K':case 'L':
   {int k,r,j;static const float rows[2][3][3]={{{0,0,1},{0,1,0},{1,0,0}},{{1,0,0},{0,1,0},{0,0,1}}};const int sp=f=='L';
    what=f=='J'?"(v1.6, .866, 71e) texm3x3tex as the driver sends it (two TAU words, 01/95 = 4): +X red everywhere (the control)":
         f=='K'?"(v1.6, .866, 71e) J with four MOV r2, v0 before the cube read, 01/95 = 40: +X red everywhere (a late TEXLD with two TAU words)":
                "(v1.6, .866, 71e) texm3x3spec as the driver sends it (eight instructions, 01/95 = 40, E = c0 = 0.8 0 0.6): -X green everywhere";
    want_all=sp?0x00FF00UL:0xFF0000UL;
    p.tex.enable=1;p.tex.surface.offset=nmap_off;p.tex.surface.pitch=128;p.tex.surface.width=64;p.tex.surface.height=64;p.tex.surface.format=VX3DN_TEX_RGB565;
    p.tex.filter=VX3DN_FILTER_POINT;p.tex.address_u=2;p.tex.address_v=2;p.tex.mode=1;p.mip.levels=1;p.mip.aniso=1;
    p.stages.units=2;p.stages.set[0]=0;p.stages.set[1]=1;p.stages.unit[0].surface.offset=cube_off[0];p.stages.unit[0].surface.pitch=64;p.stages.unit[0].surface.width=32;
    p.stages.unit[0].surface.height=32;p.stages.unit[0].surface.format=VX3DN_TEX_RGB565;p.stages.unit[0].filter=VX3DN_FILTER_POINT;p.stages.unit[0].address_u=2;p.stages.unit[0].address_v=2;
    p.stages.umip[0]=1;p.stages.ulayout[0]=1;for(k=0;k<6;k++)p.stages.uface[0][k]=cube_off[k];
    tri(&p,0);p.pre.on=VX3DN_PRE_WIDE;p.stages.s3=0xA9400UL; /* 4 sets: 2, 3, 3, 3 floats: 17 words a vertex */
    for(k=0;k<3;k++){uint32_t *w=p.pre.w+k*17;w[0]=p.vertices[k].x;w[1]=p.vertices[k].y;w[2]=p.vertices[k].z;w[3]=p.vertices[k].rhw;w[4]=p.vertices[k].color;w[5]=0;
     w[6]=fb(0.25f);w[7]=fb(0.5f);for(r=0;r<3;r++)for(j=0;j<3;j++)w[8+3*r+j]=fb(rows[sp][r][j]);}
    if(f=='L'){p.shader.count=8;
     ins(p.shader.words,0x51C00530UL,0x50000055UL,0x0012C105UL,0x000200A0UL);ins(p.shader.words+4,0x51C00530UL,0x50000055UL,0x0022C205UL,0x000200A0UL);
     ins(p.shader.words+8,0x51C00530UL,0x50200055UL,0x0042C305UL,0x000200A0UL);ins(p.shader.words+12,0x01C00530UL,0x500A0055UL,0x00800205UL,0x000200A0UL);
     ins(p.shader.words+16,0x01C00530UL,0x50002055UL,0x00800205UL,0x0002A0E0UL);ins(p.shader.words+20,0x0140B6D0UL,0x300026DBUL,0x00700205UL,0x000000A0UL);
     ins(p.shader.words+24,0x82020530UL,0x302036DBUL,0x0070A005UL,0x00000460UL);ins(p.shader.words+28,0x01C00530UL,0x301C0053UL,0x00F20105UL,0x000D1820UL);
     p.stages.nkc=1;p.stages.kc_reg[0]=0x20;p.stages.kc[0][0]=fb(0.8f);p.stages.kc[0][1]=fb(0.0f);p.stages.kc[0][2]=fb(0.6f);p.stages.kc[0][3]=fb(0.0f);}
    else{p.shader.count=f=='K'?8:4;
     ins(p.shader.words,0x51C00530UL,0x50000055UL,0x0012C105UL,0x00020460UL);ins(p.shader.words+4,0x51C00530UL,0x50000055UL,0x0022C205UL,0x00020460UL);
     ins(p.shader.words+8,0x51C00530UL,0x50200055UL,0x0042C305UL,0x00020460UL);
     if(f=='K')for(k=3;k<7;k++)ins(p.shader.words+4*k,0x01C00530UL,0x301C0053UL,0x00F04005UL,0x000D00A0UL);
     ins(p.shader.words+(f=='K'?28:12),0x01C00530UL,0x301C0053UL,0x00F20105UL,0x000D1820UL);}
    p.stages.ps=1;p.stages.h90=0x1800EUL;p.stages.h91=3;p.stages.h93=3;p.stages.h95=f=='J'?4:0x40;p.stages.ntau=2;p.stages.tau[0]=0x301001B0UL;p.stages.tau[1]=0x311111B1UL;
    /* v1.9 (.870, REVIEW_868B 79a): one change each from J / L (the words in vx_d3d_ps.inc's ps_pack layout; MOV is MAD by the inline 1 plus 0).
     * R: J's three DP3s into r2 (as L writes them), then MOV T1.xyz, r2 (the ALU reads the DP3 results back), then MOV oC0, r1: +X red.
     * S: L with MOV r1.xyz, t0_bx2 first and the DP3s from r1: -X green. T: L without _bx2 on the texel, the texture 0000FF (N = 0 0 1 read
     * plain): -X green. */
    if(letter=='R'){p.shader.count=5;
     ins(p.shader.words,0x51C00530UL,0x50000055UL,0x0012C105UL,0x000200A0UL);ins(p.shader.words+4,0x51C00530UL,0x50000055UL,0x0022C205UL,0x000200A0UL);
     ins(p.shader.words+8,0x51C00530UL,0x50200055UL,0x0042C305UL,0x000200A0UL);ins(p.shader.words+12,0x01C00530UL,0x301C0053UL,0x00700205UL,0x000D0460UL);
     ins(p.shader.words+16,0x01C00530UL,0x301C0053UL,0x00F20105UL,0x000D1820UL);p.stages.h95=8;
     what="(v1.9, .870, REVIEW_868B 79a R) J with the DP3s into r2 and MOV T1.xyz, r2 (the DP3 results read back in the ALU) before the cube TEXLD, 01/95 = 8: +X red everywhere";}
    else if(letter=='S'){uint32_t w[36];memcpy(w,p.shader.words,32*4);p.shader.count=9;
     ins(p.shader.words,0x01C00530UL,0x351C0053UL,0x00700005UL,0x000D0060UL);
     ins(p.shader.words+4,0x01C00530UL,0x50001055UL,0x0012C105UL,0x000200A0UL);ins(p.shader.words+8,0x01C00530UL,0x50001055UL,0x0022C205UL,0x000200A0UL);
     ins(p.shader.words+12,0x01C00530UL,0x50201055UL,0x0042C305UL,0x000200A0UL);
     for(k=3;k<8;k++)ins(p.shader.words+4*(k+1),w[4*k],w[4*k+1],w[4*k+2],w[4*k+3]);p.stages.h95=0x80;
     what="(v1.9, .870, REVIEW_868B 79a S) L with MOV r1.xyz, t0_bx2 first and the DP3s from r1, 01/95 = 80: -X green everywhere";}
    else if(letter=='T'){p.tex.surface.offset=nblue_off;p.shader.words[0]=0x01C00530UL;p.shader.words[4]=0x01C00530UL;p.shader.words[8]=0x01C00530UL;
     what="(v1.9, .870, REVIEW_868B 79a T) L without _bx2 on the texel (the texture 0000FF: N = 0 0 1 plain): -X green everywhere";}
    else if(letter=='U'){ /* v2.1 (.873, REVIEW_871C 84b): VIA's own texm3x3spec program (XP's T03, 13 instructions) on L's packet: the texel copied to
     * r12, _bx2 as MAD x2 with c22.y = -0.5, temporaries r12-r14 only, R = 2 (N.E) / (N.N) N - E written to slot 0 and read by unit 1 from slot 0;
     * c0 at our constant slot 20h (words 8 B and 11 C), c22 loaded at slot 16h as VIA does */
     static const DWORD t3[52]={0x01C00530,0x301C0053,0x00F00005,0x000D0C20, 0x00962490,0x30140924,0x00F00C05,0x00002C60, 0x00962490,0x30140924,0x00F00C05,0x00002CA0,
      0x01C00530,0x4000D054,0x0012C105,0x00020C60, 0x01C00530,0x4020E054,0x0022C205,0x00020C60, 0x00962490,0x30140924,0x00F00C05,0x00002C20,
      0x01C00530,0x3000C053,0x0042C305,0x00020C60, 0x01C00530,0x3000D053,0x00100D05,0x00020C20, 0x01C00530,0x300A0053,0x00200D05,0x00020C20,
      0x01C00530,0x001C0053,0x00100C00,0x04060C20, 0x0140B6D0,0x0000C249,0x00100C00,0x00002C20, 0x00A00538,0x3020C000,0x00F20D05,0x00000420,
      0x01C00530,0x301C0053,0x00F20005,0x000D0820};int q;
     p.shader.count=13;for(q=0;q<52;q++)p.shader.words[q]=t3[q];
     p.stages.nkc=2;p.stages.kc_reg[0]=0x20;p.stages.kc[0][0]=fb(0.8f);p.stages.kc[0][1]=fb(0.0f);p.stages.kc[0][2]=fb(0.6f);p.stages.kc[0][3]=fb(0.0f);
     p.stages.kc_reg[1]=0x16;p.stages.kc[1][0]=0x3EA2F984UL;p.stages.kc[1][1]=0xBF000000UL;p.stages.kc[1][2]=0x3EE8BA2EUL;p.stages.kc[1][3]=0;
     p.stages.h90=0x1800EUL;p.stages.h91=1;p.stages.h93=3;p.stages.h95=0x800UL;p.stages.tau[0]=0x201001B0UL;p.stages.tau[1]=0x311001B1UL;
     want_all=0x00FF00UL;what="(v2.1, .873, REVIEW_871C 84b U) VIA's texm3x3spec words (XP T03) on L's packet, c0 at 20h, c22 at 16h, unit 1 from slot 0: -X green everywhere";}}
   break;
  default:return 0;}
 if(ov90){p.stages.h90=ov90;what=letter=='O'?"(v1.8, .868, 77b) L with 01/90 = 1800F alone (slot 0 marked read): -X green":letter=='P'?"(v1.8, .868, 77b) N with 01/90 = 1800E (as L): -X green":"(v1.8, .868, 77b) M with 01/90 = 1800F: +Z magenta (may hang: after F)";}
 say("\n%c  %s\n",letter,what);
 if(!ioctl3(VX_IOCTL_3DN_INFO,0,0,&info,sizeof(info))||!info.ready){static const DWORD code[3]={0x450,0x451,0x452};int q;say("   the engine is not ready");
  for(q=0;q<3;q++){DWORD in[2],o[8],got=0;int j;in[0]=0xBC;in[1]=code[q];memset(o,0,sizeof(o));DeviceIoControl(vxd,0x85500022UL,in,8,o,32,&got,0);say("; BC %lX:",code[q]);for(j=2;j<8;j++)say(" %lX",o[j]);}
  say(" (v1.7, 75c: 450 owners gone, lifts, failed, -, given up now, benched me; 451 the guard; 452 the give-up's owner, owner gone, running, mapped, ms since, my handle)\n");return 0;}
 p.generation=info.generation;
 r0=clear();
 r1=submit(&p);
 say("   clear %lu, draw %lu (0 = drawn; anything else: refused by the VxD)\n",r0,r1);
 Sleep(50);
 if(!read_rt(img)){say("   the render target could not be read\n");return 0;}
 {static const int sx[6]={6,20,32,44,56,10},sy[6]={6,6,6,6,6,40};int k;say("   pixels (x, y):");for(k=0;k<6;k++)say(" (%d,%d) %06lX",sx[k],sy[k],img[sy[k]*64+sx[k]]);say("\n");}
 if(letter=='P'){DWORD in[2],o[8],got=0;in[0]=0xBC;in[1]=0x4760003UL;memset(o,0,sizeof(o));DeviceIoControl(vxd,0x85500022UL,in,8,o,32,&got,0);say("   the VxD's slot-rule refusals so far (BC 4760003 word 5): %lu\n",o[5]);} /* .872 (review of .872 #4): the counter read */
 if(letter=='P'){const int ok=r1==VX3DN_BAD_PACKET; /* (review of .871 #2: a lost or busy answer is not a refusal) */say(ok?"   -> REFUSED by the VxD, as expected (v2.0, .871, CRITIQUE_R9_868_B R9-25: slot 0 read in the ALU without 01/90 bit 0 hangs the engine)\n":"   -> DRAWN: the VxD should have refused it (R9-25)\n");return ok;} /* v2.0 (.871) */
 if(r1){say("   -> NOT drawn\n");return 0;}
 for(y=0;y<64;y++)for(x=0;x<64;x++){DWORD c=img[y*64+x],want;
  if(!inside(x,y))continue;
  if(f=='D'){double gx=(x-2)/60.0,gy=(y-2)/60.0;int er=(int)((1-gx-gy)*255),eg=(int)(gx*255),eb=(int)(gy*255);
   if(x>=14&&x<=18)continue;
   if(x<14)want=0x202020UL;else{if(er<0)er=0;want=((DWORD)er<<16)|((DWORD)eg<<8)|(DWORD)eb;}
   if(near_rgb(c,want,28))good++;else{bad++;if(shown<4){say("   (%d,%d) %06lX, want %06lX\n",x,y,c,want);shown++;}}}
  else if(want_all!=0xFFFFFFFFUL){want=want_all;if(near_rgb(c,want,24))good++;else{bad++;if(shown<4){say("   (%d,%d) %06lX, want %06lX\n",x,y,c,want);shown++;}}}
  else{double s=(x+0.5-32.0)/30.0,t=(y+0.5-32.0)/150.0,r=0.6,as,at;int fc;if(flip)s=-s;as=s<0?-s:s;at=t<0?-t:t;
   if(wide_n){const double ne=s*hE[0]+t*hE[1]+0.6*hE[2],nn2=0.5*(s*s+t*t+0.36),vx3=ne*s-nn2*hE[0],vy3=ne*t-nn2*hE[1],vz3=ne*0.6-nn2*hE[2],ax=vx3<0?-vx3:vx3,ay=vy3<0?-vy3:vy3,az=vz3<0?-vz3:vz3; /* H: the face of (N.E) N - (N.N / 2) E */
    if(ax-az<0.04&&az-ax<0.04)continue;if(ax-ay<0.04&&ay-ax<0.04)continue;if(ay-az<0.04&&az-ay<0.04)continue;
    fc=ax>=ay&&ax>=az?(vx3>=0?0:1):ay>=az?(vy3>=0?2:3):(vz3>=0?4:5);}
   else{if(as>0.57&&as<0.63)continue; /* (the edges between faces not judged) */
   fc=as>=r&&as>=at?(s>=0?0:1):at>=r?(t>=0?2:3):4;}want=fcol[fc];
   if(near_rgb(c,want,24))good++;else{bad++;if(shown<4){say("   (%d,%d) %06lX, want %06lX (%s)\n",x,y,c,want,fname[fc]);shown++;}}}}
 say("   inside: %d as expected, %d not\n",good,bad);
 {int pass=good>200&&bad*20<good;say(pass?"   -> AS EXPECTED\n":"   -> NOT as expected\n");return pass;}
}
int main(int argc,char **argv) {
 char path[MAX_PATH],*s;static char fu[64];const char *forms=argc>1?argv[1]:"ABCDEGHIJKLN";int k,fails=0,ran=0;static char good[26];const int app=argc>2&&!lstrcmpiA(argv[2],"/a"); /* v1.9 (.870, REVIEW_868B 79b): a letter that may hang runs in a process of its own (/a: appended to the log): its hang closes its owner, and the next process starts after the lift */DWORD in=0x75,o[8],got=0;
 for(k=0;forms[k]&&k<63;k++)fu[k]=(char)(forms[k]>='a'&&forms[k]<='z'?forms[k]-32:forms[k]);fu[k]=0;forms=fu; /* v1.5 (REVIEW_861_FRESH 66i): the letters upper-cased once (the NOT lines test them so) */
 GetModuleFileNameA(0,path,sizeof(path));s=strrchr(path,'\\');if(s)strcpy(s+1,"VXPSQ.LOG");lf=fopen(path,app?"a":"w");
 say("VXPSQ v2.1 (driver .872): U, W: VIA's own spec and 3DMark vspec words from XP (REVIEW_871C); v2.0 (driver .871): P must come back refused by the VxD (R9-25); v1.9: pixel-program probes (R / S / T: spec's DP3 results read back, the texel copied first, no _bx2; a letter that may hang in a process of its own; O / P / Q: 01/90 bit 0 split from N's source; vspec as sent, M, last; spec with an interpolated N, N; a cube TEXLD from ALU-written coordinates, texm3x3's DP3s, texkill, texm3x3 on four interpolated sets, texm3x3spec's halves, the driver's own two-unit texm3x3 packets), %s\n",forms);
 vxd=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);
 if(vxd==INVALID_HANDLE_VALUE){say("FAILED: the VxD is not open\n");if(lf)fclose(lf);return 99;}
 memset(o,0,sizeof(o));DeviceIoControl(vxd,0x85500022UL,&in,4,o,32,&got,0);say("the VxD's build: .%lu; the device 1106:%04lX\n",o[1],o[2]&0xFFFF);
 if(!ioctl3(VX_IOCTL_3DN_INFO,0,0,&info,sizeof(info))){say("FAILED: no native 3D endpoint\n");if(lf)fclose(lf);return 99;}
 {DWORD t0=GetTickCount();while(!info.ready&&GetTickCount()-t0<8000UL){Sleep(250);if(!ioctl3(VX_IOCTL_3DN_INFO,0,0,&info,sizeof(info)))break;} /* v1.9 (79b): a hang of the letter before this process closed its owner: its lift comes at a query after the delay */
  if(app)say("\n(a process of its own: %s; the engine %s after %lu ms)\n",forms,info.ready?"ready":"still NOT ready",GetTickCount()-t0);}
 if(!setup()){say("RESULT: NOT TESTED\n");if(lf)fclose(lf);return 99;}
 for(k=0;forms[k];k++){int f=forms[k]>='a'&&forms[k]<='z'?forms[k]-32:forms[k];if(f>='A'&&f<='X'){good[f-'A']=(char)form(f);ran++;if(!good[f-'A'])fails++;}}
 say("\nSUMMARY:");for(k=0;forms[k];k++){int f=forms[k]>='a'&&forms[k]<='z'?forms[k]-32:forms[k];if(f>='A'&&f<='X')say(" %c %s;",f,good[f-'A']?"as expected":"NOT");}say("\n");
 if(good[0]&&good[1])say("B: the ALU's coordinates feed a cube lookup: texm3x3tex / spec / vspec can end in it\n");
 if(good[0]&&good[2])say("C: three DP3s into one slot's x y z, then the cube lookup: texm3x3's shape works\n");
 if(good[3])say("D: texkill works on this chip in VXPSP M's form\n");
 if(good[0]&&good[4])say("E: four interpolated coordinate sets of three (the wide vertex form) feed texm3x3's DP3s and the cube lookup: texm3x3pad / texm3x3tex can be drawn\n");
 if(good[0]&&good[5])say("F: four-float sets carry their w (texm3x3vspec's eye vector) through the wide vertex form: vspec can be drawn on this chip\n");
 if(good[0]&&good[4]&&good[6])say("G: a TEXLD may start after the seventh instruction (01/95 = 40)\n");
 if(good[0]&&good[4]&&!good[6]&&strchr(forms,'G'))say("G NOT: E's TEXLD moved after the seventh instruction fails: texm3x3spec's 01/95 = 40 is the limit\n");
 if(good[0]&&good[7])say("H: texm3x3spec's eight instructions draw the reflection: spec's words are right (if VXDX8 PS's texm3x3spec case still draws nothing, the fault is in the driver's set-up)\n");
 if(strchr(forms,'J')&&good[9]&&strchr(forms,'K'))say(good[10]?"K: with the driver's two TAU words the cube read after the seventh instruction (01/95 = 40) works\n":"K NOT, J right: with two TAU words a cube read after the seventh instruction fails (01/95 = 40): spec needs its added instructions before the DP3s, or a shorter form\n");
 if(strchr(forms,'O'))say(good[14]?"O: L draws with 01/90 bit 0 set: the driver's spec / vspec set-up misses that bit (a one-bit fix)\n":"O NOT: 01/90 bit 0 alone does not make L draw\n");
 if(strchr(forms,'P'))say(good[15]?"P: refused by the VxD (R9-25): a slot read without its 01/90 bit no longer reaches the engine\n":"P NOT: the VxD did not refuse it (drawn, or the engine was lost: see P's draw code)\n"); /* v2.0 (review of .871 #3) */
 if(strchr(forms,'R'))say(good[17]?"R: DP3 results read back in the ALU feed the cube TEXLD: spec's added math is not the fault by itself\n":"R NOT: DP3 results with a TAU texel source cannot be read back in the ALU: spec has to be built another way\n");
 if(strchr(forms,'S'))say(good[18]?"S: the texel copied to r1 first makes spec draw: that is spec's compile fix\n":"S NOT: copying the texel first does not help\n");
 if(strchr(forms,'T'))say(good[19]?"T: spec draws without _bx2 on the texel: the bias on the TAU texel is the fault\n":"T NOT: _bx2 is not the fault\n");
 if(strchr(forms,'Q'))say(good[16]?"Q: vspec as sent draws with 01/90 bit 0 set\n":"Q NOT: vspec as sent with bit 0 still draws nothing\n");
 if(strchr(forms,'N')&&strchr(forms,'L'))say(good[13]&&!good[11]?"N right, L not: N changed B's source and 01/90 bit 0 (O and P split them)\n":good[13]?"N and L right\n":!good[11]?"N NOT, L NOT: E's slot or spec's added words in the two-TAU form, not N's source\n":"N NOT, L right\n");
 if(strchr(forms,'M'))say(good[12]?"M: vspec as the driver sends it draws right without a hang\n":"M NOT: vspec as sent draws wrong (if the engine hung, VXHANG says so)\n");
 if(strchr(forms,'L')&&good[9])say(good[11]?"L: the driver's spec packet draws the reflection here: the fault is in what VXDX8's draw sends besides these words (the constant's value, the rows, the units)\n":good[10]?"L NOT, K right: spec's own words fail in the two-TAU form (H used one): N from the TAU-loaded texel (_bx2 on B) or E's slot\n":"L NOT\n");
 if(good[0]&&good[6]&&!good[7]&&strchr(forms,'H'))say("H NOT with G right: one of spec's four added instructions is the fault (DP3 r2.w, DP3_d2, MUL by .www, MAD into the slot from -r3)\n");
 if(good[0]&&good[7]&&!good[8]&&strchr(forms,'I'))say("I NOT with H right: a middle value past 1 (N.E = 1.4) is held to 1 by the engine: spec needs N.E scaled first\n");
 if(!good[0]&&ran&&strchr(forms,'A'))say("A (the control) failed: B and C say nothing yet\n"); /* v2.0 (REVIEW_870A 81f): only when A ran in this process */
 for(k=0;k<6;k++)if(face[k])IDirectDrawSurface7_Release(face[k]);
 if(cube)IDirectDrawSurface7_Release(cube);if(plain)IDirectDrawSurface7_Release(plain);if(nmap)IDirectDrawSurface7_Release(nmap);if(nblue)IDirectDrawSurface7_Release(nblue);if(rt)IDirectDrawSurface7_Release(rt);if(dd)IDirectDraw7_Release(dd);
 CloseHandle(vxd);if(lf)fclose(lf);return ran?fails:99;
}
