/* .802: the fused vertex kernel of gl/vxgl_fuse.c: lighting, fog and the vertex emit for the vertices first .. end - 1 of a draw, one
 * pass a vertex, written straight into the ICD's vertex store. One source, three builds:
 *   - the board's (VXK_FAST with VXK_STANDALONE): compiled by clang for i686 with SSE2 into gl/vxgl_fuse_k.asm, as the reworked Direct3D
 *     kernels are (tools/gl_fuse_asm.py): no call out and no constant in memory, so every constant comes in the frame;
 *   - the reference (VXK_REF): compiled with the ICD by its own compiler, for the one vertex the fast build stops at (a specular
 *     lookup beyond the shine table, where Mesa calls pow);
 *   - the host tests: both, by gcc.
 * The arithmetic is Mesa 7.0.3's as this tree builds it, operation for operation and in its order: t_vb_lighttmp.h's
 * light_fast_rgba_single, light_fast_rgba and light_rgba_spec, t_vb_light.c's light_vx855 (light_rgba's one-sided case),
 * update_materials with _mesa_update_material for a colour array under GL_COLOR_MATERIAL, t_vb_fog.c's fog coordinate and blend
 * factor, and t_vertex_generic.c's inserts (insert_4f_viewport_n, insert_4ub_4f_bgra_n, insert_3ub_3f_bgr_3, insert_1ub_1f_1,
 * insert_2f_n, insert_4ub_ub_bgra_4). Each operation is rounded to single precision (SSE), as the host's build of Mesa rounds, so on
 * the host a draw's packets are the pipeline's word for word (gl/host/vxgl_host.c, the fuse check). */
#ifndef VXGL_FUSE_K_TYPES
#define VXGL_FUSE_K_TYPES
#include <stdint.h>
#define VXK_LIGHTS 8
/* mode */
#define VXK_UNLIT 0U
#define VXK_FAST1 1U /* light_fast_rgba_single */
#define VXK_FASTN 2U /* light_fast_rgba */
#define VXK_VX 3U    /* light_vx855 */
#define VXK_SPEC 4U  /* light_rgba_spec */
/* col_kind */
#define VXK_COL_UB 0U /* four bytes R G B A */
#define VXK_COL_F3 3U
#define VXK_COL_F4 4U
/* cm (the material attributes that follow the colour array) */
#define VXK_CM_AMBIENT 1U
#define VXK_CM_DIFFUSE 2U
#define VXK_CM_SPECULAR 4U
#define VXK_CM_EMISSION 8U
typedef struct vxk_light {
 uint32_t positional,spot;
 float vp_inf[3],h_inf[3],pos[3],dir[3];
 float cos_cutoff,inf_att,kc,kl,kq;
 float amb[3],dif[3],spe[3]; /* _MatAmbient[0], _MatDiffuse[0], _MatSpecular[0] */
 float la[3],ld[3],ls[3];    /* the light's own colours (a colour-material vertex makes the products) */
 const float *spot_tab;      /* _SpotExpTable: EXP_TABLE_SIZE pairs */
} vxk_light;
typedef struct vxk_frame {
 uint32_t first,end,mode;
 /* the store */
 uint8_t *out;uint32_t vs;
 uint32_t spec_on,fog_on;    /* the word at byte 20: its three colour bytes written, its fourth (the fog factor) written */
 uint32_t ntex,tex_off[2];
 /* positions: the projected coordinates */
 const uint8_t *ndc;uint32_t ndc_stride,ndc_size;float vp[6]; /* scale x y z, translation x y z */
 /* .842 (the clip test folded in): fold 1 reads the clip coordinates (four floats at clip, clip_stride apart) instead of ndc, makes each
  * vertex's clip bits (into cmask) and its projection itself, as the board's clip test does (vxgl_sse.c clip1: w < c and w < -c; 1 / w by
  * a divide; a vertex with bits, or one with w exactly 0, as (0, 0, 0, 1)), and adds to res: [0] the bits or-ed, [1] and-ed, [2] the
  * vertices with bits. Only an unlit draw of the plain shape (gl/vxgl_fuse.c fold_ok) */
 const uint8_t *clip;uint32_t clip_stride,fold;uint8_t *cmask;uint32_t *res;
 uint8_t cbits[16]; /* the compares' bits to Mesa's: [r] for w < x, y, z (bits 0-2), [8 + r] for w < -x, -y, -z */
 /* colour (unlit), or the colour array a material follows (lit, cm != 0) */
 const uint8_t *col;uint32_t col_stride,col_kind;
 const uint8_t *col1;uint32_t col1_stride; /* the secondary colour's input (unlit, three floats at least) */
 const uint8_t *tex[2];uint32_t tex_stride[2],tex_size[2];
 /* fog */
 uint32_t fog_mode,fog_plane; /* 0 none 1 LINEAR 2 EXP 3 EXP2; plane: the coordinate is plane . object position, else the float at fogp */
 const uint8_t *fogp;uint32_t fog_stride,fog_size;float plane[4],fog_end,fog_d;const float *exp_tab;
 /* lighting */
 const uint8_t *nrm;uint32_t nrm_stride;
 const uint8_t *pos;uint32_t pos_stride,pos_size; /* size: 3 reads x y z; 2 z is 0 */
 uint32_t nlights,local_viewer,rsqrt,spec_skip,cm;
 float base[3],alpha,eyez[3],shininess;
 float mat_amb[3],mat_emi[3],model_amb[3];
 const float *shine; /* the shine table's SHINE_TABLE_SIZE + 1 floats */
 vxk_light light[VXK_LIGHTS];
 /* constants (the board's build takes none from memory of its own) */
 float one,k255_256,k32768,half,three,k_shine,k_spot,e_m3f,e_m12,e_m30,e_p30,e_m30n,e_p30n,fog_max;
 float zero; /* 0 (compared with from here: with its registers full the compiler would take a 0 of its own from memory) */
 float sign,absm; /* the bits 80000000 and 7FFFFFFF (a negation and an absolute value without a constant of the compiler's) */
 double d_fog_scale,d_e_m10,d_e_m6,d_e_m3;
 uint32_t mxheld; /* .886 (CRITIQUE_884 S91, live A/B S91): 1 when the caller holds MXCSR at 1F80 (pl_run, vxgl_mx_held): the entry reads and writes it not at all */
} vxk_frame;
#endif

#ifndef VXK_TYPES_ONLY
#ifdef VXK_STANDALONE
#include <xmmintrin.h>
#include <emmintrin.h>
#endif

#undef VXK
#undef VXK_POW_STOP
#ifdef VXK_REF
#define VXK(x) vxkr_##x
#else
#define VXK_POW_STOP 1
/* (.897's S158 deleted in .899: T897 -1.4% to -2.4% on pitlane, all three boards: its entry carried 97 more instructions and 36 more stack
 * references than the kernel without it. .898's S159, the packed viewport and the one-load byte colour, deleted in .900A: T899 slower on every
 * board, pitlane -0.32% on the VX900 at a 0.10% spread: one entry again, .896's bytes) */
#define VXK(x) vxkf_##x
#endif

#undef K_INL
#if defined(__GNUC__)
#define K_INL static __inline __attribute__((always_inline))
#else
#define K_INL static __inline
#endif
#define K_ZERO (f->zero)
/* the float's bits and back */
K_INL uint32_t VXK(bits)(float x) {union {float f;uint32_t u;} t;t.f=x;return t.u;}
K_INL float VXK(fl)(uint32_t u) {union {float f;uint32_t u;} t;t.u=u;return t.f;}
#define K_FP(p,stride,j) ((const float*)((p)+(uint32_t)(j)*(stride)))
/* (int) f and (int) x, truncated (imports.h vx_itrunc, vx_itruncd: the same integer) */
#if defined(VXK_STANDALONE) || (defined(__GNUC__) && defined(__SSE2__))
/* (the sign and the magnitude through the frame's masks: a compiler's own negation takes its mask from memory of its own) */
#define K_NEG(x) _mm_cvtss_f32(_mm_xor_ps(_mm_set_ss(x),_mm_load_ss(&f->sign)))
#define K_ABS(x) _mm_cvtss_f32(_mm_and_ps(_mm_set_ss(x),_mm_load_ss(&f->absm)))
#define K_ITRUNC(f) ((int32_t)_mm_cvttss_si32(_mm_set_ss(f)))
#define K_ITRUNCD(x) ((int32_t)_mm_cvttsd_si32(_mm_set_sd(x)))
#define K_SQRT(x) _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x)))
/* (tests/gl_fuse_emu.py compares the board's bytes, run by an emulator whose rsqrtss and rcpss are 1 / sqrt(x) and 1 / x rounded, with the
 * host's build of this C: VXK_TEST_EXACT gives that build the emulator's two instructions, so the steps around them are compared bit for bit) */
#ifdef VXK_TEST_EXACT
#define K_RSQRT_SS(a) _mm_div_ss(_mm_set_ss(1.0f),_mm_sqrt_ss(a))
#define K_RCP_SS(a) _mm_div_ss(_mm_set_ss(1.0f),(a))
#else
#define K_RSQRT_SS(a) _mm_rsqrt_ss(a)
#define K_RCP_SS(a) _mm_rcp_ss(a)
#endif
K_INL float VXK(rsq)(const vxk_frame *f,float x) { /* imports.h vx_inv_sqrtf */
 if(f->rsqrt&&x>f->e_m30&&x<f->e_p30){__m128 a=_mm_set_ss(x),r=K_RSQRT_SS(a),t=_mm_mul_ss(_mm_mul_ss(r,r),a);
  t=_mm_mul_ss(_mm_mul_ss(_mm_sub_ss(_mm_set_ss(f->three),t),r),_mm_set_ss(f->half));return _mm_cvtss_f32(t);}
 return f->one/K_SQRT(x);
}
K_INL float VXK(rcp)(const vxk_frame *f,float x) { /* imports.h vx_recipf */
 if(f->rsqrt&&((x>f->e_m30&&x<f->e_p30)||(x<f->e_m30n&&x>f->e_p30n))){__m128 a=_mm_set_ss(x),r=K_RCP_SS(a),t=_mm_mul_ss(_mm_mul_ss(r,a),r);
  return _mm_cvtss_f32(_mm_sub_ss(_mm_add_ss(r,r),t));}
 return f->one/x;
}
#else /* the ICD's own compiler (the reference): Mesa's helpers, the same steps */
#define K_NEG(x) VXK(fl)(VXK(bits)(x)^0x80000000UL)
#define K_ABS(x) VXK(fl)(VXK(bits)(x)&0x7FFFFFFFUL)
#define K_ITRUNC(f) vx_itrunc(f)
#define K_ITRUNCD(x) vx_itruncd(x)
#define K_SQRT(x) ((float)sqrt((float)(x)))
K_INL float VXK(rsq)(const vxk_frame *f,float x) {(void)f;return vx_inv_sqrtf(x);}
K_INL float VXK(rcp)(const vxk_frame *f,float x) {(void)f;return vx_recipf(x);}
#endif

/* NORMALIZE_3FV */
K_INL void VXK(norm3)(const vxk_frame *f,float *v) {
 float len=(v[0]*v[0]+v[1]*v[1])+v[2]*v[2];
#ifdef VXK_POW_STOP
 /* (the board's build: a length of 0 scales by the frame's 1, which leaves each component as it is; the compiler makes this choice of a
  * branch itself, with a 1 of its own from memory) */
 {const float inv=f->one/K_SQRT(len),sc=len!=K_ZERO?inv:f->one;v[0]=v[0]*sc;v[1]=v[1]*sc;v[2]=v[2]*sc;}
#else
 if(len!=0.0f){len=f->one/K_SQRT(len);v[0]=v[0]*len;v[1]=v[1]*len;v[2]=v[2]*len;}
#endif
}
/* GET_SHINE_TAB_ENTRY: 0 done; 1 the entry is beyond the table (Mesa's pow: the reference build's) */
K_INL int VXK(shine)(const vxk_frame *f,float dp,float *out) {
 float x=dp*f->k_shine;int32_t k=K_ITRUNC(x);
 if(k==255&&dp==f->one){*out=f->one;return 0;} /* .847 ( outside VXGL review 4a): a dot product of exactly 1 (a face lit along the view) is pow(1, s) = 1, the table's
  * end: it left the fast kernel at every vertex for the reference one */
 if(k<0||k>254) {
#ifdef VXK_POW_STOP
  return 1;
#else
  {float r=(float)_mesa_pow(dp,f->shininess);*out=r>1e18F?1e18F:r;return 0;} /* kept finite, as GET_SHINE_TAB_ENTRY (.802; .817, E-L1: 1e18) */
#endif
 }
 *out=f->shine[k]+(x-(float)k)*(f->shine[k+1]-f->shine[k]);return 0;
}
/* a positional light's direction to it (VP, normalized) and attenuation at the vertex v: 0 the light gives nothing here (outside its cone) */
K_INL int VXK(local)(const vxk_frame *f,const vxk_light *l,const float *v,float *VP,float *att) {
 float d,a;
 VP[0]=l->pos[0]-v[0];VP[1]=l->pos[1]-v[1];VP[2]=l->pos[2]-v[2];
 if(f->rsqrt){float d2=(VP[0]*VP[0]+VP[1]*VP[1])+VP[2]*VP[2];
  if(d2>f->e_m12){float invd=VXK(rsq)(f,d2);d=d2*invd;VP[0]*=invd;VP[1]*=invd;VP[2]*=invd;}
  else d=K_SQRT(d2);}
 else{d=K_SQRT((VP[0]*VP[0]+VP[1]*VP[1])+VP[2]*VP[2]);
  if((double)d>f->d_e_m6){float invd=f->one/d;VP[0]*=invd;VP[1]*=invd;VP[2]*=invd;}}
 if(l->kl==K_ZERO&&l->kq==K_ZERO)a=l->kc==f->one?f->one:f->one/l->kc;
 else a=VXK(rcp)(f,l->kc+d*(l->kl+d*l->kq));
 if(l->spot){float pv=K_NEG((VP[0]*l->dir[0]+VP[1]*l->dir[1])+VP[2]*l->dir[2]);
  if(!(pv>=l->cos_cutoff))return 0; /* .869 (CRITIQUE_R8_866_U2 16): a NaN is outside the cone (it passed and poisoned the colour; the SSE path is NaN-safe) */
  {double x=(double)(pv*f->k_spot);int32_t k=K_ITRUNCD(x);float spot;
   if(k<0)k=0;else if(k>511)k=511; /* (Mesa reads its table at k unchecked; a NaN's k wraps to 0 in 32 bits) */
   spot=(float)((double)l->spot_tab[2*k]+(x-(double)k)*(double)l->spot_tab[2*k+1]);a*=spot;}}
 *att=a;return 1;
}
/* the half vector for a light with VP at the vertex v (changes VP) */
K_INL const float *VXK(half)(const vxk_frame *f,const vxk_light *l,const float *v,float *VP) {
 if(f->local_viewer){float e[3];e[0]=v[0];e[1]=v[1];e[2]=v[2];VXK(norm3)(f,e);VP[0]=VP[0]-e[0];VP[1]=VP[1]-e[1];VP[2]=VP[2]-e[2];VXK(norm3)(f,VP);return VP;}
 if(l->positional){VP[0]+=f->eyez[0];VP[1]+=f->eyez[1];VP[2]+=f->eyez[2];VXK(norm3)(f,VP);return VP;}
 return l->h_inf;
}
/* A colour-material vertex (update_materials: COPY_CLEAN_4V, then _mesa_update_material's products): the base colour, the alpha and each
 * light's products that follow the colour c; pa pd ps name each light's three products (the frame's own where the colour is not followed) */
K_INL void VXK(cmat)(const vxk_frame *f,const float *c,float *base,float *alpha,float (*t)[9],const float **pa,const float **pd,const float **ps) {
 const uint32_t cm=f->cm,nl=f->nlights;uint32_t i;
 if(cm&(VXK_CM_EMISSION|VXK_CM_AMBIENT)){const float *e=(cm&VXK_CM_EMISSION)?c:f->mat_emi,*am=(cm&VXK_CM_AMBIENT)?c:f->mat_amb;
  base[0]=e[0]+am[0]*f->model_amb[0];base[1]=e[1]+am[1]*f->model_amb[1];base[2]=e[2]+am[2]*f->model_amb[2];}
 if(cm&VXK_CM_DIFFUSE)*alpha=f->col_kind==VXK_COL_F4?c[3]:f->one;
 for(i=0;i<nl;i++){const vxk_light *l=&f->light[i];
  if(cm&VXK_CM_AMBIENT){t[i][0]=l->la[0]*c[0];t[i][1]=l->la[1]*c[1];t[i][2]=l->la[2]*c[2];pa[i]=&t[i][0];}else pa[i]=l->amb;
  if(cm&VXK_CM_DIFFUSE){t[i][3]=l->ld[0]*c[0];t[i][4]=l->ld[1]*c[1];t[i][5]=l->ld[2]*c[2];pd[i]=&t[i][3];}else pd[i]=l->dif;
  if(cm&VXK_CM_SPECULAR){t[i][6]=l->ls[0]*c[0];t[i][7]=l->ls[1]*c[1];t[i][8]=l->ls[2]*c[2];ps[i]=&t[i][6];}else ps[i]=l->spe;}
}
/* the lit colour of vertex j (rgba, and spec for VXK_SPEC) by the function mode names: 0 done, 1 stopped at a shine entry beyond the table */
K_INL int VXK(lit)(const vxk_frame *f,const uint32_t mode,const int cm,uint32_t j,float *rgba,float *spec) {
 const float *n=K_FP(f->nrm,f->nrm_stride,j);
 const uint32_t nl=f->nlights;uint32_t i;
 float base[3],alpha=f->alpha,t[VXK_LIGHTS][9];const float *pa[VXK_LIGHTS],*pd[VXK_LIGHTS],*ps[VXK_LIGHTS];
 base[0]=f->base[0];base[1]=f->base[1];base[2]=f->base[2];
 if(cm)VXK(cmat)(f,K_FP(f->col,f->col_stride,j),base,&alpha,t,pa,pd,ps);
#define K_AMB(i) (cm?pa[i]:f->light[i].amb)
#define K_DIF(i) (cm?pd[i]:f->light[i].dif)
#define K_SPE(i) (cm?ps[i]:f->light[i].spe)
 if(mode==VXK_FAST1){const vxk_light *l=&f->light[0];const float *am=K_AMB(0),*di,*sp3;
  float b0=am[0]+base[0],b1=am[1]+base[1],b2=am[2]+base[2];
  const float ndv=(n[0]*l->vp_inf[0]+n[1]*l->vp_inf[1])+n[2]*l->vp_inf[2];
  if(ndv<K_ZERO){rgba[0]=b0;rgba[1]=b1;rgba[2]=b2;rgba[3]=alpha;return 0;}
  {const float ndh=(n[0]*l->h_inf[0]+n[1]*l->h_inf[1])+n[2]*l->h_inf[2];
   di=K_DIF(0);b0+=ndv*di[0];b1+=ndv*di[1];b2+=ndv*di[2];
   if(ndh>K_ZERO&&!f->spec_skip){float sp;if(VXK(shine)(f,ndh,&sp))return 1;sp3=K_SPE(0);b0+=sp*sp3[0];b1+=sp*sp3[1];b2+=sp*sp3[2];}
   rgba[0]=b0;rgba[1]=b1;rgba[2]=b2;rgba[3]=alpha;return 0;}
 }
 if(mode==VXK_FASTN){float s0=base[0],s1=base[1],s2=base[2];
  for(i=0;i<nl;i++){const vxk_light *l=&f->light[i];const float *am=K_AMB(i);float ndv;
   s0+=am[0];s1+=am[1];s2+=am[2];
   ndv=(n[0]*l->vp_inf[0]+n[1]*l->vp_inf[1])+n[2]*l->vp_inf[2];
   if(ndv>K_ZERO){const float *di=K_DIF(i);float ndh;
    s0+=ndv*di[0];s1+=ndv*di[1];s2+=ndv*di[2];
    ndh=(n[0]*l->h_inf[0]+n[1]*l->h_inf[1])+n[2]*l->h_inf[2];
    if(ndh>K_ZERO&&!f->spec_skip){const float *sp3=K_SPE(i);float sp;if(VXK(shine)(f,ndh,&sp))return 1;s0+=sp*sp3[0];s1+=sp*sp3[1];s2+=sp*sp3[2];}}}
  rgba[0]=s0;rgba[1]=s1;rgba[2]=s2;rgba[3]=alpha;return 0;
 }
 {float v[3];const float *p=K_FP(f->pos,f->pos_stride,j);
  v[0]=p[0];v[1]=p[1];v[2]=f->pos_size>2?p[2]:K_ZERO;
  if(mode==VXK_VX){float s0=base[0],s1=base[1],s2=base[2];
   for(i=0;i<nl;i++){const vxk_light *l=&f->light[i];float VP[3],att,ndv,ndh,c0,c1,c2;const float *h,*am,*di;
    if(!l->positional){VP[0]=l->vp_inf[0];VP[1]=l->vp_inf[1];VP[2]=l->vp_inf[2];att=l->inf_att;}
    else if(!VXK(local)(f,l,v,VP,&att))continue;
    if((int32_t)VXK(bits)(att)<(int32_t)VXK(bits)(f->e_m3f))continue;
    am=K_AMB(i);
    ndv=(n[0]*VP[0]+n[1]*VP[1])+n[2]*VP[2];
    if(VXK(bits)(ndv)>0x80000000UL){s0+=att*am[0];s1+=att*am[1];s2+=att*am[2];continue;}
    di=K_DIF(i);c0=am[0];c1=am[1];c2=am[2];c0+=ndv*di[0];c1+=ndv*di[1];c2+=ndv*di[2];
    if(!f->spec_skip){ /* .847 (outside VXGL review 3a): no half vector (two normalisations with a local viewer) when no light has specular */
     h=VXK(half)(f,l,v,VP);
     ndh=f->one*((n[0]*h[0]+n[1]*h[1])+n[2]*h[2]);
     if((int32_t)VXK(bits)(ndh)>0){const float *sp3=K_SPE(i);float sp;if(VXK(shine)(f,ndh,&sp))return 1;c0+=sp*sp3[0];c1+=sp*sp3[1];c2+=sp*sp3[2];}}
    s0+=att*c0;s1+=att*c1;s2+=att*c2;}
   rgba[0]=s0;rgba[1]=s1;rgba[2]=s2;rgba[3]=alpha;return 0;
  }
  /* VXK_SPEC: light_rgba_spec, one side */
  {float s0=base[0],s1=base[1],s2=base[2],p0=K_ZERO,p1=K_ZERO,p2=K_ZERO;
   for(i=0;i<nl;i++){const vxk_light *l=&f->light[i];float VP[3],att,ndv,ndh,c0,c1,c2;const float *h,*am,*di;
    if(!l->positional){VP[0]=l->vp_inf[0];VP[1]=l->vp_inf[1];VP[2]=l->vp_inf[2];att=l->inf_att;}
    else if(!VXK(local)(f,l,v,VP,&att))continue;
    if((double)att<f->d_e_m3)continue;
    am=K_AMB(i);
    ndv=(n[0]*VP[0]+n[1]*VP[1])+n[2]*VP[2];
    if(ndv<K_ZERO){s0+=att*am[0];s1+=att*am[1];s2+=att*am[2];continue;}
    di=K_DIF(i);c0=am[0];c1=am[1];c2=am[2];c0+=ndv*di[0];c1+=ndv*di[1];c2+=ndv*di[2];
    s0+=att*c0;s1+=att*c1;s2+=att*c2;
    if(!f->spec_skip){ /* .847 (3a) */
     h=VXK(half)(f,l,v,VP);
     ndh=f->one*((n[0]*h[0]+n[1]*h[1])+n[2]*h[2]);
     if(ndh>K_ZERO){const float *sp3=K_SPE(i);float sp;if(VXK(shine)(f,ndh,&sp))return 1;
      if((double)sp>f->d_e_m10){sp*=att;p0+=sp*sp3[0];p1+=sp*sp3[1];p2+=sp*sp3[2];}}}}
   rgba[0]=s0;rgba[1]=s1;rgba[2]=s2;rgba[3]=alpha;spec[0]=p0;spec[1]=p1;spec[2]=p2;return 0;}}
#undef K_AMB
#undef K_DIF
#undef K_SPE
}
/* t_vb_fog.c: the fog coordinate of vertex j and its blend factor */
K_INL float VXK(fog)(const vxk_frame *f,uint32_t j) {
 const float *c=K_FP(f->fogp,f->fog_stride,j);float z,r;
 if(f->fog_plane){
  if(f->fog_size==2)z=(c[0]*f->plane[0]+c[1]*f->plane[1])+f->plane[3];
  else if(f->fog_size==3)z=((c[0]*f->plane[0]+c[1]*f->plane[1])+c[2]*f->plane[2])+f->plane[3];
  else z=((c[0]*f->plane[0]+c[1]*f->plane[1])+c[2]*f->plane[2])+c[3]*f->plane[3];}
 else z=c[0];
 z=K_ABS(z);
 if(f->fog_mode==1){r=(f->fog_end-z)*f->fog_d;return r<K_ZERO?K_ZERO:(r>f->one?f->one:r);}
 {float narg=f->fog_mode==2?f->fog_d*z:f->fog_d*z*z,x=(float)((double)narg*f->d_fog_scale);int32_t k=K_ITRUNC(x);
  if((uint32_t)k>254U)return f->fog_max; /* .882 (CRITIQUE_R12_880B R10-172): past the table, or a NaN (k 0x80000000): full fog, as ref_fog
   * (the index wrapped to 0 gave a NaN factor, which packed to 255: no fog) */
  return f->exp_tab[k]+(x-(float)k)*(f->exp_tab[k+1]-f->exp_tab[k]);}
}
/* two words copied as they are (a coordinate set's s t) */
#if defined(__GNUC__)
#define K_COPY2(d,s) __builtin_memcpy((d),(s),8)
#define K_COPY1(d,s) __builtin_memcpy((d),(s),4)
#define K_RESTRICT __restrict
#else
#define K_COPY2(d,s) do{((uint32_t*)(d))[0]=((const uint32_t*)(s))[0];((uint32_t*)(d))[1]=((const uint32_t*)(s))[1];}while(0)
#define K_COPY1(d,s) do{((uint32_t*)(d))[0]=((const uint32_t*)(s))[0];}while(0)
#define K_RESTRICT
#endif
/* UNCLAMPED_FLOAT_TO_UBYTE with its two constants in hand */
K_INL uint32_t VXK(ubk)(float x,const float k255,const float k32768) {
 union {float f;int32_t i;} t,u;uint32_t r;t.f=x;
 u.f=x*k255+k32768;r=(uint32_t)u.i&255U; /* (made for every x and kept for 0 <= x < 0.996: the same byte, no branch a channel) */
 if(t.i>=0x3f7f0000L)r=255;
 if(t.i<0)r=0;
 return r;
}
/* the rest of a vertex after its colour word cw and secondary word sw: position (insert_4f_viewport_n), the word at 20, the coordinate sets */
#define K_TAIL(J) do{ \
  const float *p_=(const float*)(ndc+(J)*ndc_st);float *of_=(float*)o; \
  of_[0]=sx*p_[0]+tx; \
  if(nsz>=4){of_[1]=sy*p_[1]+ty;of_[2]=sz*p_[2]+tz;of_[3]=p_[3];} \
  else{of_[1]=nsz>=2?sy*p_[1]+ty:ty;of_[2]=nsz>=3?sz*p_[2]+tz:tz;of_[3]=one;} \
  ((uint32_t*)o)[4]=cw; \
  if(spec_on){if(fog_on)((uint32_t*)o)[5]=sw|(VXK(ubk)(VXK(fog)(f,(J)),k255,k32768)<<24);else{o[20]=(uint8_t)sw;o[21]=(uint8_t)(sw>>8);o[22]=(uint8_t)(sw>>16);}} \
  else if(fog_on)o[23]=(uint8_t)VXK(ubk)(VXK(fog)(f,(J)),k255,k32768); \
  if(ntex){const uint8_t *t_=t0+(J)*t0_st;uint8_t *d_=o+f->tex_off[0]; \
   if(t0_sz>1)K_COPY2(d_,t_);else{K_COPY1(d_,t_);((uint32_t*)d_)[1]=0;} \
   if(ntex>1){t_=t1+(J)*t1_st;d_=o+f->tex_off[1];if(t1_sz>1)K_COPY2(d_,t_);else{K_COPY1(d_,t_);((uint32_t*)d_)[1]=0;}}} \
 }while(0)
/* an unlit run of the commonest shape (four projected coordinates, no word at 20, 2-float sets) with the colour word by COL and NT sets */
#define K_VP4(P,OUT) {(OUT)[0]=sx*(P)[0]+tx;(OUT)[1]=sy*(P)[1]+ty;(OUT)[2]=sz*(P)[2]+tz;(OUT)[3]=(P)[3];}
#define K_PLAIN(COL,TEX) for(;j<end;j++,o+=vs){const float *p_=(const float*)(ndc+j*ndc_st);float *of_=(float*)o;uint32_t cw; \
  COL; \
  K_VP4(p_,of_);((uint32_t*)o)[4]=cw; \
  TEX; }
/* .842: K_PLAIN with the clip test and the projection made here from the clip coordinates (fold): K_FOLD the vertex at P, its bits to M,
 * its window position to OUT (the four floats), as vxgl_sse.c clip1 and the plain loop's viewport would have made them */
#if defined(VXK_STANDALONE) || (defined(__GNUC__) && defined(__SSE2__))
#define K_FOLD_SET const __m128 sg4_=_mm_set1_ps(f->sign),s4_=_mm_setr_ps(sx,sy,sz,K_ZERO),t4_=_mm_setr_ps(tx,ty,tz,K_ZERO);
#define K_FOLD0(OUT) _mm_storeu_ps(OUT,_mm_add_ps(_mm_mul_ps(_mm_setzero_ps(),s4_),t4_)) /* (.897's S158 stored t4_ here: deleted with it) */
#define K_FOLD(P,M,OUT) {const __m128 c_=_mm_loadu_ps(P),w4_=_mm_shuffle_ps(c_,c_,0xFF); \
  const uint32_t r_=(uint32_t)_mm_movemask_ps(_mm_cmplt_ps(w4_,c_))|((uint32_t)_mm_movemask_ps(_mm_cmplt_ps(w4_,_mm_xor_ps(c_,sg4_)))<<4); \
  M=(uint32_t)f->cbits[r_&7U]|(uint32_t)f->cbits[8U+((r_>>4)&7U)]; \
  if(M||_mm_cvtss_f32(w4_)==K_ZERO){K_FOLD0(OUT);(OUT)[3]=one;} \
  else{const __m128 v_=_mm_div_ss(_mm_set_ss(one),w4_),v4_=_mm_shuffle_ps(v_,v_,0); \
   _mm_storeu_ps(OUT,_mm_add_ps(_mm_mul_ps(_mm_mul_ps(c_,v4_),s4_),t4_));(OUT)[3]=_mm_cvtss_f32(v_);}}
#else
#define K_FOLD_SET
#define K_FOLD(P,M,OUT) {const float cx_=(P)[0],cy_=(P)[1],cz_=(P)[2],cv_=(P)[3];float x_,y_,z_,w_;M=0; \
  if(cv_<cx_)M|=0x01U;if(cv_<K_NEG(cx_))M|=0x02U;if(cv_<cy_)M|=0x04U;if(cv_<K_NEG(cy_))M|=0x08U;if(cv_<cz_)M|=0x20U;if(cv_<K_NEG(cz_))M|=0x10U; \
  if(M||cv_==K_ZERO){x_=K_ZERO;y_=K_ZERO;z_=K_ZERO;w_=one;}else{w_=one/cv_;x_=cx_*w_;y_=cy_*w_;z_=cz_*w_;} \
  (OUT)[0]=sx*x_+tx;(OUT)[1]=sy*y_+ty;(OUT)[2]=sz*z_+tz;(OUT)[3]=w_;}
#endif
#define K_PLAINC(COL,TEX) for(;j<end;j++,o+=vs){const float *p_=(const float*)(clp+j*clp_st);float *of_=(float*)o;uint32_t cw,m_; \
  K_FOLD(p_,m_,of_) \
  cmk[j]=(uint8_t)m_;if(m_){nout++;andm&=m_;orm|=m_;} \
  COL; \
  ((uint32_t*)o)[4]=cw; \
  TEX; }
#define K_T0
#define K_T1 K_COPY2(o+20,t0+j*t0_st)
#define K_T2 K_COPY2(o+20,t0+j*t0_st);K_COPY2(o+28,t1+j*t1_st)
#define K_CUB {const uint8_t *c_=col+j*col_st;cw=(uint32_t)c_[2]|((uint32_t)c_[1]<<8)|((uint32_t)c_[0]<<16)|((uint32_t)c_[3]<<24);}
#define K_CF4 {const float *c_=(const float*)(col+j*col_st);cw=VXK(ubk)(c_[2],k255,k32768)|(VXK(ubk)(c_[1],k255,k32768)<<8)|(VXK(ubk)(c_[0],k255,k32768)<<16)|(VXK(ubk)(c_[3],k255,k32768)<<24);}
#define K_CF3 {const float *c_=(const float*)(col+j*col_st);cw=VXK(ubk)(c_[2],k255,k32768)|(VXK(ubk)(c_[1],k255,k32768)<<8)|(VXK(ubk)(c_[0],k255,k32768)<<16)|0xFF000000UL;}
/* the vertices first .. end - 1 into the store; returns end, or the vertex it stopped at (VXK_POW_STOP: nothing of that vertex is written) */
K_INL uint32_t VXK(body)(const vxk_frame *K_RESTRICT f)
{
 uint32_t j=f->first;const uint32_t end=f->end,vs=f->vs,nsz=f->ndc_size,ntex=f->ntex,spec_on=f->spec_on,fog_on=f->fog_on,mode=f->mode;
 const float sx=f->vp[0],sy=f->vp[1],sz=f->vp[2],tx=f->vp[3],ty=f->vp[4],tz=f->vp[5],one=f->one,k255=f->k255_256,k32768=f->k32768;
 const uint8_t *const ndc=f->ndc,*const col=f->col,*const t0=f->tex[0],*const t1=f->tex[1];
 const uint32_t ndc_st=f->ndc_stride,col_st=f->col_stride,t0_st=f->tex_stride[0],t1_st=f->tex_stride[1],t0_sz=f->tex_size[0],t1_sz=f->tex_size[1];
 uint8_t *K_RESTRICT o=f->out+j*vs;
 if(mode==VXK_UNLIT){const uint32_t kind=f->col_kind;
  if(nsz==4&&!spec_on&&!fog_on&&(ntex<1||(t0_sz>1&&f->tex_off[0]==20))&&(ntex<2||(t1_sz>1&&f->tex_off[1]==28))){
#ifndef VXK_REF /* (the fold is the fast build's only: the reference runs only at a lit vertex's stop, and Watcom's x87 would not round as SSE does) */
   if(f->fold){const uint8_t *const clp=f->clip;const uint32_t clp_st=f->clip_stride;uint8_t *const cmk=f->cmask;uint32_t orm=0,andm=0x3FU,nout=0;K_FOLD_SET
    if(kind==VXK_COL_UB){if(ntex==0){K_PLAINC(K_CUB,K_T0)}else if(ntex==1){K_PLAINC(K_CUB,K_T1)}else{K_PLAINC(K_CUB,K_T2)}}
    else if(kind==VXK_COL_F4){if(ntex==0){K_PLAINC(K_CF4,K_T0)}else if(ntex==1){K_PLAINC(K_CF4,K_T1)}else{K_PLAINC(K_CF4,K_T2)}}
    else{if(ntex==0){K_PLAINC(K_CF3,K_T0)}else if(ntex==1){K_PLAINC(K_CF3,K_T1)}else{K_PLAINC(K_CF3,K_T2)}}
    f->res[0]|=orm;f->res[1]&=andm;f->res[2]+=nout;return end;}
#endif
   if(kind==VXK_COL_UB){if(ntex==0){K_PLAIN(K_CUB,K_T0)}else if(ntex==1){K_PLAIN(K_CUB,K_T1)}else{K_PLAIN(K_CUB,K_T2)}}
   else if(kind==VXK_COL_F4){if(ntex==0){K_PLAIN(K_CF4,K_T0)}else if(ntex==1){K_PLAIN(K_CF4,K_T1)}else{K_PLAIN(K_CF4,K_T2)}}
   else{if(ntex==0){K_PLAIN(K_CF3,K_T0)}else if(ntex==1){K_PLAIN(K_CF3,K_T1)}else{K_PLAIN(K_CF3,K_T2)}}
   return end;}
  for(;j<end;j++,o+=vs){uint32_t cw,sw=0;
   if(kind==VXK_COL_UB)K_CUB else if(kind==VXK_COL_F4)K_CF4 else K_CF3
   if(spec_on){const float *c_=(const float*)(f->col1+j*f->col1_stride);sw=VXK(ubk)(c_[2],k255,k32768)|(VXK(ubk)(c_[1],k255,k32768)<<8)|(VXK(ubk)(c_[0],k255,k32768)<<16);}
   K_TAIL(j);}
  return end;}
 /* lit: the colours first (a stop writes nothing of its vertex); a loop for each lighting function, with and without a colour array followed */
#define K_LIT(MODE,CM) for(;j<end;j++,o+=vs){float rgba[4],sp[3];uint32_t cw,sw=0; \
  if(VXK(lit)(f,MODE,CM,j,rgba,sp))return j; \
  cw=VXK(ubk)(rgba[2],k255,k32768)|(VXK(ubk)(rgba[1],k255,k32768)<<8)|(VXK(ubk)(rgba[0],k255,k32768)<<16)|(VXK(ubk)(rgba[3],k255,k32768)<<24); \
  if(MODE==VXK_SPEC&&spec_on)sw=VXK(ubk)(sp[2],k255,k32768)|(VXK(ubk)(sp[1],k255,k32768)<<8)|(VXK(ubk)(sp[0],k255,k32768)<<16); \
  if(plain){const float *p_=(const float*)(ndc+j*ndc_st);float *of_=(float*)o; /* the commonest shape: four coordinates, the fog byte or nothing at 20, 2-float sets */ \
   K_VP4(p_,of_);((uint32_t*)o)[4]=cw; \
   if(fog_on)o[23]=(uint8_t)VXK(ubk)(VXK(fog)(f,j),k255,k32768); \
   if(ntex){K_COPY2(o+toff0,t0+j*t0_st);if(ntex>1)K_COPY2(o+toff1,t1+j*t1_st);}} \
  else K_TAIL(j);}
 {const int cm=f->cm!=0,plain=nsz==4&&!spec_on&&(ntex<1||t0_sz>1)&&(ntex<2||t1_sz>1);const uint32_t toff0=f->tex_off[0],toff1=f->tex_off[1];
  if(mode==VXK_FAST1){if(cm){K_LIT(VXK_FAST1,1)}else{K_LIT(VXK_FAST1,0)}}
  else if(mode==VXK_FASTN){if(cm){K_LIT(VXK_FASTN,1)}else{K_LIT(VXK_FASTN,0)}}
  else if(mode==VXK_VX){if(cm){K_LIT(VXK_VX,1)}else{K_LIT(VXK_VX,0)}}
  else{if(cm){K_LIT(VXK_SPEC,1)}else{K_LIT(VXK_SPEC,0)}}}
 return end;
}
#undef K_LIT
#ifdef VXK_STANDALONE
/* the board's entry: MXCSR 1F80 for the run (every exception masked, round to nearest: a program may have left it otherwise), then as it was */
#define VXK_ENTRY vxgl_fuse_kernel
uint32_t VXK_ENTRY(vxk_frame *f) {const uint32_t h=f->mxheld;unsigned mx=0x1F80U;uint32_t r;if(!h){mx=_mm_getcsr();if((mx&0xFFC0U)!=0x1F80U)_mm_setcsr(0x1F80);}r=VXK(body)(f);if(!h&&((_mm_getcsr()^mx)&0xFFC0U))_mm_setcsr(mx);return r;} /* .843 (REVIEW_841K 8c): the two loads only when the control bits differ (as the ICD's guards since .840) */ /* .886 (S91): h, the caller holds 1F80: no read or write of MXCSR (one body: the kernel inlines it) */
#else
static uint32_t VXK(run)(vxk_frame *f) {return VXK(body)(f);}
#endif
#undef K_COPY2
#undef K_COPY1
#undef K_RESTRICT
#undef K_TAIL
#undef K_PLAIN
#undef K_PLAINC
#undef K_FOLD
#undef K_FOLD_SET
#undef K_FOLD0
#undef K_VP4
#undef VXK_ENTRY
#undef K_T0
#undef K_T1
#undef K_T2
#undef K_CUB
#undef K_CF4
#undef K_CF3
#undef K_NEG
#undef K_ABS
#undef K_FP
#undef K_ITRUNC
#undef K_ITRUNCD
#undef K_SQRT
#undef K_INL
#undef K_ZERO
#undef K_RSQRT_SS
#undef K_RCP_SS
#endif /* VXK_TYPES_ONLY */
