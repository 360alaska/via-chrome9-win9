/* DX8 DDI: the DirectX 8 DDI (GetDriverInfo2, D3DCAPS8, the DX8 format list, the DX8 DrawPrimitives2 tokens), behind the live switch
 * VXREG DX8 ON / OFF (TEXDBG BC 458000x; the HAL takes it when it is built: DirectDraw's start or a mode change). Off by default.
 *
 * Why: under the DirectX 7 DDI, D3D8.DLL turns every DirectX 8 call into DirectX 7 tokens itself (it copies index buffers into the
 * command buffer and works out a vertex format from each declaration). With the DirectX 8 DDI the runtime hands the driver its vertex and
 * index buffers by handle, and the pixel-shader stage (ps.1.x, a later step) needs this DDI at all.
 *
 * How: a DirectX 8 context's command buffer is translated, command by command, into the DirectX 7 tokens the core already draws, in a
 * scratch buffer, and given to vx_d3d_dp2 in segments. A segment is a run of commands that read one vertex source (stream 0: a vertex
 * buffer by handle, or the call's own user-memory vertices), with one vertex format, from one byte offset. State commands are copied as they
 * are (a SETTRANSFORM's DirectX 8 world types 256-259 renumbered 1, 4-6); draws are rewritten:
 *   DRAWPRIMITIVE (52), DRAWPRIMITIVE2 (59)      -> POINTS (1), LINELIST (15), LINESTRIP (16), TRIANGLELIST (18), STRIP (19), FAN (21)
 *   DRAWINDEXEDPRIMITIVE (53), ..PRIMITIVE2 (60) -> INDEXEDLINELIST2 (27), INDEXEDLINESTRIP (17), INDEXEDTRIANGLELIST2 (26), INDEXEDTRIANGLESTRIP
 *                                                   (20), INDEXEDTRIANGLEFAN (22); indexed points as POINTS runs of one; the indices copied
 *                                                   from the index buffer (rebased when the base vertex or the index range needs it)
 *   CLIPPEDTRIANGLEFAN (58)                      -> TRIANGLEFAN_IMM (23) with its edge flags and its vertices inline
 * The commands that change what a segment's core call reads (SETVERTEXSHADER 47; SETSTREAMSOURCE 49 and SETSTREAMSOURCEUM 50 for stream 0
 * once the segment holds a draw) end a segment (.816: SETINDICES 51 and streams 1-15 do not: dx8_chg_note); so do BUFFERBLT (64,
 * done here between segments), MULTIPLYTRANSFORM (65, sent as a SETTRANSFORM of the product) and DELETEVERTEXSHADER (46). Vertex shaders
 * are fixed-function declarations (VertexShaderVersion 0: Direct3D 8 runs a programmable one itself and sends its transformed vertices):
 * a declaration that is stream 0 in an FVF's own order draws from the stream as it lies; any other (streams 0-15, any order, skips, texture
 * sets left out) has its vertices gathered into FVF vertices (see "gathered vertices" below), as do indices that span more than 65536
 * vertices and fans too long for one token. The texture filter states arrive in DirectX 8's values and are made DirectX 7's (dx8_filter).
 * Pixel shaders: version 0 (handle 0 accepted, any other counted). ADDDIRTYRECT / BOX: nothing
 * to do (textures are sampled where they lie). A busy answer (WASSTILLDRAWING) from the core is taken up here: the rest of the segment is
 * given again (dx8_flush). Any other failure, and a busy that lasts, reports the source command its failing token came from, so the
 * runtime's retry starts at the right DirectX 8 command; everything before it was drawn, and the context's DirectX 8 state (shader,
 * streams, indices) is put back as that command had it (a shader change ends the segment; .816: the stream and index changes inside a
 * segment are noted and undone, dx8_chg_undo), so that command runs again with the state it had.
 *
 * vx_d3d_dx8_stat (VX_D3D_QueryPhases words 561-600; 560 the switch as the HAL was built): see DX8S_* below. Board tool: VXDX8. Host test: tests/dx8_host.c. */
/* .851 (REVIEW_850B 37y; .853: the A/B DX8LOAD won, T851): every token, index and constant read and written as one
 * unaligned word (x86 takes it, as the core does) */
#if defined(__GNUC__)
typedef uint32_t __attribute__((may_alias,aligned(1))) dx8_u32a;
typedef uint16_t __attribute__((may_alias,aligned(1))) dx8_u16a;
#else
typedef uint32_t dx8_u32a;
typedef uint16_t dx8_u16a;
#endif
static uint32_t dx8_u32(const uint8_t *p) {return *(const dx8_u32a*)p;} /* .853 (T851: DX8LOAD won on all three chips; the byte forms deleted) */
static uint32_t dx8_u16(const uint8_t *p) {return *(const dx8_u16a*)p;}
#define u32 dx8_u32
#define u16 dx8_u16
#define DX8_BUFS 8192U /* .810B (review of .810, point 3): 8192, the hand-over's size (.810: 2048; 1024 before); refused past 7/8 full (DX8_BUFS_MAX), so a probe always meets an empty slot */
#define DX8_BUFS_MAX (DX8_BUFS/8U*7U)
#define DX8_SHADERS 256U
#define DX8_SB (256UL*1024UL)
#define DX8_MAP 4096U
#define DX8_GB (512UL*1024UL) /* the gather buffer: vertices put together from their streams, at most 65535 a segment */
#define DX8_ELEMS 15U
#define DX8_STRIDE_MAX 2048U
#include "vx_d3d_vs.inc" /* .829: vertex shaders (vs.1.1), stage 1 */
typedef struct {uint32_t owner,local,handle;uintptr_t lcl;DDRAWI_DDRAWSURFACE_LCL l;DDRAWI_DDRAWSURFACE_GBL g;} dx8_buf; /* E787: l, g: the surface as CreateSurfaceEx showed it (below) */ /* a vertex or index buffer's handle (CreateSurfaceEx); owner 0 free, 0xFFFFFFFF a deleted slot */
typedef struct {uint8_t stream,pad;uint16_t bytes,soff,doff;} dx8_el; /* a vertex element: `bytes` at soff of its stream's vertex go to doff of the FVF vertex */
/* a vertex shader (a fixed-function declaration): the FVF vertex it describes (0: none does) and how that vertex is put together. direct: the
 * declaration is stream 0 in the FVF's own order with nothing skipped, so stream 0 is drawn as it lies; else each vertex is gathered:
 * el[] copied, in a zeroed vertex when the declaration leaves a texture coordinate set out (zero); smask the streams read, sneed[] the bytes
 * of a stream's vertex they reach */
typedef struct {uint32_t ctx,handle,fvf;uint8_t n,direct,zero,pad;uint16_t ostride,smask,sneed[16];dx8_el el[DX8_ELEMS];uint32_t vp;} dx8_vs; /* .829: vp, a programmable shader's slot + 1 (dx8_vp) */
/* mode: 0 nothing drawable, 1 direct (stream 0 as an FVF), 2 gathered (plan) */
typedef struct {uint32_t handle,owner,dx8,fvf,vs,s0h,s0stride,s0um,ibh,ibstride,ps,mode,sh[16],sst[16];dx8_vs plan;uint32_t fraw[8][3],fmask;float vsc[VX_VS_NC][4];uint32_t ps_g,ps_set;} dx8_ctx; /* .861: ps_g the pixel shader records' generation, ps_set the handle, at the last SETPIXELSHADER applied (SPD861; ps is also written while a state block records) */ /* .853 (REVIEW_852A 42b): the filter values as sent into a state block (.830 B6) are kept in the core's block (fraw, fmask): the 8-entry table here dropped the 9th block's */
/* .805: pixel shaders by context and handle, compiled at CREATEPIXELSHADER (vx_d3d_ps.inc). vx_d3d_ps_on: PixelShaderVersion 1.1 is
 * offered (VXREG PS ON, a test switch while the work is in stages: off at boot). vx_d3d_dx8_ps: [0] shaders compiled, [1] shaders kept as
 * not drawable, [2] the last one's reason, [3] shaders set */
static int dx8_in_vram(uint32_t lin,uint32_t off,uint32_t n); /* .823B (vx_d3d_hal.c; the host test's stub keeps the probe) */
#define DX8_PSHADERS 256U /* .861 (REVIEW_860A 62t): 256 (64 shared by every program; past them the shader was not kept and its draws went) */
typedef struct {uint32_t ctx,handle;vx_d3d_ps ps;} dx8_pshader;
static dx8_pshader dx8_pss[DX8_PSHADERS];static uint32_t dx8_psx_ctx[DX8_PSHADERS],dx8_psx_h[DX8_PSHADERS]; /* .862 (REVIEW_861_FRESH 66h): each record's context and handle kept apart too (2 KB), so a lookup reads them and not 256 records of 800 bytes */
static void dx8_ps_clear(uint32_t i) {memset(&dx8_pss[i],0,sizeof(dx8_pss[i]));dx8_psx_ctx[i]=0;dx8_psx_h[i]=0;}
static dx8_pshader *dx8_ps_find(uint32_t ctx,uint32_t h) {uint32_t i;for(i=0;i<DX8_PSHADERS;i++)if(dx8_psx_h[i]==h&&dx8_psx_ctx[i]==ctx)return &dx8_pss[i];return 0;}
#include "vx_spd868.h"
static uint32_t dx8_ps_gen=1; /* .861 (SPD861): bumped by every CREATE / DELETEPIXELSHADER (a record set again may have changed) */
uint32_t vx_d3d_ps_on,vx_d3d_dx8_ps[4],vx_d3d_dx8_ps_full; /* .861 (62t): shaders not kept, the table full (QueryPhases 1098) */
/* .823 (pixel shaders on at boot): the shaders refused at CreatePixelShader by reason (1-10) and, for a version or an instruction not
 * taken, by that token (up to 8 kinds: the instruction's opcode, or FFFF01nn for a version), so a game's or 3DMark's needs can be read
 * back (QueryPhases 723-748, VXREG's pixel shader line) */
uint32_t vx_d3d_ps_why[10],vx_d3d_ps_op[8][2];
/* .826: the shaders the engine cannot draw yet, kept whole (the owner: one game run names exactly what to build): the last 8 different
 * ones (by a hash of their tokens), up to 96 tokens each (longer: cut, the count says so), with the times each was created; read by
 * VX_D3D_QueryShaders (VXREG writes them to VXREG.LOG). In the DLL's shared data, so every program's shaders are seen. */
#define PSLOG_N 8
#define PSLOG_T 96
typedef struct {uint32_t hash,ntok,why,badop,times,tok[PSLOG_T];} ps_logged;
static ps_logged ps_log[PSLOG_N];static uint32_t ps_log_next;
static void ps_keep(const uint32_t *tok,uint32_t ntok,const vx_d3d_ps *p) {
 uint32_t h=2166136261UL,k,n=ntok;ps_logged *e;
 for(k=0;k<ntok;k++)h=(h^tok[k])*16777619UL;
 for(k=0;k<PSLOG_N;k++)if(ps_log[k].times&&ps_log[k].hash==h&&ps_log[k].ntok==ntok){ps_log[k].times++;return;}
 e=&ps_log[ps_log_next%PSLOG_N];ps_log_next++;
 if(n>PSLOG_T)n=PSLOG_T;
 memset(e,0,sizeof(*e));e->hash=h;e->ntok=ntok;e->why=p->why;e->badop=p->badop;e->times=1;memcpy(e->tok,tok,n*4);
}
static void ps_refused(const vx_d3d_ps *p) {uint32_t k;if(p->why>=1&&p->why<=10)vx_d3d_ps_why[p->why-1]++;if(p->why!=1&&p->why!=2)return;
 for(k=0;k<8;k++){if(vx_d3d_ps_op[k][1]&&vx_d3d_ps_op[k][0]==p->badop){vx_d3d_ps_op[k][1]++;return;}if(!vx_d3d_ps_op[k][1]){vx_d3d_ps_op[k][0]=p->badop;vx_d3d_ps_op[k][1]=1;return;}}}
static dx8_buf dx8_bufs[DX8_BUFS];static dx8_vs dx8_vss[DX8_SHADERS];static dx8_ctx dx8_cs[CONTEXTS];
/* .829: the programmable vertex shaders (vs.1.1) by context and handle: the program decoded (vx_d3d_vs.inc) and its declaration (each input
 * register's stream, offset and type; the constants it sets). vx_d3d_vs_on: VertexShaderVersion 1.1 offered (VXREG VS ON / OFF, off at boot
 * until VXDX8 VS passes on the boards). vx_d3d_vs_stat: [0] shaders kept, [1] refused (the program; why in [2]), [3] the table full, [4] draws,
 * [5] vertices shaded, [6] primitives clipped, [7] primitives wholly outside (QueryPhases 750-757) */
#define DX8_VPROGS 256U /* .843 (REVIEW_841K 10d): 256 (64: a 3DMark 2001 scene alone makes dozens, and every program running shares the table) */
typedef struct {uint32_t ctx,handle;vx_vs_prog p;vx_vs_decl d;} dx8_vprog_t;
static dx8_vprog_t dx8_vp[DX8_VPROGS];uint32_t vx_d3d_vs_on,vx_d3d_vs_stat[8];
static uint8_t dx8_sb[DX8_SB];static uint32_t dx8_map[DX8_MAP][2];static uint8_t dx8_gb[DX8_GB];
uint32_t vx_d3d_dx8_on; /* the DirectX 8 DDI advertised by this HAL build (VX_D3D_init) */
uint32_t vx_d3d_dx8_stat[40];
enum {DX8S_CALLS,DX8S_SEGS,DX8S_DRAW,DX8S_DRAWIX,DX8S_DRAW2,DX8S_DRAWIX2,DX8S_CLIPFAN,DX8S_REBASE,DX8S_IX32,DX8S_VSDROP,DX8S_PSDROP,
      DX8S_BUFBLT,DX8S_MULT,DX8S_BUFS,DX8S_BUFFULL,DX8S_BADBUF,DX8S_STREAMN,DX8S_DX7CTX,DX8S_UNKNOWN,DX8S_GDI2,DX8S_CAPS8,DX8S_FMT,
      DX8S_DXVER,DX8S_GDI2NO,DX8S_REC,DX8S_FLUSHFULL,DX8S_SCAN,DX8S_PATCH,DX8S_VSDECL,DX8S_VSFVF,DX8S_LASTVER,DX8S_FAIL,DX8S_PAST,
      DX8S_GATHER,DX8S_GVERTS,DX8S_DEINDEX,DX8S_TSSX,DX8S_VSGATHER,DX8S_FIXUP,DX8S_BUSY};
#define DX8_BUSY 0x8876021CUL /* DDERR_WASSTILLDRAWING */
#define DX8_PART_MS 2000UL /* E779: the longer wait when the busy answer comes inside a source command */
#define DX8_BUSY_MS 250UL /* a full ring empties in milliseconds; past this the answer goes back and the runtime waits */
#ifndef DX8_FIXUP
/* the core's texture filter states, held as they came while the context was not yet known to be a DirectX 8 one */
static uint32_t dx8_filter(uint32_t,uint32_t);
/* .801 (outside review of E792, C4): and those in its state blocks (a block begun before the context was known copies the whole state) */
static void dx8_fix_tss(context_slot *c) {uint32_t s2,k,b;for(s2=0;s2<8;s2++)for(k=16;k<=18;k++){c->core.state.tss[s2][k]=dx8_filter(k,c->core.state.tss[s2][k]);
 for(b=0;b<VX_D3D_BLOCK_POOL;b++)if(vx_d3d_blk_mine(&c->core,b)){vx_d3d_block *e=vx_d3d_blk(b);e->state.tss[s2][k]=dx8_filter(k,e->state.tss[s2][k]);}}} /* .852 (36j): the pool's blocks of this context */
#define DX8_FIXUP(c) dx8_fix_tss(c)
#endif
#ifndef DX8_SET_FILTER
#define DX8_SET_FILTER(c,st,k,v) ((c)->core.state.tss[st][16+(k)]=(v)) /* .810 (C4): a filter state as it was sent */
#endif
#ifndef DX8_REC_SLOT /* .830 (B6): the core's block being recorded (-1: none), its handle, and a filter state put back in a block */
#define DX8_REC_SLOT(c) ((c)->core.recording?(int)(c)->core.recording-1:-1)
#define DX8_BLOCK_HANDLE(c,b) (vx_d3d_blk(b)->handle) /* .852 (36j): b, the pool entry being recorded */
#define DX8_BLOCK_MINE(c,b) vx_d3d_blk_mine(&(c)->core,(uint32_t)(b))
#define DX8_SET_BFILTER(c,b,st,k,v) (vx_d3d_blk(b)->state.tss[st][16+(k)]=(v))
#define DX8_BLOCKS VX_D3D_BLOCK_POOL
#define DX8_BLOCK_RAW(b) (vx_d3d_blk(b)) /* .853 (42b): the block's fraw / fmask */
#endif
static uint32_t dx8_hash(uint32_t local,uint32_t h) {return ((local>>4)^(h*2654435761UL))%DX8_BUFS;}
/* .810 (review of .809, item A: GTA3's flashing): the buffer table was open addressing with tombstones (a forgotten entry stayed in its
 * chain as owner FFFFFFFF), and DestroySurface never forgot a buffer (Direct3D 8 names a buffer to it by another surface object than
 * CreateSurfaceEx was given, and only that pointer was compared). GTA3 makes and frees vertex and index buffers all the time: the table
 * filled, CreateSurfaceEx answered OUTOFMEMORY and those buffers' draws were refused. Now: no tombstones (a forgotten entry's chain is
 * closed up behind it, linear probing's backward shift), DestroySurface forgets a buffer by its DirectDraw local and handle (taken when
 * DestroySurface is called: vx_d3d_hal.c forget_locked), the table refuses new entries past 7/8 full, and its use and peak are counted
 * (QueryPhases 613-614). An entry's copy of the surface (l, g) points into itself: an entry moved has its l.lpGbl set again. */
uint32_t vx_d3d_dx8_buf_peak;
/* .880 (S60): the table's generation: every change to an entry (copied, moved, removed, the table repaired) moves it on, and a draw's
 * cached stream 0 and index buffer (dx8_run_t c_*) are looked up again (0 is never a generation: a run's cache starts empty) */
static uint32_t dx8_buf_g=1;
#define DX8_BUF_CHG() do{if(++dx8_buf_g==0)dx8_buf_g=1;}while(0)
static void dx8_buf_move(dx8_buf *d,const dx8_buf *s) {DX8_BUF_CHG();*d=*s;d->l.lpGbl=&d->g;}
static void dx8_buf_del_at(uint32_t i) { /* the entry at i removed; the entries after it in its chain closed up (backward shift) */
 uint32_t j=i,k;
 DX8_BUF_CHG();
 dx8_bufs[i].owner=0;dx8_bufs[i].lcl=0;vx_d3d_dx8_stat[DX8S_BUFS]--;
 for(;;){j=(j+1)%DX8_BUFS;if(!dx8_bufs[j].owner)break;
  k=dx8_hash(dx8_bufs[j].local,dx8_bufs[j].handle);
  if(i<=j?(i<k&&k<=j):(i<k||k<=j))continue; /* its home lies between the hole and it: it stays */
  dx8_buf_move(&dx8_bufs[i],&dx8_bufs[j]);dx8_bufs[j].owner=0;dx8_bufs[j].lcl=0;i=j;}
}
/* .875 (CRITIQUE_R10_872 R10-64): the table put right after a thread was killed inside an edit (a backward shift cut between its copy and
 * its clear left an entry twice, or a hole inside a chain; an insert cut before its count): every entry whose chain from its home holds an
 * empty slot before it moves up into the first one (repeated until none moves), a second copy of an entry earlier on its chain is dropped,
 * every entry's lpGbl points into itself again, and the count is the entries there are. Only at a takeover (cb_gone_clean, a dead holder) */
static void dx8_buf_repair(void) {uint32_t i,k,n=0,moved,pass;
 DX8_BUF_CHG();
 for(pass=0;pass<8;pass++){moved=0;
  for(i=0;i<DX8_BUFS;i++){dx8_buf *b=&dx8_bufs[i];uint32_t h,dup=0,hole=DX8_BUFS;if(!b->owner)continue;
   for(h=dx8_hash(b->local,b->handle),k=0;h!=i&&k<DX8_BUFS;h=(h+1)%DX8_BUFS,k++){const dx8_buf *e=&dx8_bufs[h];
    if(!e->owner){if(hole==DX8_BUFS)hole=h;}
    else if(e->owner==b->owner&&e->local==b->local&&e->handle==b->handle&&e->g.fpVidMem==b->g.fpVidMem){dup=1;break;}}
   if(dup){b->owner=0;b->lcl=0;moved++;continue;}
   if(hole!=DX8_BUFS){dx8_buf_move(&dx8_bufs[hole],b);b->owner=0;b->lcl=0;moved++;}}
  if(!moved)break;}
 for(i=0;i<DX8_BUFS;i++)if(dx8_bufs[i].owner){dx8_bufs[i].l.lpGbl=&dx8_bufs[i].g;n++;}
 vx_d3d_dx8_stat[DX8S_BUFS]=n;}
/* the slot of (owner, local, handle), or 0 */
static dx8_buf *dx8_find(uint32_t owner,uint32_t local,uint32_t h) {
 uint32_t i=dx8_hash(local,h),k;
 for(k=0;k<DX8_BUFS;k++,i=(i+1)%DX8_BUFS){dx8_buf *b=&dx8_bufs[i];if(!b->owner)return 0;if(b->owner==owner&&b->local==local&&b->handle==h)return b;}
 return 0;
}
/* lcl 0: forget the handle. Returns 0 when the table is full. */
/* E787 (board, E786 on the VX855: with the interface on every stream was refused; the surface kept from CreateSurfaceEx read, at draw
 * time, memory address 00000004 and a size of 82C71EC4, its caps still an execute buffer's): the structures Direct3D 8 passes to
 * CreateSurfaceEx for a buffer are only good during that call (their memory is used again afterwards; E785 read through what lay there
 * and never came back). The driver keeps its own copy of the local and global parts, taken in the call: the address, the size and the
 * caps are read from the copy. A buffer the runtime moves is announced by another CreateSurfaceEx with the same handle. */
static void dx8_buf_copy(dx8_buf *b,uintptr_t lcl) {const DDRAWI_DDRAWSURFACE_LCL *s=(const DDRAWI_DDRAWSURFACE_LCL*)lcl;DX8_BUF_CHG();b->lcl=lcl;b->l=*s;memset(&b->g,0,sizeof(b->g));memcpy(&b->g,s->lpGbl,offsetof(DDRAWI_DDRAWSURFACE_GBL,ddpfSurface));b->l.lpGbl=&b->g;} /* .873 (U21): a buffer's global part without the pixel format DirectDraw may not have allocated (nothing here reads it) */
uint32_t vx_d3d_dx8_buf_kept; /* .851 (37a): a destroy that named another copy of the buffer (QueryPhases 943) */
static void dx8_ctx_gone(uint32_t handle); /* .880 (R10-136): dx8_of calls it (defined below) */
static void dx8_buf_dead(void);
static int dx8_buf_set(uint32_t owner,uint32_t local,uint32_t h,uintptr_t lcl) {
 dx8_buf *b=dx8_find(owner,local,h);uint32_t i,k;
 if(b){if(lcl)dx8_buf_copy(b,lcl);else dx8_buf_del_at((uint32_t)(b-dx8_bufs));return 1;}
 if(!lcl)return 1;
 if(vx_d3d_dx8_stat[DX8S_BUFS]>=DX8_BUFS_MAX)dx8_buf_dead(); /* .851 (REVIEW_850B 37u): dead processes' entries first */
 if(vx_d3d_dx8_stat[DX8S_BUFS]>=DX8_BUFS_MAX){vx_d3d_dx8_stat[DX8S_BUFFULL]++;return 0;}
 for(i=dx8_hash(local,h),k=0;k<DX8_BUFS;k++,i=(i+1)%DX8_BUFS){b=&dx8_bufs[i];
  if(!b->owner){b->local=local;b->handle=h;dx8_buf_copy(b,lcl);InterlockedExchange((LONG*)&b->owner,(LONG)owner);vx_d3d_dx8_stat[DX8S_BUFS]++; /* .900L (R18_900K G03 B1): the record filled first, its owner (which makes it live) set last: a thread killed in between leaves a free slot, not a live entry with the last occupant's surface */
   if(vx_d3d_dx8_stat[DX8S_BUFS]>vx_d3d_dx8_buf_peak)vx_d3d_dx8_buf_peak=vx_d3d_dx8_stat[DX8S_BUFS];return 1;}}
 vx_d3d_dx8_stat[DX8S_BUFFULL]++;return 0;
}
/* .810: a buffer destroyed (DestroySurface): forgotten by its DirectDraw local and handle, whatever process calls (DDHELP destroys a dead
 * program's surfaces). 1: one was. */
static int dx8_buf_del_lh(uint32_t local,uint32_t h,uint32_t mem) { /* .851 (REVIEW_850B 37a): mem, the destroyed buffer's memory (0 unknown): a record holding other memory is a newer copy's, kept */
 uint32_t i=dx8_hash(local,h),k;
 for(k=0;k<DX8_BUFS;k++,i=(i+1)%DX8_BUFS){dx8_buf *b=&dx8_bufs[i];if(!b->owner)return 0;if(b->local==local&&b->handle==h){if(mem&&(uint32_t)b->g.fpVidMem!=mem){vx_d3d_dx8_buf_kept++;continue;} /* .872 (CRITIQUE_R10_869 R10-14): on along the chain (a dead process's record of the same local and handle may be further on) */dx8_buf_del_at(i);return 1;}}
 return 0;
}
/* a buffer's surface by handle: the driver's copy of it (0: not one) */
static DDRAWI_DDRAWSURFACE_LCL *dx8_buf_get(const context_slot *c,uint32_t h) {
 dx8_buf *b=h?dx8_find(c->owner,c->local,h):0;DDRAWI_DDRAWSURFACE_LCL *s;
 if(!b||!b->lcl)return 0;s=(DDRAWI_DDRAWSURFACE_LCL*)&b->l; /* E787: the driver's copy */
 if(!(s->ddsCaps.dwCaps&DDSCAPS_EXECUTEBUFFER)||!s->lpGbl->fpVidMem){vx_d3d_dx8_stat[DX8S_BADBUF]++;return 0;}
 return s;
}
/* by surface, by DirectDraw local, or by process (the others 0), or (dead 1) every entry of a process that is gone; a context's shaders go
 * when its slot holds the next context (dx8_of). .810: each match removed with its chain closed up; the slot is looked at again, as an
 * entry after it may have moved into it. */
static void dx8_buf_sweep(uintptr_t lcl,uint32_t local,uint32_t owner,int dead) {
 uint32_t i=0,n=0;
 while(i<DX8_BUFS&&n<DX8_BUFS*2U){dx8_buf *b=&dx8_bufs[i];n++;
  if(b->owner&&((dead&&!owner_alive(b->owner))||(!dead&&((lcl&&b->lcl==lcl)||(local&&b->local==local)||(owner&&b->owner==owner))))){dx8_buf_del_at(i);continue;}
  i++;}
}
static void dx8_buf_forget(uintptr_t lcl,uint32_t local,uint32_t owner) {dx8_buf_sweep(lcl,local,owner,0);}
static void dx8_buf_dead(void) {dx8_buf_sweep(0,0,0,1);}
/* this context's DirectX 8 state, started again when the slot holds another context */
/* .889 (S143, live A/B): c - contexts is a byte difference divided by sizeof(context_slot) (4180 on the board): Watcom makes it CDQ and IDIV,
 * 40 cycles or more on the C7, in every dx8_of (38 call sites, several a draw). The difference is an exact multiple of the size, so the
 * quotient is the difference's odd part times the odd part's inverse modulo 2^32 (Newton's x(2 - m x), five steps from x = m: 3, 6, 12, 24,
 * 48 bits right), all folded at compile time. The same slot number. */
#define DX8_SZ ((uint32_t)sizeof(context_slot))
#define DX8_TZ ((DX8_SZ&1U)?0U:(DX8_SZ&2U)?1U:(DX8_SZ&4U)?2U:(DX8_SZ&8U)?3U:4U)
#define DX8_M (DX8_SZ>>DX8_TZ)
#define DX8_I1(x) ((uint32_t)((x)*(2U-DX8_M*(x))))
#define DX8_INV DX8_I1(DX8_I1(DX8_I1(DX8_I1(DX8_I1(DX8_M)))))
typedef char dx8_sz_odd[(DX8_M&1U)&&(uint32_t)(DX8_M*DX8_INV)==1U?1:-1]; /* the odd part is odd (at most 4 low zero bits) and its inverse right */
static dx8_ctx *dx8_of(const context_slot *c) {
 dx8_ctx *x=&dx8_cs[(uint32_t)(((uint32_t)((const char*)c-(const char*)contexts)>>DX8_TZ)*DX8_INV)]; /* .893: S143 won (T890, VX855: HW +0.30%, nine rows faster): hard-coded */
 if(x->handle!=c->handle||x->owner!=c->owner){if(x->handle)dx8_ctx_gone(x->handle); /* .880 (R10-136): the old handle's pixel shaders too (dx8_ctx_gone frees all three; a process that died without its context destroyed left pixel shader slots taken in the shared table) */
  memset(x,0,sizeof(*x));x->handle=c->handle;x->owner=c->owner;}
 return x;
}
/* A DirectX 8 fixed-function vertex shader declaration as the FVF vertex it describes and the plan that puts that vertex together.
 * Declaration tokens: bits 29-31 the token type (0 NOP, 1 STREAM, 2 STREAMDATA, 3 TESSELLATOR, 4 CONSTMEM, 5 EXT, 7 END); STREAM bits 0-3
 * the stream (bit 28: the tessellator's); STREAMDATA bit 28 a skip of bits 16-19 DWORDs, else bits 16-19 the type (0-3 FLOAT1-4, 4 D3DCOLOR,
 * 5 UBYTE4, 6 SHORT2, 7 SHORT4) and bits 0-4 the register (0 position, 1 blend weights, 2 blend indices, 3 normal, 4 point size, 5 diffuse,
 * 6 specular, 7-14 texture coordinates 0-7; 15, 16 the tweening pair, not offered). The fixed-function types: position and normal FLOAT3,
 * weights FLOAT1-4, indices UBYTE4 or D3DCOLOR, point size FLOAT1, the colours D3DCOLOR, texture coordinates FLOAT1-4. An FVF lays these
 * out in register order with no gaps and texture sets counted from 0: a declaration that is exactly that, in stream 0, is drawn from the
 * stream as it lies (direct); any other order, skips, other streams and texture sets left out (given as zeros, two floats) are gathered.
 * Returns 0 when no FVF vertex describes the declaration (o->fvf 0). */
static int dx8_decl_parse(const uint8_t *d,uint32_t bytes,dx8_vs *o) {
 static const uint8_t size[8]={4,8,12,16,4,4,4,8};
 uint32_t k,n=bytes/4,stream=0,soff[16],have=0,last=0xFFFFFFFFUL,direct=1,dt_of[15],st_of[15],so_of[15],reg,ntex=0,w=0,betas,doff=0,fvf=0;
 if(bytes&3)return 0; /* .900L (R18_900K G03 B3): whole tokens only; and the END token required (below) */
 memset(soff,0,sizeof(soff));o->fvf=0;o->n=0;o->direct=0;o->zero=0;o->ostride=0;o->smask=0;o->vp=0; /* .851 (REVIEW_850B 37s): no program slot unless one is given (a stack value was stored) */memset(o->sneed,0,sizeof(o->sneed));
 for(k=0;k<n;k++){uint32_t t=u32(d+k*4),ty=t>>29,dt;
  if(t==0xFFFFFFFFUL)break;
  if(ty==0)continue;
  if(ty==1){if(t&0x10000000UL)return 0;stream=t&15;if(stream)direct=0;continue;} /* the tessellator's stream: not offered */
  if(ty==4){k+=((t>>25)&15)*4;if(k>=n)return 0;continue;} /* constants: a programmable shader's, not the vertices'. .830: a block past the end is a cut declaration (refused, as vx_vs_decl_parse does) */
  if(ty==5){k+=(t>>24)&31;if(k>=n)return 0;continue;}
  if(ty!=2)return 0;                                    /* the tessellator */
  if(t&0x10000000UL){soff[stream]+=((t>>16)&15)*4;direct=0;continue;}
  reg=t&31;dt=(t>>16)&15;
  if(reg>14||dt>7||(have&(1UL<<reg)))return 0;
  if(reg==0||reg==3){if(dt!=2)return 0;}
  else if(reg==1){if(dt>3)return 0;}
  else if(reg==2){if(dt!=5&&dt!=4)return 0;}
  else if(reg==4){if(dt!=0)return 0;}
  else if(reg==5||reg==6){if(dt!=4)return 0;}
  else if(dt>3)return 0;
  if(last!=0xFFFFFFFFUL&&reg<=last)direct=0;last=reg;
  have|=1UL<<reg;dt_of[reg]=dt;st_of[reg]=stream;so_of[reg]=soff[stream];soff[stream]+=size[dt];
  if(soff[stream]>DX8_STRIDE_MAX)return 0;}
 if(k>=n)return 0; /* .900L (G03 B3): no END token: a cut declaration */
 if(!(have&1))return 0;
 for(reg=7;reg<=14;reg++)if(have&(1UL<<reg))ntex=reg-6;
 for(reg=7;reg<7+ntex;reg++)if(!(have&(1UL<<reg))){direct=0;o->zero=1;}
 w=(have&2)?dt_of[1]+1:0;betas=w+((have&4)?1:0);
 if(betas>5)return 0;
 fvf=betas?(4UL+2UL*betas):2UL; /* XYZ, XYZB1-5: the core passes the betas over, four bytes each (no vertex blending is offered) */
 #define DX8_EL(R,B) do{if(have&(1UL<<(R))){dx8_el *e=&o->el[o->n++];e->stream=(uint8_t)st_of[R];e->pad=0;e->bytes=(uint16_t)(B);e->soff=(uint16_t)so_of[R];e->doff=(uint16_t)doff;\
   o->smask|=(uint16_t)(1U<<st_of[R]);if(so_of[R]+(B)>o->sneed[st_of[R]])o->sneed[st_of[R]]=(uint16_t)(so_of[R]+(B));}doff+=(B);}while(0)
 DX8_EL(0,12);
 if(have&2)DX8_EL(1,w*4);
 if(have&4)DX8_EL(2,4);
 if(have&8){fvf|=0x10;DX8_EL(3,12);}
 if(have&16){fvf|=0x20;DX8_EL(4,4);}
 if(have&32){fvf|=0x40;DX8_EL(5,4);}
 if(have&64){fvf|=0x80;DX8_EL(6,4);}
 for(reg=7;reg<7+ntex;reg++){static const uint8_t code[4]={3,0,1,2};
  if(have&(1UL<<reg)){fvf|=(uint32_t)code[dt_of[reg]]<<(16+2*(reg-7));DX8_EL(reg,size[dt_of[reg]]);}else doff+=8;}
 #undef DX8_EL
 o->fvf=fvf|ntex<<8;o->ostride=(uint16_t)doff;o->direct=(uint8_t)direct;
 return 1;
}
static const dx8_vs *dx8_vs_find(uint32_t ctx,uint32_t h) {uint32_t i;for(i=0;i<DX8_SHADERS;i++)if(dx8_vss[i].ctx==ctx&&dx8_vss[i].handle==h)return &dx8_vss[i];return 0;}
static int dx8_vs_set(uint32_t ctx,uint32_t h,const dx8_vs *v,int del) { /* E776 (outside audit of E768, #3): 0 when the table is full (it returned as if stored: the handle then bound to nothing and every draw after it was skipped) */
 uint32_t i,fr=DX8_SHADERS;for(i=0;i<DX8_SHADERS;i++){if(dx8_vss[i].ctx==ctx&&dx8_vss[i].handle==h){fr=i;break;}if(!dx8_vss[i].ctx&&fr==DX8_SHADERS)fr=i;}
 if(fr==DX8_SHADERS)return del?1:0;
 if(del){if(dx8_vss[fr].ctx==ctx&&dx8_vss[fr].handle==h)memset(&dx8_vss[fr],0,sizeof(dx8_vss[fr]));return 1;}
 dx8_vss[fr]=*v;dx8_vss[fr].ctx=ctx;dx8_vss[fr].handle=h;return 1;
}
/* E776 (#3): a context's declarations given up when it is destroyed (they stayed until its slot was taken by another context) */
static void dx8_ctx_gone(uint32_t handle) {uint32_t i;if(!handle)return;for(i=0;i<DX8_VPROGS;i++)if(dx8_vp[i].ctx==handle)dx8_vp[i].ctx=0; /* .829 */for(i=0;i<DX8_PSHADERS;i++)if(dx8_psx_ctx[i]==handle)dx8_ps_clear(i); /* .805; .862 (66h) */for(i=0;i<DX8_SHADERS;i++)if(dx8_vss[i].ctx==handle)memset(&dx8_vss[i],0,sizeof(dx8_vss[i]));}
/* .829: a programmable shader kept: its declaration (vx_vs_decl_parse) and program (vx_vs_compile) in a slot of dx8_vp, the plan pointing at
 * it (v->vp). A declaration the shader runs cannot read, a program it cannot run or the table full: the plan is kept with vp 0 (its draws
 * left out, as before .829), counted in vx_d3d_vs_stat. */
/* .843 (REVIEW_841K 7b): a pixel shader constant held to -1..1 where it is stored (SETPIXELSHADERCONST and a shader's def), as ps.1.x
 * has them (MaxPixelShaderValue 1.0); a NaN is 0. The engine does not clamp a constant (the fixed-function programs load 2 and 4) */
static void dx8_psk_put(uint32_t *d,const uint8_t *src) {int k;for(k=0;k<4;k++){float x;memcpy(&x,src+4*k,4);if(!(x==x))x=0.0f;else if(x>1.0f)x=1.0f;else if(x<-1.0f)x=-1.0f;memcpy(d+k,&x,4);}}
static uint32_t dx8_vtok[4096];
static void dx8_vprog_free(uint32_t ctx,uint32_t h) {uint32_t i;for(i=0;i<DX8_VPROGS;i++)if(dx8_vp[i].ctx==ctx&&dx8_vp[i].handle==h)dx8_vp[i].ctx=0;} /* .830 (6h) */
static int dx8_vprog_make(uint32_t ctx,uint32_t h,const uint8_t *decl,uint32_t ds,const uint8_t *code,uint32_t cs,dx8_vs *v) { /* .843 (10d): 0 when the table is full (the command fails, as a full dx8_vs_set does), else 1 */
 uint32_t i,fr=DX8_VPROGS;dx8_vprog_t *e;
 memset(v,0,sizeof(*v));
 for(i=0;i<DX8_VPROGS;i++){if(dx8_vp[i].ctx==ctx&&dx8_vp[i].handle==h){fr=i;break;}if(!dx8_vp[i].ctx&&fr==DX8_VPROGS)fr=i;}
 if(fr==DX8_VPROGS){vx_d3d_vs_stat[3]++;return 0;}
 e=&dx8_vp[fr];memset(e,0,sizeof(*e));
 if(cs&3){vx_d3d_vs_stat[1]++;vx_d3d_vs_stat[2]=6;return 1;}
 {const uint32_t *tk=(const uint32_t*)code;uint32_t nt=cs/4; /* .830 (6n): read in place when aligned (as CREATEPIXELSHADER does); else copied, the comment blocks left out (a large debug comment no longer refuses the program) */
  uint32_t *heap=0;
  /* .843 (REVIEW_841K 4c, 841L B3): unaligned, every token copied as it is and the compiler passes the comments over at instruction
   * boundaries (the copy dropped any word after the first whose low half is FFFE as a comment: a def's 0.9999999 is 3F7FFFFE, and the skip
   * ate the program); a program longer than the 4,096 static words gets a heap copy (never refused for its comments' length) */
  if((uintptr_t)code&3){uint32_t *dst=dx8_vtok;
   if(nt>4096U){heap=(uint32_t*)HeapAlloc(GetProcessHeap(),0,nt*4U);if(!heap){vx_d3d_vs_stat[3]++;return 0;}dst=heap;} /* .875 (CRITIQUE_R10_872 R10-63): no memory for the copy: the create fails (it was accepted with an empty declaration: the shader's geometry vanished) */
   memcpy(dst,code,nt*4U);tk=dst;}
  if(!vx_vs_decl_parse(decl,ds,&e->d)){if(heap)HeapFree(GetProcessHeap(),0,heap);vx_d3d_vs_stat[1]++;vx_d3d_vs_stat[2]=7;return 1;}
  if(!vx_vs_compile(tk,nt,&e->p)){if(heap)HeapFree(GetProcessHeap(),0,heap);vx_d3d_vs_stat[1]++;vx_d3d_vs_stat[2]=e->p.why;return 1;}
  if(heap)HeapFree(GetProcessHeap(),0,heap);}
 e->ctx=ctx;e->handle=h;vx_d3d_vs_stat[0]++;
 v->vp=fr+1;v->smask=e->d.smask;for(i=0;i<16;i++)v->sneed[i]=e->d.sneed[i];
 return 1;
}
/* the context's vertex shader made current: an FVF code (even), or a declaration's handle (odd) */
static void dx8_vs_use(dx8_ctx *x,uint32_t ctx,uint32_t h) {
 x->vs=h;x->fvf=0;x->mode=0;
 if(!(h&1)){x->fvf=h;x->mode=h?1:0;return;}
 {const dx8_vs *v=dx8_vs_find(ctx,h);
  if(v&&v->vp&&v->vp<=DX8_VPROGS&&dx8_vp[v->vp-1].ctx==ctx&&dx8_vp[v->vp-1].handle==h){const vx_vs_decl *d=&dx8_vp[v->vp-1].d;uint32_t k; /* .830: the slot still this handle's */ /* .829: a programmable shader: its declaration's constants are loaded as it is set */
   x->mode=3;x->plan=*v;for(k=0;k<d->nconst;k++)memcpy(x->vsc[d->creg[k]],d->cval[k],16);
   /* .843 (REVIEW_841L2 7d, settled): the program's def values loaded as the shader is set, as Direct3D 8 does (and the pixel path,
    * SETPIXELSHADER): a constant set after it wins, and a register the next shader does not define keeps its value. .829-.842 laid them
    * over the constants at every draw, so SetVertexShaderConstant after the shader never reached a defined register */
   {const vx_vs_prog *pg=&dx8_vp[v->vp-1].p;for(k=0;k<pg->ndef;k++)if(pg->defreg[k]<VX_VS_NC)memcpy(x->vsc[pg->defreg[k]],pg->def[k],16);}
   return;}
  if(v&&v->fvf){x->fvf=v->fvf;x->mode=v->direct?1:2;x->plan=*v;}}
}
/* The length of a DirectX 7 state command the runtime sends a DirectX 8 driver (the core's own reading), or 0xFFFFFFFF when not one of them */
static uint32_t dx8_dx7_len(uint32_t op,uint32_t n,const uint8_t *p,uint32_t room) {
 uint32_t j,len=0;
 switch(op){
  case 8:case 25:case 41:case 29:case 32:case 40:case 43:return n*8;
  case 28:return n*16;
  case 39:case 30:return n*12;
  case 42:return 16+n*16;
  case 33:case 36:return n*68;
  case 35:return n*4;
  case 44:return n*20;
  case 38:return n*36;
  case 34:for(j=0;j<n;j++){if(len>room||room-len<8)return 0xFFFFFFFEUL;len+=u32(p+len+4)==2?112:8;}return len;
  case 31:for(j=0;j<n;j++){if(len>room||room-len<8)return 0xFFFFFFFEUL;len+=8+(uint32_t)u16(p+len+6)*4;}return len;
 }
 return 0xFFFFFFFFUL;
}
/* .801: a context not known to be a DirectX 7 one (C1); one known to be a DirectX 8 one (I1) */
static int dx8_is(const context_slot *c) {return (dx8_of(c)->dx8&0xFF)==1;}
static int dx8_unmarked(const context_slot *c) {return !(dx8_of(c)->dx8&0xFF);} /* .847 (8a): neither DirectX 8's nor DirectX 7's yet */
/* .801 (outside review of E792, C1-C4): processes that asked GetDriverInfo2 for the DirectX version: only Direct3D 8 and later ask, so a
 * context of such a process is a DirectX 8 one at its first call that holds no DirectX 7 draw (it was only known at its first DirectX 8
 * command: its calls before that, state and transforms, went through as DirectX 7 ones, the world matrix dropped) */
static uint32_t dx8_pids[16],dx8_pidn;static LONG dx8_ptok[16];static volatile DWORD dx8_ptick[16]; /* .900L (R18_900K G03 B6): when each entry was last reserved (below) */ /* by ID and token: an ID is given again to a later process */
static int dx8_pid_dead(void);
static void dx8_pid_mark(void) {uint32_t pid=GetCurrentProcessId(),i,pass;LONG tok=VX_D3D_proc_token();for(i=0;i<16;i++)if(dx8_pids[i]==pid){dx8_ptok[i]=tok;return;}
 /* .851 (REVIEW_850B 37m): a free slot claimed by a CAS on its process field (two processes starting at once took one slot); a dead process's
  * slots freed first when none is free; none: left unmarked (dx8_pidn counts those, .843) */
 /* .875 (CRITIQUE_R10_872 R10-43): reserved (0x7FFFFFFF), the token written, then the PID published (a reader paired the new PID with the
  * old token) */
 for(pass=0;pass<2;pass++){for(i=0;i<16;i++)if(!dx8_pids[i]&&(dx8_ptick[i]=GetTickCount(),vx_cas((volatile LONG*)&dx8_pids[i],0x7FFFFFFFL,0)==0)){dx8_ptok[i]=tok;InterlockedExchange((volatile LONG*)&dx8_pids[i],(LONG)pid);return;}if(!pass)dx8_pid_dead();}
 dx8_pidn++;}
static void dx8_pid_clear(uint32_t pid) {uint32_t i;for(i=0;i<16;i++)if(pid&&dx8_pids[i]==pid&&!(rc_keep&&dx8_ptok[i]==rc_keep)&&(dx8_ptick[i]=GetTickCount(),1)&&(uint32_t)vx_cas((volatile LONG*)&dx8_pids[i],0x7FFFFFFEL,(LONG)pid)==pid){ /* .851 (review): a late reclaim keeps its own process's mark; .872 (R10-17): reserved first */dx8_ptok[i]=0;dx8_pids[i]=0;}} /* .861 (REVIEW_860A 62v): the token first, then the PID (a reader matching the PID never sees the old token on a freed entry) */ /* .801B (review): the mark goes with its process */
static int dx8_pid_dead(void) {uint32_t i;int n=0;for(i=0;i<16;i++){const uint32_t o=dx8_pids[i];
  /* .900L (R18_900K G03 B6): an entry left reserved (0x7FFFFFFF / 0x7FFFFFFE) by a thread killed between its two steps: taken back once its
   * reservation is 2 s old (the steps are two instructions apart; each reserver writes the time just before its CAS) */
  if((o==0x7FFFFFFEUL||o==0x7FFFFFFFUL)&&GetTickCount()-dx8_ptick[i]>2000UL&&(uint32_t)vx_cas((volatile LONG*)&dx8_pids[i],0,(LONG)o)==o){dx8_ptok[i]=0;n++;continue;}
  if(o&&o!=0x7FFFFFFEUL&&o!=0x7FFFFFFFUL&&!owner_alive(o)&&(dx8_ptick[i]=GetTickCount(),1)&&(uint32_t)vx_cas((volatile LONG*)&dx8_pids[i],0x7FFFFFFEL,(LONG)o)==o){dx8_ptok[i]=0;dx8_pids[i]=0;n++;}}return n;} /* .900A (R10-417): how many it took back */ /* .861 (62v); .872 (CRITIQUE_R10_869 R10-17):
 * the dead entry reserved by a CAS before it is cleared (a second clearer wiped a slot a new process had just taken) */
static int dx8_pid_is(uint32_t pid) {uint32_t i;if(pid!=GetCurrentProcessId())return 0;for(i=0;i<16;i++)if(dx8_pids[i]==pid)return dx8_ptok[i]==VX_D3D_proc_token();return 0;}
static int dx8_is_draw7(uint32_t op) {return op==1||op==2||op==3||(op>=15&&op<=24)||op==26||op==27;}
/* Whether this call is a DirectX 8 context's: decided once per context, at the first DirectX 8 token (a DX8 context sends SETVERTEXSHADER
 * and SETSTREAMSOURCE before any draw) or the first DirectX 7 draw (a DirectX 7 runtime's context: D3DIM700 talks to this driver too) */
/* .801B (review of .801): a context taken as a DirectX 8 one by its process's mark alone (0x800) is still watched: its first DirectX 8
 * token confirms it, a DirectX 7 draw before any makes it a DirectX 7 context (a process that uses both runtimes, or one given the ID
 * of an ended Direct3D 8 program: its draws were refused for good). A call that goes through before the context is known sets 0x400 on
 * every way out (the filter fix-up), also when it holds a command this scan cannot measure. */
static int dx8_context(dx8_ctx *x,const uint8_t *cmd,uint32_t bytes) {
 uint32_t pos=0;
 if((x->dx8&0xFF)&&!(x->dx8&0x800))return (x->dx8&0xFF)==1;
 vx_d3d_dx8_stat[DX8S_SCAN]++;
 while(bytes-pos>=4){uint32_t op=cmd[pos],n=u16(cmd+pos+2),len;
  if(op>=45&&op<=67){x->dx8=(x->dx8&~0x8FFUL)|1;x->fmask=0;return 1;} /* .853 (42b): a block's raw filter values stay with it: they are read only if a guess is undone, and are the values sent */
  if(dx8_is_draw7(op)){x->dx8=(x->dx8&0x800)?(2|0x1000):2;vx_d3d_dx8_stat[DX8S_DX7CTX]++;return 0;} /* .810 (C4): 0x1000 the guess undone (dx8_unguess) */
  len=dx8_dx7_len(op,n,cmd+pos+4,bytes-pos-4);if(len>=0xFFFFFFFEUL||len>bytes-pos-4)break;
  if(op==36&&n&&len>=4){uint32_t j2;for(j2=0;j2<n&&j2*68+4<=len;j2++){uint32_t ty=u32(cmd+pos+4+j2*68);if(ty>=256&&ty<=259){x->dx8=(x->dx8&~0x8FFUL)|1;x->fmask=0;return 1;}}} /* .801 (C3): a world matrix by DirectX 8's number; .810 (review of .809, D7): in any entry of the token, not the first alone */
  pos+=4+len;}
 if(x->dx8&0x800)return 1;
 if(dx8_pid_is(x->owner)){x->dx8=(x->dx8&~0xFFUL)|1|0x800;return 1;} /* .801: no DirectX 7 draw in the call, and its process is a Direct3D 8 one */
 x->dx8|=0x400; /* .801: a call went through before the context was known: its filter values are DirectX 8's still (the fix-up below) */
 return 0;
}
/* ---- the translation of one call ---- */
/* .816 (board, .814 pursuit with software vertex processing: 3.1 segments a call, 1.4 times the engine packets): a source command that
 * changes nothing the open segment's core call reads no longer ends the segment. The index buffer (SETINDICES) and streams 1-15 are read
 * only here, while a draw is translated (its indices are copied into the token, gathered vertices into the gather buffer), and stream 0
 * only for the segment's draws: a stream 0 change with no draw in the segment yet is taken in it too (its state commands then go with the
 * draws after it, under the same vertex format). Only the retry needs the old rule (a failing command runs again with the state it had):
 * each such change is noted (its command, the value before it), and a call that fails puts back the values the failing command had
 * (dx8_chg_undo). A vertex shader change still ends the segment (the core takes one vertex format a call), as a stream 0 change does
 * once the segment holds a draw. what: 0 the index buffer (a handle, b stride), 1-15 that stream (a, b), 16 stream 0 (a, b, c s0um). */
#define DX8_CHG 32U
typedef struct {uint32_t off,what,a,b,c;} dx8_chg;
static dx8_chg dx8_chgs[DX8_CHG]; /* one call at a time (the callback lock), as rec_keep: outside the call's own block, which is cleared each call */
typedef struct {
 context_slot *c;dx8_ctx *x;const vx_ddi_dp2 *p;dp2_source *src;vx_d3d_services *sv;const uint8_t *cmd;
 uint32_t used,nmap,draws,seg_off,seg_need,seg_set,src_cmd,seg_mk; /* .872 (CRITIQUE_R10_869 R10-9): seg_mk, an indexed draw of this segment may have
  * written 0xFFFF as out of range: the segment must not then grow past 65,535 vertices (vertex 65535 would be real) */
 uint32_t drop_ok,drop_src; /* E779B: the source command whose rest is being left out (its later segments are not sent, and not waited for) */
 uint32_t done_ok,done_src; /* E779: the source command of the last token the core took in an earlier segment of this call */
 uint32_t kind,gn,g_fvf,g_stride,seq,um_vs; /* kind: the segment's vertices: 1 stream 0 as it lies, 2 the gather buffer (gn vertices of g_fvf, g_stride); seq: segments sent; um_vs: the call's user-memory vertex size */
 uint32_t tpl;                              /* .809 (O1): bit 0 a segment of this call reached the core, bit 1 this layer changed what a template is built from since (the pixel shader, its constants) */
 uint32_t nchg;                             /* .816: the source changes noted in dx8_chgs (dx8_chg_note) */
 uint32_t stq;                              /* .830 (6a): seq + 1 when a state command was queued in the open segment (dx8_copy), for the vertex shader draws */
 uintptr_t rd_mem;uint32_t rd_lo,rd_hi;     /* .851 (REVIEW_850B 37w): a system-memory buffer's bytes rd_lo..rd_hi found readable in this call (dx8_flush tests each buffer once, not each segment) */
 uint32_t c_s0g,c_s0h,c_s0av,c_ibg,c_ibh,c_ibav;DDRAWI_DDRAWSURFACE_LCL *c_ib,*c_s0; /* .900L (S239): c_s0, stream 0's surface with c_s0av */ /* .880 (S60): stream 0's bytes and the index buffer as last looked up, at table generation c_s0g / c_ibg (0: none) */
 uint32_t nrb;                              /* .900A (S168, live A/B): stream-0 bindings ended inside the open segment (dx8_rbq[0 .. nrb-1]; token k switches to dx8_rbq[k]) */
 dx8_vs p1;                                 /* stream 0 as a one-element plan (dx8_plan1, which clears it first); .880 (S65): last, outside the cleared part */
} dx8_run_t;
/* the segment's vertex source as a DrawPrimitives2 argument block, for bind_vertices */
/* .814B/.815: why each segment with tokens in it was sent (QueryPhases 697-708): 1 a vertex shader set, 2 stream 0 changed, 3 another
 * stream changed, 4 stream 0 to user memory, 5 the index buffer changed (.816: 3 and 5, and 2 and 4 in a segment without a draw, only
 * when the change notes are full, dx8_chg_note), 6 a draw's vertices out of the segment's 16-bit reach, 7 the
 * segment's kind of vertices changed, 8 the scratch buffer full, 9 the call's end, 10 the gather buffer full, 11 a shader or other token
 * that needs the draws before it sent, 12 a refused token (the draws before it sent) */
uint32_t vx_d3d_dx8_fr[13];
uint32_t vx_d3d_s60[2]; /* .880 (S60): stream 0, index buffer lookups taken from the run's cache */
#define DX8_FR_NOTE(r,w) ((r)->used?(void)vx_d3d_dx8_fr[w]++:(void)0)
extern volatile uint32_t vx_d3d_rs_epoch; /* .885 (S114): shader changes ended a parked template; .891: renamed; S144 turns these bumps off (a shader change sets no render state) */
extern uint32_t vx_d3d_ftprof; /* .885 (S116): a monitor is profiling */
static uint32_t dx8_flush(dx8_run_t *r,uint32_t *err_src);
#define DX8_FLUSH1(r,e) (DX8_FR_NOTE((r),1),dx8_flush((r),(e)))
#define DX8_FLUSH2(r,e) (DX8_FR_NOTE((r),2),dx8_flush((r),(e)))
#define DX8_FLUSH3(r,e) (DX8_FR_NOTE((r),3),dx8_flush((r),(e)))
#define DX8_FLUSH4(r,e) (DX8_FR_NOTE((r),4),dx8_flush((r),(e)))
#define DX8_FLUSH5(r,e) (DX8_FR_NOTE((r),5),dx8_flush((r),(e)))
#define DX8_FLUSH6(r,e) (DX8_FR_NOTE((r),6),dx8_flush((r),(e)))
#define DX8_FLUSH7(r,e) (DX8_FR_NOTE((r),7),dx8_flush((r),(e)))
#define DX8_FLUSH8(r,e) (DX8_FR_NOTE((r),8),dx8_flush((r),(e)))
#define DX8_FLUSH9(r,e) (DX8_FR_NOTE((r),9),dx8_flush((r),(e)))
#define DX8_FLUSH10(r,e) (DX8_FR_NOTE((r),10),dx8_flush((r),(e)))
#define DX8_FLUSH11(r,e) (DX8_FR_NOTE((r),11),dx8_flush((r),(e)))
#define DX8_FLUSH12(r,e) (DX8_FR_NOTE((r),12),dx8_flush((r),(e)))
/* .816: the value `what` had before the command at r->src_cmd changes it, noted (the segment sent first when the notes are full: `why`
 * the flush reason counted). 0, or the failed flush's answer. */
/* .851 (REVIEW_850B 37h): the vertex shader constants a command overwrites while the open segment holds draws, noted (the old 16 bytes)
 * and put back by dx8_chg_undo with the streams: a failed send makes the runtime send the buffer again from the failing command, and the
 * earlier draws were shaded again with the later constants. Kept until the segment is sent; when the notes are full the segment is sent
 * first. Only with vertex shaders offered (vx_d3d_vs_on) */
#define DX8_VSK 128
static struct {uint32_t off,reg;float v[4];} dx8_vsk[DX8_VSK];static uint32_t dx8_nvsk;
static uint32_t dx8_vsk_note(dx8_run_t *r,uint32_t reg,uint32_t n,uint32_t *err_src) { /* before registers reg .. reg + n - 1 are written */
 uint32_t k;extern uint32_t vx_d3d_vs_on;if(!vx_d3d_vs_on||!r->used)return 0;
 if(dx8_nvsk+n>DX8_VSK){uint32_t rc=DX8_FLUSH11(r,err_src);if(rc)return rc;dx8_nvsk=0;}
 for(k=0;k<n&&dx8_nvsk<DX8_VSK;k++){dx8_vsk[dx8_nvsk].off=r->src_cmd;dx8_vsk[dx8_nvsk].reg=reg+k;memcpy(dx8_vsk[dx8_nvsk].v,r->x->vsc[reg+k],16);dx8_nvsk++;}
 return 0;
}
static uint32_t dx8_chg_note(dx8_run_t *r,uint32_t what,uint32_t why,uint32_t *err_src) {
 dx8_chg *e;const dx8_ctx *x=r->x;
 if(r->nchg==DX8_CHG){uint32_t rc=why==5?DX8_FLUSH5(r,err_src):why==3?DX8_FLUSH3(r,err_src):why==4?DX8_FLUSH4(r,err_src):DX8_FLUSH2(r,err_src);if(rc)return rc;r->nchg=0;} /* sent (or nothing open): every command noted is done */
 e=&dx8_chgs[r->nchg++];e->off=r->src_cmd;e->what=what;e->c=0;
 if(!what){e->a=x->ibh;e->b=x->ibstride;}else if(what<16){e->a=x->sh[what];e->b=x->sst[what];}else{e->a=x->s0h;e->b=x->s0stride;e->c=x->s0um;}
 return 0;
}
/* .816: a call that fails at the command at s: every change noted at s or after it undone, newest first, so the context holds what that
 * command ran with (the runtime sends it again, and the commands after it) */
static void dx8_chg_undo(dx8_run_t *r,uint32_t s) {
 dx8_ctx *x=r->x;uint32_t k=r->nchg;
 while(k--){const dx8_chg *e=&dx8_chgs[k];if(e->off<s)break;
  if(!e->what){x->ibh=e->a;x->ibstride=e->b;}else if(e->what<16){x->sh[e->what]=e->a;x->sst[e->what]=e->b;}else{x->s0h=e->a;x->s0stride=e->b;x->s0um=e->c;}}
 r->nchg=0;
 {uint32_t q=dx8_nvsk;while(q--){if(dx8_vsk[q].off<s)break;memcpy(x->vsc[dx8_vsk[q].reg],dx8_vsk[q].v,16);}dx8_nvsk=0;} /* .851 (37h): the constants too, newest first */
}
/* .885 (S98): x / pv (1, 2, 3) and x / per (2, 4, 6) by shifts and DIV3_869 (exact: floor(floor(x / 2) / 3) = floor(x / 6)) */
#define DX8_DIVPV(x,pv) ((pv)==1?(x):(pv)==2?(x)>>1:DIV3_869(x)) /* .885 (S98; T887 noise, kept: .888) */
#define DX8_DIVPER(x,per) ((per)==2?(x)>>1:(per)==4?(x)>>2:DIV3_869((x)>>1))
/* .900A (SPEED_MW_899 S168, live A/B): T899's Morrowind sent 196,274 segments for 4,085 calls (48 a call), 174,878 of them ended by a
 * stream 0 change: each a pass in and out of the core. With S168 a stream 0 change inside a segment that holds draws (the same stride, the
 * stream read as it lies, not user memory) no longer ends it: the binding before it is finished here (dx8_vb_q, its memory tried as at a
 * flush) and kept in dx8_rbq, and a private token (VX_D3D_OP_VBASE, the binding's number) goes into the segment where the change came. The
 * core, meeting the token, asks dx8_vbase for that binding and binds it at its next draw, as a new call would; held packets, the T&L
 * set-up and the template stay, as for draws from one buffer. The change is noted (dx8_chg_note) so a failure puts the stream back for the
 * runtime's retry; a busy answer's resend starts from the binding in force at its token (dx8_bind_at). Up to DX8_NRB bindings a segment,
 * then it ends as before. vx_d3d_s168: [0] changes taken in a segment, [1] tokens the core took (QueryPhases 1158-1159) */
#define DX8_NRB 16U
static vx_ddi_dp2 dx8_rbq[DX8_NRB];static uint32_t dx8_rbo[DX8_NRB];static dx8_run_t *dx8_rbr; /* one call at a time (the callback lock) */
uint32_t vx_d3d_s168[3]; /* .900L: [2] segments sent in part, their last binding unreadable (G03 B9) */
extern uint32_t (*vx_d3d_vbase_fn)(uint32_t); /* vx_d3d_core.c: set only while dx8_flush's own core calls run */
static uint32_t dx8_vbase(uint32_t k) {dx8_run_t *r=dx8_rbr;if(!r||!k||k>r->nrb)return VX_D3D_INVALID;r->src->args=&dx8_rbq[k];vx_d3d_s168[1]++;return 0;}
/* the binding in force at byte `at` of the segment (a resend from there) */
static void dx8_bind_at(dx8_run_t *r,uint32_t at) {uint32_t k=0,j;for(j=1;j<=r->nrb;j++)if(dx8_rbo[j]<at)k=j;r->src->args=&dx8_rbq[k];}
/* .900A (S168): stream 0's part of a segment's argument block (q: the call's, its vertex type set): the buffer, the offset, the vertices the
 * draws read, the memory tried; 0, or VX_D3D_INVALID (the caller names the segment's first source command). From dx8_flush's own lines,
 * now also used for a binding that a stream change ends inside the segment (dx8_rebind) */
static uint32_t dx8_vb_q(dx8_run_t *r,vx_ddi_dp2 *q,uint32_t st) {
 const int need_vb=r->draws&&r->seg_set; /* .877: SPD875 hard-coded */ /* .875 (S50, SPD875): a segment whose draws placed no vertex (CLIPPEDTRIANGLEFAN's,
   * copied inline when the token was made) reads nothing from the stream: no lookup, no probe */
  DDRAWI_DDRAWSURFACE_LCL *s=0;uint32_t s_av=0xFFFFFFFFUL;
  /* .900L (S239, R18_900K G03 S5; fixed on .900M: T900L +0.16% VXC_SW, +0.06% VXM_SW): the surface dx8_s0_avail looked up at this table
   * generation (S60's cache) taken with its size: no second hash probe and size a segment */
  if(need_vb){if(r->c_s0&&r->c_s0g==dx8_buf_g&&r->c_s0h==r->x->s0h){s=r->c_s0;s_av=r->c_s0av;vx_d3d_s60[0]++;}else s=dx8_buf_get(r->c,r->x->s0h);}
  if(need_vb&&!s)return VX_D3D_INVALID; /* .851 (REVIEW_850B 37i): the caller names the segment's first source command */
  q->lpDDVertex=s;q->dwFlags&=~1UL;q->dwVertexOffset=r->seg_off;
  /* E786 (board, E785: the first DirectX 8 draw stopped at the T&L's first read of the stream's memory): the stream's memory is tried
   * before the core reads it; memory that cannot be read refuses the segment (counted as a bad buffer) */
  if(s){extern volatile uint32_t vx_d3d_bd[16],vx_d3d_bc[24];const uint32_t by=s_av!=0xFFFFFFFFUL?s_av:surface_bytes(s);uint32_t n=by>r->seg_off?by-r->seg_off:0;if(st&&(uint64_t)r->seg_need*st>n)r->seg_need=n/st; /* .868 (SPD868, hard-coded .870): need > n/st exactly when need*st > n */ /* .810 (review of .809, second pass #28): the vertices the core is told of are the whole ones inside the buffer; a draw past its end reads its missing vertices as missing (the core leaves those primitives out), not past the buffer */if(r->seg_need&&st)n=r->seg_need*st; /* .870 (SPD870, CRITIQUE_R9_868 S1): always true after the clamp above (need*st > n gave need = n/st) */ /* .809 (P02, outside review of E792): only the vertices the segment's draws read are tried; .852 (REVIEW_850C 40g): all of them (a 64 KB cap left the rest untested; the once-a-call memo makes it cheap) */
   vx_d3d_bd[8]=(uint32_t)(uintptr_t)s;vx_d3d_bd[9]=r->x->s0h;vx_d3d_bd[10]=(uint32_t)s->lpGbl->fpVidMem;vx_d3d_bd[11]=s->ddsCaps.dwCaps;vx_d3d_bd[12]=by;vx_d3d_bd[13]=r->seg_off;vx_d3d_bd[14]=n;vx_d3d_bd[15]=0;
   vx_d3d_bc[2]=80;
   /* .823B (outside review of 818B, S7): a buffer wholly inside video memory (the frame buffer's linear mapping, in every process's shared
    * arena, as dx8 surface_bytes measured it) is readable: IsBadReadPtr's probe of each page is left for system-memory buffers */
   if(!n||(!dx8_in_vram(s->lpGbl->fpVidMem,r->seg_off,n)&&!(r->rd_mem==(uintptr_t)s->lpGbl->fpVidMem&&r->seg_off>=r->rd_lo&&r->seg_off+n<=r->rd_hi)&&IsBadReadPtr((const uint8_t*)s->lpGbl->fpVidMem+r->seg_off,n))){vx_d3d_bd[15]=2;vx_d3d_bc[2]=82;vx_d3d_dx8_stat[DX8S_BADBUF]++;return VX_D3D_INVALID;}
   vx_d3d_bd[15]=1;vx_d3d_bc[2]=81;r->rd_mem=(uintptr_t)s->lpGbl->fpVidMem;r->rd_lo=r->seg_off;r->rd_hi=r->seg_off+n;}
 q->dwVertexLength=r->seg_need;return 0;
}
static uint32_t dx8_flush(dx8_run_t *r,uint32_t *err_src) {
 vx_ddi_dp2 q;vx_d3d_input in;uint32_t rc,err=0,k,st=r->x->s0stride,at0=0,cut_src=0;int cut=0;
 if(!r->used)return 0; /* .816: the notes stay (after a failed flush, out_flush's flush comes here: dx8_chg_undo still needs them) */
 q=*r->p;q.dwVertexType=r->x->fvf;
 if(r->kind==2){q.dwFlags|=1UL;q.lpVertices=dx8_gb;q.dwVertexOffset=0;q.dwVertexType=r->g_fvf;st=r->g_stride;}
 else if(r->x->s0um){if(r->seg_off>0xFFFFFFFFUL-(uint32_t)r->p->dwVertexOffset){*err_src=r->nmap?dx8_map[0][1]:r->src_cmd;r->used=0;r->nmap=0;return VX_D3D_INVALID;} /* (.900A: no S168 bindings in a user-memory segment: a change to user memory ends the segment first) */ /* .873 (CRITIQUE_R10_869_U2 R10-20): the offset plus the segment's start wrapped to a small offset bind_vertices would pass */
  q.dwVertexOffset=r->p->dwVertexOffset+r->seg_off;
  /* the user-memory vertices the runtime says it passed (dwVertexLength of its vertex size) bound the segment: a draw's claimed range past them is read as missing vertices */
  if(r->p->dwVertexLength&&r->x->s0stride){uint32_t vs=r->um_vs?r->um_vs:r->x->s0stride, /* .810 (C13): no divide by a stride of 0 */have=DX8_MFIT(r->p->dwVertexLength,vs)?r->p->dwVertexLength*vs:0, /* .873 (R10-21): a count whose bytes overflow is no vertices, not unbounded */use=have>r->seg_off?(have-r->seg_off)/r->x->s0stride:0;
   if(r->seg_need>use)r->seg_need=use;}
  else if(r->seg_need&&r->x->s0stride){ /* .900L (R18_900K G03 B8): no length given (unbounded, dx8_s0_avail): the bytes the segment's draws read
   * are tried first, as a stream buffer's are (dx8_vb_q): memory that cannot be read refuses the segment, not a read past the caller's */
   const uint64_t nb=(uint64_t)r->seg_need*st;
   if(!r->p->lpVertices||(uintptr_t)r->p->lpVertices>UINTPTR_MAX-(uintptr_t)q.dwVertexOffset||nb>0x7FFFFFFFUL||IsBadReadPtr((const uint8_t*)r->p->lpVertices+q.dwVertexOffset,(uint32_t)nb)){*err_src=r->nmap?dx8_map[0][1]:r->src_cmd;vx_d3d_dx8_stat[DX8S_BADBUF]++;r->used=0;r->nmap=0;r->nrb=0;return VX_D3D_INVALID;}}}
 else if(dx8_vb_q(r,&q,st)){
  /* .900L (R18_900K G03 B9): with S168 bindings, an unreadable last binding fails only its own part: the segment up to the token that
   * switched to it (its bindings each read when they ended, dx8_rebind) is sent with the binding before, and the failure is answered at
   * the command of that token (dx8_chg_undo puts back only the changes from it on) */
  if(r->nrb){const uint32_t at=dx8_rbo[r->nrb];uint32_t m;cut_src=r->nmap?dx8_map[0][1]:r->src_cmd;for(m=0;m<r->nmap&&dx8_map[m][0]<=at;m++)cut_src=dx8_map[m][1];
   while(r->nmap&&dx8_map[r->nmap-1][0]>=at)r->nmap--;
   r->used=at;r->nrb--;q=dx8_rbq[r->nrb];cut=1;vx_d3d_s168[2]++;}
  else{*err_src=r->nmap?dx8_map[0][1]:r->src_cmd;r->used=0;r->nmap=0;r->nrb=0;return VX_D3D_INVALID;}}
 q.dwVertexLength=r->kind==2?r->gn:r->seg_need;
 r->src->args=&q;r->src->stride=st;
 if(r->nrb){dx8_rbq[r->nrb]=q;dx8_rbr=r;vx_d3d_vbase_fn=dx8_vbase;} /* .900A (S168): the last binding; the first is bound below */
 in.vertices=0;in.vertex_bytes=0;in.vertex_count=0; /* .885 (S98; T887 noise, kept: .888): the three fields the lines below do not set (as S90 in dp2_impl) */
 in.commands=dx8_sb;in.command_bytes=r->used;in.flags=q.dwFlags;in.render_states=(uint32_t*)q.lpdwRStates;in.render_state_count=256;
 in.fvf=q.dwVertexType;in.vertex_stride=st;
 /* E779B: a later segment of a command whose rest is being left out (below): its tokens of that command are passed over without a call
  * or a wait (a draw of thousands of tokens would otherwise wait once a segment) */
 if(r->drop_ok&&r->nmap&&dx8_map[0][1]==r->drop_src){for(k=1;k<r->nmap;k++)if(dx8_map[k][1]!=r->drop_src)break;
  at0=k<r->nmap?dx8_map[k][0]:r->used;in.commands=dx8_sb+at0;in.command_bytes=r->used-at0;}
 /* a segment without a draw binds nothing: bind_vertices is called only for a draw */
 if(r->nrb)dx8_bind_at(r,at0); /* .900A (S168) */
 if(in.command_bytes){vx_d3d_seg_keep=2UL|((r->tpl&3UL)==1UL?1UL:0UL);rc=vx_d3d_dp2(&r->c->core,&in,r->sv,&err);r->tpl=1;}else rc=0;vx_d3d_dx8_stat[DX8S_SEGS]++; /* .809 (O1): the template kept from the segment before */
 /* Busy: the rest of the segment is given again from the token that was not taken, here, as the runtime does with its own DirectX 7
  * tokens. Given back to the runtime, the busy answer names a DirectX 8 command, and one drawn in several tokens would be drawn again
  * from its first. After DX8_BUSY_MS the answer does go back (the command named, what came before it drawn). */
 /* E779 (outside audit of E768, #2): when the busy answer comes in the middle of a source command (tokens of it already taken, in this
  * segment or the one before), it is not given back: the runtime would send the whole command again and its first part would be
  * drawn twice (65,534 of 65,536 points drawn, then all 65,536 again). The wait goes on to DX8_PART_MS; still busy then, the rest of
  * that one command in this segment is left out (counted as a failed segment, as a held packet that stays busy is dropped) and the
  * commands after it are sent. A busy answer at a command's first token goes back as before. */
 if(rc!=DX8_BUSY)err+=at0;
 if(rc==DX8_BUSY){uint32_t t0=GetTickCount(),at=at0,lim=DX8_BUSY_MS;
  while(rc==DX8_BUSY&&err<in.command_bytes){
   if(GetTickCount()-t0<lim){at+=err;in.commands=dx8_sb+at;in.command_bytes=r->used-at;err=0;if(r->nrb)dx8_bind_at(r,at); /* .900A (S168) */
    rc=vx_d3d_dp2(&r->c->core,&in,r->sv,&err);vx_d3d_dx8_stat[DX8S_BUSY]++;continue;}
   {const uint32_t pos=at+err;uint32_t s=r->nmap?dx8_map[0][1]:r->src_cmd,ks=0,o2=0xFFFFFFFFUL;
    for(k=0;k<r->nmap&&dx8_map[k][0]<=pos;k++){s=dx8_map[k][1];ks=k;}
    if(!r->nmap||!(dx8_map[ks][0]<pos||(ks==0&&r->done_ok&&r->done_src==s)))break; /* at a command's first token: the answer goes back */
    if(lim==DX8_BUSY_MS){lim=DX8_PART_MS;continue;}
    for(k=ks+1;k<r->nmap;k++)if(dx8_map[k][1]!=s){o2=dx8_map[k][0];break;}
    vx_d3d_dx8_stat[DX8S_FAIL]++;r->drop_ok=1;r->drop_src=s;
    if(o2==0xFFFFFFFFUL||o2>=r->used){rc=0;err=0;at=r->used;break;} /* nothing after it in this segment */
    at=o2;err=0;in.commands=dx8_sb+at;in.command_bytes=r->used-at;t0=GetTickCount();lim=DX8_BUSY_MS;if(r->nrb)dx8_bind_at(r,at); /* .900A (S168) */
    rc=vx_d3d_dp2(&r->c->core,&in,r->sv,&err);vx_d3d_dx8_stat[DX8S_BUSY]++;}}
  err+=at;}
 if(!rc&&r->nmap){r->done_ok=1;r->done_src=dx8_map[r->nmap-1][1];}
 r->src->args=r->p;r->src->stride=r->um_vs; /* E775 (HAL-6): the caller's stride back after a segment's own */
 vx_d3d_vbase_fn=0;dx8_rbr=0; /* .900A (S168) */
 if(rc){uint32_t s=r->nmap?dx8_map[0][1]:r->src_cmd;for(k=0;k<r->nmap&&dx8_map[k][0]<=err;k++)s=dx8_map[k][1];*err_src=s;vx_d3d_dx8_stat[DX8S_FAIL]++;}
 else if(cut){rc=VX_D3D_INVALID;*err_src=cut_src;vx_d3d_dx8_stat[DX8S_FAIL]++;} /* .900L (G03 B9): the part sent, the last binding's refused */
 /* .810 (host, dx8_host seed 4): the segment's offset goes with it (seg_off was left): a next segment that places no vertex (a
  * CLIPPEDTRIANGLEFAN alone carries its vertices inline) was bound at the last one's offset, past the end of a smaller stream set since,
  * and refused as a bad buffer: the clipped triangle and the call's rest were lost */
 r->used=0;r->nmap=0;r->draws=0;r->seg_need=0;r->seg_set=0;r->seg_off=0;r->seg_mk=0;r->gn=0;r->seq++;r->nrb=0; /* .900A (S168) */
 if(!rc){r->nchg=0;dx8_nvsk=0;} /* .851 (37h): the constant notes with them; .816: the segment's commands done: its changes stay (a failure keeps them for dx8_chg_undo) */
 return rc;
}
/* room for a token of `bytes` in the scratch buffer (the segment sent when full); its source command recorded */
static uint8_t *dx8_room(dx8_run_t *r,uint32_t bytes,uint32_t *rc,uint32_t *err_src) {
 uint8_t *o;
 if(bytes>DX8_SB){*rc=VX_D3D_INVALID;*err_src=r->src_cmd;return 0;}
 if(DX8_SB-r->used<bytes||r->nmap==DX8_MAP){uint32_t keep_off=r->seg_off,keep_set=r->seg_set,keep_need,keep_mk=r->seg_mk;vx_d3d_dx8_stat[DX8S_FLUSHFULL]++;
  keep_need=r->seg_need;*rc=DX8_FLUSH8(r,err_src);if(*rc)return 0;r->seg_off=keep_off;r->seg_set=keep_set;r->seg_need=keep_need;r->seg_mk=keep_mk;} /* the same source: the offset and the vertices the token placed stay; .875 (CRITIQUE_R10_872 R10-36): its mark too */
 if(!r->nmap||dx8_map[r->nmap-1][1]!=r->src_cmd){dx8_map[r->nmap][0]=r->used;dx8_map[r->nmap][1]=r->src_cmd;r->nmap++;}
 o=dx8_sb+r->used;r->used+=bytes;return o;
}
static void dx8_w16(uint8_t *o,uint32_t v) {*(dx8_u16a*)o=(uint16_t)v;}
static void dx8_w32(uint8_t *o,uint32_t v) {*(dx8_u32a*)o=v;}
static void dx8_hdr(uint8_t *o,uint32_t op,uint32_t n) {*(dx8_u32a*)o=(op&0xFFUL)|(n&0xFFFFUL)<<16;}
/* .900A (S168): a stream 0 change taken inside the open segment, which holds draws: the binding so far finished into dx8_rbq and the token
 * that switches to the next one written. 1 taken; 0 not (no room, a binding that cannot be read): the caller ends the segment as before,
 * and the flush reports what it finds. The stream change itself is the caller's (noted first) */
static int dx8_rebind(dx8_run_t *r) {
 vx_ddi_dp2 q;uint8_t *o;uint32_t rc=0,e=0;
 if(r->nrb+1>=DX8_NRB||DX8_SB-r->used<8||r->nmap>=DX8_MAP)return 0;
 q=*r->p;q.dwVertexType=r->x->fvf;
 {const uint32_t bb=vx_d3d_dx8_stat[DX8S_BADBUF];if(dx8_vb_q(r,&q,r->x->s0stride)){vx_d3d_dx8_stat[DX8S_BADBUF]=bb;return 0;}} /* the flush that follows counts it */
 o=dx8_room(r,8,&rc,&e);if(!o)return 0; /* (room checked above: no flush here) */
 dx8_rbq[r->nrb++]=q;dx8_rbo[r->nrb]=r->used-8;
 dx8_hdr(o,VX_D3D_OP_VBASE,1);dx8_w32(o+4,r->nrb);
 r->seg_set=r->seg_off=r->seg_need=r->seg_mk=0;vx_d3d_s168[0]++;
 return 1;
}
/* Make the vertex at byte `boff` of stream 0, with `span` vertices from it, addressable from the segment by a 16-bit start: the start
 * relative to the segment's offset, or a new segment (the current one sent) whose offset is boff. Returns the start, or -1 (with *rc). */
static long dx8_place(dx8_run_t *r,uint32_t boff,uint32_t span,int lim,uint32_t *rc,uint32_t *err_src) {
 /* lim: every vertex of the span must be 16-bit addressable too (indexed points: each a POINTS run's start) */
 const uint32_t st=r->x->s0stride;
 /* .861 (SPD861, REVIEW_860A speed 1, an outside review HAL speed 2): the segment's own vertices with one divide (none at its offset); the same
  * answer as the test below, which made up to four */
 if(r->seg_set&&boff>=r->seg_off){const uint32_t d=boff-r->seg_off,v=d?d/st:0;if(v*st==d&&v<=65535UL&&(!lim||v+span<=65535UL)&&(!r->seg_mk||v+span<=65535UL)){ /* .872 (R10-9): a marked segment kept within 65,535 */ /* .870 (CRITIQUE_R9_868 R9-17): the highest index below 0xFFFF, the out-of-range value */if(v+span>r->seg_need)r->seg_need=v+span;return (long)v;}}
 /* .816: sent only when a draw of the segment placed vertices (seg_set): draws before it that placed none (CLIPPEDTRIANGLEFAN carries its
  * vertices inline) read nothing at the segment's offset, which this draw now sets (a clipped polygon before the first placed draw of a
  * segment ended the segment) */
 if(r->draws&&r->seg_set){vx_d3d_dx8_stat[DX8S_REBASE]++;*rc=DX8_FLUSH6(r,err_src);if(*rc)return -1;}
 r->seg_set=1;r->seg_need=0;r->seg_mk=0; /* .900I (CRITIQUE_R18B R10-454): a new offset starts its own need and mark (a segment flushed by dx8_room
                                         * with draws 0 kept the old ones here: dx8_vb_q bound too long a range, and the old mark forced rebases) */
 {uint32_t v=boff?boff/st:0; /* .868 (SPD868, hard-coded .870; CRITIQUE_R8_866 SPEED): one divide (none at offset 0): the remainder from the quotient */
  r->seg_off=boff-v*st;if(v>65535UL||(lim&&v+span>65535UL)){r->seg_off=boff;v=0;}
  if(v+span>r->seg_need)r->seg_need=v+span;return (long)v;}
}
/* the bytes of stream 0 there are (user memory: as the call says, or unbounded when it says nothing) */
static uint32_t dx8_s0_avail(dx8_run_t *r) {
 if(!r->x->s0stride)return 0; /* .810 (review of .809, C13): stream 0 with stride 0: nothing measured (every caller refuses the draw) */
 if(r->x->s0um){uint32_t vs=r->um_vs?r->um_vs:r->x->s0stride;if(!r->p->dwVertexLength)return 0xFFFFFFFFUL;return DX8_MFIT(r->p->dwVertexLength,vs)?r->p->dwVertexLength*vs:0;} /* .873 (R10-21): 0xFFFFFFFF only for "length not given" */
 if(r->c_s0g==dx8_buf_g&&r->c_s0h==r->x->s0h){vx_d3d_s60[0]++;return r->c_s0av;}
 {DDRAWI_DDRAWSURFACE_LCL *s=dx8_buf_get(r->c,r->x->s0h);const uint32_t av=s?surface_bytes(s):0;
  if(s){r->c_s0g=dx8_buf_g;r->c_s0h=r->x->s0h;r->c_s0av=av;r->c_s0=s;}
  return av;}
}
/* ---- gathered vertices ----
 * A draw the stream cannot be drawn from as it lies (a declaration over several streams, in another order or with skips; indices that span
 * more than 65536 vertices; a fan too long for one token) has its vertices copied, element by element, into the gather buffer as the FVF
 * vertices the core draws; the segment is then bound as user-memory vertices. Indexed draws: the range the indices claim, gathered once a
 * segment and drawn with the indices made relative to it, or, when the range is wide against the indices (or does not fit), each
 * primitive's own vertices (lists, no indices). A vertex outside a stream is a missing vertex: its primitives are left out, as the core
 * leaves them out. */
typedef struct {const uint8_t *p;uint32_t bytes,stride;} dx8_sv;
/* the segment made of this kind (the one before sent when it holds draws of the other kind, or of another vertex) */
static uint32_t dx8_kind(dx8_run_t *r,uint32_t kind,const dx8_vs *d,uint32_t *err_src) {
 if(r->kind==kind&&(kind!=2||(r->g_fvf==d->fvf&&r->g_stride==d->ostride)))return 0;
 if(r->draws){uint32_t rc=DX8_FLUSH7(r,err_src);if(rc)return rc;}
 r->kind=kind;r->gn=0;r->seg_set=0;r->seg_off=0;r->seg_need=0;r->seg_mk=0;
 if(kind==2){r->g_fvf=d->fvf;r->g_stride=d->ostride;}
 return 0;
}
/* room for a token of `bytes` without sending the segment later (dx8_room after this does not flush) */
static uint32_t dx8_need(dx8_run_t *r,uint32_t bytes,uint32_t *err_src) {
 if(bytes>DX8_SB){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 if(DX8_SB-r->used<bytes||r->nmap+1>=DX8_MAP){vx_d3d_dx8_stat[DX8S_FLUSHFULL]++;return DX8_FLUSH8(r,err_src);}
 return 0;
}
/* nv vertex slots in the gather buffer (the segment sent first when they do not fit): the first slot, or -1 */
static long dx8_groom(dx8_run_t *r,uint32_t nv,uint32_t *rc,uint32_t *err_src) {
 uint32_t cap=DX8_GB/r->g_stride;long v;
 if(cap>65535UL)cap=65535UL;
 if(nv>cap){*rc=VX_D3D_INVALID;*err_src=r->src_cmd;return -1;}
 if(cap-r->gn<nv){*rc=DX8_FLUSH10(r,err_src);if(*rc)return -1;}
 v=(long)r->gn;r->gn+=nv;return v;
}
/* the plan's streams as this draw reads them; *nvert the vertices every one of them holds. 0: a stream is not there */
static int dx8_streams(dx8_run_t *r,const dx8_vs *d,dx8_sv *sv,uint32_t *nvert) {
 uint32_t k,nv=0xFFFFFFFFUL;
 for(k=0;k<16;k++){uint32_t st,by,have;const uint8_t *p;
  if(!(d->smask&(1U<<k)))continue;
  /* .888 (CRITIQUE_R15C_888 R10-307): with user memory bound (SETSTREAMSOURCEUM) the runtime reads stream 0 alone: another stream the
   * declaration names is not resolved (a stale or freed buffer handle refused the draw or cut its count); its elements read as zeros
   * (stride 0 into a zeroed block: a declaration's missing element) */
  if(k&&r->x->s0um){static const uint8_t zero_el[DX8_STRIDE_MAX+64];sv[k].p=zero_el;sv[k].bytes=DX8_STRIDE_MAX;sv[k].stride=0;continue;}
  if(k==0&&r->x->s0um){uint32_t vs=r->um_vs?r->um_vs:r->x->s0stride;
   if(!vs||!(r->p->dwFlags&1)||!r->p->lpVertices)return 0; /* .810 (C13): no divide by 0 below */
   if((uintptr_t)r->p->lpVertices>UINTPTR_MAX-(uintptr_t)r->p->dwVertexOffset)return 0; /* .843 (REVIEW_841K 10b 7): the offset wrapped the pointer (bind_vertices tests it too) */
   p=(const uint8_t*)r->p->lpVertices+r->p->dwVertexOffset;st=r->x->s0stride;
   by=!r->p->dwVertexLength?0xFFFFFFFFUL:DX8_MFIT(r->p->dwVertexLength,vs)?r->p->dwVertexLength*vs:0;} /* .873 (R10-21) */
  else{DDRAWI_DDRAWSURFACE_LCL *b=dx8_buf_get(r->c,k?r->x->sh[k]:r->x->s0h);if(!b)return 0;
   p=(const uint8_t*)b->lpGbl->fpVidMem;by=surface_bytes(b);st=k?r->x->sst[k]:r->x->s0stride;}
  if(!st)return 0;
  have=by>=d->sneed[k]?(by-d->sneed[k])/st+1:0; /* the vertices whose elements the stream holds, */
  if(have>by/st)have=by/st;                     /* whole ones (a stride with room after its elements), as a stream drawn direct counts them */
  if(have<nv)nv=have;
  sv[k].p=p;sv[k].bytes=by;sv[k].stride=st;}
 *nvert=nv==0xFFFFFFFFUL?0:nv;return 1;
}
/* .900L (R18_900K G04 B1): the gathered and vertex-shader draws read their streams and index buffer as dx8_vb_q and dx8_clipfan do: video
 * memory as it is, anything else tried first (IsBadReadPtr); a range that cannot be read refuses the draw (counted as a bad buffer). They
 * read raw fpVidMem / user pointers with no probe: a freed or short system-memory buffer faulted in the HAL */
static int dx8_rd(const void *p,uint32_t off,uint32_t len) {
 const uintptr_t a=(uintptr_t)p+off;
 if(!len)return 1;
 if(a<(uintptr_t)p||a+len<a)return 0;
 if(dx8_in_vram((uint32_t)(uintptr_t)p,off,len))return 1;
 return !IsBadReadPtr((const void*)a,len);
}
/* every stream the plan reads, vertices lo .. hi-1 (hi > lo) */
static int dx8_srd(const dx8_vs *d,const dx8_sv *sv,uint32_t lo,uint32_t hi) {
 uint32_t k;
 if(hi<=lo)return 1;
 for(k=0;k<16;k++){uint64_t off,len;
  if(!(d->smask&(1U<<k))||!sv[k].stride)continue; /* stride 0: user memory's zeroed stand-in for an unresolved stream */
  off=(uint64_t)lo*sv[k].stride;len=(uint64_t)(hi-lo-1)*sv[k].stride+d->sneed[k];
  if(off+len>0xFFFFFFFFULL||!dx8_rd(sv[k].p,(uint32_t)off,(uint32_t)len))return 0;}
 return 1;
}
/* the smallest and largest of ni indices of size is at ix */
static void dx8_ixspan(const uint8_t *ix,uint32_t is,uint32_t ni,uint32_t *mn,uint32_t *mx) {
 uint32_t j,a=0xFFFFFFFFUL,b=0;
 for(j=0;j<ni;j++){const uint32_t v=is==2?u16(ix+(size_t)j*2):u32(ix+(size_t)j*4);if(v<a)a=v;if(v>b)b=v;}
 *mn=a;*mx=b;
}
/* the vertices base + [imn, imx] that lie in the streams (0 .. nvert-1) as lo / hi; 0 when none does */
static int dx8_vspan(long long base,uint32_t imn,uint32_t imx,uint32_t nvert,uint32_t *lo,uint32_t *hi) {
 long long a=base+(long long)imn,b=base+(long long)imx+1;
 if(a<0)a=0;if(b>(long long)nvert)b=(long long)nvert;
 if(b<=a)return 0;
 *lo=(uint32_t)a;*hi=(uint32_t)b;return 1;
}
static void dx8_gv(const dx8_vs *d,const dx8_sv *sv,uint32_t i,uint8_t *dst) {
 uint32_t k;
 if(d->zero)memset(dst,0,d->ostride);
 /* (.900L's S240, fixed-size copies, dumped .900M: T900L two rows slower, one faster) */
 for(k=0;k<d->n;k++){const dx8_el *e=&d->el[k];memcpy(dst+e->doff,sv[e->stream].p+(size_t)i*sv[e->stream].stride+e->soff,e->bytes);}
}
/* stream 0 as it lies, as a plan (for the draws the direct way cannot address): `rem` the bytes into a vertex the draw's base lies */
static int dx8_plan1(dx8_run_t *r,uint32_t rem) {
 dx8_vs *d=&r->p1;uint32_t st=r->x->s0stride;
 if(!st||st>DX8_STRIDE_MAX||rem>=st)return 0;
 memset(d,0,sizeof(*d));d->fvf=r->x->fvf;d->n=1;d->ostride=(uint16_t)st;d->smask=1;d->sneed[0]=(uint16_t)(rem+st);
 d->el[0].bytes=(uint16_t)st;d->el[0].soff=(uint16_t)rem;return 1;
}
#define DX8_MAXPRIM 0xFFFFFUL /* MaxPrimitiveCount: a draw past it is left out (.830: dx8_verts wraps past about 0x55555555) */
static const uint8_t dx8_op_nonix[7]={0,1,15,16,18,19,21},dx8_op_ix[7]={0,1,27,17,26,20,22};
/* vertices a primitive count uses (D3DPRIMITIVETYPE 1 points .. 6 fan) */
/* .837 (the advisor's MASTER_836D G1): saturated (0xFFFFFFFF, which every caller refuses): n*3 or n+2 wrapped past 32 bits and a small
 * count passed the index buffer's size check */
static uint32_t dx8_verts(uint32_t t,uint32_t n) {unsigned long long v=t==1?(unsigned long long)n:t==2?(unsigned long long)n*2:t==3?(unsigned long long)n+1:
 t==4?(unsigned long long)n*3:(t==5||t==6)?(unsigned long long)n+2:0;return v>=0xFFFFFFFFULL?0xFFFFFFFFUL:(uint32_t)v;}
/* a gathered draw without indices: `n` primitives from vertex `first` */
static uint32_t dx8_gdraw(dx8_run_t *r,const dx8_vs *d,uint32_t t,long long first,uint32_t n,uint32_t *err_src) {
 dx8_sv sv[16];uint32_t nvert,rc=0,cap,done=0,have,mx;
 if(t<1||t>6){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 if(!dx8_streams(r,d,sv,&nvert)){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 if(first<0||(unsigned long long)first>=nvert){vx_d3d_dx8_stat[DX8S_PAST]++;return 0;}
 have=nvert-(uint32_t)first;mx=t==1?have:t==2?have/2:t==3?have-1:t==4?DIV3_869(have):(have>=2?have-2:0); /* .869 (SPD869) */
 if(n>mx){n=mx;vx_d3d_dx8_stat[DX8S_PAST]++;} /* the primitives whose vertices the streams hold */
 if(!n)return 0;
 {const uint32_t nr=dx8_verts(t,n); /* .900L (G04 B1): the vertices the draw reads, tried */
  if(nr==0xFFFFFFFFUL||!dx8_srd(d,sv,(uint32_t)first,(uint32_t)first+(nr<have?nr:have))){vx_d3d_dx8_stat[DX8S_BADBUF]++;*err_src=r->src_cmd;return VX_D3D_INVALID;}}
 rc=dx8_kind(r,2,d,err_src);if(rc)return rc;
 cap=DX8_GB/d->ostride;if(cap>65535UL)cap=65535UL;
 while(done<n){
  uint32_t m=n-done,room,nvp,j,f0;const uint32_t minv=t==1?1:(t==2||t==3)?2:t==5?4:3;long v;uint8_t *o;
  rc=dx8_need(r,8,err_src);if(rc)return rc;
  room=cap-r->gn;if(room<minv){rc=DX8_FLUSH10(r,err_src);if(rc)return rc;room=cap;}
  switch(t){
   case 1:if(m>room)m=room;nvp=m;f0=done;break;
   case 2:if(m>room/2)m=room/2;nvp=2*m;f0=2*done;break;
   case 3:if(m>room-1)m=room-1;nvp=m+1;f0=done;break;
   case 4:{const uint32_t r3=DIV3_869(room);if(m>r3)m=r3;}nvp=3*m;f0=3*done;break; /* .869 (SPD869) */
   case 5:if(m>room-2){m=room-2;if(m&1)m--;}nvp=m+2;f0=done;break; /* an even piece: the next keeps the strip's winding */
   default:if(m>room-2)m=room-2;nvp=m+2;f0=done+1;break;            /* a fan's piece: its centre again, then its run */
  }
  v=dx8_groom(r,nvp,&rc,err_src);if(v<0)return rc;
  o=dx8_room(r,t==1?8:6,&rc,err_src);if(!o)return rc;
  if(t==1){dx8_hdr(o,1,1);dx8_w16(o+4,m);dx8_w16(o+6,(uint32_t)v);}else{dx8_hdr(o,dx8_op_nonix[t],m);dx8_w16(o+4,(uint32_t)v);}
  if(t==6){dx8_gv(d,sv,(uint32_t)first,dx8_gb+(size_t)v*d->ostride);
   for(j=0;j<=m;j++)dx8_gv(d,sv,(uint32_t)first+f0+j,dx8_gb+(size_t)((uint32_t)v+1+j)*d->ostride);}
  else for(j=0;j<nvp;j++)dx8_gv(d,sv,(uint32_t)first+f0+j,dx8_gb+(size_t)((uint32_t)v+j)*d->ostride);
  r->draws++;done+=m;vx_d3d_dx8_stat[DX8S_GVERTS]+=nvp;}
 vx_d3d_dx8_stat[DX8S_GATHER]++;
 return 0;
}
/* primitive k's index positions, in the order the DirectX 7 tokens read a primitive's vertices */
static uint32_t dx8_prim_ix(uint32_t t,uint32_t k,uint32_t *a) {
 switch(t){
  case 1:a[0]=k;return 1;
  case 2:a[0]=2*k;a[1]=2*k+1;return 2;
  case 3:a[0]=k;a[1]=k+1;return 2;
  case 4:a[0]=3*k;a[1]=3*k+1;a[2]=3*k+2;return 3;
  case 5:a[0]=k;a[1]=k+1+(k&1);a[2]=k+2-(k&1);return 3;
  default:a[0]=k+1;a[1]=k+2;a[2]=0;return 3;}
}
/* a gathered indexed draw: indices from the index buffer at byte ioff, vertex = base + index (base signed), mn / nv the range they claim */
static uint32_t dx8_gdrawix(dx8_run_t *r,const dx8_vs *d,uint32_t t,long long base,uint32_t mn,uint32_t nv,uint32_t ioff,uint32_t n,uint32_t *err_src) {
 const uint32_t is=r->x->ibstride;dx8_sv sv[16];uint32_t nvert,rc=0,cap,ni,avail,done=0;DDRAWI_DDRAWSURFACE_LCL *ib;const uint8_t *ix;
 const long long start=base+(long long)mn;
 if(t<1||t>6||(is!=2&&is!=4)){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 ib=dx8_buf_get(r->c,r->x->ibh);if(!ib){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 if(!n)return 0;
 ni=dx8_verts(t,n);avail=surface_bytes(ib);
 if(ni==0xFFFFFFFFUL||ioff>avail||ni>((avail-ioff)>>(is>>1)) /* .861 (SPD861, REVIEW_860C 64g): is is 2 or 4 (checked above) */){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 ix=(const uint8_t*)ib->lpGbl->fpVidMem+ioff;
 if(!dx8_rd((const void*)ib->lpGbl->fpVidMem,ioff,ni*is)){vx_d3d_dx8_stat[DX8S_BADBUF]++;*err_src=r->src_cmd;return VX_D3D_INVALID;} /* .900L (G04 B1): the indices tried */
 if(is==4)vx_d3d_dx8_stat[DX8S_IX32]++;
 if(!dx8_streams(r,d,sv,&nvert)){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 {uint32_t imn,imx,lo,hi;dx8_ixspan(ix,is,ni,&imn,&imx); /* .900L (G04 B1): the vertices the indices reach (in the streams), tried */
  if(dx8_vspan(base,imn,imx,nvert,&lo,&hi)&&!dx8_srd(d,sv,lo,hi)){vx_d3d_dx8_stat[DX8S_BADBUF]++;*err_src=r->src_cmd;return VX_D3D_INVALID;}
  if(start>=0&&(unsigned long long)start<nvert&&nv){const uint32_t g=nvert-(uint32_t)start<nv?nvert-(uint32_t)start:nv; /* the claimed range the gather copies whole */
   if(!dx8_srd(d,sv,(uint32_t)start,(uint32_t)start+g)){vx_d3d_dx8_stat[DX8S_BADBUF]++;*err_src=r->src_cmd;return VX_D3D_INVALID;}}}
 rc=dx8_kind(r,2,d,err_src);if(rc)return rc;
 cap=DX8_GB/d->ostride;if(cap>65535UL)cap=65535UL;
 #define DX8_IX(j) (is==2?u16(ix+(size_t)(j)*2):u32(ix+(size_t)(j)*4))
 if(start>=0&&(unsigned long long)start<nvert&&nv&&nv<=cap&&nv/4<=ni+16){ /* the claimed range, gathered once a segment */
  uint32_t nvg=nvert-(uint32_t)start,seq=0;long v0=-1;
  if(nvg>nv)nvg=nv;
  while(done<n){
   const uint32_t per=t==1?4:t==2?4:t==4?6:2,hdr=t==1?4:t==6?8:6;uint32_t m=n-done,first,cnt,k,tb;uint8_t *o,*q;
   if(m>65534UL)m=65534UL;
   {const uint32_t mx=DX8_DIVPER((uint32_t)(DX8_SB/2),per);if(m>mx)m=mx;} /* .885 (S98) */
   if(t==5&&m<n-done&&(m&1))m--;
   first=t==2?done*2:t==4?done*3:t==6?done+1:done;cnt=t==6?m+1:dx8_verts(t,m);
   tb=t==1?4+m*4:hdr+cnt*2;
   rc=dx8_need(r,tb,err_src);if(rc)return rc;
   if(v0<0||seq!=r->seq){uint32_t j;v0=dx8_groom(r,nvg,&rc,err_src);if(v0<0)return rc;seq=r->seq;
    for(j=0;j<nvg;j++)dx8_gv(d,sv,(uint32_t)start+j,dx8_gb+(size_t)((uint32_t)v0+j)*d->ostride);
    vx_d3d_dx8_stat[DX8S_GVERTS]+=nvg;}
   o=dx8_room(r,tb,&rc,err_src);if(!o)return rc;
   /* an index outside the range gathered: 0xFFFF, past the at most 65535 vertices a segment binds: the core leaves its primitive out */
   if(t==1){dx8_hdr(o,1,m);for(k=0;k<m;k++){uint32_t i=DX8_IX(first+k)-mn;dx8_w16(o+4+k*4,1);dx8_w16(o+6+k*4,i<nvg?(uint32_t)v0+i:0xFFFFUL);}}
   else{dx8_hdr(o,dx8_op_ix[t],m);dx8_w16(o+4,(uint32_t)v0);q=o+6;
    if(t==6){uint32_t i=DX8_IX(0)-mn;dx8_w16(q,i<nvg?i:0xFFFFUL);q+=2;}
    for(k=0;k<cnt;k++){uint32_t i=DX8_IX(first+k)-mn;dx8_w16(q+k*2,i<nvg?i:0xFFFFUL);}}
   r->draws++;done+=m;}
  vx_d3d_dx8_stat[DX8S_GATHER]++;}
 else{ /* each primitive's own vertices: points, line and triangle lists */
  const uint32_t pv=t==1?1:(t==2||t==3)?2:3;uint32_t k=0;
  while(k<n){
   uint32_t room,mmax,cntp=0;long v;uint8_t *o;
   rc=dx8_need(r,8,err_src);if(rc)return rc;
   room=cap-r->gn;if(room<pv){rc=DX8_FLUSH10(r,err_src);if(rc)return rc;room=cap;}
   mmax=DX8_DIVPV(room,pv);v=(long)r->gn;
   while(k<n&&cntp<mmax){uint32_t a[3],j,ok=1;long long vi[3];
    dx8_prim_ix(t,k,a);
    for(j=0;j<pv;j++){vi[j]=base+(long long)DX8_IX(a[j]);if(vi[j]<0||(unsigned long long)vi[j]>=nvert)ok=0;}
    if(ok){for(j=0;j<pv;j++){dx8_gv(d,sv,(uint32_t)vi[j],dx8_gb+(size_t)r->gn*d->ostride);r->gn++;}cntp++;}
    k++;}
   if(cntp){o=dx8_room(r,t==1?8:6,&rc,err_src);if(!o)return rc;
    if(t==1){dx8_hdr(o,1,1);dx8_w16(o+4,cntp);dx8_w16(o+6,(uint32_t)v);}else{dx8_hdr(o,pv==2?15:18,cntp);dx8_w16(o+4,(uint32_t)v);}
    r->draws++;vx_d3d_dx8_stat[DX8S_GVERTS]+=cntp*pv;}}
  vx_d3d_dx8_stat[DX8S_DEINDEX]++;}
 #undef DX8_IX
 return 0;
}
/* .829: a draw with a programmable vertex shader. Each primitive's vertices are read from their streams (the declaration), run through the
 * program (vx_vs_run; a vertex used again within the draw comes from a small cache by its index), clipped in clip space (vx_vs_clip_*) and
 * projected to the viewport, and written to the gather buffer as pretransformed vertices (XYZRHW, diffuse, specular with the fog in its
 * alpha, the oT sets the program writes): the core draws them as lists, as it draws the runtime's own transformed vertices. Indexed (ix):
 * vertex = base + index from the index buffer at byte ioff; else vertex = base + the primitive's own positions. A vertex outside a stream
 * leaves its primitive out, as the core does. */
/* .830 (advisor's review of .829): the cache keeps the index and the draw's generation apart (6e: a tag of index XOR (generation x odd)
 * matched a stale slot of an earlier draw); the state the draw reads (viewport, depth range, stage states, render states) is applied
 * first when a state command waits in the segment (6a); each texture set sized by the stages that read it, from their bound textures
 * (3 for a cube or a volume) and TEXTURETRANSFORMFLAGS (COUNTn, PROJECTED), only the stages in use (5.2, 6m); flat shading keeps the
 * provoking vertex's colours in every triangle cut from it (5.4); oFog in the specular alpha only with vertex fog, oD1.w otherwise (6l). */
#define DX8_VSC 256U
static struct {uint32_t idx,gen;vx_vs_cv v;} dx8_vsc[DX8_VSC];static uint32_t dx8_vsc_gen;
extern void vx_d3d_tnl_zrange(const vx_d3d_context *c,float *z);
static uint32_t dx8_vs_tsz(dx8_run_t *r,uint32_t *tsz) {
 const vx_d3d_state *st=&r->c->core.state;uint32_t i,last=8;const int ps=r->x->ps&&vx_d3d_ps_on;
 for(i=0;i<8;i++)tsz[i]=0;
 if(!ps)for(i=0;i<8;i++)if(st->tss[i][1]==1){last=i;break;} /* COLOROP DISABLE ends the cascade */
 for(i=0;i<(ps?4U:last);i++){const uint32_t set=st->tss[i][11]&7,tf=st->tss[i][24],cnt=tf&0xFF,h=st->tss[i][0];uint32_t sz=2,f6[6],v2[3];
  if(h&&r->sv&&((r->sv->faces&&r->sv->faces(r->sv->context,h,f6))||(r->sv->volume&&r->sv->volume(r->sv->context,h,v2))))sz=3;
  if((tf&0x100)&&cnt>=2&&cnt<=4)sz=cnt;else if(cnt>=1&&cnt<=4&&cnt>sz)sz=cnt;
  if(sz>tsz[set])tsz[set]=sz;}
 /* .861 (REVIEW_860A 62e): a texm3x3 program's slots need their sets at the program's sizes (rows of three, vspec's four): oT1-oT3 went
  * out as two floats and the rows lost z (and w) */
 if(ps&&r->c->core.ps.on&&r->c->core.ps.ok&&r->c->core.ps.x.wide){uint32_t k2;for(k2=0;k2<r->c->core.ps.x.wide&&k2<4;k2++){const uint32_t set=st->tss[r->c->core.ps.x.wset[k2]&7][11]&7;if(r->c->core.ps.x.wdim[k2]>tsz[set])tsz[set]=r->c->core.ps.x.wdim[k2];}}
 for(i=0;i<8;i++)if(!tsz[i])tsz[i]=2;
 return 0;
}
static uint32_t dx8_vsdraw(dx8_run_t *r,uint32_t t,long long base,int ix_on,uint32_t ioff,uint32_t n,uint32_t *err_src) {
 const dx8_vs *d=&r->x->plan;const dx8_vprog_t *vp;dx8_sv sv[16];uint32_t nvert,rc=0,cap,k=0,is=r->x->ibstride,i,flat;
 vx_vs_view vw;dx8_vs out;static float cc[VX_VS_NC][4];const float (*ccp)[4]=0;static vx_vs_cv poly[16],tmp[16];const uint8_t *ix=0;uint32_t tsz[8];
 const vx3dn_rect *vr;float z[2],pc[8];uint32_t pcn,vsl_n=0,vsl_rg[16]; /* .900L (S241; fixed on .900M, T900L VXVSAB +1.4%): the registers the program reads, listed once a draw */ /* .900L (R18_900K G04 B7): pc[7], oD1.w, too: flat without vertex fog (it is the specular alpha then); with it the alpha is oFog, interpolated (pcn 7) */
 if(t<1||t>6||!d->vp||d->vp>DX8_VPROGS){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 vp=&dx8_vp[d->vp-1];
 if(vp->ctx!=r->c->handle||vp->handle!=r->x->vs){vx_d3d_dx8_stat[DX8S_VSDROP]++;return 0;} /* .873 (CRITIQUE_R10_869_U2 R10-22): the plan's slot was given up (a failed re-create of the bound shader) and may be another context's; .874 (review B of .873): the draw dropped and counted as a program that did not compile (VX_D3D_INVALID failed the rest of the command buffer) */
 if(!vp->p.ok){vx_d3d_dx8_stat[DX8S_VSDROP]++;return 0;}
 if(!n)return 0;
 /* .900L (S241, R18_900K G04 S6, H04 S6; fixed on .900M: T900L's VXVSAB +1.4%, the pictures the same): the input registers the program
  * reads listed once a draw (each vertex scanned all 16 against vmask), and the FLOAT1-FLOAT4 elements read as whole words (vx_vs_load_w) */
 {uint32_t rg;for(rg=0;rg<16;rg++)if(vp->p.vmask&(1UL<<rg))vsl_rg[vsl_n++]=rg;}
 if(r->stq==r->seq+1&&r->used){rc=DX8_FLUSH11(r,err_src);if(rc)return rc;} /* 6a: a viewport, depth range or stage state queued in this segment applied first */
 if(ix_on){DDRAWI_DDRAWSURFACE_LCL *ib;uint32_t ni=dx8_verts(t,n),avail;
  if(is!=2&&is!=4){*err_src=r->src_cmd;return VX_D3D_INVALID;}
  ib=dx8_buf_get(r->c,r->x->ibh);if(!ib){*err_src=r->src_cmd;return VX_D3D_INVALID;}
  avail=surface_bytes(ib);if(ni==0xFFFFFFFFUL||ioff>avail||ni>((avail-ioff)>>(is>>1)) /* .861 (SPD861, REVIEW_860C 64g): is is 2 or 4 (checked above) */){*err_src=r->src_cmd;return VX_D3D_INVALID;}
  ix=(const uint8_t*)ib->lpGbl->fpVidMem+ioff;
  if(!dx8_rd((const void*)ib->lpGbl->fpVidMem,ioff,ni*is)){vx_d3d_dx8_stat[DX8S_BADBUF]++;*err_src=r->src_cmd;return VX_D3D_INVALID;}} /* .900L (G04 B1): the indices tried */
 if(!dx8_streams(r,d,sv,&nvert)){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 {uint32_t imn,imx,lo,hi,ni2=dx8_verts(t,n); /* .900L (G04 B1): the vertices the draw reaches (in the streams), tried */
  if(ni2==0xFFFFFFFFUL){*err_src=r->src_cmd;return VX_D3D_INVALID;}
  if(ix)dx8_ixspan(ix,is,ni2,&imn,&imx);else{imn=0;imx=ni2-1;}
  if(dx8_vspan(base,imn,imx,nvert,&lo,&hi)&&!dx8_srd(d,sv,lo,hi)){vx_d3d_dx8_stat[DX8S_BADBUF]++;*err_src=r->src_cmd;return VX_D3D_INVALID;}}
 /* the constants: the context's (.843, 7d: the def values were loaded when the shader was set, dx8_vs_use) */
 {const int direct=!((uintptr_t)r->x->vsc&15U); /* .900A (CRITIQUE_R17C S186; .900B hard-coded: won on the VX855): the context's constants passed where they lie (nothing writes them during the draw), when on 16 bytes as the copy is; else the 1,536-byte copy as before */
  ccp=direct?(const float(*)[4])r->x->vsc:(const float(*)[4])cc;if(!direct)memcpy(cc,r->x->vsc,sizeof(cc));}
 (void)dx8_vs_tsz(r,tsz);
 vx_vs_layout(&vw,vp->p.tmask,tsz);
 vx_d3d_tnl_zrange(&r->c->core,z);vr=&r->c->core.state.viewport;
 vw.x0=(float)vr->left;vw.y0=(float)vr->top;vw.w=(float)(vr->right-vr->left);vw.h=(float)(vr->bottom-vr->top);vw.z0=z[0];vw.z1=z[1];
 if(vw.w<=0.0f||vw.h<=0.0f){vx_d3d_dx8_stat[DX8S_VSDROP]++;return 0;}
 vx_vs_band(&vw);
 vw.vfog=r->c->core.state.rs[28]&&!r->c->core.state.rs[35]; /* FOGENABLE with FOGTABLEMODE NONE: vertex fog from oFog */
 flat=r->c->core.state.rs[9]==1; /* SHADEMODE FLAT */
 pcn=vw.vfog?7U:8U; /* .900L (G04 B7) */
 memset(&out,0,sizeof(out));out.fvf=vw.fvf;out.ostride=(uint16_t)vw.stride;
 rc=dx8_kind(r,2,&out,err_src);if(rc)return rc;
 cap=DX8_GB/vw.stride;if(cap>65535UL)cap=65535UL;
 dx8_vsc_gen++;if(!dx8_vsc_gen){memset(dx8_vsc,0,sizeof(dx8_vsc));dx8_vsc_gen=1;} /* generation 0 marks an empty slot */
 vx_d3d_vs_stat[4]++;
 #define DX8_VIX(j) (is==2?u16(ix+(size_t)(j)*2):u32(ix+(size_t)(j)*4))
 #define DX8_PUT(v) do{vx_vs_cv *pv_=(v);if(flat){memcpy(pv_->a,pc,pcn*sizeof(pc[0]));}vx_vs_emit(&vw,pv_,dx8_gb+(size_t)r->gn*vw.stride);r->gn++;}while(0)
 while(k<n){
  const uint32_t pv=t==1?1:(t==2||t==3)?2:3,per=t==1?1:pv==2?2:42;uint32_t cntp=0; /* .872 (CRITIQUE_R10_869 R10-1): a clipped triangle is up to 16 vertices since U2-15 (14 triangles, 42
   * slots; 21 held the old 9-gon: a 16-gon wrote past the gather buffer near its end) */long v;uint8_t *o;
  rc=dx8_need(r,8,err_src);if(rc)return rc;
  if(cap-r->gn<per){rc=DX8_FLUSH10(r,err_src);if(rc)return rc;}
  v=(long)r->gn;
  while(k<n&&cap-r->gn>=per){uint32_t a[3],j,ok=1,np;
   dx8_prim_ix(t,k,a);k++;
   for(j=0;j<pv;j++){long long vi=base+(long long)(ix?(long long)DX8_VIX(a[j]):(long long)a[j]);uint32_t slot; /* .843 (REVIEW_841K 4d): its unused in[16][4] and so gone */
    if(vi<0||(unsigned long long)vi>=nvert){ok=0;break;}
    slot=(uint32_t)vi%DX8_VSC;
    if(dx8_vsc[slot].gen==dx8_vsc_gen&&dx8_vsc[slot].idx==(uint32_t)vi){poly[j]=dx8_vsc[slot].v;continue;}
    /* .832 (vertex shader stage 2): this vertex and the next three (those in the stream), shaded together by the SSE kernel and kept in
     * the cache: draws read their vertices mostly in order (vx_vs_run4; one at a time when the program has exp, log, lit, expp or logp) */
    {static float in4[4][16][4];const float (*lp[4])[4];vx_vs_out so4[4];uint32_t ln=0,l2;
     for(l2=0;l2<4;l2++){const long long vj=vi+(long long)l2;uint32_t rg;if((unsigned long long)vj>=nvert)break;
      {uint32_t q2;for(q2=0;q2<vsl_n;q2++){rg=vsl_rg[q2]; /* .900L (S241) */
        if(vp->d.have&(1UL<<rg))vx_vs_load_w(vp->d.type[rg],sv[vp->d.stream[rg]].p+(size_t)vj*sv[vp->d.stream[rg]].stride+vp->d.off[rg],in4[l2][rg]);else{in4[l2][rg][0]=in4[l2][rg][1]=in4[l2][rg][2]=0.0f;in4[l2][rg][3]=1.0f;}}}
      lp[l2]=(const float(*)[4])in4[l2];ln++;}
     vx_vs_run4(&vp->p,lp,ln,ccp,so4);vx_d3d_vs_stat[5]+=ln;
     for(l2=0;l2<ln;l2++){const uint32_t sl=(uint32_t)(vi+(long long)l2)%DX8_VSC;vx_vs_cv_from(&so4[l2],&dx8_vsc[sl].v);dx8_vsc[sl].idx=(uint32_t)(vi+(long long)l2);dx8_vsc[sl].gen=dx8_vsc_gen;}
     poly[j]=dx8_vsc[slot].v;}}
   if(!ok)continue;
   if(flat)memcpy(pc,poly[0].a,pcn*sizeof(pc[0])); /* the provoking vertex: the first of the primitive as Direct3D counts it (dx8_prim_ix) */
   if(pv==1){if(vx_vs_code(poly[0].p,vw.b)||!vx_vs_wok(poly[0].p[3])||!vx_vs_finite(poly[0].p)){vx_d3d_vs_stat[7]++;continue;} /* .873 (R10-29): 1/w finite */ /* .852 (REVIEW_850C 39o): finite too (W = +infinity passed every plane, rhw 0) */DX8_PUT(&poly[0]);cntp++;continue;}
   if(pv==2){if(!vx_vs_clip_line(poly,vw.b)){vx_d3d_vs_stat[7]++;continue;}DX8_PUT(&poly[0]);DX8_PUT(&poly[1]);cntp++;continue;}
   {uint32_t c0=vx_vs_code(poly[0].p,vw.b),c1=vx_vs_code(poly[1].p,vw.b),c2=vx_vs_code(poly[2].p,vw.b);
    if(c0&c1&c2){vx_d3d_vs_stat[7]++;continue;}
    if(c0|c1|c2||!(poly[0].p[3]>=VX_VS_WMIN&&poly[1].p[3]>=VX_VS_WMIN&&poly[2].p[3]>=VX_VS_WMIN)||!vx_vs_finite(poly[0].p)||!vx_vs_finite(poly[1].p)||!vx_vs_finite(poly[2].p)){ /* .852 (39o): a vertex not finite goes to the clipper, which refuses it */vx_d3d_vs_stat[6]++;np=(uint32_t)vx_vs_clip_poly(poly,3,vw.b,tmp);if(np>16)np=0; /* .872 (R10-1) */}else np=3;}
   for(j=1;j+1<np;j++){DX8_PUT(&poly[0]);DX8_PUT(&poly[j]);DX8_PUT(&poly[j+1]);cntp++;}}
  if(cntp){o=dx8_room(r,t==1?8:6,&rc,err_src);if(!o)return rc;
   if(t==1){dx8_hdr(o,1,1);dx8_w16(o+4,cntp);dx8_w16(o+6,(uint32_t)v);}else{dx8_hdr(o,pv==2?15:18,cntp);dx8_w16(o+4,(uint32_t)v);}
   r->draws++;vx_d3d_dx8_stat[DX8S_GVERTS]+=r->gn-(uint32_t)v;}}
 #undef DX8_PUT
 #undef DX8_VIX
 return 0;
}
/* a non-indexed draw: primitive type t, `n` primitives from the vertex at byte boff */
static uint32_t dx8_draw(dx8_run_t *r,uint32_t t,uint32_t boff,uint32_t n,uint32_t *err_src) {
 const uint32_t st=r->x->s0stride,avail=dx8_s0_avail(r);uint32_t rc=0;
 if(t<1||t>6||!st){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 if(t==6&&n>65535UL){ /* a fan of more than 65535 triangles: gathered in pieces, its centre with each */
  if(!dx8_plan1(r,boff%st)){*err_src=r->src_cmd;return VX_D3D_INVALID;}
  return dx8_gdraw(r,&r->p1,6,(long long)(boff/st),n,err_src);}
 rc=dx8_kind(r,1,0,err_src);if(rc)return rc;
 while(n){
  uint32_t m=n>65535UL?65534UL:n,vs;long v;uint8_t *o; /* 65534: even, so a strip's next piece keeps its winding */
  if(boff>=avail||avail-boff<st){vx_d3d_dx8_stat[DX8S_PAST]++;return 0;} /* no whole vertex of it inside the stream: drawn as the core draws missing vertices, not at all (a segment from there could not be bound) */
  vs=dx8_verts(t,m);v=dx8_place(r,boff,vs,0,&rc,err_src);if(v<0)return rc;
  o=dx8_room(r,t==1?8:6,&rc,err_src);if(!o)return rc;
  if(t==1){dx8_hdr(o,1,1);dx8_w16(o+4,m);dx8_w16(o+6,(uint32_t)v);}else{dx8_hdr(o,dx8_op_nonix[t],m);dx8_w16(o+4,(uint32_t)v);}
  r->draws++;n-=m;
  {unsigned long long nb=(unsigned long long)boff+(unsigned long long)(t==1?m:t==2?2*m:t==3?m:t==4?3*m:m)*st; /* the next piece: points, lines, a strip from its m-th vertex, a list after its 3m; .837 (G1): 64-bit (past the stream: the test above ends it) */
   boff=nb>0xFFFFFFFFULL?0xFFFFFFFFUL:(uint32_t)nb;}
 }
 return 0;
}
/* an indexed draw: indices from the index buffer at byte ioff (stride 2 or 4), vertex = base + index, base at byte boff of stream 0
 * (signed: DirectX 8's BaseVertexIndex may be negative); mn, nv: the range the indices claim (rebased to it when the base cannot carry them) */
static uint32_t dx8_drawix(dx8_run_t *r,uint32_t t,long long boff,uint32_t mn,uint32_t nv,uint32_t ioff,uint32_t n,uint32_t *err_src) {
 const uint32_t st=r->x->s0stride,is=r->x->ibstride,s0a=dx8_s0_avail(r);uint32_t rc=0,ni,avail,k;DDRAWI_DDRAWSURFACE_LCL *ib;const uint8_t *ix;
 if(t<1||t>6||!st||(is!=2&&is!=4)){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 if(r->c_ibg==dx8_buf_g&&r->c_ibh==r->x->ibh){ib=r->c_ib;avail=r->c_ibav;vx_d3d_s60[1]++;} /* .880 (S60) */
 else{ib=dx8_buf_get(r->c,r->x->ibh);if(!ib){*err_src=r->src_cmd;return VX_D3D_INVALID;}avail=surface_bytes(ib);
  {r->c_ibg=dx8_buf_g;r->c_ibh=r->x->ibh;r->c_ib=ib;r->c_ibav=avail;}}
 ni=dx8_verts(t,n);
 if(!n)return 0;
 if(ni==0xFFFFFFFFUL||ioff>avail||ni>((avail-ioff)>>(is>>1)) /* .861 (SPD861, REVIEW_860C 64g): is is 2 or 4 (checked above) */){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 ix=(const uint8_t*)ib->lpGbl->fpVidMem+ioff;
 /* what one segment's 16-bit starts and indices cannot reach (a fan of more than 65535 triangles; a base before the stream or 32-bit
  * indices past 65535 whose range is wider than 65536 vertices or starts before the stream): gathered */
 if((t==6&&n>65535UL)||nv>=65536UL||((boff<0|| /* .852 (849I 36i): a range of 65536 vertices or more gathered (the direct path's 0xFFFF for an index out of range was then vertex 65535, not past it) */(is==4&&(mn>65535UL||nv>65535UL-mn))||(is==2&&(mn>65535UL||(mn&&nv>65535UL-mn))) /* .872 (CRITIQUE_R10_869 R10-8): a MinIndex past 65535 too (65535 - mn wrapped) */ /* .870 (review #3): 16-bit indices reaching 65535 (0xFFFF is the marker) */||(t==1&&mn))&&(boff+(long long)mn*st<0||boff+(long long)mn*st>0xFFFFFFFFLL||nv>65536UL))){
  const long long rem=((boff%(long long)st)+(long long)st)%(long long)st;
  if(!dx8_plan1(r,(uint32_t)rem)){*err_src=r->src_cmd;return VX_D3D_INVALID;}
  return dx8_gdrawix(r,&r->p1,t,(boff-rem)/(long long)st,mn,nv,ioff,n,err_src);}
 if(is==4)vx_d3d_dx8_stat[DX8S_IX32]++;
 rc=dx8_kind(r,1,0,err_src);if(rc)return rc;
 {uint32_t done=0;
  while(done<n){
   uint32_t m=n-done,per,hdr,first,cnt,shift=0;long v;uint8_t *o;long long b=boff;
   /* the piece's indices: a list's own, a strip's from its first triangle (two shared with the piece before), a fan's centre then its run */
   per=t==1?4:t==2?4:t==4?6:2;hdr=t==1?4:6;
   if(m>65534UL)m=65534UL;
   {uint32_t fit=(DX8_SB-(r->used<DX8_SB?r->used:DX8_SB));if(fit<hdr+per*4+8)fit=DX8_SB; /* the next flush empties it */
    if(fit>hdr+8&&fit-hdr-8<m*per){ /* .868 (SPD868, hard-coded .870): m <= 65534, per <= 6: the product fits */uint32_t mm=DX8_DIVPER(fit-hdr-8,per);if(t==5&&(mm&1))mm--;if(mm>=2)m=mm;}}
   first=t==2?done*2:t==3?done:t==4?done*3:t==5?done:t==6?done+1:done; /* the piece's first index */
   cnt=t==6?m+1:dx8_verts(t,m); /* indices this piece writes (a fan's centre apart) */
   /* a negative base (DirectX 8 allows it), or 32-bit indices past 65535: the indices made relative to MinIndex, the base moved to it */
   if(b<0||(is==4&&(mn>65535UL||nv>65535UL-mn))||(is==2&&(mn>65535UL||(mn&&nv>65535UL-mn))) /* .872 (CRITIQUE_R10_869 R10-8): a MinIndex past 65535 too (65535 - mn wrapped) */ /* .870 (review #3): 16-bit indices reaching 65535 (0xFFFF is the marker) */||(t==1&&mn)){shift=mn;b+=(long long)mn*st;vx_d3d_dx8_stat[DX8S_REBASE]++;}
   if(b>=(long long)s0a||(long long)s0a-b<(long long)st){vx_d3d_dx8_stat[DX8S_PAST]++;done+=m;continue;} /* every vertex it can read lies past the stream's last whole one: none drawn, as missing vertices are */
   if(nv>0xFFFFFFFFUL-mn){*err_src=r->src_cmd;return VX_D3D_INVALID;} /* E776 (outside audit, HAL-9): the range's end in 32 bits (it wrapped to a small count and passed the tests above) */
   if(r->seg_need>65535UL){if(r->draws){rc=DX8_FLUSH6(r,err_src);if(rc)return rc;}else{r->seg_set=0;r->seg_off=0;r->seg_need=0;r->seg_mk=0;}} /* .872 (R10-9): a segment already past 65,535 vertices: 0xFFFF would be a real vertex; .900A (CRITIQUE_R17C R10-406): also when a buffer-full flush left the range in an empty segment (dx8_room keeps it): started again */
   v=dx8_place(r,(uint32_t)b,mn+nv-shift,1,&rc,err_src);if(v<0)return rc;r->seg_mk=1; /* .900L (R18_900K G04 B3): every indexed place keeps its span within 65,535 (it was only the points'): the first indexed draw of a segment opened by plain draws pushed it past, and 0xFFFF was a bound vertex */ /* .872 (R10-9): the segment marked: dx8_place keeps it within 65,535 vertices from now on */
   if(t==1){o=dx8_room(r,4+m*4,&rc,err_src);if(!o)return rc;dx8_hdr(o,1,m);
    for(k=0;k<m;k++){uint32_t i=(is==2?u16(ix+(first+k)*2):u32(ix+(first+k)*4))-shift,a=(uint32_t)v+i;if(i>65535UL||a>65535UL)a=0xFFFFUL;dx8_w16(o+4+k*4,1);dx8_w16(o+6+k*4,a);}}
   else{uint8_t *q;o=dx8_room(r,6+(t==6?(cnt+1):cnt)*2,&rc,err_src);if(!o)return rc;dx8_hdr(o,dx8_op_ix[t],m);dx8_w16(o+4,(uint32_t)v);q=o+6;
    if(t==6){uint32_t i=(is==2?u16(ix):u32(ix))-shift;dx8_w16(q,i>65535UL?0xFFFFUL:i);q+=2;}
    if(is==2&&!shift){memcpy(q,ix+first*2,cnt*2);}
    else for(k=0;k<cnt;k++){uint32_t i=(is==2?u16(ix+(first+k)*2):u32(ix+(first+k)*4))-shift;dx8_w16(q+k*2,i>65535UL?0xFFFFUL:i);}} /* 0xFFFF: past any 16-bit range the segment binds: the core leaves it out */
   r->draws++;done+=m;}}
 return 0;
}
/* CLIPPEDTRIANGLEFAN: the runtime's clipped polygon, pretransformed vertices in stream 0 from byte offset off, as TRIANGLEFAN_IMM with
 * its edge flags and the vertices inline, starting on the DWORD boundary the core reads them from (its imm: the address after the flags,
 * rounded up to 4) */
static uint32_t dx8_clipfan(dx8_run_t *r,uint32_t off,uint32_t ef,uint32_t n,uint32_t *err_src) {
 const uint32_t st=r->x->s0stride,nv=n+2;uint32_t rc=0,pad,avail;const uint8_t *vb;uint8_t *o;
 if(!n)return 0;
 if(!st||n>65535UL||nv>(DX8_SB-16)/st){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 rc=dx8_kind(r,1,0,err_src);if(rc)return rc;
 if(r->x->s0um){if(!(r->p->dwFlags&1)||!r->p->lpVertices){*err_src=r->src_cmd;return VX_D3D_INVALID;}vb=(const uint8_t*)r->p->lpVertices+r->p->dwVertexOffset;avail=dx8_s0_avail(r);} /* E776 (outside audit, HAL-12): the caller's own count of its vertices (it was unbounded: a fan past the end of user memory was copied) */
 else{DDRAWI_DDRAWSURFACE_LCL *s=dx8_buf_get(r->c,r->x->s0h);if(!s){*err_src=r->src_cmd;return VX_D3D_INVALID;}vb=(const uint8_t*)s->lpGbl->fpVidMem;avail=surface_bytes(s);}
 if(off>avail||nv>(avail-off)/st){*err_src=r->src_cmd;return VX_D3D_INVALID;}
 /* .851 (REVIEW_850B 37w): the fan's bytes (a few hundred) tried before the copy when they are not in video memory, as dx8_flush does
  * (user memory with no length given counts as 4 GB above), and an address range that wraps refused */
 {const uintptr_t a=(uintptr_t)vb+off,e=a+nv*st;
  /* .852 (REVIEW_850C 40j): the once-a-call memo dx8_flush keeps (rd_mem, rd_lo, rd_hi), so the fans of one buffer are tried once */
  const int memo=r->rd_mem==(uintptr_t)vb&&off>=r->rd_lo&&off+nv*st<=r->rd_hi;
  if(a<(uintptr_t)vb||e<a||(r->x->s0um&&(uintptr_t)vb<(uintptr_t)r->p->lpVertices)||(!memo&&(r->x->s0um||!dx8_in_vram((uint32_t)(uintptr_t)vb,off,nv*st))&&IsBadReadPtr((const void*)a,nv*st))){vx_d3d_dx8_stat[DX8S_BADBUF]++;*err_src=r->src_cmd;return VX_D3D_INVALID;}
  if(!memo){if(r->rd_mem==(uintptr_t)vb&&off<=r->rd_hi&&off+nv*st>=r->rd_lo){if(off<r->rd_lo)r->rd_lo=off;if(off+nv*st>r->rd_hi)r->rd_hi=off+nv*st;}else{r->rd_mem=(uintptr_t)vb;r->rd_lo=off;r->rd_hi=off+nv*st;}}}
 if(DX8_SB-r->used<8+3+nv*st){rc=DX8_FLUSH8(r,err_src);if(rc)return rc;} /* .900L (R18_900K G04 B5): the segment left reset: the fan carries its vertices inline (the old range put back was validated and bound again for nothing; an unreadable old buffer refused the fan) */
 o=dx8_room(r,8,&rc,err_src);if(!o)return rc;
 dx8_hdr(o,23,n);dx8_w32(o+4,ef);
 pad=(uint32_t)((4-((uintptr_t)(dx8_sb+r->used)&3))&3);
 memset(dx8_sb+r->used,0,pad);memcpy(dx8_sb+r->used+pad,vb+off,nv*st);r->used+=pad+nv*st;
 r->draws++;
 return 0;
}
/* DirectX 8's texture filter values (D3DTEXTUREFILTERTYPE: 0 NONE, 1 POINT, 2 LINEAR, 3 ANISOTROPIC, 4 FLATCUBIC, 5 GAUSSIANCUBIC, the same
 * for all three states) as the DirectX 7 values the core reads: MAGFILTER (16) D3DTFG_ 1 POINT, 2 LINEAR, 3 FLATCUBIC, 4 GAUSSIANCUBIC,
 * 5 ANISOTROPIC; MINFILTER (17) D3DTFN_ 1 POINT, 2 LINEAR, 3 ANISOTROPIC; MIPFILTER (18) D3DTFP_ 1 NONE, 2 POINT, 3 LINEAR. A DirectX 8
 * driver is given the DirectX 8 values as they are (the runtime translates them only for a DirectX 7 driver). */
/* .810 (review of .809, C4): a context guessed a DirectX 8 one (0x800) that turns out a DirectX 7 one: the filter values it was sent
 * meanwhile were translated (POINT and LINEAR can become one value, so the translation cannot be undone): the values as sent are put
 * back, in the live state and (.830, advisor B6) in a state block recorded meanwhile. */
static void dx8_unguess(context_slot *c) {dx8_ctx *x=dx8_of(c);uint32_t st,k;
 if(!(x->dx8&0x1000))return;x->dx8&=~0x1000UL;
 for(st=0;st<8;st++)for(k=0;k<3;k++)if(x->fmask&(1UL<<(st*3+k)))DX8_SET_FILTER(c,st,k,x->fraw[st][k]);
 {int b;for(b=0;b<DX8_BLOCKS;b++)if(DX8_BLOCK_MINE(c,b)){uint32_t *const m=&DX8_BLOCK_RAW(b)->fmask; /* .830 (B6): the blocks recorded meanwhile too; .853 (42b): every one of them, each holding its own */
  if(*m)for(st=0;st<8;st++)for(k=0;k<3;k++)if(*m&(1UL<<(st*3+k)))DX8_SET_BFILTER(c,b,st,k,DX8_BLOCK_RAW(b)->fraw[st][k]);
  *m=0;}}
 if(x->fmask)vx_d3d_dx8_stat[DX8S_FIXUP]++;x->fmask=0;}
/* .853 (review of .853, 42b): a context only guessed a DirectX 8 one keeps its filters as sent (fraw, fmask) beside the translated ones,
 * and so does a state block recorded meanwhile. Applying a block (3) brings its filters into the live state: their values as sent come
 * with them (the block's, or none: a filter it recorded before the guess was not translated). Capturing (4) takes the live filters into
 * the block: their values as sent too. So undoing the guess puts back what was sent in both. */
static void dx8_blk_raw(dx8_run_t *r,uint32_t op,uint32_t h) {int b;uint32_t st,k;
 for(b=0;b<DX8_BLOCKS;b++)if(DX8_BLOCK_MINE(r->c,b)&&DX8_BLOCK_HANDLE(r->c,b)==h)break;
 if(b>=DX8_BLOCKS)return;
 for(st=0;st<8;st++)for(k=0;k<3;k++)if((DX8_BLOCK_RAW(b)->tss_mask[st]&(1UL<<(16+k)))||(DX8_BLOCK_RAW(b)->fmask&(1UL<<(st*3+k)))){const uint32_t bit=1UL<<(st*3+k); /* (review of .854: fmask too: a block recorded earlier in this call has its filters noted here before the core runs them into tss_mask) */
  if(op==3){if(DX8_BLOCK_RAW(b)->fmask&bit){r->x->fraw[st][k]=DX8_BLOCK_RAW(b)->fraw[st][k];r->x->fmask|=bit;}else r->x->fmask&=~bit;}
  else{if(r->x->fmask&bit){DX8_BLOCK_RAW(b)->fraw[st][k]=r->x->fraw[st][k];DX8_BLOCK_RAW(b)->fmask|=bit;}else DX8_BLOCK_RAW(b)->fmask&=~bit;}}
}
static uint32_t dx8_filter(uint32_t state,uint32_t v) {
 if(state==16)return v<=1?1:v==2?2:v==3?5:v==4?3:4;
 if(state==17)return v<=1?1:v==3?3:2;
 if(state==18)return v==0?1:v==1?2:3;
 return v;
}
/* the command with its source operand copied: a SETTRANSFORM with DirectX 8's world numbers made DirectX 7's, a TEXTURESTAGESTATE's filter
 * values made DirectX 7's */
static uint32_t dx8_copy(dx8_run_t *r,uint32_t op,uint32_t n,const uint8_t *p,uint32_t len,uint32_t *err_src) {
 uint32_t rc=0,j;uint8_t *o=dx8_room(r,4+len,&rc,err_src);if(!o)return rc;
 dx8_hdr(o,op,n);memcpy(o+4,p,len);
 r->stq=r->seq+1;
 if(op==36)for(j=0;j<n;j++){uint32_t ty=u32(o+4+j*68);if(ty>=256&&ty<=259)dx8_w32(o+4+j*68,ty==256?1:ty+(4-257));}
 if(op==25)for(j=0;j<n;j++){uint32_t st=u16(o+4+j*8),ty=u16(o+4+j*8+2),v=u32(o+4+j*8+4),w=dx8_filter(ty,v);
  if((r->x->dx8&0x800)&&ty>=16&&ty<=18&&st<8&&!(r->x->dx8&0x100)){r->x->fraw[st][ty-16]=v;r->x->fmask|=1UL<<(st*3+ty-16);} /* .810 (review of .809, C4): kept as sent while the context is only guessed */
  else if((r->x->dx8&0x800)&&ty>=16&&ty<=18&&st<8){const int b=DX8_REC_SLOT(r->c); /* .830 (advisor B6): and while a state block is recorded, by its block */
   if(b>=0&&DX8_BLOCK_MINE(r->c,b)){DX8_BLOCK_RAW(b)->fraw[st][ty-16]=v;DX8_BLOCK_RAW(b)->fmask|=1UL<<(st*3+ty-16);}}
  if(w!=v){dx8_w32(o+4+j*8+4,w);vx_d3d_dx8_stat[DX8S_TSSX]++;}}
 return 0;
}
/* The DirectX 8 call. *error: the source offset of the failing command. */
/* .814 (board, .813 QUICK 4w on the VX855 and VX900: HarborBench pursuit with software vertex processing 4.8% and 10.4% slower with this
 * interface on: 9 times the DrawPrimitives2 calls, 1.4 times the engine packets, each smaller): how the runtime's calls come, to find why
 * it sends one draw a call. vx_d3d_dx8_call (QueryPhases 674-689): calls by their draws [0] none, [1] one, [2] 2-3, [3] 4-15, [4] 16 or
 * more; [5] stream 0 in user memory at the end; the call's flags [6] USERMEMVERTICES, [7] EXECUTEBUFFER, [8] SWAPVERTEXBUFFER, [9]
 * SWAPCOMMANDBUFFER, [10] REQVERTEXBUFSIZE, [11] REQCOMMANDBUFSIZE; [12] stream 0 the same buffer as at the end of the call before;
 * [13] a vertex offset not 0; [14] calls with a state command before their first draw; [15] indexed draws with base vertex 0 and
 * minimum index 0 (each draw's vertices at the buffer's start) */
uint32_t vx_d3d_dx8_call[16];
uint32_t vx_d3d_dx8_sz[4]; /* .815: the call's user-memory vertices: [0] their bytes summed in 64-byte units, [1] the most in one call; its commands: [2] summed in 64-byte units, [3] the most (QueryPhases 693-696) */
static void dx8_call_note(const dx8_run_t *r,const vx_ddi_dp2 *p,uint32_t draws,uint32_t state_first) {
 static uint32_t last_h,last_l;uint32_t *k=vx_d3d_dx8_call,j; /* .851 (38s, Ch4 1.7): the handle with its DirectDraw object (a handle alone repeats across programs) */
 {const uint32_t vb=(p->dwFlags&1)&&r->um_vs&&DX8_MFIT(p->dwVertexLength,r->um_vs)?p->dwVertexLength*r->um_vs:0,cb=p->dwCommandLength;
  vx_d3d_dx8_sz[0]+=vb>>6;if(vb>vx_d3d_dx8_sz[1])vx_d3d_dx8_sz[1]=vb;vx_d3d_dx8_sz[2]+=cb>>6;if(cb>vx_d3d_dx8_sz[3])vx_d3d_dx8_sz[3]=cb;}
 k[draws==0?0:draws==1?1:draws<4?2:draws<16?3:4]++;if(r->x->s0um)k[5]++;
 for(j=0;j<6;j++)if(p->dwFlags&(1UL<<j))k[6+j]++;
 {const uint32_t l=(uint32_t)r->c->local;if(!r->x->s0um&&r->x->s0h&&r->x->s0h==last_h&&l==last_l)k[12]++;last_h=r->x->s0um?0:r->x->s0h;last_l=l;}
 if(p->dwVertexOffset)k[13]++;if(state_first)k[14]++;
}
static uint32_t dx8_dp2(context_slot *c,const vx_ddi_dp2 *p,const vx_d3d_input *in0,vx_d3d_services *sv,dp2_source *src,uint32_t *error) {
 dx8_run_t r;uint32_t pos=0,rc=0,esrc=0,d0,sf;const uint8_t *cmd=in0->commands;const uint32_t bytes=in0->command_bytes;static dx8_ctx rec_keep;int rec_on=0; /* .810 (R-1): static (a dx8_ctx is large); one call at a time (the callback lock) */
 memset(&r,0,sizeof(r)); /* .883 (T882AB): S65 dumped (no gain) */
 r.c=c;r.x=dx8_of(c);r.p=p;r.src=src;r.sv=sv;r.cmd=cmd;r.um_vs=src->stride;dx8_nvsk=0; /* .851 (37h) */
 d0=vx_d3d_dx8_stat[DX8S_DRAW]+vx_d3d_dx8_stat[DX8S_DRAWIX]+vx_d3d_dx8_stat[DX8S_DRAW2]+vx_d3d_dx8_stat[DX8S_DRAWIX2]+vx_d3d_dx8_stat[DX8S_CLIPFAN];sf=0; /* .814 */
 vx_d3d_dx8_stat[DX8S_CALLS]++;
 /* the filter states the context was given before it was known to be a DirectX 8 one (calls with state commands alone) were kept as
  * they came: made DirectX 7's once */
 /* .801: only when a call did go through before (a context known at its first call holds the core's own defaults, which are not DirectX 8
  * values: the fix-up made its mip filter POINT until the program set one) */
 if(!(r.x->dx8&0x200)){r.x->dx8|=0x200;if(r.x->dx8&0x400){DX8_FIXUP(c);vx_d3d_dx8_stat[DX8S_FIXUP]++;}}
 *error=0;
 while(pos<bytes){
  uint32_t op,n,len=0,j;const uint8_t *q;
  if(bytes-pos<4){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;}
  op=cmd[pos];n=u16(cmd+pos+2);q=cmd+pos+4;r.src_cmd=pos;
  if(!sf&&(op==8||op==9||op==47||(op>=49&&op<=51))&&d0==vx_d3d_dx8_stat[DX8S_DRAW]+vx_d3d_dx8_stat[DX8S_DRAWIX]+vx_d3d_dx8_stat[DX8S_DRAW2]+vx_d3d_dx8_stat[DX8S_DRAWIX2]+vx_d3d_dx8_stat[DX8S_CLIPFAN])sf=1; /* .816: the opcode first */ /* .814: a state or stream command before the first draw */
  #define NEED(L) do{len=(L);if(len>bytes-pos-4){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;}}while(0)
  {const int rec_st=(r.x->dx8&0x100)&&(op==47||(op>=49&&op<=51)||op==56);rec_on=rec_st;if(rec_st)rec_keep=*r.x; /* .810 (review of .809, R-1): rec_keep and rec_on at the call's scope: a token that fails part-way (goto out) is undone at out: too */ /* E776 (outside audit of E768, HAL-7): a DirectX 8 state token (shader, stream source, indices) inside a state block being recorded is not applied to the live state (its commands are still checked and counted) */
  switch(op){
   case 47:NEED(n*4); /* SETVERTEXSHADER: an FVF code (even), or a declaration's handle (odd) */
    for(j=0;j<n;j++){uint32_t h=u32(q+j*4); /* .843 (REVIEW_841L2): every handle in order (each selection loads constants), not only the last */
     if(h!=r.x->vs||!r.x->mode){rc=DX8_FLUSH1(&r,&esrc);if(rc)goto out;dx8_vs_use(r.x,c->handle,h);}
     else if(r.x->mode==3){extern uint32_t vx_d3d_vs_on;const uint32_t vp=r.x->plan.vp;
      /* .852 (REVIEW_850C 40j): sent first only when the selection loads constants (the declaration's or the program's def): a game that
       * sets the same shader before each draw paid a segment each time */
      if(vx_d3d_vs_on&&r.used&&vp&&vp<=DX8_VPROGS&&(dx8_vp[vp-1].d.nconst||dx8_vp[vp-1].p.ndef)){rc=DX8_FLUSH1(&r,&esrc);if(rc)goto out;}dx8_vs_use(r.x,c->handle,h);}} /* .851 (REVIEW_850B 37h): the draws before sent first (the declaration's constants then overwrite nothing a failed send could need again) */ /* .830 (6g): the same programmable shader again: its declaration's constants loaded again, as Direct3D does at every SetVertexShader (its vertices are shaded as drawn: nothing to send first) */
    break;
   case 49:NEED(n*12);
    for(j=0;j<n;j++){uint32_t s=u32(q+j*12),h=u32(q+j*12+4),st=u32(q+j*12+8);
     if(s>15){vx_d3d_dx8_stat[DX8S_STREAMN]++;continue;}
     /* .816: streams 1-15 are read only while a draw is translated: a change is noted (dx8_chg_note) and the segment goes on; stream 0
      * ends a segment that holds a draw (its core call binds stream 0), else it is noted too. (Before: every change ended the segment,
      * so the command a failure names ran again with the state it had; the notes give that now.) Inside a state block being recorded
      * the change is undone after the command (rec_keep): nothing to note. */
     if(s){if(h!=r.x->sh[s]||st!=r.x->sst[s]){if(!rec_st){rc=dx8_chg_note(&r,s,3,&esrc);if(rc)goto out;}r.x->sh[s]=h;r.x->sst[s]=st;}continue;}
     if(r.x->s0um||h!=r.x->s0h||st!=r.x->s0stride){
      /* .900A (S168): taken inside the segment (the change noted first: a full set of notes sends the segment, and then it is the
       * no-draw case below) */
      if(r.draws&&!rec_st&&r.kind==1&&!r.x->s0um&&st==r.x->s0stride&&r.x->mode==1){rc=dx8_chg_note(&r,16,2,&esrc);if(rc)goto out;
       if(r.draws&&!dx8_rebind(&r)){rc=DX8_FLUSH2(&r,&esrc);if(rc)goto out;}else if(!r.draws)r.seg_set=r.seg_off=r.seg_need=r.seg_mk=0;}
      else if(r.draws){rc=DX8_FLUSH2(&r,&esrc);if(rc)goto out;}else{if(!rec_st){rc=dx8_chg_note(&r,16,2,&esrc);if(rc)goto out;}r.seg_set=r.seg_off=r.seg_need=r.seg_mk=0;}r.x->s0um=0;r.x->s0h=h;r.x->s0stride=st;}} /* .894 (CRITIQUE_R16A_890 R10-334): nothing drawn yet: the segment's placement (dx8_room puts it back after a state token's flush) cleared with stream 0's change, so a CLIPPEDTRIANGLEFAN does not flush against the old buffer's offset */
    break;
   case 50:NEED(n*8);
    for(j=0;j<n;j++){uint32_t s=u32(q+j*8),st=u32(q+j*8+4);
     if(s){vx_d3d_dx8_stat[DX8S_STREAMN]++;continue;}
     if(!r.x->s0um||st!=r.x->s0stride){if(r.draws){rc=DX8_FLUSH4(&r,&esrc);if(rc)goto out;}else{if(!rec_st){rc=dx8_chg_note(&r,16,4,&esrc);if(rc)goto out;}r.seg_set=r.seg_off=r.seg_need=r.seg_mk=0;}r.x->s0um=1;r.x->s0h=0;r.x->s0stride=st;}} /* .894 (R10-334) */
    break;
   case 51:NEED(n*8); /* .816: the index buffer is read only while a draw is translated (its indices copied into the token): noted, the segment goes on */
    if(n){uint32_t h=u32(q+(n-1)*8),st=u32(q+(n-1)*8+4);if(h!=r.x->ibh||st!=r.x->ibstride){if(!rec_st){rc=dx8_chg_note(&r,0,5,&esrc);if(rc)goto out;}r.x->ibh=h;r.x->ibstride=st;}}
    break;
   case 52:NEED(n*12);
    for(j=0;j<n;j++){if(u32(q+j*12+8)>DX8_MAXPRIM){vx_d3d_dx8_stat[DX8S_PAST]++;continue;} /* .830: past MaxPrimitiveCount (dx8_verts would wrap) */if(!r.x->mode){vx_d3d_dx8_stat[DX8S_VSDROP]++;continue;}vx_d3d_dx8_stat[DX8S_DRAW]++;
     if(r.x->mode==3)rc=dx8_vsdraw(&r,u32(q+j*12),(long long)u32(q+j*12+4),0,0,u32(q+j*12+8),&esrc); /* .829 */
     else if(r.x->mode==2)rc=dx8_gdraw(&r,&r.x->plan,u32(q+j*12),(long long)u32(q+j*12+4),u32(q+j*12+8),&esrc);
     else if(r.x->s0stride&&!DX8_MFIT(u32(q+j*12+4),r.x->s0stride)){vx_d3d_dx8_stat[DX8S_PAST]++;continue;}
     else rc=dx8_draw(&r,u32(q+j*12),u32(q+j*12+4)*r.x->s0stride,u32(q+j*12+8),&esrc);
     if(rc)goto out_flush;}
    break;
   case 59:NEED(n*12);
    for(j=0;j<n;j++){if(u32(q+j*12+8)>DX8_MAXPRIM){vx_d3d_dx8_stat[DX8S_PAST]++;continue;}
     if(r.x->mode==3){const uint32_t st=r.x->s0stride,bo=u32(q+j*12+4); /* .829: a byte offset into stream 0, a whole vertex */
      if(!st||bo%st){vx_d3d_dx8_stat[DX8S_VSDROP]++;continue;}vx_d3d_dx8_stat[DX8S_DRAW2]++;
      rc=dx8_vsdraw(&r,u32(q+j*12),(long long)(bo/st),0,0,u32(q+j*12+8),&esrc);if(rc)goto out_flush;continue;}
     if(r.x->mode!=1){vx_d3d_dx8_stat[DX8S_VSDROP]++;continue;}vx_d3d_dx8_stat[DX8S_DRAW2]++;
     rc=dx8_draw(&r,u32(q+j*12),u32(q+j*12+4),u32(q+j*12+8),&esrc);if(rc)goto out_flush;}
    break;
   case 53:NEED(n*24);
    for(j=0;j<n;j++){const uint8_t *e=q+j*24;if(u32(e+20)>DX8_MAXPRIM){vx_d3d_dx8_stat[DX8S_PAST]++;continue;}if(!r.x->mode){vx_d3d_dx8_stat[DX8S_VSDROP]++;continue;}vx_d3d_dx8_stat[DX8S_DRAWIX]++;if(!u32(e+4)&&!u32(e+8))vx_d3d_dx8_call[15]++; /* .814 */
     if(r.x->ibstride&&!DX8_MFIT(u32(e+16),r.x->ibstride)){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;}
     if(r.x->mode==3)rc=dx8_vsdraw(&r,u32(e),(long long)(int32_t)u32(e+4),1,u32(e+16)*r.x->ibstride,u32(e+20),&esrc); /* .829 */
     else if(r.x->mode==2)rc=dx8_gdrawix(&r,&r.x->plan,u32(e),(long long)(int32_t)u32(e+4),u32(e+8),u32(e+12),u32(e+16)*r.x->ibstride,u32(e+20),&esrc);
     else rc=dx8_drawix(&r,u32(e),(long long)(int32_t)u32(e+4)*r.x->s0stride,u32(e+8),u32(e+12),u32(e+16)*r.x->ibstride,u32(e+20),&esrc);
     if(rc)goto out_flush;}
    break;
   case 60:NEED(n*24);
    for(j=0;j<n;j++){const uint8_t *e=q+j*24;if(u32(e+20)>DX8_MAXPRIM){vx_d3d_dx8_stat[DX8S_PAST]++;continue;}
     if(r.x->mode==3){const uint32_t st=r.x->s0stride,bo=u32(e+4),is=r.x->ibstride; /* .829: byte offsets (the base into stream 0, a whole vertex; the indices') */
      if(!st||st>0x7FFFFFFFUL||(long)(int32_t)bo%(long)st||!is||u32(e+16)%is){ /* .837 (the advisor's ADDENDUM_836E G13): a stride of 2^31 or more is refused (INT_MIN / -1 below faulted) */vx_d3d_dx8_stat[DX8S_VSDROP]++;continue;}vx_d3d_dx8_stat[DX8S_DRAWIX2]++;
      rc=dx8_vsdraw(&r,u32(e),(long long)((int32_t)bo/(int32_t)st),1,u32(e+16),u32(e+20),&esrc);if(rc)goto out_flush;continue;}
     if(r.x->mode!=1){vx_d3d_dx8_stat[DX8S_VSDROP]++;continue;}vx_d3d_dx8_stat[DX8S_DRAWIX2]++;
     rc=dx8_drawix(&r,u32(e),(long long)(int32_t)u32(e+4),u32(e+8),u32(e+12),u32(e+16),u32(e+20),&esrc);if(rc)goto out_flush;}
    break;
   case 58:NEED(n*12);
    for(j=0;j<n;j++){if(r.x->mode!=1){vx_d3d_dx8_stat[DX8S_VSDROP]++;continue;}vx_d3d_dx8_stat[DX8S_CLIPFAN]++;
     rc=dx8_clipfan(&r,u32(q+j*12),u32(q+j*12+4),u32(q+j*12+8),&esrc);if(rc)goto out_flush;}
    break;
   case 45: /* CREATEVERTEXSHADER: handle, declaration size, code size, then both */
    for(j=0;j<n;j++){uint32_t h,ds,cs;if(bytes-pos-4<len+12){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;}
     h=u32(q+len);ds=u32(q+len+4);cs=u32(q+len+8);
     if(ds>bytes||cs>bytes||ds+cs>bytes-pos-4-len-12){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;}
     {dx8_vs v;
      dx8_vprog_free(c->handle,h); /* .830 (6h): a handle made again (as a fixed-function declaration too) gives up its program slot first */
      if(cs&&vx_d3d_vs_on){if(!dx8_vprog_make(c->handle,h,q+len+12,ds,q+len+12+ds,cs,&v)){rc=VX_D3D_INVALID;esrc=pos;vx_d3d_dx8_stat[DX8S_FAIL]++;goto out_flush;}} /* .829: a programmable shader (vs.1.1), run by the driver; .843 (10d): the table full fails the command (an empty shader stored, every draw with it left out unseen) */
      else if(cs||!dx8_decl_parse(q+len+12,ds,&v))memset(&v,0,sizeof(v)); /* a programmable shader while vs.1.1 is not offered (the runtime runs those itself) or a declaration no FVF vertex describes: nothing drawn with it */
      vx_d3d_dx8_stat[v.vp?DX8S_VSGATHER:!v.fvf?DX8S_VSDECL:v.direct?DX8S_VSFVF:DX8S_VSGATHER]++;if(!dx8_vs_set(c->handle,h,&v,0)){dx8_vprog_free(c->handle,h);rc=VX_D3D_INVALID;esrc=pos;vx_d3d_dx8_stat[DX8S_FAIL]++;goto out_flush;}
      if(h==r.x->vs){rc=DX8_FLUSH1(&r,&esrc);if(rc)goto out;dx8_vs_use(r.x,c->handle,h);}}
     len+=12+ds+cs;}
    break;
   case 46:NEED(n*4);{int bnd=0;for(j=0;j<n&&!bnd;j++)if(u32(q+j*4)==r.x->vs)bnd=1; /* .862 (SPD861, REVIEW_860F 67t): the queued draws are the bound shader's (SETVERTEXSHADER flushes on a change), so deleting another changes none of them: no flush */
    if(bnd){rc=DX8_FLUSH11(&r,&esrc);if(rc)goto out;}}
    for(j=0;j<n;j++){dx8_vprog_free(c->handle,u32(q+j*4)); /* .829 */
     (void)dx8_vs_set(c->handle,u32(q+j*4),0,1);if(u32(q+j*4)==r.x->vs)dx8_vs_use(r.x,c->handle,r.x->vs);}
    break;
   case 48:case 57: /* shader constants: register, count, then count float4s */
    for(j=0;j<n;j++){uint32_t k2,r0;if(bytes-pos-4<len+8){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;}r0=u32(q+len);k2=u32(q+len+4);
     if(k2>(bytes-pos-4-len-8)/16){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;}
     if(op==48&&!(r.x->dx8&0x100)){uint32_t i2;if(r0<VX_VS_NC){rc=dx8_vsk_note(&r,r0,k2<VX_VS_NC-r0?k2:VX_VS_NC-r0,&esrc);if(rc)goto out;} /* .851 (37h) */ /* .829: the vertex shader's constants c0-c95 (the draws already shaded keep the values they were shaded with) */
      for(i2=0;i2<k2&&r0<VX_VS_NC&&i2<VX_VS_NC-r0;i2++)memcpy(r.x->vsc[r0+i2],q+len+8+i2*16,16);} /* .830 (6i): register + count never wraps */
     if(op==57&&vx_d3d_ps_on&&!(r.x->dx8&0x100)){uint32_t i2; /* .805: the pixel shader's constants c0-c7 (the draws before them sent first) */
      rc=DX8_FLUSH11(&r,&esrc);if(rc)goto out;r.tpl|=2; /* .809: the template is built with them */
      for(i2=0;i2<k2&&r0<8&&i2<8-r0;i2++){dx8_psk_put(c->core.psk[r0+i2],q+len+8+i2*16);if(c->core.ps.on&&(c->core.ps.defmask&(1UL<<(r0+i2))))r.x->ps_g=0;}} /* .830 (6i): no wrap; .862 (REVIEW_861_FRESH 66a): a def register of the set shader written over: the next SETPIXELSHADER of it reloads its def values (SPD861's skip does not apply) */
     len+=8+k2*16;}
    break;
   case 54: /* CREATEPIXELSHADER: handle, code size, code. .805: compiled for the engine (vx_d3d_ps.inc) and kept by handle */
    for(j=0;j<n;j++){uint32_t cs,h;if(bytes-pos-4<len+8){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;}h=u32(q+len);cs=u32(q+len+4);
     if(cs>bytes-pos-4-len-8||(cs&3)){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;} /* .900L (R18_900K G05 B5): a code size that is not whole tokens refused (as the vertex path does) */
     if(vx_d3d_ps_on){uint32_t i2;dx8_pshader *e=0; /* .810 (review of .809, PS-2): compiled from the command itself, whole (the copy was cut at
      * 256 tokens, inside a long comment: the rest taken as instructions); the compiler passes comments over at instruction boundaries */
      e=dx8_ps_find(c->handle,h); /* .862 (66h) */
      for(i2=0;!e&&i2<DX8_PSHADERS;i2++)if(!dx8_psx_h[i2])e=&dx8_pss[i2];
      if(!e){vx_d3d_dx8_stat[DX8S_FAIL]++;vx_d3d_dx8_ps_full++;len+=8+cs;continue;} /* .824: the table full: not kept (a SETPIXELSHADER of it leaves its draws out, reason 10); the call is not failed (below) */
      dx8_ps_gen++;e->ctx=c->handle;e->handle=h;dx8_psx_ctx[e-dx8_pss]=c->handle;dx8_psx_h[e-dx8_pss]=h; /* .862 (66h) */(void)vx_d3d_ps_compile((const uint32_t*)(q+len+8),cs/4,&e->ps);vx_d3d_dx8_ps[e->ps.ok?0:1]++;
      /* .824 (board, VX900, .823B: VXDX8 PS's texcoord shader, refused here as .810 made it, and Direct3D 8 stopped the program: its own
       * deliberate fault on a failed CREATEPIXELSHADER; .810-.823B never ran with pixel shaders offered until .823 turned them on at boot):
       * the command is never failed. A shader the engine cannot draw is kept as not drawable, as .805 did: its draws are left out and
       * counted, and ValidateDevice answers CONFLICTINGSTATE while it is set (vx_d3d_core.c), which is how a Direct3D 8 program asks */
      if(!e->ps.ok){vx_d3d_dx8_ps[2]=e->ps.why;ps_refused(&e->ps);ps_keep((const uint32_t*)(q+len+8),cs/4,&e->ps);}}
     else vx_d3d_dx8_stat[DX8S_PSDROP]++;
     len+=8+cs;}
    break;
   case 55:NEED(n*4); /* DELETEPIXELSHADER */
    if(vx_d3d_ps_on){int bnd=0;for(j=0;j<n&&!bnd;j++)if(r.x->ps&&u32(q+j*4)==r.x->ps)bnd=1; /* .862 (SPD861, REVIEW_860F 67t): a shader not bound: nothing drawn changes (the draws keep their own copy), no flush */
     if(bnd){rc=DX8_FLUSH11(&r,&esrc);if(rc)goto out;r.tpl|=2;}
     dx8_ps_gen++; /* .861 (SPD861) */
    for(j=0;j<n;j++){uint32_t h=u32(q+j*4),i2;for(i2=0;i2<DX8_PSHADERS;i2++)if(dx8_psx_h[i2]==h&&dx8_psx_ctx[i2]==c->handle)dx8_ps_clear(i2); /* .862 (66h) */
      if(h&&h==r.x->ps){r.x->ps=0;c->core.ps.on=0;}}}
    break;
   case 56:NEED(n*4); /* SETPIXELSHADER: 0 is the fixed-function stages again */
    /* .861 (SPD861, REVIEW_860A speed 1): the shader already set, its record (and DEF constants) unchanged since: nothing to flush or set */
    if(vx_d3d_ps_on&&!(r.x->dx8&0x100)&&n&&r.x->ps_g==dx8_ps_gen){uint32_t j2,h0=u32(q+(n-1)*4),same=h0==r.x->ps_set&&(h0?c->core.ps.on!=0:!c->core.ps.on);for(j2=0;j2+1<n&&same;j2++)if(u32(q+j2*4)!=h0)same=0;if(same){r.x->ps=h0;break;}} /* .862 (66a): r.x->ps as the old path leaves it (PS off wrote another handle there) */
    if(vx_d3d_ps_on&&!(r.x->dx8&0x100)){rc=DX8_FLUSH11(&r,&esrc);if(rc)goto out;r.tpl|=2;}
    for(j=0;j<n;j++){uint32_t h=u32(q+j*4);r.x->ps=h;
     if(!vx_d3d_ps_on){if(h)vx_d3d_dx8_stat[DX8S_PSDROP]++;continue;}
     if(r.x->dx8&0x100)continue; /* (inside a state block being recorded: not applied) */
     r.x->ps_g=dx8_ps_gen;r.x->ps_set=h; /* .861 (SPD861) */
     if(!h){c->core.ps.on=0;continue;}
     {uint32_t k2;dx8_pshader *e=dx8_ps_find(c->handle,h); /* .862 (66h) */
      if(!e){memset(&c->core.ps,0,sizeof(c->core.ps));c->core.ps.on=1;c->core.ps.why=10;continue;} /* a handle never created: its draws are left out */
      c->core.ps=e->ps;c->core.ps.on=1;vx_d3d_dx8_ps[3]++;
      for(k2=0;k2<8;k2++)if(e->ps.defmask&(1UL<<k2))dx8_psk_put(c->core.psk[k2],(const uint8_t*)e->ps.def[k2]);}} /* its def values are the constants' from now */
    break;
   case 66:NEED(n*20);break; /* ADDDIRTYRECT */
   case 67:NEED(n*28);break; /* ADDDIRTYBOX */
   case 64:NEED(n*24); /* BUFFERBLT: dest handle, source handle, dest offset, source range (offset, size), flags */
    rc=DX8_FLUSH11(&r,&esrc);if(rc)goto out;
    for(j=0;j<n;j++){const uint8_t *e=q+j*24;DDRAWI_DDRAWSURFACE_LCL *d=dx8_buf_get(c,u32(e)),*s=dx8_buf_get(c,u32(e+4));
     uint32_t doff=u32(e+8),so=u32(e+12),sz=u32(e+16),da,sa;
     if(!d||!s){rc=VX_D3D_INVALID;esrc=pos;goto out;}
     da=surface_bytes(d);sa=surface_bytes(s);
     if(so>sa||sz>sa-so||doff>da||sz>da-doff){rc=VX_D3D_INVALID;esrc=pos;goto out;}
     if(sz&&(!d->lpGbl->fpVidMem||!s->lpGbl->fpVidMem||IsBadWritePtr((void*)(d->lpGbl->fpVidMem+doff),sz)||IsBadReadPtr((const void*)(s->lpGbl->fpVidMem+so),sz))){rc=VX_D3D_INVALID;esrc=pos;goto out;} /* .818 (findings after VXCRACK, lower items): the destination must be writable here and the source readable (a buffer with no memory, or one this process cannot write, was copied into blindly) */
     memmove((uint8_t*)d->lpGbl->fpVidMem+doff,(const uint8_t*)s->lpGbl->fpVidMem+so,sz);
     vx_d3d_dx8_stat[DX8S_BUFBLT]++;}
    break;
   /* .810 (review of .809, section 2): MULTIPLYTRANSFORM (65) deleted: Direct3D 8 multiplies the transforms itself for this (non-pure) device
    * (VXDX8 11 on .808: MultiplyTransform drawn right, the command never seen); were it sent, it is refused as every unknown DirectX 8 command */
   case 39: /* STATESET: copied; a state block recorded with DirectX 8 commands in it is not this layer's (counted: the non-pure runtime keeps its own) */
    NEED(n*12);rc=dx8_copy(&r,op,n,q,len,&esrc);if(rc)goto out;
    /* .900L (R18_900K G05 B8): an END earlier in the same token: the token sent to the core before the apply's or capture's raw filters are
     * read (the core ends the block when it runs the token; read first, a block ended here had not taken its filters yet) */
    {int ended=0,sent=0;
    for(j=0;j<n;j++){uint32_t o2=u32(q+j*12);if(o2==0)r.x->dx8|=0x100;else if(o2==1){r.x->dx8&=~0x100UL;ended=1;}
     else if((o2==3||o2==4)&&(r.x->dx8&0x800)&&!(r.x->dx8&0x100)){if(ended&&!sent){rc=DX8_FLUSH11(&r,&esrc);if(rc)goto out;sent=1;}dx8_blk_raw(&r,o2,u32(q+j*12+4));}}} /* .853 (review of .853): an apply or a capture while only guessed */ /* .820 (B7): the recording bit only once the copy is taken (it was changed before a copy that could fail) */
    if((r.x->dx8&0x800)&&(r.x->dx8&0x100)){rc=DX8_FLUSH11(&r,&esrc);if(rc)goto out;} /* .851 (REVIEW_850B 37t): a context only guessed a DirectX 8 one: the BEGIN taken to the core at once, so a filter state after it is kept for the block (DX8_REC_SLOT asks the core) */
    break;
   default:
    if(op>=45&&op<=67){vx_d3d_dx8_stat[op==61||op==62?DX8S_PATCH:DX8S_UNKNOWN]++;rc=VX_D3D_UNSUPPORTED;esrc=pos;goto out_flush;}
    if(dx8_is_draw7(op)){rc=VX_D3D_INVALID;esrc=pos;vx_d3d_dx8_stat[DX8S_UNKNOWN]++;goto out_flush;} /* a DirectX 7 draw in a DirectX 8 context: no source to read */
    len=dx8_dx7_len(op,n,q,bytes-pos-4);
    /* .810 (review of .809, section 2): a command with no length this layer knows (EXT, 37, or a code no runtime sends) goes back to the
     * runtime's parser as the core sends one (UNPARSED at its offset, the commands before it drawn first). It was given to the core with the
     * whole rest of the buffer, which read the DirectX 8 commands after it with DirectX 7 layouts; VXDX8 never reached it */
    if(len==0xFFFFFFFFUL){vx_d3d_dx8_stat[DX8S_UNKNOWN]++;rc=VX_D3D_UNPARSED;esrc=pos;goto out_flush;}
    if(len>=0xFFFFFFFEUL||len>bytes-pos-4){rc=VX_D3D_INVALID;esrc=pos;goto out_flush;}
    if(r.x->dx8&0x100)vx_d3d_dx8_stat[DX8S_REC]+=(op!=39);
    rc=dx8_copy(&r,op,n,q,len,&esrc);if(rc)goto out;
    break;
  }
  if(rec_st){*r.x=rec_keep;rec_on=0;vx_d3d_dx8_stat[DX8S_REC]++;}}
  #undef NEED
  pos+=4+len;
 }
 rc=DX8_FLUSH9(&r,&esrc);
 out:
 if(rec_on){*r.x=rec_keep;rec_on=0;vx_d3d_dx8_stat[DX8S_REC]++;} /* .810 (R-1): a recorded token that failed part-way: the context's values as before it */
 if(rc)dx8_chg_undo(&r,esrc); /* .816: the sources as the failing command had them */
 if(rc){if(DX8_REC_SLOT(r.c)>=0)r.x->dx8|=0x100UL;else r.x->dx8&=~0x100UL;} /* .872 (CRITIQUE_R10_869 R10-2): the recording mark as the core
  * has it (a failed segment at or before a BEGIN's token left it set for good, every later shader and stream token taken as recorded) */
 if(vx_d3d_ftprof) dx8_call_note( /* .886 (S116; T887 a win: .888) */&r,p,vx_d3d_dx8_stat[DX8S_DRAW]+vx_d3d_dx8_stat[DX8S_DRAWIX]+vx_d3d_dx8_stat[DX8S_DRAW2]+vx_d3d_dx8_stat[DX8S_DRAWIX2]+vx_d3d_dx8_stat[DX8S_CLIPFAN]-d0,sf); /* .814 */
 vx_d3d_seg_end(); /* .809 (O1): the call's end: the template's T&L mark ended, nothing kept for the next call */
 if(rc)*error=esrc;else *error=0;
 src->args=p;
 return rc;
 out_flush: /* a command this layer refuses: the commands before it drawn first; their failure, if they fail, is the one reported */
 {uint32_t e0=esrc,r2=DX8_FLUSH12(&r,&esrc);if(r2)rc=r2;else esrc=e0;}
 goto out;
}
/* ---- GetDriverInfo2 ---- */
#pragma pack(push,4)
typedef struct {DWORD dwReserved,dwMagic,dwType,dwExpectedSize;} vx_gdi2;
typedef struct {
 DWORD DeviceType,AdapterOrdinal,Caps,Caps2,Caps3,PresentationIntervals,CursorCaps,DevCaps,PrimitiveMiscCaps,RasterCaps,ZCmpCaps,
  SrcBlendCaps,DestBlendCaps,AlphaCmpCaps,ShadeCaps,TextureCaps,TextureFilterCaps,CubeTextureFilterCaps,VolumeTextureFilterCaps,
  TextureAddressCaps,VolumeTextureAddressCaps,LineCaps,MaxTextureWidth,MaxTextureHeight,MaxVolumeExtent,MaxTextureRepeat,
  MaxTextureAspectRatio,MaxAnisotropy;
 float MaxVertexW,GuardBandLeft,GuardBandTop,GuardBandRight,GuardBandBottom,ExtentsAdjust;
 DWORD StencilCaps,FVFCaps,TextureOpCaps,MaxTextureBlendStages,MaxSimultaneousTextures,VertexProcessingCaps,MaxActiveLights,
  MaxUserClipPlanes,MaxVertexBlendMatrices,MaxVertexBlendMatrixIndex;
 float MaxPointSize;
 DWORD MaxPrimitiveCount,MaxVertexIndex,MaxStreams,MaxStreamStride,VertexShaderVersion,MaxVertexShaderConst,PixelShaderVersion;
 float MaxPixelShaderValue;
} vx_caps8;
#pragma pack(pop)
typedef char vx_caps8_size[sizeof(vx_caps8)==212?1:-1]; /* sizeof(D3DCAPS8): D3DCAPS9 up to PixelShader1xMaxValue */
typedef char vx_gdi2_size[sizeof(vx_gdi2)==16?1:-1];
static DWORD get_driver_info(LPDDHAL_GETDRIVERINFODATA p);
/* D3DCAPS8 from this HAL's DirectX 7 description (the device description and the extended caps, as D3D8.DLL itself made them from it under
 * the DirectX 7 DDI), plus what the DirectX 8 DDI adds: one stream, 16-bit indices, no shaders */
static void dx8_caps(vx_caps8 *k) {
 vx_ddi_extended e;DDHAL_GETDRIVERINFODATA q;const vx_ddi_desc *h=&global_caps.hwCaps;const D3DPRIMCAPS *t=&h->dpcTriCaps;
 static const uint8_t b[8]={0x89,0xAB,0,0xA0,0xC9,5,0x41,0x29};
 const int no_tnl=dx8_fpu_no_tnl(); /* .875 (CRITIQUE_R10_872 R10-41): decided before anything is copied (it was asked after get_driver_info) */
 memset(&e,0,sizeof(e));memset(&q,0,sizeof(q));q.dwSize=sizeof(q);q.guidInfo.Data1=0x7DE41F80UL;q.guidInfo.Data2=0x9D93;q.guidInfo.Data3=0x11D0;memcpy(q.guidInfo.Data4,b,8);
 q.dwExpectedSize=sizeof(e);q.lpvData=&e;get_driver_info(&q);
 memset(k,0,sizeof(*k));
 k->DeviceType=1;k->Caps2=0x00080000UL|0x00020000UL; /* D3DDEVTYPE_HAL; D3DCAPS2_CANRENDERWINDOWED, FULLSCREENGAMMA (DirectDraw's PRIMARYGAMMA) */
 k->PresentationIntervals=0x8000000FUL; /* IMMEDIATE, ONE .. FOUR: what DirectDraw's FLIPNOVSYNC and FLIPINTERVAL give the DirectX 7 DDI's device */
 /* .807 (board, .806B VXNOSYNC 9b and VXDX8's caps; five outside answers, one traced in the retail DirectX 8.1 runtime 4.08.01.0881):
  * for a DirectX 8 DDI driver D3D8.DLL ignores PresentationIntervals and rebuilds it from this Caps2, read as DirectDraw's caps2
  * (FLIPNOVSYNC 0x00400000 gives IMMEDIATE, FLIPINTERVAL 0x00200000 TWO-FOUR; ONE always), then masks those bits out of the program's
  * Caps2. Without them (.804-.806B) every Direct3D 8 program got ONE only: IMMEDIATE came to Flip as interval 1, never NOVSYNC. The
  * bits are the ones DirectDraw itself was given (dddrv.c: set only when the flip chain is verified), and the scan-line bit too
  * (DDCAPS_READSCANLINE = D3DCAPS_READ_SCANLINE, set only when GetScanLine is offered), so both reports always agree. */
 {uint32_t c=0,c2=0;dx8_dd_caps(&c,&c2);k->Caps|=c&0x00020000UL;k->Caps2|=c2&0x00600000UL;}
 k->DevCaps=h->dwDevCaps;
 /* .820 (outside review of 818B, B6): a process whose floating point is emulated is offered no hardware T&L (the driver's T&L is SSE2 only):
  * Direct3D 8 then does the T&L itself for it. The check here (the caps are asked before any device is made), the program's x87 state saved */
 if(no_tnl)k->DevCaps&=~0x10000UL; /* (vx_d3d_hal.c) */ k->PrimitiveMiscCaps=t->dwMiscCaps|0x80UL|0x800UL; /* + D3DPMISCCAPS_COLORWRITEENABLE, BLENDOP: DirectX 8's bits for what the core draws (v10.295, v10.304) */
 k->RasterCaps=t->dwRasterCaps&(no_tnl?~0x10000UL:~0UL); /* .875 (R10-41): no FOGRANGE without the driver's T&L (the runtime's range fog is its own) */k->ZCmpCaps=t->dwZCmpCaps;k->SrcBlendCaps=t->dwSrcBlendCaps;
 k->DestBlendCaps=t->dwDestBlendCaps;k->AlphaCmpCaps=t->dwAlphaCmpCaps;k->ShadeCaps=t->dwShadeCaps;k->TextureCaps=t->dwTextureCaps;
 k->TextureFilterCaps=t->dwTextureFilterCaps&0x07070700UL; /* the DirectX 8 bits (MIN, MIP, MAG); the DirectX 5 ones (NEAREST .. LINEARMIPLINEAR) are not DirectX 8's */
 /* D3DPTEXTURECAPS_MIPMAP (0x4000, DirectX 8's own bit) is already in the DirectX 7 caps (v10.456); a cube map's levels are not sampled
  * (no MIPCUBEMAP), so the cube filter caps carry no mip filters */
 k->CubeTextureFilterCaps=(t->dwTextureCaps&0x800)?k->TextureFilterCaps&~0x00030000UL:0;
 k->TextureAddressCaps=t->dwTextureAddressCaps;
 k->LineCaps=0x1F; /* TEXTURE ZTEST BLEND ALPHACMP FOG: lines draw with every triangle state (v10.201) */
 k->MaxTextureWidth=e.dwMaxTextureWidth;k->MaxTextureHeight=e.dwMaxTextureHeight;k->MaxTextureRepeat=e.dwMaxTextureRepeat;
 k->MaxTextureAspectRatio=e.dwMaxTextureAspectRatio;k->MaxAnisotropy=e.dwMaxAnisotropy;k->MaxVertexW=e.dvMaxVertexW;
 k->GuardBandLeft=e.dvGuardBandLeft;k->GuardBandTop=e.dvGuardBandTop;k->GuardBandRight=e.dvGuardBandRight;k->GuardBandBottom=e.dvGuardBandBottom;
 k->ExtentsAdjust=e.dvExtentsAdjust;k->StencilCaps=e.dwStencilCaps;k->FVFCaps=e.dwFVFCaps;k->TextureOpCaps=e.dwTextureOpCaps;
 k->MaxTextureBlendStages=e.wMaxTextureBlendStages;k->MaxSimultaneousTextures=e.wMaxSimultaneousTextures;
 k->VertexProcessingCaps=e.dwVertexProcessingCaps;k->MaxActiveLights=e.dwMaxActiveLights;k->MaxUserClipPlanes=e.wMaxUserClipPlanes;
 k->MaxVertexBlendMatrices=e.wMaxVertexBlendMatrices;k->MaxPointSize=1.0f;
 if(no_tnl){k->VertexProcessingCaps=0;k->MaxActiveLights=0;} /* .875 (R10-41): no hardware vertex processing offered, none of its caps either */
 k->MaxPrimitiveCount=DX8_MAXPRIM;k->MaxVertexIndex=0x00FFFFFFUL; /* drawn in pieces; 32-bit index buffers: any range (wide ones gathered) */
 k->MaxStreams=16;k->MaxStreamStride=256; /* fixed-function declarations over any streams (gathered) */
 if(vx_d3d_ps_on){k->PixelShaderVersion=0xFFFF0101UL;k->MaxPixelShaderValue=16.0f; /* .870 (REVIEW_868B 79c, T868 VXDX8 PS case 14: 4, 8, 16, -4, -8, -16 kept on the C7, the Nano and the VX900: symmetric to 16) */ /* .868 (REVIEW_867B 77c, T867 VXDX8's range probe: the engine keeps at least 16 positive and 4 negative between instructions, both chips, both modes): the smaller proven magnitude */ /* .805: ps.1.1 (VXREG PS ON) */
  /* .858: ps.1.1's four t registers (texm3x3 reads t0-t3): four textures at once and four coordinate sets offered to Direct3D 8 with pixel
   * shaders (Direct3D 8 sizes a pixel shader's t registers by MaxSimultaneousTextures). .859: four blend stages too (T858: stage 3's
   * texture never reached the driver). .860's test switch BLEND4 answered it (T860: with three, both texm3x3tex cases left out, reason
   * 400): four, hard-coded in .861; a fourth active
   * fixed-function stage is drawn with three, ValidateDevice saying TOOMANYOPERATIONS */
  /* .885 (the owner): the override to four removed: GetDriverInfo answers four stages, textures and coordinate sets for both interfaces (FVFCaps 4 there too) */}
 if(vx_d3d_vs_on&&!no_tnl&&tnl_offer_sys()){k->VertexShaderVersion=0xFFFE0101UL; /* .894 (CRITIQUE_R16A_890 R10-335): and only with the driver's T&L offered (no_tnl says only the FPU's verdict: with ACCEL_D3D_TNL 0 vs.1.1 was offered on a device without HWTRANSFORMANDLIGHT) */k->MaxVertexShaderConst=VX_VS_NC;} /* .829: vs.1.1, c0-c95, run by the driver (VXREG VS ON); .888 (CRITIQUE_R15B_888 R10-290): not on a device without the driver's T&L (no hardware vertex processing: the shaders are the runtime's) */
}
#define DX8_NFMT 19 /* .826: 16 + Q8W8V8U8, V16U16, A2W10V10U10 */
/* the DirectX 8 format list: the DirectX 7 texture list in DirectX 8's codes, the two display formats this HAL renders to, the depth formats */
static void dx8_format(uint32_t i,DDPIXELFORMAT *f) {
 /* D3DFORMAT_OP: TEXTURE 1, CUBETEXTURE 4, OFFSCREEN_RENDERTARGET 8, SAME_FORMAT_RENDERTARGET 0x10, ZSTENCIL 0x40, ..ARBITRARY_COLOR_DEPTH
  * 0x80, SAME_FORMAT_UP_TO_ALPHA_RENDERTARGET 0x100, DISPLAYMODE 0x400, 3DACCELERATION 0x800, BUMPMAP 0x10000 */
 static const DWORD code[DX8_NFMT]={21,22,23,25,26,24,50,0x31545844UL,0x33545844UL,0x35545844UL,60,61,62,63,64,67,80,75,71};
 const DWORD cube=4,rt=0x10; /* .810: render targets in textures always on */DWORD ops=0;
 memset(f,0,sizeof(*f));f->dwSize=sizeof(*f);f->dwFlags=DDPF_D3DFORMAT;if(i>=DX8_NFMT)return;
 f->dwFourCC=code[i];
 if(i<=9)ops=1|cube;
 if(i==0)ops|=rt|0x100;                 /* A8R8G8B8: a render target with the X8R8G8B8 display (v10.459) */
 if(i<=2)ops|=0x8;                      /* .888 (CRITIQUE item R10-294): A8R8G8B8, X8R8G8B8 and R5G6B5 also OFFSCREEN_RENDERTARGET: a render-target texture in
                                         * any of them under either display depth (vx_d3d_targets_valid takes RGB565 and the 8888 targets whatever the display); with
                                         * only SAME_FORMAT, CheckDeviceFormat(X8R8G8B8 display, RENDERTARGET, TEXTURE, R5G6B5) failed: "missing D3DFMT_R5G6B5" */
 if(i==1||i==2)ops|=0x400|0x800|0x10;   /* X8R8G8B8, R5G6B5: display modes with 3D, and render targets in the display's own format (the back buffer; Direct3D 8 refuses the device without it) */
 if(i>=10&&i<=15)ops=1|0x10000UL;       /* the bump formats (.826: six: 3DMark 2001 with pixel shaders asks for a signed normal map) (VX_F_BUMP with VX_F_STAGES: the count below leaves them out otherwise) */
 if(i>=16&&i<=18)ops=0x40|0x80;         /* D16, D24S8, D32: with either colour depth (vx_d3d_targets_valid ties none) */
 f->dwRBitMask=ops;                    /* dwOperations. E782 (board, E780: with the interface on Direct3D 8 answered GetDeviceCaps with
  * D3DERR_NOTAVAILABLE and made no device): the operations were written into dwRGBBitCount, which in this structure's DirectX 8 form is
  * dwPrivateFormatBitCount; dwOperations shares dwRBitMask's place (DirectDraw's own code reads it at offset 16: test [f + 10h], 1000h,
  * D3DFORMAT_OP_PIXELSIZE). Every format came out with no operation: no display mode format, so no HAL device */
}
static int dx8_fmt_index(uint32_t k) {return k<DX8_NFMT?(int)k:-1;} /* .892 (R10-353): the bump formats always offered */
static uint32_t dx8_nfmt_now(void) {return DX8_NFMT;}
/* GUID_GetDriverInfo2 (GUID_DDStereoMode's value: dwMagic 0xFFFFFFFF tells them apart). Returns 1 when answered. */
static int dx8_gdi2(LPDDHAL_GETDRIVERINFODATA p) {
 vx_gdi2 *g=(vx_gdi2*)p->lpvData;
 if(!vx_d3d_dx8_on||!g||p->dwExpectedSize<sizeof(*g)||IsBadReadPtr(g,sizeof(*g))||g->dwMagic!=0xFFFFFFFFUL)return 0;
 vx_d3d_dx8_stat[DX8S_GDI2]++;
 {const uint32_t bsz=g->dwExpectedSize<sizeof(*g)?(uint32_t)sizeof(*g):g->dwExpectedSize; /* .883 (R10-187): the buffer is the size the GetDriverInfo2 header gives (dwExpectedSize of the call is the outer structure's); every write tested with IsBadWritePtr */
 p->dwActualSize=0;p->ddRVal=DDERR_CURRENTLYNOTAVAIL;
 if(g->dwType==1){vx_caps8 k;uint32_t n=bsz<sizeof(k)?bsz:sizeof(k); /* GETD3DCAPS8: the caps over the whole buffer, header included */
  dx8_caps(&k);if(IsBadWritePtr(p->lpvData,n))return 1;memcpy(p->lpvData,&k,n);p->dwActualSize=n;p->ddRVal=DD_OK;vx_d3d_dx8_stat[DX8S_CAPS8]++;return 1;}
 if(g->dwType==2&&bsz>=24&&!IsBadWritePtr(p->lpvData,24)){ /* E775 (outside audit, HAL-10): the words past the 16-byte head tested before they are touched (types 2-4) */((DWORD*)p->lpvData)[4]=dx8_nfmt_now();p->dwActualSize=24;p->ddRVal=DD_OK;return 1;} /* GETFORMATCOUNT */
 if(g->dwType==3&&bsz>=20+sizeof(DDPIXELFORMAT)&&!IsBadWritePtr(p->lpvData,20+sizeof(DDPIXELFORMAT))){uint32_t i=((DWORD*)p->lpvData)[4];int k=dx8_fmt_index(i); /* GETFORMAT */
  if(i>=dx8_nfmt_now()||k<0){p->ddRVal=DDERR_INVALIDPARAMS;return 1;}
  dx8_format((uint32_t)k,(DDPIXELFORMAT*)((uint8_t*)p->lpvData+20));p->dwActualSize=20+sizeof(DDPIXELFORMAT);p->ddRVal=DD_OK;vx_d3d_dx8_stat[DX8S_FMT]++;return 1;}
 if(g->dwType==4&&bsz>=20&&!IsBadReadPtr(p->lpvData,20)){vx_d3d_dx8_stat[DX8S_DXVER]++;dx8_pid_mark();vx_d3d_dx8_stat[DX8S_LASTVER]=((DWORD*)p->lpvData)[4];p->dwActualSize=bsz<24?bsz:24;p->ddRVal=DD_OK;return 1;} /* DXVERSION */
 }
 /* GETD3DCAPS9 (0x10), GETDDIVERSION (0x23), queries, extended modes, multisample levels: not this DirectX 8 level driver's: the DirectX 9
  * runtime takes it as one */
 vx_d3d_dx8_stat[DX8S_GDI2NO]++;
 return 1;
}
#undef u32
#undef u16
