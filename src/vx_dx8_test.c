/* VXDX8 v2.51 (driver .888, CRITIQUE_R15B_888 R10-292): case 14 gains sub r0, v0, c0_bx2 and c1_bx2 (a _bx2 constant negated by sub).
 * VXDX8 v2.50 (driver .885): case 14's four-stage WRAP0 draw judged by its picture against three stages (R10-196 finished: the wide form carries
 * slots A-D's wrap); the four-stage cases run with the DirectX 8 interface off too (DirectX 7 offers four stages). VXDX8 v2.49 (driver .884): case 14's four-stage cases (t_ff4, t_ff4m) in every run, not only VXDX8 PS. VXDX8 v2.48 (driver .883): case 14 gains four MODULATE stages in one pass against three and a blended pass (R10-188), and WRAP0 on a four-stage draw (R10-196); the four-stage case judged where four stages are offered. VXDX8 v2.47 (driver .878): case 14's vspec once more from untransformed XYZ | DIFFUSE | TEX4 of 2 / 4 / 4 / 4 floats (3DMark 2001's ocean under the driver's T&L, OCEAN_877 92d). VXDX8 v2.46 (driver .877): the wide-packet line shows TAU words 2-3 and units 2-3 (REVIEW_877A 3). VXDX8 v2.45 (driver .875): case 14's spec and vspec expected drawn, -X green and +Z magenta (REVIEW_874B 87a.2). VXDX8 v2.44 (driver .868): the cell clearing ends with the pixel-shader cases; the four-float flag gone (REVIEW_866A 74b, 74d). VXDX8 v2.43 (driver .867): give-ups printed where they happen, the range probe's answers gray when kept, spec / vspec expected left out (REVIEW_866B 75a, 75b, 75d). VXDX8 v2.42 (driver .866): the PS cells cleared before each draw, the context's losses printed where they happen, the 66a cases before the four-stage case, the engine's range between instructions (REVIEW_865B 71c, 71d). VXDX8 v2.41 (driver .865): PSGEN with t3, texcoord, texkill, r0.a and a 3-step tolerance (REVIEW_864A 69e). VXDX8 v2.40 (driver .864): PSGEN, the pixel shader generator's drawable forms (REVIEW_860E 66d). VXDX8 v2.39 (driver .862): a pixel shader set again reloads its def constants (REVIEW_861_FRESH 66a). VXDX8 v2.38 (driver .861): the bump formats run before and after the texm3x3 cases, each texm3x3 and bump case followed by the driver's
 * line (left out, packets, the last failure and its opcode, the vertex source): REVIEW_859B 60c. VXDX8 v2.37 (driver .860): the vspec case reads four-float sets from QueryPhases 1084 (it read 922, the T&L's: REVIEW_859A 59a); PS
 * gains a fixed-function case with four textures on four active stages (59b a). VXDX8 v2.36 (driver .859): the texm3x3 cases' cube by UpdateTexture (a system-memory cube into a video-memory one, case 17's proven path),
 * each case followed by the driver's word on it (the last texture it could not sample, the last wide packet: QueryPhases 1026-1029,
 * 1047-1082); 21c's fairness check gone (REVIEW_858A 57d: the starved thread spends no time in the driver), its timing line kept.
 * VXDX8 v2.35 (driver .858): four texm3x3 cases in PS; 21c's loop timed. VXDX8 v2.34 (driver .856): 21c's second thread made with a thread id pointer (Windows 98 refused it without one: 21c never ran two threads). VXDX8 v2.33 (driver .854): 21c logs where the other thread waits (REVIEW_852C 45c); PS gains four probes (45b). VXDX8 v2.32 (driver .852): TEXCHURN no longer counts as TEX (850C 40e: it checked for DXT Blts it never made); 21c pumps the
 * window's messages between its draws (40f); PS gains two _bx2-constant cases (40c: a constant read both ways, -c1_bx2). VXDX8 v2.31 (driver .850): 21c's two threads at normal priority, each yielding after a call (T849 30b: the idle-priority thread never ran);
 * case 23 texture churn (VXDX8 TEXCHURN alone, 60 s; REVIEW_849F 33d); PS case 14 gains seven dp3 / _bx2 cases (REVIEW_849A 28c) and loses the three ps.1.2 cases (parked, 28b). VXDX8 v2.30 (driver .849): 21a-21c (PSIZE, managed textures evicted, two threads); 20d only with hardware vertex processing. VXDX8 v2.29 (driver .848): 20a-20e, the build's checks (COLORWRITEENABLE and ZENABLE as all-ones, a 6x6 DXT1 texture, the T&L's held diffuse, the specular alpha with vertex fog off). VXDX8 v2.28 (driver .847): texkill as a valid program ("texkill t0; mov r0, v0"). VXDX8 v2.27 (driver .846): PS sets its constants before the shader (a def value is what the program draws with); a texkill refusal where QueryPhases 919 says the chip takes form M is WRONG. VXDX8 v2.26 (driver .844): MANAGED, more managed textures than video memory, drawn in turn (GTA3's walls left out).
 * VXDX8 v2.23 (driver .842): PS: a nine-instruction program with seven constants (vx_ps_cases.h) and texbeml with c3 (the slot it shared).
 * VXDX8 v2.20 (driver .838): the full run's counter checks not made by the single-test modes (WRAP, CULLHW, GIVEUP: 3 false WRONG); CULLHW ON; the cull switch put back as found. VXDX8 v2.19b (driver .837B): a review's fixes (GIVEUP checks the give-up was taken and fails on non-D3D_OK answers; WRAP without a wrap is INCOMPLETE; CULLHW's sense line; CULLHW OFF). VXDX8 v2.19 (driver .837): CULLHW, the engine's back-face cull A/B. VXDX8 v2.18 (driver .837): WRAP, the ring's wraps under a fill-heavy load (B2/G7). VXDX8 v2.17 (driver .837): GIVEUP, a DirectX 8 device through a give-up (A2). VXDX8 v2.16 (driver .836B): texkill left out. VXDX8 v2.15 (driver .836): PS texcoord t1, texkill t1 and 3DMark's ocean shader (seven cells). VXDX8 v2.16 (driver .836B): texkill left out (one cell; .836's four hung the VX900). VXDX8 v2.14 (driver .835): 19s also on the software device (Direct3D 8's own vertex processing), compared with the driver's. VXDX8 v2.13 (driver .833): PS cases newer than the offered version not run (T832: dp4 and cmp, ps.1.2, refused by Direct3D). VXDX8 v2.12 (driver .832): VS 19p prints the HAL's left-out reasons when wrong; 19q, the same with unit 2 on set 1. VXDX8 v2.11 (driver .831): VS 19p, three texture sets through a vertex and a pixel shader (moved from PS: Direct3D refused its TEX3
 * vertex on T830, the driver offering two sets).
 * VXDX8 v2.10 (driver .830): VS (T829 on all three boards: the driver's pictures matched Direct3D 8's own case for case; three cases were the
 * tester's: 19c read two constants in one instruction and 19d used def, both refused by Direct3D 8; 19g's colours were at vertices 0-3, read at 32-35): 19o (a viewport set in the same frame), INCOMPLETE (not PASSED) when the driver's vertex shaders are not offered.
 * VXDX8 v2.9 (driver .829): VS, Direct3D 8 vertex shaders (vs.1.1) run by the driver against Direct3D 8's own (t_vs).
 * VXDX8 v2.8 (driver .826): PS also reads the five signed (bump) formats through a pixel shader (Q8W8V8U8, V16U16, A2W10V10U10 new in .826).
 * VXDX8 v2.7 (driver .824): 18 CreateStateBlock (the driver's CREATE count of v2.5 removed with its code).
 * VXDX8 v1.9 (driver .803; board, .802): no failure for 0 TEXBLT (Direct3D 8 loads these textures by Blt); the default-pool cases are
 * filled by UpdateTexture from a system-memory texture (LockRect on a default-pool texture is refused by Direct3D 8 itself).
 * VXDX8 v1.8 (driver .801B; review of .801): INCOMPLETE ends with a failing exit code; the chains taken by their level 1's place are printed.
 * VXDX8 v1.7 (driver .801; outside review of E792, V1-V3): a TEX run with the interface on no longer reports "the DirectX 8 DDI is off";
 * the texture-load counters are checked (a load that failed, no load at all, no DXT lower level written where the sampler reads it); a run
 * whose counters cannot be read at the end is INCOMPLETE, not PASSED; ValidateDevice is called between binding a texture and drawing
 * with it; the new texture words (QueryPhases 472-479) and whether DestroySurface found its textures are printed.
 * VXDX8 v1.6 (driver .792): VXDX8 TEX: the texture formats alone (board, E791, 3DMark 2001 with the DirectX 8 interface on: some textures
 * wrong at a distance and right close up, some wholly wrong, while v1.5's one 32-bit texture passed). For X8R8G8B8, A8R8G8B8, R5G6B5,
 * A1R5G5B5, A4R4G4B4, DXT1, DXT3 and DXT5 a managed 64x64 texture whose every mip level is one colour of its own, drawn so that levels
 * 0 to 4 are each read; R5G6B5 and DXT1 again at 256x256 (levels 3 to 6) and from the default pool. Run with the interface off (the
 * reference) and on.
 * VXDX8 v1.5 (driver .791B): test 9 had a SKIP in its declaration, which Direct3D 8 allows in no fixed-function declaration (it refused the
 * shader before the driver was asked, with either vertex processing): the declaration is now the colour first, then the position, with
 * no gap, which is what that test is for (a stream whose elements are not in FVF order).
 * VXDX8 v1.4 (driver .790): after the texture test and at the end, the HAL's last events (texture surfaces announced or refused) and its
 * count of primitives left out with the reason.
 * VXDX8 v1.3 (driver .789): the texture loads (TEXBLT, QueryPhases 488-495) at the end of the log.
 * VXDX8 v1.2 (driver .786): the vertex source the driver last saw (QueryPhases 472-487) at the end of the log.
 * VXDX8 v1.1 (driver .784B): a line in the log before every Direct3D 8 call group ("at: ..."), so a run that stops shows the call it stopped in.
 * VXDX8 v1.0: the DirectX 8 driver interface (vx_d3d_dx8.inc), every path of it, with the pixels checked. Run it with the DirectX 8 DDI
 * off and on (VXREG DX8 OFF / VXREG DX8 ON): with it off Direct3D 8 translates everything to DirectX 7 tokens itself, so the same picture
 * both ways is the proof, and the HAL's counters (VX_D3D_QueryPhases words 561-600; .768: the patch's 526-565 were taken by .762-.767) show which of the layer's paths ran.
 *
 * It opens a 256x256 window and draws one coloured square per case into an 8x8 grid, twice: with hardware vertex processing (the
 * driver's T&L: buffers by handle, DRAWPRIMITIVE / DRAWINDEXEDPRIMITIVE) and with software vertex processing (Direct3D 8's own transform:
 * DRAWPRIMITIVE2 / DRAWINDEXEDPRIMITIVE2 byte offsets and CLIPPEDTRIANGLEFAN). Each square's centre is read back from the back buffer.
 *  1 DrawPrimitive from a vertex buffer: list, strip, fan              2 DrawIndexedPrimitive, 16-bit indices, a base vertex
 *  3 32-bit indices                                                    4 32-bit indices over 70004 vertices (gathered a primitive at a time)
 *  5 70000 triangles in one call (drawn in pieces)                     6 points, a line list, a line strip
 *  7 DrawPrimitiveUP, DrawIndexedPrimitiveUP                           8 a declaration over two streams, drawn plain and indexed
 *  9 a declaration with the colour first and a skip                   10 mip filter NONE / POINT / LINEAR (DirectX 8's filter values)
 * 11 MultiplyTransform                                                12 a square that leaves the screen (clipped)
 * 13 buffers made and destroyed by the hundred                       14 a cube map of render-target faces
 * 15 a state block's stream and shader                                16 a mip chain in a fragmented heap (v2.4)
 * 17 a cube map loaded by UpdateTexture (v2.4b)                    18 CreateStateBlock(ALL) applied (v2.5)
 * No Direct3D 8 headers are needed: the interfaces are called through their vtables (d3d8.h's order). Log: VXDX8.LOG beside the program.
 * Copyright (c) 2026 360ALASKA. MIT; see LICENSE. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

typedef unsigned long U32;
#define VT(o,i) (((void**)(*(void***)(o)))[i])
typedef HRESULT (__stdcall *F0)(void*);
typedef HRESULT (__stdcall *F1)(void*,U32);
typedef HRESULT (__stdcall *F2)(void*,U32,U32);
typedef HRESULT (__stdcall *F2P)(void*,U32,void*);
typedef HRESULT (__stdcall *F3)(void*,U32,U32,U32);
typedef HRESULT (__stdcall *F3P)(void*,U32,U32,void*);
enum {D3D_REL=2,D3D_MODE=8,D3D_FMTCHECK=10,D3D_CAPS=13,D3D_CREATEDEV=15};
enum {DEV_PRESENT=15,DEV_BACKBUF=16,DEV_CREATETEX=20,DEV_CREATEVB=23,DEV_CREATEIB=24,DEV_BEGIN=34,DEV_END=35,DEV_CLEAR=36,DEV_SETTRANSFORM=37,
      DEV_MULTRANSFORM=39,DEV_SETRS=50,DEV_SETTEX=61,DEV_SETTSS=63,DEV_DRAW=70,DEV_DRAWIX=71,DEV_DRAWUP=72,DEV_DRAWIXUP=73,DEV_CREATEVS=75,
      DEV_SETVS=76,DEV_DELVS=78,DEV_SETSTREAM=83,DEV_SETINDICES=85};
enum {DEV_UPDATETEX=29};enum {DEV_CREATECUBE=22,DEV_SETRT=31,DEV_GETRT=32,DEV_GETDS=33,DEV_BEGINSB=52,DEV_ENDSB=53,DEV_APPLYSB=54,DEV_DELSB=56,CUBE_SURF=15}; /* v2.3 */
enum {BUF_LOCK=11,BUF_UNLOCK=12,TEX_LOCK=16,TEX_UNLOCK=17,SURF_LOCK=9,SURF_UNLOCK=10};
typedef struct {U32 w,h,refresh,format;} MODE;
typedef struct {U32 bw,bh,bfmt,bcount,ms,swap;HWND wnd;U32 windowed,autoz,zfmt,flags,rate,interval;} PP;
typedef struct {long pitch;void *bits;} LR;
typedef struct {float x,y,z;U32 c;} V;
typedef struct {float x,y,z;U32 c;float u,v;} VTX;

static FILE *logf;static void *d3d,*dev;static U32 bbfmt,caps[64];static int fails,skipped,cell_n,px,py,dx8_hal,sw,incomplete;static float cx0,cy0,cx1,cy1;
static void say(const char *f,...) {static char b[2048];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);fputs(b,stdout);if(logf){fputs(b,logf);fflush(logf);}}
#define NX(x) ((float)(x)/128.0f-1.0f)
#define NY(y) (1.0f-(float)(y)/128.0f)
#define BG 0x00000040UL
static void rs(U32 s,U32 v) {((F2)VT(dev,DEV_SETRS))(dev,s,v);}
static void tss(U32 st,U32 s,U32 v) {((F3)VT(dev,DEV_SETTSS))(dev,st,s,v);}
static void begin(void) {((F0)VT(dev,DEV_BEGIN))(dev);}
static void end(void) {((F0)VT(dev,DEV_END))(dev);}
static HRESULT draw(U32 t,U32 start,U32 n) {return ((F3)VT(dev,DEV_DRAW))(dev,t,start,n);}
static HRESULT drawix(U32 t,U32 mn,U32 nv,U32 si,U32 n) {return ((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32))VT(dev,DEV_DRAWIX))(dev,t,mn,nv,si,n);}
static void stream(U32 s,void *vb,U32 stride) {((F3)VT(dev,DEV_SETSTREAM))(dev,s,(U32)vb,stride);}
static void indices(void *ib,U32 base) {((F2)VT(dev,DEV_SETINDICES))(dev,(U32)ib,base);}
static void shader(U32 h) {((F1)VT(dev,DEV_SETVS))(dev,h);}
static void rel(void *o) {if(o)((F0)VT(o,D3D_REL))(o);}
/* pool: 0 default (the driver's memory when it allocates buffers), 1 managed, 2 system memory */
static void at(const char *w) {say("  at: %s\n",w);}
static DWORD (WINAPI *qev)(DWORD*,DWORD);static DWORD (WINAPI *qst)(void*);static DWORD (WINAPI *vsq)(DWORD); /* v2.12: VX_D3D_VsQuad */
/* the HAL's event ring (callback, result, reason, three details) and its left-out count */
static void hal_dump(const char *when) {DWORD e[1+16*6],k,n;struct {DWORD cb,version,enabled,creates,dp2,legacy,rs,last_cb,last_hr,last_op,last_off,packets,dropped,drop_why,lost_why,lost_value,lost_count,build,batched,recovered,drop_state[8];} st;
 memset(&st,0,sizeof(st));st.cb=sizeof(st);
 if(qst&&qst(&st))say("  HAL %s: primitives left out %lu (reason bits %08lX; states %08lX %08lX %08lX %08lX), last result %08lX at opcode %lu, context lost %lu (why %lX)\n",when,(U32)st.dropped,(U32)st.drop_why,(U32)st.drop_state[0],(U32)st.drop_state[1],(U32)st.drop_state[2],(U32)st.drop_state[3],(U32)st.last_hr,(U32)st.last_op,(U32)st.lost_count,(U32)st.lost_why);
 n=qev?qev(e,1+16*6):0;if(n<1)return;say("  HAL events (%lu in all; the last %lu: callback result reason a b c):\n",(U32)e[0],(U32)((n-1)/6));
 for(k=0;k+6<=n-1;k+=6)say("    %lu %08lX %lX %08lX %08lX %08lX\n",(U32)e[1+k],(U32)e[2+k],(U32)e[3+k],(U32)e[4+k],(U32)e[5+k],(U32)e[6+k]);}
static void *mkvb(U32 bytes,U32 fvf,U32 pool) {void *vb=0;HRESULT hr;at("CreateVertexBuffer");hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev,DEV_CREATEVB))(dev,bytes,8 /* WRITEONLY */,fvf,pool,&vb);
 if(hr||!vb){say("  CreateVertexBuffer(%lu bytes, pool %lu): %08lX\n",bytes,pool,(U32)hr);return 0;}return vb;}
static void *mkib(U32 bytes,U32 fmt) {void *ib=0;HRESULT hr;at("CreateIndexBuffer");hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev,DEV_CREATEIB))(dev,bytes,8,fmt,0,&ib);
 if(hr||!ib){say("  CreateIndexBuffer(%lu bytes, format %lu): %08lX\n",bytes,fmt,(U32)hr);return 0;}return ib;}
static void *lock(void *b) {unsigned char *p=0;at("Lock");if(((HRESULT(__stdcall*)(void*,U32,U32,unsigned char**,U32))VT(b,BUF_LOCK))(b,0,0,&p,0))return 0;return p;}
static void unlock(void *b) {at("Unlock");((F0)VT(b,BUF_UNLOCK))(b);at("unlocked");}
/* the back buffer's pixel as X8R8G8B8 (R5G6B5 widened); 0xFFFFFFFF when the lock fails */
static U32 bb_pixel(int x,int y) {
 void *bb=0;LR lr;U32 v=0xFFFFFFFFUL;
 if(((HRESULT(__stdcall*)(void*,U32,U32,void**))VT(dev,DEV_BACKBUF))(dev,0,0,&bb)||!bb)return v;
 if(!((HRESULT(__stdcall*)(void*,LR*,void*,U32))VT(bb,SURF_LOCK))(bb,&lr,0,0x10)) {
  unsigned char *row=(unsigned char*)lr.bits+y*lr.pitch;
  if(bbfmt==23){unsigned short p=((unsigned short*)row)[x];v=((U32)(p>>11)*255/31)<<16|((U32)((p>>5)&63)*255/63)<<8|((U32)(p&31)*255/31);}
  else v=((U32*)row)[x]&0xFFFFFFUL;
  ((F0)VT(bb,SURF_UNLOCK))(bb);
 }
 rel(bb);return v;
}
static int near_rgb(U32 a,U32 b) {int k;for(k=0;k<24;k+=8){int d=(int)((a>>k)&255)-(int)((b>>k)&255);if(d<-14||d>14)return 0;}return 1;}
/* the next grid cell: its square (inset 4 pixels) and its centre */
static int cell_clear; /* v2.42 (driver .866, REVIEW_865B 71d): the PS cases clear their cell first (a draw left out showed the picture 64 cells earlier, which could match) */
static void cell(void) {int c=cell_n++&63,x=(c&7)*32,y=(c>>3)*32;cx0=(float)(x+4);cy0=(float)(y+4);cx1=(float)(x+28);cy1=(float)(y+28);px=x+16;py=y+16;
 if(cell_clear&&dev){long rc[4];rc[0]=x;rc[1]=y;rc[2]=x+32;rc[3]=y+32;((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,1,rc,1,BG,1.0f,0);}}
static int expect_at(const char *what,int x,int y,U32 want) {U32 got=bb_pixel(x,y);int ok=got!=0xFFFFFFFFUL&&near_rgb(got,want);if(!ok)fails++;say("  %-58s %06lX (want %06lX) %s\n",what,got,want,ok?"ok":"WRONG");return ok;}
static int expect(const char *what,U32 want) {return expect_at(what,px,py,want);}
/* a thin mark (a point, a line): the colour anywhere in the 3x3 pixels around x, y */
static void expect_near(const char *what,int x,int y,U32 want) {int i,j,ok=0;U32 got=0;for(j=-1;j<=1&&!ok;j++)for(i=-1;i<=1&&!ok;i++){got=bb_pixel(x+i,y+j);if(got!=0xFFFFFFFFUL&&near_rgb(got,want))ok=1;}
 if(!ok)fails++;say("  %-58s %06lX (want %06lX) %s\n",what,got,want,ok?"ok":"WRONG");}
static void skip(const char *what,const char *why) {skipped++;cell_n++;say("  %-58s not run: %s\n",what,why);}
static void vset(V *v,float x,float y,U32 c) {v->x=NX(x);v->y=NY(y);v->z=0.5f;v->c=0xFF000000UL|c;}
/* the cell's square: 6 vertices of a list, or its 4 corners in strip or fan order */
static void q_list(V *v,U32 c) {vset(v,cx0,cy0,c);vset(v+1,cx1,cy0,c);vset(v+2,cx0,cy1,c);vset(v+3,cx1,cy0,c);vset(v+4,cx1,cy1,c);vset(v+5,cx0,cy1,c);}
static void q_strip(V *v,U32 c) {vset(v,cx0,cy0,c);vset(v+1,cx1,cy0,c);vset(v+2,cx0,cy1,c);vset(v+3,cx1,cy1,c);}
static void q_fan(V *v,U32 c) {vset(v,cx0,cy0,c);vset(v+1,cx1,cy0,c);vset(v+2,cx1,cy1,c);vset(v+3,cx0,cy1,c);}
static const float ident[16]={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
static void setup(void) {
 ((F2P)VT(dev,DEV_SETTRANSFORM))(dev,256,(void*)ident);((F2P)VT(dev,DEV_SETTRANSFORM))(dev,2,(void*)ident);((F2P)VT(dev,DEV_SETTRANSFORM))(dev,3,(void*)ident);
 rs(137,0);rs(22,1);rs(7,0);rs(9,2); /* LIGHTING off, CULLMODE none, ZENABLE off, SHADEMODE gouraud */
 tss(0,1,3);tss(0,3,0);tss(0,4,3);tss(0,6,0); /* COLOROP, ALPHAOP SELECTARG2; the second arguments DIFFUSE: no texture bound */
 ((F2)VT(dev,DEV_SETTEX))(dev,0,0);
}

static void t_plain(void) {
 void *vb=mkvb(14*sizeof(V),0x42,0);V *v;int p[3][2];
 if(!vb){fails++;cell_n+=3;return;}
 v=lock(vb);if(!v){say("  the vertex buffer could not be locked\n");fails++;rel(vb);cell_n+=3;return;}
 cell();p[0][0]=px;p[0][1]=py;q_list(v,0xFF0000);cell();p[1][0]=px;p[1][1]=py;q_strip(v+6,0x00FF00);cell();p[2][0]=px;p[2][1]=py;q_fan(v+10,0xFFFF00);
 unlock(vb);stream(0,vb,sizeof(V));shader(0x42);
 begin();draw(4,0,2);draw(5,6,2);draw(6,10,2);end();
 expect_at("1 DrawPrimitive, triangle list",p[0][0],p[0][1],0xFF0000);expect_at("1 DrawPrimitive, triangle strip from vertex 6",p[1][0],p[1][1],0x00FF00);
 expect_at("1 DrawPrimitive, triangle fan from vertex 10",p[2][0],p[2][1],0xFFFF00);
 expect_at("1 the cell's corner stays background",p[0][0]-15,p[0][1]-15,BG);
 stream(0,0,0);rel(vb);
}
/* v2.17 (.837, the advisor's MASTER_836D A2): VXDX8 GIVEUP. A DirectX 8 device draws a square, the driver's fake give-up is taken on this
 * program's own handle (TEXDBG BC 4500000, as VXCRASH run g), and the device goes on drawing, clearing and presenting for 4 seconds:
 * Direct3D 8 stopped the program inside D3D8.DLL after a give-up on .836 (the driver answered SURFACELOST). It must live through it (every
 * call's answer is counted; DD_OK expected), 3D must come back (the lift, 2 s), and a square drawn after it must show. */
static DWORD (WINAPI *qp)(DWORD*,DWORD); /* (defined below, v2.4) */
static void t_giveup(void) {
 HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD in[2],o[8],got=0,t0,n=0,bad=0,back=0;void *vb;V *v;int p0[2],p1[2];HRESULT hr;
 if(h==INVALID_HANDLE_VALUE){skip("15 give-up","the driver's VxD does not answer");cell_n+=2;return;}
 vb=mkvb(6*sizeof(V),0x42,0);if(!vb){fails++;CloseHandle(h);cell_n+=2;return;}
 stream(0,vb,sizeof(V));shader(0x42);
 v=lock(vb);cell();p0[0]=px;p0[1]=py;q_list(v,0x00FF00);unlock(vb);begin();draw(4,0,2);end();
 expect_at("15 before the give-up: a square",p0[0],p0[1],0x00FF00);
 /* v2.26 (T843, all three boards: "3D not given back within 4 s" right after VXCRASH g, whose run d leaves the backstop's wait for every
  * lift doubled to 8 s and more until 30 s pass with no give-up): the test's fault, not the driver's: wait for the backstop to be quiet */
 in[0]=0xBC;in[1]=0x451;memset(o,0,sizeof(o));
 if(DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0)&&(o[0]&0xFF)==0xBC&&o[1]==0x451&&o[3]>2000){say("  15 the backstop's wait is %lu ms (a give-up storm just before, VXCRASH g): 61 s for it to settle first (its count of give-ups is over 60 s)\n",o[3]);Sleep(61000);} /* (.844B review: 31 s left the storm's give-ups in the 60 s window: the test's own give-up doubled the wait again) */
 in[0]=0xBC;in[1]=0x4500000UL;memset(o,0,sizeof(o));DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);
 say("  15 the fake give-up taken on this program's handle: given up %lu\n",o[2]);
 if(!o[2]){fails++;say("  15 the give-up was not taken WRONG (nothing below is tested)\n");} /* v2.19b (a review): a give-up never taken passed */
 t0=GetTickCount();
 while(GetTickCount()-t0<4000){
  hr=((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);if(hr)bad++;
  begin();hr=draw(4,0,2);if(hr)bad++;end();
  hr=((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0);if(hr)bad++;n++;
  if(!back){in[1]=0x450;memset(o,0,sizeof(o));if(DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0)&&!o[6])back=GetTickCount()-t0;}
  Sleep(10);}
 say("  15 through the give-up: %lu rounds of Clear, DrawPrimitive and Present, %lu answers not D3D_OK; 3D back after %lu ms%s\n",n,bad,back,back?"":" (NOT BACK)");
 if(bad){fails++;say("  15 calls through the give-up answered other than D3D_OK WRONG\n");} /* v2.19b */
 if(!back){fails++;say("  15 3D not given back within 4 s WRONG\n");}
 ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);
 v=lock(vb);cell();p1[0]=px;p1[1]=py;q_list(v,0xFF00FF);unlock(vb);begin();draw(4,0,2);end();
 expect_at("15 after the lift: a square drawn again",p1[0],p1[1],0xFF00FF);
 if(qp){static DWORD w[785];if(qp(w,785)==785)say("  15 the HAL: DirectX 8 calls answered DD_OK while 3D was held %lu, packets dropped %lu (QueryPhases 783-784)\n",w[783],w[784]);}
 stream(0,0,0);rel(vb);CloseHandle(h);
}
/* v2.18 (.837, the advisor's MASTER_836D B2/G7): VXDX8 WRAP. 10 seconds of frames of 300 separate DrawPrimitive calls, each a 256x256 quad
 * (fill-heavy, so the engine falls behind the writer and the ring wraps with the fetcher far back), then a square that must show. The
 * driver's ring is read before and after: wraps written, waits before a wrap for the fetcher's lap, waits for room after one (with their
 * time), and whether 3D was given up. .837 fixed the read-position test right after a wrap (a fetcher at the start of the lap before
 * passed it): no give-up and the square drawn is the pass; the counts are for the ring-size A/B. */
static int wrap_only;
static unsigned __int64 __rdtsc_(void);
#pragma aux __rdtsc_ = 0x0F 0x31 value [edx eax];
static int vxq(HANDLE h,DWORD i,DWORD *o) {DWORD in[2],got=0;in[0]=0xBC;in[1]=i;memset(o,0,32);return DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0)&&got>=12;}
static int vxb(HANDLE h,DWORD c,DWORD i,DWORD *o) {DWORD in[2],got=0;in[0]=c;in[1]=i;memset(o,0,32);return DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0)&&got>=12;}
/* v2.24 (.843, REVIEW_841K part 1: GTA3's walls left out, "texture not samplable"): VXDX8 MANAGED. More managed textures (256x256
 * A8R8G8B8, each one colour) than the video memory holds, drawn 64 a frame in turn for 30 s, so Direct3D 8's texture manager evicts and
 * restores them as GTA3's streaming does; every quad checked against its colour, and the HAL's left-out count and the reasons a texture
 * did not resolve (QueryPhases 796-803) must not move. */
static int mg_only;
static void t_managed(void) {
 typedef struct {float x,y,z;U32 c,s;float u,v;} PV;
 enum {MGMAX=1024};static void *tx[MGMAX];static U32 col[MGMAX];U32 n=0,i,k,frames=0,bad=0,checked=0,t0,avail,first_bad=0xFFFFFFFFUL;
 struct {DWORD cb,version,enabled,creates,dp2,legacy,rs,last_cb,last_hr,last_op,last_off,packets,dropped,drop_why,lost_why,lost_value,lost_count,build,batched,recovered,drop_state[8];} s0,s1;
 static DWORD y0[908],y1[908];int have_y=0;
 avail=((U32(__stdcall*)(void*))VT(dev,4))(dev); /* GetAvailableTextureMem */
 n=avail/(256UL*256UL*4UL);n=n+n/2+16;if(n>MGMAX)n=MGMAX;
 say("  20 managed textures: %lu bytes of texture memory available, %lu textures of 256 KB (one and a half times that)\n",avail,n);
 for(i=0;i<n;i++){LR lr;U32 x,yy;HRESULT hr;col[i]=0xFF000000UL|((i*0x9E3779B1UL)>>8&0xF0F0F0UL)|0x080808UL;tx[i]=0;
  hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,256,256,1,0,21,1,&tx[i]);
  if(hr||!tx[i]){say("  20 texture %lu: CreateTexture %08lX (stopped there)\n",i,(U32)hr);tx[i]=0;n=i;break;}
  if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tx[i],TEX_LOCK))(tx[i],0,&lr,0,0)){say("  20 texture %lu: LockRect failed WRONG\n",i);fails++;n=i+1;break;}
  for(yy=0;yy<256;yy++)for(x=0;x<256;x++)((U32*)((char*)lr.bits+yy*lr.pitch))[x]=col[i];
  ((F1)VT(tx[i],TEX_UNLOCK))(tx[i],0);}
 if(n<8){say("  20 managed textures: only %lu made: not run\n",n);incomplete++;for(i=0;i<n;i++)rel(tx[i]);return;}
 memset(&s0,0,sizeof(s0));s0.cb=sizeof(s0);memset(&s1,0,sizeof(s1));s1.cb=sizeof(s1);if(qst)qst(&s0);
 if(qp&&qp(y0,908)==908)have_y=1;
 tss(0,1,2);tss(0,2,2);tss(0,4,2);tss(0,5,2);tss(0,16,1);tss(0,17,1);tss(1,1,1);tss(1,4,1); /* stage 0: the texture alone (SELECTARG1), point sampled; stage 1 off */
 shader(0x1C2);t0=GetTickCount();
 while(GetTickCount()-t0<30000){void *bb=0;LR lr;
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);
  begin();
  for(k=0;k<64;k++){const U32 t=(frames*61U+k*13U)%n;PV q[4];int j;const float x0=(float)((k&7)*32+4),y0f=(float)((k>>3)*32+4);
   ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tx[t]);
   for(j=0;j<4;j++){q[j].x=NX((j&1)?x0+24:x0);q[j].y=NY((j&2)?y0f+24:y0f);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=(float)(j&1);q[j].v=(float)(j>>1);}
   ((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));}
  end();
  if(!((HRESULT(__stdcall*)(void*,U32,U32,void**))VT(dev,DEV_BACKBUF))(dev,0,0,&bb)&&bb){
   if(!((HRESULT(__stdcall*)(void*,LR*,void*,U32))VT(bb,SURF_LOCK))(bb,&lr,0,0x10)){
    for(k=0;k<64;k++){const U32 t=(frames*61U+k*13U)%n;int x=(int)((k&7)*32+16),yy=(int)((k>>3)*32+16);U32 v;unsigned char *row=(unsigned char*)lr.bits+yy*lr.pitch;
     if(bbfmt==23){unsigned short p2=((unsigned short*)row)[x];v=((U32)(p2>>11)*255/31)<<16|((U32)((p2>>5)&63)*255/63)<<8|((U32)(p2&31)*255/31);}else v=((U32*)row)[x]&0xFFFFFFUL;
     checked++;if(!near_rgb(v,col[t]&0xFFFFFFUL)){if(!bad){first_bad=t;say("  20 frame %lu cell %lu: texture %lu gave %06lX, want %06lX\n",frames,k,t,v,col[t]&0xFFFFFFUL);}bad++;}}
    ((F0)VT(bb,SURF_UNLOCK))(bb);}
   rel(bb);}
  ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0);frames++;}
 ((F2)VT(dev,DEV_SETTEX))(dev,0,0);tss(0,1,4);tss(0,4,4);
 if(qst)qst(&s1);
 say("  20 managed textures: %lu frames, %lu quads checked, %lu wrong%s\n",frames,checked,bad,bad?" WRONG":"");if(bad){fails++;say("  20 the first wrong one: texture %lu\n",first_bad);}
 if(qst){say("  20 the HAL's primitives left out during it: %lu (reason bits %08lX)%s\n",(U32)(s1.dropped-s0.dropped),(U32)s1.drop_why,s1.dropped!=s0.dropped?" WRONG":"");if(s1.dropped!=s0.dropped)fails++;}
 if(have_y&&qp(y1,908)==908)say("  20 why textures did not resolve (.843, QueryPhases 796-802): no slot %lu, no-memory slot %lu, no description %lu, read refused %lu; system-memory registrations that left a video slot alone %lu, cleared their own %lu; described at first use %lu\n",
  y1[796]-y0[796],y1[797]-y0[797],y1[798]-y0[798],y1[799]-y0[799],y1[800]-y0[800],y1[801]-y0[801],y1[802]-y0[802]);
 for(i=0;i<n;i++)rel(tx[i]);
}
static void t_wrap(void) {
 HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD a[8],b[8],l0[8],l1[8],r1[8],g[8],kb[8],t0,n=0,bad=0,k;void *vb;V *v;int p0[2];HRESULT hr;double mhz=0;
 if(h==INVALID_HANDLE_VALUE){skip("16 ring wraps","the driver's VxD does not answer");cell_n++;return;}
 vb=mkvb(6*sizeof(V),0x42,0);if(!vb){fails++;CloseHandle(h);cell_n++;return;}
 v=lock(vb);if(!v){fails++;rel(vb);CloseHandle(h);cell_n++;return;}
 vset(v,0,0,0x203040);vset(v+1,256,0,0x203040);vset(v+2,0,256,0x203040);vset(v+3,256,0,0x304020);vset(v+4,256,256,0x304020);vset(v+5,0,256,0x304020);unlock(vb);
 stream(0,vb,sizeof(V));shader(0x42);
 vxq(h,0x442,kb);vxq(h,0x87,a);vxq(h,0x441,l0);vxb(h,0xBF,12,r1);
 {LARGE_INTEGER f,q0,q1;unsigned __int64 c0,c1;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&q0);c0=__rdtsc_();Sleep(50);c1=__rdtsc_();QueryPerformanceCounter(&q1);
  if(q1.QuadPart>q0.QuadPart)mhz=(double)(__int64)(c1-c0)*(double)f.QuadPart/(double)(q1.QuadPart-q0.QuadPart)/1e6;}
 t0=GetTickCount();
 while(GetTickCount()-t0<10000){
  hr=((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);if(hr)bad++;
  begin();for(k=0;k<300;k++){hr=draw(4,0,2);if(hr)bad++;}end();
  hr=((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0);if(hr)bad++;n++;}
 vxq(h,0x87,b);vxq(h,0x441,l1);vxb(h,0xBE,12,r1);vxq(h,0x450,g);
 say("  16 ring %lu KB: %lu frames of 300 draws in 10 s, %lu answers not D3D_OK; wraps written %lu\n",kb[2],n,bad,b[2]-a[2]);
 if(r1[1]==12&&r1[7]==0x837)say("  16 waits before a wrap for the fetcher's lap %lu (%.1f ms), for room after a wrap %lu (%.1f ms), the longest %.2f ms (VxD counts since the start of this test)\n",
  r1[2],mhz>0?r1[3]*256.0/mhz/1000.0:0.0,r1[4],mhz>0?r1[5]*256.0/mhz/1000.0:0.0,mhz>0?r1[6]*256.0/mhz/1000.0:0.0);
 else say("  16 the ring-room counts are not in this VxD (before .837)\n");
 say("  16 lap waits (all of them, 441) %lu; 3D given up now %lu\n",l1[4]-l0[4],g[6]);
 if(b[2]==a[2]){incomplete++;say("  16 INCOMPLETE: the ring never wrapped (not running through XP's ring?): the wrap was not tested\n");} /* v2.19b */
 if(g[6]){fails++;say("  16 3D given up during the wrap test WRONG\n");}
 ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);
 v=lock(vb);if(v){cell();p0[0]=px;p0[1]=py;q_list(v,0x00FFFF);unlock(vb);begin();draw(4,0,2);end();
  expect_at("16 after the wraps: a square",p0[0],p0[1],0x00FFFF);}else{fails++;cell_n++;}
 stream(0,0,0);rel(vb);CloseHandle(h);
}
/* v2.19 (.837, the owner: the engine's back-face cull): VXDX8 CULLHW. Software vertex processing three times, the driver's switch 0 (the CPU
 * culls), 1 (the engine culls Direct3D's culled lists), 2 (the engine, the other winding: a check that the bits do anything). Each run:
 * a quad wound clockwise and one counter-clockwise, drawn as an indexed list under CULL_CCW and then CULL_CW; then 3 s of frames of a 64x64
 * grid drawn twice (both windings: half of it culled), 16,384 triangles a draw, 20 draws a frame. Switch 1 must give switch 0's picture,
 * and the frame times give the A/B; switch 2 must differ (else the engine's cull did nothing). */
static DWORD cull_saved=1;static int cull_only,cull_v,cull_pic[3][4],cull_ok[3];static double cull_ms[3];static DWORD cull_hw[3][2];
static void t_cullhw(void) {
 void *vb,*ib,*gvb=0,*gib=0;V *v;unsigned short *ix;int p[2][2],k,j,m;DWORD t0,n=0;
 static const unsigned short cw[6]={0,1,2,1,3,2},ccw[6]={0,2,1,1,2,3};
 vb=mkvb(8*sizeof(V),0x42,0);ib=mkib(12*2,101);if(!vb||!ib){fails++;rel(vb);rel(ib);return;}
 v=lock(vb);ix=lock(ib);if(!v||!ix){fails++;rel(vb);rel(ib);return;}
 cell();p[0][0]=px;p[0][1]=py;vset(v,cx0,cy0,0xFF8000);vset(v+1,cx1,cy0,0xFF8000);vset(v+2,cx0,cy1,0xFF8000);vset(v+3,cx1,cy1,0xFF8000);
 cell();p[1][0]=px;p[1][1]=py;vset(v+4,cx0,cy0,0x0080FF);vset(v+5,cx1,cy0,0x0080FF);vset(v+6,cx0,cy1,0x0080FF);vset(v+7,cx1,cy1,0x0080FF);
 for(k=0;k<6;k++){ix[k]=cw[k];ix[6+k]=(unsigned short)(4+ccw[k]);}
 unlock(vb);unlock(ib);stream(0,vb,sizeof(V));shader(0x42);indices(ib,0);
 for(m=0;m<2;m++){((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);
  rs(22,m?2:3);begin();drawix(4,0,8,0,4);end();
  for(j=0;j<2;j++){U32 g=bb_pixel(p[j][0],p[j][1]);cull_pic[cull_v][m*2+j]=g!=0xFFFFFFFFUL&&!near_rgb(g,BG);}
  say("  18 switch %d, %s: the clockwise quad %s, the counter-clockwise quad %s (want %s)\n",cull_v,m?"CULL_CW":"CULL_CCW",cull_pic[cull_v][m*2]?"drawn":"culled",cull_pic[cull_v][m*2+1]?"drawn":"culled",
   m?"culled, drawn":"drawn, culled");}
 cull_ok[cull_v]=cull_pic[cull_v][0]&&!cull_pic[cull_v][1]&&!cull_pic[cull_v][2]&&cull_pic[cull_v][3];
 /* the timing grid: 65x65 vertices, each cell's quad twice (each winding) */
 gvb=mkvb(65*65*sizeof(V),0x42,0);gib=mkib(64*64*12*2,101);
 if(gvb&&gib&&(v=lock(gvb))!=0&&(ix=lock(gib))!=0){int x,y;unsigned short *o=ix;
  for(y=0;y<65;y++)for(x=0;x<65;x++)vset(v+y*65+x,(float)(x*4),(float)(y*4),(U32)(0x404040UL+((x*3)<<16)+((y*3)<<8)));
  for(y=0;y<64;y++)for(x=0;x<64;x++){unsigned short a=(unsigned short)(y*65+x),b=(unsigned short)(a+1),c=(unsigned short)(a+65),d=(unsigned short)(a+66);
   o[0]=a;o[1]=b;o[2]=c;o[3]=b;o[4]=d;o[5]=c;o[6]=a;o[7]=c;o[8]=b;o[9]=b;o[10]=c;o[11]=d;o+=12;}
  unlock(gvb);unlock(gib);stream(0,gvb,sizeof(V));indices(gib,0);rs(22,3);rs(7,0);
  {DWORD w0[789],w1[789];int hq=qp&&qp(w0,789)==789;
   t0=GetTickCount();
   while(GetTickCount()-t0<3000){((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,BG,1.0f,0);
    begin();for(k=0;k<20;k++)drawix(4,0,65*65,0,64*64*4);end();
    ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0);n++;}
   (void)bb_pixel(0,0); /* the last frame finished */
   cull_ms[cull_v]=n?(double)(GetTickCount()-t0)/n:0.0;
   if(hq&&qp(w1,789)==789){cull_hw[cull_v][0]=w1[786]-w0[786];cull_hw[cull_v][1]=w1[787]-w0[787];}
   say("  18 switch %d: %lu frames of 20 draws of 16,384 triangles (half culled) in 3 s: %.2f ms a frame; lists sent for the engine to cull %lu (%lu triangles)%s\n",
    cull_v,n,cull_ms[cull_v],cull_hw[cull_v][0],cull_hw[cull_v][1],hq?"":" (the driver's counts not read: before .837)");}
  rs(7,1);}
 else{say("  18 the timing grid could not be made\n");fails++;}
 stream(0,0,0);indices(0,0);rel(gvb);rel(gib);rel(vb);rel(ib);rs(22,1);
}
static void cull_summary(void) {
 say("== CULLHW (.837): the engine's back-face cull, switch 0 / 1 / 2\n");
 if(!cull_ok[0]){fails++;say("  switch 0 (the CPU culls) does not cull as Direct3D says WRONG\n");}
 if(!cull_ok[1]){fails++;say("  switch 1 (the engine culls): the picture differs from switch 0 WRONG (the engine's cull is not right)\n");}
 else say("  switch 1 (the engine culls): the same picture as switch 0 ok\n");
 if(!cull_hw[1][1])say("  switch 1: no list went to the engine's cull (the path was not taken: the result below compares nothing)\n");
 if(!cull_hw[2][1])say("  switch 2: no list went to the engine's cull: the sense check was not made\n");
 else if(cull_pic[2][0]==cull_pic[1][0]&&cull_pic[2][1]==cull_pic[1][1]&&cull_pic[2][2]==cull_pic[1][2]&&cull_pic[2][3]==cull_pic[1][3]){fails++;say("  switch 2 (the other winding) gave switch 1's picture: the engine's cull did nothing WRONG\n");}
 else say("  switch 2 (the other winding): a different picture, as it should be (the bits reach the engine)\n"); /* v2.19b */
 if(cull_ms[0]>0&&cull_ms[1]>0)say("  frame time: switch 0 %.2f ms, switch 1 %.2f ms: %+.1f%% (%s)\n",cull_ms[0],cull_ms[1],(cull_ms[0]-cull_ms[1])*100.0/cull_ms[0],
  cull_ms[1]<cull_ms[0]*0.98?"the engine's cull is faster by 2% or more: keep it":cull_ms[1]>cull_ms[0]*1.02?"slower: take it out":"within 2%: no gain, take it out");
}
/* three squares as corners in fan order; the indices of a list, a strip and a fan, 16 or 32 bits wide; squares 2 and 3 through the base vertex */
static void t_indexed(int wide) {
 void *vb=mkvb(12*sizeof(V),0x42,0),*ib=mkib(wide?14*4:14*2,wide?102:101);V *v;unsigned char *ix;int p[3][2],k;
 static const unsigned short ord[14]={0,1,2,0,2,3, 0,1,3,2, 0,1,2,3};char name[80];
 if(!vb||!ib){fails++;rel(vb);rel(ib);cell_n+=3;return;}
 v=lock(vb);ix=lock(ib);if(!v||!ix){say("  a buffer could not be locked\n");fails++;rel(vb);rel(ib);cell_n+=3;return;}
 cell();p[0][0]=px;p[0][1]=py;q_fan(v,0xFF00FF);cell();p[1][0]=px;p[1][1]=py;q_fan(v+4,0x00FFFF);cell();p[2][0]=px;p[2][1]=py;q_fan(v+8,0xFF8000);
 for(k=0;k<14;k++){if(wide)((U32*)ix)[k]=ord[k];else ((unsigned short*)ix)[k]=ord[k];}
 unlock(vb);unlock(ib);stream(0,vb,sizeof(V));shader(0x42);
 begin();indices(ib,0);drawix(4,0,4,0,2);indices(ib,4);drawix(5,0,4,6,2);indices(ib,8);drawix(6,0,4,10,2);end();
 sprintf(name,"%d DrawIndexedPrimitive %s, list",wide?3:2,wide?"32-bit":"16-bit");expect_at(name,p[0][0],p[0][1],0xFF00FF);
 sprintf(name,"%d DrawIndexedPrimitive %s, strip, base vertex 4",wide?3:2,wide?"32-bit":"16-bit");expect_at(name,p[1][0],p[1][1],0x00FFFF);
 sprintf(name,"%d DrawIndexedPrimitive %s, fan, base vertex 8",wide?3:2,wide?"32-bit":"16-bit");expect_at(name,p[2][0],p[2][1],0xFF8000);
 indices(0,0);stream(0,0,0);rel(ib);rel(vb);
}
static void t_wide(void) {
 const U32 nv=70004UL;void *vb,*ib;V *v;U32 *ix;int p[2][2];
 static const U32 ord[12]={0,1,2,0,2,3, 70000UL,70001UL,70002UL,70000UL,70002UL,70003UL};
 if(caps[46]<nv){skip("4 32-bit indices over 70004 vertices","MaxVertexIndex is below it");cell_n++;return;}
 vb=mkvb(nv*sizeof(V),0x42,2);ib=mkib(12*4,102);
 if(!vb||!ib){fails++;rel(vb);rel(ib);cell_n+=2;return;}
 v=lock(vb);ix=lock(ib);if(!v||!ix){fails++;rel(vb);rel(ib);cell_n+=2;return;}
 memset(v,0,nv*sizeof(V));cell();p[0][0]=px;p[0][1]=py;q_fan(v,0x80FF00);cell();p[1][0]=px;p[1][1]=py;q_fan(v+70000UL,0x0080FF);memcpy(ix,ord,sizeof(ord));
 unlock(vb);unlock(ib);stream(0,vb,sizeof(V));shader(0x42);indices(ib,0);
 begin();{HRESULT hr=drawix(4,0,nv,0,4);if(hr)say("  DrawIndexedPrimitive: %08lX\n",(U32)hr);}end();
 expect_at("4 32-bit indices over 70004 vertices, vertices 0-3",p[0][0],p[0][1],0x80FF00);expect_at("4 the same call, vertices 70000-70003",p[1][0],p[1][1],0x0080FF);
 indices(0,0);stream(0,0,0);rel(ib);rel(vb);
}
static void t_many(void) {
 const U32 nt=70000UL;void *vb;V *v;int p[2][2];
 if(caps[45]<nt){skip("5 70000 triangles in one call","MaxPrimitiveCount is below it");cell_n++;return;}
 vb=mkvb(nt*3*sizeof(V),0x42,2);if(!vb){fails++;cell_n+=2;return;}
 v=lock(vb);if(!v){fails++;rel(vb);cell_n+=2;return;}
 memset(v,0,nt*3*sizeof(V));cell();p[0][0]=px;p[0][1]=py;q_list(v,0xFFFFFF);cell();p[1][0]=px;p[1][1]=py;q_list(v+(nt-2)*3,0x808080);
 unlock(vb);stream(0,vb,sizeof(V));shader(0x42);
 begin();{HRESULT hr=draw(4,0,nt);if(hr)say("  DrawPrimitive: %08lX\n",(U32)hr);}end();
 expect_at("5 70000 triangles in one call, the first two",p[0][0],p[0][1],0xFFFFFF);expect_at("5 the same call, the last two",p[1][0],p[1][1],0x808080);
 stream(0,0,0);rel(vb);
}
static void t_thin(void) {
 void *vb=mkvb(9*sizeof(V),0x42,0);V *v;int p[3][2];
 if(!vb){fails++;cell_n+=3;return;}
 v=lock(vb);if(!v){fails++;rel(vb);cell_n+=3;return;}
 cell();p[0][0]=px;p[0][1]=py;vset(v,(float)px,(float)py,0xFFFFFF);vset(v+1,(float)(px-6),(float)py,0xFFFFFF);vset(v+2,(float)(px+6),(float)py,0xFFFFFF);
 cell();p[1][0]=px;p[1][1]=py;vset(v+3,cx0,(float)py,0xFF0000);vset(v+4,cx1,(float)py,0xFF0000);
 cell();p[2][0]=px;p[2][1]=py;vset(v+5,cx0,(float)py,0x00FF00);vset(v+6,(float)px,(float)py,0x00FF00);vset(v+7,cx1,(float)py,0x00FF00);
 unlock(vb);stream(0,vb,sizeof(V));shader(0x42);
 begin();draw(1,0,3);draw(2,3,1);draw(3,5,2);end();
 expect_near("6 point list, the middle point",p[0][0],p[0][1],0xFFFFFF);expect_near("6 point list, the third point",p[0][0]+6,p[0][1],0xFFFFFF);
 expect_near("6 line list",p[1][0],p[1][1],0xFF0000);expect_near("6 line strip, first segment",p[2][0]-6,p[2][1],0x00FF00);expect_near("6 line strip, second segment",p[2][0]+6,p[2][1],0x00FF00);
 stream(0,0,0);rel(vb);
}
static void t_up(void) {
 V a[4],b[4];static const unsigned short ix[6]={0,1,2,0,2,3};int p[2][2];HRESULT h1,h2;
 cell();p[0][0]=px;p[0][1]=py;q_strip(a,0xC000C0);cell();p[1][0]=px;p[1][1]=py;q_fan(b,0x00C0C0);shader(0x42);
 begin();h1=((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,a,sizeof(V));
 h2=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,const void*,U32,const void*,U32))VT(dev,DEV_DRAWIXUP))(dev,4,0,4,2,ix,101,b,sizeof(V));end();
 if(h1||h2)say("  DrawPrimitiveUP %08lX, DrawIndexedPrimitiveUP %08lX\n",(U32)h1,(U32)h2);
 expect_at("7 DrawPrimitiveUP, strip",p[0][0],p[0][1],0xC000C0);expect_at("7 DrawIndexedPrimitiveUP, list",p[1][0],p[1][1],0x00C0C0);
}
/* positions in stream 0, colours in stream 1 */
static void t_streams(void) {
 static const U32 decl[]={0x20000000UL,0x40020000UL,0x20000001UL,0x40040005UL,0xFFFFFFFFUL};
 static const unsigned short ord[6]={0,1,2,0,2,3};
 void *vp,*vc,*ib;float *f;U32 *c,h=0,k;unsigned short *ix;HRESULT hr;V q[8];int p[2][2];
 if(caps[47]<2){skip("8 a declaration over two streams","MaxStreams is 1 (the DirectX 7 DDI)");cell_n++;return;}
 hr=((HRESULT(__stdcall*)(void*,const U32*,const U32*,U32*,U32))VT(dev,DEV_CREATEVS))(dev,decl,0,&h,sw?0x10:0); /* D3DUSAGE_SOFTWAREPROCESSING on the software device */
 if(hr){say("  CreateVertexShader (two streams): %08lX\n",(U32)hr);fails++;cell_n+=2;return;}
 vp=mkvb(8*12,0,0);vc=mkvb(8*4,0,0);ib=mkib(12,101);
 if(!vp||!vc||!ib){fails++;rel(vp);rel(vc);rel(ib);cell_n+=2;return;}
 f=lock(vp);c=lock(vc);ix=lock(ib);if(!f||!c||!ix){fails++;rel(vp);rel(vc);rel(ib);cell_n+=2;return;}
 cell();p[0][0]=px;p[0][1]=py;q_fan(q,0xFFC000);cell();p[1][0]=px;p[1][1]=py;q_fan(q+4,0x00C0FF);
 for(k=0;k<8;k++){f[k*3]=q[k].x;f[k*3+1]=q[k].y;f[k*3+2]=q[k].z;c[k]=q[k].c;}memcpy(ix,ord,sizeof(ord));
 unlock(vp);unlock(vc);unlock(ib);
 stream(0,vp,12);stream(1,vc,4);shader(h);
 begin();{HRESULT a=draw(6,0,2),b;indices(ib,4);b=drawix(4,0,4,0,2);if(a||b)say("  DrawPrimitive %08lX, DrawIndexedPrimitive %08lX\n",(U32)a,(U32)b);}end();
 expect_at("8 two streams (positions, colours), fan",p[0][0],p[0][1],0xFFC000);expect_at("8 two streams, indexed list, base vertex 4",p[1][0],p[1][1],0x00C0FF);
 shader(0x42);indices(0,0);stream(0,0,0);stream(1,0,0);((F1)VT(dev,DEV_DELVS))(dev,h);rel(ib);rel(vc);rel(vp);
}
/* one stream: the colour, four bytes skipped, then the position */
static void t_order(void) {
 static const U32 decl[]={0x20000000UL,0x40040005UL,0x40020000UL,0xFFFFFFFFUL}; /* stream 0: DIFFUSE as D3DCOLOR, then POSITION as FLOAT3 */
 typedef struct {U32 c;float x,y,z;} W;void *vb;W *w;U32 h=0,k;HRESULT hr;V q[4];
 hr=((HRESULT(__stdcall*)(void*,const U32*,const U32*,U32*,U32))VT(dev,DEV_CREATEVS))(dev,decl,0,&h,sw?0x10:0);
 if(hr){say("  9 CreateVertexShader (colour, then position): %08lX\n",(U32)hr);skip("9 a declaration with the colour first","Direct3D 8 refuses the declaration itself, before the driver is asked (board, E791B: 8876086C on the VX855 and VX900, with hardware and with software vertex processing, with a SKIP and without)");return;} /* next build: not a driver fault, so not counted */
 vb=mkvb(4*sizeof(W),0,0);if(!vb){fails++;cell_n++;return;}
 w=lock(vb);if(!w){fails++;rel(vb);cell_n++;return;}
 cell();q_strip(q,0x8000FF);for(k=0;k<4;k++){w[k].c=q[k].c;w[k].x=q[k].x;w[k].y=q[k].y;w[k].z=q[k].z;}
 unlock(vb);stream(0,vb,sizeof(W));shader(h);
 begin();{HRESULT a=draw(5,0,2);if(a)say("  DrawPrimitive %08lX\n",(U32)a);}end();
 expect("9 one stream: colour, then position",0x8000FF);
 shader(0x42);stream(0,0,0);((F1)VT(dev,DEV_DELVS))(dev,h);rel(vb);
}
/* a 64x64 texture: level 0 red, level 1 green, the smaller ones blue. A 12 pixel square reads level 2, a 28 pixel one level 1, when the
 * mip filter is on; level 0 (red) when it is NONE */
static void t_mip(void) {
 void *tex=0;U32 fmt=22,lv,k;HRESULT hr;VTX q[4];int p[4][2];static const U32 col[7]={0xFF0000,0x00FF00,0x0000FF,0x0000FF,0x0000FF,0x0000FF,0x0000FF};
 static const U32 mode[4]={0,1,2,1};static const float size[4]={12,12,12,28};static const U32 want[4]={0xFF0000,0x0000FF,0x0000FF,0x00FF00};
 static const char *nm[4]={"10 mip filter NONE: level 0","10 mip filter POINT, 12 pixels: level 2","10 mip filter LINEAR, 12 pixels: level 2","10 mip filter POINT, 28 pixels: level 1"};
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32))VT(d3d,D3D_FMTCHECK))(d3d,0,1,bbfmt,0,3,22))fmt=23;
 hal_dump("before the texture test");say("  texture format %lu\n",fmt);
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,7,0,fmt,1,&tex);
 if(hr||!tex){say("  CreateTexture 64x64, 7 levels, format %lu: %08lX\n",fmt,(U32)hr);fails++;cell_n+=4;return;}
 for(lv=0;lv<7;lv++){LR lr;U32 s=64>>lv,x,y;
  if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tex,TEX_LOCK))(tex,lv,&lr,0,0)){say("  LockRect level %lu failed\n",lv);fails++;rel(tex);cell_n+=4;return;}
  for(y=0;y<s;y++)for(x=0;x<s;x++){if(fmt==22)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFF000000UL|col[lv];
   else ((unsigned short*)((char*)lr.bits+y*lr.pitch))[x]=(unsigned short)(((col[lv]>>19)&31)<<11|((col[lv]>>10)&63)<<5|((col[lv]>>3)&31));}
  ((F1)VT(tex,TEX_UNLOCK))(tex,lv);}
 ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tex);tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);shader(0x142); /* COLOROP SELECTARG1 TEXTURE; MAG, MIN POINT */
 for(k=0;k<4;k++){float x0,y0,x1,y1;cell();p[k][0]=px;p[k][1]=py;x0=(float)px-size[k]/2;y0=(float)py-size[k]/2;x1=x0+size[k];y1=y0+size[k];
  q[0].x=NX(x0);q[0].y=NY(y0);q[0].u=0;q[0].v=0;q[1].x=NX(x1);q[1].y=NY(y0);q[1].u=1;q[1].v=0;q[2].x=NX(x0);q[2].y=NY(y1);q[2].u=0;q[2].v=1;q[3].x=NX(x1);q[3].y=NY(y1);q[3].u=1;q[3].v=1;
  {int j;for(j=0;j<4;j++){q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;}}
  tss(0,18,mode[k]);
  begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VTX));end();
  expect(nm[k],want[k]);}
 hal_dump("after the texture test");
 tss(0,18,0);tss(0,1,3);((F2)VT(dev,DEV_SETTEX))(dev,0,0);shader(0x42);rel(tex);
}
/* v2.29 (driver .848, REVIEW_847A): the build's own checks, in the plain run (VXDX8 with no argument, QUICK's DX8 step).
 * 20a COLORWRITEENABLE 0xFFFFFFFF ("all", 8c): drawn (every draw was left out). 20b ZENABLE 0xFFFFFFFF (TRUE, 11c) with ZFUNC ALWAYS: drawn.
 * 20c a 6x6 DXT1 texture (8b: a partial block; the surface was a block row short and Lock wrote past it): every block green, drawn green.
 * (20c is skipped while the driver offers no non-power-of-two textures: CreateTexture refuses 6x6.)
 * 20d the driver's T&L, a point light with a tiny quadratic attenuation (9b: the diffuse past 2^31 / 255 packed as black): white.
 * 20e (information) unlit, FOGVERTEXMODE LINEAR with FOGENABLE off (9c): the vertex specular's alpha (80) read by ALPHAREPLICATE. */
typedef struct {float x,y,z,nx,ny,nz;U32 c;} NV;typedef struct {float x,y,z;U32 c,s;float u,v;} SV;
static void t_848(void) {
 V v[4];NV nv[4];VTX q[4];void *tex=0;HRESULT hr;int j;
 at("848 a");cell();q_strip(v,0xFF0000);shader(0x42);rs(168,0xFFFFFFFFUL);
 begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,v,sizeof(V));end();rs(168,15);
 expect("20a COLORWRITEENABLE 0xFFFFFFFF (all): drawn (.848 8c)",0xFF0000);
 at("848 b");cell();q_strip(v,0x00FF00);rs(7,0xFFFFFFFFUL);rs(23,8);
 begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,v,sizeof(V));end();rs(7,0);rs(23,4);
 expect("20b ZENABLE 0xFFFFFFFF (TRUE), ZFUNC ALWAYS: drawn (.848 11c)",0x00FF00);
 at("848 c");cell();
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,6,6,1,0,0x31545844UL,1,&tex);
 if(hr||!tex)skip("20c a 6x6 DXT1 texture (.848 8b)","refused (no non-power-of-two textures offered: 8b is not reachable by a program)");
 else{LR lr;
  if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tex,TEX_LOCK))(tex,0,&lr,0,0)){say("  20c LockRect failed\n");fails++;cell_n++;}
  else{U32 bx,by;for(by=0;by<2;by++)for(bx=0;bx<2;bx++){U32 *b=(U32*)((char*)lr.bits+by*lr.pitch+bx*8);b[0]=0x07E007E0UL;b[1]=0;} /* c0 = c1 = green (565), every index 0 */
   ((F1)VT(tex,TEX_UNLOCK))(tex,0);
   ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tex);tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);shader(0x142);
   q[0].x=NX(cx0);q[0].y=NY(cy0);q[0].u=0;q[0].v=0;q[1].x=NX(cx1);q[1].y=NY(cy0);q[1].u=1;q[1].v=0;q[2].x=NX(cx0);q[2].y=NY(cy1);q[2].u=0;q[2].v=1;q[3].x=NX(cx1);q[3].y=NY(cy1);q[3].u=1;q[3].v=1;
   for(j=0;j<4;j++){q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;}
   begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VTX));end();
   expect("20c a 6x6 DXT1 texture, every block green (.848 8b)",0x00FF00);
   tss(0,1,3);((F2)VT(dev,DEV_SETTEX))(dev,0,0);shader(0x42);}
  rel(tex);}
 at("848 d");cell();
 if(sw){skip("20d a point light 1e-8 quadratic (.848 9b)","software vertex processing: the runtime lights the vertex (the driver's T&L is not used)");cell_n--;}else
 /* SetMaterial(this, const D3DMATERIAL8 *), SetLight(this, index, const D3DLIGHT8 *), LightEnable(this, index, BOOL) */
 {static float mat[17];static U32 lt[26];float f;
  for(j=0;j<17;j++)mat[j]=0;mat[0]=mat[1]=mat[2]=mat[3]=1.0f;
  memset(lt,0,sizeof(lt));lt[0]=1;f=1.0f;for(j=1;j<5;j++)memcpy(&lt[j],&f,4);
  f=(NX(cx0)+NX(cx1))*0.5f;memcpy(&lt[13],&f,4);f=(NY(cy0)+NY(cy1))*0.5f;memcpy(&lt[14],&f,4);f=0.0f;memcpy(&lt[15],&f,4);
  f=1000.0f;memcpy(&lt[19],&f,4);f=1e-8f;memcpy(&lt[23],&f,4); /* range; attenuation 0, 0, 1e-8: about 4e8 at the quad (z 0.5), past 2^31 / 255 */
  ((HRESULT(__stdcall*)(void*,const void*))VT(dev,42))(dev,mat);
  ((HRESULT(__stdcall*)(void*,U32,const void*))VT(dev,44))(dev,0,lt);((F2)VT(dev,46))(dev,0,1);
  nv[0].x=NX(cx0);nv[0].y=NY(cy0);nv[1].x=NX(cx1);nv[1].y=NY(cy0);nv[2].x=NX(cx0);nv[2].y=NY(cy1);nv[3].x=NX(cx1);nv[3].y=NY(cy1);
  for(j=0;j<4;j++){nv[j].z=0.5f;nv[j].nx=0;nv[j].ny=0;nv[j].nz=-1.0f;nv[j].c=0xFFFFFFFFUL;}
  rs(137,1);rs(139,0);shader(0x52); /* LIGHTING on, AMBIENT 0; XYZ, NORMAL, DIFFUSE */
  begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,nv,sizeof(NV));end();
  rs(137,0);((F2)VT(dev,46))(dev,0,0);shader(0x42);
  expect("20d a point light 1e-8 quadratic, about 4e8 at the quad: white (.848 9b)",0xFFFFFF);}
 at("848 e");cell();
 {SV e[4];for(j=0;j<4;j++){e[j].z=0.5f;e[j].c=0xFF0000FFUL;e[j].s=0x80000000UL;e[j].u=e[j].v=0;}
  e[0].x=NX(cx0);e[0].y=NY(cy0);e[1].x=NX(cx1);e[1].y=NY(cy0);e[2].x=NX(cx0);e[2].y=NY(cy1);e[3].x=NX(cx1);e[3].y=NY(cy1);
  rs(140,3);rs(28,0);tss(0,1,2);tss(0,2,4|0x20);shader(0x1C2); /* FOGVERTEXMODE LINEAR, FOGENABLE off; COLOROP SELECTARG1 SPECULAR | ALPHAREPLICATE */
  begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,e,sizeof(SV));end();
  rs(140,0);tss(0,1,3);tss(0,2,2);shader(0x42);
  {U32 got=bb_pixel(px,py);say("  %-58s %06lX (want 808080; information: the engine's specular path)\n","20e unlit, FOGVERTEXMODE with fog off: specular alpha (9c)",got);}}
}
/* v2.30 (driver .849, REVIEW_848C): the build's own checks, after 20a-20e.
 * 21a XYZRHW | PSIZE | DIFFUSE (FVF 0x64), a triangle list (REVIEW_847A 7d): drawn (the FVF was refused and the draw left out).
 * 21b managed textures (REVIEW_848C 15a): 24 textures in D3DPOOL_MANAGED drawn in four rounds with ResourceManagerDiscardBytes(0) between
 *     them (every video copy evicted and made again under its handle, the old copy's DestroySurface after the new one's CreateSurfaceEx):
 *     every cell its texture's colour, and the HAL's "no slot" resolves (QueryPhases 796) unchanged; QueryPhases 915 the wipes it refused.
 * 21c two threads (REVIEW_848C 20a): a second device in this process, its thread at normal priority clearing and presenting for 3 s
 *     while this one draws, each thread giving up its time slice after every call (v2.31, T849 30b: at THREAD_PRIORITY_IDLE the second
 *     thread never ran on Windows 98 while this one spun, so the two never met in the lock); a pass needs calls from both threads and: the callback lock's takeovers (VX_D3D_CrashStats word 5) stay as they were, and every call of both answered */
typedef struct {float x,y,z,rhw,ps;U32 c;} PSV;
static volatile LONG t21_stop,t21_calls,t21_bad;static void *t21_dev;static DWORD t21_ms[4][2]; /* v2.35: 21c's loop parts, [part][sum, most] */
/* v2.33 (.854, REVIEW_852C 45c: the other thread completed no call in 3 s, none failed): where it waits. t21_at[]: the tick of each first
 * step, 0 not reached: [0] the thread started, [1] Clear entered, [2] Clear returned, [3] Present entered, [4] Present returned; t21_hr the
 * first Clear's and Present's answers */
static volatile DWORD t21_at[5],t21_hr[2];static int t21_kept; /* (review of .854: a thread still blocked keeps its device: released under it, its next call read a null device) */
static DWORD WINAPI t21_thread(LPVOID a) {int first=1;(void)a;t21_at[0]=GetTickCount();
 while(!t21_stop){HRESULT h;if(first)t21_at[1]=GetTickCount();h=((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(t21_dev,DEV_CLEAR))(t21_dev,0,0,1,0x00204060UL,1.0f,0);
  if(first){t21_at[2]=GetTickCount();t21_hr[0]=(DWORD)h;}
  if(h)InterlockedIncrement(&t21_bad);if(first)t21_at[3]=GetTickCount();h=((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(t21_dev,DEV_PRESENT))(t21_dev,0,0,0,0);
  if(first){t21_at[4]=GetTickCount();t21_hr[1]=(DWORD)h;first=0;}
  if(h)InterlockedIncrement(&t21_bad);InterlockedIncrement(&t21_calls);Sleep(0);}
 return 0;}
/* v2.31 (driver .850, REVIEW_849F 33d): case 23, texture churn, the standalone tester for GTA3's missing textures (33a: a DestroySurface
 * whose object lay where an earlier CreateSurfaceEx's did cleared that live texture's slot). 32 managed textures are kept; round after
 * round 96 more are made, drawn once (their video copies registered), released, and every managed video copy evicted
 * (ResourceManagerDiscardBytes); the 32 kept are drawn every round. Then each kept texture is drawn and read back, and the HAL's "no slot"
 * count (QueryPhases 796) and the tombstones (924-941) read: a pass is every cell its colour, no "no slot" added, and no slot cleared by
 * the pointer walk for another handle. Direct3D 8 decides whether an address is used again, so a pass proves less than a failure. VXDX8
 * TEXCHURN runs it alone for 60 s; the full run for 8 s. */
static int churn_only;
static void t_texchurn(DWORD ms) {
 enum {KEEP=32,TEMP=96};static void *keep[KEEP],*tmp[TEMP];static U32 kc[KEEP];static DWORD y0[944],y1[944];
 DWORD t0=GetTickCount(),rounds=0,made=0,tfail=0;int j,bad=0,ok;VTX q[4];int k;
 if(!qp){skip("23 texture churn (.850 33d)","VX_D3D_QueryPhases not found");return;}
 for(j=0;j<KEEP;j++){LR lr;U32 x,y;keep[j]=0;kc[j]=((U32)(j*53+70)&255)<<16|((U32)(j*29+30)&255)<<8|((U32)(j*101+60)&255);
  if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,32,32,1,0,21,1,&keep[j])||!keep[j]){keep[j]=0;continue;}
  if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(keep[j],TEX_LOCK))(keep[j],0,&lr,0,0)){rel(keep[j]);keep[j]=0;continue;}
  for(y=0;y<32;y++)for(x=0;x<32;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFF000000UL|kc[j];((F1)VT(keep[j],TEX_UNLOCK))(keep[j],0);}
 for(j=0;j<KEEP;j++)if(!keep[j]){skip("23 texture churn (.850 33d)","CreateTexture (MANAGED) failed");for(k=0;k<KEEP;k++)rel(keep[k]);return;}
 qp(y0,944);
 tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);shader(0x142);
 q[0].x=NX(4);q[0].y=NY(4);q[1].x=NX(12);q[1].y=NY(4);q[2].x=NX(4);q[2].y=NY(12);q[3].x=NX(12);q[3].y=NY(12);
 q[0].u=0;q[0].v=0;q[1].u=1;q[1].v=0;q[2].u=0;q[2].v=1;q[3].u=1;q[3].v=1;for(k=0;k<4;k++){q[k].z=0.5f;q[k].c=0xFFFFFFFFUL;}
 while(GetTickCount()-t0<ms){
  if(GetAsyncKeyState(VK_ESCAPE)&0x8000)break;
  for(j=0;j<TEMP;j++){LR lr;tmp[j]=0;
   if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,16<<(j&2),16<<(j&2),1,0,21,1,&tmp[j])||!tmp[j]){tmp[j]=0;tfail++;continue;}
   if(!((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tmp[j],TEX_LOCK))(tmp[j],0,&lr,0,0)){((U32*)lr.bits)[0]=0xFF808080UL;((F1)VT(tmp[j],TEX_UNLOCK))(tmp[j],0);}
   made++;((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tmp[j]);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VTX));end();}
  ((F2)VT(dev,DEV_SETTEX))(dev,0,0);
  for(j=TEMP-1;j>=0;j-=2)rel(tmp[j]); /* released out of the order they were made, so freed objects and new ones interleave */
  for(j=TEMP-2;j>=0;j-=2)rel(tmp[j]);
  ((HRESULT(__stdcall*)(void*,U32))VT(dev,5))(dev,0); /* ResourceManagerDiscardBytes(0) */
  for(j=0;j<KEEP;j++){((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)keep[j]);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VTX));end();}
  ((F2)VT(dev,DEV_SETTEX))(dev,0,0);rounds++;}
 ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,BG,1.0f,0);
 {int c0=cell_n;cell_n=0;
  for(j=0;j<KEEP;j++){VTX r[4];cell();((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)keep[j]);
   r[0].x=NX(cx0);r[0].y=NY(cy0);r[0].u=0;r[0].v=0;r[1].x=NX(cx1);r[1].y=NY(cy0);r[1].u=1;r[1].v=0;r[2].x=NX(cx0);r[2].y=NY(cy1);r[2].u=0;r[2].v=1;r[3].x=NX(cx1);r[3].y=NY(cy1);r[3].u=1;r[3].v=1;
   for(k=0;k<4;k++){r[k].z=0.5f;r[k].c=0xFFFFFFFFUL;}
   begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,r,sizeof(VTX));end();
   {U32 got=bb_pixel(px,py);if(!near_rgb(got,kc[j])){bad++;if(bad<=4)say("  23 texture %d: %06lX (want %06lX)\n",j,got,kc[j]);}}}
  cell_n=c0;}
 ((F2)VT(dev,DEV_SETTEX))(dev,0,0);tss(0,1,3);shader(0x42);
 qp(y1,944);
 {DWORD ns=0;for(k=0;k<10;k++)ns+=y1[924+k]-y0[924+k];
  ok=!bad&&y1[796]==y0[796]&&y1[926]==y0[926]&&!ns;if(!ok)fails++;
  say("  %-58s %s: %lu rounds, %lu textures made (%lu refused), %d of %d kept textures wrong; no-slot draws %lu -> %lu; tombstones: written %lu, draws with none %lu, cleared by the pointer walk %lu, by the handle fallback %lu; the pointer walk passed over %lu slots of another handle\n",
   "23 texture churn (.850 33d)",ok?"ok":"WRONG",rounds,made,tfail,bad,KEEP,y0[796],y1[796],y1[941]-y0[941],y1[924]-y0[924],y1[926]-y0[926],y1[927]-y0[927],y1[939]-y0[939]);
  if(y1[934]&&ns)say("     the last no-slot handle %lu: why %lu, by handle %lu, offset+1 %08lX\n",y1[934],y1[935],y1[936],y1[937]);}
 for(j=0;j<KEEP;j++)rel(keep[j]);
}
static void t_849(void) {
 int j;
 at("849 a");cell();
 {PSV v[6];float x0=(float)cx0,y0=(float)cy0,x1=(float)cx1,y1=(float)cy1;float xs[6],ys[6];HRESULT hr;
  xs[0]=x0;ys[0]=y0;xs[1]=x1;ys[1]=y0;xs[2]=x0;ys[2]=y1;xs[3]=x1;ys[3]=y0;xs[4]=x1;ys[4]=y1;xs[5]=x0;ys[5]=y1;
  for(j=0;j<6;j++){v[j].x=xs[j];v[j].y=ys[j];v[j].z=0.5f;v[j].rhw=1.0f;v[j].ps=1.0f;v[j].c=0xFF00C0FFUL;}
  shader(0x64);begin();hr=((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,4,2,v,sizeof(PSV));end();shader(0x42);
  if(hr)say("  21a DrawPrimitiveUP %08lX\n",(U32)hr);
  expect("21a XYZRHW | PSIZE | DIFFUSE triangle list: drawn (.849 7d)",0x00C0FF);}
 at("849 b");
 {void *tx[24];static DWORD y0[924],y1[924];int round,ok=1,made=0;U32 col[24];
  for(j=0;j<24;j++){LR lr;U32 x,y;tx[j]=0;col[j]=((U32)(j*37+40)&255)<<16|((U32)(j*91+20)&255)<<8|((U32)(j*53+90)&255);
   if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&tx[j])||!tx[j]){tx[j]=0;continue;}
   if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tx[j],TEX_LOCK))(tx[j],0,&lr,0,0)){rel(tx[j]);tx[j]=0;continue;}
   for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFF000000UL|col[j];((F1)VT(tx[j],TEX_UNLOCK))(tx[j],0);made++;}
  if(made<24){skip("21b managed textures, evicted and drawn again (.849 15a)","CreateTexture (MANAGED) failed");}
  else{int bad=0;if(qp)qp(y0,924);
   tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);shader(0x142);
   for(round=0;round<4;round++){int c0=cell_n;
    ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,BG,1.0f,0);cell_n=0;
    for(j=0;j<24;j++){VTX q[4];int k;cell();((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tx[j]);
     q[0].x=NX(cx0);q[0].y=NY(cy0);q[0].u=0;q[0].v=0;q[1].x=NX(cx1);q[1].y=NY(cy0);q[1].u=1;q[1].v=0;q[2].x=NX(cx0);q[2].y=NY(cy1);q[2].u=0;q[2].v=1;q[3].x=NX(cx1);q[3].y=NY(cy1);q[3].u=1;q[3].v=1;
     for(k=0;k<4;k++){q[k].z=0.5f;q[k].c=0xFFFFFFFFUL;}
     begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VTX));end();
     {U32 got=bb_pixel(px,py);if(!near_rgb(got,col[j])){bad++;if(bad<=4)say("  21b round %d texture %d: %06lX (want %06lX)\n",round,j,got,col[j]);}}}
    cell_n=c0;
    ((HRESULT(__stdcall*)(void*,U32))VT(dev,5))(dev,0);} /* ResourceManagerDiscardBytes(0): every managed video copy evicted */
   ((F2)VT(dev,DEV_SETTEX))(dev,0,0);tss(0,1,3);shader(0x42);
   if(qp)qp(y1,924);
   ok=!bad&&(!qp||y1[796]==y0[796]);if(!ok)fails++;
   say("  %-58s %s: %d cells wrong; no-slot resolves %lu -> %lu; handle wipes refused (QueryPhases 915) %lu\n","21b 24 managed textures, 4 rounds evicted (.849 15a)",ok?"ok":"WRONG",bad,qp?y0[796]:0,qp?y1[796]:0,qp?y1[915]:0);}
  for(j=0;j<24;j++)rel(tx[j]);}
 at("849 c");
 {static DWORD (WINAPI *cst)(DWORD *,DWORD);HMODULE h=GetModuleHandle("VXDDRAW.DLL");DWORD a[22],b[22];HWND w2;PP pp;HRESULT hr;HANDLE th;U32 drawn=0,dbad=0,t0;
  if(!cst&&h)cst=(DWORD (WINAPI *)(DWORD *,DWORD))GetProcAddress(h,"VX_D3D_CrashStats");
  w2=CreateWindow("VXDX8","VXDX8 21c",WS_OVERLAPPED,0,0,80,80,0,0,GetModuleHandle(0),0);
  memset(&pp,0,sizeof(pp));pp.bw=64;pp.bh=64;pp.bfmt=bbfmt;pp.bcount=1;pp.swap=3;pp.wnd=w2;pp.windowed=1;
  t21_dev=0;hr=w2?((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,w2,0x20,&pp,&t21_dev):1;
  if(hr||!t21_dev||!cst){skip("21c two threads in the callback lock (.849 20a)",!cst?"VX_D3D_CrashStats not found":"the second device could not be made");if(t21_dev)rel(t21_dev);t21_dev=0;}
  else{V v[6];memset(a,0,sizeof(a));memset(b,0,sizeof(b));cst(a,22);t21_stop=0;t21_calls=0;t21_bad=0;
   memset((void*)t21_at,0,sizeof(t21_at));t21_hr[0]=t21_hr[1]=0xFFFFFFFFUL;
   {DWORD tid=0;t0=GetTickCount();th=CreateThread(0,0,t21_thread,0,0,&tid);} /* v2.34 (T854, "started -1 ... no thread" on every board): Windows 95 and 98 refuse CreateThread with no thread id pointer, so 21c never had its second thread (a tester fault since v2.29) */
   cell();q_list(v,0xC0C000);
   /* v2.32 (.852, REVIEW_850C 40f): messages pumped between draws (the second device's window is this thread's: its Clear / Present waited
    * the whole 3 s for a thread that never read its queue, a tester fault) */
   /* v2.35 (.858, REVIEW_857B 56e: under software vertex processing this thread drew 32 times in 3 s while the other presented 75,197):
    * each part of the loop timed (BeginScene, the draw, EndScene, the message pump), the most and the sum, and the driver's refusals */
   memset(t21_ms,0,sizeof(t21_ms));
   while(GetTickCount()-t0<3000UL){MSG m;DWORD u0=GetTickCount(),u1,u2,u3,u4;begin();u1=GetTickCount();if(((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,4,2,v,sizeof(V)))dbad++;u2=GetTickCount();end();u3=GetTickCount();drawn++;
    while(PeekMessage(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}u4=GetTickCount();
    {DWORD dt[4];int q;dt[0]=u1-u0;dt[1]=u2-u1;dt[2]=u3-u2;dt[3]=u4-u3;for(q=0;q<4;q++){t21_ms[q][0]+=dt[q];if(dt[q]>t21_ms[q][1])t21_ms[q][1]=dt[q];}}Sleep(0);}
   t21_stop=1;{DWORD wr=th?WaitForSingleObject(th,5000):0xFFFFFFFFUL,k;DWORD st[22];
    say("  21c the other thread (v2.33, 45c), ms after it was made: started %ld, Clear entered %ld, returned %ld (%08lX), Present entered %ld, returned %ld (%08lX) ms (-1: not reached); %s\n",
     t21_at[0]?(long)(t21_at[0]-t0):-1L,t21_at[1]?(long)(t21_at[1]-t0):-1L,t21_at[2]?(long)(t21_at[2]-t0):-1L,t21_hr[0],t21_at[3]?(long)(t21_at[3]-t0):-1L,t21_at[4]?(long)(t21_at[4]-t0):-1L,t21_hr[1],
     wr==WAIT_OBJECT_0?"it ended when told":wr==WAIT_TIMEOUT?"it did NOT end within 5 s of being told (still blocked)":"no thread");
    memset(st,0,sizeof(st));cst(st,22);say("  21c the driver's crash stats after the wait:");for(k=0;k<22;k++)say(" %lX",st[k]);say("\n");
    if(th)CloseHandle(th);
    if(wr==WAIT_TIMEOUT){say("  21c the second device kept (not released: its thread is still inside a call on it)\n");t21_bad++;t21_kept=1;}}
   cst(b,22);if(!t21_kept){rel(t21_dev);t21_dev=0;}
   say("  21c this thread's time in ms (sum / most): BeginScene %lu / %lu, the draw %lu / %lu, EndScene %lu / %lu, the message pump %lu / %lu; the driver refused %lu calls (WASSTILLDRAWING: the lock held)\n",
    t21_ms[0][0],t21_ms[0][1],t21_ms[1][0],t21_ms[1][1],t21_ms[2][0],t21_ms[2][1],t21_ms[3][0],t21_ms[3][1],b[4]-a[4]);
   {const int ok=b[5]==a[5]&&!dbad&&!t21_bad&&t21_calls>0&&drawn>0;if(!ok)fails++; /* v2.36 (REVIEW_858A 57d): no fairness rule (Windows 98's scheduling, not the driver) */
    say("  %-58s %s: takeovers %lu -> %lu; this thread %lu draws (%lu failed), the other %ld clear+present (%ld failed)\n","21c two threads in the callback lock (.849 20a)",ok?"ok":"WRONG",a[5],b[5],drawn,dbad,t21_calls,t21_bad);}
   expect("21c the draws of this thread shown",0xC0C000);}
  if(w2&&!t21_kept)DestroyWindow(w2);} /* (a kept device keeps its window) */
}
/* v1.6: one texture: every level a colour of its own (lvcol), read at the levels the quad sizes pick */
static int tex_only,ps_only,vs_only,gu_only,psgen_only; /* v2.17: gu_only GIVEUP; v2.40: psgen_only PSGEN */
/* v2.0 (driver .805): VXDX8 PS: Direct3D 8 pixel shaders, stage 1 (run it after VXREG PS ON: the driver offers ps.1.1 only then). Every
 * shader of vx_ps_cases.h is created from its tokens and drawn on a square with three one-colour textures, a diffuse and a specular
 * colour and two constants; the pixel must be what the reference in that file works out from the tokens. A shader stage 1 does not
 * draw yet must leave the background (its draws are left out, never drawn wrong). */
#include "vx_ps_cases.h"
#include "vx_psgen_cases.h" /* v2.40 (driver .864, REVIEW_860E 66d): the generator's drawable forms */
typedef struct {float x,y,z;U32 c,s;float u,v;} PV;
static U32 ps_byte(float f) {int v;if(f<0)f=0;if(f>1)f=1;v=(int)(f*255.0f+0.5f);return (U32)v;}
static void ps_f4(U32 argb,float o[4]) {o[0]=(float)((argb>>16)&255)/255.0f;o[1]=(float)((argb>>8)&255)/255.0f;o[2]=(float)(argb&255)/255.0f;o[3]=(float)(argb>>24)/255.0f;}
/* v2.35 (driver .858): texm3x3 (the ocean and lake water): tex t0 a one-colour normal map (FF8080FF: t0_bx2 about (0, 0, 1)), the rows on
 * coordinate sets 1-3 (three floats; four for vspec, the eye vector in w), stage 3 a cube map of six one-colour faces (+X red, -X green,
 * +Y blue, -Y yellow, +Z magenta, -Z cyan), point sampled; mov r0, t3. The face each case must read: rows (z, y, x): +X; rows (-z, y, x):
 * -X; spec with c0 (0.8, 0, 0.6) and the rows the identity: the reflection (-0.8, 0, 0.6), -X; vspec with the eye vector (1, 0, 1.8):
 * (-1, 0, 1.8), +Z (its N.E is 1.8: a result held to 1 between instructions would read -X). Where the chip has no four-float sets yet
 * (QueryPhases 922 is 0: the VX900 until VXPSQ F) vspec is left out: the background */
static void ps_hal_line(void); /* v2.38 */
static void t_ps_m3(void) {
 static const U32 fcol[6]={0xFFFF0000UL,0xFF00FF00UL,0xFF0000FFUL,0xFFFFFF00UL,0xFFFF00FFUL,0xFF00FFFFUL};
 static const struct {int kind;float row[3][4];float e[4];U32 want;const char *name;} mc[4]={
  {74,{{0,0,1,0},{0,1,0,0},{1,0,0,0}},{0,0,0,0},0xFF0000UL,"texm3x3tex t3, t0_bx2, rows (z, y, x): +X (red)"},
  {74,{{0,0,-1,0},{0,1,0,0},{1,0,0,0}},{0,0,0,0},0x00FF00UL,"texm3x3tex t3, t0_bx2, rows (-z, y, x): -X (green)"},
  {76,{{1,0,0,0},{0,1,0,0},{0,0,1,0}},{0.8f,0,0.6f,0},0x00FF00UL,"texm3x3spec t3, t0_bx2, c0 (0.8, 0, 0.6): -X (green)"},
  {77,{{1,0,0,1.0f},{0,1,0,0},{0,0,1,1.8f}},{0,0,0,0},0xFF00FFUL,"texm3x3vspec t3, t0_bx2, eye (1, 0, 1.8): +Z (magenta)"}};
 void *nm=0,*cube=0;LR lr;U32 x,y,f,c;HRESULT hr;
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&nm)||!nm||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(nm,TEX_LOCK))(nm,0,&lr,0,0)){say("  14 texm3x3: the normal map not made WRONG\n");fails++;rel(nm);return;}
 for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFF8080FFUL;((F1)VT(nm,TEX_UNLOCK))(nm,0);
 {void *sys=0; /* v2.36: a system-memory cube loaded into a video-memory one by UpdateTexture (case 17's proven path; v2.35's managed cube) */
  hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATECUBE))(dev,32,1,0,21,2,&sys);
  if(!hr&&sys)hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATECUBE))(dev,32,1,0,21,0,&cube);
  if(hr||!cube||!sys){say("  14 texm3x3: CreateCubeTexture 32, A8R8G8B8 (system memory, then video memory): %08lX WRONG\n",(U32)hr);fails++;rel(nm);rel(sys);rel(cube);return;}
  for(f=0;f<6;f++){if(((HRESULT(__stdcall*)(void*,U32,U32,LR*,void*,U32))VT(sys,16))(sys,f,0,&lr,0,0)){say("  14 texm3x3: cube face %lu not locked WRONG\n",f);fails++;rel(nm);rel(sys);rel(cube);return;}
   for(y=0;y<32;y++)for(x=0;x<32;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=fcol[f];((HRESULT(__stdcall*)(void*,U32,U32))VT(sys,17))(sys,f,0);}
  hr=((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_UPDATETEX))(dev,sys,cube);rel(sys);
  if(hr){say("  14 texm3x3: UpdateTexture (cube) %08lX WRONG\n",(U32)hr);fails++;rel(nm);rel(cube);return;}}
 for(c=0;c<5;c++){const int tlc=c==4,mi=tlc?3:(int)c; /* v2.47 (.878, OCEAN_877 92d, RESPONSE_878 94e): a fifth pass, vspec from untransformed XYZ | DIFFUSE | TEX4 (2 / 4 / 4 / 4: 3DMark 2001's ocean, FVF A80442), identity matrices: the driver's T&L on the hardware-processing device */
  unsigned long tk[24];U32 n=0,h=0,k,fvf,stride,sz=mc[mi].kind==77?4:3;float vb[4*20];char what[200];int j;
  tk[n++]=PSV;tk[n++]=66;tk[n++]=PD(3,0,0xF,0);tk[n++]=73;tk[n++]=PD(3,1,0xF,0);tk[n++]=PS_(3,0,0xE4,4);tk[n++]=73;tk[n++]=PD(3,2,0xF,0);tk[n++]=PS_(3,0,0xE4,4);
  tk[n++]=(unsigned long)mc[mi].kind;tk[n++]=PD(3,3,0xF,0);tk[n++]=PS_(3,0,0xE4,4);if(mc[mi].kind==76)tk[n++]=PSRC(2,0);
  tk[n++]=1;tk[n++]=PD(0,0,0xF,0);tk[n++]=PSRC(3,3);tk[n++]=PSE;
  hr=((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)tk,&h);
  if(hr||!h){say("  14 %s: CreatePixelShader %08lX WRONG (four textures offered: MaxSimultaneousTextures)\n",mc[mi].name,(U32)hr);fails++;cell_n++;continue;}
  for(k=0;k<4;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,k==0?(U32)nm:k==3?(U32)cube:0);tss(k,11,k);tss(k,16,1);tss(k,17,1);tss(k,18,0);}
  ((HRESULT(__stdcall*)(void*,U32,const void*,U32))VT(dev,91))(dev,0,mc[mi].e,1); /* c0 */
  ((F1)VT(dev,88))(dev,h);cell();
  stride=4*(4+2+2+3*sz);fvf=0x004|0x040|0x080|0x400|(sz==4?((2UL<<18)|(2UL<<20)|(2UL<<22)):((1UL<<18)|(1UL<<20)|(1UL<<22)));
  if(tlc){stride=4*(3+1+2+3*sz);fvf=0x002|0x040|0x400|(2UL<<18)|(2UL<<20)|(2UL<<22);
   for(j=0;j<4;j++){float *q=vb+j*(stride/4);U32 r;q[0]=NX((j&1)?cx1:cx0);q[1]=NY((j&2)?cy1:cy0);q[2]=0.5f;((U32*)q)[3]=0xFFFFFFFFUL;q[4]=(float)(j&1);q[5]=(float)(j>>1);
    for(r=0;r<3;r++)for(k=0;k<sz;k++)q[6+r*sz+k]=mc[mi].row[r][k];}}
  else for(j=0;j<4;j++){float *q=vb+j*(stride/4);U32 r;q[0]=(j&1)?cx1:cx0;q[1]=(j&2)?cy1:cy0;q[2]=0.5f;q[3]=1.0f;((U32*)q)[4]=0xFFFFFFFFUL;((U32*)q)[5]=0;q[6]=(float)(j&1);q[7]=(float)(j>>1);
   for(r=0;r<3;r++)for(k=0;k<sz;k++)q[8+r*sz+k]=mc[mi].row[r][k];}
  shader(fvf);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,vb,stride);end();
  ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,h);
  if(tlc)sprintf(what,"14 %s, untransformed (T&L: 2/4/4/4, .878 ocean)",mc[mi].name);else sprintf(what,"14 %s (%s)",mc[mi].name,mc[mi].kind==76?".873, VIA's T03 template":mc[mi].kind==77?".875, VIA's T05 template":".858");expect(what,mc[mi].want); /* v2.45 (.875, REVIEW_874B 87a.2): spec and vspec drawn */
  {static DWORD z[1087];if(qp&&qp(z,1087)==1087){ /* v2.36 (REVIEW_858A 57b): the driver's word on the draw */
    say("     the driver: textures not sampled %lu (the last: unit %lu stage %lu, handle %lu, described as format %lu); wide packets %lu",z[1029],z[1026]>>8,z[1026]&255,z[1027],z[1028],z[1082]);
    if(z[1082])say("; the last: s3 %05lX units %lu unit 1's layout %lu TAU %lu %08lX %08lX %08lX %08lX 01/90 %06lX 91 %lX 93 %lX 95 %lX, unit 0 at %08lX format %lu, unit 1 at %08lX format %lu, unit 2 at %08lX format %lu, unit 3 at %08lX format %lu, %lu instructions; vertex 0:",
     z[1047],z[1048],z[1049],z[1050],z[1051],z[1052],z[1076],z[1077],z[1053],z[1054],z[1055],z[1056],z[1057],z[1058],z[1059],z[1060],z[1078],z[1079],z[1080],z[1081],z[1061]);
    if(z[1082]){int q2;for(q2=0;q2<14;q2++)say(" %08lX",z[1062+q2]);}say("\n");} /* v2.46 (.877, REVIEW_877A 3): TAU 2-3 and units 2-3 (1076-1081), 14 vertex words */ps_hal_line();}}
 for(c=0;c<4;c++)((F2)VT(dev,DEV_SETTEX))(dev,c,0);
 rel(nm);rel(cube);
}
/* v2.37 (driver .860, REVIEW_859A 59b a): fixed function with four textures on four active stages: stage 0 SELECTARG1 TEXTURE (80FF80),
 * stages 1-3 MODULATE (TEXTURE, CURRENT) with FFFF00, FF00FF and 000000. Drawn with three stages: 800000; with four: 000000; left out: the
 * background. ValidateDevice's answer printed (want D3DERR_TOOMANYOPERATIONS, 8876081D, where four stages are offered); not counted as
 * wrong (the case tells which way the device went) */
static void t_ff4(void) {
 static const U32 col[4]={0xFF80FF80UL,0xFFFFFF00UL,0xFFFF00FFUL,0xFF000000UL};void *tx[4]={0,0,0,0};U32 k,x,y,passes=0,got,hr3=0;LR lr;HRESULT vh;PV q[4];int j;
 static DWORD w0[1087],w1[1087];int have=qp&&qp(w0,1087)==1087;
 for(k=0;k<4;k++){if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&tx[k])||!tx[k]||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tx[k],TEX_LOCK))(tx[k],0,&lr,0,0)){say("  14 four stages: texture %lu not made WRONG\n",k);fails++;for(k=0;k<4;k++)rel(tx[k]);return;}
  for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=col[k];((F1)VT(tx[k],TEX_UNLOCK))(tx[k],0);}
 for(k=0;k<4;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,(U32)tx[k]);tss(k,11,0);tss(k,16,1);tss(k,17,1);tss(k,18,0);
  if(!k){tss(0,1,2);tss(0,2,2);}else{if(((HRESULT(__stdcall*)(void*,U32,U32,U32))VT(dev,DEV_SETTSS))(dev,k,1,4))hr3|=1U<<k;tss(k,2,2);tss(k,3,1);}tss(k,4,2);tss(k,5,2);}
 vh=((HRESULT(__stdcall*)(void*,U32*))VT(dev,64))(dev,&passes);
 cell();for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=(float)(j&1);q[j].v=(float)(j>>1);}
 shader(0x1C2);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();
 got=bb_pixel(px,py);
 for(k=0;k<4;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,0);tss(k,1,k?1:4);tss(k,4,k?1:2);rel(tx[k]);}
 say("  14 fixed function, four textures on four active stages (v2.37, 59b): ValidateDevice %08lX (%lu passes)%s; drawn %06lX: %s\n",(U32)vh,passes,hr3?" (SetTextureStageState refused for a stage)":"",got,
  near_rgb(got,0x800000UL)?"its first three stages (.860's rule)":near_rgb(got,0x000000UL)?"all four stages":near_rgb(got,BG&0xFFFFFFUL)?"LEFT OUT":"something else");
ps_hal_line(); /* v2.38 */
 if(have&&qp(w1,1087)==1087){say("     the driver: template builds that capped a fourth stage at three %lu -> %lu; blend stages offered %s\n",w0[1085],w1[1085],w1[1086]?"4":"3");
  if(w1[1086]&&!near_rgb(got,0x000000UL)){say("     WRONG: four stages offered, the draw is not all four (v2.48, .883 R10-188)\n");fails++;}}
}
/* v2.48 (driver .883, R10-188): four MODULATE stages in one pass against three stages and a second pass (DESTCOLOR x ZERO) with the fourth
 * texture: textures FFFFFF, FFFF80, FF80FF, 80FFFF; stage 0 SELECTARG1, stages 1-3 MODULATE. Both must give 808080 (three stages alone:
 * FF8080). Each drawn 200 times, timed (information). Then (R10-196) the four-stage draw with WRAP0 (u, the set every stage reads) on: the driver leaves a wide draw
 * with WRAP out (QueryPhases 1150 counts it); judged: the count grew, and the picture is the background or 808080, not something else. */
static void ff4m_draw(int n) {PV q[4];int j,i;
 for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=(float)(j&1);q[j].v=(float)(j>>1);}
 begin();for(i=0;i<n;i++)((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();}
static void ff4m_stages(int ns) {U32 k;for(k=0;k<4;k++){if((int)k>=ns){tss(k,1,1);tss(k,4,1);continue;}tss(k,11,0);tss(k,16,1);tss(k,17,1);tss(k,18,0);
  if(!k){tss(0,1,2);tss(0,2,2);}else{tss(k,1,4);tss(k,2,2);tss(k,3,1);}tss(k,4,2);tss(k,5,2);}}
static void t_ff4m(void) {
 static const U32 col[4]={0xFFFFFFFFUL,0xFFFFFF80UL,0xFFFF80FFUL,0xFF80FFFFUL};void *tx[4]={0,0,0,0};U32 k,x,y,g1,g2,passes=0;LR lr;HRESULT vh;
 LARGE_INTEGER f,a,b,c2;double t1,t2;
 for(k=0;k<4;k++){if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&tx[k])||!tx[k]||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tx[k],TEX_LOCK))(tx[k],0,&lr,0,0)){say("  14 four MODULATE stages: texture %lu not made WRONG\n",k);fails++;for(k=0;k<4;k++)rel(tx[k]);return;}
  for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=col[k];((F1)VT(tx[k],TEX_UNLOCK))(tx[k],0);}
 QueryPerformanceFrequency(&f);shader(0x1C2);
 /* one pass, four stages */
 for(k=0;k<4;k++)((F2)VT(dev,DEV_SETTEX))(dev,k,(U32)tx[k]);ff4m_stages(4);
 vh=((HRESULT(__stdcall*)(void*,U32*))VT(dev,64))(dev,&passes);
 cell();QueryPerformanceCounter(&a);ff4m_draw(200);g1=bb_pixel(px,py);QueryPerformanceCounter(&b);t1=(double)(b.QuadPart-a.QuadPart)*1000.0/(double)f.QuadPart;
 /* three stages, then the fourth texture by blending */
 cell();QueryPerformanceCounter(&a);ff4m_stages(3);((F2)VT(dev,DEV_SETTEX))(dev,3,0);ff4m_draw(200);
 ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tx[3]);((F2)VT(dev,DEV_SETTEX))(dev,1,0);((F2)VT(dev,DEV_SETTEX))(dev,2,0);ff4m_stages(1);
 rs(27,1);rs(19,9);rs(20,1);ff4m_draw(1);rs(27,0);rs(19,2);rs(20,1);
 g2=bb_pixel(px,py);QueryPerformanceCounter(&c2);t2=(double)(c2.QuadPart-a.QuadPart)*1000.0/(double)f.QuadPart;
 say("  14 four MODULATE stages (v2.48, .883 R10-188): ValidateDevice %08lX (%lu passes); one pass %06lX (%.2f ms for 200), three stages and a pass %06lX (%.2f ms): %s\n",
  (U32)vh,passes,g1,t1,g2,t2,near_rgb(g1,0x808080UL)&&near_rgb(g2,0x808080UL)?"ok":"WRONG");
 if(!near_rgb(g1,0x808080UL)||!near_rgb(g2,0x808080UL)){say("     want 808080 for both (three stages alone: FF8080)\n");fails++;}
 /* .885 (R10-196 finished): the WRAP case is t_ff4w, judged by its picture */
 for(k=0;k<4;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,0);tss(k,1,k?1:4);tss(k,4,k?1:2);rel(tx[k]);}
}
/* v2.50 (driver .885, R10-196 finished): WRAP0 on the four-stage (wide) draw, judged by the picture. Texture 0 a horizontal red ramp
 * (red = 4x), textures 1-3 white (MODULATE by white changes nothing); the quad's u runs 0.1 .. 0.7, so with WRAP0 the shortest way
 * crosses the seam (the middle samples u 0.9, E4) and without it u 0.4 (64): both away from the seam (review of .885). The reference is the same draw on three
 * stages (the plain form, whose wrap was proven in .730); the four-stage draw with WRAP0 must match it, and differ from the one without */
static void ff4w_draw(void) {PV q[4];int j;
 for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=(j&1)?0.7f:0.1f;q[j].v=(float)(j>>1);}
 begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();}
static void t_ff4w(void) {
 void *tx[4]={0,0,0,0};U32 k,x,y,g3,g4,gn;LR lr;static DWORD z0[1152],z1[1152];int have,ok;
 for(k=0;k<4;k++){if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&tx[k])||!tx[k]||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tx[k],TEX_LOCK))(tx[k],0,&lr,0,0)){say("  14 four stages, WRAP0 picture: texture %lu not made WRONG\n",k);fails++;for(k=0;k<4;k++)rel(tx[k]);return;}
  for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=k?0xFFFFFFFFUL:(0xFF000000UL|((x*4UL)<<16));((F1)VT(tx[k],TEX_UNLOCK))(tx[k],0);}
 have=qp&&qp(z0,1152)==1152;shader(0x1C2);
 for(k=0;k<4;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,(U32)tx[k]);tss(k,13,1);tss(k,14,1);} /* ADDRESSU / V WRAP */
 ff4m_stages(3);((F2)VT(dev,DEV_SETTEX))(dev,3,0);rs(128,1);cell();ff4w_draw();g3=bb_pixel(px,py);
 ((F2)VT(dev,DEV_SETTEX))(dev,3,(U32)tx[3]);ff4m_stages(4);cell();ff4w_draw();g4=bb_pixel(px,py);rs(128,0);
 cell();ff4w_draw();gn=bb_pixel(px,py);
 ok=near_rgb(g4,g3)&&!near_rgb(g3,gn);
 if(have&&qp(z1,1152)==1152){ok=ok&&z1[1151]>z0[1151];say("  14 four stages, WRAP0 picture (v2.50, .885 R10-196): three stages %06lX, four %06lX, four without WRAP %06lX; wide draws with WRAP %lu -> %lu: %s\n",g3,g4,gn,(U32)z0[1151],(U32)z1[1151],ok?"ok":"WRONG");}
 else say("  14 four stages, WRAP0 picture (v2.50): three stages %06lX, four %06lX, four without WRAP %06lX (a HAL older than .885): %s\n",g3,g4,gn,ok?"ok":"WRONG");
 if(!ok)fails++;
 for(k=0;k<4;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,0);tss(k,1,k?1:4);tss(k,4,k?1:2);rel(tx[k]);}
}
/* v2.38 (driver .861, REVIEW_859B 60c: T859's software pass lost all five after texm3x3 drew): the bump formats run before and after the
 * texm3x3 cases, each followed by the driver's line (primitives left out, the last failure and its opcode, the vertex source it last saw) */
static void ps_hal_line(void) {
 struct {DWORD cb,version,enabled,creates,dp2,legacy,rs,last_cb,last_hr,last_op,last_off,packets,dropped,drop_why,lost_why,lost_value,lost_count,build,batched,recovered,drop_state[8];} st;
 static DWORD last_dropped=0xFFFFFFFFUL,last_packets,last_lost=0xFFFFFFFFUL;static DWORD z[488];
 memset(&st,0,sizeof(st));st.cb=sizeof(st);if(!qst||!qst(&st))return;
 say("     the driver: left out %lu (%+ld), packets %+ld, the last failure %08lX at opcode %lu (callback %lu)",(U32)st.dropped,last_dropped==0xFFFFFFFFUL?0L:(long)(st.dropped-last_dropped),last_dropped==0xFFFFFFFFUL?0L:(long)(st.packets-last_packets),(U32)st.last_hr,(U32)st.last_op,(U32)st.last_cb);
 {const int grew=last_dropped!=0xFFFFFFFFUL&&st.dropped!=last_dropped;last_dropped=st.dropped;last_packets=st.packets;
 if(qp&&qp(z,488)==488){int k;say("; the vertex source (480-487):");for(k=480;k<488;k++)say(" %08lX",(U32)z[k]);
  if(grew){say("\n     left out here: the bad-vertex record (366-383, REVIEW_860B 63c b):");for(k=366;k<384;k++)say(" %08lX",(U32)z[k]);}}}
 if(last_lost!=0xFFFFFFFFUL&&st.lost_count!=last_lost)say("\n     the context LOST here (v2.42, REVIEW_865B 71d): losses %lu (+%lu), the last why %lX value %08lX",(U32)st.lost_count,(U32)(st.lost_count-last_lost),(U32)st.lost_why,(U32)st.lost_value);
 last_lost=st.lost_count;
 { /* v2.43 (driver .867, REVIEW_866B 75b: the draws lost after vspec were a give-up, not a context loss, and Direct3D 8 is answered DD_OK
    * while 3D is held (A2)): the VxD's give-up words (BC 450: owners gone, given back, given up now) and the A2 counts (QueryPhases
    * 783-784), printed where they change, so a hang shows on the case that caused it */
  static DWORD lg[3]={0xFFFFFFFFUL,0,0},la[2];static DWORD qa[785];DWORD i5[2],o5[8],g5=0,a0=0,a1=0;HANDLE h5=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);
  memset(o5,0,sizeof(o5));i5[0]=0xBC;i5[1]=0x450;if(h5!=INVALID_HANDLE_VALUE){DeviceIoControl(h5,0x85500022UL,i5,8,o5,32,&g5,0);CloseHandle(h5);}
  if(qp&&qp(qa,785)==785){a0=qa[783];a1=qa[784];}
  if(lg[0]!=0xFFFFFFFFUL&&(o5[2]!=lg[0]||o5[3]!=lg[1]||o5[6]!=lg[2]||a0!=la[0]||a1!=la[1]))
   say("\n     3D GIVE-UP here (v2.43, 75b): owners gone %lu, given back %lu, given up now %lu; Direct3D 8 calls answered DD_OK while held %lu (+%lu), their draws dropped %lu (+%lu)",
    (U32)o5[2],(U32)o5[3],(U32)o5[6],(U32)a0,(U32)(a0-la[0]),(U32)a1,(U32)(a1-la[1]));
  lg[0]=o5[2];lg[1]=o5[3];lg[2]=o5[6];la[0]=a0;la[1]=a1;}
 say("\n");
}
static void t_ps_bumpfmt(const char *when) {
 const U32 dif=0x8099CC66UL,spc=0x001A334DUL;HRESULT hr;
/* v2.8 (.826): the signed (bump) formats read by a pixel shader: one texel value in a 64x64 texture, tex t0; mov r0, t0. Direct3D 8 reads
  * U, V, W, Q as -1..1 (a missing channel is 1); the output is clamped to 0..1, so positive values are used: U 0.5, V 0.25, W 0.75.
  * Q8W8V8U8, V16U16 and A2W10V10U10 are .826's (3DMark 2001 with pixel shaders asks for a signed normal map); V8U8, X8L8V8U8 as before */
{static const unsigned long tk[]={PSV,TEXT(0),1,PD(0,0,0xF,0),PSRC(3,0),PSE};
  static const struct {const char *name;U32 fmt,bytes,texel,want;} bf[5]={
   {"V8U8",60,2,0x2040UL,0x8040FFUL},{"X8L8V8U8 (L 0.5)",62,4,0x00802040UL,0x804080UL},{"Q8W8V8U8",63,4,0x7F602040UL,0x8040C0UL},
   {"V16U16",64,4,0x20004000UL,0x8040FFUL},{"A2W10V10U10",67,4,(3UL<<30)|(0x180UL<<20)|(0x80UL<<10)|0x100UL,0x8040C0UL}};
  U32 h=0,b2;
  if(((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)tk,&h)||!h){say("  14 bump formats: CreatePixelShader WRONG\n");fails++;}
  else for(b2=0;b2<5;b2++){void *bt=0;LR lr;U32 x,y;PV q[4];int j;char what[96];
   sprintf(what,"14 bump format %s through tex t0%s",bf[b2].name,when);
   if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32))VT(d3d,D3D_FMTCHECK))(d3d,0,1,bbfmt,0,3,bf[b2].fmt)){
    if(bf[b2].fmt>=63){say("  %-58s NOT OFFERED (CheckDeviceFormat) WRONG\n",what);fails++;}else skip(what,"Direct3D 8 does not offer the format");cell_n++;continue;}
   hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,bf[b2].fmt,1,&bt);
   if(hr||!bt||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(bt,TEX_LOCK))(bt,0,&lr,0,0)){say("  %-58s texture not made (%08lX) WRONG\n",what,(U32)hr);fails++;if(bt)rel(bt);cell_n++;continue;}
   for(y=0;y<64;y++)for(x=0;x<64;x++){char *r=(char*)lr.bits+y*lr.pitch;if(bf[b2].bytes==2)((unsigned short*)r)[x]=(unsigned short)bf[b2].texel;else ((U32*)r)[x]=bf[b2].texel;}
   ((F1)VT(bt,TEX_UNLOCK))(bt,0);
   ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)bt);tss(0,11,0);tss(0,16,1);tss(0,17,1);tss(0,18,0);
   ((F1)VT(dev,88))(dev,h);cell();
   for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=dif;q[j].s=spc;q[j].u=(float)(j&1);q[j].v=(float)(j>>1);}
   shader(0x1C2);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();
   ((F1)VT(dev,88))(dev,0);((F2)VT(dev,DEV_SETTEX))(dev,0,0);rel(bt);
   expect(what,bf[b2].want);ps_hal_line();}
  if(h)((F1)VT(dev,90))(dev,h);}
}
/* v2.39 (driver .862, REVIEW_861_FRESH 66a): a pixel shader set again reloads its def constants over a SetPixelShaderConstant written
 * since (SPD861's skip of a SETPIXELSHADER of the shader already set left the written value): def c2 red; c2 set green, drawn green; the
 * same shader set again, drawn red */
static void t_ps_defreload(void) {
 static const unsigned long tk[]={PSV,81,PD(2,2,0xF,0),0x3F800000UL,0x00000000UL,0x00000000UL,0x3F800000UL,1,PD(0,0,0xF,0),PSRC(2,2),PSE};
 static const float green[4]={0,1,0,1};U32 h=0,k;int j,pass;PV q[4];
 if(((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)tk,&h)||!h){say("  14 def reload: CreatePixelShader WRONG\n");fails++;return;}
 for(k=0;k<4;k++)((F2)VT(dev,DEV_SETTEX))(dev,k,0);
 for(pass=0;pass<2;pass++){
  ((F1)VT(dev,88))(dev,h);
  if(!pass)((HRESULT(__stdcall*)(void*,U32,const void*,U32))VT(dev,91))(dev,2,green,1);
  cell();for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=(float)(j&1);q[j].v=(float)(j>>1);}
  shader(0x1C2);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();
  expect(pass?"14 def c2 red; set again after c2 was set green: the def value back (v2.39, 66a)":"14 def c2 red; SetPixelShaderConstant c2 green (v2.39, 66a)",pass?0xFF0000UL:0x00FF00UL);}
 ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,h);
}
/* v2.40 (driver .864, REVIEW_860E 66d): PSGEN, every shader of tests/ps_gen.py that the compiler takes and that draws with one-colour
 * textures (vx_psgen_cases.h: tex, def and arithmetic over t0-t2; ps.1.0 and 1.1), drawn as t_ps draws (its three textures, diffuse,
 * specular; c0-c7 psg_kc, set before the shader so a def wins), each cell cleared first. One line a shader: want (Direct3D 8 with each
 * result held to -1..1), got, ok / ok-unheld (the colour without the hold, where the two differ: the engine does not hold) / WRONG */
/* v2.41 (driver .865, REVIEW_864A 69e): a fourth texture (stage 3, 60E02090); texcoord forms drawn with u = v = 0.5 at every corner
 * (the value then (0.5, 0.5, 0, 1) everywhere); texkill forms with u from -0.5 at the left to 0.5 at the right (the left half killed:
 * the background, the right half the colour); r0.a by the alpha variants (mov r0, r0.a at the end). Each channel's difference from
 * want: "ok" within 3 (one 565 step: 8 red / blue, 4 green, on a 16-bit buffer), "near" within 14 (the old tolerance; printed with
 * the difference, not counted wrong), WRONG past it */
static int psg_diff(U32 a,U32 b) {int k,m=0;for(k=0;k<24;k+=8){int d=(int)((a>>k)&255)-(int)((b>>k)&255);if(d<0)d=-d;if(bbfmt==23)d=k==8?(d<=4?0:d):(d<=8?0:d);if(d>m)m=d;}return m;}
static void t_psgen(void) {
 static const U32 tcol[4]={0xC0CC6633UL,0x404080FFUL,0xFF80C040UL,0x60E02090UL};const U32 dif=0x8099CC66UL,spc=0x001A334DUL;
 void *tex[4]={0,0,0,0};U32 i,k,nok=0,nnear=0,nun=0,nbad=0,nrun=0;HRESULT hr;
 if(!(caps[51]&0xFFFF)){say("  PSGEN: pixel shaders not offered by the driver (PixelShaderVersion 0)\n");skipped++;return;}
 for(k=0;k<4;k++){LR lr;U32 x,y;
  hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&tex[k]);
  if(hr||!tex[k]||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tex[k],TEX_LOCK))(tex[k],0,&lr,0,0)){say("  PSGEN texture %lu: not made (%08lX) WRONG\n",k,(U32)hr);fails++;return;}
  for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=tcol[k];
  ((F1)VT(tex[k],TEX_UNLOCK))(tex[k],0);}
 rs(29,1);
 for(i=0;i<PSG_N;i++){const psg_case *g=&psg[i];const unsigned long *tk=psg_tok+g->at;U32 h=0,got,gl=0;PV q[4];int j,dw,du,dl=0;long rc[4];
  if((tk[0]&0xFFFF)>(caps[51]&0xFFFF)){skipped++;continue;}
  nrun++;
  hr=((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)tk,&h);
  if(hr||!h){say("  PSGEN %4lu %s: CreatePixelShader %08lX WRONG\n",i,g->text,(U32)hr);fails++;nbad++;continue;}
  for(k=0;k<4;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,k<(U32)g->ntex?(U32)tex[k]:0);tss(k,11,0);tss(k,16,1);tss(k,17,1);tss(k,18,0);}
  ((HRESULT(__stdcall*)(void*,U32,const void*,U32))VT(dev,91))(dev,0,psg_kc,8);
  ((F1)VT(dev,88))(dev,h);
  cell();rc[0]=(long)cx0-4;rc[1]=(long)cy0-4;rc[2]=(long)cx1+4;rc[3]=(long)cy1+4;
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,1,rc,1,BG,1.0f,0); /* the cell's last colour gone */
  for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=dif;q[j].s=spc;
   q[j].u=g->kind==1?0.5f:g->kind==2?((j&1)?0.5f:-0.5f):(float)(j&1);q[j].v=g->kind==1?0.5f:(float)(j>>1);}
  shader(0x1C2);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();
  ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,h);
  if(g->kind==2){got=bb_pixel((int)cx1-5,py);gl=bb_pixel((int)cx0+5,py);dl=gl==0xFFFFFFFFUL?255:psg_diff(gl,BG&0xFFFFFFUL);}else got=bb_pixel(px,py);
  dw=got==0xFFFFFFFFUL?255:psg_diff(got,g->want);du=got==0xFFFFFFFFUL?255:psg_diff(got,g->want_u);
  if(g->kind==2&&dl>14){nbad++;fails++;say("  PSGEN %4lu %06lX got %06lX, killed half %06lX (want the background) WRONG %s\n",i,g->want,got,gl,g->text);}
  else if(dw<=3){nok++;say("  PSGEN %4lu %06lX got %06lX ok    %s\n",i,g->want,got,g->text);}
  else if(g->want!=g->want_u&&du<=3){nun++;say("  PSGEN %4lu %06lX got %06lX ok-unheld (%06lX without the -1..1 hold) %s\n",i,g->want,got,g->want_u,g->text);}
  else if(dw<=14){nnear++;say("  PSGEN %4lu %06lX got %06lX near (off by %d) %s\n",i,g->want,got,dw,g->text);}
  else{nbad++;fails++;say("  PSGEN %4lu %06lX got %06lX WRONG (off by %d; %06lX without the hold) %s\n",i,g->want,got,dw,g->want_u,g->text);}}
 for(k=0;k<4;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,0);rel(tex[k]);}
 say("  PSGEN: %lu shaders drawn: %lu ok (within 3), %lu near (4-14 off), %lu right only without the -1..1 hold, %lu WRONG (%lu in the list)\n",nrun,nok,nnear,nun,nbad,(U32)PSG_N);
}
/* v2.42 (driver .866, REVIEW_865B 71c: "add r1, t0, t1; sub r0, r1, t1" kept 1.2 between instructions on both chips): the range the
 * engine holds between instructions. A white texture scaled up, then down by a constant: mov_x4 r0, t0 (4), mul by 0.25; then 8 (x4, x2)
 * by 0.125; then 16 (x4, x4) by 0.0625; and -4 by -0.25. White means the value was kept; a range k gives k / scale. Printed with the
 * range each answer means (for MaxPixelShaderValue), not counted wrong either way */
static void t_ps_range(void) {
 static const unsigned long r4[]={PSV,TEXT(0),1,PD(0,0,0xF,P_X4),PSRC(3,0),5,PD(0,0,0xF,0),PSRC(0,0),PSRC(2,0),PSE};
 static const unsigned long r8[]={PSV,TEXT(0),1,PD(0,1,0xF,P_X4),PSRC(3,0),1,PD(0,0,0xF,P_X2),PSRC(0,1),5,PD(0,0,0xF,0),PSRC(0,0),PSRC(2,0),PSE};
 static const unsigned long r16[]={PSV,TEXT(0),1,PD(0,1,0xF,P_X4),PSRC(3,0),1,PD(0,0,0xF,P_X4),PSRC(0,1),5,PD(0,0,0xF,0),PSRC(0,0),PSRC(2,0),PSE};
 static const unsigned long rn4[]={PSV,TEXT(0),1,PD(0,0,0xF,P_X4),PS_(3,0,0xE4,1),5,PD(0,0,0xF,0),PSRC(0,0),PSRC(2,0),PSE};
 static const unsigned long rn8[]={PSV,TEXT(0),1,PD(0,1,0xF,P_X4),PS_(3,0,0xE4,1),1,PD(0,0,0xF,P_X2),PSRC(0,1),5,PD(0,0,0xF,0),PSRC(0,0),PSRC(2,0),PSE}; /* v2.44 (77c): -8, -16 */
 static const unsigned long rn16[]={PSV,TEXT(0),1,PD(0,1,0xF,P_X4),PS_(3,0,0xE4,1),1,PD(0,0,0xF,P_X4),PSRC(0,1),5,PD(0,0,0xF,0),PSRC(0,0),PSRC(2,0),PSE};
 static const struct {const unsigned long *tok;float k,scale;const char *name;} rc[6]={{r4,0.125f,4.0f,"mov_x4 r0, t0 (4); mul by 0.125"},{r8,0.0625f,8.0f,"x4, x2 (8); mul by 0.0625"},
  {r16,0.03125f,16.0f,"x4, x4 (16); mul by 0.03125"},{rn4,-0.125f,4.0f,"mov_x4 r0, -t0 (-4); mul by -0.125"},
  {rn8,-0.0625f,8.0f,"x4 of -t0, x2 (-8); mul by -0.0625"},{rn16,-0.03125f,16.0f,"x4 of -t0, x4 (-16); mul by -0.03125"}}; /* v2.43 (75d): by 0.5 / scale: kept 808080, held at h h / scale / 2, the constant not applied white */
 void *wt=0;LR lr;int i;
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&wt)||!wt||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(wt,TEX_LOCK))(wt,0,&lr,0,0)){say("  14 range (71c): no texture\n");rel(wt);return;}
 {U32 x,y;for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFFFFFFFFUL;((F1)VT(wt,TEX_UNLOCK))(wt,0);}
 for(i=0;i<6;i++){U32 h=0,got;float c4[4];PV q[4];int j;
  if(((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)rc[i].tok,&h)||!h){say("  14 range (71c) %s: CreatePixelShader refused\n",rc[i].name);continue;}
  c4[0]=c4[1]=c4[2]=c4[3]=rc[i].k;((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)wt);tss(0,11,0);
  ((HRESULT(__stdcall*)(void*,U32,const void*,U32))VT(dev,91))(dev,0,c4,1);((F1)VT(dev,88))(dev,h);cell();
  for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=(float)(j&1);q[j].v=(float)(j>>1);}
  shader(0x1C2);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();
  ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,h);got=bb_pixel(px,py);
  {const U32 g=got&0xFF;say("  14 range (71c, 75d) %-36s %06lX: ",rc[i].name,got);
   if(got==0xFFFFFFFFUL)say("not read\n");else if(g>=250)say("WHITE: the constant was not applied (no answer)\n");else if(g>=122&&g<=134)say("kept (the range is at least %.0f)\n",rc[i].scale);else say("held at about %.2f\n",(double)g/255.0*rc[i].scale*2.0);}}
 ((F2)VT(dev,DEV_SETTEX))(dev,0,0);rel(wt);
}
static void t_ps(void) {
 static const U32 tcol[3]={0xC0CC6633UL,0x404080FFUL,0xFF80C040UL};const U32 dif=0x8099CC66UL,spc=0x001A334DUL;
 static const float kc[2][4]={{0.5f,0.25f,0.75f,1.0f},{0.2f,0.1f,0.3f,0.5f}};
 void *tex[3]={0,0,0};U32 i,k;HRESULT hr;float t[4][4],v[2][4],c[8][4];
 if(!(caps[51]&0xFFFF)){say("  14 pixel shaders: not offered by the driver (PixelShaderVersion 0). Run VXREG PS ON first.\n");skipped++;return;}
 cell_clear=1; /* v2.42 (71d) */
 memset(t,0,sizeof(t));memset(c,0,sizeof(c));for(k=0;k<3;k++)ps_f4(tcol[k],t[k]);ps_f4(dif,v[0]);ps_f4(spc,v[1]);memcpy(c[0],kc[0],16);memcpy(c[1],kc[1],16);
 for(k=0;k<3;k++){LR lr;U32 x,y;
  hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&tex[k]);
  if(hr||!tex[k]||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tex[k],TEX_LOCK))(tex[k],0,&lr,0,0)){say("  14 texture %lu: not made (%08lX) WRONG\n",k,(U32)hr);fails++;cell_clear=0;return;}
  for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=tcol[k];
  ((F1)VT(tex[k],TEX_UNLOCK))(tex[k],0);}
 rs(29,1); /* SPECULARENABLE: the vertices' specular colour is carried (v1) */
 for(i=0;i<PS_NCASE;i++){const ps_case *pc=&ps_cases[i];U32 h=0,want;float o[4];PV q[4];char what[160];int j;
  if((pc->tok[0]&0xFFFF)>(caps[51]&0xFFFF)){say("  14 %s: not run (a ps.%lu.%lu program; the driver offers ps.%lu.%lu)\n",pc->name,(U32)((pc->tok[0]>>8)&0xFF),(U32)(pc->tok[0]&0xFF),(U32)((caps[51]>>8)&0xFF),(U32)(caps[51]&0xFF));skipped++;continue;} /* v2.13 (.833) */
  hr=((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)pc->tok,&h); /* CreatePixelShader */
  if(hr||!h){if(pc->drawable){say("  14 %s: CreatePixelShader %08lX WRONG\n",pc->name,(U32)hr);fails++;}else say("  14 %s: CreatePixelShader %08lX (.824: the driver no longer refuses one it cannot draw: Direct3D 8 stopped the program on .823B)\n",pc->name,(U32)hr);cell_n++;continue;}
  for(k=0;k<3;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,k<(U32)pc->ntex?(U32)tex[k]:0);tss(k,11,0);tss(k,16,1);tss(k,17,1);tss(k,18,0);}
  /* v2.27 (.846, REVIEW_845C 1e: "def c0 2,2,2,2" read 661926 on the board, the driver and the reference alike): the constants set
   * before the shader, so a program's def values are the ones it draws with (Direct3D 8 loads them at SetPixelShader; a constant set
   * after it replaces them, which is what the case did, and what the reference here did not model) */
  ((HRESULT(__stdcall*)(void*,U32,const void*,U32))VT(dev,91))(dev,0,kc,2); /* SetPixelShaderConstant c0, c1 */
  ((F1)VT(dev,88))(dev,h); /* SetPixelShader */
  cell();
  for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=dif;q[j].s=spc;q[j].u=(float)(j&1);q[j].v=(float)(j>>1);}
  shader(0x1C2); /* XYZ | DIFFUSE | SPECULAR | TEX1 */
  begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();
  ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,h); /* SetPixelShader(0), DeletePixelShader */
  if(pc->drawable){ps_ref(pc->tok,t,v,c,o);want=(ps_byte(o[0])<<16)|(ps_byte(o[1])<<8)|ps_byte(o[2]);sprintf(what,"14 %s",pc->name);}
  else{want=BG&0xFFFFFFUL;sprintf(what,"14 %s",pc->name);}
  expect(what,want);
  if(strstr(pc->name,"bx2")&&qp){static DWORD kq[1017];if(qp(kq,1017)==1017){DWORD k2,n2=kq[966]>10?10:kq[966]; /* v2.34 (.856, REVIEW_854B 52f): what the driver sent */
    say("     the constants sent (QueryPhases 966-1016): %lu;",n2);for(k2=0;k2<n2;k2++){const DWORD *e=kq+967+5*k2;float f4[4];int j2;for(j2=0;j2<4;j2++)memcpy(&f4[j2],&e[1+j2],4);
     say(" slot %02lXh = %.3f %.3f %.3f %.3f (%08lX %08lX %08lX %08lX);",e[0],f4[0],f4[1],f4[2],f4[3],e[1],e[2],e[3],e[4]);}say("\n");}}}
 /* v2.24 (.843, REVIEW_841K 7c, for the owner's decision): does the engine hold a result between instructions to -1..1, as ps.1.x does?
  * A white texture, add r0, t0, t0 then mul r0, r0, c0 with c0 0.5: 808080 means it holds (2 clamped to 1, times 0.5), FFFFFF that it
  * does not. Printed, not counted as wrong either way. */
 {static const unsigned long tk7c[]={PSV,TEXT(0),2,PD(0,0,0xF,0),PSRC(3,0),PSRC(3,0),5,PD(0,0,0xF,0),PSRC(0,0),PSRC(2,0),PSE};
  static const float half[4]={0.5f,0.5f,0.5f,0.5f};void *wt=0;U32 h=0,got;LR lr;PV q[4];int j;
  if(!((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&wt)&&wt&&!((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(wt,TEX_LOCK))(wt,0,&lr,0,0)){U32 x,y;
   for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFFFFFFFFUL;((F1)VT(wt,TEX_UNLOCK))(wt,0);
   if(!((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)tk7c,&h)&&h){
    ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)wt);((F1)VT(dev,88))(dev,h);((HRESULT(__stdcall*)(void*,U32,const void*,U32))VT(dev,91))(dev,0,half,1);cell();
    for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=(float)(j&1);q[j].v=(float)(j>>1);}
    shader(0x1C2);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();
    ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,h);((F2)VT(dev,DEV_SETTEX))(dev,0,0);got=bb_pixel(px,py);
    say("  14 between instructions (7c, the owner's decision): add r0, t0, t0 (white); mul r0, r0, c0 (0.5): %06lX: %s\n",got,near_rgb(got,0x808080UL)?"the engine holds results to 1 (nothing to do)":near_rgb(got,0xFFFFFFUL)?"the engine does NOT hold results to 1":"neither 808080 nor FFFFFF");}
   else say("  14 7c: CreatePixelShader refused\n");}
  rel(wt);}
 /* v2.26 (.844): texkill t0 in form M (the VX800 and VX855; T843 KILL M): tex t0; texkill t0; mov r0, t0 on a white texture with u
  * from -1 at the left of the cell to 1 at the right: the left half (u below 0) killed (the background), the right half white. On a chip
  * that does not take the form (the VX900: QueryPhases 919 is 0) the program is left out: the background in both, not wrong. */
 {static const unsigned long tk[]={PSV,65,PD(3,0,0xF,0),1,PD(0,0,0xF,0),PSRC(1,0),PSE}; /* v2.28 (.847, T846: Direct3D 8 refused v2.26's "tex t0; texkill t0": a t register takes one texture instruction, texkill counts as one (error X5053)): "texkill t0; mov r0, v0", the valid form; the driver draws texkill only as probed (form M, a texture on the same unit, which no valid program gives): until the valid forms are probed it leaves this draw out */void *wt=0;U32 h=0,gl,gr;LR lr;PV q[4];int j;static DWORD yk[924];int kon=-1;
  if(qp&&qp(yk,924)==924)kon=(int)yk[919];
  if(!((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&wt)&&wt&&!((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(wt,TEX_LOCK))(wt,0,&lr,0,0)){U32 x,y;
   for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFFFFFFFFUL;((F1)VT(wt,TEX_UNLOCK))(wt,0);
   if(!((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)tk,&h)&&h){
    ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)wt);tss(0,13,3);tss(0,14,3);((F1)VT(dev,88))(dev,h);cell();
    for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=(j&1)?1.0f:-1.0f;q[j].v=(float)(j>>1);}
    shader(0x1C2);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();
    ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,h);((F2)VT(dev,DEV_SETTEX))(dev,0,0);tss(0,13,1);tss(0,14,1);
    gl=bb_pixel((int)(cx0+(cx1-cx0)*0.2f),py);gr=bb_pixel((int)(cx0+(cx1-cx0)*0.8f),py);
    {static DWORD yk2[924];if(qp&&qp(yk2,924)==924&&kon>=0&&yk2[920]!=yk[920]&&near_rgb(gl,BG&0xFFFFFFUL)&&near_rgb(gr,BG&0xFFFFFFUL)){say("  14 texkill t0; mov r0, v0: the driver compiled it (QueryPhases 920 %lu -> %lu) and nothing was drawn: left %06lX, right %06lX WRONG\n",yk[920],yk2[920],gl,gr);fails++;} /* v2.28 (review): "left out" told from "all killed" by the compile count */
    else if(kon==0||(near_rgb(gl,BG&0xFFFFFFUL)&&near_rgb(gr,BG&0xFFFFFFUL)))say("  14 texkill t0; mov r0, v0: left out by the driver (QueryPhases 919 %d; the valid forms not probed yet): left %06lX, right %06lX\n",kon,gl,gr);
    else{const int ok=near_rgb(gl,BG&0xFFFFFFUL)&&near_rgb(gr,0xFFFFFFUL);
     say("  14 texkill t0; mov r0, v0: left (u below 0) %06lX (want the background %06lX), right %06lX (want FFFFFF) %s\n",gl,BG&0xFFFFFFUL,gr,ok?"ok":"WRONG");if(!ok)fails++;}}}
   else if(kon==1){say("  14 texkill t0: CreatePixelShader refused, but QueryPhases 919 says this chip takes form M WRONG\n");fails++;} /* v2.27 (REVIEW_845C 1d) */
   else say("  14 texkill t0: CreatePixelShader refused (QueryPhases 919: %d)\n",kon);}
  rel(wt);}
 /* v2.15 (.836): texcoord t1 and texkill t1 (stage 1 has no texture; its coordinate set 1 carried as the vertex's second set). Texture 0
  * (CC6633) on set 0. texcoord: t0 times (u1, v1, 0, 1) clamped: (0.5, 0.75) gives 664D00, (1.5, -0.25) CC0000. texkill (v2.16, .836B):
  * left out, the background (.836's form hung the VX900's engine: T836, the program failed after). Last,
  * 3DMark 2001's ocean shader, texcoord t0; mov r0, t0 with no texture at all: set 0 (0.5, 0.75) gives 80BF00. */
 {typedef struct {float x,y,z;U32 c,s;float u,v,u1,v1;} PV2;
  static const unsigned long tcd[]={PSV,TEXT(0),64,PD(3,1,0xF,0),5,PD(0,0,0xF,0),PSRC(3,0),PSRC(3,1),PSE},tkl[]={PSV,TEXT(0),65,PD(3,1,0xF,0),1,PD(0,0,0xF,0),PSRC(3,0),PSE},
   oce[]={PSV,64,PD(3,0,0xF,0),1,PD(0,0,0xF,0),PSRC(3,0),PSE};
  static const struct {int kill;float ul,ur,v;U32 want,want_r;const char *name;} cc[4]={
   {0,0.5f,0.5f,0.75f,0x664D00UL,0,"texcoord t1 (0.5, 0.75): t0 * (u, v, 0, 1)"},{0,1.5f,1.5f,-0.25f,0xCC0000UL,0,"texcoord t1 (1.5, -0.25): clamped to (1, 0)"},
   {1,-1.0f,1.0f,0.5f,BG,0xCC6633UL,"tex t0; texkill t1 (3DMark 2001's shader 3), u1 -1 .. 1: left killed, right t0"},
   {2,0.5f,0.5f,0.75f,0x80BF00UL,0,"texcoord t0; mov r0, t0, no texture (3DMark's ocean)"}};
  U32 c2;int kon2=-1;
  {static DWORD yq[944];if(qp&&qp(yq,944)==944)kon2=(int)yq[919];} /* v2.31 (.850): texkill on this chip (QueryPhases 919) */
  for(c2=0;c2<4;c2++){U32 h=0,w,wr;HRESULT hr2;PV2 q[4];int j;char what[120];
   hr2=((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)(cc[c2].kill==2?oce:cc[c2].kill?tkl:tcd),&h);
   if(hr2||!h){say("  14 %s: CreatePixelShader %08lX WRONG\n",cc[c2].name,(U32)hr2);fails++;cell_n++;continue;}
   ((F2)VT(dev,DEV_SETTEX))(dev,0,cc[c2].kill==2?0:(U32)tex[0]);((F2)VT(dev,DEV_SETTEX))(dev,1,0);((F2)VT(dev,DEV_SETTEX))(dev,2,0);
   tss(0,11,0);tss(1,11,1);tss(0,16,1);tss(0,17,1);tss(0,18,0);
   ((F1)VT(dev,88))(dev,h);cell();
   for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=cc[c2].kill==2?cc[c2].ul:0.25f;q[j].v=cc[c2].kill==2?cc[c2].v:0.5f;q[j].u1=(j&1)?cc[c2].ur:cc[c2].ul;q[j].v1=cc[c2].v;}
   shader(0x2C2); /* XYZ | DIFFUSE | SPECULAR | TEX2 */
   begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV2));end();
   ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,h);
   w=cc[c2].want;wr=cc[c2].want_r;if(cc[c2].kill==1&&kon2!=1)wr=BG; /* v2.31: a chip that does not take texkill leaves the draw out (the VX900) */
   if(wr){sprintf(what,"14 %s, left (.850)",cc[c2].name);expect_at(what,(int)cx0+3,py,w);sprintf(what,"14 %s, right (.850%s)",cc[c2].name,kon2==1?"":": not taken on this chip");expect_at(what,(int)cx1-3,py,wr);}
   else{sprintf(what,"14 %s (.836)",cc[c2].name);expect(what,w);}}
  ((F2)VT(dev,DEV_SETTEX))(dev,0,0);}
 /* v2.13 (.833): texbem t1, t0 (and texbeml): texture 0 V8U8 du dv, texture 1 red on its left half and green on its right, both on
  * coordinate set 0 at u 0.25 (red), point sampled, stage 1's BUMPENVMAT the identity: du 0 stays red; du 64 (0.504) moves u to 0.754:
  * green. texbeml on an X8L8V8U8 texture, L 255, LSCALE 1, LOFFSET 0: the same colours. */
 {static const unsigned long tb[2][10]={{PSV,TEXT(0),67,PD(3,1,0xF,0),PSRC(3,0),1,PD(0,0,0xF,0),PSRC(3,1),PSE},{PSV,TEXT(0),68,PD(3,1,0xF,0),PSRC(3,0),1,PD(0,0,0xF,0),PSRC(3,1),PSE}};
  /* v2.23 (.842): texbeml then mul r0, t1, c3 with c3 = def (0.5, 1, 0.5, 1): texbeml's LSCALE / LOFFSET are the engine's constant slot
   * 35, which was c3's: red gives 800000, green 00FF00 (with the slots shared: FF0000 / 000000, or the luminance changed) */
  static const unsigned long tbc[]={PSV,81,PD(2,3,0xF,0),0x3F000000UL,0x3F800000UL,0x3F000000UL,0x3F800000UL,TEXT(0),68,PD(3,1,0xF,0),PSRC(3,0),5,PD(0,0,0xF,0),PSRC(3,1),PSRC(2,3),PSE};
  U32 r2;union{float f;U32 u;}one;one.f=1.0f;
  for(r2=0;r2<6;r2++){void *bt=0,*et=0;U32 h=0,x,y,k2;LR lr;const U32 du=(r2&1)?64U:0U,lum=r2>>1?1U:0U,wc3=r2>=4;HRESULT hr2;
   hr2=((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)(wc3?tbc:tb[lum]),&h);
   if(hr2||!h){say("  14 texbem%s t1, t0: CreatePixelShader %08lX WRONG\n",lum?"l":"",(U32)hr2);fails++;cell_n++;continue;}
   if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,lum?62:60,1,&bt)||!bt||
      ((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&et)||!et){say("  14 texbem: textures not made WRONG\n");fails++;cell_n++;rel(bt);rel(et);((F1)VT(dev,90))(dev,h);continue;}
   if(!((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(bt,TEX_LOCK))(bt,0,&lr,0,0)){for(y=0;y<64;y++)for(x=0;x<64;x++){if(lum)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0x00FF0000UL|du;else ((unsigned short*)((char*)lr.bits+y*lr.pitch))[x]=(unsigned short)du;}((F1)VT(bt,TEX_UNLOCK))(bt,0);}
   if(!((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(et,TEX_LOCK))(et,0,&lr,0,0)){for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=x<32?0xFFFF0000UL:0xFF00FF00UL;((F1)VT(et,TEX_UNLOCK))(et,0);}
   ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)bt);((F2)VT(dev,DEV_SETTEX))(dev,1,(U32)et);((F2)VT(dev,DEV_SETTEX))(dev,2,0);
   for(k2=0;k2<2;k2++){tss(k2,11,0);tss(k2,16,1);tss(k2,17,1);tss(k2,18,0);}
   tss(1,7,one.u);tss(1,8,0);tss(1,9,0);tss(1,10,one.u);tss(1,22,one.u);tss(1,23,0);
   ((F1)VT(dev,88))(dev,h);cell();
   {PV q[4];int j;for(j=0;j<4;j++){q[j].x=NX((j&1)?cx1:cx0);q[j].y=NY((j&2)?cy1:cy0);q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;q[j].s=0;q[j].u=0.25f;q[j].v=0.5f;}
    shader(0x1C2);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(PV));end();}
   ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,h);
   {char what[96];if(wc3)sprintf(what,"14 texbeml t1, t0; mul r0, t1, c3, du %lu (.842)",du);else sprintf(what,"14 texbem%s t1, t0, du %lu (.833)",lum?"l":"",du);
    expect(what,du?0x00FF00UL:wc3?0x800000UL:0xFF0000UL);}
   ((F2)VT(dev,DEV_SETTEX))(dev,0,0);((F2)VT(dev,DEV_SETTEX))(dev,1,0);tss(1,7,0);tss(1,10,0);rel(bt);rel(et);}}
 t_ps_bumpfmt(" (v2.38: before texm3x3)");
 t_ps_range(); /* v2.42 (.866, REVIEW_865B 71c) */
 t_ps_m3(); /* v2.35 (.858) */
 t_ps_defreload(); /* v2.39 (.862); v2.42: before the four-stage case (71d: everything after it was lost on three of four runs) */
 t_ps_bumpfmt(""); /* v2.38: after texm3x3 (as before: T859's software pass lost these) */
 cell_clear=0; /* v2.44 (driver .868, REVIEW_866A 74d): the cases after the pixel shaders' as before */
 rs(29,0);for(k=0;k<3;k++){((F2)VT(dev,DEV_SETTEX))(dev,k,0);tss(k,11,k);}
 tss(0,1,3);shader(0x42);for(k=0;k<3;k++)rel(tex[k]);
 hal_dump("after the pixel shaders");
}
/* v2.9 (driver .829): VXDX8 VS: Direct3D 8 vertex shaders (vs.1.1), stage 1, run by the driver (VXREG VS ON first: the driver offers vs.1.1
 * only then). Each case is drawn twice: on the hardware device the driver runs the shader (vx_d3d_vs.inc: transform, clipping, projection);
 * on the software device Direct3D 8 runs it itself (the reference). Each cell's pixel must be the colour worked out here, both ways:
 * 19a a list by DrawPrimitive (m4x4 oPos, mov oD0)   19b DrawIndexedPrimitive, a base vertex   19c mad on the colour (c4, c5)
 * 19d rcp, rsq (v2.10; was def, refused by D3D8)   19e c[a0.x + 8] (the address register)  19f a declaration's constant (c12)
 * 19g two streams (the colour from stream 1)         19h oT0 picks a texel (left red, right blue)  19i the near plane cuts the square
 * 19j a square far past the right edge (the guard band) 19k oD1 added (SPECULARENABLE)  19l a line list   19m DrawPrimitiveUP
 * 19n w = 2 (the divide)                            19o SetViewport to one cell in the same frame (v2.10) */
#define VVER 0xFFFE0101UL
#define VEND 0x0000FFFFUL
#define VD(t,m,r) (0x80000000UL|((U32)(t)<<28)|((U32)(m)<<16)|(U32)(r))
#define VSR(t,r) (0x80000000UL|((U32)(t)<<28)|(0xE4UL<<16)|(U32)(r))
#define VSX(t,r) (0x80000000UL|((U32)(t)<<28)|(U32)(r))
#define VPOS 20UL,VD(4,15,0),VSR(1,0),VSR(2,0) /* m4x4 oPos, v0, c0 */
static DWORD (WINAPI *qp)(DWORD*,DWORD); /* v2.4 (t_mipfrag); v2.9: here, for t_vs */
static U32 vs_col(const float *f) {return (ps_byte(f[0])<<16)|(ps_byte(f[1])<<8)|ps_byte(f[2]);}
static U32 vs_make(const U32 *decl,const U32 *fn) {U32 h=0;HRESULT hr=((HRESULT(__stdcall*)(void*,const U32*,const U32*,U32*,U32))VT(dev,DEV_CREATEVS))(dev,decl,fn,&h,0);
 if(hr||!h){say("  19 CreateVertexShader %08lX WRONG\n",(U32)hr);fails++;return 0;}return h;}
static void vs_const(U32 r,const float *v,U32 n) {((HRESULT(__stdcall*)(void*,U32,const void*,U32))VT(dev,79))(dev,r,v,n);}
static void t_vs(void) {
 static const U32 dcl[]={0x20000000UL,0x40020000UL,0x40040005UL,0xFFFFFFFFUL}; /* stream 0: v0 float3, v5 D3DCOLOR */
 static const U32 f_plain[]={VVER,VPOS,1,VD(5,15,0),VSR(1,5),VEND};
 static const U32 f_mad[]={VVER,VPOS,1,VD(0,15,0),VSR(2,5),4,VD(5,15,0),VSR(1,5),VSR(2,4),VSR(0,0),VEND}; /* v2.10: mov r0, c5; mad oD0, v5, c4, r0 (T829: vs.1.1 reads one constant an instruction; Direct3D 8 refused c4 and c5 together) */
 static const U32 f_rcp[]={VVER,VPOS,6,VD(0,1,0),VSX(2,17),7,VD(0,2,0),0xA0550011UL,1,VD(0,12,0),VSR(2,17),1,VD(5,15,0),VSR(0,0),VEND}; /* v2.10: rcp r0.x, c17.x; rsq r0.y, c17.y; mov r0.zw, c17 (T829: Direct3D 8 refuses def in a vertex shader) */
 static const U32 f_a0[]={VVER,VPOS,1,VD(3,1,0),VSX(2,6),1,VD(5,15,0),VSR(2,8)|0x2000UL,VEND}; /* mov a0.x, c6.x; mov oD0, c[a0.x + 8] */
 static const U32 dcl_k[]={0x20000000UL,0x40020000UL,0x40040005UL,0x80000000UL|(1UL<<25)|12UL,0x3F000000UL,0x3E800000UL,0x3F400000UL,0x3F800000UL,0xFFFFFFFFUL}; /* + CONST c12 = 0.5 0.25 0.75 1 */
 static const U32 f_k[]={VVER,VPOS,1,VD(5,15,0),VSR(2,12),VEND};
 static const U32 dcl2[]={0x20000000UL,0x40020000UL,0x20000001UL,0x40040005UL,0xFFFFFFFFUL}; /* v0 from stream 0, v5 from stream 1 */
 static const U32 f_tex[]={VVER,VPOS,1,VD(5,15,0),VSR(1,5),1,VD(6,15,0),VSR(2,13),VEND};
 static const U32 f_spec[]={VVER,VPOS,1,VD(5,15,0),VSR(2,15),1,VD(5,15,1),VSR(2,14),VEND};
 static const U32 f_w2[]={VVER,20,VD(0,15,0),VSR(1,0),VSR(2,0),5,VD(4,15,0),VSR(0,0),VSR(2,16),1,VD(5,15,0),VSR(1,5),VEND}; /* m4x4 r0; mul oPos, r0, c16 (2 2 2 2) */
 static const float idm[16]={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
 static const float c4[4]={0.5f,1.0f,0.25f,1.0f},c5[4]={0.25f,0.0f,0.5f,0.0f},c6[4]={2.0f,0,0,0},c8[3][4]={{1,0,0,1},{0,1,0,1},{0.4f,0.2f,1.0f,1}};
 static const float c13[4]={0.75f,0.5f,0,1},c14[4]={0.25f,0.125f,0.5f,1},c15[4]={0.5f,0.25f,0.25f,1},c16[4]={2,2,2,2},c17[4]={4.0f,16.0f,0,1};
 V q[8],l[2];void *vb,*vb2,*ib,*tex=0;U32 h,col;float f[4];int j,p0[2];HRESULT hr;
 if(!sw&&!(caps[49]&0xFFFF)){say("  19 vertex shaders: not offered by the driver (VertexShaderVersion 0). Run VXREG VS ON first. INCOMPLETE: the driver's cases did not run\n");skipped++;incomplete=1;return;} /* v2.10 (advisor 6b): never PASSED with the driver's half skipped */
 vs_const(0,idm,4);vs_const(4,c4,1);vs_const(5,c5,1);vs_const(6,c6,1);vs_const(8,c8,3);vs_const(13,c13,1);vs_const(14,c14,1);vs_const(15,c15,1);vs_const(16,c16,1);vs_const(17,c17,1);
 vb=mkvb(64*sizeof(V),0,0);vb2=mkvb(64*4,0,0);ib=mkib(64,101);if(!vb||!vb2||!ib){fails++;rel(vb);rel(vb2);rel(ib);return;}
 /* 19a */
 if((h=vs_make(dcl,f_plain))!=0){V *v=lock(vb);cell();q_list(v,0xFF3020);unlock(vb);stream(0,vb,sizeof(V));shader(h);begin();draw(4,0,2);end();expect("19a vs.1.1: a list by DrawPrimitive",0xFF3020);
  /* 19b: the corners at vertices 10-13, drawn as a strip by indices 0-3 from base vertex 10 */
  {V *v2=lock(vb);unsigned short *x;cell();q_strip(v2+10,0x20C0FF);unlock(vb);x=lock(ib);for(j=0;j<4;j++)x[j]=(unsigned short)j;unlock(ib);indices(ib,10);
   begin();drawix(5,0,4,0,2);end();expect("19b vs.1.1: DrawIndexedPrimitive, base vertex 10",0x20C0FF);}
  /* 19l: a line list across the cell */
  {V *v2=lock(vb);int lx,ly;cell();lx=px;ly=py;vset(v2+20,cx0,(float)py,0x80FF80);vset(v2+21,cx1,(float)py,0x80FF80);unlock(vb);begin();draw(2,20,1);end();expect_near("19l vs.1.1: a line list",lx,ly,0x80FF80);}
  /* 19i: the near plane: the top edge at z -1, the bottom at z 1 (w 1): the top half is cut away */
  {V *v2=lock(vb);int tx,ty,bx,by;cell();q_strip(v2+24,0xFFFF40);v2[24].z=v2[25].z=-1.0f;v2[26].z=v2[27].z=1.0f;unlock(vb);tx=px;ty=py-8;bx=px;by=py+8;
   begin();draw(5,24,2);end();expect_at("19i vs.1.1: the near plane: the lower half drawn",bx,by,0xFFFF40);expect_at("19i vs.1.1: the near plane: the upper half cut away",tx,ty,BG);}
  /* 19j: a square that runs past the right edge far beyond the guard band */
  {V *v2=lock(vb);while((cell_n&7)!=7)cell_n++;cell();cx1=cx0+100000.0f;q_strip(v2+28,0xC040C0);unlock(vb);begin();draw(5,28,2);end();expect("19j vs.1.1: a square far past the right edge",0xC040C0);}
  /* 19m: DrawPrimitiveUP */
  cell();q_strip(q,0x4080C0);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(V));end();expect("19m vs.1.1: DrawPrimitiveUP",0x4080C0);
  stream(0,vb,sizeof(V));shader(0x42);((F1)VT(dev,DEV_DELVS))(dev,h);}
 else cell_n+=6;
 /* the cases that draw one strip from vertex 32 with the shader given */
 #define VS_CASE(name,d,fn,c0,want) do{U32 h2=vs_make(d,fn);if(!h2){cell_n++;break;}{V *v2=lock(vb);cell();q_strip(v2+32,c0);unlock(vb);}stream(0,vb,sizeof(V));shader(h2);begin();draw(5,32,2);end();expect(name,want);shader(0x42);((F1)VT(dev,DEV_DELVS))(dev,h2);}while(0)
 {float v5[4]={128/255.0f,128/255.0f,128/255.0f,1};for(j=0;j<3;j++)f[j]=v5[j]*c4[j]+c5[j];col=vs_col(f);}
 VS_CASE("19c vs.1.1: mad oD0, v5, c4, c5",dcl,f_mad,0x808080,col);
 VS_CASE("19d vs.1.1: rcp and rsq (1/4, 1/sqrt 16)",dcl,f_rcp,0x000000,0x404000);
 VS_CASE("19e vs.1.1: c[a0.x + 8] with a0.x = 2",dcl,f_a0,0x000000,vs_col(c8[2]));
 VS_CASE("19f vs.1.1: a declaration's constant (c12)",dcl_k,f_k,0x000000,0x8040BF);
 {float s2[4];for(j=0;j<3;j++){s2[j]=c15[j]+c14[j];if(s2[j]>1)s2[j]=1;}rs(29,1);VS_CASE("19k vs.1.1: oD1 added (SPECULARENABLE)",dcl,f_spec,0x000000,vs_col(s2));rs(29,0);}
 VS_CASE("19n vs.1.1: w = 2",dcl,f_w2,0xA0A020,0xA0A020);
 /* 19g: two streams: positions from vertex buffer 1 (vertex 32 on), colours from a buffer of D3DCOLORs */
 if((h=vs_make(dcl2,f_plain))!=0){U32 *cc=lock(vb2);for(j=0;j<4;j++)cc[32+j]=0xFF20A060UL;unlock(vb2);stream(1,vb2,4);{V *v2=lock(vb);cell();q_strip(v2+32,0);unlock(vb);}
  stream(0,vb,sizeof(V));shader(h);begin();draw(5,32,2);end();expect("19g vs.1.1: two streams, the colour from stream 1",0x20A060);stream(1,0,0);shader(0x42);((F1)VT(dev,DEV_DELVS))(dev,h);}
 else cell_n++;
 /* 19h: oT0 = c13 (0.75, 0.5): a 64x64 texture, left half red, right half blue, point sampled */
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&tex);
 {LR lr;U32 x,y;if(hr||!tex||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tex,TEX_LOCK))(tex,0,&lr,0,0)){say("  19h texture not made WRONG\n");fails++;cell_n++;}
  else{for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=x<32?0xFFFF0000UL:0xFF0000FFUL;((F1)VT(tex,TEX_UNLOCK))(tex,0);
   ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tex);tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);tss(0,18,0);
   VS_CASE("19h vs.1.1: oT0 = (0.75, 0.5) picks the blue half",dcl,f_tex,0x000000,0x0000FF);
   ((F2)VT(dev,DEV_SETTEX))(dev,0,0);tss(0,1,3);}}
 /* 19o (v2.10, .830 advisor 6a): SetViewport to one cell and a quad over the whole viewport (-1..1), in the same frame as the draws
  * before it: the driver must project with the new viewport (.829 read the old one while the command waited in its buffer) */
 {U32 h2=vs_make(dcl,f_plain);if(!h2)cell_n++;else{struct {U32 x,y,w,h;float mn,mx;} vp8,vpall={0,0,256,256,0.0f,1.0f};V *v2=lock(vb);int ox,oy;
   cell();vp8.x=(U32)(px-12);vp8.y=(U32)(py-12);vp8.w=24;vp8.h=24;vp8.mn=0.0f;vp8.mx=1.0f;ox=px+14;oy=py;
   for(j=0;j<4;j++){v2[40+j].x=(j&1)?1.0f:-1.0f;v2[40+j].y=(j&2)?-1.0f:1.0f;v2[40+j].z=0.5f;v2[40+j].c=0xFF60A0F0UL;}unlock(vb);
   stream(0,vb,sizeof(V));shader(h2);begin();((HRESULT(__stdcall*)(void*,const void*))VT(dev,40))(dev,&vp8);draw(5,40,2);((HRESULT(__stdcall*)(void*,const void*))VT(dev,40))(dev,&vpall);end();
   expect("19o vs.1.1: SetViewport then a draw in the same frame: inside",0x60A0F0);expect_at("19o vs.1.1: SetViewport then a draw: just outside stays background",ox,oy,BG);
   shader(0x42);((F1)VT(dev,DEV_DELVS))(dev,h2);}}
 /* 19p (v2.11, .831; advisor B3): a pixel shader reading three textures on three coordinate sets, the sets written by a vertex shader
  * (oT0-oT2: the only way a program sends three sets here; v2.10's TEX3 vertex was refused by Direct3D, the driver offering two sets).
  * Texture k: its left half one colour (red, green, blue), its right half black, point sampled; sets 0 and 1 at u 0.25, set 2 at u 0.75:
  * red + green = yellow. Unit 2 on set 1's coordinates (before .830) adds blue: white. Run only with pixel shaders offered. */
 if(caps[51]&0xFFFF){static const U32 f3[]={VVER,VPOS,1,VD(5,15,0),VSR(1,5),1,VD(6,15,0),VSR(2,18),1,VD(6,15,1),VSR(2,18),1,VD(6,15,2),VSR(2,13),VEND};
  static const unsigned long tk3[]={PSV,TEXT(0),TEXT(1),TEXT(2),2,PD(0,0,0xF,0),PSRC(3,0),PSRC(3,1),2,PD(0,0,0xF,0),PSRC(0,0),PSRC(3,2),PSE};
  static const U32 half[3]={0xFFFF0000UL,0xFF00FF00UL,0xFF0000FFUL};static const float c18[4]={0.25f,0.5f,0,1};
  void *t3[3]={0,0,0};U32 hv,hp=0,k2;int ok=1;vs_const(18,c18,1);
  for(k2=0;k2<3&&ok;k2++){LR lr;U32 x,y;
   if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,1,0,21,1,&t3[k2])||!t3[k2]||((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(t3[k2],TEX_LOCK))(t3[k2],0,&lr,0,0))ok=0;
   else{for(y=0;y<64;y++)for(x=0;x<64;x++)((U32*)((char*)lr.bits+y*lr.pitch))[x]=x<32?half[k2]:0xFF000000UL;((F1)VT(t3[k2],TEX_UNLOCK))(t3[k2],0);}}
  hv=ok?vs_make(dcl,f3):0;
  if(!hv||((HRESULT(__stdcall*)(void*,const U32*,U32*))VT(dev,87))(dev,(const U32*)tk3,&hp)||!hp){say("  19p three sets: textures, vertex or pixel shader not made WRONG\n");fails++;cell_n++;}
  else{V *v2=lock(vb);cell();q_strip(v2+44,0x808080);unlock(vb);
   for(k2=0;k2<3;k2++){((F2)VT(dev,DEV_SETTEX))(dev,k2,(U32)t3[k2]);tss(k2,11,k2);tss(k2,16,1);tss(k2,17,1);tss(k2,18,0);}
   ((F1)VT(dev,88))(dev,hp);stream(0,vb,sizeof(V));shader(hv);begin();draw(5,44,2);end();
   if(!expect("19p vs.1.1 + ps.1.1: three textures on three sets (oT0-oT2)",0xFFFF00))hal_dump("after 19p"); /* v2.12 (.832): why, when wrong */
   /* 19q (v2.12, .832): the same shaders with unit 2 on set 1 (two sets): white. Tells a third set's fault from the three-texture draw's */
   tss(2,11,1);v2=lock(vb);cell();q_strip(v2+48,0x808080);unlock(vb);begin();draw(5,48,2);end();
   if(!expect("19q vs.1.1 + ps.1.1: three textures, unit 2 on set 1 (two sets)",0xFFFFFF))hal_dump("after 19q");
   ((F1)VT(dev,88))(dev,0);((F1)VT(dev,90))(dev,hp);}
  if(hv){shader(0x42);((F1)VT(dev,DEV_DELVS))(dev,hv);}
  for(k2=0;k2<3;k2++){((F2)VT(dev,DEV_SETTEX))(dev,k2,0);tss(k2,11,k2);rel(t3[k2]);}}
 else skip("19p three sets (vs + ps)","pixel shaders not offered");
 /* 19s (v2.12, .832): the speed of the driver's vertex shaders, the four-vertex SSE kernel against the one-vertex interpreter, in one run
  * (VX_D3D_VsQuad switches it for this test): 24,000 vertices (8,000 triangles) all off the screen, so the time is the shading, each
  * vertex once (a list), by a lighting-like program: m4x4 oPos; mul, mad, max on the colour; dp3; mov oT0. Three rounds of each. */
 if(vsq||sw){static const U32 fs[]={VVER,VPOS,5,VD(0,15,0),VSR(1,5),VSR(2,4),4,VD(0,15,1),VSR(0,0),VSR(2,5),VSR(0,0),11,VD(5,15,0),VSR(0,1),VSR(2,6),
   8,VD(0,1,2),VSR(1,0),VSR(2,4),1,VD(6,15,0),VSR(1,0),VEND};
  void *big=mkvb(24000*sizeof(V),0,0);U32 hs=big?vs_make(dcl,fs):0;
  if(!hs){say("  19s speed: vertex buffer or shader not made\n");}
  else{static double hw_us[2]={0,0}; /* v2.14 (.835): the driver's two times, kept for the software device's line */
   V *bv=lock(big);U32 j2,r2;double us[2]={1e30,1e30};LARGE_INTEGER fq,t0,t1;QueryPerformanceFrequency(&fq);
   if(bv){for(j2=0;j2<24000;j2++){bv[j2].x=-5000.0f-(float)(j2%7);bv[j2].y=(float)(j2%251);bv[j2].z=0.5f;bv[j2].c=0xFF808080UL;}unlock(big);}
   stream(0,big,sizeof(V));shader(hs);
   for(r2=0;r2<(sw?3U:6U);r2++){const U32 q=sw?0:(r2&1);double t;if(!sw)vsq(q);
    QueryPerformanceCounter(&t0);begin();draw(4,0,8000);end();(void)bb_pixel(0,0);QueryPerformanceCounter(&t1);
    t=(double)(t1.QuadPart-t0.QuadPart)*1e6/(double)fq.QuadPart;if(t<us[q])us[q]=t;}
   if(!sw){vsq(1);hw_us[0]=us[0];hw_us[1]=us[1];
    say("  19s vertex shader speed, 24,000 vertices (the best of three): one at a time %.0f us (%.2f us a vertex), four at a time %.0f us (%.2f us a vertex): %.2fx\n",
     us[0],us[0]/24000.0,us[1],us[1]/24000.0,us[1]>0?us[0]/us[1]:0.0);}
   else{say("  19s vertex shader speed, 24,000 vertices: Direct3D 8's software vertex processing %.0f us (%.2f us a vertex)",us[0],us[0]/24000.0);
    if(hw_us[1]>0)say("; the driver's four at a time %.0f us (%.2f us a vertex): the driver %.2fx Direct3D's %s\n",hw_us[1],hw_us[1]/24000.0,us[0]/hw_us[1],hw_us[1]<=us[0]?"(faster)":"SLOWER");else say("\n");}
   /* 19t (v2.17, .837, the advisor's MASTER_836D C-6): the same shader drawn by index, 8,000 triangles: in order, backward and scattered
    * (index i*7919 mod 24000). A cache miss shades four vertices (vi..vi+3): backward and scattered indices waste up to three of them. */
   if(!sw){void *ib3=mkib(24000*2,101);U32 m2,r3;
    if(ib3){static const char *const nm[3]={"in order","backward","scattered"};double ut[3];
     for(m2=0;m2<3;m2++){unsigned short *ix=0;LR lr;ut[m2]=1e30;
      if(!((HRESULT(__stdcall*)(void*,U32,U32,void**,U32))VT(ib3,BUF_LOCK))(ib3,0,0,(void**)&ix,0)&&ix){U32 j3;for(j3=0;j3<24000;j3++)ix[j3]=(unsigned short)(m2==0?j3:m2==1?23999-j3:(U32)((j3*7919UL)%24000UL));((F0)VT(ib3,BUF_UNLOCK))(ib3);}
      (void)lr;indices(ib3,0);
      for(r3=0;r3<3;r3++){LARGE_INTEGER a3,b3;double t3;QueryPerformanceCounter(&a3);begin();drawix(4,0,24000,0,8000);end();(void)bb_pixel(0,0);QueryPerformanceCounter(&b3);
       t3=(double)(b3.QuadPart-a3.QuadPart)*1e6/(double)fq.QuadPart;if(t3<ut[m2])ut[m2]=t3;}}
     say("  19t vertex shader speed by index, 24,000 vertices (the best of three): in order %.0f us, backward %.0f us (%.2fx), scattered %.0f us (%.2fx)\n",
      ut[0],ut[1],ut[0]>0?ut[1]/ut[0]:0.0,ut[2],ut[0]>0?ut[2]/ut[0]:0.0);(void)nm;
     indices(0,0);rel(ib3);}}
   shader(0x42);((F1)VT(dev,DEV_DELVS))(dev,hs);}
  rel(big);}
 #undef VS_CASE
 (void)p0;stream(0,0,0);indices(0,0);rel(tex);rel(ib);rel(vb2);rel(vb);
 if(qp){static DWORD w[758];if(qp(w,758)==758)say("  19 the driver's vertex shaders (QueryPhases 749-757): offered %lu, kept %lu, refused %lu (last %lu), table full %lu, draws %lu, vertices %lu, clipped %lu, outside %lu\n",
  w[749],w[750],w[751],w[752],w[753],w[754],w[755],w[756],w[757]);}
}
static const U32 lvcol[10]={0xFF0000,0x00FF00,0x0000FF,0xFFFF00,0xFF00FF,0x00FFFF,0xFFFFFF,0x808080,0x808080,0x808080};
static void fill_level(U32 fmt,void *bits,long pitch,U32 w,U32 h,U32 c) {
 const unsigned short c565=(unsigned short)(((c>>19)&31)<<11|((c>>10)&63)<<5|((c>>3)&31));U32 x,y;
 if(fmt==0x31545844UL||fmt==0x33545844UL||fmt==0x35545844UL){const U32 bw=w<4?1:w/4,bh=h<4?1:h/4,bs=fmt==0x31545844UL?8:16;
  for(y=0;y<bh;y++)for(x=0;x<bw;x++){unsigned char *b=(unsigned char*)bits+y*(pitch?(U32)pitch:bw*bs)+x*bs;
   if(bs==16){if(fmt==0x33545844UL)memset(b,0xFF,8);else{b[0]=0xFF;b[1]=0xFF;memset(b+2,0,6);}b+=8;}
   b[0]=(unsigned char)c565;b[1]=(unsigned char)(c565>>8);b[2]=b[0];b[3]=b[1];b[4]=b[5]=b[6]=b[7]=0;}
  return;}
 for(y=0;y<h;y++)for(x=0;x<w;x++){char *r=(char*)bits+y*pitch;
  if(fmt==21||fmt==22)((U32*)r)[x]=0xFF000000UL|c;
  else if(fmt==23)((unsigned short*)r)[x]=c565;
  else if(fmt==25)((unsigned short*)r)[x]=(unsigned short)(0x8000|((c>>19)&31)<<10|((c>>11)&31)<<5|((c>>3)&31));
  else ((unsigned short*)r)[x]=(unsigned short)(0xF000|((c>>20)&15)<<8|((c>>12)&15)<<4|((c>>4)&15));}
}
/* v2.25 (.843, REVIEW_841K 9a B1): DXTRACE: this thread uploads a 64x64 DXT1 chain (7 levels, UpdateTexture from system memory, as a
 * program does) and draws levels 1-3, checking each frame's colours, while a second thread on its own device makes and frees DXT1 and
 * A8R8G8B8 textures as fast as it can: the texture records change under the chain lookup (VX_D3D_dxt_chain_of) all the time. Run 20 s;
 * reports wrong cells, the HAL's left-out count, 3D give-ups and QueryPhases 805 (lookups read again because a record changed under them) */
static int dxtrace_only;static volatile LONG dr_stop,dr_made,dr_fail;
static DWORD WINAPI dr_thread(LPVOID a) {
 HWND w=(HWND)a;PP pp;void *d2=0;HRESULT hr;U32 i=0;
 memset(&pp,0,sizeof(pp));pp.bw=64;pp.bh=64;pp.bfmt=bbfmt;pp.bcount=1;pp.swap=3;pp.wnd=w;pp.windowed=1;
 hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,w,0x20,&pp,&d2);
 if(hr||!d2){InterlockedIncrement(&dr_fail);return 0;}
 while(!dr_stop){void *t=0;const U32 fmt=(i&1)?0x31545844UL:21,sz=(i&2)?128:32;
  hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(d2,DEV_CREATETEX))(d2,sz,sz,0,0,fmt,(i&4)?1:0,&t);
  if(!hr&&t){rel(t);InterlockedIncrement(&dr_made);}else InterlockedIncrement(&dr_fail);
  i++;if(!(i&63))Sleep(0);}
 rel(d2);return 0;
}
static void t_dxtrace(void) {
 HWND w2;HANDLE th;DWORD tid,t0;U32 frames=0,bad=0,checked=0,lv;double ut=0;LARGE_INTEGER qf;void *sys=0,*tex=0;HRESULT hr;static DWORD y0[908],y1[908];int have_y=0;
 struct {DWORD cb,version,enabled,creates,dp2,legacy,rs,last_cb,last_hr,last_op,last_off,packets,dropped,drop_why,lost_why,lost_value,lost_count,build,batched,recovered,drop_state[8];} s0,s1;
 static const U32 want[3]={0x00FF00,0x0000FF,0xFFFF00}; /* lvcol[1..3] */
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32))VT(d3d,D3D_FMTCHECK))(d3d,0,1,bbfmt,0,3,0x31545844UL)){skip("21 DXT race","Direct3D 8 does not offer DXT1");return;}
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,7,0,0x31545844UL,2,&sys);
 if(!hr&&sys)hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,7,0,0x31545844UL,0,&tex);
 if(hr||!sys||!tex){say("  21 DXT race: CreateTexture %08lX WRONG\n",(U32)hr);fails++;rel(sys);rel(tex);return;}
 w2=CreateWindow("VXDX8","VXDX8: DXT race, second device",WS_OVERLAPPED|WS_CAPTION|WS_VISIBLE,320,40,96,96,0,0,GetModuleHandle(0),0);
 dr_stop=0;dr_made=0;dr_fail=0;th=CreateThread(0,0,dr_thread,(LPVOID)w2,0,&tid);
 memset(&s0,0,sizeof(s0));s0.cb=sizeof(s0);memset(&s1,0,sizeof(s1));s1.cb=sizeof(s1);if(qst)qst(&s0);
 if(qp&&qp(y0,908)==908)have_y=1;
 tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);tss(0,18,1);tss(1,1,1);shader(0x142);
 t0=GetTickCount();
 while(GetTickCount()-t0<20000){
  for(lv=0;lv<7;lv++){LR lr;const U32 d=64>>lv;if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(sys,TEX_LOCK))(sys,lv,&lr,0,0)){bad++;continue;}
   fill_level(0x31545844UL,lr.bits,lr.pitch,d,d,lvcol[(lv+frames)%7]);((F1)VT(sys,TEX_UNLOCK))(sys,lv);}
  /* (the colours turn each frame: a level copied from another record's place, or not at all, shows the wrong one) */
  {LARGE_INTEGER u0,u1;QueryPerformanceCounter(&u0);((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,29))(dev,sys,tex);QueryPerformanceCounter(&u1);ut+=(double)(u1.QuadPart-u0.QuadPart);} /* UpdateTexture: the levels Blt to video memory, published into the chain (v2.26: timed) */
  ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tex);
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);
  begin();
  for(lv=1;lv<=3;lv++){VTX q[4];const float sz=(float)(64>>lv)*0.875f,x0=(float)(lv*48),y0=40.0f;int j;
   q[0].x=NX(x0);q[0].y=NY(y0);q[0].u=0;q[0].v=0;q[1].x=NX(x0+sz);q[1].y=NY(y0);q[1].u=1;q[1].v=0;q[2].x=NX(x0);q[2].y=NY(y0+sz);q[2].u=0;q[2].v=1;q[3].x=NX(x0+sz);q[3].y=NY(y0+sz);q[3].u=1;q[3].v=1;
   for(j=0;j<4;j++){q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;}
   ((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VTX));}
  end();
  for(lv=1;lv<=3;lv++){const U32 g=bb_pixel((int)(lv*48)+(int)((64>>lv)*0.875f/2),40+(int)((64>>lv)*0.875f/2)),wnt=lvcol[(lv+frames)%7]&0xFFFFFFUL;checked++;
   if(g==0xFFFFFFFFUL||!near_rgb(g,wnt)){if(!bad)say("  21 frame %lu level %lu: %06lX, want %06lX\n",frames,lv,g,wnt);bad++;}}
  ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0);frames++;}
 dr_stop=1;WaitForSingleObject(th,10000);CloseHandle(th);DestroyWindow(w2);(void)want;
 ((F2)VT(dev,DEV_SETTEX))(dev,0,0);tss(0,1,4);tss(0,18,0);
 if(qst)qst(&s1);
 say("  21 DXT race: %lu frames, %lu levels checked, %lu wrong%s; the other thread made and freed %ld textures (%ld failed%s)\n",frames,checked,bad,bad?" WRONG":"",dr_made,dr_fail,dr_made?"":", none made: not a race");
 if(bad)fails++;if(!dr_made)incomplete++;
 if(qst){say("  21 the HAL's primitives left out during it: %lu%s\n",(U32)(s1.dropped-s0.dropped),s1.dropped!=s0.dropped?" WRONG":"");if(s1.dropped!=s0.dropped)fails++;}
 QueryPerformanceFrequency(&qf);
 say("  21 the uploads (UpdateTexture of the 7 levels, each lower level looked up in its chain): %.1f ms in all, %.1f us each (v2.26)\n",ut*1000.0/(double)qf.QuadPart,frames?ut*1e6/(double)qf.QuadPart/frames:0.0);
 if(have_y&&qp(y1,908)==908)say("  21 chain lookups read again because a record changed under them (QueryPhases 805, .843): %lu; lookups %lu, probes %lu (810-811, .844)\n",y1[805]-y0[805],y1[810]-y0[810],y1[811]-y0[811]);
 rel(tex);rel(sys);
}
/* v2.26 (.844, REVIEW_841L4 S3): RTSAME: 64 quads drawn three ways, each frame checked at every quad: (a) plainly; (b) with the bound
 * target and depth surface set again (SetRenderTarget) before every quad, 100 times over the frame (the driver must skip the flushes:
 * the picture the same, about as many engine packets as (a), QueryPhases 908 counting them); (c) with another target set and the
 * first set back between quads (the full path: 909 counting them, the picture still right) */
static int rtsame_only;
static U32 rt_frame(int how,void *rt,void *ds,void *other,U32 *bad) {
 typedef struct {float x,y,z,rhw;U32 c;} TV;U32 k,j,pk0=0,pk1=0;void *bb=0;LR lr;
 struct {DWORD cb,version,enabled,creates,dp2,legacy,rs,last_cb,last_hr,last_op,last_off,packets,dropped,drop_why,lost_why,lost_value,lost_count,build,batched,recovered,drop_state[8];} st;
 memset(&st,0,sizeof(st));st.cb=sizeof(st);if(qst){qst(&st);pk0=st.packets;}
 ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);
 begin();
 for(k=0;k<64;k++){TV q[4];const float x0=(float)((k&7)*32+4),y0=(float)((k>>3)*32+4);const U32 c=0xFF000000UL|((k*0x9E3779B1UL)>>8&0xF0F0F0UL)|0x0F0F0FUL;
  if(how==1){for(j=0;j<2;j++)((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,rt,ds);} /* (128 a frame: "100 times" and more) */
  if(how==2&&other&&!(k&7)){((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,other,0);((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,rt,ds);}
  for(j=0;j<4;j++){q[j].x=(j&1)?x0+24:x0;q[j].y=(j&2)?y0+24:y0;q[j].z=0.5f;q[j].rhw=1.0f;q[j].c=c;}
  ((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(TV));}
 end();
 if(!((HRESULT(__stdcall*)(void*,U32,U32,void**))VT(dev,DEV_BACKBUF))(dev,0,0,&bb)&&bb){
  if(!((HRESULT(__stdcall*)(void*,LR*,void*,U32))VT(bb,SURF_LOCK))(bb,&lr,0,0x10)){
   for(k=0;k<64;k++){const U32 c=((k*0x9E3779B1UL)>>8&0xF0F0F0UL)|0x0F0F0FUL;int x=(int)((k&7)*32+16),y=(int)((k>>3)*32+16);U32 v;unsigned char *row=(unsigned char*)lr.bits+y*lr.pitch;
    if(bbfmt==23){unsigned short p2=((unsigned short*)row)[x];v=((U32)(p2>>11)*255/31)<<16|((U32)((p2>>5)&63)*255/63)<<8|((U32)(p2&31)*255/31);}else v=((U32*)row)[x]&0xFFFFFFUL;
    if(!near_rgb(v,c)){if(!*bad)say("  22 way %d, quad %lu: %06lX, want %06lX\n",how,k,v,c);(*bad)++;}}
   ((F0)VT(bb,SURF_UNLOCK))(bb);}
  rel(bb);}
 ((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0);
 if(qst){qst(&st);pk1=st.packets;}
 return pk1-pk0;
}
static void t_rtsame(void) {
 void *rt=0,*ds=0,*other=0;U32 how,f,bad[3]={0,0,0},pk[3]={0,0,0};static DWORD y0[924],y1[924];int have=0;
 ((HRESULT(__stdcall*)(void*,void**))VT(dev,DEV_GETRT))(dev,&rt);((HRESULT(__stdcall*)(void*,void**))VT(dev,DEV_GETDS))(dev,&ds);
 if(!rt){say("  22 GetRenderTarget failed WRONG\n");fails++;return;}
 ((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,void**))VT(dev,25))(dev,64,64,bbfmt,0,0,&other); /* CreateRenderTarget, lockable 0 */
 if(!other)say("  22 (CreateRenderTarget refused: way 3 not run)\n");
 rs(137,0);rs(7,0);rs(22,1);shader(0x44); /* LIGHTING off, ZENABLE off, CULL_NONE; XYZRHW | DIFFUSE */
 if(qp&&qp(y0,924)==924)have=1;
 for(how=0;how<3;how++){if(how==2&&!other)continue;for(f=0;f<20;f++)pk[how]+=rt_frame((int)how,rt,ds,other,&bad[how]);}
 if(have&&qp(y1,924)==924)say("  22 SETRENDERTARGETs the driver found changed nothing %lu, changed something %lu (QueryPhases 908-909, .844)\n",y1[908]-y0[908],y1[909]-y0[909]);
 say("  22 20 frames each: plain %lu engine packets, %lu wrong; the same target set 128 times a frame %lu packets, %lu wrong; another target and back 8 times a frame %lu packets, %lu wrong\n",pk[0],bad[0],pk[1],bad[1],pk[2],bad[2]);
 if(bad[0]|bad[1]|bad[2]){fails++;say("  22 pictures differ WRONG\n");}
 if(pk[0]&&pk[1]>pk[0]+pk[0]/4){fails++;say("  22 the repeated SETRENDERTARGETs still broke the batches (%lu packets against %lu) WRONG\n",pk[1],pk[0]);}
 if(have&&y1[908]==y0[908]){fails++;say("  22 none was found to change nothing WRONG (the runtime may filter them: see the counts)\n");}
 ((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,rt,ds);rs(7,1);
 rel(other);rel(ds);rel(rt);
}
static void t_one_format(const char *name,U32 fmt,U32 size,U32 pool) {
 void *tex=0;U32 lv,k,levels=0,first;HRESULT hr;VTX q[4];char what[96];static const float qs[4]={28,12,6,3};
 for(lv=size;lv;lv>>=1)levels++;
 first=size==64?1:3; /* the level a 28 pixel quad reads: 64 / 28 -> 1, 256 / 28 -> 3 */
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32))VT(d3d,D3D_FMTCHECK))(d3d,0,1,bbfmt,0,3,fmt)){sprintf(what,"13 %s %lux%lu pool %lu",name,size,size,pool);skip(what,"Direct3D 8 does not offer the format");cell_n+=4;return;}
 /* v1.9: a default-pool texture (pool 0) cannot be locked (Direct3D 8's rule: LockRect failed in v1.6-v1.8, the test's fault): it is filled
  * as a program fills one, by UpdateTexture from a system-memory texture (pool 2) */
 {void *dst=0,*fill;const U32 fpool=pool?pool:2;
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,size,size,levels,0,fmt,fpool,&tex);
 if(hr||!tex){say("  13 %s %lux%lu pool %lu: CreateTexture %08lX WRONG\n",name,size,size,fpool,(U32)hr);fails++;cell_n+=5;return;}
 fill=tex;
 for(lv=0;lv<levels;lv++){LR lr;U32 d=size>>lv;
  hr=((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(fill,TEX_LOCK))(fill,lv,&lr,0,0);
  if(hr){say("  13 %s pool %lu: LockRect level %lu %08lX WRONG\n",name,fpool,lv,(U32)hr);fails++;rel(tex);cell_n+=5;return;}
  fill_level(fmt,lr.bits,lr.pitch,d,d,lvcol[lv]);
  ((F1)VT(fill,TEX_UNLOCK))(fill,lv);}
 if(!pool){
  hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,size,size,levels,0,fmt,0,&dst);
  if(hr||!dst){say("  13 %s %lux%lu pool 0: CreateTexture %08lX WRONG\n",name,size,size,(U32)hr);fails++;rel(tex);cell_n+=5;return;}
  hr=((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,29))(dev,tex,dst); /* UpdateTexture */
  if(hr){say("  13 %s %lux%lu pool 0: UpdateTexture %08lX WRONG\n",name,size,size,(U32)hr);fails++;rel(tex);rel(dst);cell_n+=5;return;}
  rel(tex);tex=dst;}}
 ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tex);tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);shader(0x142);
 for(k=0;k<5;k++){const float sz=k?qs[k-1]:28.0f;float x0,y0,x1,y1;int j;const U32 want=k?lvcol[first+k-1]:lvcol[0];
  cell();x0=(float)px-sz/2;y0=(float)py-sz/2;x1=x0+sz;y1=y0+sz;
  q[0].x=NX(x0);q[0].y=NY(y0);q[0].u=0;q[0].v=0;q[1].x=NX(x1);q[1].y=NY(y0);q[1].u=1;q[1].v=0;q[2].x=NX(x0);q[2].y=NY(y1);q[2].u=0;q[2].v=1;q[3].x=NX(x1);q[3].y=NY(y1);q[3].u=1;q[3].v=1;
  for(j=0;j<4;j++){q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;}
  tss(0,18,k?1:0); /* MIPFILTER: NONE for level 0, POINT for the others */
  /* v1.7 (outside review of E792, I1): ValidateDevice between binding the texture and drawing with it (the driver read the texture's
   * surface again there, through a pointer Direct3D 8 no longer keeps good, and kept what it found) */
  if(k==1){U32 passes=0;HRESULT vh=((HRESULT(__stdcall*)(void*,U32*))VT(dev,64))(dev,&passes);if(vh)say("     (ValidateDevice with this texture: %08lX)\n",(U32)vh);}
  begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VTX));end();
  if(k)sprintf(what,"13 %s %lux%lu pool %lu: level %lu",name,size,size,pool,first+k-1);else sprintf(what,"13 %s %lux%lu pool %lu: level 0",name,size,size,pool);
  expect(what,want);}
 tss(0,18,0);tss(0,1,3);((F2)VT(dev,DEV_SETTEX))(dev,0,0);shader(0x42);rel(tex);
}
static void t_formats(void) {
 t_one_format("X8R8G8B8",22,64,1);t_one_format("A8R8G8B8",21,64,1);t_one_format("R5G6B5",23,64,1);t_one_format("A1R5G5B5",25,64,1);t_one_format("A4R4G4B4",26,64,1);
 t_one_format("DXT1",0x31545844UL,64,1);t_one_format("DXT3",0x33545844UL,64,1);t_one_format("DXT5",0x35545844UL,64,1);
 t_one_format("R5G6B5",23,256,1);t_one_format("DXT1",0x31545844UL,256,1);
 t_one_format("R5G6B5",23,64,0);t_one_format("DXT1",0x31545844UL,64,0);
 hal_dump("after the texture formats");
}
static void t_multiply(void) {
 V q[4];float m[16];int p0x,p0y;
 if((cell_n&7)==7)cell_n++;
 cell();p0x=px;p0y=py;q_strip(q,0xFFFF80);cell(); /* the square is the first cell's; the matrix moves it one cell to the right (32 pixels = 0.25) */
 memcpy(m,ident,sizeof(m));m[12]=0.25f;
 ((F2P)VT(dev,DEV_SETTRANSFORM))(dev,256,(void*)ident);((F2P)VT(dev,DEV_MULTRANSFORM))(dev,256,(void*)m);shader(0x42);
 begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(V));end();
 ((F2P)VT(dev,DEV_SETTRANSFORM))(dev,256,(void*)ident);
 expect("11 MultiplyTransform: the square one cell to the right",0xFFFF80);expect_at("11 and not where its vertices are",p0x,p0y,BG);
}
/* v2.3 (driver .810, review of .809 item A: GTA3's flashing): buffers made and destroyed by the hundred while a texture and a vertex buffer
 * stay. Direct3D 8 numbers buffers apart from textures, so destroyed buffers' handles are live textures' numbers: before .810 a destroyed
 * buffer was never forgotten (the table filled, buffers were refused) and the .809 handle fallback could forget a texture of the same
 * number. After the churn both must still draw, and the driver's buffer table must hold no more than before (QueryPhases 613, 615). */
static int phases(DWORD *o); /* below */
/* (qp: declared above t_vs, v2.9) */
static void t_churn(void) {
 void *tex=0,*vb;V *v;VTX q[4];U32 fmt=22,k,x,y;HRESULT hr;LR lr;int p[2][2],round;DWORD a[620],b[620];int ha=0;
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32))VT(d3d,D3D_FMTCHECK))(d3d,0,1,bbfmt,0,3,22))fmt=23;
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,8,8,1,0,fmt,1,&tex);
 if(hr||!tex){say("  13 CreateTexture 8x8 (managed): %08lX\n",(U32)hr);fails++;cell_n+=4;return;}
 if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(tex,TEX_LOCK))(tex,0,&lr,0,0)){say("  13 LockRect failed\n");fails++;rel(tex);cell_n+=4;return;}
 for(y=0;y<8;y++)for(x=0;x<8;x++){if(fmt==22)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFF20C0E0UL;else ((unsigned short*)((char*)lr.bits+y*lr.pitch))[x]=(unsigned short)((4<<11)|(48<<5)|28);}
 ((F1)VT(tex,TEX_UNLOCK))(tex,0);
 vb=mkvb(6*sizeof(V),0x42,0);if(!vb){fails++;rel(tex);cell_n+=4;return;}
 if(phases(a)==620)ha=1;
 for(round=0;round<2;round++){
  cell();p[0][0]=px;p[0][1]=py;
  v=lock(vb);if(!v){fails++;break;}q_list(v,0xFF8000);unlock(vb);stream(0,vb,sizeof(V));shader(0x42);begin();draw(4,0,2);end();stream(0,0,0);
  cell();p[1][0]=px;p[1][1]=py;
  q[0].x=NX(cx0);q[0].y=NY(cy0);q[0].u=0;q[0].v=0;q[1].x=NX(cx1);q[1].y=NY(cy0);q[1].u=1;q[1].v=0;q[2].x=NX(cx0);q[2].y=NY(cy1);q[2].u=0;q[2].v=1;q[3].x=NX(cx1);q[3].y=NY(cy1);q[3].u=1;q[3].v=1;
  for(k=0;k<4;k++){q[k].z=0.5f;q[k].c=0xFFFFFFFFUL;}
  ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tex);tss(0,1,2);tss(0,2,2);shader(0x142);
  begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VTX));end();
  tss(0,1,3);((F2)VT(dev,DEV_SETTEX))(dev,0,0);shader(0x42);
  expect_at(round?"13 after 400 buffers made and destroyed: the vertex buffer":"13 the vertex buffer",p[0][0],p[0][1],0xFF8000);
  expect_at(round?"13 after 400 buffers made and destroyed: the texture":"13 the texture",p[1][0],p[1][1],fmt==22?0x20C0E0:0x21C2E7);
  if(round)break;
  for(k=0;k<200;k++){void *b1=0,*b2=0;
   ((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev,DEV_CREATEVB))(dev,64+k*4,8,0x42,0,&b1);
   ((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,void**))VT(dev,DEV_CREATEIB))(dev,32+k*2,8,101,0,&b2);
   rel(b1);rel(b2);}}
 if(ha&&phases(b)==620){U32 grew=b[613]>a[613]?b[613]-a[613]:0;
  say("  13 the driver's buffer table: %lu in use before, %lu after (peak %lu of 2048), %lu forgotten at DestroySurface during the churn %s\n",a[613],b[613],b[614],b[615]-a[615],grew>4?"WRONG: they are not forgotten":"ok");
  if(grew>4)fails++;}
 else say("  13 (the driver's counters not read: a driver before .810)\n");
 rel(vb);rel(tex);
}
/* v2.3 (driver .810, review of .809 B6 and B1): a cube map of render-target faces. Each face drawn into with no depth surface (+X: a
 * green square over its red clear with ZENABLE on, which .809 left out; -Z: a blue clear), then the cube sampled on two squares by
 * direction (+X, -Z). Before .810 CreateCubeTexture with RENDERTARGET failed though the format answer offered it. */
typedef struct {float x,y,z;U32 c;float u,v,w;} V3;
static void t_cubert(void) {
 void *cube=0,*rt=0,*ds=0,*f=0;HRESULT hr;V q[6];V3 t[4];int p[2][2],k;static const float dir[2][3]={{1,0,0},{0,0,-1}};static const U32 want[2]={0x00FF00,0x0000FF};
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATECUBE))(dev,32,1,1,bbfmt,0,&cube);
 if(hr||!cube){say("  14 CreateCubeTexture 32, RENDERTARGET, the display's format: %08lX WRONG (the format answer offers a cube render target)\n",(U32)hr);fails++;cell_n+=2;return;}
 ((HRESULT(__stdcall*)(void*,void**))VT(dev,DEV_GETRT))(dev,&rt);((HRESULT(__stdcall*)(void*,void**))VT(dev,DEV_GETDS))(dev,&ds);
 for(k=0;k<2;k++){U32 face=k?5:0;f=0;
  if(((HRESULT(__stdcall*)(void*,U32,U32,void**))VT(cube,CUBE_SURF))(cube,face,0,&f)||!f){say("  14 GetCubeMapSurface %lu failed\n",face);fails++;continue;}
  hr=((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,f,0);
  if(hr){say("  14 SetRenderTarget(cube face %lu, no depth): %08lX WRONG\n",face,(U32)hr);fails++;rel(f);continue;}
  ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,k?0xFF0000FFUL:0xFFFF0000UL,1.0f,0);
  if(!k){int j;float c[6][2]={{-1,1},{1,1},{-1,-1},{1,1},{1,-1},{-1,-1}};for(j=0;j<6;j++){q[j].x=c[j][0];q[j].y=c[j][1];q[j].z=0.5f;q[j].c=0xFF00FF00UL;}
   rs(7,1);shader(0x42);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,4,2,q,sizeof(V));end();rs(7,0);} /* ZENABLE on, no depth surface */
  rel(f);}
 ((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_SETRT))(dev,rt,ds);rel(rt);rel(ds);
 ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)cube);tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);shader(0x142|0x10000); /* TEXCOORDSIZE3(0) */
 for(k=0;k<2;k++){int j;cell();p[k][0]=px;p[k][1]=py;
  t[0].x=NX(cx0);t[0].y=NY(cy0);t[1].x=NX(cx1);t[1].y=NY(cy0);t[2].x=NX(cx0);t[2].y=NY(cy1);t[3].x=NX(cx1);t[3].y=NY(cy1);
  for(j=0;j<4;j++){t[j].z=0.5f;t[j].c=0xFFFFFFFFUL;t[j].u=dir[k][0];t[j].v=dir[k][1];t[j].w=dir[k][2];}
  begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,t,sizeof(V3));end();}
 tss(0,1,3);((F2)VT(dev,DEV_SETTEX))(dev,0,0);shader(0x42);
 expect_at("14 cube face +X: drawn into with ZENABLE on and no depth (green)",p[0][0],p[0][1],want[0]);
 expect_at("14 cube face -Z: cleared as a render target (blue)",p[1][0],p[1][1],want[1]);
 rel(cube);
}
/* v2.3 (driver .810, review of .809 T3): a state block that records a vertex shader and stream 0, applied after both were changed: the
 * draw must read the recorded stream (the runtime replays the DirectX 8 state, or the driver's layer does) */
static void t_stateblock(void) {
 void *va=mkvb(6*sizeof(V),0x42,0),*vb=mkvb(6*sizeof(V),0x42,0);V *v;U32 tok=0;HRESULT hr;
 if(!va||!vb){fails++;rel(va);rel(vb);cell_n++;return;}
 cell();v=lock(va);if(v){q_list(v,0xFF00FF);unlock(va);}v=lock(vb);if(v){q_list(v,0x808080);unlock(vb);}
 ((F0)VT(dev,DEV_BEGINSB))(dev);stream(0,va,sizeof(V));shader(0x42);hr=((HRESULT(__stdcall*)(void*,U32*))VT(dev,DEV_ENDSB))(dev,&tok);
 if(hr){say("  15 EndStateBlock: %08lX\n",(U32)hr);fails++;rel(va);rel(vb);return;}
 stream(0,vb,sizeof(V));shader(0x42);
 ((HRESULT(__stdcall*)(void*,U32))VT(dev,DEV_APPLYSB))(dev,tok);
 begin();draw(4,0,2);end();
 expect("15 a state block's stream applied: its vertices drawn (magenta, not grey)",0xFF00FF);
 ((HRESULT(__stdcall*)(void*,U32))VT(dev,DEV_DELSB))(dev,tok);stream(0,0,0);rel(va);rel(vb);
}
/* v2.5 (driver .820, outside review of 818B, B7): CreateStateBlock (all states) made with stage 0 taking TFACTOR (green), the factor and the
 * stage then changed (red, the diffuse colour), the block applied and a grey square drawn: green when the block put the states back.
 * v2.6 (driver .821): .820's count of the runtime's STATESET CREATE read 0 on the VX855 and VX900 (the runtime keeps the block itself on
 * this non-pure device): the driver's CREATE code and the count deleted, the picture check kept */
enum {DEV_CREATESB=57};
static void t_createsb(void) {
 V v[6];U32 tok=0;HRESULT hr;
 cell();q_list(v,0x808080);
 rs(60,0xFF00FF00UL);tss(0,1,2);tss(0,2,3); /* TEXTUREFACTOR green; COLOROP SELECTARG1, COLORARG1 TFACTOR */
 hr=((HRESULT(__stdcall*)(void*,U32,U32*))VT(dev,DEV_CREATESB))(dev,1,&tok);
 if(hr){say("  18 CreateStateBlock(ALL): %08lX\n",(U32)hr);fails++;setup();return;}
 rs(60,0xFFFF0000UL);tss(0,1,3); /* the factor red, the stage back to the diffuse colour */
 ((HRESULT(__stdcall*)(void*,U32))VT(dev,DEV_APPLYSB))(dev,tok);
 shader(0x42);begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,4,2,v,sizeof(V));end();
 expect("18 CreateStateBlock(ALL) applied: TFACTOR green, not the grey or red",0x00FF00);
 ((HRESULT(__stdcall*)(void*,U32))VT(dev,DEV_DELSB))(dev,tok);setup();
}
/* v2.4 (driver .810, review of .809 B4): a mip chain in a fragmented heap. Forty 32x32 and forty 16x16 textures made in video memory one after
 * another, the 32x32 ones freed (4 KB holes), then a 64x64 chain of 7 levels, each level its own colour, loaded by UpdateTexture from a
 * system-memory copy. DirectDraw puts levels 1 and 2 in the holes, below level 0, where the sampler cannot take them: the texture draws
 * level 0 (red) at every size. .810-.811 passed it with a costly layout (removed in .812); WRONG here until the chain is staged where the
 * sampler can read it. The squares must show the level their size picks (POINT mip filter); the driver's counters
 * (QueryPhases 646, 647) say whether any chain was still drawn without its levels for where they lay. */
static void t_mipfrag_f(U32 fmt0);
/* v2.34 (.856, REVIEW_854C 53i): also in the desktop's own format (R5G6B5 on a 16-bit desktop): DirectDraw marks no pixel format on such
 * a surface, and 42d's chain block skipped exactly those (T854's 16-bit desktops ran X8R8G8B8, which has the flag) */
static void t_mipfrag(void) {t_mipfrag_f(22);if(bbfmt==23){say("  16b the same chain in the desktop's own format, R5G6B5 (.856 53i):\n");t_mipfrag_f(23);}}
static void t_mipfrag_f(U32 fmt0) {
 void *hole[80],*sys=0,*tex=0;U32 fmt=fmt0,lv,k;HRESULT hr;VTX q[4];int p[4][2];DWORD a[656],b[656];int ha=0;
 static const U32 col[7]={0xFF0000,0x00FF00,0x0000FF,0xFFFF00,0xFF00FF,0x00FFFF,0xFFFFFF};
 static const float size[4]={56,28,14,7};static const char *nm[4]={"16 fragmented heap, 56 pixels: level 0 (red)","16 fragmented heap, 28 pixels: level 1 (green)",
  "16 fragmented heap, 14 pixels: level 2 (blue)","16 fragmented heap, 7 pixels: level 3 (yellow)"};
 if(fmt0==22&&((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32))VT(d3d,D3D_FMTCHECK))(d3d,0,1,bbfmt,0,3,22))fmt=23;
 memset(hole,0,sizeof(hole));
 for(k=0;k<80;k++)((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,(k&1)?16:32,(k&1)?16:32,1,0,fmt,0,&hole[k]);
 for(k=0;k<80;k+=2)if(hole[k]){rel(hole[k]);hole[k]=0;}
 if(qp&&qp(a,656)==656)ha=1;
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,7,0,fmt,2,&sys);
 if(!hr&&sys)hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATETEX))(dev,64,64,7,0,fmt,0,&tex);
 if(hr||!sys||!tex){say("  16 CreateTexture 64x64, 7 levels (system memory, then video memory): %08lX\n",(U32)hr);fails++;cell_n+=4;goto done;}
 for(lv=0;lv<7;lv++){LR lr;U32 s2=64>>lv,x,y;
  if(((HRESULT(__stdcall*)(void*,U32,LR*,void*,U32))VT(sys,TEX_LOCK))(sys,lv,&lr,0,0)){say("  16 LockRect level %lu failed\n",lv);fails++;cell_n+=4;goto done;}
  for(y=0;y<s2;y++)for(x=0;x<s2;x++){if(fmt==22)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFF000000UL|col[lv];
   else ((unsigned short*)((char*)lr.bits+y*lr.pitch))[x]=(unsigned short)(((col[lv]>>19)&31)<<11|((col[lv]>>10)&63)<<5|((col[lv]>>3)&31));}
  ((F1)VT(sys,TEX_UNLOCK))(sys,lv);}
 {
 hr=((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_UPDATETEX))(dev,sys,tex);
 if(hr){say("  16 UpdateTexture: %08lX\n",(U32)hr);fails++;cell_n+=4;goto done;}
 ((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,1,BG,1.0f,0); /* (makes the runtime send what it holds) */
 }
 ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)tex);tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);tss(0,18,1);shader(0x142); /* SELECTARG1 TEXTURE; MAG, MIN, MIP POINT */
 for(k=0;k<4;k++){float x0,y0,x1,y1;int j;cell();if(k==0){cell();cell();} /* 56 pixels: two empty cells after it */
  p[k][0]=px;p[k][1]=py;x0=(float)px-size[k]/2;y0=(float)py-size[k]/2;x1=x0+size[k];y1=y0+size[k];
  q[0].x=NX(x0);q[0].y=NY(y0);q[0].u=0;q[0].v=0;q[1].x=NX(x1);q[1].y=NY(y0);q[1].u=1;q[1].v=0;q[2].x=NX(x0);q[2].y=NY(y1);q[2].u=0;q[2].v=1;q[3].x=NX(x1);q[3].y=NY(y1);q[3].u=1;q[3].v=1;
  for(j=0;j<4;j++){q[j].z=0.5f;q[j].c=0xFFFFFFFFUL;}
  begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(VTX));end();}
 tss(0,18,0);tss(0,1,3);((F2)VT(dev,DEV_SETTEX))(dev,0,0);shader(0x42);
 for(k=0;k<4;k++)expect_at(nm[k],p[k][0],p[k][1],col[k]);
 if(ha&&qp(b,656)==656)say("  16 chains drawn without their levels for where the heap put them %lu, MAXMIPLEVEL draws from one level %lu (QueryPhases 646, 647)\n",b[646]-a[646],b[647]-a[647]);
 else say("  16 (the driver's placement counters not read: a driver before .810)\n");
 done:
 rel(tex);rel(sys);for(k=0;k<80;k++)rel(hole[k]);
}
/* v2.4b (driver .810B, review of .810 point 1; .809 B5): UpdateTexture on a cube map. A system-memory cube, each face its own colour, loaded
 * into a video-memory cube and sampled by direction (+X, +Y, -Z). (.812 on the VX855: no TEXBLT came for it, as for case 16; the driver's
 * TEXBLT path is gone from .813: Direct3D 8 loads both by Blt.) */
static void t_cubeupd(void) {
 void *sys=0,*cube=0;HRESULT hr;V3 t[4];int p[3][2],k;U32 fmt=22,fc,lv,nl;
 static const U32 col[6]={0xFF0000,0x00FFFF,0x00FF00,0xFF00FF,0xFFFF00,0x0000FF};static const float dir[3][3]={{1,0,0},{0,1,0},{0,0,-1}};static const int face_of[3]={0,2,5};
 if(((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,U32))VT(d3d,D3D_FMTCHECK))(d3d,0,1,bbfmt,0,5,22))fmt=23;
 nl=(caps[15]&0x10000UL)?2:1; /* v2.4c: two levels only where D3DPTEXTURECAPS_MIPCUBEMAP is offered (.811: 8876086C without it) */
 hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATECUBE))(dev,32,nl,0,fmt,2,&sys);
 if(!hr&&sys)hr=((HRESULT(__stdcall*)(void*,U32,U32,U32,U32,U32,void**))VT(dev,DEV_CREATECUBE))(dev,32,nl,0,fmt,0,&cube);
 if(hr||!sys||!cube){say("  17 CreateCubeTexture 32, %lu level(s) (system memory, then video memory): %08lX WRONG\n",nl,(U32)hr);fails++;rel(sys);rel(cube);cell_n+=3;return;}
 for(fc=0;fc<6;fc++)for(lv=0;lv<nl;lv++){LR lr;U32 s2=32>>lv,x,y;
  if(((HRESULT(__stdcall*)(void*,U32,U32,LR*,void*,U32))VT(sys,16))(sys,fc,lv,&lr,0,0)){say("  17 cube LockRect face %lu level %lu failed\n",fc,lv);fails++;rel(sys);rel(cube);cell_n+=3;return;}
  for(y=0;y<s2;y++)for(x=0;x<s2;x++){if(fmt==22)((U32*)((char*)lr.bits+y*lr.pitch))[x]=0xFF000000UL|col[fc];
   else ((unsigned short*)((char*)lr.bits+y*lr.pitch))[x]=(unsigned short)(((col[fc]>>19)&31)<<11|((col[fc]>>10)&63)<<5|((col[fc]>>3)&31));}
  ((F2)VT(sys,17))(sys,fc,lv);}
 hr=((HRESULT(__stdcall*)(void*,void*,void*))VT(dev,DEV_UPDATETEX))(dev,sys,cube);
 if(hr){say("  17 UpdateTexture (cube): %08lX WRONG\n",(U32)hr);fails++;rel(sys);rel(cube);cell_n+=3;return;}
 ((F2)VT(dev,DEV_SETTEX))(dev,0,(U32)cube);tss(0,1,2);tss(0,2,2);tss(0,16,1);tss(0,17,1);shader(0x142|0x10000); /* TEXCOORDSIZE3(0) */
 for(k=0;k<3;k++){int j;cell();p[k][0]=px;p[k][1]=py;
  t[0].x=NX(cx0);t[0].y=NY(cy0);t[1].x=NX(cx1);t[1].y=NY(cy0);t[2].x=NX(cx0);t[2].y=NY(cy1);t[3].x=NX(cx1);t[3].y=NY(cy1);
  for(j=0;j<4;j++){t[j].z=0.5f;t[j].c=0xFFFFFFFFUL;t[j].u=dir[k][0];t[j].v=dir[k][1];t[j].w=dir[k][2];}
  begin();((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,t,sizeof(V3));end();}
 tss(0,1,3);((F2)VT(dev,DEV_SETTEX))(dev,0,0);shader(0x42);
 expect_at("17 cube loaded by UpdateTexture: +X (red)",p[0][0],p[0][1],col[face_of[0]]);
 expect_at("17 cube loaded by UpdateTexture: +Y (green)",p[1][0],p[1][1],col[face_of[1]]);
 expect_at("17 cube loaded by UpdateTexture: -Z (blue)",p[2][0],p[2][1],col[face_of[2]]);
 rel(cube);rel(sys);
}
/* v2.4c (driver .812): VXDX8 MIPAB is gone with what it measured (.810's one-block mip chains: 20% fewer textures fit, frames 0.7-2.7%
 * slower, far slower near full, on all three chips in .811; the driver is back to .809's allocation) */
static void t_clip(void) {
 V q[4],l[2];int lx,ly;HRESULT h1,h2;const float past=sw?100000.0f:300.0f; /* the software device: far past any guard band, so Direct3D 8's clipper has to cut it */
 while((cell_n&7)!=7)cell_n++; /* the last column */
 cell();cx1=cx0+past;q_strip(q,0x40FF40);shader(0x42);
 begin();h1=((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,5,2,q,sizeof(V));end();
 expect("12 a square that leaves the screen on the right",0x40FF40);
 while((cell_n&7)!=7)cell_n++;
 cell();lx=px;ly=py;vset(l,cx0,(float)py,0xFFFFFF);vset(l+1,cx0+past,(float)py,0xFFFFFF);
 begin();h2=((HRESULT(__stdcall*)(void*,U32,U32,const void*,U32))VT(dev,DEV_DRAWUP))(dev,2,1,l,sizeof(V));end();
 if(h1||h2)say("  DrawPrimitiveUP: square %08lX, line %08lX\n",(U32)h1,(U32)h2);
 expect_near("12 a line that leaves the screen on the right",lx,ly,0xFFFFFF);
}

static const char *stat_name[40]={"calls","segments","DRAWPRIMITIVE","DRAWINDEXEDPRIMITIVE","DRAWPRIMITIVE2","DRAWINDEXEDPRIMITIVE2","CLIPPEDTRIANGLEFAN","rebased",
 "32-bit index draws","draws without a drawable shader","pixel shader commands","BUFFERBLT","MULTIPLYTRANSFORM","buffers known","buffer table full","bad buffers",
 "streams above 15","DirectX 7 contexts","commands for the runtime's parser","GetDriverInfo2","caps asked","formats asked","DXVERSION","GetDriverInfo2 not answered",
 "state-block commands","full-buffer flushes","context scans","patches","declarations not drawable","declarations drawn direct","runtime version","failed segments",
 "draws past the stream","gathered draws","gathered vertices","draws a primitive at a time","filter values translated","declarations gathered","filter fix-ups","busy answers taken up"};
static DWORD ph0[620],ph1[620];static int nph;
static int phases(DWORD *o) {return qp&&qp(o,620)==620?620:0;} /* 620 words: a HAL with the layer (.768: word 560 the switch, 561-600 the counters) */

static int run(int software) {
 PP pp;HWND wnd;WNDCLASS wc;HRESULT hr;MSG msg;int f0=fails;
 sw=software;cell_n=0;
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=DefWindowProc;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="VXDX8";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);RegisterClass(&wc);
 wnd=CreateWindow("VXDX8",software?"VXDX8: software vertex processing":"VXDX8: hardware vertex processing",WS_OVERLAPPED|WS_CAPTION|WS_VISIBLE,40,40,264,284,0,0,wc.hInstance,0);
 memset(&pp,0,sizeof(pp));pp.bw=256;pp.bh=256;pp.bfmt=bbfmt;pp.bcount=1;pp.swap=3;pp.wnd=wnd;pp.windowed=1;pp.autoz=1;pp.zfmt=80;pp.flags=1;
 dev=0;hr=((HRESULT(__stdcall*)(void*,U32,U32,HWND,U32,PP*,void**))VT(d3d,D3D_CREATEDEV))(d3d,0,1,wnd,software?0x20:0x40,&pp,&dev);
 say("== %s vertex processing: CreateDevice %08lX\n",software?"software":"hardware",(U32)hr);
 if(hr||!dev){fails++;DestroyWindow(wnd);return 0;}
 at("Clear");((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);
 at("the first states");setup();
 if(cull_only){at("engine cull");t_cullhw();}else if(rtsame_only){at("same target");t_rtsame();}else if(dxtrace_only){at("DXT race");t_dxtrace();}else if(mg_only){at("managed textures");t_managed();}else if(churn_only){at("texture churn");((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);cell_n=0;setup();t_texchurn(60000UL);}else if(wrap_only){at("ring wraps");t_wrap();}else if(gu_only){at("give-up");t_giveup();}else if(vs_only){at("vertex shaders");t_vs();}else if(psgen_only){at("pixel shader generator");t_psgen();}else if(ps_only){at("pixel shaders");t_ps();}else if(tex_only){at("texture formats");t_formats();}else{
 at("plain draws");t_plain();at("indexed draws");t_indexed(0);if(caps[46]>0xFFFFUL)t_indexed(1);else {skip("3 32-bit indices","MaxVertexIndex is 65535");cell_n+=2;}
 at("wide range");t_wide();at("many");t_many();at("thin");t_thin();at("user-pointer draws");t_up();at("two streams");t_streams();at("order");t_order();at("mip");t_mip();at("multiply");t_multiply();at("create state block");t_createsb();at("clip");t_clip();at("churn");t_churn();at("cube render target");t_cubert();at("state block");t_stateblock();at("fragmented mip chain");t_mipfrag();at("cube by UpdateTexture");t_cubeupd();at("four stages");if(caps[37]>=4&&caps[38]>=4){rs(27,0);rs(15,0);rs(28,0);rs(7,0);{U32 k4;for(k4=0;k4<4;k4++)tss(k4,24,0);}t_ff4();t_ff4m();t_ff4w();}else{skip("14 four stages (t_ff4, t_ff4m)","MaxTextureBlendStages or MaxSimultaneousTextures below 4");cell_n+=3;} /* (blending, alpha test, fog and depth off; no texture transforms: what the earlier cases left) */ /* v2.49 (.884, T883: in the pixel-shader section only VXDX8 PS ran them): fixed-function cases, in every run */
  at("848");((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);cell_n=0;setup();t_848(); /* v2.29: a cleared target of its own */
  at("849");((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);cell_n=0;setup();t_849(); /* v2.30 */
  at("churn");((HRESULT(__stdcall*)(void*,U32,void*,U32,U32,float,U32))VT(dev,DEV_CLEAR))(dev,0,0,3,BG,1.0f,0);cell_n=0;setup();t_texchurn(8000UL); /* v2.31 (.850 33d) */
 }
 at("Present");((HRESULT(__stdcall*)(void*,void*,void*,HWND,void*))VT(dev,DEV_PRESENT))(dev,0,0,0,0);at("presented");
 while(PeekMessage(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);}
 Sleep(1500);
 rel(dev);dev=0;DestroyWindow(wnd);
 say("   %s vertex processing: %d wrong\n",software?"software":"hardware",fails-f0);
 return 1;
}
int main(void) {
 HMODULE d8;void *(__stdcall *create)(U32);MODE mode;HRESULT hr;char path[MAX_PATH],*s;int k;HANDLE vxd;
 GetModuleFileName(0,path,sizeof(path));s=strrchr(path,'\\');if(s)strcpy(s+1,"VXDX8.LOG");logf=fopen(path,"w");
 tex_only=strstr(GetCommandLineA()," TEX")!=0||strstr(GetCommandLineA()," tex")!=0;
 psgen_only=strstr(GetCommandLineA()," PSGEN")!=0||strstr(GetCommandLineA()," psgen")!=0; /* v2.40 */
 ps_only=!psgen_only&&(strstr(GetCommandLineA()," PS")!=0||strstr(GetCommandLineA()," ps")!=0);
 vs_only=strstr(GetCommandLineA()," VS")!=0||strstr(GetCommandLineA()," vs")!=0;
 gu_only=strstr(GetCommandLineA()," GIVEUP")!=0||strstr(GetCommandLineA()," giveup")!=0;
 wrap_only=strstr(GetCommandLineA()," WRAP")!=0||strstr(GetCommandLineA()," wrap")!=0; /* v2.18 */
 mg_only=strstr(GetCommandLineA()," MANAGED")!=0||strstr(GetCommandLineA()," managed")!=0; /* v2.24 */
 churn_only=strstr(GetCommandLineA()," TEXCHURN")!=0||strstr(GetCommandLineA()," texchurn")!=0; /* v2.31 (.850 33d) */ if(churn_only)tex_only=0; /* v2.32 (.852, REVIEW_850C 40e): " TEX" matched TEXCHURN: the churn run checked for DXT Blts it never made (a tester fault) */
 dxtrace_only=strstr(GetCommandLineA()," DXTRACE")!=0||strstr(GetCommandLineA()," dxtrace")!=0; /* v2.25 */
 rtsame_only=strstr(GetCommandLineA()," RTSAME")!=0||strstr(GetCommandLineA()," rtsame")!=0; /* v2.26 */
 cull_only=strstr(GetCommandLineA()," CULLHW")!=0||strstr(GetCommandLineA()," cullhw")!=0; /* v2.19 */
 say("VXDX8 v2.51 (driver .888): the DirectX 8 driver interface%s\n",psgen_only?" (PSGEN: the pixel shader generator's drawable forms)":churn_only?" (TEXCHURN: textures made and freed, 60 s)":cull_only?" (CULLHW: the engine's back-face cull, an A/B)":wrap_only?" (WRAP: ring wraps under load)":rtsame_only?" (RTSAME: SETRENDERTARGET to the bound target, the flushes skipped)":dxtrace_only?" (DXTRACE: DXT chain uploads while another thread makes and frees textures)":mg_only?" (MANAGED: managed textures evicted and restored)":gu_only?" (GIVEUP: a give-up while drawing)":vs_only?" (VS: the vertex shaders alone)":ps_only?" (PS: the pixel shaders alone)":tex_only?" (TEX: the texture formats alone)":"");
 vxd=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);
 if(vxd!=INVALID_HANDLE_VALUE){DWORD in=0x75,o[8],got=0;memset(o,0,sizeof(o));DeviceIoControl(vxd,0x85500022UL,&in,4,o,32,&got,0);say("driver build .%lu, device 1106:%04lX\n",o[1],o[2]&0xFFFF);CloseHandle(vxd);}
 else say("the VIA Chrome9 driver does not answer (another display driver?): the pictures are still checked\n");
 {char dll[MAX_PATH];UINT n=GetSystemDirectoryA(dll,MAX_PATH-16);HMODULE h=0;
  if(n&&n<MAX_PATH-16){strcpy(dll+n,dll[n-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");h=LoadLibraryA(dll);}
  qp=h?(DWORD (WINAPI *)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryPhases"):0;
  qev=h?(DWORD (WINAPI *)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryEvents"):0;qst=h?(DWORD (WINAPI *)(void*))GetProcAddress(h,"VX_D3D_QueryStats"):0;vsq=h?(DWORD (WINAPI *)(DWORD))GetProcAddress(h,"VX_D3D_VsQuad"):0;}
 d8=LoadLibrary("d3d8.dll");create=d8?(void*(__stdcall*)(U32))GetProcAddress(d8,"Direct3DCreate8"):0;
 if(!create){say("d3d8.dll / Direct3DCreate8 not found (DirectX 8 or later is needed)\n");return 1;}
 d3d=create(220);if(!d3d)d3d=create(120);
 if(!d3d){say("Direct3DCreate8 failed\n");return 1;}
 nph=phases(ph0);dx8_hal=nph>560&&ph0[560];
 say("the HAL as built now: the DirectX 8 DDI is %s\n",!qp?"not known (VXDDRAW.DLL does not answer)":!nph?"not in this driver (Direct3D 8 translates to DirectX 7 tokens itself)":dx8_hal?"ON":"OFF (Direct3D 8 translates to DirectX 7 tokens itself)");
 memset(&mode,0,sizeof(mode));hr=((F2P)VT(d3d,D3D_MODE))(d3d,0,&mode);bbfmt=mode.format;
 say("display %lux%lu format %lu: %08lX\n",mode.w,mode.h,mode.format,(U32)hr);
 if(bbfmt!=22&&bbfmt!=23){say("the desktop must be 16 or 32 bits a pixel\n");return 1;}
 memset(caps,0,sizeof(caps));hr=((F3P)VT(d3d,D3D_CAPS))(d3d,0,1,caps);
 say("GetDeviceCaps: %08lX  DevCaps %08lX  MaxStreams %lu  MaxStreamStride %lu  MaxVertexIndex %lu  MaxPrimitiveCount %lu\n",(U32)hr,caps[7],caps[47],caps[48],caps[46],caps[45]);
 say("  vertex shader version %lX, pixel shader version %lX; TextureCaps %08lX, TextureFilterCaps %08lX, PresentationIntervals %08lX, PrimitiveMiscCaps %08lX; Caps %08lX, Caps2 %08lX (v2.1)\n",caps[49]&0xFFFF,caps[51]&0xFFFF,caps[15],caps[16],caps[5],caps[8],caps[2],caps[3]);
 if(dx8_hal&&caps[47]!=16){say("  WRONG: the DirectX 8 DDI is on, but Direct3D 8 reports MaxStreams %lu (16 with the DirectX 8 caps): it took the driver as a DirectX 7 one\n",caps[47]);fails++;}
 if(cull_only){HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD in[2],o[8],got;
  if(h==INVALID_HANDLE_VALUE){say("CULLHW: the driver's VxD does not answer\n");return 1;}
  {DWORD sv=0xFFFFFFFFUL;in[0]=0xBC;in[1]=0x44B;memset(o,0,sizeof(o));got=0;if(DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0)&&o[1]==0x44B)sv=o[2]&3UL;cull_saved=sv;} /* v2.20: the switch as found, put back after */
  if(strstr(GetCommandLineA()," ON")||strstr(GetCommandLineA()," on")){in[0]=0xBC;in[1]=0x4630001UL;memset(o,0,sizeof(o));got=0; /* v2.20: CULLHW ON, the default (.838) */
   DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);CloseHandle(h);say("CULLHW ON: the engine cull switch now %lu\n",o[2]);if(logf)fclose(logf);return o[2]==1?0:1;}
  if(strstr(GetCommandLineA()," OFF")||strstr(GetCommandLineA()," off")){in[0]=0xBC;in[1]=0x4630000UL;memset(o,0,sizeof(o));got=0; /* v2.19b: CULLHW OFF, the switch back to 0 alone (QUICK's step after the A/B; a run that died part-way left it on) */
   DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);CloseHandle(h);say("CULLHW OFF: the engine cull switch now %lu\n",o[2]);if(logf)fclose(logf);return o[2]?1:0;}
  for(cull_v=0;cull_v<3;cull_v++){in[0]=0xBC;in[1]=0x4630000UL|(DWORD)cull_v;memset(o,0,sizeof(o));got=0;
   if(!DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0)||o[2]!=(DWORD)cull_v){say("CULLHW: the driver does not take the switch (before .837)\n");fails++;break;}
   run(1);}
  in[0]=0xBC;in[1]=0x4630000UL|(cull_saved<=2?cull_saved:1UL);DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);CloseHandle(h); /* v2.20: back to the value found (was: off) */
  if(cull_v==3)cull_summary();}
 else {
 if(caps[7]&0x10000UL)run(0);else{say("== no hardware vertex processing offered (the driver's T&L is off): only the software device is run\n");if(vs_only){say("   INCOMPLETE: VS needs the hardware device (the driver's vertex shaders)\n");incomplete=1;}}
 run(1);}
 ((F0)VT(d3d,D3D_REL))(d3d);
 if(nph&&phases(ph1)==nph&&nph>600){DWORD *a=ph0+561,*b=ph1+561;
  say("== the vertex source the driver last saw (480-487):");for(k=8;k<16;k++)say(" %08lX",(U32)ph1[472+k]);say("\n");
  say("== texture loads (472-479): DXT lower levels written where the sampler reads them %lu, records that were not their surface's %lu, DestroySurface of a texture found %lu (by its handle, .809: %lu), not found %lu; DXT chains taken by their level 1's place (the mark not passed on) %lu\n",
      (U32)(ph1[472]-ph0[472]),(U32)(ph1[473]-ph0[473]),(U32)(ph1[477]-ph0[477]),(U32)(ph1[496]-ph0[496]),(U32)(ph1[478]-ph0[478]),(U32)(ph1[479]-ph0[479]));
  /* v1.7 (outside review of E792, V2): the load failures are checked, not only printed */
  if(dx8_hal&&!ps_only&&!psgen_only&&!vs_only){ /* v2.4d (driver .813): the TEXBLT checks gone with the driver's TEXBLT path */
   if(ph1[473]!=ph0[473]){say("   WRONG: a texture's record was not its surface's\n");fails++;}
   if(tex_only&&ph1[472]==ph0[472]){say("   WRONG: no DXT lower level was written to its chain's block, by Blt (the DXT cases have mip levels)\n");fails++;}}
  if(ph1[487]==2){say("   WRONG: the driver could not read a stream's memory (the segment was refused)\n");fails++;}
  say("== the layer's counters during this run (VX_D3D_QueryPhases 561-600)\n");
  for(k=0;k<40;k++)if(k!=13&&k!=30&&b[k]!=a[k])say("   %-34s %lu\n",stat_name[k],(U32)(b[k]-a[k]));
  say("   %-34s %lu\n","segments that kept the template (.809)",(U32)(ph1[612]-ph0[612])); /* .809 (O1) */
  if(ps_only)say("== pixel shaders (556-559): compiled %lu, kept as not drawable %lu (the last one's reason %lu), draws left out for such a shader %lu (reason %lu); offered as this HAL was built: %lu\n",
      (U32)(ph1[556]-ph0[556]),(U32)((ph1[557]&0xFFFF)-(ph0[557]&0xFFFF)),(U32)((ph1[557]>>16)&0xFF),(U32)(ph1[558]-ph0[558]),(U32)(ph1[557]>>24),(U32)ph1[559]);
  if(ps_only){static DWORD z[1099];if(qp&&qp(z,1099)==1099)say("   pixel shaders not kept because the table was full (QueryPhases 1098, .861: 256 records): %lu since load\n",(U32)z[1098]);} /* v2.38 (REVIEW_860A 62t) */
  if(dx8_hal&&!tex_only&&!ps_only&&!psgen_only&&!vs_only&&!wrap_only&&!cull_only&&!gu_only&&!mg_only&&!churn_only&&!dxtrace_only&&!rtsame_only){ /* v2.20: the full run's (the single-test modes never make those calls) */
   #define NEED(i,what) do{int ok=b[i]!=a[i];if(!ok)fails++;say("   %-52s %s\n",what,ok?"ok":"WRONG: did not run");}while(0)
   #define NONE(i,what) do{int ok=b[i]==a[i];if(!ok)fails++;say("   %-52s %s\n",what,ok?"ok":"WRONG");}while(0)
   NEED(0,"DirectX 8 calls reached the layer");NEED(3,"DRAWINDEXEDPRIMITIVE");NEED(33,"gathered draws (the two-stream declaration)");
   NEED(35,"draws a primitive at a time (the wide range)");NEED(36,"filter values translated");
   say("   CLIPPEDTRIANGLEFAN %s, MULTIPLYTRANSFORM %s (either is Direct3D 8's choice: not an error)\n",b[6]!=a[6]?"seen":"not seen",b[12]!=a[12]?"seen":"not seen");
   NONE(31,"no failed segment");NONE(9,"no draw without a drawable shader");NONE(15,"no bad buffer");
   #undef NEED
   #undef NONE
  }
  else if(!dx8_hal&&b[0]!=a[0]){say("   WRONG: the DirectX 8 DDI is off, yet DirectX 8 calls reached the layer\n");fails++;}} /* v1.7 (review, V1): was printed in every TEX run with the interface on */
 else if(qp&&nph){say("   INCOMPLETE: the driver's counters could not be read at the end: the checks on them were not made\n");skipped++;incomplete=1;} /* v1.7 (review, V3) */
 say("%s: %d wrong, %d not run\n",fails?"FAILED":incomplete?"INCOMPLETE":"PASSED",fails,skipped);
 if(logf)fclose(logf);
 return fails!=0||incomplete;
}
