/* Portable legacy Direct3D DP2 core, independently implemented from the
 * Microsoft DDI documentation listed in docs/DDI_REFERENCES.md. MIT, 2026. */
#ifndef VX_D3D_CORE_H
#define VX_D3D_CORE_H
#include "vx_native3d.h"
#define VX_D3D_RS 256
/* .892 (CRITIQUE_R16B_890 R10-353): the VX_F_ feature bits gone with vx_d3d_feat (every feature always on) */
#define VX_D3D_RS_BLENDOP 171 /* v10.304: Direct3D 8's D3DRS_BLENDOP (1 ADD, 2 SUBTRACT, 3 REVSUBTRACT, 4 MIN, 5 MAX; 0 = ADD), set by the OpenGL ICD */
#define VX_D3D_RS_BLENDFACTOR 193 /* v10.304: Direct3D 9's D3DRS_BLENDFACTOR (ARGB) for blend factors 14-17, set by the ICD */
#define VX_D3D_RS_LOGICOP 255
#define VX_D3D_RS_LEGACY_TB 254 /* .600: not a Direct3D state: 1 while stage 0's operations were last set by D3DRENDERSTATE_TEXTUREMAPBLEND (vx_d3d_core.c legacy_rs); kept in the state so the context's size is as recorded streams have it */
#define VX_D3D_TSS_CARG0 26  /* v10.304: Direct3D 8's COLORARG0 / ALPHAARG0, for D3DTOP_LERP (26) on stage 0 (the ICD) */
#define VX_D3D_TSS_AARG0 27
#define VX_D3D_TSS_DOT3RGB 29 /* v10.317: the ICD's GL_DOT3_RGB: DOTPRODUCT3 (24) into colour only, alpha by the stage's ALPHAOP */
#define VX_D3D_TSS_CSCALE 30 /* v10.304: the ICD's result scale of a stage, 0 / 1 = x2 / 2 = x4 (colour, alpha) */
#define VX_D3D_TSS_ASCALE 31 /* v10.295: the OpenGL ICD's logic op (0 off, 0x10 | the 4-bit truth table of S 1100 D 1010); never set by DP2 */
#define VX_D3D_STAGES 8
#define VX_D3D_TSS 32
/* .852 (849I 36j): state blocks from one pool shared by the contexts (8 a context before: the ninth BeginStateBlock was UNSUPPORTED, and
 * every context carried 18 KB of blocks). A block is a context's while its owner's blk_id is the one it was recorded under. */
#define VX_D3D_BLOCK_POOL 128
#define VX_D3D_INVALID 0x80070057UL
#define VX_D3D_UNSUPPORTED 0x80004001UL
#define VX_D3D_UNPARSED 0x88760BB8UL
#define VX_D3D_SURFACELOST 0x887601C2UL
#define VX_D3D_STILLDRAWING 0x8876021CUL
#define VX_D3D_CONTEXT_BAD 0x00000200UL
#define VX_D3D_WRONGTEXTUREFORMAT (0x88760000UL|2072UL)
#define VX_D3D_COLOROP (0x88760000UL|2073UL)
#define VX_D3D_COLORARG (0x88760000UL|2074UL)
#define VX_D3D_ALPHAOP (0x88760000UL|2075UL)
#define VX_D3D_ALPHAARG (0x88760000UL|2076UL)
#define VX_D3D_TOOMANYOPS (0x88760000UL|2077UL)
#define VX_D3D_CONFLICTINGSTATE (0x88760000UL|2081UL)
typedef struct vx_d3d_state {
 uint32_t rs[VX_D3D_RS],tss[VX_D3D_STAGES][VX_D3D_TSS];
 vx3dn_rect viewport;
 uint32_t stip[33]; /* v10.308: OpenGL's polygon stipple as the engine takes it ([0] on, [1..32] vx3dn_stipple.rows); Direct3D leaves it 0 */
} vx_d3d_state;
typedef struct vx_d3d_block {
 uint32_t handle,rs_mask[8],tss_mask[8],viewport_mask;
 vx_d3d_state state;
 uint32_t fraw[8][3],fmask; /* .853 (REVIEW_852A 42b): the filter values as sent while it was recorded in a context only guessed a DirectX 8
  * one (the DirectX 8 layer puts them back if the guess is undone); in the block itself, so every pool entry has them (the context's
  * own table had 8) and a new block starts with none (zeroed when made) */
} vx_d3d_block;
typedef struct vx_d3d_xp {uint32_t count,words[96],textured,tfactor,units,unit_stage[4],unit_set[4],c22;
 uint32_t ps,h90,h91,h93,h95,ntau,tau[4],nkc,kc_reg[10],kc[10][4],layout;
 uint32_t wide,wset[4],wdim[4];} vx_d3d_xp; /* .842: 16 instructions, 10 constants */ /* .858: wide, the interpolated slots of a texm3x3 program (the wide vertex form, VX3DN_PRE_WIDE): slot k carries
  * coordinate set wset[k] (the compiler leaves the stage there; ps_xp turns it into the stage's TEXCOORDINDEX) with wdim[k] components */
/* .805: a Direct3D 8 pixel shader compiled for the engine (vx_d3d_ps.inc): on = one is set; ok = it can be drawn (else `why`, and its
 * draws are left out); stage[] the texture stage of each unit; con[] the constants c0-c7 it reads; def[] the values its def gives */
typedef struct vx_d3d_ps {uint32_t on,ok,why,badop,stage[4],ncon,con[8],def[8][4],defmask;uint8_t con_slot[8];uint32_t con_bx2;vx_d3d_xp x;uint32_t water;} vx_d3d_ps; /* .877: water 1: texbem with tex t2 and tex t3 after it (VIA's T18: the matrix in c17) */ /* .852 (REVIEW_850C 40c): con_slot[k] the slot (20h + slot) entry k is loaded into, con_bx2 bit k: entry k holds 2c - 1 (a constant read with _bx2) */ /* .823: badop the first instruction not taken (why 2), or the version token (why 1) */
int vx_d3d_ps_compile(const uint32_t *tok,uint32_t ntok,vx_d3d_ps *p);
typedef struct vx_d3d_context {
 uint32_t generation,lost,recording;
 vx3dn_surface target,depth;
 vx_d3d_state state;
 uint32_t blk_id; /* .852 (36j): this context's pool owner number (vx_d3d_init; 0 after the context is cleared: its blocks free) */
 uint32_t target_handle,depth_handle;
 vx_d3d_ps ps;uint32_t psk[8][4]; /* .805: the pixel shader set now and the constants c0-c7 (IEEE floats) */
} vx_d3d_context;
typedef struct vx_d3d_input {
 const uint8_t *commands,*vertices;
 uint32_t command_bytes,vertex_bytes,vertex_count,vertex_stride,fvf;
 uint32_t flags,*render_states,render_state_count;
} vx_d3d_input;
/* .900A (S168): a private token only the DirectX 8 layer writes into its own segments (vx_d3d_dx8.inc dx8_rebind): one word, the number of
 * the stream-0 binding the draws after it read. Taken only while vx_d3d_vbase_fn is set (during that layer's own core calls) */
#define VX_D3D_OP_VBASE 0xF0U
extern uint32_t (*vx_d3d_vbase_fn)(uint32_t);
typedef struct vx_d3d_services {
 void *context;
 uint32_t (*submit)(void *,const vx3dn_packet *);
 int (*resolve)(void *,uint32_t,vx3dn_surface *);
 uint32_t (*unknown)(void *,const uint8_t *,const uint8_t **);
 uint32_t (*bind_vertices)(void *,vx_d3d_input *);
 int (*colorkey)(void *,uint32_t,uint32_t *); /* v10.197: texture handle -> its DDCKEY_SRCBLT value (1) or no key (0); may be NULL */
 uint32_t (*mips)(void *,uint32_t,uint32_t *,uint32_t); /* v10.199: texture handle -> levels, with each level's offset; may be NULL */
 uint32_t (*faces)(void *,uint32_t,uint32_t *); /* v10.214: texture handle -> 6 (a cube map, face offsets +X -X +Y -Y +Z -Z), 0 (not a cube), 0xFFFFFFFF (a cube that cannot be sampled); may be NULL */
 uint32_t (*submit_n)(void *,const vx3dn_packet *,uint32_t,uint32_t *); /* v10.276: n draw packets in one call (*done = the packets taken), or NULL: one at a time */
 /* v10.317: texture handle -> a 3D texture: out[0] its depth (slices), out[1] the bytes from one slice to the next; 0 = not one; may be NULL */
 uint32_t (*volume)(void *,uint32_t,uint32_t *);
 int (*target)(void *,uint32_t,vx3dn_surface *); /* v10.456: SETRENDERTARGET's colour handle -> the surface as a target (a render-target texture in its target format); NULL: resolve */
 void (*target_done)(void *); /* v10.479: SETRENDERTARGET made (after target and the depth handle were accepted); may be NULL */
} vx_d3d_services;
/* v10.317: faces() | VX_D3D_FACES_SHARED: the six faces' levels lie at the same offsets from their own level 0 (the ICD's block copies), so
 * the engine's one level table (HCM p116 base mode 1) serves all six and a cube map keeps its mip chain */
#define VX_D3D_FACES_SHARED 0x100UL
/* A null output queries the recording payload size. */
uint32_t vx_d3d_tnl_get(const vx_d3d_context *,void *,uint32_t);
void vx_d3d_init(vx_d3d_context *,const vx3dn_surface *,const vx3dn_surface *,uint32_t);
uint32_t vx_d3d_dp2(vx_d3d_context *,const vx_d3d_input *,const vx_d3d_services *,uint32_t *);
/* .809 (O1, the outside review of E792): the DirectX 8 layer sends one driver call in segments; the template is kept from one segment to
 * the next of the same call. vx_d3d_seg_keep: bit 0 this segment continues the last (no template reset at the entry), bit 1 more of the
 * call may follow (the T&L mark is not ended after the segment); vx_d3d_seg_end at the call's end (bits cleared, the mark ended).
 * vx_d3d_tpl_kept counts the segments that kept it. */
extern uint32_t vx_d3d_seg_keep,vx_d3d_tpl_kept;void vx_d3d_seg_end(void);
/* .550: the queue held across DrawPrimitives2 calls (vx_d3d_core.c, cq_hold) */
uint32_t vx_d3d_quad(const vx3dn_surface *,const vx3dn_rect *,const vx3dn_surface *,const float *,const vx_d3d_services *,uint32_t);extern uint32_t vx_d3d_quad_stat[3]; /* .628 */
extern uint32_t vx_d3d_hold_on,vx_d3d_hold_stat[6];uint32_t vx_d3d_held(void);uint32_t vx_d3d_hold_send(const vx_d3d_services *);void vx_d3d_hold_drop(void);int vx_d3d_hold_is(const vx_d3d_context *);
int vx_d3d_state_adopt(vx_d3d_context *,uint32_t id,uint32_t value,const vx_d3d_services *sv); /* v10.428; .888 (R10-261): sv for the legacy translations */
uint32_t vx_d3d_rs_norm(uint32_t id,uint32_t v); /* .848 */
void vx_d3d_packets_range(uint32_t *a,uint32_t *n); /* .849 (15b): the block of every packet the VxD reads, for the HAL's page lock */
vx3dn_packet *vx_d3d_legacy_packet(void); /* .849 */
extern uint32_t vx_d3d_rs_synced;
extern uint32_t vx_d3d_tprof[8]; /* v10.462: a template build's parts */
uint32_t vx_d3d_vertex_size(uint32_t);
void vx_d3d_packet_copy(vx3dn_packet *d,const vx3dn_packet *s); /* v10.275 */
int vx_d3d_targets_valid(const vx3dn_surface *,const vx3dn_surface *);
uint32_t vx_d3d_submit_result(vx_d3d_context *,uint32_t,uint32_t);
int vx_d3d_supported(const vx_d3d_context *);
uint32_t vx_d3d_texture_status(const vx_d3d_context *);
uint32_t vx_d3d_draw_status(const vx_d3d_context *,const vx_d3d_services *);
/* v10.198: a stage-0 program, at most three instructions. v10.206: up to eight instructions over three texture stages; units = texture
 * units sampled (unit u is register u and samples stage unit_stage[u]'s texture with coordinate set unit_set[u]); c22 = the program reads
 * constant c22 (DOT3's -0.5) */
/* v10.208: ps = an explicit schedule (h90 h91 h93 h95, ntau TAU words), nkc constants (kc_reg = N of cN, four float bits each),
 * layout 2 = projected unit 0 (9-dword vertex, TAU 307001A0) */
extern uint32_t vx_d3d_ckey_on;
/* v10.212: registry feature switches (HKLM\Software\VX85598, DWORD, 1 on / 0 off, default 1), from the VxD's query 0xFFFFFE50 out[3] */
uint32_t vx_d3d_flush(vx_d3d_context *c,const vx_d3d_services *sv,uint32_t *completed);
extern uint32_t vx_d3d_batched;
/* .892 (CRITIQUE_R16B_890 R10-353): vx_d3d_feat gone (always all on) */
int vx_d3d_compose(const vx_d3d_context *,int,vx_d3d_xp *,uint32_t *);
int vx_d3d_program(const vx_d3d_context *,int,uint32_t *);
uint32_t vx_d3d_unsupported_why(const vx_d3d_context *);
extern uint32_t vx_d3d_dropped,vx_d3d_drop_why,vx_d3d_drop_state[8],vx_d3d_recovered;
/* v10.390: each DrawPrimitives2 command's time by opcode, when the HAL gives a clock (vx_d3d_clock; vx_d3d_ck_begin before the call,
 * vx_d3d_ck_end after it; [0] the time before the first command) */
extern uint32_t (*vx_d3d_clock)(void);extern uint32_t vx_d3d_op_t[64],vx_d3d_op_n[64];
void vx_d3d_ck_begin(void);void vx_d3d_ck_end(void);
/* v10.431: a DrawPrimitives2 call's time in exclusive phases, while the HAL's profile is on (vx_d3d_phclock set by the HAL for the call;
 * NULL: nothing is read). One phase at a time: entering one charges the time since the last switch to the phase being left. */
#define VX_PH_N 10
#define VX_PH_ADMIT 0 /* waiting for the callback lock (the HAL) */
#define VX_PH_CMD 1 /* the command stream: decoding commands, render and texture stage states */
#define VX_PH_STATE 2 /* the draw template: the state turned into a packet's fields and program */
#define VX_PH_VERT 3 /* vertices: validation, fetch, clipping */
#define VX_PH_ASM 4 /* primitives into packets (the fast paths, put_vertices, batching into the open packet) */
#define VX_PH_BUF 5 /* buffers: packet copies into the queue, binding the vertex buffer, staging before a VxD call */
#define VX_PH_VXD 6 /* VxD calls: the submits and the call's engine-state query, DeviceIoControl to its return */
#define VX_PH_WAIT 7 /* waits in the HAL (busy retries) */
#define VX_PH_HAL 8 /* the HAL around the core: context, surfaces, render-state resync, records */
#define VX_PH_PROF 9 /* the profiler's own VxD calls (the thread's run time) */
extern uint32_t vx_d3d_tk[16]; /* v10.473 */
extern uint32_t (*vx_d3d_phclock)(void);extern uint32_t vx_d3d_ph_call[VX_PH_N],vx_d3d_ph_cnt[VX_PH_N];
uint32_t vx_d3d_ph_set(uint32_t ph);void vx_d3d_ph_begin(uint32_t ph);void vx_d3d_ph_end(void);
#define VX_PH(p) (vx_d3d_phclock?vx_d3d_ph_set(p):0UL)
#define VX_PH_BACK(o) do{if(vx_d3d_phclock)(void)vx_d3d_ph_set(o);}while(0)
/* v10.431: the vertices that left primitives out (drop reason 2000): [0] x, y or z not finite, [1] rhw not finite, [2] rhw 0, [3] rhw < 0 */
extern uint32_t vx_d3d_bad_why[4],vx_d3d_rhw0_prims,vx_d3d_tnl,vx_d3d_tlp[18]; /* .534: ACCEL_D3D_TNL and its counts (vx_d3d_core.c) */ /* .531: primitives drawn with rhw 1 (all their vertices rhw 0) */
extern uint32_t vx_d3d_geo[24],vx_d3d_geo_on; /* v10.440: the geometry counters (vx_d3d_core.c) */
extern uint32_t vx_d3d_prepack,vx_d3d_pre_stat[2],vx_d3d_ft[32],vx_d3d_ftprof,vv_fast_n,vx_d3d_texruns,vx_d3d_tr[3]; /* vv_fast_n: vertices passed by the indexed path's one-test check (.527: FASTVV, VRECIPE, FASTMATCH removed) */ /* v10.441: ACCEL_D3D_PREPACK; batches sent prepacked, not */
extern uint32_t vx_d3d_tss_seen[4],vx_d3d_addr_ring[16][2],vx_d3d_addr_count,vx_d3d_dp2_calls;
/* v10.239: the OpenGL ICD's entries (vx_d3d_core.c) */
void vx_d3d_gl_begin(const uint8_t *vb,uint32_t stride,uint32_t fvf);
extern uint32_t vx_d3d_gl_noflip; /* .837 (L1) */
void vx_d3d_gl_count(uint32_t n); /* v10.330: the store's vertex count (indices are checked against it) */
/* v10.490: the ICD's SSE pass's 1/16-grid x y words for the store's vertices (vx_d3d_core.c); _get: those named now (0 when none) */
void vx_d3d_gl_presnap(const uint32_t *xy,uint32_t n,uint32_t mode,const uint8_t *base);
const uint32_t *vx_d3d_gl_presnap_get(uint32_t *n,uint32_t *mode,const uint8_t **base);
extern uint32_t vx_d3d_gl_flatspec; /* v10.492: with vx_d3d_gl_flatpv 3, 4: the specular word's colour bytes taken too */
uint32_t vx_d3d_gl_prim(vx_d3d_context *c,const vx_d3d_services *sv,const uint32_t *idx,uint32_t nv,int join);
uint32_t vx_d3d_gl_strip(vx_d3d_context *c,const vx_d3d_services *sv,const uint32_t *s,uint32_t n,int flip); /* v10.323: a GL strip, one vertex a triangle */
uint32_t vx_d3d_gl_tris(vx_d3d_context *c,const vx_d3d_services *sv,const uint32_t *idx,uint32_t n);
uint32_t vx_d3d_gl_trilist(vx_d3d_context *c,const vx_d3d_services *sv,const uint32_t *idx,uint32_t n,int join,uint32_t *bad); /* v10.500: a GL_TRIANGLES run, each as vx_d3d_gl_prim */ /* v10.481: n independent triangles, vertices idx[3i..3i+2] (NULL: 3i..3i+2) */
extern uint32_t vx_d3d_gl_hwflat,vx_d3d_gl_flatpv; /* v10.481: SHADEMODE flat on the engine (the OpenGL ICD's ACCEL_OPENGL_HWFLAT); v10.482: flatpv, a flat strip's colours laid out on each triangle's first (1) or last (2) strip vertex */
uint32_t vx_d3d_gl_flush(vx_d3d_context *c,const vx_d3d_services *sv);
void vx_d3d_gl_state(void);
void vx_d3d_gl_drop(void); /* v10.288 */
extern uint32_t vx_d3d_vhist[6],vx_d3d_cut[10],vx_d3d_cut_tag; /* v10.363: diagnostics */
uint32_t vx_d3d_gl_fan(vx_d3d_context *c,const vx_d3d_services *sv,const uint32_t *v,uint32_t n,int quads); /* .505: a polygon or fan's strips (quads: a b d c each) in one call */
void vx_d3d_gl_plan_begin(int same); /* .506: a draw begins; same: its store's window vertices are the last draw's (ACCEL_OPENGL_PLAN) */
extern uint32_t vx_d3d_plan_stat[3],vx_d3d_ix_fan;
void vx_d3d_gl_runstart(void); /* .503: a triangle-list run begins (the store's kept words and checks start again) */
extern uint32_t vx_d3d_gw[4]; /* .503: ACCEL_OPENGL_GLLIST, ACCEL_OPENGL_GLWORDS; [0] vertices from the recipe (GLWORDS), [2] triangles through the run loop (GLLIST) */
void vx_d3d_gl_unjoin(void); /* v10.360: before each polygon or line from Mesa's clipper (its new vertices reuse slots) */
uint32_t vx_d3d_gl_clear(vx_d3d_context *c,const vx_d3d_services *sv,uint32_t flags,uint32_t color,double z,uint32_t stencil,const vx3dn_rect *r);
int vx_d3d_supported(const vx_d3d_context *c);
int vx_d3d_supported_unbound(const vx_d3d_context *c); /* .649 */
/* .816: vx_d3d_draw_primitive deleted */
#include "vx_spd880.h" /* .880: the speed items' live switches (in a header of their own: tests/dx8_host.c takes them without the core's header) */
vx_d3d_block *vx_d3d_blk(uint32_t i); /* .852 (36j): pool entry i (the DirectX 8 layer's recording slot) */
int vx_d3d_blk_mine(const vx_d3d_context *c,uint32_t i); /* 1: entry i is a block of c */
#endif
