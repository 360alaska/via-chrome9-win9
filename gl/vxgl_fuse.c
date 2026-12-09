/* .802: the fused vertex stage. A draw the SSE pass (vxgl_ssepass.c) does not take - every glDrawElements and glDrawArrays draw, every
 * unlit draw, a lit draw with a colour array under GL_COLOR_MATERIAL - went through Mesa's own stages one after another: the normals,
 * the lighting, the fog and the vertex emit, each a loop of its own over the draw, each compiled by Open Watcom to x87 code (HarborBench's
 * OpenGL scenes: three times Direct3D's time a frame on the VX855, .793). This stage does them in one pass a vertex, with a kernel
 * compiled by clang for SSE2 as the reworked Direct3D kernels are (vxgl_fuse_k.inc, vxgl_fuse_k.asm).
 *
 * Where it sits. In the ICD's tnl pipeline after the lock stage and the SSE pass (vxgl_tris.c vxgl_pipeline), so it sees what those
 * left. For a draw it takes: Mesa's own vertex stage runs (the transform and clip test, already SSE on the board; the kept transform of a
 * locked array and user clip planes come with it), then Mesa's own normal stage for a lit draw, then the kernel fills the vertex store
 * (c->verts) in the engine's layout, and the render stage runs with its vertex build turned off (vxgl_render_built: the store's grid
 * words and the lock stage's record made as for a pipeline run). It returns GL_FALSE: the lighting, fog, texture and emit stages do
 * not run. Anything else: GL_TRUE before any stage has run, the pipeline as before.
 *
 * What it takes (vxgl_fuse_stat[4]: the reason bits of the last draw left): the engine drawing (no fallback), no vertex or fragment
 * program, no attenuated points, the store's layout x y z rhw, colour, [secondary colour and fog], up to two 2-float coordinate sets read
 * straight from their inputs (no texgen, no texture matrix, no padded copy's transform, no projective or 3-float set); unlit with a
 * colour of 3 or 4 floats or the 4-byte array left as bytes; lit by any of Mesa's one-sided RGBA lighting functions (one infinite
 * light, several, the general case with positional lights, spot lights and a local viewer, separate specular), the material constant
 * or following a colour array of 3 or 4 floats (GL_COLOR_MATERIAL); fog off or the engine's vertex fog (GL_FOG from the fragment depth,
 * LINEAR, EXP, EXP2).
 *
 * Arithmetic: Mesa's, operation for operation (vxgl_fuse_k.inc), so the host's packets are the pipeline's word for word. On the board
 * the kernel rounds each operation to single precision where the x87 code it replaces keeps its intermediates wider: a colour byte can
 * differ by 1 and a window coordinate in its last bit, as the SSE pass's do since v10.487; a draw's clip coordinates are the same
 * words (Mesa's own stage makes both).
 *
 * ACCEL_OPENGL_FUSE (default 3, with SSE2; the feature under test): bit 0 lit draws, bit 1 unlit draws; 0 the pipeline as before. */
#include <string.h>
#include <stddef.h>
#include <math.h>
/* .900J (S224; .900K: the review of .900J): the x87 control word's precision bits, part of the kept quotient's key (the old code divided at
 * the precision in force at each call: a program that changes it between draws, a Direct3D device in the process (24 bits) say, got a
 * quotient one unit in the last place apart from a kept one made at 53 or 64 bits) */
#ifdef __WATCOMC__
static unsigned s224_pc(void);
#pragma aux s224_pc = "push eax" "fnstcw [esp]" "pop eax" "and eax,0300h" value [eax] modify exact [eax];
#else
static unsigned s224_pc(void) {unsigned short c;__asm__ volatile("fnstcw %0":"=m"(c));return c&0x300U;}
#endif
#if defined(__GNUC__)
#include <xmmintrin.h>
#include <emmintrin.h>
#endif
#include "vxgl.h"
#include "macros.h"
#include "light.h"
#include "simple_list.h"
#include "tnl/t_context.h"
#include "tnl/t_pipeline.h"
#include "math/m_xform.h"
#include "math/m_vector.h"

int vxgl_fuse_on=0; /* the ICD sets it (vxgl_icd.c); the host tests set it */
/* .842: an unlit draw of the plain shape has its clip test and projection made by the kernel (fold): Mesa's vertex stage only transforms,
 * the projected coordinates are never written or read again. always since .844 (T843 4f: VX855 +3.1%, VX800 +3.6%, VX900 +0.4%; VXPKT GL 100 gone); vxgl_fuse_fold_stat [0] draws folded, [1] their vertices (VXGL.LOG) */
unsigned long vxgl_fuse_fold_stat[2];
extern int _vbo_vx855_arraydraw; /* t_vb_vertex.c, vbo: a locked range's kept transform is Mesa's stage's own (not folded) */
typedef char fu_bits_check[CLIP_RIGHT_BIT==1&&CLIP_LEFT_BIT==2&&CLIP_TOP_BIT==4&&CLIP_BOTTOM_BIT==8&&CLIP_NEAR_BIT==0x10&&CLIP_FAR_BIT==0x20&&CLIP_FRUSTUM_BITS==0x3F?1:-1]; /* (the kernel's) */
/* [0] draws taken, [1] their vertices, [2] of [0] lit, [3] draws left to the pipeline, [4] the last one's reason bits, [5] vertices done by
 * the reference (a shine entry beyond the table), [6] draws with every vertex outside one plane, [7] of [0] following a colour array */
unsigned long vxgl_fuse_stat[8];
void vxgl_render_built(GLcontext *ctx); /* vxgl_tris.c */
extern const GLfloat *_tnl_vx855_fog_exp_table(void); /* t_vb_fog.c */

#define FU_FALLBACK 1U
#define FU_PROGRAM 2U
#define FU_POINTS 4U
#define FU_LIGHTKIND 8U   /* colour index, two sides, the general case with ACCEL_OPENGL_LIGHTFAST off */
#define FU_MATERIAL 0x10U /* a material a vertex that is not the colour array's */
#define FU_COLOUR 0x20U   /* the colour's size, or a secondary colour the kernel does not make */
#define FU_FOGKIND 0x40U
#define FU_LAYOUT 0x80U
#define FU_TEXSTATE 0x100U
#define FU_NORMALS 0x200U
#define FU_SWITCH 0x400U  /* ACCEL_OPENGL_FUSE leaves this kind (lit, unlit) to the pipeline */
#define FU_INPUT 0x800U   /* an input missing */

#define VXK_REF
#include "vxgl_fuse_k.inc"
#undef VXK_REF
#if defined(__WATCOMC__)
/* the board's kernel (vxgl_fuse_k.asm, tools/gl_fuse_asm.py): cdecl, the frame's layout checked against the bytes' below */
extern uint32_t __cdecl vxgl_fuse_kernel(vxk_frame *f);
#include "vxgl_fuse_k_off.h"
typedef char vxk_size_check[sizeof(vxk_frame)==VXK_SIZEOF_FRAME?1:-1];
typedef char vxk_light_check[offsetof(vxk_frame,light)==VXK_OFF_LIGHT&&sizeof(vxk_light)==VXK_SIZEOF_LIGHT?1:-1];
typedef char vxk_const_check[offsetof(vxk_frame,one)==VXK_OFF_ONE&&offsetof(vxk_frame,d_fog_scale)==VXK_OFF_DFOG&&offsetof(vxk_frame,sign)==VXK_OFF_SIGN?1:-1];
#define FUSE_FAST(f) vxgl_fuse_kernel(f) /* (.897 - .899's second entries, S158 and S159, deleted: both lost) */
#else
#include "vxgl_fuse_k.inc" /* the same source as the board's bytes, by the host's compiler */
static uint32_t fuse_fast_host(vxk_frame *f) {unsigned mx=_mm_getcsr();uint32_t r;if((mx&0xFFC0U)!=0x1F80U)_mm_setcsr(0x1F80);r=vxkf_run(f);if((_mm_getcsr()^mx)&0xFFC0U)_mm_setcsr(mx);return r;} /* .843: as the board's entry */
#define FUSE_FAST(f) fuse_fast_host(f)
#endif

typedef struct {struct tnl_pipeline_stage *vertex,*normal;int looked;GLuint follow;vxk_frame f;
 unsigned lfr_seen;uint32_t lfr_mode; /* .888 (S125c): the lights' copy made at lfr_gen + 1 for this mode */
 GLvector4f clip;GLubyte *cmask;GLuint cap;uint32_t res[3];} fuse_store; /* .842: the folded draw's clip coordinates and bits (cap vertices), res the kernel's or / and / count */ /* follow: the material attributes (front and back) the colour array feeds in this draw */

static void fuse_consts(vxk_frame *f) {
 union {float f;uint32_t u;} m;
 f->zero=0.0F;f->one=1.0F;f->k255_256=255.0F/256.0F;f->k32768=32768.0F;f->half=_mesa_vx855_rk[0];f->three=_mesa_vx855_rk[1];
 f->k_shine=(float)(SHINE_TABLE_SIZE-1);f->k_spot=(float)(EXP_TABLE_SIZE-1);
 f->e_m3f=1e-3F;f->e_m12=1e-12F;f->e_m30=1e-30F;f->e_p30=1e30F;f->e_m30n=-1e-30F;f->e_p30n=-1e30F;
 f->fog_max=(float).0006595; /* t_vb_fog.c EXP_FOG_MAX */
 f->d_fog_scale=1.0/(10.0/256); /* 1.0 / FOG_INCR */
 f->d_e_m10=1.0e-10;f->d_e_m6=1e-6;f->d_e_m3=1e-3;
 m.u=0x80000000UL;f->sign=m.f;m.u=0x7FFFFFFFUL;f->absm=m.f;
 {static const uint8_t hi[8]={0,CLIP_RIGHT_BIT,CLIP_TOP_BIT,CLIP_RIGHT_BIT|CLIP_TOP_BIT,CLIP_FAR_BIT,CLIP_RIGHT_BIT|CLIP_FAR_BIT,CLIP_TOP_BIT|CLIP_FAR_BIT,CLIP_RIGHT_BIT|CLIP_TOP_BIT|CLIP_FAR_BIT};
 static const uint8_t lo[8]={0,CLIP_LEFT_BIT,CLIP_BOTTOM_BIT,CLIP_LEFT_BIT|CLIP_BOTTOM_BIT,CLIP_NEAR_BIT,CLIP_LEFT_BIT|CLIP_NEAR_BIT,CLIP_BOTTOM_BIT|CLIP_NEAR_BIT,CLIP_LEFT_BIT|CLIP_BOTTOM_BIT|CLIP_NEAR_BIT};
  int r;for(r=0;r<8;r++){f->cbits[r]=hi[r];f->cbits[8+r]=lo[r];}} /* .842: the fold's (vxgl_sse.c bits_hi, bits_lo) */
}
static GLboolean fuse_alloc(GLcontext *ctx,struct tnl_pipeline_stage *stage) {
 fuse_store *st=(fuse_store*)_mesa_align_malloc(sizeof(fuse_store),16);
 (void)ctx;
 if(!st)return GL_TRUE; /* without it the stage takes nothing */
 memset(st,0,sizeof(*st));fuse_consts(&st->f);stage->privatePtr=st;
 return GL_TRUE;
}
static void fuse_free(struct tnl_pipeline_stage *stage) {fuse_store *st=(fuse_store*)stage->privatePtr;
 if(st){if(st->cap){_mesa_vector4f_free(&st->clip);_mesa_align_free(st->cmask);}_mesa_align_free(st);stage->privatePtr=0;}}

/* Mesa's own vertex and normal stages, as this context's pipeline holds them */
static int fuse_stages(GLcontext *ctx,fuse_store *st) {
 TNLcontext *tnl=TNL_CONTEXT(ctx);GLuint i;
 if(st->looked)return st->vertex&&st->normal;
 st->looked=1;
 for(i=0;i<tnl->pipeline.nr_stages;i++){struct tnl_pipeline_stage *s=&tnl->pipeline.stages[i];
  if(s->run==_tnl_vertex_transform_stage.run)st->vertex=s;
  if(s->run==_tnl_normal_transform_stage.run)st->normal=s;}
 return st->vertex&&st->normal;
}

/* the state and this draw's inputs: 0 when the stage takes the draw (the frame's input side filled), else the reason bits. Nothing is
 * changed that the pipeline's own stages would not find as they expect it. */
static GLuint fuse_prepare(GLcontext *ctx,fuse_store *st) {
 vxgl_ctx *c=VXGL_CTX(ctx);TNLcontext *tnl=TNL_CONTEXT(ctx);struct vertex_buffer *VB=&tnl->vb;vxk_frame *f=&st->f;
 const GLboolean lit=ctx->Light.Enabled;GLuint why=0,i;
 if(ctx->RenderMode!=GL_RENDER)return FU_FALLBACK;
 /* the state translated now, as the render stage's start would (vxgl_tris.c render_start): a state the engine cannot draw turns the
  * software fallback on there, and swrast's set-up then builds its vertices from the pipeline's lit colours and fog, which a draw this
  * stage had already taken would not have made */
 if(c->new_state)vxgl_translate_state(c);
 if(c->fallback)return FU_FALLBACK;
 if(ctx->VertexProgram._Current||ctx->VertexProgram._Enabled||ctx->FragmentProgram._Current||ctx->VertexProgram._MaintainTnlProgram)return FU_PROGRAM;
 if(ctx->Point._Attenuated)return FU_POINTS;
 if(!(vxgl_fuse_on&(lit?1:2)))return FU_SWITCH;
 if(!VB->Count||!VB->ObjPtr||!tnl->NeedNdcCoords||!fuse_stages(ctx,st))return FU_INPUT;
 if(VB->ObjPtr->size<2)return FU_INPUT; /* .847 (outside VXGL review 4f): a one-component position (generic attribute 0 of size 1): the fog and lighting reads took c[1..3] past it; Mesa's stages draw it */
 /* lighting: which of Mesa's functions this state runs (t_vb_light.c validate_lighting, run_lighting) */
 f->cm=0;st->follow=0;
 if(lit){const GLvector4f *nv=VB->AttribPtr[_TNL_ATTRIB_NORMAL];GLuint a;
  if(!ctx->Visual.rgbMode||ctx->Light.Model.TwoSide)return FU_LIGHTKIND;
  if(ctx->Light._NeedVertices){
   if(ctx->Light.Model.ColorControl==GL_SEPARATE_SPECULAR_COLOR)f->mode=VXK_SPEC;
   else f->mode=VXK_VX;}
  else f->mode=ctx->Light.EnabledList.next==ctx->Light.EnabledList.prev?VXK_FAST1:VXK_FASTN;
  if(!nv||!nv->data||nv->size!=3)return FU_NORMALS;
  for(a=_TNL_FIRST_MAT;a<=_TNL_LAST_MAT;a++)if(VB->AttribPtr[a]&&VB->AttribPtr[a]->stride)return FU_MATERIAL;
  if(ctx->Light.ColorMaterialEnabled){const GLvector4f *cv=VB->ColorPtr[0];const GLuint bm=ctx->Light.ColorMaterialBitmask;
   if(!cv||!cv->data)return FU_INPUT;
   if(cv->stride){ /* prepare_materials: the attributes the bitmask names follow the colour array */
    if(tnl->vx855_ub_active||cv->size<3||cv->size>4)return FU_COLOUR;
    if(bm&MAT_BIT_FRONT_AMBIENT)f->cm|=VXK_CM_AMBIENT;
    if(bm&MAT_BIT_FRONT_DIFFUSE)f->cm|=VXK_CM_DIFFUSE;
    if(bm&MAT_BIT_FRONT_SPECULAR)f->cm|=VXK_CM_SPECULAR;
    if(bm&MAT_BIT_FRONT_EMISSION)f->cm|=VXK_CM_EMISSION;
    st->follow=bm; /* the back face's too: they light nothing here (one side), but the draw leaves the last colour in them */
    f->col=(const uint8_t*)cv->data;f->col_stride=cv->stride;f->col_kind=cv->size==4?VXK_COL_F4:VXK_COL_F3;}}
  /* the fast functions light as many vertices as there are normals: one colour for a constant normal, which a vertex again gives too */
  if((f->mode==VXK_FAST1||f->mode==VXK_FASTN)&&!f->cm&&nv->count<VB->Count&&nv->stride)return FU_NORMALS;
 }else{
  f->mode=VXK_UNLIT;
  if(tnl->vx855_ub_active){f->col=tnl->vx855_ub_ptr;f->col_stride=tnl->vx855_ub_stride;f->col_kind=VXK_COL_UB;}
  else{const GLvector4f *cv=VB->AttribPtr[_TNL_ATTRIB_COLOR0];
   if(!cv||!cv->data)return FU_INPUT;
   if(cv->size<3||cv->size>4)return FU_COLOUR;
   f->col=(const uint8_t*)cv->data;f->col_stride=cv->stride;f->col_kind=cv->size==4?VXK_COL_F4:VXK_COL_F3;}
 }
 /* the vertex layout the render stage will use (vxgl_tris.c; a second call there changes nothing) */
 vxgl_choose_vertex_state(ctx);
 if(c->coloroffset!=4||(c->specoffset&&c->specoffset!=5)||c->tex_layout||c->tex_set3||c->tex_sets<0||c->tex_sets>2||c->attr_count<2)why|=FU_LAYOUT;
 if(c->vertex_size!=(c->specoffset?24U:20U)+8U*(GLuint)c->tex_sets)why|=FU_LAYOUT;
 if(why)return why;
 f->vs=c->vertex_size;f->spec_on=0;f->fog_on=0;f->fog_mode=0;
 if(RENDERINPUTS_TEST(tnl->render_inputs_bitset,_TNL_ATTRIB_COLOR1)){
  if(!c->specoffset)return FU_LAYOUT;
  if(lit){if(f->mode!=VXK_SPEC)return FU_COLOUR;} /* (the other functions leave the secondary colour's vector as it was bound) */
  else{const GLvector4f *sv=VB->AttribPtr[_TNL_ATTRIB_COLOR1];
   if(!sv||!sv->data||sv->size<3)return FU_COLOUR;
   f->col1=(const uint8_t*)sv->data;f->col1_stride=sv->stride;}
  f->spec_on=1;}
 else if(lit&&f->mode==VXK_SPEC)return FU_COLOUR;
 if(RENDERINPUTS_TEST(tnl->render_inputs_bitset,_TNL_ATTRIB_FOG)){ /* t_vb_fog.c run_fog_stage */
  if(!c->specoffset)return FU_LAYOUT;
  if(!ctx->Fog.Enabled||ctx->Fog.FogCoordinateSource!=GL_FRAGMENT_DEPTH_EXT||!tnl->_DoVertexFog)return FU_FOGKIND;
  f->fog_end=ctx->Fog.End;
  if(ctx->Fog.Mode==GL_LINEAR){f->fog_mode=1;
   {static GLfloat ks,ke,kd;static unsigned kpc;static int kok;const unsigned pc=s224_pc(); /* .900J (FINDINGS_SINCE_900B S224); .900L hard-coded (T900J: noise, on as it ran): 1 / (End - Start) kept against Start, End and the x87 precision (.900K) */
    if(!kok||ks!=ctx->Fog.Start||ke!=ctx->Fog.End||kpc!=pc){ks=ctx->Fog.Start;ke=ctx->Fog.End;kpc=pc;kd=ctx->Fog.Start==ctx->Fog.End?1.0F:1.0F/(ctx->Fog.End-ctx->Fog.Start);kok=1;}f->fog_d=kd;}}
  else if(ctx->Fog.Mode==GL_EXP){f->fog_mode=2;f->fog_d=ctx->Fog.Density;}
  else if(ctx->Fog.Mode==GL_EXP2){f->fog_mode=3;f->fog_d=ctx->Fog.Density*ctx->Fog.Density;}
  else return FU_FOGKIND;
  f->exp_tab=_tnl_vx855_fog_exp_table();f->fog_on=1;}
 else if(ctx->Fog.Enabled)return FU_FOGKIND;
 f->ntex=(uint32_t)c->tex_sets;
 for(i=0;i<f->ntex;i++){const int u=c->tex_unit_of[i];const GLvector4f *tv;
  if(u<0||u>=(int)ctx->Const.MaxTextureCoordUnits||(c->tex_units>(int)i&&c->tex_xf[i].on))return FU_TEXSTATE;
  if((ctx->Texture._TexGenEnabled|ctx->Texture._TexMatEnabled)&(1U<<u))return FU_TEXSTATE;
  tv=VB->AttribPtr[_TNL_ATTRIB_TEX0+u];
  if(!tv||!tv->data||tv->size<1||tv->size>4)return FU_TEXSTATE;
  f->tex[i]=(const uint8_t*)tv->data;f->tex_stride[i]=tv->stride;f->tex_size[i]=tv->size;
  f->tex_off[i]=(c->specoffset?24U:20U)+8U*i;}
 /* a third stage reads one of the two sets: its unit under the same rules */
 for(i=f->ntex;i<(GLuint)c->tex_units&&i<3;i++){const int u=c->tex_unit_of[i];
  if(u<0||c->tex_xf[i].on||((ctx->Texture._TexGenEnabled|ctx->Texture._TexMatEnabled)&(1U<<u)))return FU_TEXSTATE;}
 return 0;
}
/* after Mesa's vertex (and normal) stage: what the kernel reads of their results, and the lighting's values (prepare_materials) */
static void fuse_bind(GLcontext *ctx,fuse_store *st) {
 TNLcontext *tnl=TNL_CONTEXT(ctx);struct vertex_buffer *VB=&tnl->vb;vxk_frame *f=&st->f;vxgl_ctx *c=VXGL_CTX(ctx);const GLfloat *vp=c->ViewportMatrix.m;int mat_clean; /* .894 (R10-356) */
 f->out=c->verts;
 f->ndc=(const uint8_t*)VB->NdcPtr->data;f->ndc_stride=VB->NdcPtr->stride;f->ndc_size=VB->NdcPtr->size;
 f->vp[0]=vp[0];f->vp[1]=vp[5];f->vp[2]=vp[10];f->vp[3]=vp[12];f->vp[4]=vp[13];f->vp[5]=vp[14];
 if(f->fog_on){
  if(!ctx->_NeedEyeCoords){const GLfloat *m=ctx->ModelviewMatrixStack.Top->m;
   f->fog_plane=1;f->plane[0]=m[2];f->plane[1]=m[6];f->plane[2]=m[10];f->plane[3]=m[14];
   f->fogp=(const uint8_t*)VB->ObjPtr->start;f->fog_stride=VB->ObjPtr->stride;f->fog_size=VB->ObjPtr->size;}
  else{f->fog_plane=0;f->fog_size=1;
   if(VB->EyePtr->size>=3){f->fogp=(const uint8_t*)VB->EyePtr->start+2*sizeof(GLfloat);f->fog_stride=VB->EyePtr->stride;}
   else{f->fogp=(const uint8_t*)&f->zero;f->fog_stride=0;}}} /* eye coordinates of two components: no z, the coordinate is 0 (t_vb_fog.c) */
 if(f->mode!=VXK_UNLIT){const GLvector4f *nv=VB->AttribPtr[_TNL_ATTRIB_NORMAL],*in=ctx->_NeedEyeCoords?VB->EyePtr:VB->ObjPtr;struct gl_light *light;GLuint n=0,k,zero=1;
  f->nrm=(const uint8_t*)nv->data;f->nrm_stride=nv->stride;
  f->pos=(const uint8_t*)in->data;f->pos_stride=in->stride;f->pos_size=in->size<3?2U:3U; /* two components: z is 0 (run_lighting) */
  /* prepare_materials. .835 (design check B9): only after a lighting or material change (_NEW_LIGHT, counted in update_state) or with
   * colour material on (the material follows the colour); each lit draw redid both */
  {vxgl_ctx *cx=VXGL_CTX(ctx);mat_clean=cx->light_seen==cx->light_gen+1U; /* .894 (CRITIQUE_R16C_890 R10-356): before the refresh below sets it (the S125 skip read its own refresh as clean: a draw after a declined one kept the old material) */
   if(ctx->Light.ColorMaterialEnabled||cx->light_seen!=cx->light_gen+1U){
   _mesa_update_material(ctx,~0U);_mesa_validate_all_lighting_tables(ctx);cx->light_seen=cx->light_gen+1U;}
   else _mesa_validate_all_lighting_tables(ctx);} /* .882 (CRITIQUE_R12_880B R10-163): every draw (two compares when valid): a material change between draws
   * (per-vertex materials, a declined draw lit by Mesa's own stage) frees the shine table without _NEW_LIGHT, and f->shine below read it */
  {vxgl_ctx *cx=VXGL_CTX(ctx);const int skip=!ctx->Light.ColorMaterialEnabled&&mat_clean&&st->lfr_seen==cx->lfr_gen+1U&&st->lfr_mode==f->mode; /* .888 (CRITIQUE_R14D_886 S125c, live A/B S125): no light, material or model-view change since the copy below was made for this mode: kept (the shine table is looked up every draw, below) */
  st->lfr_seen=cx->lfr_gen+1U;st->lfr_mode=f->mode;
  if(!skip){
  if(f->mode==VXK_FAST1){light=ctx->Light.EnabledList.next;n=1;} /* (with no light enabled this is the list's head, as Mesa reads it) */
  else light=ctx->Light.EnabledList.next;
  for(k=0;k<VXK_LIGHTS;k++){vxk_light *l=&f->light[k];
   if(f->mode==VXK_FAST1){if(k)break;}
   else if(light==&ctx->Light.EnabledList)break;
   l->positional=(light->_Flags&LIGHT_POSITIONAL)!=0;l->spot=(light->_Flags&LIGHT_SPOT)!=0;
   COPY_3V(l->vp_inf,light->_VP_inf_norm);COPY_3V(l->h_inf,light->_h_inf_norm);COPY_3V(l->pos,light->_Position);COPY_3V(l->dir,light->_NormDirection);
   l->cos_cutoff=light->_CosCutoff;l->inf_att=light->_VP_inf_spot_attenuation;
   l->kc=light->ConstantAttenuation;l->kl=light->LinearAttenuation;l->kq=light->QuadraticAttenuation;
   COPY_3V(l->amb,light->_MatAmbient[0]);COPY_3V(l->dif,light->_MatDiffuse[0]);COPY_3V(l->spe,light->_MatSpecular[0]);
   COPY_3V(l->la,light->Ambient);COPY_3V(l->ld,light->Diffuse);COPY_3V(l->ls,light->Specular);
   l->spot_tab=&light->_SpotExpTable[0][0];
   {GLuint w[3];memcpy(w,l->spe,sizeof(w));if(w[0]|w[1]|w[2])zero=0;}
   if(f->mode!=VXK_FAST1){n++;light=light->next;}}
  f->nlights=n;
  /* a specular product of +0 from every light adds nothing to any colour byte: the shine table is not read (and no vertex stops for pow) */
  f->spec_skip=zero&&!(f->cm&VXK_CM_SPECULAR);
  COPY_3V(f->base,ctx->Light._BaseColor[0]);f->alpha=ctx->Light.Material.Attrib[MAT_ATTRIB_FRONT_DIFFUSE][3];
  COPY_3V(f->mat_amb,ctx->Light.Material.Attrib[MAT_ATTRIB_FRONT_AMBIENT]);COPY_3V(f->mat_emi,ctx->Light.Material.Attrib[MAT_ATTRIB_FRONT_EMISSION]);
  COPY_3V(f->model_amb,ctx->Light.Model.Ambient);COPY_3V(f->eyez,ctx->_EyeZDir);
  f->local_viewer=ctx->Light.Model.LocalViewer!=0;f->rsqrt=_mesa_vx855_rsqrt!=0;}}
  f->shine=ctx->_ShineTable[0]->tab;f->shininess=ctx->_ShineTable[0]->shininess;}
}

/* .842: whether this draw's clip test is folded into the kernel: unlit, the kernel's plain shape (four coordinates out, no secondary colour
 * or fog, two-float sets at 20 and 28), no eye coordinates or user clip planes, a matrix whose transform gives four coordinates, not a
 * locked range Mesa's stage keeps; the store (clip coordinates and bits for the clipper's VB->Size) grown here */
static int fold_ok(GLcontext *ctx,fuse_store *st) {
 TNLcontext *tnl=TNL_CONTEXT(ctx);struct vertex_buffer *VB=&tnl->vb;const vxk_frame *f=&st->f;const GLuint ty=ctx->_ModelProjectMatrix.type;
 if(f->mode!=VXK_UNLIT||f->spec_on||f->fog_on)return 0;
 if(f->ntex>=1&&!(f->tex_size[0]>1&&f->tex_off[0]==20))return 0;
 if(f->ntex>=2&&!(f->tex_size[1]>1&&f->tex_off[1]==28))return 0;
 if(ctx->_NeedEyeCoords||ctx->Transform.ClipPlanesEnabled||ctx->VertexProgram._Current)return 0;
 if(ctx->Array.LockCount&&_vbo_vx855_arraydraw)return 0;
 if(ty!=MATRIX_GENERAL&&ty!=MATRIX_PERSPECTIVE)return 0;
 if(VB->ObjPtr->size<2||VB->ObjPtr->size>4)return 0;
 if(st->cap<VB->Size){
  if(st->cap){_mesa_vector4f_free(&st->clip);_mesa_align_free(st->cmask);st->cap=0;}
  _mesa_vector4f_alloc(&st->clip,0,VB->Size,32);st->cmask=(GLubyte*)_mesa_align_malloc(VB->Size,32);
  if(!st->clip.data||!st->cmask){if(st->clip.data)_mesa_vector4f_free(&st->clip);if(st->cmask)_mesa_align_free(st->cmask);st->cmask=0;return 0;}
  st->cap=VB->Size;}
 return 1;
}
static GLboolean fuse_run(GLcontext *ctx,struct tnl_pipeline_stage *stage) {
 fuse_store *st=(fuse_store*)stage->privatePtr;TNLcontext *tnl=TNL_CONTEXT(ctx);struct vertex_buffer *VB=&tnl->vb;vxk_frame *f;GLuint why,n,j;
 if(!st||!vxgl_fuse_on)return GL_TRUE;
 why=fuse_prepare(ctx,st);
 if(why){vxgl_fuse_stat[3]++;vxgl_fuse_stat[4]=why;{vxgl_ctx *cx=VXGL_CTX(ctx);cx->light_seen=cx->light_gen;}return GL_TRUE;} /* .882 (R10-163): light_gen is never light_gen+1;: a declined draw is lit by Mesa's stage, which changes the
  * materials: the next draw the stage takes prepares them again (as the SSE pass clears lk_valid) */
 f=&st->f;n=VB->Count;f->fold=0;
 if(fold_ok(ctx,st)){const GLmatrix *m=&ctx->_ModelProjectMatrix;
  _mesa_transform_tab[VB->ObjPtr->size][m->type](&st->clip,m->m,VB->ObjPtr); /* (t_vb_vertex.c's TransformRaw: the board's SSE transforms) */
  if(st->clip.size==4){f->fold=1;st->res[0]=0;st->res[1]=CLIP_FRUSTUM_BITS;st->res[2]=0;VB->ClipPtr=&st->clip;VB->NdcPtr=&st->clip;}}
 if(!f->fold){
  if(!st->vertex->run(ctx,st->vertex)){vxgl_fuse_stat[0]++;vxgl_fuse_stat[6]++;return GL_FALSE;} /* every vertex outside one plane: nothing drawn, no stage after it run (as the pipeline) */
  if(f->mode!=VXK_UNLIT)st->normal->run(ctx,st->normal);}
 fuse_bind(ctx,st);
 if(f->fold){f->clip=(const uint8_t*)st->clip.start;f->clip_stride=st->clip.stride;f->cmask=st->cmask;f->res=st->res;f->ndc_size=4;f->ndc=0;f->ndc_stride=0;}
 for(j=0;j<n;){
  f->first=j;f->end=n;{extern int vxgl_mx_held_me(void);f->mxheld=vxgl_mx_held_me();}j=FUSE_FAST(f); /* .886 (S91; T887 noise, kept: .888) */
  if(j<n){f->first=j;f->end=j+1;(void)vxkr_run(f);vxgl_fuse_stat[5]++;j++;} /* the vertex the kernel stopped at, by the reference */
 }
 if(f->fold){const GLubyte andm=(GLubyte)(st->res[2]<n?0U:st->res[1]);
  vxgl_fuse_fold_stat[0]++;vxgl_fuse_fold_stat[1]+=n;
  if(andm){vxgl_fuse_stat[0]++;vxgl_fuse_stat[6]++;return GL_FALSE;} /* every vertex outside one plane: as Mesa's vertex stage, nothing drawn */
  VB->ClipPtr=&st->clip;VB->NdcPtr=&st->clip; /* (as the SSE pass: the projected positions are in the store; the clipper reads ClipPtr) */
  VB->ClipMask=st->cmask;VB->ClipOrMask=(GLubyte)st->res[0];VB->ClipAndMask=0;}
 vxgl_fuse_stat[0]++;vxgl_fuse_stat[1]+=n;
 if(f->mode!=VXK_UNLIT){vxgl_fuse_stat[2]++;
  if(st->follow){ /* the state after the draw as update_materials leaves it: the last vertex's colour in the materials that follow it */
   const GLuint bm=st->follow;const GLfloat *lc=(const GLfloat*)(f->col+(n-1)*f->col_stride);GLfloat col[4];GLuint a;
   col[0]=lc[0];col[1]=lc[1];col[2]=lc[2];col[3]=f->col_kind==VXK_COL_F4?lc[3]:1.0F;
   for(a=0;a<MAT_ATTRIB_MAX;a++)if(bm&(1U<<a))COPY_4FV(ctx->Light.Material.Attrib[a],col);
   _mesa_update_material(ctx,bm);_mesa_validate_all_lighting_tables(ctx);vxgl_fuse_stat[7]++;}}
 vxgl_render_built(ctx);
 return GL_FALSE;
}
const struct tnl_pipeline_stage vxgl_fuse_stage={"vxgl fused vertex stage",NULL,fuse_alloc,fuse_free,NULL,fuse_run};
/* VXFUSE: the eight counts (cleared when clear is set); returns ACCEL_OPENGL_FUSE as the ICD has it */
uint32_t __stdcall VXGL_FuseStats(uint32_t *o,uint32_t clear) {int k;if(o)for(k=0;k<8;k++)o[k]=(uint32_t)vxgl_fuse_stat[k];if(clear)for(k=0;k<8;k++)vxgl_fuse_stat[k]=0;return (uint32_t)vxgl_fuse_on;}
