/* .545: the indexed pass-through's span (ix_pass), four vertices at a time where the processor has SSE2 (included by vx_d3d_core.c after
 * ix_check and fast_vertex_pre_w). GTA3 on .544, T&L off: the HAL took 39 ms of a 132 ms frame on pretransformed vertices, its first
 * functions fast_vertex_pre_w, ix_pass and ix_check: per vertex a call, the template's fields read again, a dozen branches.
 *
 * Two kernels over one frame (vxs_frame):
 *   vxs_check  the span's vertices tested as ix_check tests them (x and y inside the viewport or the guard band, 0 <= z <= 1 by the
 *              bits, rhw positive and finite), four at a time: the 16 bytes x y z rhw of four vertices transposed, the tests as biased
 *              signed compares. Returns how many leading vertices pass, a multiple of four or the first that fails; the caller tests the
 *              rest (fewer than four, or the one that failed) with ix_check, so the result is ix_check's.
 *   vxs_conv   the span's vertices into the packet's records as fast_vertex_pre_w writes them (no snapping, no ZBIAS, the vertex's own
 *              colours: the only case ix_pass has with them off): x y z with -0 as +0 (one pcmpeqd/pandn on the 16 bytes; rhw as it is),
 *              the colour word or white, the specular word or 0xFF000000 or 0, the coordinate words with a non-finite word as 0, the
 *              second set or the first again. Ten words a vertex, in vertex order, at wstride bytes apart (40).
 *
 *   vxs_max16  the largest index of an INDEXEDTRIANGLELIST2 token (the check that every index is below vv_lim), eight at a time
 *              (pmaxsw on the indices xor 0x8000); the tail one at a time.
 *
 * The board: src/vx_hal_sse.asm (wasm, the instructions as bytes: tools/hal_asm.py writes it); the C below is the reference, used on the
 * host, on the board without SSE2 (vx_d3d_sse2 0), and against the bytes in tests/test_hal_asm.c. */
/* VXS KERNELS BEGIN */
typedef struct {
 /* 0 */ const uint8_t *vb;           /* the span's first vertex */
 /* 4 */ uint32_t stride,n;           /* the vertex stride; the vertices */
 /* 12 */ uint32_t *w;                /* vxs_conv: the first record */
 /* 16 */ uint32_t wstride;           /* bytes from one record to the next (40) */
 /* 20 */ uint32_t coff;              /* the colour's offset, 0: none (white) */
 /* 24 */ uint32_t smode,soff;        /* specular: 0 none (0), 1 white (0xFF000000), 2 the word at soff */
 /* 32 */ uint32_t t0,v0on;           /* the first set's offset (0: no coordinates, 0 0), its second word read */
 /* 40 */ uint32_t two,t1,v1on;       /* two units: the second set's offset (0: 0 0), its second word read; one unit: the first set again */
 /* 52 */ const uint32_t *xy;         /* .767: vxs_convg: the grid words, an x y pair a vertex (the ICD's snapped positions) */
 /* 56 */ uint32_t pad1,pad2;
 /* 64 */ uint32_t xlo,xrange,ylo,yrange; /* GB_IN's: w - lo <= range */
 /* 80 */ uint32_t xg,yg;             /* 0xFFFFFFFF: the guard band also takes 0x80000000..0xBF000000 (tc.guard and lo 0) */
 /* 88 */ uint32_t pad3,pad4;
 /* 96: the kernels' lane constants (the C does not read them): fixed (vxs_init) */
 /* 96 */ uint32_t kbias[4],kgu[4],kz[4],kw[4],kone[4],kneg0[4]; /* 0x80000000; 0xBF000000, 0x3F800000, 0x7F7FFFFF each xor the bias; 1; -0 in lanes 0-2 */
 /* 192: the template's (vxs_tc) */
 /* 192 */ uint32_t kxlo[4],kxr[4],kylo[4],kyr[4],kxg[4],kyg[4]; /* xlo, xrange ^ bias, ylo, yrange ^ bias, xg, yg (.545's vxs_check; not read since .767) */
 /* 288: .767: vxs_check's constants by lane (x, y, z, rhw), the template's (vxs_tc): k1 = bias - lo, rb1 = range ^ bias with lo and range
  * xlo / xrange, ylo / yrange, 0 / 0x3F800000, 1 / 0x7F7FFFFE; rb2 = 0xBF000000 (the guard's words are the signed values up to it);
  * ng = all ones in a lane with no guard alternative (xg or yg 0; z and rhw always) */
 /* 288 */ uint32_t k1[4],rb1[4],rb2[4],ng[4];
} vxs_frame;
static uint32_t vxs_check_c(const vxs_frame *f) {
 uint32_t i;const uint8_t *p=f->vb;
 for(i=0;i<f->n;i++,p+=f->stride){const uint32_t x=u32(p),y=u32(p+4),z=u32(p+8),w=u32(p+12);
  const int gx=x-f->xlo<=f->xrange||(f->xg&&x>=0x80000000UL&&x<=0xBF000000UL),gy=y-f->ylo<=f->yrange||(f->yg&&y>=0x80000000UL&&y<=0xBF000000UL);
  if(!(gx&&gy&&z<=0x3F800000UL&&w-1UL<0x7F7FFFFFUL))break;}
 return i;
}
static uint32_t vxs_fin(uint32_t u) {return (u&0x7F800000UL)==0x7F800000UL?0:u;}
static void vxs_conv_c(const vxs_frame *f) {
 uint32_t i;const uint8_t *p=f->vb;uint8_t *o=(uint8_t*)f->w;
 for(i=0;i<f->n;i++,p+=f->stride,o+=f->wstride){uint32_t *w=(uint32_t*)(void*)o,x=u32(p),y=u32(p+4),z=u32(p+8),u=0,v=0;
  if(x==0x80000000UL)x=0;if(y==0x80000000UL)y=0;if(z==0x80000000UL)z=0;
  if(f->t0){u=vxs_fin(u32(p+f->t0));if(f->v0on)v=vxs_fin(u32(p+f->t0+4));}
  w[0]=x;w[1]=y;w[2]=z;w[3]=u32(p+12);w[4]=f->coff?u32(p+f->coff):0xFFFFFFFFUL;
  w[5]=f->smode==2?u32(p+f->soff):f->smode==1?0xFF000000UL:0;w[6]=u;w[7]=v;
  if(f->two){uint32_t u1=0,v1=0;if(f->t1){u1=vxs_fin(u32(p+f->t1));if(f->v1on)v1=vxs_fin(u32(p+f->t1+4));}w[8]=u1;w[9]=v1;}
  else{w[8]=u;w[9]=v;}
 }
}
/* .767: vxs_conv_c with x and y the pair at f->xy (the OpenGL ICD's grid words, vx_d3d_gl_presnap: taken as they are, as gw_vertex takes
 * them), not the vertex's own: the ten words gw_vertex writes for a store vertex under the ICD's snap, a run of vertices at a time */
static void vxs_convg_c(const vxs_frame *f) {
 uint32_t i;const uint8_t *p=f->vb;uint8_t *o=(uint8_t*)f->w;const uint32_t *xy=f->xy;
 for(i=0;i<f->n;i++,p+=f->stride,o+=f->wstride,xy+=2){uint32_t *w=(uint32_t*)(void*)o,z=u32(p+8),u=0,v=0;
  if(z==0x80000000UL)z=0;
  if(f->t0){u=vxs_fin(u32(p+f->t0));if(f->v0on)v=vxs_fin(u32(p+f->t0+4));}
  w[0]=xy[0];w[1]=xy[1];w[2]=z;w[3]=u32(p+12);w[4]=f->coff?u32(p+f->coff):0xFFFFFFFFUL;
  w[5]=f->smode==2?u32(p+f->soff):f->smode==1?0xFF000000UL:0;w[6]=u;w[7]=v;
  if(f->two){uint32_t u1=0,v1=0;if(f->t1){u1=vxs_fin(u32(p+f->t1));if(f->v1on)v1=vxs_fin(u32(p+f->t1+4));}w[8]=u1;w[9]=v1;}
  else{w[8]=u;w[9]=v;}
 }
}
/* the largest of count 16-bit indices (INDEXEDTRIANGLELIST2's token: three a triangle, back to back) */
static uint32_t vxs_max16_c(const uint8_t *p,uint32_t count) {uint32_t m=0,k,a;for(k=0;k<count;k++){a=(uint32_t)p[k*2]|(uint32_t)p[k*2+1]<<8;if(a>m)m=a;}return m;}
/* .645: count 16-bit indices copied to dst, with their smallest and largest (mm[0], mm[1]; 0xFFFF and 0 for none): the driver's T&L
 * stages an INDEXEDTRIANGLELIST2's indices and needs their range (tn_draw's loop did it one index at a time, with two compares each:
 * the largest single line of the T&L on the host's count, 11% of it) */
static void vxs_cmm16_c(const uint8_t *p,uint16_t *dst,uint32_t count,uint32_t *mm) {uint32_t lo=0xFFFF,hi=0,k,a;
 for(k=0;k<count;k++){a=(uint32_t)p[k*2]|(uint32_t)p[k*2+1]<<8;dst[k]=(uint16_t)a;if(a<lo)lo=a;if(a>hi)hi=a;}mm[0]=lo;mm[1]=hi;}
/* .767: the smallest and the largest of count 16-bit indices (mm[0], mm[1]; 0xFFFF and 0 for none): vxs_cmm16 without the copy */
static void vxs_mm16_c(const uint8_t *p,uint32_t count,uint32_t *mm) {uint32_t lo=0xFFFF,hi=0,k,a;
 for(k=0;k<count;k++){a=(uint32_t)p[k*2]|(uint32_t)p[k*2+1]<<8;if(a<lo)lo=a;if(a>hi)hi=a;}mm[0]=lo;mm[1]=hi;}
/* .767: count 16-bit indices copied to dst with gain added to each (the sum's low 16 bits) */
static void vxs_add16_c(uint16_t *dst,const uint8_t *src,uint32_t count,uint32_t gain) {uint32_t k;
 for(k=0;k<count;k++)dst[k]=(uint16_t)(((uint32_t)src[k*2]|(uint32_t)src[k*2+1]<<8)+gain);}
/* VXS KERNELS END */
/* R5 (review): the culled pass-through's filter (ix_pass) as one kernel, vxs_cull: m triangles of 16-bit indices at q (ist bytes apart),
 * each index + base a vertex of vb (st bytes apart); the area from x and y as ix_list's expression (doubles) and rule (vx_area_cull with
 * cull 2 or 3); a kept triangle's three indices less lo appended at kp (nk counts them). bad: 0, or the span's ixc_bad (by index - lo):
 * the kernel then stops before the first triangle that uses a vertex that fails (the caller's ix_off or stop). Returns the triangles
 * taken (kept or culled). Board, ix_pass's filter in the DLL: ~75 instructions a triangle, ten of its variables on the stack and the area
 * stored and its words tested; the kernel (tools/hal_asm.py, x87 only, the same operations in the same order as Watcom's code, so the same
 * value under any precision control) keeps everything in registers and tests the area on the FPU's stack (fcomip). */
typedef struct {const uint8_t *q;uint32_t ist,m;const uint8_t *vb;uint32_t st,base,lo;const uint8_t *bad;uint32_t cull;uint16_t *kp;uint32_t nk,pad;} vxs_cframe;
static uint32_t vxs_cull_c(vxs_cframe *f) {
 const uint8_t *p=f->q;uint32_t j;uint16_t *kp=f->kp;
 for(j=0;j<f->m;j++,p+=f->ist){const uint32_t a=f->base+u16(p),b=f->base+u16(p+2),e=f->base+u16(p+4);
  const vx_f32a *const f0=(const vx_f32a *)(f->vb+a*f->st),*const f1=(const vx_f32a *)(f->vb+b*f->st),*const f2=(const vx_f32a *)(f->vb+e*f->st);
  double area;
  if(f->bad&&(f->bad[a-f->lo]|f->bad[b-f->lo]|f->bad[e-f->lo]))break;
  area=((double)f1[0]-f0[0])*((double)f2[1]-f0[1])-((double)f1[1]-f0[1])*((double)f2[0]-f0[0]);
  if(vx_area_cull(area,f->cull))continue;
  kp[0]=(uint16_t)(a-f->lo);kp[1]=(uint16_t)(b-f->lo);kp[2]=(uint16_t)(e-f->lo);kp+=3;f->nk++;}
 f->kp=kp;return j;
}
#define VXS_OFF(f,o) typedef char vxs_off_##f[(offsetof(vxs_frame,f)==(o))?1:-1];
#ifdef __WATCOMC__
#define VXC_OFF(f,o) typedef char vxc_off_##f[(offsetof(vxs_cframe,f)==(o))?1:-1];
VXC_OFF(q,0) VXC_OFF(ist,4) VXC_OFF(m,8) VXC_OFF(vb,12) VXC_OFF(st,16) VXC_OFF(base,20) VXC_OFF(lo,24) VXC_OFF(bad,28) VXC_OFF(cull,32) VXC_OFF(kp,36) VXC_OFF(nk,40) /* R5 */
extern uint32_t __cdecl vxs_cull(vxs_cframe *f); /* R5 */
#define VXS_CULL(f) (vx_d3d_sse2?vxs_cull(f):vxs_cull_c(f))
VXS_OFF(vb,0) VXS_OFF(stride,4) VXS_OFF(n,8) VXS_OFF(w,12) VXS_OFF(wstride,16) VXS_OFF(coff,20) VXS_OFF(smode,24) VXS_OFF(soff,28) VXS_OFF(t0,32)
VXS_OFF(v0on,36) VXS_OFF(two,40) VXS_OFF(t1,44) VXS_OFF(v1on,48) VXS_OFF(xlo,64) VXS_OFF(xrange,68) VXS_OFF(ylo,72) VXS_OFF(yrange,76) VXS_OFF(xg,80) VXS_OFF(yg,84)
VXS_OFF(kbias,96) VXS_OFF(kgu,112) VXS_OFF(kz,128) VXS_OFF(kw,144) VXS_OFF(kone,160) VXS_OFF(kneg0,176) VXS_OFF(kxlo,192) VXS_OFF(kxr,208) VXS_OFF(kylo,224) VXS_OFF(kyr,240) VXS_OFF(kxg,256) VXS_OFF(kyg,272)
VXS_OFF(k1,288) VXS_OFF(rb1,304) VXS_OFF(rb2,320) VXS_OFF(ng,336) VXS_OFF(xy,52) /* .767 */
extern uint32_t __cdecl vxs_check(const vxs_frame *f);
extern void __cdecl vxs_conv(const vxs_frame *f);
extern uint32_t __cdecl vxs_max16(const uint8_t *p,uint32_t count);
extern void __cdecl vxs_cmm16(const uint8_t *p,uint16_t *dst,uint32_t count,uint32_t *mm);
extern void __cdecl vxs_mm16(const uint8_t *p,uint32_t count,uint32_t *mm); /* .767 */
extern void __cdecl vxs_add16(uint16_t *dst,const uint8_t *src,uint32_t count,uint32_t gain); /* .767 */
extern void __cdecl vxs_convg(const vxs_frame *f); /* .767 */
/* .889 (S138-S140, live A/B): each kernel's twin by 8-byte halves (tools/hal_asm.py halves(): the same bytes read and written) */
#define VXS_CMM16(p,d,n,m) do{if(!vx_d3d_sse2)vxs_cmm16_c(p,d,n,m);else vxs_cmm16(p,d,n,m);}while(0) /* .893: S138 hard-coded on (T890, VX855: noise, no loss): vxs_cmm16 / max16 / mm16 / add16 are the 8-byte-half forms now */
#define VXS_MAX16(p,n) (!vx_d3d_sse2?vxs_max16_c(p,n):vxs_max16(p,n))
#define VXS_CHECK(f) (!vx_d3d_sse2?vxs_check_c(f):vxs_check(f)) /* .893: S140 hard-coded on (T890: noise): vxs_check / vxs_conv by 8-byte halves */
#define VXS_CONV(f) do{if(!vx_d3d_sse2)vxs_conv_c(f);else vxs_conv(f);}while(0) /* .848: vxs_conv8 deleted with the 8-word form */
#define VXS_CONVG(f) do{if(vx_d3d_sse2)vxs_convg(f);else vxs_convg_c(f);}while(0)
#define VXS_MM16(p,n,m) do{if(!vx_d3d_sse2)vxs_mm16_c(p,n,m);else vxs_mm16(p,n,m);}while(0)
#define VXS_ADD16(d,s,n,g) do{if(!vx_d3d_sse2)vxs_add16_c(d,s,n,g);else vxs_add16(d,s,n,g);}while(0)
#else
#define VXS_CULL(f) vxs_cull_c(f)
#define VXS_CHECK(f) vxs_check_c(f)
#define VXS_CONV(f) vxs_conv_c(f)
#define VXS_CONVG(f) vxs_convg_c(f)
#define VXS_MAX16(p,n) vxs_max16_c(p,n)
#define VXS_CMM16(p,d,n,m) vxs_cmm16_c(p,d,n,m)
#define VXS_MM16(p,n,m) vxs_mm16_c(p,n,m)
#define VXS_ADD16(d,s,n,g) vxs_add16_c(d,s,n,g)
#endif
uint32_t vx_d3d_sse2,vx_d3d_vxs[4]; /* vx_d3d_sse2: the HAL sets it from the VxD's 0xFFFFFE34 (SSE2 and OSFXSR); vx_d3d_vxs: [0] spans,
 * [1] vertices passed by vxs_check, [2] spans converted by vxs_conv, [3] their vertices */
static vxs_frame vxs;static int vxs_ready;static uint32_t vxs_tid,vxs_fvf;
static void vxs_k(uint32_t *k,uint32_t v) {k[0]=k[1]=k[2]=k[3]=v;}
/* the template's part of the frame (once a span: tc can change between spans) */
static void vxs_tc(void) {
 const uint32_t tex=tc.tex,two=tc.tex&&tc.units>1;
 /* .552: the frame's state is constant for this template and FVF. Span
  * pointers, lengths and output strides are still set at every use below.
  * Include FVF: tc_ready can change the layout without rebuilding tc.id. */
 if(vxs_ready&&vxs_template_valid&&vxs_tid==tc.id&&vxs_fvf==tc.lay.fvf)return;
 if(!vxs_ready){vxs_k(vxs.kbias,0x80000000UL);vxs_k(vxs.kgu,0xBF000000UL^0x80000000UL);vxs_k(vxs.kz,0x3F800000UL^0x80000000UL);vxs_k(vxs.kw,0x7F7FFFFFUL^0x80000000UL);
  vxs_k(vxs.kone,1);vxs_k(vxs.kneg0,0x80000000UL);vxs.kneg0[3]=0;vxs_ready=1;}
 vxs.xlo=tc.bxl;vxs.xrange=tc.bxr-tc.bxl;vxs.ylo=tc.byt;vxs.yrange=tc.byb-tc.byt;
 vxs.xg=!tc.bxl?0xFFFFFFFFUL:0;vxs.yg=!tc.byt?0xFFFFFFFFUL:0; /* .892 (R10-353): the guard always on */
 vxs_k(vxs.kxlo,vxs.xlo);vxs_k(vxs.kxr,vxs.xrange^0x80000000UL);vxs_k(vxs.kylo,vxs.ylo);vxs_k(vxs.kyr,vxs.yrange^0x80000000UL);vxs_k(vxs.kxg,vxs.xg);vxs_k(vxs.kyg,vxs.yg);
 vxs.coff=tc.lay.coff;vxs.smode=tc.lay.soff?2:1; /* .816: every draw has a program (smode 0, no specular word, is gone) */vxs.soff=tc.lay.soff;
 vxs.t0=tex?tc.lay.t0:0;vxs.v0on=tc.lay.n0>=2;vxs.two=two;vxs.t1=two?tc.lay.t1:0;vxs.v1on=tc.lay.n1>=2;
 /* .767: vxs_check's constants by lane */
 vxs.k1[0]=0x80000000UL-vxs.xlo;vxs.k1[1]=0x80000000UL-vxs.ylo;vxs.k1[2]=0x80000000UL;vxs.k1[3]=0x80000000UL-1UL;
 vxs.rb1[0]=vxs.xrange^0x80000000UL;vxs.rb1[1]=vxs.yrange^0x80000000UL;vxs.rb1[2]=0x3F800000UL^0x80000000UL;vxs.rb1[3]=0x7F7FFFFEUL^0x80000000UL;
 vxs_k(vxs.rb2,0xBF000000UL);vxs.ng[0]=~vxs.xg;vxs.ng[1]=~vxs.yg;vxs.ng[2]=vxs.ng[3]=0xFFFFFFFFUL;
 vxs_tid=tc.id;vxs_fvf=tc.lay.fvf;vxs_template_valid=1;
}
/* .546: the indexed token's vertex range (dp2_body sets it with ix_proof_new) and ix_list's proof that every vertex in it passes
 * (0 not tried, 1 proven, 2 not), for the template tc.id */
static uint32_t ix_tok_lo,ix_tok_hi,ix_tok_n,ix_proof_tid,ix_proof_state;
/* R5 (review): ix_tok_good, the proof's first vertex that fails (ix_tok_hi + 1: none; known only when ix_tok_known): every vertex from ix_tok_lo
 * below it passes ix_check with the template ix_proof_tid, and it does not. A span inside the token below it needs no check, and one that
 * holds it fails without one (ix_pass; board .815: a token whose proof failed had each run's span checked again from its start). */
static uint32_t ix_tok_good,ix_tok_known; /* ix_tok_known: ix_tok_good was worked out (the proof was tried) */
/* .767: the smallest index of the token whose n triangles' indices lie back to back at ix_tok_mnq (dp2_body's one pass over an
 * INDEXEDTRIANGLELIST2's indices gives it with the largest: vxs_mm16); 0: not known (ix_pass then works it out) */
static const uint8_t *ix_tok_mnq;static uint32_t ix_tok_mn,ix_tok_mnn;
static uint32_t ixp_cap_reset(void);static void ix_proof_new(uint32_t lo,uint32_t hi,uint32_t n) {(void)ixp_cap_reset();ix_tok_lo=lo;ix_tok_hi=hi;ix_tok_n=n;ix_proof_state=0;ix_tok_mnq=0;ix_tok_known=0;}
uint32_t vx_d3d_vxs_skip; /* .547: spans inside a proven range, not checked again (QueryPhases 311) */
/* the span's vertices checked: 1 when every one passes (ix_check's answer for each) */
static int vxs_span_ok(const vx_d3d_input *in,uint32_t lo,uint32_t hi) {
 const uint8_t *const vb=in->vertices;const uint32_t st=in->vertex_stride;uint32_t v,r;
 vxs_tc();vxs.vb=vb+lo*st;vxs.stride=st;vxs.n=hi-lo+1;
 r=VXS_CHECK(&vxs);vx_d3d_vxs[0]++;vx_d3d_vxs[1]+=r;vv_fast_n+=r;
 for(v=lo+r;v<=hi;v++)if(!ix_check(in,v,vb+v*st))return 0;
 return 1;
}
/* R5 (review): vxs_span_ok's first vertex that fails (hi + 1: none), for the token's proof (ix_tok_good) */
static uint32_t vxs_span_first(const vx_d3d_input *in,uint32_t lo,uint32_t hi) {
 const uint8_t *const vb=in->vertices;const uint32_t st=in->vertex_stride;uint32_t v,r;
 vxs_tc();vxs.vb=vb+lo*st;vxs.stride=st;vxs.n=hi-lo+1;
 r=VXS_CHECK(&vxs);vx_d3d_vxs[0]++;vx_d3d_vxs[1]+=r;vv_fast_n+=r;
 for(v=lo+r;v<=hi;v++)if(!ix_check(in,v,vb+v*st))return v;
 return v;
}
/* R5 (review): ixc_bad for a span whose check failed (ix_pass's chk): sp vertices from lo, 1 for each that fails ix_check, the count
 * returned. The kernel takes the vertices up to the first that fails (its test is ix_check's: GB_IN on x and y, 0 <= z <= 1, rhw positive
 * and finite, which imply vv_good); that one and a tail of fewer than four are ix_check's, then the kernel again. Was ix_check a vertex
 * (a three-argument call each, every vertex of the span). As vxs_span_ok, the kernel's vertices are counted in vv_fast_n and not marked in
 * vv_ok (a later check of one runs vv_good again: the same answer). */
static uint32_t vxs_span_bad(const vx_d3d_input *in,uint32_t lo,uint32_t sp,uint8_t *bad) {
 const uint8_t *const vb=in->vertices;const uint32_t st=in->vertex_stride;uint32_t r=0,nb=0,g,k;
 vxs_tc();vxs.stride=st;
 while(r<sp){
  if(sp-r>=4){vxs.vb=vb+(lo+r)*st;vxs.n=sp-r;g=VXS_CHECK(&vxs);vx_d3d_vxs[0]++;vx_d3d_vxs[1]+=g;vv_fast_n+=g;for(k=0;k<g;k++)bad[r+k]=0;r+=g;if(r>=sp)break;}
  {const uint32_t b=!ix_check(in,lo+r,vb+(lo+r)*st);bad[r]=(uint8_t)b;nb+=b;r++;}}
 return nb;
}
/* .555: the first nv vertices of an input that is not the bound vertex buffer (a fan's vertices in its command): 1 when every one passes
 * fast_triangle's tests (x and y inside the clip edges or the guard band, 0 <= z <= 1, rhw positive and finite). vxs_span_ok is not used
 * for them: ix_check marks vv_ok, whose bits are the bound buffer's indices. */
static int vxs_imm_ok(const vx_d3d_input *in,uint32_t nv) {
 const uint8_t *p=in->vertices;const uint32_t st=in->vertex_stride;uint32_t v;
 vxs_tc();vxs.vb=p;vxs.stride=st;vxs.n=nv;
 v=VXS_CHECK(&vxs);vx_d3d_vxs[0]++;vx_d3d_vxs[1]+=v;
 for(p+=v*st;v<nv;v++,p+=st)if(!(GB_IN(u32(p),tc.bxl,tc.bxr)&&GB_IN(u32(p+4),tc.byt,tc.byb)&&u32(p+8)<=0x3F800000UL&&u32(p+12)-1UL<0x7F7FFFFFUL))return 0;
 return 1;
}
/* the span's vertices into records l, l + 1, ... of the open indexed packet, as fast_vertex_pre_w(IXW(l), ...) one by one */
static void vxs_span_conv(const vx_d3d_input *in,uint32_t lo,uint32_t hi,uint32_t l) {
 const uint8_t *const vb=in->vertices;const uint32_t st=in->vertex_stride;
 if(tri_snap||TC_ZB_NZ()){uint32_t v;for(v=lo;v<=hi;v++,l++)fast_vertex_pre_w(IXW(l),vb+v*st,0xFFFFFFFFUL,vb+v*st);return;}
 vxs_tc();vxs.vb=vb+lo*st;vxs.stride=st;vxs.n=hi-lo+1;vxs.w=IXW(l);vxs.wstride=40UL;
 VXS_CONV(&vxs);vx_d3d_vxs[2]++;vx_d3d_vxs[3]+=vxs.n;vx_d3d_geo[11]+=vx_d3d_geo_on*vxs.n;
}
