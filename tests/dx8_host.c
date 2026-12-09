/* Host test of src/vx_d3d_dx8.inc (the DirectX 8 DDI layer): random DirectX 8 command buffers (draws of every primitive type, indexed and
 * not, DRAWPRIMITIVE2 / DRAWINDEXEDPRIMITIVE2 byte offsets, negative base vertices, 16- and 32-bit indices, counts past 65535, stream and
 * shader switches, BUFFERBLT, state commands between draws) are given to dx8_dp2; a stand-in for vx_d3d_dp2 reads the DirectX 7 tokens it
 * emits, binds the segment's vertices through the same rules as the HAL's bind_vertices and lists the vertices each primitive reads (each
 * vertex carries a unique id). A reference reads the DirectX 8 buffer directly. The two lists must match, primitive for primitive, and
 * every copied state command must arrive in order. Also: declarations to FVF codes, and the caps / format answers.
 * Phase 2: declarations over one to three streams, in any order, with skips and texture sets left out, drawn plain and indexed (16- and
 * 32-bit, ranges of any width, bases before the stream): every vertex the core is given is compared, byte for byte, with the FVF vertex
 * put together from the streams by the reference. Phase 3: DirectX 8's texture filter values arrive as DirectX 7's.
 * Build: cc -O1 -Isrc tests/dx8_host.c -o /tmp/dx8_host (no Windows headers: minimal stand-ins below). Run: dx8_host [iterations [verbose-iteration [seed]]]. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <stddef.h> /* .873 (U21): offsetof in dx8_buf_copy (the driver has it through vx_d3d_hal.c) */
typedef uint32_t DWORD;typedef uint16_t WORD;typedef int32_t LONG;typedef int32_t HRESULT;typedef int BOOL;typedef void *LPVOID;
typedef struct {DWORD Data1;WORD Data2,Data3;uint8_t Data4[8];} GUID;
#define DD_OK 0
#define DDERR_INVALIDPARAMS ((HRESULT)0x80070057UL)
#define DDERR_CURRENTLYNOTAVAIL ((HRESULT)0x80004001UL)
#define DDSCAPS_EXECUTEBUFFER 0x00000080UL
#define DDPF_D3DFORMAT 0x00200000UL
#define VX_D3D_INVALID 0x80070057UL
#define VX_D3D_UNSUPPORTED 0x80004001UL
#define VX_D3D_UNPARSED 0x88760BB8UL
#define CONTEXTS 8
typedef struct {DWORD dwSize,dwFlags,dwFourCC,dwRGBBitCount,dwRBitMask,dwGBitMask,dwBBitMask,dwRGBAlphaBitMask;} DDPIXELFORMAT;
typedef struct {uintptr_t fpVidMem;DWORD size;uint32_t ddpfSurface[8];} GBL; /* .873 (U21): the pixel format last, as DirectDraw's (dx8_buf_copy copies up to it) */typedef GBL DDRAWI_DDRAWSURFACE_GBL; /* E787 */
typedef struct {GBL *lpGbl;struct {DWORD dwCaps;} ddsCaps;} DDRAWI_DDRAWSURFACE_LCL;
typedef struct {DWORD dwSize;GUID guidInfo;DWORD dwExpectedSize;LPVOID lpvData;DWORD dwActualSize;HRESULT ddRVal;} DDHAL_GETDRIVERINFODATA,*LPDDHAL_GETDRIVERINFODATA;
typedef struct {DWORD dwSize,dwCaps,dwMiscCaps,dwRasterCaps,dwZCmpCaps,dwSrcBlendCaps,dwDestBlendCaps,dwAlphaCmpCaps,dwShadeCaps,dwTextureCaps,dwTextureFilterCaps,dwTextureBlendCaps,dwTextureAddressCaps,dwStippleWidth,dwStippleHeight;} D3DPRIMCAPS;
typedef struct {DWORD dwSize,dwFlags,dwDevCaps;D3DPRIMCAPS dpcLineCaps,dpcTriCaps;} vx_ddi_desc;
typedef struct {DWORD dwSize;vx_ddi_desc hwCaps;} vx_ddi_global;
typedef struct vx_ddi_extended {
 DWORD dwSize,dwMinTextureWidth,dwMaxTextureWidth,dwMinTextureHeight,dwMaxTextureHeight;
 DWORD dwMinStippleWidth,dwMaxStippleWidth,dwMinStippleHeight,dwMaxStippleHeight;
 DWORD dwMaxTextureRepeat,dwMaxTextureAspectRatio,dwMaxAnisotropy;
 float dvGuardBandLeft,dvGuardBandTop,dvGuardBandRight,dvGuardBandBottom,dvExtentsAdjust;
 DWORD dwStencilCaps,dwFVFCaps,dwTextureOpCaps;WORD wMaxTextureBlendStages,wMaxSimultaneousTextures;
 DWORD dwMaxActiveLights;float dvMaxVertexW;WORD wMaxUserClipPlanes,wMaxVertexBlendMatrices;
 DWORD dwVertexProcessingCaps,dwReserved1,dwReserved2,dwReserved3,dwReserved4;
} vx_ddi_extended;
typedef struct vx_ddi_dp2 {
 DWORD dwhContext,dwFlags,dwVertexType;DDRAWI_DDRAWSURFACE_LCL *lpDDCommands;DWORD dwCommandOffset,dwCommandLength;
 union {DDRAWI_DDRAWSURFACE_LCL *lpDDVertex;void *lpVertices;};
 DWORD dwVertexOffset,dwVertexLength,dwReqVertexBufSize,dwReqCommandBufSize;DWORD *lpdwRStates;union {DWORD dwVertexSize;HRESULT ddrval;};DWORD dwErrorOffset;
} vx_ddi_dp2;
typedef struct {uint32_t wide,wset[4],wdim[4];} vx_d3d_xp_host; /* .861: the texm3x3 fields the layer reads (62e) */
typedef struct vx_d3d_ps {uint32_t on,ok,why,badop,def[8][4],defmask;vx_d3d_xp_host x;} vx_d3d_ps; /* .805: the fields the layer touches (.823: badop) */
typedef struct {int32_t left,top,right,bottom;} vx3dn_rect;typedef struct {uint32_t rs[256],tss[8][32];vx3dn_rect viewport;} vx_d3d_state; /* .829: the fields the vertex shader draws read */
typedef struct {int dummy;vx_d3d_ps ps;uint32_t psk[8][4];vx_d3d_state state;} vx_d3d_context;
typedef struct vx_d3d_input {const uint8_t *commands,*vertices;uint32_t command_bytes,vertex_bytes,vertex_count,vertex_stride,fvf;uint32_t flags,*render_states,render_state_count;} vx_d3d_input;
typedef struct vx_d3d_services {void *context;uint32_t (*bind_vertices)(void *,vx_d3d_input *);uint32_t (*faces)(void *,uint32_t,uint32_t *);uint32_t (*volume)(void *,uint32_t,uint32_t *);} vx_d3d_services; /* .830: faces, volume (the vertex shader's texture sizes) */
typedef struct context_slot {uint32_t handle,owner,local;vx_d3d_context core;} context_slot;
typedef struct dp2_source {context_slot *slot;const vx_ddi_dp2 *args;uint32_t stride;} dp2_source;
static context_slot contexts[CONTEXTS];static vx_ddi_global global_caps;static uint32_t vx_d3d_rttex_unused=1; /* .861: BLEND4 gone (hard-coded) */
static int IsBadReadPtr(const void *p,size_t n){(void)n;return !p;}
volatile uint32_t vx_d3d_bd[16],vx_d3d_bc[24]; /* E786: the core's marks (the core itself is a stub here) */
static uint32_t fake_ms;static uint32_t GetTickCount(void){return fake_ms+=100;} /* each look at the clock 0.1 s later: the layer's busy wait (250 ms) gives the segment again twice */
static int IsBadWritePtr(void *p,size_t n){(void)n;return !p;}
static uint32_t surface_bytes(DDRAWI_DDRAWSURFACE_LCL *s){return s&&s->lpGbl?s->lpGbl->size:0;}
static float tm[4][16],gm[16];
void vx_d3d_tnl_zrange(const vx_d3d_context *c,float *z){(void)c;z[0]=0.0f;z[1]=1.0f;}
int vx_d3d_tnl_matrix(const vx_d3d_context *c,uint32_t ty,float *o){(void)c;if(ty>3||!ty)return 0;memcpy(o,tm[ty],64);return 1;}
uint32_t vx_d3d_dp2(vx_d3d_context *,const vx_d3d_input *,const vx_d3d_services *,uint32_t *);
static DWORD get_driver_info(LPDDHAL_GETDRIVERINFODATA p){vx_ddi_extended e;memset(&e,0,sizeof(e));e.dwMaxTextureWidth=2048;e.dwMaxAnisotropy=16;e.wMaxTextureBlendStages=3;memcpy(p->lpvData,&e,sizeof(e));p->ddRVal=0;return 1;}
static uint32_t fixups;
#define DX8_FIXUP(c) ((void)(c),fixups++)
static uint32_t unguess_n;
#define DX8_SET_FILTER(c,st,k,v) ((void)(c),(void)(st),(void)(k),(void)(v),unguess_n++) /* .810 (C4) */
#define DX8_REC_SLOT(c) ((void)(c),-1) /* .830: no state blocks in the stand-in core */
#define DX8_BLOCK_HANDLE(c,b) ((void)(c),(void)(b),0U)
#define DX8_BLOCK_MINE(c,b) ((void)(c),(void)(b),0)
#define DX8_SET_BFILTER(c,b,st,k,v) ((void)(c),(void)(b),(void)(st),(void)(k),(void)(v))
#define DX8_BLOCKS 0
static struct {uint32_t tss_mask[8],fraw[8][3],fmask;} host_blk;
#define DX8_BLOCK_RAW(b) ((void)(b),&host_blk) /* .853 (42b): no blocks in the stand-in core */
int vx_d3d_ps_compile(const uint32_t *tok,uint32_t ntok,vx_d3d_ps *p){(void)tok;(void)ntok;memset(p,0,sizeof(*p));return 0;} /* .805: the compiler is the core's (tests/ps_host.c) */
static LONG InterlockedExchange(volatile LONG *p,LONG v){LONG o=*p;*p=v;return o;} /* .875 (R10-43) */
static uint32_t GetCurrentProcessId(void){return 1;} static LONG VX_D3D_proc_token(void){return 1;} /* .801: the process marks */
uint32_t vx_d3d_seg_keep,vx_d3d_tpl_kept,seg_ends,seg_in_call,seg_bad;void vx_d3d_seg_end(void){vx_d3d_seg_keep=0;seg_ends++;seg_in_call=0;} /* .809 (O1): the core's; the layer sets the keep bits around each segment */
static uint32_t dd_c=0x00020000UL,dd_c2=0x00600000UL|0x00080000UL;static void dx8_dd_caps(uint32_t *c,uint32_t *c2){*c=dd_c;*c2=dd_c2;} /* .807: DirectDraw's caps as the 16-bit side set them */
static int dx8_fpu_no_tnl(void){return 0;} /* .820 (B6): the HAL's (the floating point is the host's own) */
static int host_tnl_offer=1;static int tnl_offer_sys(void){return host_tnl_offer;} /* .894 (R10-335): the HAL's (the driver's T&L offered: 1 as the boards boot) */
static uint32_t host_dead_pid; /* .843 (REVIEW_841K 9b T2): the HAL's owner_alive (a process is gone when it is this one) */
static int owner_alive(uint32_t pid){return pid&&pid!=host_dead_pid;}
static void *GetProcessHeap(void){return (void*)1;}static void *HeapAlloc(void *h,DWORD f,size_t n){(void)h;(void)f;return malloc(n);}static int HeapFree(void *h,DWORD f,void *p){(void)h;(void)f;free(p);return 1;} /* .843 (4c) */
static int dx8_in_vram(uint32_t lin,uint32_t off,uint32_t n){(void)lin;(void)off;(void)n;return 0;} /* .823B: the HAL's (no video memory here: every buffer probed, as before) */
static long vx_cas(volatile LONG *p,long nv,long old){return (long)__sync_val_compare_and_swap(p,(LONG)old,(LONG)nv);} /* .851: the HAL's lock cmpxchg */
static LONG rc_keep; /* .851: the HAL's late-reclaim token (0 here) */
/* .872: SPD871 hard-coded */
#include "vx_spd880.h" /* .880: S60 / S65 (all on, as the driver boots) */
#include "vx_spd880.h"
uint32_t vx_d3d_spd888=SPD6_ALL; /* .889: the sixth word at boot (S143: dx8_of) */
#define VX_D3D_OP_VBASE 0xF0U /* vx_d3d_core.h's */
uint32_t (*vx_d3d_vbase_fn)(uint32_t);static uint32_t s168_tok;static int same_stride; /* .900A (S168): the core's (vx_d3d_core.c); the tokens the stand-in took */
uint32_t vx_d3d_ftprof;volatile uint32_t vx_d3d_rs_epoch; /* .885: the fifth word at boot, the profile flag, the template epoch (the core's; the core is a stub here) */
#include "vx_d3d_dx8.inc"
#include <stddef.h>
#include <emmintrin.h>
#include "vsq_kernel.inc" /* .832: the vertex shaders' four-vertex SSE kernel (tests/run.py writes it from src/vx_d3d_tnl_soa.inc) */
uint32_t vx_vs_quad_on=1,vx_d3d_sse2=1;
void vx_vsq_kernel(vx_vsq_frame *f) {vsq_run((vsq_frame*)(void*)f);}
static uint32_t dx8_decl_fvf(const uint8_t *d,uint32_t bytes){dx8_vs v;return dx8_decl_parse(d,bytes,&v)?v.fvf:0;} /* the FVF a declaration draws as, 0 when none */
#define u32 dx8_u32
#define u16 dx8_u16
/* ---- the vertex lists ---- */
#define MAXP 4000000
static uint32_t *got,*want;static uint32_t ngot,nwant;static uint32_t gstate[100000],ngstate,wstate[100000],nwstate;
#define BAD 0xDEADDEADUL
static void put(uint32_t *l,uint32_t *n,uint32_t v){if(*n<MAXP)l[(*n)++]=v;}
static uint32_t vid(const uint8_t *base,uint32_t count,uint32_t stride,long long i){if(i<0||(uint64_t)i>=count)return BAD;return u32(base+(uint64_t)i*stride);}
static uint32_t nparts; /* .810: busy runs that cut a command short (E779) */
static uint32_t nundo; /* .816: failed calls whose context was checked against the failing command's sources */
static dp2_source *g_src;static int verbose;static long inject=-1,ntok,sticky;
static int g_sum;static uint32_t g_fvf,g_fvf_bad;
static uint32_t fvf_size(uint32_t f){uint32_t n=12,k,t=(f>>8)&15;if((f&0xE)>4)n+=(((f&0xE)-4)>>1)*4;if(f&0x10)n+=12;if(f&0x20)n+=4;if(f&0x40)n+=4;if(f&0x80)n+=4;
 for(k=0;k<t;k++){uint32_t c=(f>>(16+2*k))&3;n+=c==0?8:c==1?12:c==2?16:4;}return n;}
static uint32_t sum32(const uint8_t *p,uint32_t n){uint32_t h=2166136261u,i;for(i=0;i<n;i++)h=(h^p[i])*16777619u;return h==BAD?1:h;}
static int g_cap7;static float *cap7;static uint32_t ncap7,cap7_fvf,cap7_st; /* .829: phase 7 records each vertex the core is given (10 floats: x y z rhw, diffuse r g b, tex0 u, .830: the specular alpha) */
static void pv(const vx_d3d_input *b,long long i){uint32_t id;
 if(g_cap7){float *c=cap7+ncap7*10;if(i<0||(uint64_t)i>=b->vertex_count){c[0]=1e30f;ncap7++;return;}cap7_fvf=b->fvf;cap7_st=b->vertex_stride;
  {const uint8_t *v=b->vertices+(uint64_t)i*b->vertex_stride;uint32_t d,sp;memcpy(c,v,16);memcpy(&d,v+16,4);memcpy(&sp,v+20,4);c[4]=(float)(d>>16&255);c[5]=(float)(d>>8&255);c[6]=(float)(d&255);
   if(b->vertex_stride>=32){memcpy(c+7,v+24,4);}else c[7]=0;c[8]=(float)(sp>>24);}ncap7++;return;}
 id=vid(b->vertices,b->vertex_count,b->vertex_stride,i);put(got,&ngot,id);
 if(g_sum)put(got,&ngot,id==BAD?BAD:sum32(b->vertices+(uint64_t)i*b->vertex_stride,fvf_size(b->fvf)));}
#define PH(k) do{if(!g_cap7)put(got,&ngot,g_sum?(k)*2U:(k));}while(0)
static void p6_dump(const vx_d3d_input *in,const vx_d3d_input *b,int bound);static int p6_fast; /* .816: phase 6 timed alone: the stand-in reads nothing */
/* the stand-in core: reads DirectX 7 tokens */
uint32_t vx_d3d_dp2(vx_d3d_context *c,const vx_d3d_input *in,const vx_d3d_services *sv,uint32_t *err) {
 uint32_t pos=0,bound=0;vx_d3d_input b;(void)c;memset(&b,0,sizeof(b));*err=0;
 if(!(vx_d3d_seg_keep&2)||((vx_d3d_seg_keep&1)&&!seg_in_call))seg_bad++;seg_in_call++; /* .809 (O1): every segment from the layer marked, the first of a call never a continuation */
 if(p6_fast)return 0;
 while(pos<in->command_bytes){uint32_t op=in->commands[pos],n=u16(in->commands+pos+2),k,len;const uint8_t *p=in->commands+pos+4;
  if(op==VX_D3D_OP_VBASE&&vx_d3d_vbase_fn){uint32_t r; /* .900A (S168): as the core: the binding the draws after it read, bound at the next draw */
   if(n!=1||in->command_bytes-pos<8){*err=pos;return VX_D3D_INVALID;}r=vx_d3d_vbase_fn(u32(p));if(r){*err=pos;return r;}bound=0;s168_tok++;pos+=8;continue;}
  if(dx8_is_draw7(op)&&op!=23&&!bound){if(sv->bind_vertices(sv->context,&b)){*err=pos;return VX_D3D_INVALID;}bound=1;if(g_sum&&(b.fvf!=g_fvf||fvf_size(b.fvf)>b.vertex_stride))g_fvf_bad++;if(verbose){const vx_ddi_dp2 *q=((dp2_source*)sv->context)->args;printf("  bind: flags %u off %u len %u -> count %u stride %u\n",q->dwFlags,q->dwVertexOffset,q->dwVertexLength,b.vertex_count,b.vertex_stride);}}
  if(dx8_is_draw7(op)&&sticky>0){sticky--;*err=pos;return 0x8876021CUL;} /* still busy: every call's first draw token, `sticky` times */
  if(dx8_is_draw7(op)&&inject>=0&&ntok++==inject){*err=pos;if(sticky<0)sticky=1000;return 0x8876021CUL;} /* WASSTILLDRAWING at this token (sticky -1: and from then on) */
  if(verbose&&dx8_is_draw7(op))printf("  dx7 op %u n %u start %u idx %u %u %u\n",op,n,u16(in->commands+pos+4),u16(in->commands+pos+6),u16(in->commands+pos+8),u16(in->commands+pos+10));
  #define V(i) vid(b.vertices,b.vertex_count,b.vertex_stride,(long long)(i))
  switch(op){
   case 1:for(k=0;k<n;k++){uint32_t cnt=u16(p+k*4),s=u16(p+k*4+2),j;for(j=0;j<cnt;j++){PH(1);pv(&b,(long long)(s+j));}}len=n*4;break;
   case 15:{uint32_t s=u16(p);for(k=0;k<n;k++){PH(2);pv(&b,(long long)(s+2*k));pv(&b,(long long)(s+2*k+1));}len=2;break;}
   case 16:{uint32_t s=u16(p);for(k=0;k<n;k++){PH(2);pv(&b,(long long)(s+k));pv(&b,(long long)(s+k+1));}len=2;break;}
   case 18:{uint32_t s=u16(p);for(k=0;k<n;k++){PH(3);pv(&b,(long long)(s+3*k));pv(&b,(long long)(s+3*k+1));pv(&b,(long long)(s+3*k+2));}len=2;break;}
   case 19:{uint32_t s=u16(p);for(k=0;k<n;k++){PH(3);pv(&b,(long long)(s+k));pv(&b,(long long)(s+k+1+(k&1)));pv(&b,(long long)(s+k+2-(k&1)));}len=2;break;}
   case 21:{uint32_t s=u16(p);for(k=0;k<n;k++){PH(3);pv(&b,(long long)(s+k+1));pv(&b,(long long)(s+k+2));pv(&b,(long long)(s));}len=2;break;}
   case 26:{uint32_t s=u16(p);for(k=0;k<n;k++){PH(3);pv(&b,(long long)(s+u16(p+2+k*6)));pv(&b,(long long)(s+u16(p+4+k*6)));pv(&b,(long long)(s+u16(p+6+k*6)));}len=2+n*6;break;}
   case 20:{uint32_t s=u16(p);for(k=0;k<n;k++){uint32_t a=u16(p+2+k*2),bb=u16(p+4+k*2),d=u16(p+6+k*2);PH(3);pv(&b,(long long)(s+a));pv(&b,(long long)(s+((k&1)?d:bb)));pv(&b,(long long)(s+((k&1)?bb:d)));}len=2+(n+2)*2;break;}
   case 22:{uint32_t s=u16(p),c0=u16(p+2);for(k=0;k<n;k++){PH(3);pv(&b,(long long)(s+u16(p+4+k*2)));pv(&b,(long long)(s+u16(p+6+k*2)));pv(&b,(long long)(s+c0));}len=2+(n+2)*2;break;}
   case 27:{uint32_t s=u16(p);for(k=0;k<n;k++){PH(2);pv(&b,(long long)(s+u16(p+2+k*4)));pv(&b,(long long)(s+u16(p+4+k*4)));}len=2+n*4;break;}
   case 17:{uint32_t s=u16(p);for(k=0;k<n;k++){PH(2);pv(&b,(long long)(s+u16(p+2+k*2)));pv(&b,(long long)(s+u16(p+4+k*2)));}len=2+(n+1)*2;break;}
   case 23:{uint32_t imm=4+(uint32_t)((4-(((uintptr_t)p+4)&3))&3),st=in->vertex_stride;const uint8_t *v=p+imm;
    for(k=0;k<n;k++){PH(3);put(got,&ngot,u32(v+(k+1)*st));put(got,&ngot,u32(v+(k+2)*st));put(got,&ngot,u32(v));}len=imm+(n+2)*st;break;}
   default:len=dx8_dx7_len(op,n,p,in->command_bytes-pos-4);if(len>=0xFFFFFFFEUL){printf("stand-in: unknown op %u\n",op);exit(1);}
    if(op==36&&u32(p)==1)memcpy(tm[1],p+4,64); /* the T&L's world, as the core would hold it */
    {uint32_t j;gstate[ngstate++]=op;gstate[ngstate++]=n;for(j=0;j<len&&j<64;j+=4)gstate[ngstate++]=u32(p+j);}
  }
  pos+=4+len;}
 p6_dump(in,&b,bound); /* .816: phase 6's counts and segment file */
 return 0;
}
/* the HAL's bind_vertices rules (T&L on: a vertex buffer bound whole from the offset; user memory: dwVertexLength) */
static uint32_t bind(void *ctx,vx_d3d_input *in){dp2_source *s=ctx;const vx_ddi_dp2 *p=s->args;uint32_t st=s->stride,base,avail=0;
 if(!st||(!p->dwVertexLength&&(p->dwFlags&1)))return VX_D3D_INVALID;
 if(p->dwFlags&1)base=0,in->vertices=(const uint8_t*)p->lpVertices+p->dwVertexOffset,in->vertex_count=p->dwVertexLength;
 else{avail=surface_bytes(p->lpDDVertex);if(!p->lpDDVertex||p->dwVertexOffset>avail)return VX_D3D_INVALID;(void)base;
  in->vertices=(const uint8_t*)p->lpDDVertex->lpGbl->fpVidMem+p->dwVertexOffset;in->vertex_count=(avail-p->dwVertexOffset)/st;if(!in->vertex_count)return VX_D3D_INVALID;}
 in->vertex_stride=st;in->fvf=p->dwVertexType;return 0;}
/* ---- buffers ---- */
#define NB 6
static GBL gbl[NB];static DDRAWI_DDRAWSURFACE_LCL lcl[NB];static uint8_t *mem[NB],*shadow0;static uint32_t nextid=1;
static void mkvb(int k,uint32_t bytes){free(mem[k]);mem[k]=malloc(bytes+16);gbl[k].fpVidMem=(uintptr_t)mem[k];gbl[k].size=bytes;lcl[k].lpGbl=&gbl[k];lcl[k].ddsCaps.dwCaps=DDSCAPS_EXECUTEBUFFER;
 {uint32_t j;for(j=0;j+4<=bytes;j+=4){uint32_t v=nextid++;memcpy(mem[k]+j,&v,4);}}}
static uint32_t rnd(uint32_t n){return n?(uint32_t)(((uint64_t)rand()<<15^rand())%n):0;}
static uint8_t cbuf[1<<22];static uint32_t clen;
static uint8_t *cmd(uint32_t op,uint32_t n,uint32_t bytes){uint8_t *o=cbuf+clen;o[0]=(uint8_t)op;o[1]=0;o[2]=(uint8_t)n;o[3]=(uint8_t)(n>>8);clen+=4+bytes;return o+4;}
static void w32(uint8_t *o,uint32_t v){memcpy(o,&v,4);}
/* the reference: DirectX 8 semantics read from the command buffer */
static void ref_prims(uint32_t t,const uint8_t *vb,uint32_t vcount,uint32_t st,long long first,uint32_t n,const uint8_t *ib,uint32_t is,uint32_t ix0,long long base){
 uint32_t k;
 #define I(j) (ib?(long long)(is==2?u16(ib+(uint64_t)(ix0+(j))*2):u32(ib+(uint64_t)(ix0+(j))*4))+base:first+(j))
 #define R(j) vid(vb,vcount,st,I(j))
 for(k=0;k<n;k++)switch(t){
  case 1:put(want,&nwant,1);put(want,&nwant,R(k));break;
  case 2:put(want,&nwant,2);put(want,&nwant,R(2*k));put(want,&nwant,R(2*k+1));break;
  case 3:put(want,&nwant,2);put(want,&nwant,R(k));put(want,&nwant,R(k+1));break;
  case 4:put(want,&nwant,3);put(want,&nwant,R(3*k));put(want,&nwant,R(3*k+1));put(want,&nwant,R(3*k+2));break;
  case 5:put(want,&nwant,3);put(want,&nwant,R(k));put(want,&nwant,R(k+1+(k&1)));put(want,&nwant,R(k+2-(k&1)));break;
  case 6:put(want,&nwant,3);put(want,&nwant,R(k+1));put(want,&nwant,R(k+2));put(want,&nwant,R(0));break;}
}
/* primitives that read a missing vertex are left out by the core: dropped from both lists */
static uint32_t clean(uint32_t *l,uint32_t n){uint32_t i=0,o=0;while(i<n){uint32_t k=l[i],j,bad=0;for(j=1;j<=k;j++)if(l[i+j]==BAD)bad=1;if(!bad){memmove(l+o,l+i,(k+1)*4);o+=k+1;}i+=k+1;}return o;}
static uint32_t prim_v(uint32_t t,uint32_t n){return dx8_verts(t,n);}
/* ---- phase 2: declarations over several streams (gathered): every vertex's bytes checked ---- */
typedef struct {uint32_t reg,dt,stream,soff;} elem2;
static elem2 el2[16];static uint32_t nel2,st2[3],sb2[3],rz2[3];static const uint8_t *sp2[3]; /* .888 (R10-307): rz2, a stream read as zeros (user memory bound: only stream 0 is the program's) */
static const uint32_t dsize[8]={4,8,12,16,4,4,4,8};
/* the FVF vertex the declaration describes, for vertex i, put together from the streams: 0 when a stream does not hold it */
static int ref2_vertex(long long i,uint8_t *o,uint32_t *bytes){uint32_t reg,k,n=0,ntex=0;
 for(k=0;k<nel2;k++)if(el2[k].reg>=7&&el2[k].reg-6>ntex)ntex=el2[k].reg-6;
 for(reg=0;reg<7+ntex;reg++){const elem2 *e=0;for(k=0;k<nel2;k++)if(el2[k].reg==reg)e=&el2[k];
  if(!e){if(reg>=7){memset(o+n,0,8);n+=8;}continue;}
  if(rz2[e->stream]){memset(o+n,0,dsize[e->dt]);n+=dsize[e->dt];continue;}
  if(i<0||(uint64_t)i*st2[e->stream]+e->soff+dsize[e->dt]>sb2[e->stream]||((uint64_t)i+1)*st2[e->stream]>sb2[e->stream])return 0; /* a whole vertex of the stream's stride */
  memcpy(o+n,sp2[e->stream]+(uint64_t)i*st2[e->stream]+e->soff,dsize[e->dt]);n+=dsize[e->dt];}
 *bytes=n;return 1;}
static uint32_t ref2_fvf(void){uint32_t k,f=0,ntex=0,w=0,bi=0,betas;
 for(k=0;k<nel2;k++){uint32_t r=el2[k].reg,dt=el2[k].dt;static const uint32_t code[4]={3,0,1,2};
  if(r==1)w=dt+1;else if(r==2)bi=1;else if(r==3)f|=0x10;else if(r==4)f|=0x20;else if(r==5)f|=0x40;else if(r==6)f|=0x80;
  else if(r>=7){f|=code[dt]<<(16+2*(r-7));if(r-6>ntex)ntex=r-6;}}
 betas=w+bi;return f|(betas?4+2*betas:2)|ntex<<8;}
static void ref2_prims(uint32_t t,long long first,uint32_t n,const uint8_t *ib,uint32_t is,uint32_t ix0,long long base){
 uint32_t k,j,a[3],pvn;uint8_t v[256];uint32_t vb;
 for(k=0;k<n;k++){pvn=dx8_prim_ix(t,k,a);put(want,&nwant,pvn*2);
  for(j=0;j<pvn;j++){long long i=ib?(long long)(is==2?u16(ib+(uint64_t)(ix0+a[j])*2):u32(ib+(uint64_t)(ix0+a[j])*4))+base:first+a[j];
   if(ref2_vertex(i,v,&vb)){put(want,&nwant,u32(v));put(want,&nwant,sum32(v,vb));}else{put(want,&nwant,BAD);put(want,&nwant,BAD);}}}}
static uint32_t phase2(int iters){
 uint32_t fails=0;int iter;
 for(iter=0;iter<iters&&fails<10;iter++){
  vx_ddi_dp2 p;dp2_source src;vx_d3d_services sv;vx_d3d_input in;uint32_t err=0,rc,k,j,sh[NB],decl[64],nd=0,soff[3]={0,0,0},h=(1+rnd(50))*2+1,um=rnd(4)==0,nvmin=0xFFFFFFFFUL,ndraw=1+rnd(6),ibcur[NB]={0},ibset=0;
  uint32_t r_ib=3,r_is=2;dx8_ctx *x=dx8_of(&contexts[0]);
  memset(x,0,sizeof(*x));x->handle=7;x->owner=1;x->dx8=1|0x200;ngot=nwant=ngstate=nwstate=0;clen=0;g_sum=1;g_fvf_bad=0;
  for(k=0;k<NB;k++){mkvb((int)k,k<3?(64+rnd(k==0?(rnd(4)==0?3000000:400000):60000))&~3U:(2+rnd(200000))*4);sh[k]=100+k*3;dx8_buf_set(1,0x1000,sh[k],(uintptr_t)&lcl[k]);}
  /* the declaration: position, then a random choice of the others, each in a random stream, in a random order there, skips between */
  {uint32_t regs[16],nr=0,ns=1+rnd(3),ord=rnd(4)==0,s2,gap=rnd(5)==0,ntex=rnd(4);nel2=0;
   regs[nr++]=0;if(rnd(4)==0)regs[nr++]=1;if(rnd(6)==0)regs[nr++]=2;if(rnd(2))regs[nr++]=3;if(rnd(6)==0)regs[nr++]=4;if(rnd(2))regs[nr++]=5;if(rnd(3)==0)regs[nr++]=6;
   for(k=0;k<ntex;k++)if(!(gap&&k==0&&ntex>1))regs[nr++]=7+k;
   if(ord)ns=1; /* a declaration an FVF describes as it lies: drawn direct */
   else for(k=nr-1;k>0;k--){uint32_t q=rnd(k+1),t2=regs[k];regs[k]=regs[q];regs[q]=t2;}
   for(s2=0;s2<ns;s2++){decl[nd++]=0x20000000UL|s2;
    for(k=0;k<nr;k++){uint32_t reg=regs[k],dt=reg==0||reg==3?2:reg==1?rnd(4):reg==2?(rnd(2)?5:4):reg==4?0:reg==5||reg==6?4:rnd(4);
     if((ord?0:k%ns)!=s2)continue;
     if(!ord&&rnd(4)==0){uint32_t c=1+rnd(3);decl[nd++]=0x50000000UL|c<<16;soff[s2]+=c*4;}
     decl[nd++]=0x40000000UL|dt<<16|reg;el2[nel2].reg=reg;el2[nel2].dt=dt;el2[nel2].stream=s2;el2[nel2].soff=soff[s2];nel2++;soff[s2]+=dsize[dt];}}
   decl[nd++]=0xFFFFFFFFUL;
   for(s2=0;s2<3;s2++)st2[s2]=soff[s2]+4*rnd(4);
   if(!st2[0])st2[0]=4;}
  g_fvf=ref2_fvf();
  memset(&p,0,sizeof(p));
  if(um){p.dwFlags=1;p.lpVertices=mem[0];p.dwVertexOffset=rnd(16)*4;p.dwVertexLength=(gbl[0].size-p.dwVertexOffset)/st2[0];sp2[0]=mem[0]+p.dwVertexOffset;sb2[0]=p.dwVertexLength*st2[0];}
  else{sp2[0]=mem[0];sb2[0]=gbl[0].size;}
  sp2[1]=mem[1];sb2[1]=gbl[1].size;sp2[2]=mem[2];sb2[2]=gbl[2].size;rz2[0]=0;rz2[1]=rz2[2]=um;
  for(k=0;k<3;k++){uint32_t used=0,need=0;for(j=0;j<nel2;j++)if(el2[j].stream==k){used=1;if(el2[j].soff+dsize[el2[j].dt]>need)need=el2[j].soff+dsize[el2[j].dt];}
   if(used&&st2[k]&&!rz2[k]){uint32_t c=sb2[k]>=need?(sb2[k]-need)/st2[k]+1:0;if(c>sb2[k]/st2[k])c=sb2[k]/st2[k];if(c<nvmin)nvmin=c;}}
  if(nvmin==0xFFFFFFFFUL||nvmin<8){iter--;continue;}
  {uint8_t *o=cmd(45,1,12+nd*4);w32(o,h);w32(o+4,nd*4);w32(o+8,0);memcpy(o+12,decl,nd*4);o=cmd(47,1,4);w32(o,h);}
  for(k=0;k<3;k++){if(k==0&&um){uint8_t *o=cmd(50,1,8);w32(o,0);w32(o+4,st2[0]);}else{uint8_t *o=cmd(49,1,12);w32(o,k);w32(o+4,sh[k]);w32(o+8,st2[k]);}}
  for(k=0;k<ndraw;k++){uint32_t t=1+rnd(6),big=rnd(30)==0,n=big?65530+rnd(70000):1+rnd(400);
   if(rnd(5)==0){uint8_t *o=cmd(25,1,8);o[0]=0;o[1]=0;o[2]=1;o[3]=0;w32(o+4,5);wstate[nwstate++]=25;wstate[nwstate++]=1;wstate[nwstate++]=0x00010000;wstate[nwstate++]=5;} /* a state between draws keeps its place */
   if(rnd(2)){uint32_t nv=dx8_verts(t,n),first;if(rnd(8)&&nv>nvmin)n=1+rnd(nvmin/3);nv=dx8_verts(t,n);first=rnd(8)?rnd(nvmin>nv?nvmin-nv+1:1):nvmin-rnd(6);
    {uint8_t *o=cmd(52,1,12);w32(o,t);w32(o+4,first);w32(o+8,n);}ref2_prims(t,first,n,0,2,0,0);}
   else{uint32_t ni=dx8_verts(t,n),ibcap,ix0,mn,nv,i2;long long base;uint8_t *ib;
    if(rnd(3)==0){uint8_t *o;r_ib=3+rnd(3);r_is=rnd(3)?2:4;o=cmd(51,1,8);w32(o,sh[r_ib]);w32(o+4,r_is);}
    else if(!ibset){uint8_t *o=cmd(51,1,8);w32(o,sh[r_ib]);w32(o+4,r_is);}
    ibset=1;
    ib=mem[r_ib];ibcap=gbl[r_ib].size/r_is;ix0=(ibcur[r_ib]+r_is-1)/r_is;if(ix0+ni>ibcap)continue;ibcur[r_ib]=(ix0+ni)*r_is+4*rnd(4); /* regions apart: the buffer is read when the call runs */
    nv=1+rnd(rnd(3)?(nvmin<3000?nvmin:3000):nvmin);mn=rnd(r_is==4?200000:65536-(nv<65536?nv:65535));if(r_is==2&&mn+nv>65536)nv=65536-mn;
    base=(long long)rnd(nvmin)-(long long)mn;if(rnd(6)==0)base-=rnd(50);if(rnd(6)==0)base+=rnd(50);
    for(i2=0;i2<ni;i2++){uint32_t v=mn+rnd(nv);if(r_is==2){uint16_t v16=(uint16_t)v;memcpy(ib+(ix0+i2)*2,&v16,2);}else memcpy(ib+(ix0+i2)*4,&v,4);}
    {uint8_t *o=cmd(53,1,24);w32(o,t);w32(o+4,(uint32_t)(int32_t)base);w32(o+8,mn);w32(o+12,nv);w32(o+16,ix0);w32(o+20,n);}
    ref2_prims(t,0,n,ib,r_is,ix0,base);}}
  memset(&src,0,sizeof(src));src.slot=&contexts[0];src.args=&p;src.stride=st2[0];memset(&sv,0,sizeof(sv));sv.context=&src;sv.bind_vertices=bind;
  memset(&in,0,sizeof(in));in.commands=cbuf;in.command_bytes=clen;inject=rnd(3)==0?(long)rnd(12):-1;ntok=0;sticky=0;
  rc=dx8_dp2(&contexts[0],&p,&in,&sv,&src,&err);inject=-1;
  if(rc){printf("phase 2 iter %d: rc %X at %u (op %u: %u %u %u), mode %u fvf %X um %u strides %u %u %u, %u vertices\n",iter,rc,err,cbuf[err],u32(cbuf+err+4),u32(cbuf+err+8),u32(cbuf+err+12),x->mode,g_fvf,um,st2[0],st2[1],st2[2],nvmin);fails++;continue;}
  ngot=clean(got,ngot);nwant=clean(want,nwant);
  if(g_fvf_bad){printf("phase 2 iter %d: a segment bound with another FVF than %X (mode %u)\n",iter,g_fvf,x->mode);fails++;}
  if(ngot!=nwant||memcmp(got,want,ngot*4)){uint32_t q=0;while(q<ngot&&q<nwant&&got[q]==want[q])q++;printf("phase 2 iter %d: %u/%u words, first difference at %u (%X vs %X), mode %u fvf %X um %u\n",iter,ngot,nwant,q,q<ngot?got[q]:0,q<nwant?want[q]:0,x->mode,g_fvf,um);fails++;}
  if(ngstate!=nwstate||memcmp(gstate,wstate,ngstate*4)){printf("phase 2 iter %d: state commands differ (%u/%u)\n",iter,ngstate,nwstate);fails++;}
 }
 g_sum=0;
 printf("phase 2: %d iterations, %u failures; gathered draws %u (%u vertices), primitive-by-primitive %u, direct declarations %u, gathered %u; busy answers taken up %u\n",iter,fails,vx_d3d_dx8_stat[DX8S_GATHER],vx_d3d_dx8_stat[DX8S_GVERTS],vx_d3d_dx8_stat[DX8S_DEINDEX],vx_d3d_dx8_stat[DX8S_VSFVF],vx_d3d_dx8_stat[DX8S_VSGATHER],vx_d3d_dx8_stat[DX8S_BUSY]);
 return fails;
}
/* the texture filter values: DirectX 8's made DirectX 7's, each state and value; the fix-up runs once a context */
static uint32_t phase3(void){
 static const uint32_t mag[6]={1,1,2,5,3,4},mn[6]={1,1,2,3,2,2},mip[6]={1,2,3,3,3,3};
 vx_ddi_dp2 p;dp2_source src;vx_d3d_services sv;vx_d3d_input in;uint32_t err=0,rc,v,k,fails=0,f0=fixups;dx8_ctx *x=dx8_of(&contexts[0]);
 memset(x,0,sizeof(*x));x->handle=7;x->owner=1;x->dx8=1|0x400;ngstate=0;clen=0;memset(&p,0,sizeof(p)); /* .801: 0x400: a call went through before the context was known (the fix-up runs only then) */
 for(v=0;v<6;v++)for(k=16;k<=19;k++){uint8_t *o=cmd(25,1,8);o[0]=2;o[1]=0;o[2]=(uint8_t)k;o[3]=0;w32(o+4,v);}
 memset(&src,0,sizeof(src));src.slot=&contexts[0];src.args=&p;src.stride=4;memset(&sv,0,sizeof(sv));sv.context=&src;sv.bind_vertices=bind;
 memset(&in,0,sizeof(in));in.commands=cbuf;in.command_bytes=clen;
 rc=dx8_dp2(&contexts[0],&p,&in,&sv,&src,&err);if(!rc)rc=dx8_dp2(&contexts[0],&p,&in,&sv,&src,&err);
 if(rc||ngstate!=2*24*4){printf("phase 3: rc %X, %u state words\n",rc,ngstate);return 1;}
 for(v=0;v<6;v++)for(k=16;k<=19;k++){const uint32_t *g=gstate+(v*4+(k-16))*4,w=k==16?mag[v]:k==17?mn[v]:k==18?mip[v]:v;
  if(g[0]!=25||g[2]!=(2|k<<16)||g[3]!=w){printf("phase 3: state %u value %u arrived as %u (want %u)\n",k,v,g[3],w);fails++;}}
 if(fixups!=f0+1){printf("phase 3: the fix-up ran %u times in two calls\n",fixups-f0);fails++;}
 printf("phase 3: filter values, %u failures\n",fails);
 return fails;
}
/* .801B (review of .801: nothing on the host reached the context's classification): phase 4 */
static uint32_t phase4(void){
 uint32_t fails=0;dx8_ctx *x=dx8_of(&contexts[0]);uint8_t st[12]={8,0,1,0, 7,0,0,0, 1,0,0,0},vs[12]={47,0,1,0, 2,1,0,0, 0,0,0,0},dr[4]={3,0,1,0},wm[72];
 memset(wm,0,sizeof(wm));wm[0]=36;wm[2]=1;wm[5]=1; /* SETTRANSFORM, type 256 */
 #define P4(c,what) do{if(!(c)){printf("phase 4: %s\n",what);fails++;}}while(0)
 dx8_pid_clear(1);
 memset(x,0,sizeof(*x));x->handle=7;x->owner=1;
 P4(!dx8_context(x,st,12)&&(x->dx8&0x4FF)==0x400,"an unmarked process's state call: not known, the fix-up owed");
 P4(dx8_context(x,vs,12)&&(x->dx8&0x8FF)==1&&(x->dx8&0x400),"then a DirectX 8 token: a DirectX 8 context, the fix-up still owed");
 memset(x,0,sizeof(*x));x->handle=7;x->owner=1;
 P4(dx8_context(x,wm,72)&&(x->dx8&0xCFF)==1,"a world matrix by DirectX 8's number: a DirectX 8 context, no fix-up");
 memset(x,0,sizeof(*x));x->handle=7;x->owner=1;
 P4(!dx8_context(x,dr,4)&&(x->dx8&0xFF)==2,"a DirectX 7 draw: a DirectX 7 context");
 dx8_pid_mark();
 memset(x,0,sizeof(*x));x->handle=7;x->owner=1;
 P4(dx8_context(x,st,12)&&(x->dx8&0xCFF)==0x801,"a marked process's state call: taken as DirectX 8 by the mark, no fix-up");
 P4(dx8_context(x,st,12)&&(x->dx8&0x800),"still by the mark alone");
 P4(dx8_context(x,vs,12)&&(x->dx8&0xCFF)==1,"a DirectX 8 token confirms it");
 P4(dx8_context(x,dr,4)==1,"a confirmed DirectX 8 context stays one");
 memset(x,0,sizeof(*x));x->handle=7;x->owner=1;
 P4(dx8_context(x,st,12)&&!dx8_context(x,dr,4)&&(x->dx8&0xFF)==2,"by the mark alone, then a DirectX 7 draw: a DirectX 7 context");
 dx8_pid_clear(1);
 memset(x,0,sizeof(*x));x->handle=7;x->owner=1;
 P4(!dx8_context(x,st,12),"the mark cleared: not known again");
 #undef P4
 printf("phase 4: the context's classification, %u failures\n",fails);
 return fails;
}
/* .810 (review of .809, item A): the buffer table without tombstones. 200,000 random sets, updates, destroys (by local and handle, as
 * DestroySurface now does) and sweeps of a whole local, against a reference: every live entry found, every destroyed one not, the count
 * right, each entry's copy pointing into itself after the moves, and a new entry refused only past 7/8 full. */
static uint32_t phase5(void){
 enum{N=DX8_BUFS*2};static struct {uint32_t local,h,live;} ref[N]; /* .810B: twice the table, so it fills (N was 3000 for 2048) */GBL g;DDRAWI_DDRAWSURFACE_LCL l;uint32_t fails=0,it,k,live=0,refused=0;unsigned long r=12345;
 g.fpVidMem=0x1000;g.size=64;l.lpGbl=&g;l.ddsCaps.dwCaps=DDSCAPS_EXECUTEBUFFER;
 memset(dx8_bufs,0,sizeof(dx8_bufs));vx_d3d_dx8_stat[DX8S_BUFS]=0;
 for(k=0;k<N;k++){ref[k].local=0x10000u+(k%7)*0x40u;ref[k].h=k+1;ref[k].live=0;}
 for(it=0;it<200000;it++){
  r=r*1103515245UL+12345UL;k=(uint32_t)((r>>8)%N);
  if((r>>4)%997==0){uint32_t loc=0x10000u+((r>>12)%7)*0x40u,j;dx8_buf_forget(0,loc,0);for(j=0;j<N;j++)if(ref[j].local==loc&&ref[j].live){ref[j].live=0;live--;}continue;}
  if(ref[k].live){if((r>>16)&1){if((r>>20)&1){uint32_t kept0=vx_d3d_dx8_buf_kept;if(dx8_buf_del_lh(ref[k].local,ref[k].h,(uint32_t)l.lpGbl->fpVidMem+64u)||vx_d3d_dx8_buf_kept!=kept0+1)fails++;} /* .851 (37a): a delete naming other memory keeps the record */if(!dx8_buf_del_lh(ref[k].local,ref[k].h,(r>>21)&1?(uint32_t)l.lpGbl->fpVidMem:0)){fails++;}ref[k].live=0;live--;}else if(!dx8_buf_set(1,ref[k].local,ref[k].h,(uintptr_t)&l))fails++;}
  else{int ok=dx8_buf_set(1,ref[k].local,ref[k].h,(uintptr_t)&l);if(ok){ref[k].live=1;live++;}else{refused++;if(live<DX8_BUFS_MAX)fails++;}}
  if(it%5000==0||it==199999){
   if(vx_d3d_dx8_stat[DX8S_BUFS]!=live){printf("phase 5 it %u: count %u, live %u\n",it,vx_d3d_dx8_stat[DX8S_BUFS],live);fails++;}
   for(k=0;k<N;k++){dx8_buf *b=dx8_find(1,ref[k].local,ref[k].h);if((b!=0)!=(ref[k].live!=0)){fails++;if(fails<5)printf("phase 5 it %u: entry %u %s\n",it,k,b?"found though destroyed":"lost");}
    if(b&&b->l.lpGbl!=&b->g)fails++;}}}
 printf("phase 5: the buffer table, 200000 operations, %u refused (full), %u failures\n",refused,fails);
 return fails;
}
/* .816: phase 6, the board's call pattern (HarborBench pursuit with software vertex processing, .814's counters): the runtime's own
 * transformed-vertex ring as stream 0 (the same buffer and stride call after call), SETINDICES with each object's index buffer,
 * DRAWINDEXEDPRIMITIVE2 with byte offsets into the ring (base vertex at the object's place less its MinIndex), DRAWPRIMITIVE2 and
 * CLIPPEDTRIANGLEFAN between them, texture and render states between objects, a state command before the first draw of most calls, a
 * vertex format changed now and then, and the draws a call as the board counted them (none 2.5%, one 5.8%, 2-3 46%, 4-15 38%, 16+ 7.5%).
 * Checked as phase 1 is (every primitive's vertices, the state commands in order); counted: segments, the core calls with a draw, the
 * flush reasons (vx_d3d_dx8_fr). With a path (dx8_host <calls> -1 <seed> pursuit <path>) each segment is written out for
 * tests/dx8_replay.c, which gives the same segments to the real core and counts its packets. */
#define P6_RING (512U*1024U)
#define P6_OBJ 48
static FILE *p6_out;static uint32_t p6_segs_draw;
static GBL p6g[P6_OBJ];static DDRAWI_DDRAWSURFACE_LCL p6l[P6_OBJ];static uint8_t *p6m[P6_OBJ];
static void p6_dump(const vx_d3d_input *in,const vx_d3d_input *b,int bound){ /* kind 1: keep, fvf, stride, bytes, offset in the ring (or FFFFFFFF), count, commands */
 uint32_t w[7];if(bound)p6_segs_draw++;if(!p6_out)return;
 w[0]=1;w[1]=vx_d3d_seg_keep;w[2]=in->fvf;w[3]=in->vertex_stride;w[4]=in->command_bytes;
 w[5]=bound&&b->vertices>=mem[0]&&b->vertices<mem[0]+gbl[0].size?(uint32_t)(b->vertices-mem[0]):0xFFFFFFFFUL;w[6]=bound?b->vertex_count:0;
 fwrite(w,4,7,p6_out);fwrite(in->commands,1,in->command_bytes,p6_out);}
static uint32_t phase6(int calls,uint32_t *segs,uint32_t *dsegs,uint32_t *fr,double *secs){
 uint32_t fails=0,k,P=0,fvf=0x1C4,st=32,obj=0,ibh=0,first=1;int call;vx_ddi_dp2 p;dp2_source src;vx_d3d_services sv;vx_d3d_input in;dx8_ctx *x=dx8_of(&contexts[0]);
 uint32_t s0=vx_d3d_dx8_stat[DX8S_SEGS],d0=p6_segs_draw,f0[13];double t=0;
 memcpy(f0,vx_d3d_dx8_fr,sizeof(f0));
 memset(x,0,sizeof(*x));x->handle=7;x->owner=1;x->dx8=1|0x200;
 mkvb(0,P6_RING);dx8_buf_set(1,0x1000,100,(uintptr_t)&lcl[0]);
 for(k=0;k<P6_OBJ;k++){uint32_t j,ni=6000;free(p6m[k]);p6m[k]=malloc(ni*2);p6g[k].fpVidMem=(uintptr_t)p6m[k];p6g[k].size=ni*2;p6l[k].lpGbl=&p6g[k];p6l[k].ddsCaps.dwCaps=DDSCAPS_EXECUTEBUFFER;
  for(j=0;j<ni;j++){uint16_t v=(uint16_t)(40+rnd(120));memcpy(p6m[k]+j*2,&v,2);}dx8_buf_set(1,0x1000,1000+k,(uintptr_t)&p6l[k]);}
 for(call=0;call<calls&&!fails;call++){
  uint32_t r=rnd(1000),nd=r<25?0:r<83?1:r<543?2+rnd(2):r<925?4+rnd(12):16+rnd(25),d,err=0,rc;
  clen=0;ngot=nwant=ngstate=nwstate=0;
  if(first){uint32_t j;static const uint32_t tv[8][2]={{1,4},{2,2},{3,0},{4,2},{5,2},{6,0},{11,0},{0,5}}; /* stage 0: MODULATE TEXTURE DIFFUSE, SELECTARG1, texture 5 */
   for(j=0;j<8;j++){uint8_t *o=cmd(25,1,8);o[0]=0;o[1]=0;o[2]=(uint8_t)tv[j][0];o[3]=0;w32(o+4,tv[j][1]);wstate[nwstate++]=25;wstate[nwstate++]=1;wstate[nwstate++]=tv[j][0]<<16;wstate[nwstate++]=tv[j][1];}
   {uint8_t *o=cmd(47,1,4);w32(o,fvf);o=cmd(49,1,12);w32(o,0);w32(o+4,100);w32(o+8,st);}first=0;}
  if(rnd(10)<8){uint8_t *o=cmd(8,1,8);uint32_t v=rnd(2);w32(o,27);w32(o+4,v);wstate[nwstate++]=8;wstate[nwstate++]=1;wstate[nwstate++]=27;wstate[nwstate++]=v;} /* a state before the first draw (ALPHABLENDENABLE) */
  for(d=0;d<nd;d++){uint32_t kind=rnd(100),same=d&&rnd(3)==0;
   if(!same){obj=rnd(P6_OBJ);
    if(rnd(2)){uint8_t *o=cmd(25,1,8);uint32_t h=5+rnd(3);o[0]=0;o[1]=0;o[2]=0;o[3]=0;w32(o+4,h);wstate[nwstate++]=25;wstate[nwstate++]=1;wstate[nwstate++]=0;wstate[nwstate++]=h;} /* the object's texture */
    if(rnd(25)==0){uint8_t *o;fvf=fvf==0x1C4?0x204:0x1C4;o=cmd(47,1,4);w32(o,fvf);o=cmd(49,1,12);w32(o,0);w32(o+4,100);w32(o+8,st);} /* another vertex format (the same size here) */
    if(kind<80&&ibh!=1000+obj){uint8_t *o=cmd(51,1,8);ibh=1000+obj;w32(o,ibh);w32(o+4,2);}}
   else if(rnd(2)){uint8_t *o=cmd(8,1,8);uint32_t v=rnd(2);w32(o,27);w32(o+4,v);wstate[nwstate++]=8;wstate[nwstate++]=1;wstate[nwstate++]=27;wstate[nwstate++]=v;} /* a material's state */
   if(kind<80&&ibh){uint32_t mn=rnd(41),nv=160-mn,n=8+rnd(120),ix0=rnd(6000-3*n);const uint8_t *ib=p6m[ibh-1000];long long base; /* indices 40-159: MinIndex 0-40 */uint8_t *o;
    if(P+nv*st>P6_RING)break; /* the ring full: the call ends (the runtime sends it before it starts the ring again) */
    base=(long long)(P/st)-(long long)mn;
    o=cmd(60,1,24);w32(o,4);w32(o+4,(uint32_t)(int32_t)(base*st));w32(o+8,mn);w32(o+12,nv);w32(o+16,ix0*2);w32(o+20,n);
    ref_prims(4,mem[0],P6_RING/st,st,0,n,ib,2,ix0,base);P+=nv*st;}
   else if(kind<95){uint32_t t=rnd(2)?5:4,n=2+rnd(30),nv=dx8_verts(t,n);uint8_t *o;
    if(P+nv*st>P6_RING)break;
    o=cmd(59,1,12);w32(o,t);w32(o+4,P);w32(o+8,n);ref_prims(t,mem[0]+P,(P6_RING-P)/st,st,0,n,0,2,0,0);P+=nv*st;}
   else{uint32_t n=1+rnd(5),j;uint8_t *o;const uint8_t *vb=mem[0];
    if(P+(n+2)*st>P6_RING)break;
    o=cmd(58,1,12);w32(o,P);w32(o+4,7);w32(o+8,n);
    for(j=0;j<n;j++){put(want,&nwant,3);put(want,&nwant,u32(vb+P+(j+1)*st));put(want,&nwant,u32(vb+P+(j+2)*st));put(want,&nwant,u32(vb+P));}P+=(n+2)*st;}}
  if(P>P6_RING-200*st)P=0; /* the ring starts again with the next call */
  memset(&p,0,sizeof(p));p.dwFlags=1|0x10; /* USERMEMVERTICES and SWAPCOMMANDBUFFER, as every call on the board */
  memset(&src,0,sizeof(src));src.slot=&contexts[0];src.args=&p;src.stride=st;memset(&sv,0,sizeof(sv));sv.context=&src;sv.bind_vertices=bind;
  memset(&in,0,sizeof(in));in.commands=cbuf;in.command_bytes=clen;
  {struct timespec a,b;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&a);rc=dx8_dp2(&contexts[0],&p,&in,&sv,&src,&err);clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&b);t+=(double)(b.tv_sec-a.tv_sec)+(double)(b.tv_nsec-a.tv_nsec)*1e-9;}
  if(p6_out){uint32_t w[7]={2,0,0,0,0,0,0};fwrite(w,4,7,p6_out);} /* kind 2: the call's end (vx_d3d_seg_end) */
  if(rc){printf("phase 6 call %d: rc %X at %u\n",call,rc,err);fails++;break;}
  if(p6_fast)continue;
  ngot=clean(got,ngot);nwant=clean(want,nwant);
  if(ngot!=nwant||memcmp(got,want,ngot*4)){printf("phase 6 call %d: %u/%u words differ\n",call,ngot,nwant);fails++;}
  if(ngstate!=nwstate||memcmp(gstate,wstate,ngstate*4)){printf("phase 6 call %d: state commands differ (%u/%u)\n",call,ngstate,nwstate);fails++;}}
 *segs=vx_d3d_dx8_stat[DX8S_SEGS]-s0;*dsegs=p6_segs_draw-d0;for(k=0;k<13;k++)fr[k]=vx_d3d_dx8_fr[k]-f0[k];*secs=t;
 return fails;
}
static void p6_report(int calls,uint32_t fails,uint32_t segs,uint32_t dsegs,const uint32_t *fr,double t){
 static const char *nm[13]={"","shader","stream0","stream1-15","to-um","indices","16-bit","kind","scratch","call end","gather","other","refused"};uint32_t k;
 printf("phase 6 (pursuit pattern): %d calls, %u failures; segments %u (%.2f a call), with a draw %u; layer time %.1f ms (%.2f us a call); sent for:",calls,fails,segs,(double)segs/calls,dsegs,t*1e3,t*1e6/calls);
 for(k=1;k<13;k++)if(fr[k])printf(" %s %u",nm[k],fr[k]);printf("\n");
}
/* ---- .829: phase 7, programmable vertex shaders (vs.1.1) drawn by the layer ----
 * A declaration (stream 0: float3 position in v0, D3DCOLOR in v5), a program (m4x4 oPos, v0, c0; mov oD0, v5; mov oT0.xy, v0.yx;
 * .830: mov oD1, c4; mov oFog.x, c5.x) and its constants (cmd 48) set; random draws of every primitive type, indexed and not, over
 * positions that cross the near and far planes and the band. The reference here: each vertex transformed in double, every primitive
 * clipped by its own Sutherland-Hodgman (.830: planes 0 <= z, z <= w, then x and y against the band per side, half a viewport past each
 * edge plus 2 pixels inside -4095..4094; an edge cut from its inside vertex, only a strict crossing cut; w > 0 after clipping), projected
 * with the viewport; every vertex the core is given must match it (positions to 0.02 of a pixel, depth 2e-5, rhw 2e-4 of itself,
 * colours to 1 step, u 1e-3: a clipped vertex is computed in single precision). .830 also: flat shading (every vertex of a primitive's
 * triangles has its provoking vertex's colour), the specular alpha (oFog with vertex fog, oD1.w otherwise), the texture set's size
 * (2; 3 for a cube on stage 0; COUNT4 | PROJECTED; a disabled stage's COUNT3 not taken), viewports far right (the band per side). */
typedef struct {double p[4],a[4],u;} ref7v;
static double r7c[4][4];static double r7b[4];static int32_t r7vp[4];static int r7flat;
static void ref7_shade(const uint8_t *v,ref7v *o){float f[3];uint32_t d,k;memcpy(f,v,12);memcpy(&d,v+12,4);
 for(k=0;k<4;k++)o->p[k]=r7c[k][0]*f[0]+r7c[k][1]*f[1]+r7c[k][2]*f[2]+r7c[k][3];
 o->a[0]=(d>>16&255)/255.0;o->a[1]=(d>>8&255)/255.0;o->a[2]=(d&255)/255.0;o->a[3]=(d>>24)/255.0;o->u=f[1];}
static double ref7_pl(const ref7v *v,int k){const double *p=v->p;
 return k==0?p[2]:k==1?p[3]-p[2]:k==2?p[0]-r7b[0]*p[3]:k==3?r7b[1]*p[3]-p[0]:k==4?p[1]-r7b[2]*p[3]:r7b[3]*p[3]-p[1];}
static ref7v ref7_mix(const ref7v *a,const ref7v *b,double t){ref7v o;int k;for(k=0;k<4;k++){o.p[k]=a->p[k]+(b->p[k]-a->p[k])*t;o.a[k]=a->a[k]+(b->a[k]-a->a[k])*t;}o.u=a->u+(b->u-a->u)*t;return o;}
static uint32_t ref7_out(const ref7v *v){uint32_t c=0;int k;for(k=0;k<6;k++)if(!(ref7_pl(v,k)>=0))c|=1U<<k;return c;}
static ref7v r7want[1<<20];static uint32_t nr7;static double r7pc[3];
static void ref7_put(const ref7v *v){ref7v o=*v;if(r7flat){o.a[0]=r7pc[0];o.a[1]=r7pc[1];o.a[2]=r7pc[2];}if(nr7<(1U<<20))r7want[nr7++]=o;}
static void ref7_prim(ref7v *poly,int n){uint32_t c,any=0,all=0x3F;int i,k,np=n;ref7v tmp[16];
 r7pc[0]=poly[0].a[0];r7pc[1]=poly[0].a[1];r7pc[2]=poly[0].a[2];
 for(i=0;i<n;i++){c=ref7_out(&poly[i]);any|=c;all&=c;}
 if(all)return;
 if(n==1){if(!any&&poly[0].p[3]>0)ref7_put(&poly[0]);return;}
 if(n==2){for(k=0;k<6;k++){double da=ref7_pl(&poly[0],k),db=ref7_pl(&poly[1],k);if(da<0&&db<0)return;
   if(da<0&&db>0)poly[0]=ref7_mix(&poly[1],&poly[0],db/(db-da));else if(db<0&&da>0)poly[1]=ref7_mix(&poly[0],&poly[1],da/(da-db));else if(da<0||db<0)return;}
  if(poly[0].p[3]>0&&poly[1].p[3]>0){ref7_put(&poly[0]);ref7_put(&poly[1]);}return;}
 if(any)for(k=0;k<6&&np;k++){int m=0;if(!(any&(1U<<k)))continue;
  for(i=0;i<np;i++){const ref7v *a=&poly[i],*b=&poly[(i+1)%np];double da=ref7_pl(a,k),db=ref7_pl(b,k);if(da>=0)tmp[m++]=*a;
   if(da>0&&db<0)tmp[m++]=ref7_mix(a,b,da/(da-db));else if(da<0&&db>0)tmp[m++]=ref7_mix(b,a,db/(db-da));}
  for(i=0;i<m;i++)poly[i]=tmp[i];np=m;if(np<3)return;}
 for(i=0;i<np;i++)if(!(poly[i].p[3]>0))return;
 for(i=1;i+1<np;i++){ref7_put(&poly[0]);ref7_put(&poly[i]);ref7_put(&poly[i+1]);}
}
static uint32_t ref7_faces(void *c,uint32_t h,uint32_t *f){(void)c;(void)f;return h==77?6:0;} /* texture handle 77 is a cube */
static uint32_t phase7(int iters){
 static const uint32_t prog[]={0xFFFE0101UL, 20,0xC00F0000UL,0x90E40000UL,0xA0E40000UL, 1,0xD00F0000UL,0x90E40005UL, 1,0xE0030000UL,0x90E10000UL,
  1,0xD00F0001UL,0xA0E40004UL, 1,0xC0010001UL,0xA0000005UL, 0x0000FFFFUL};
 static const uint32_t decl[]={0x20000000UL,0x40020000UL,0x40040005UL,0xFFFFFFFFUL};
 static const float c45[8]={0.2f,0.4f,0.6f,0.8f, 0.3f,0,0,0};
 uint32_t fails=0,clipped=0,prims=0,verts=0,nflat=0,ncube=0,nproj=0,nfar=0;int iter;extern uint32_t vx_d3d_vs_on;
 cap7=malloc(sizeof(float)*10*(1U<<20));
 for(iter=0;iter<iters&&fails<10;iter++){
  vx_ddi_dp2 p;dp2_source src;vx_d3d_services sv;vx_d3d_input in;uint32_t err=0,rc,k,j,nv=50+rnd(3000),h=(1+rnd(50))*2+1,ndraw=1+rnd(5),is=rnd(3)?2:4,tmode=rnd(4),vfog=rnd(2),tsz;
  dx8_ctx *x=dx8_of(&contexts[0]);const uint32_t st=16;uint8_t *vb,*ib;vx_d3d_state *S=&contexts[0].core.state;
  memset(x,0,sizeof(*x));x->handle=7;x->owner=1;x->dx8=1|0x200;clen=0;ncap7=0;nr7=0;vx_d3d_vs_on=1;
  memset(S,0,sizeof(*S));
  r7flat=rnd(3)==0;S->rs[9]=r7flat?1:2;S->rs[28]=vfog;S->rs[35]=0;if(r7flat)nflat++;
  S->tss[0][1]=tmode==3?1:4;S->tss[0][0]=tmode==1?77:0;S->tss[0][24]=tmode==2?0x104:tmode==3?3:0;S->tss[1][1]=1;
  tsz=tmode==1?3:tmode==2?4:2;if(tmode==1)ncube++;if(tmode==2)nproj++;
  if(rnd(4)==0){r7vp[0]=2000+(int32_t)rnd(1800);r7vp[1]=(int32_t)rnd(100);r7vp[2]=r7vp[0]+64+(int32_t)rnd(200);r7vp[3]=r7vp[1]+64+(int32_t)rnd(200);nfar++;} /* far right, small */
  else{r7vp[0]=(int32_t)rnd(100);r7vp[1]=(int32_t)rnd(100);r7vp[2]=r7vp[0]+64+(int32_t)rnd(1200);r7vp[3]=r7vp[1]+64+(int32_t)rnd(900);}
  S->viewport.left=r7vp[0];S->viewport.top=r7vp[1];S->viewport.right=r7vp[2];S->viewport.bottom=r7vp[3];
  {double x0=r7vp[0],y0=r7vp[1],w=r7vp[2]-r7vp[0],hh=r7vp[3]-r7vp[1],l=x0-w*0.5-2,r=x0+w*1.5+2,t=y0-hh*0.5-2,b=y0+hh*1.5+2;
   if(l<-4095)l=-4095;if(r>4094)r=4094;if(t<-4095)t=-4095;if(b>4094)b=4094;
   r7b[0]=(l-x0)*2/w-1;r7b[1]=(r-x0)*2/w-1;r7b[2]=1-(b-y0)*2/hh;r7b[3]=1-(t-y0)*2/hh;}
  mkvb(0,nv*st);mkvb(3,(dx8_verts(4,3000)+8)*4);vb=mem[0];ib=mem[3];
  dx8_buf_set(1,0x1000,100,(uintptr_t)&lcl[0]);dx8_buf_set(1,0x1000,109,(uintptr_t)&lcl[3]);
  for(k=0;k<nv;k++){float f[3];uint32_t d=(uint32_t)rnd(65536)<<16|rnd(65536);double sc=rnd(8)==0?40.0:1.5;
   f[0]=(float)((rnd(20001)/10000.0-1.0)*sc);f[1]=(float)((rnd(20001)/10000.0-1.0)*sc);f[2]=(float)(rnd(30001)/10000.0-0.8);memcpy(vb+k*st,f,12);memcpy(vb+k*st+12,&d,4);}
  /* c0-c3: a perspective of sorts (w = z + 1, depth 0.5 z + ...), a random shear; c4, c5 */
  {double m[4][4]={{1,0,0,0},{0,1,0,0},{0,0,0.6,0.1},{0,0,1,1}};uint8_t *o=cmd(48,1,8+64);
   m[0][1]=((int)rnd(5)-2)*0.1;m[1][2]=((int)rnd(5)-2)*0.1;
   w32(o,0);w32(o+4,4);for(k=0;k<4;k++)for(j=0;j<4;j++){float f=(float)m[k][j];memcpy(o+8+(k*4+j)*4,&f,4);r7c[k][j]=f;}
   o=cmd(48,1,8+32);w32(o,4);w32(o+4,2);memcpy(o+8,c45,32);}
  {uint8_t *o=cmd(45,1,12+sizeof(decl)+sizeof(prog));w32(o,h);w32(o+4,sizeof(decl));w32(o+8,sizeof(prog));memcpy(o+12,decl,sizeof(decl));memcpy(o+12+sizeof(decl),prog,sizeof(prog));
   o=cmd(47,1,4);w32(o,h);o=cmd(49,1,12);w32(o,0);w32(o+4,100);w32(o+8,st);o=cmd(51,1,8);w32(o,109);w32(o+4,is);}
  {uint32_t ixat=0;
  for(k=0;k<ndraw;k++){uint32_t t=1+rnd(6),n=1+rnd(300),nvx=dx8_verts(t,n),a[3],q,pv=t==1?1:(t==2||t==3)?2:3;ref7v poly[16];
   if(rnd(2)){uint32_t first;if(nvx>nv)continue;first=rnd(nv-nvx+1);
    {uint8_t *o=cmd(52,1,12);w32(o,t);w32(o+4,first);w32(o+8,n);}
    for(q=0;q<n;q++){dx8_prim_ix(t,q,a);for(j=0;j<pv;j++)ref7_shade(vb+(first+a[j])*st,&poly[j]);ref7_prim(poly,(int)pv);prims++;}}
   else{uint32_t base=rnd(nv/2),span=nv-base,ix0=ixat;if(ix0+nvx>dx8_verts(4,3000))continue;
    for(j=0;j<nvx;j++){uint32_t v=rnd(span<64?span:64)+(rnd(4)==0?rnd(span):0);if(v>=span)v=span-1;if(is==2){uint16_t v16=(uint16_t)v;memcpy(ib+(ix0+j)*2,&v16,2);}else memcpy(ib+(ix0+j)*4,&v,4);}
    ixat+=nvx;
    {uint8_t *o=cmd(53,1,24);w32(o,t);w32(o+4,base);w32(o+8,0);w32(o+12,span);w32(o+16,ix0);w32(o+20,n);}
    for(q=0;q<n;q++){dx8_prim_ix(t,q,a);for(j=0;j<pv;j++){uint32_t iv=is==2?u16(ib+(ix0+a[j])*2):u32(ib+(ix0+a[j])*4);ref7_shade(vb+(base+iv)*st,&poly[j]);}ref7_prim(poly,(int)pv);prims++;}}}}
  {uint8_t *o=cmd(46,1,4);w32(o,h);} /* the shader deleted at the end (its slot freed) */
  memset(&p,0,sizeof(p));memset(&src,0,sizeof(src));src.slot=&contexts[0];src.args=&p;src.stride=st;memset(&sv,0,sizeof(sv));sv.context=&src;sv.bind_vertices=bind;sv.faces=ref7_faces;
  memset(&in,0,sizeof(in));in.commands=cbuf;in.command_bytes=clen;inject=-1;sticky=0;g_cap7=1;g_sum=0;
  rc=dx8_dp2(&contexts[0],&p,&in,&sv,&src,&err);g_cap7=0;
  if(rc){printf("phase 7 iter %d: rc %X at %u (op %u)\n",iter,rc,err,cbuf[err]);fails++;continue;}
  if(ncap7!=nr7){printf("phase 7 iter %d: %u vertices drawn, %u wanted (flat %d, viewport %d..%d)\n",iter,ncap7,nr7,r7flat,r7vp[0],r7vp[2]);fails++;continue;}
  if(ncap7&&(cap7_fvf!=(0x1C4UL|0x100UL|(tsz==3?1UL<<16:tsz==4?2UL<<16:0))||cap7_st!=24+4*tsz)){printf("phase 7 iter %d: the vertex %X stride %u (texture mode %u: size %u wanted)\n",iter,cap7_fvf,cap7_st,tmode,tsz);fails++;continue;}
  {const double x0=r7vp[0],y0=r7vp[1],w=r7vp[2]-r7vp[0],hh=r7vp[3]-r7vp[1],sa=vfog?0.3*255:0.8*255;
   for(k=0;k<ncap7;k++){const ref7v *r=&r7want[k];const float *g=cap7+k*10;double rw=1.0/r->p[3],sx=x0+(r->p[0]*rw+1)*w*0.5,sy=y0+(1-r->p[1]*rw)*hh*0.5,sz=r->p[2]*rw,e=0;
    if(sx<-4096)sx=-4096;if(sx>4095)sx=4095;if(sy<-4096)sy=-4096;if(sy>4095)sy=4095;
    e=fabs(sx-g[0]);if(fabs(sy-g[1])>e)e=fabs(sy-g[1]);if(fabs(sz-g[2])*1000>e)e=fabs(sz-g[2])*1000;if(fabs(rw-g[3])/rw*100>e)e=fabs(rw-g[3])/rw*100;
    for(j=0;j<3;j++){double c=r->a[j]*255.0;if(fabs(c-g[4+j])>1.01)e=1e9;}
    if(fabs(r->u-g[7])>1e-3*(1+fabs(r->u)))e=1e9;
    if(fabs(g[8]-sa)>1.01)e=1e9;
    if(!(e<=0.02*(1+fabs(sx)/1000+fabs(sy)/1000))){printf("phase 7 iter %d: vertex %u: got %.4f %.4f %.6f %.6f c %g %g %g u %g sa %g, want %.4f %.4f %.6f %.6f c %g %g %g u %g sa %g (flat %d)\n",iter,k,g[0],g[1],g[2],g[3],g[4],g[5],g[6],g[7],g[8],sx,sy,sz,rw,r->a[0]*255,r->a[1]*255,r->a[2]*255,r->u,sa,r7flat);fails++;break;}}}
  verts+=ncap7;}
 clipped=vx_d3d_vs_stat[6];
 printf("phase 7 (vertex shaders): %d iterations, %u failures; %u primitives, %u vertices drawn, clipped %u, wholly outside %u, shaded %u; flat %u, cube %u, projected %u, far-right viewports %u\n",iter,fails,prims,verts,clipped,vx_d3d_vs_stat[7],vx_d3d_vs_stat[5],nflat,ncube,nproj,nfar);
 free(cap7);vx_d3d_vs_on=0;return fails;
}
int main(int argc,char **argv){
 
 int iter,iters=argc>1?atoi(argv[1]):3000;uint32_t fails=0;
 {uint32_t k,bad=0;for(k=0;k<CONTEXTS;k++){if(dx8_of(&contexts[k])!=&dx8_cs[k])bad++;} /* .889 (S143; .893: hard-coded): the multiply gives every slot its own state, as the divide did */
  printf("S143: dx8_of by the multiply and by the divide, %u slots, %u differ\n",(unsigned)CONTEXTS,(unsigned)bad);fails+=bad;}
 {vx_caps8 k;uint32_t v1,v0;const uint32_t was=vx_d3d_vs_on;vx_d3d_vs_on=1; /* .894 (CRITIQUE_R16A_890 R10-335): vertex shaders offered only with the driver's T&L */
  host_tnl_offer=1;memset(&k,0,sizeof(k));dx8_caps(&k);v1=k.VertexShaderVersion;host_tnl_offer=0;memset(&k,0,sizeof(k));dx8_caps(&k);v0=k.VertexShaderVersion;host_tnl_offer=1;vx_d3d_vs_on=was;
  printf("R10-335: VertexShaderVersion with the driver's T&L %08X, without %08X\n",(unsigned)v1,(unsigned)v0);if(v1!=0xFFFE0101UL||v0!=0)fails++;}
 if(argc>3)srand((unsigned)atoi(argv[3])); /* another sequence: dx8_host <iterations> <verbose iteration or -1> <seed> */
 if(argc>4&&!strncmp(argv[4],"SAMESTRIDE",10)){same_stride=1;} /* .900D: S168 hard-coded */ /* .900A: stream changes that keep the stride, S168 on (or off) */
 got=malloc(MAXP*4);want=malloc(MAXP*4);
 contexts[0].handle=7;contexts[0].owner=1;contexts[0].local=0x1000;
 if(argc>4&&!strcmp(argv[4],"pursuit")){uint32_t sg,ds,fr[13],f;double t; /* .816: phase 6 alone, its segments written to argv[5] */
  p6_fast=argc>6&&!strcmp(argv[6],"fast");
  if(argc>5&&strcmp(argv[5],"-")&&!(p6_out=fopen(argv[5],"wb"))){printf("cannot write %s\n",argv[5]);return 1;}
  f=phase6(iters,&sg,&ds,fr,&t);p6_report(iters,f,sg,ds,fr,t);if(p6_out)fclose(p6_out);return f!=0;}
 /* declarations */
 {static const struct {uint32_t d[8];uint32_t fvf;} dc[]={
   {{0x20000000,0x40020000,0x40020003,0x40040005,0x40010007,0xFFFFFFFF},0x152}, /* pos3 normal3 diffuse tex0(float2): XYZ|NORMAL|DIFFUSE|TEX1 */
   {{0x20000000,0x40020000,0x40040005,0x40040006,0x40010007,0x40000008,0xFFFFFFFF},0x2C2|0xC0000UL}, /* + spec, tex1 float1 (size code 3 at bits 18-19) */
   {{0x20000000,0x40020003,0x40020000,0xFFFFFFFF},0x12},  /* normal before position: gathered as XYZ | NORMAL */
   {{0x20000001,0x40020000,0xFFFFFFFF},0x2},              /* stream 1: gathered */
   {{0x20000000,0x40020000,0x50010000,0xFFFFFFFF},0x2},   /* a skip */
   {{0x20000000,0x40020000,0x40010008,0xFFFFFFFF},0x202}, /* tex1 without tex0: tex0 given as zeros */
   {{0x20000000,0x40020000,0x40020000,0xFFFFFFFF},0},     /* a register twice */
   {{0x30000000,0x40020000,0xFFFFFFFF},0},                /* the tessellator's stream */
   {{0x20000000,0x40020000,0x4002000F,0xFFFFFFFF},0},     /* the tweening position */
   {{0x20000000,0x40030000,0xFFFFFFFF},0}};             /* position float4 */
  uint32_t k;for(k=0;k<sizeof(dc)/sizeof(dc[0]);k++){uint32_t f=dx8_decl_fvf((const uint8_t*)dc[k].d,32);if(f!=dc[k].fvf){printf("decl %u: fvf %X want %X\n",k,f,dc[k].fvf);fails++;}}}
 /* caps and formats */
 {uint8_t b[256];DDHAL_GETDRIVERINFODATA q;vx_caps8 *k=(vx_caps8*)b;vx_d3d_dx8_on=1;memset(&q,0,sizeof(q));memset(b,0,sizeof(b));((DWORD*)b)[1]=0xFFFFFFFFUL;((DWORD*)b)[2]=1;((DWORD*)b)[3]=212;q.dwExpectedSize=212;q.lpvData=b;
  if(!dx8_gdi2(&q)||q.ddRVal||q.dwActualSize!=212||k->MaxStreams!=16||k->MaxVertexIndex!=0xFFFFFF||k->PresentationIntervals!=0x8000000FUL||!(k->PrimitiveMiscCaps&0x80)||k->DeviceType!=1||k->MaxTextureWidth!=2048||k->MaxTextureBlendStages!=3){printf("caps8 wrong\n");fails++;}
  /* .807: Caps2 carries DirectDraw's FLIPNOVSYNC and FLIPINTERVAL (D3D8.DLL rebuilds PresentationIntervals from them), Caps the scan-line bit; none when DirectDraw was not given them */
  if((k->Caps2&0x00600000UL)!=0x00600000UL||!(k->Caps&0x00020000UL)||(k->Caps2&0x00080000UL)!=0x00080000UL){printf("caps8: the flip or scan-line bits missing (Caps %08lX Caps2 %08lX)\n",(unsigned long)k->Caps,(unsigned long)k->Caps2);fails++;}
  {uint32_t s0=dd_c,s2=dd_c2;dd_c=0;dd_c2=0;memset(b,0,sizeof(b));((DWORD*)b)[1]=0xFFFFFFFFUL;((DWORD*)b)[2]=1;((DWORD*)b)[3]=212;q.dwExpectedSize=212;q.lpvData=b;
   if(!dx8_gdi2(&q)||(k->Caps2&0x00600000UL)||(k->Caps&0x00020000UL)){printf("caps8: flip bits reported that DirectDraw was not given\n");fails++;}dd_c=s0;dd_c2=s2;}
  memset(b,0,sizeof(b));((DWORD*)b)[1]=0xFFFFFFFFUL;((DWORD*)b)[2]=2;((DWORD*)b)[3]=24;q.dwExpectedSize=24;if(!dx8_gdi2(&q)||q.ddRVal||((DWORD*)b)[4]!=DX8_NFMT){printf("format count wrong\n");fails++;}
  {uint32_t i,disp=0,z=0,bump=0;for(i=0;i<DX8_NFMT;i++){DDPIXELFORMAT *f=(DDPIXELFORMAT*)(b+20);memset(b,0,sizeof(b));((DWORD*)b)[1]=0xFFFFFFFFUL;((DWORD*)b)[2]=3;((DWORD*)b)[3]=52;((DWORD*)b)[4]=i;q.dwExpectedSize=52;
   if(!dx8_gdi2(&q)||q.ddRVal||f->dwFlags!=DDPF_D3DFORMAT||!f->dwRBitMask||f->dwRGBBitCount){printf("format %u wrong\n",i);fails++;}if(f->dwRBitMask&0x400)disp++;if(f->dwRBitMask&0x40)z++;if(f->dwRBitMask&0x10000UL)bump++; /* .826: six bump formats (Q8W8V8U8, V16U16, A2W10V10U10 added). E782: dwOperations is dwRBitMask's place (offset 16); dwRGBBitCount's (dwPrivateFormatBitCount) stays 0 */}
   if(disp!=2||z!=3||bump!=6){printf("display formats %u, depth %u, bump %u\n",disp,z,bump);fails++;}}
  ((DWORD*)b)[1]=0x1234;q.dwExpectedSize=24;if(dx8_gdi2(&q)){printf("stereo taken as GetDriverInfo2\n");fails++;}}
 contexts[0].handle=7;contexts[0].owner=1;contexts[0].local=0x1000;
 verbose=0;for(iter=0;iter<iters;iter++){if(argc>2)verbose=iter==atoi(argv[2]);
  vx_ddi_dp2 p;dp2_source src;vx_d3d_services sv;vx_d3d_input in;uint32_t err=0,rc,k,ncmd=1+rnd(12),sh[NB],ust;uint8_t *um;
  /* reference state */
  uint32_t r_fvf=0,r_s0=0,r_st=0,r_um=0,r_ib=0,r_is=2,r_ibset=0,ibcur[NB]={0};dx8_ctx *x=dx8_of(&contexts[0]);
  memset(x,0,sizeof(*x));x->handle=7;x->owner=1;x->dx8=1;ngot=nwant=ngstate=nwstate=0;clen=0;
  for(k=0;k<NB;k++){mkvb((int)k,k<3?(1024+rnd(k==0?2000000:40000))&~3U:(2+rnd(300000))*4);sh[k]=100+k*3;dx8_buf_set(1,0x1000,sh[k],(uintptr_t)&lcl[k]);}
  {uint32_t j;for(j=0;j<16;j++)gm[j]=tm[1][j]=(float)rnd(5);}
  free(shadow0);shadow0=malloc(gbl[0].size);memcpy(shadow0,mem[0],gbl[0].size); /* the reference reads vertex buffer 0 as BUFFERBLT has left it at each command */
  ust=(1+rnd(16))*4;um=mem[2];
  memset(&p,0,sizeof(p));p.dwFlags=1;p.lpVertices=um;p.dwVertexOffset=rnd(64)*4;p.dwVertexLength=(gbl[2].size-p.dwVertexOffset)/ust;
  static uint32_t dcmd[64];uint32_t ndcmd=0,wcut[64];
  /* .816: the sources each draw command ran with (streams 1-15 set beside SETINDICES, without a draw of the rand() sequence): after a
   * call that fails, the context must hold the failing command's (the layer no longer ends a segment at SETINDICES or streams 1-15) */
  static uint32_t r_sh[16],r_sst[16],w_ib[64],w_is[64],w_set[64],w_s0[64],w_st[64],w_um[64],w_sh[64][16],w_sst[64][16];memset(r_sh,0,sizeof(r_sh));memset(r_sst,0,sizeof(r_sst));
  for(k=0;k<ncmd;k++){uint32_t c=rnd(18);if(same_stride&&c>=5&&c<=13&&rnd(3)==0)c=1; /* .900A: SAMESTRIDE: stream changes between draws */
   if(c>=4&&ndcmd<64){dcmd[ndcmd]=clen;wcut[ndcmd]=nwant;w_ib[ndcmd]=sh[r_ib];w_is[ndcmd]=r_is;w_set[ndcmd]=r_ibset;w_s0[ndcmd]=sh[r_s0];w_st[ndcmd]=r_st;w_um[ndcmd]=r_um;memcpy(w_sh[ndcmd],r_sh,64);memcpy(w_sst[ndcmd],r_sst,64);}
   if(c==0){uint8_t *o=cmd(47,1,4);r_fvf=rnd(5)?0x44+ (rnd(2)<<8):0;w32(o,r_fvf);}
   else if(c==1){uint8_t *o=cmd(49,1,12);uint32_t ns;r_s0=rnd(2);ns=(1+rnd(16))*4;r_st=(same_stride&&r_st&&!r_um&&rnd(4))?r_st:ns;r_um=0;w32(o,0);w32(o+4,sh[r_s0]);w32(o+8,r_st);} /* .900A: SAMESTRIDE keeps the stride (S168's case: the change taken inside the segment) */
   else if(c==2){uint8_t *o=cmd(50,1,8);r_um=1;r_st=ust;w32(o,0);w32(o+4,ust);}
   else if(c==3){uint8_t *o=cmd(51,1,8);uint32_t sk=1+clen%15;r_ib=3+rnd(3);r_is=rnd(4)?2:4;r_ibset=1;w32(o,sh[r_ib]);w32(o+4,r_is);
    o=cmd(49,1,12);r_sh[sk]=sh[1+clen%2];r_sst[sk]=r_is*4;w32(o,sk);w32(o+4,r_sh[sk]);w32(o+8,r_sst[sk]);} /* .816: a stream 1-15 too */
   else if(c==14&&r_fvf&&r_st&&r_st>=12){ /* a clipped fan */
    const uint8_t *vb=r_um?um+p.dwVertexOffset:r_s0?mem[r_s0]:shadow0;uint32_t vc=r_um?p.dwVertexLength:gbl[r_s0].size/r_st,nn=1+rnd(8),f0;uint8_t *o;
    if(nn+2>vc)continue;f0=rnd(vc-nn-1);o=cmd(58,1,12);w32(o,f0*r_st);w32(o+4,rnd(256));w32(o+8,nn);ndcmd++;
    {uint32_t j;for(j=0;j<nn;j++){put(want,&nwant,3);put(want,&nwant,u32(vb+(f0+j+1)*r_st));put(want,&nwant,u32(vb+(f0+j+2)*r_st));put(want,&nwant,u32(vb+f0*r_st));}}}
   /* .810: MULTIPLYTRANSFORM deleted from the layer (Direct3D 8 multiplies itself for this device): c 15 is a draw */
   else if(c==16){ /* BUFFERBLT from VB 1 into VB 0 */
    uint32_t sz=4*(1+rnd(200)),so=4*rnd(gbl[1].size/4-sz/4),dof=4*rnd(gbl[0].size/4-sz/4);uint8_t *o=cmd(64,1,24);
    w32(o,sh[0]);w32(o+4,sh[1]);w32(o+8,dof);w32(o+12,so);w32(o+16,sz);w32(o+20,0);memmove(shadow0+dof,mem[1]+so,sz);}
   else if(c==17){ /* a declaration (XYZ | DIFFUSE | TEX1) as the vertex shader */
    static const uint32_t d[]={0x20000000,0x40020000,0x40040005,0x40010007,0xFFFFFFFF};uint8_t *o=cmd(45,1,12+20);uint32_t h=(1+rnd(20))*2+1;
    w32(o,h);w32(o+4,20);w32(o+8,0);memcpy(o+12,d,20);o=cmd(47,1,4);w32(o,h);r_fvf=0x142;}
   else if(c==4){uint8_t *o=cmd(8,2,16);uint32_t j;for(j=0;j<4;j++)w32(o+j*4,rnd(100));wstate[nwstate++]=8;wstate[nwstate++]=2;for(j=0;j<4;j++)wstate[nwstate++]=u32(o+j*4);}
   else {/* a draw */
    uint32_t t=1+rnd(6),indexed=r_ibset&&rnd(2),two=rnd(3)==0,big=rnd(40)==0,n=big?65530+rnd(70000):1+rnd(300),st=r_st;
    const uint8_t *vb;uint32_t vcount;
    if(!r_fvf||!st)continue;
    if(r_um){vb=um+p.dwVertexOffset;vcount=p.dwVertexLength;}else{vb=r_s0?mem[r_s0]:shadow0;vcount=gbl[r_s0].size/st;}
    if(!indexed){uint32_t nv=prim_v(t,n),first;if(nv>vcount)continue;first=rnd(vcount-nv+1);
     if(two&&!r_um){uint32_t off=first*st+(rnd(3)==0?rnd(st/4)*4:0);if(off+nv*st>gbl[r_s0].size)continue;uint8_t *o=cmd(59,1,12);w32(o,t);w32(o+4,off);w32(o+8,n);
      ref_prims(t,vb+off,(gbl[r_s0].size-off)/st,st,0,n,0,2,0,0);ndcmd++;}
     else{uint8_t *o=cmd(52,1,12);w32(o,t);w32(o+4,first);w32(o+8,n);ref_prims(t,vb,vcount,st,first,n,0,2,0,0);ndcmd++;if(verbose)printf("dx8 draw t %u first %u n %u st %u um %u\n",t,first,n,st,r_um);}}
    else{uint32_t ni=prim_v(t,n),ibcap=gbl[r_ib].size/r_is,ix0,mn,nv,j;long long base;uint8_t *ib=mem[r_ib];
     if(ibcur[r_ib]*2/r_is+ni>ibcap)continue;ix0=ibcur[r_ib]*2/r_is+rnd(64);if(ix0+ni>ibcap)ix0=ibcap-ni;ibcur[r_ib]=(ix0+ni)*r_is/2+2; /* regions apart: the buffer is read when the call runs */
     nv=1+rnd(r_is==4&&rnd(3)==0?vcount:vcount<65536?vcount:65536);mn=rnd(r_is==4?100000:65536-(nv<65536?nv:65535));if(r_is==2&&mn+nv>65536)nv=65536-mn;
     base=(long long)rnd(vcount)-(long long)mn;if(rnd(4)==0)base=-(long long)rnd(mn+1);
     for(j=0;j<ni;j++){uint32_t v=mn+rnd(nv);if(r_is==2)memcpy(ib+(ix0+j)*2,&(uint16_t){(uint16_t)v},2);else memcpy(ib+(ix0+j)*4,&v,4);}
     if(two&&!r_um){uint8_t *o=cmd(60,1,24);w32(o,t);w32(o+4,(uint32_t)(int32_t)(base*st));w32(o+8,mn);w32(o+12,nv);w32(o+16,ix0*r_is);w32(o+20,n);}
     else{uint8_t *o=cmd(53,1,24);w32(o,t);w32(o+4,(uint32_t)(int32_t)base);w32(o+8,mn);w32(o+12,nv);w32(o+16,ix0);w32(o+20,n);}
     ref_prims(t,vb,vcount,st,0,n,ib,r_is,ix0,base);ndcmd++;if(verbose)printf("dx8 ix%s t %u base %lld mn %u nv %u ix0 %u n %u is %u st %u um %u vcount %u\n",two&&!r_um?"2":"",t,base,mn,nv,ix0,n,r_is,st,r_um,vcount);}
   }}
  memset(&src,0,sizeof(src));src.slot=&contexts[0];src.args=&p;src.stride=ust;memset(&sv,0,sizeof(sv));sv.context=&src;sv.bind_vertices=bind;
  memset(&in,0,sizeof(in));in.commands=cbuf;in.command_bytes=clen;
  if(verbose){uint32_t q=0;while(q<clen){uint32_t op=cbuf[q],n=u16(cbuf+q+2);printf("cmd@%u op %u n %u: %u %u %u %u %u\n",q,op,n,u32(cbuf+q+4),u32(cbuf+q+8),u32(cbuf+q+12),u32(cbuf+q+16),u32(cbuf+q+20));
   q+=4+(op==47?4*n:op==49?12:op==50||op==51?8:op==52||op==59||op==58?12:op==53||op==60?24:op==8?16:op==65?68:op==64?24:op==45?12+u32(cbuf+q+8)+u32(cbuf+q+12):0);}}
  inject=-1;ntok=0;sticky=0;
  if(rnd(4)==0){ /* a busy answer that lasts, from a random DirectX 7 draw token on: the layer gives up after its wait; the failing command must be a DirectX 8 draw, everything before it drawn */
   uint32_t saved_n=nwant,ok=0,j,fail0=vx_d3d_dx8_stat[DX8S_FAIL];inject=rnd(8);sticky=-1;
   memcpy(cbuf+(1<<21),cbuf,clen); /* the same buffer runs twice */
   for(j=0;j<NB;j++)dx8_buf_set(1,0x1000,sh[j],(uintptr_t)&lcl[j]);
   {dx8_ctx save=*x;float tw[16];uint8_t *m0=malloc(gbl[0].size);memcpy(m0,mem[0],gbl[0].size);memcpy(tw,tm[1],64);in.commands=cbuf;in.command_bytes=clen;src.args=&p;src.stride=ust;memset(&sv,0,sizeof(sv));sv.context=&src;sv.bind_vertices=bind;
    rc=dx8_dp2(&contexts[0],&p,&in,&sv,&src,&err);
    if(rc==0x8876021CUL)for(j=0;j<ndcmd;j++)if(dcmd[j]==err){uint32_t k2,bad=0; /* .816: the sources as the failing command had them */
     if(w_set[j]&&(x->ibh!=w_ib[j]||x->ibstride!=w_is[j]))bad=1;
     if(w_um[j]?(!x->s0um||x->s0stride!=w_st[j]):(x->s0um||(w_st[j]&&(x->s0h!=w_s0[j]||x->s0stride!=w_st[j]))))bad|=2;
     for(k2=1;k2<16;k2++)if(x->sh[k2]!=w_sh[j][k2]||x->sst[k2]!=w_sst[j][k2])bad|=4;
     if(bad){printf("iter %d: failed at %u, the context's sources not the command's (%u)\n",iter,err,bad);fails++;}else nundo++;}
    *x=save;memcpy(tm[1],tw,64);memcpy(mem[0],m0,gbl[0].size);free(m0);}
   if(rc==0x8876021CUL){for(j=0;j<ndcmd;j++)if(dcmd[j]==err)ok=1;
    if(!ok){printf("iter %d: busy reported at %u, not a draw command\n",iter,err);fails++;}
    else{uint32_t cut=0;for(j=0;j<ndcmd;j++)if(dcmd[j]==err)cut=wcut[j];
     {uint32_t *wc=malloc((cut+1)*4);memcpy(wc,want,cut*4);cut=clean(wc,cut);ngot=clean(got,ngot);
     /* .810: a busy answer inside a command that lasts past DX8_PART_MS leaves the rest of that one command out by design (E779: given
      * back, its first part would be drawn twice) and the answer then names the next command: everything before the cut-short command
      * drawn, and of it a beginning only (the layer counts the segment failed) */
     uint32_t prev=0;int after=0;for(j=0;j<ndcmd;j++)if(dcmd[j]==err&&j){prev=wcut[j-1];after=1;} /* raw words before the command before the named one */
     {uint32_t *wf=malloc((prev+1)*4),pc;memcpy(wf,want,prev*4);pc=clean(wf,prev);
      if(ngot<cut||memcmp(got,wc,cut*4)){
       int part=vx_d3d_dx8_stat[DX8S_FAIL]>fail0+1&&after&&ngot>=pc&&ngot<cut&&!memcmp(got,wc,ngot*4);
       if(!part){printf("iter %d: before the busy command %u words drawn, %u wanted\n",iter,ngot,cut);fails++;}else nparts++;}
      free(wf);}
     free(wc);}}}
   else if(rc){printf("iter %d: injected run rc %X\n",iter,rc);fails++;}
   ngot=0;ngstate=0;inject=-1;sticky=0;(void)saved_n;}
  ntok=0;if(rnd(3)==0)inject=rnd(12); /* a busy answer once, at a random token: the layer gives the rest again itself; nothing twice, nothing left out */
  memset(&src,0,sizeof(src));src.slot=&contexts[0];src.args=&p;src.stride=ust;memset(&sv,0,sizeof(sv));sv.context=&src;sv.bind_vertices=bind;
  rc=dx8_dp2(&contexts[0],&p,&in,&sv,&src,&err);inject=-1;
  if(!rc){uint32_t k2,bad=0;if(r_ibset&&(x->ibh!=sh[r_ib]||x->ibstride!=r_is))bad=1;for(k2=1;k2<16;k2++)if(x->sh[k2]!=r_sh[k2]||x->sst[k2]!=r_sst[k2])bad|=4; /* .816: the sources at the call's end */
   if(bad){printf("iter %d: the context's sources at the end wrong (%u)\n",iter,bad);fails++;}}
  if(rc){printf("iter %d: rc %X at %u (op %u: %u %u %u %u %u %u) s0um %u st %u\n",iter,rc,err,cbuf[err],u32(cbuf+err+4),u32(cbuf+err+8),u32(cbuf+err+12),u32(cbuf+err+16),u32(cbuf+err+20),u32(cbuf+err+24),x->s0um,x->s0stride);fails++;continue;}
  ngot=clean(got,ngot);nwant=clean(want,nwant);
  if(ngot!=nwant||memcmp(got,want,ngot*4)){uint32_t j=0;while(j<ngot&&j<nwant&&got[j]==want[j])j++;printf("iter %d: %u/%u words, first difference at %u (%X vs %X)\n",iter,ngot,nwant,j,j<ngot?got[j]:0,j<nwant?want[j]:0);fails++;}
  if(ngstate!=nwstate||memcmp(gstate,wstate,ngstate*4)){printf("iter %d: state commands differ (%u/%u)\n",iter,ngstate,nwstate);fails++;}
  if(fails>10)break;
 }
 printf("dx8_host: busy runs that cut a command short (E779) %u; failed calls whose sources were checked %u\n",nparts,nundo);printf("dx8_host: S168 %s: stream changes kept inside a segment %u, binding tokens taken %u;\n","on",vx_d3d_s168[0],s168_tok); /* .900B: S181 deleted */printf("dx8_host: %d iterations, %u failures; segments %u, rebases %u, full flushes %u; gathered draws %u, primitive-by-primitive %u\n",iter,fails,vx_d3d_dx8_stat[DX8S_SEGS],vx_d3d_dx8_stat[DX8S_REBASE],vx_d3d_dx8_stat[DX8S_FLUSHFULL],vx_d3d_dx8_stat[DX8S_GATHER],vx_d3d_dx8_stat[DX8S_DEINDEX]);
 {/* .843 (9b T2): a dead owner's buffers and process mark go, a live one's stay */
  int f0=fails;host_dead_pid=7;
  static uint8_t mem[2][64];static GBL g2[2];static DDRAWI_DDRAWSURFACE_LCL l2[2];int q;for(q=0;q<2;q++){g2[q].fpVidMem=(uintptr_t)mem[q];g2[q].size=64;l2[q].lpGbl=&g2[q];l2[q].ddsCaps.dwCaps=DDSCAPS_EXECUTEBUFFER;}
  if(!dx8_buf_set(7,0x100,5,(uintptr_t)&l2[0])||!dx8_buf_set(1,0x100,6,(uintptr_t)&l2[1]))fails++;
  dx8_buf_dead();if(dx8_find(7,0x100,5)||!dx8_find(1,0x100,6))fails++;
  dx8_pids[3]=7;dx8_ptok[3]=1;dx8_pids[4]=1;dx8_ptok[4]=1;dx8_pid_dead();if(dx8_pids[3]||dx8_pids[4]!=1)fails++;
  dx8_buf_forget(0,0x100,0);dx8_pids[4]=0;dx8_ptok[4]=0;host_dead_pid=0;
  printf("%s dead owners (.843): a gone process's buffer and DirectX 8 mark removed, a live one's kept\n",fails==f0?"ok   ":"WRONG");}
 {/* .843 (REVIEW_841K 4c, 841L B3): a vertex shader passed at an address not on 4 bytes, with a def of 0.9999999 (3F7FFFFE), compiles as the same one aligned */
  static const uint32_t vsd[]={0xFFFE0101UL,0x00000051UL,0xA00F0000UL,0x3F7FFFFEUL,0x3FFFFFFEUL,0x3EFFFFFEUL,0x3F800000UL,0x0002FFFEUL,0x11111111UL,0x22222222UL,0x00000001UL,0xC00F0000UL,0xA0E40000UL,0x0000FFFFUL};
  static uint8_t buf[sizeof(vsd)+8];static const uint32_t decl[]={0x20000000UL,0x40020000UL,0xFFFFFFFFUL}; /* stream 0, v0 float3, end */dx8_vs v1,v2;int f0=fails;
  memcpy(buf+1,vsd,sizeof(vsd));memset(dx8_vp,0,sizeof(dx8_vp));
  dx8_vprog_make(1,11,(const uint8_t*)decl,sizeof(decl),(const uint8_t*)vsd,sizeof(vsd),&v1);dx8_vprog_make(1,13,(const uint8_t*)decl,sizeof(decl),buf+1,sizeof(vsd),&v2);
  if(!v1.vp||!v2.vp)fails++;else if(memcmp(&dx8_vp[v1.vp-1].p,&dx8_vp[v2.vp-1].p,sizeof(dx8_vp[0].p)))fails++;
  {/* .843 (REVIEW_841L2 7d): def values loaded as the shader is set: a constant set after it wins; another shader without that def keeps it */
   static dx8_ctx xc;dx8_vs va,vb;static const uint32_t vsn[]={0xFFFE0101UL,0x00000001UL,0xC00F0000UL,0xA0E40000UL,0x0000FFFFUL};int f1=fails;
   memset(dx8_vp,0,sizeof(dx8_vp));memset(&xc,0,sizeof(xc));
   dx8_vprog_make(1,21,(const uint8_t*)decl,sizeof(decl),(const uint8_t*)vsd,sizeof(vsd),&va);dx8_vprog_make(1,23,(const uint8_t*)decl,sizeof(decl),(const uint8_t*)vsn,sizeof(vsn),&vb);
   if(!dx8_vs_set(1,21,&va,0)||!dx8_vs_set(1,23,&vb,0))fails++;
   dx8_vs_use(&xc,1,21);{uint32_t w0;memcpy(&w0,&xc.vsc[0][0],4);if(w0!=0x3F7FFFFEUL)fails++;}
   xc.vsc[0][0]=0.75f;dx8_vs_use(&xc,1,23);if(xc.vsc[0][0]!=0.75f)fails++;
   (void)dx8_vs_set(1,21,0,1);(void)dx8_vs_set(1,23,0,1);
   printf("%s vertex shader def values (.843, 7d): loaded when the shader is set, a later constant and another shader keep theirs\n",fails==f1?"ok   ":"WRONG");}
  {uint32_t q2,made=0;memset(dx8_vp,0,sizeof(dx8_vp));for(q2=0;q2<DX8_VPROGS;q2++){dx8_vs vv;made+=(uint32_t)dx8_vprog_make(1,101+2*q2,(const uint8_t*)decl,sizeof(decl),(const uint8_t*)vsd,sizeof(vsd),&vv)&&vv.vp?1U:0U;}
   {dx8_vs vv;const int last=dx8_vprog_make(1,101+2*DX8_VPROGS,(const uint8_t*)decl,sizeof(decl),(const uint8_t*)vsd,sizeof(vsd),&vv);
    if(made!=DX8_VPROGS||last){fails++;printf("WRONG the program table (.843, 10d): %u of %u made, the one past it %s\n",made,DX8_VPROGS,last?"accepted (an empty shader)":"refused");}
    else printf("ok    the program table (.843, 10d): %u programs made, the next refused (the command fails)\n",made);}}
  memset(dx8_vp,0,sizeof(dx8_vp));
  printf("%s an unaligned vertex shader with FFFE in a def's data (.843): the same program as aligned (%u, %u; the last refusal %u)\n",fails==f0?"ok   ":"WRONG",v1.vp,v2.vp,vx_d3d_vs_stat[2]);}
 fails+=phase2(iters);fails+=phase3();fails+=phase4();fails+=phase5();fails+=phase7(iters/4+1); /* .829 */
 {uint32_t sg,ds,fr[13],f;double t;f=phase6(iters,&sg,&ds,fr,&t);p6_report(iters,f,sg,ds,fr,t);fails+=f;} /* .816 */
 if(seg_bad||!seg_ends){printf("O1: %u segments marked wrong, %u call ends\n",seg_bad,seg_ends);fails++;}
 return fails!=0;
}
