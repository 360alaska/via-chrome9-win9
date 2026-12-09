/* .544: the driver's T&L four vertices at a time (included by vx_d3d_tnl.inc before tn_draw). The .543 path did every vertex on its own:
 * one 4-wide kernel a matrix row, then scalar x87 code for the divide, the viewport, the clip codes, the dot products, the square roots
 * (three Newton steps with divides), the fog (a double polynomial), the colour bytes, with Watcom's 486/387 code generation between them.
 * Here a draw's vertices go through structure-of-arrays kernels in groups of four: the same operations in the same order for each
 * vertex, so a lane's result is what the one-vertex code gives, within the last bit where the step itself changed (the square root is the
 * exact sqrtps now, the fog's exponential a float polynomial: a colour byte can move by one; positions, 1/w and coordinates are the same
 * words).
 *
 * Two phases a draw (tn_draw):
 *   T  every vertex the triangles use: the clip-space position, its code, 1/w and the position words of its record (tnk_pos).
 *   L  every vertex a kept triangle uses (a vertex only dropped triangles use is never lit): eye position, the normal by the inverse
 *      transpose (normalized when NORMALIZENORMALS), the directional lights, the fog, the colour bytes, the coordinate set copied
 *      (tnk_light). The vertices of a clipped triangle are finished by the one-vertex code first (tn_attributes), since the
 *      clipper interpolates finished records.
 * The group path takes: the material from the material (mconst), directional lights only, no generated or transformed coordinate sets;
 * other draws finish attributes one vertex at a time. Unlit draws can also use the grouped fog path.
 *
 * The kernels: on the host SSE2 intrinsics (below); on the board the same instruction sequence assembled in src/vx_tnl_sse.asm (wasm, the
 * SSE instructions as bytes, since the HAL's assembler refuses the mnemonics: tools/tnl_asm.py writes it from the listing in that file).
 * Both read one frame of pointers and constants (tnk_frame) whose layout is fixed by the offsets below. Loads and stores are unaligned
 * (movups, movdqu): the arrays are plain statics. */
/* TNK KERNELS BEGIN 1 (tests/test_tnl_asm.c takes the marked parts as they are) */
typedef struct {
 /* the constants first: their offsets are the same on the host (64-bit pointers) and the board; the pointers come last */
 /* 0 */ float m[16][4];                /* world x view x projection, each element in four lanes */
 /* 256 */ float vp[8][4];              /* vx0 vxs vy0 vys z0 zs, splats; [6] 0.0; [7] unused */
 /* 384 */ float e[16][4];              /* world x view (eye space; the kernels read rows 0-2) */
 /* 640 */ float nm[9][4];              /* the normal matrix, row-vector order (n' = n x nm) */
 /* 784 */ float ld[8][4][4];           /* light k: direction to the light (x y z splats), [3] unused */
 /* 1296 */ float lc[8][4][4];          /* light k: diffuse x material diffuse: b g r splats, [3] 0 */
 /* 1808 */ float base[4][4];           /* the base colour b g r a splats */
 /* 1872 */ float fog[4][4];            /* [0] density, [1] fe, [2] fe-fs, [3] unused */
 /* 1936 */ uint32_t nl,lit,fogmode,rfog,nnorm,haveN,stride,n; /* fogmode 0 none, 1 exp, 2 exp2, 3 linear; stride a record's bytes; n lanes (a multiple of four) */
 /* 1968 */ uint32_t first,reuse_diffuse,eye_z_ready,pad2;
 /* 1984 */ float gx[4],gy[4],gz[4],gnx[4],gny[4],gnz[4]; /* phase L's gathered lanes */
 /* 2080 */ uint32_t gdc[4],gsc[4];     /* their diffuse and specular words as they came */
 /* 2112 */ uint32_t od[4],os[4];       /* out: the diffuse and specular words */
 /* 2144 */ float k255[4],kone[4],khalf[4],kl2e[4],kexpc[8][4],kneg80[4],kinf[4],ksign[4]; /* constants */
 /* 2384 */ uint32_t k127[4],kmask24[4];
 /* 2416 */ uint32_t kb[6][4];             /* 1 2 8 16 32 64 (the clip code bits) */
 /* 2512 */ uint32_t k7f[4];
 /* 2528 */ const float *sx,*sy,*sz;    /* a place's object-space position (gathered) */
 /* 2540 (board) */ float *cx,*cy,*cz,*cw,*rw; /* clip space and 1/w by place */
 /* 2560 */ uint8_t *cc;                /* clip code by place */
 /* 2564 */ uint8_t *rec;               /* the records (tn_buf) */
 uint32_t pad3,pad4;                   /* the scratch 16-byte aligned on the board */
 /* 2576 (board) */ float scratch[8][4]; /* the assembly's spills (ex ey ez, the fog factor, the normal) */
 /* .647: point lights (tnk_plight): their count, then each one's eye-space position (x y z splats), range a0 a1 a2 (splats), and its
  * diffuse and ambient products by lane (b g r: the light's colour times the material's, or the vertex's colour as a material source) */
 /* 2704 */ uint32_t npl,pad5,pad6,pad7;
 /* 2720 */ float pp[8][3][4];
 /* 3104 */ float pr[8][4][4];
 /* 3616 */ float pdc[8][3][4];
 /* 4000 */ float pac[8][3][4];
 /* .651: specular lighting in groups (tnk_spec): each light's specular product by lane (b g r: the light's specular colour times the
  * material's, or the vertex's colour as the specular source), the directional lights at 0-7 and the point lights at 8-15; the power
  * (splat); the logarithm's constants; LOCALVIEWER; the power's case (0 a power, 1 the power 1: N.H itself, 2 a power of 0 or below: 1) */
 /* 4384 */ float sdc[16][3][4];
 /* 5152 */ float spow[4];
 /* 5168 */ float klog[4][4];          /* 1/3 1/5 1/7 1/9 splats */
 /* 5232 */ float ksqrt2[4];
 /* 5248 */ uint32_t kmant[4];         /* 007FFFFF */
 /* 5264 */ uint32_t spec,lview,spmode,pad8; /* (.900L's S242 spskip: dumped .900M) */
 /* .652: the colour from the vertices in groups (tnk_cv): the lights in the set-up's order (cvdir: 1 directional, 0 point), each one's
  * diffuse, ambient and specular colour (b g r splats), the material's colours (diffuse, ambient, emissive, specular; b g r a splats),
  * the global ambient, the sources (0 the material, 1 the vertex's diffuse word, 2 its specular word) */
 /* 5280 */ uint32_t cvn,dsrc,asrc,esrc,ssrc,cvconv;float kr255;uint32_t pad11; /* .694: kr255 = 1/255 (tnk_cv) */ /* .678: cvconv, the colour words tnk_cv converts (tn_soa_prepare_b) */
 /* 5312 */ uint32_t cvdir[16];
 /* 5376 */ float cvl[16][3][3][4];
 /* 7680 */ float cvm[4][4][4];
 /* 7936 */ float cvamb[3][4];
 /* 7984 */ uint32_t kff[4];
 /* .653: spot lights in groups (tnk_splight; tnk_spec): nspot, how many of the point lights are spot lights; by point light: a spot light
  * or not, the power's case of its falloff (as spmode), its direction in eye space (x y z splats), cos(phi/2) cos(theta/2) and the falloff
  * (splats) */
 /* 8000 */ uint32_t nspot,pad12,pad13,pad14; /* (.900L's S243 switch, expq: gone .900M, the early answers fixed on) */
 /* 8016 */ uint32_t pspot[8],pmode[8];
 /* 8080 */ float psd[8][3][4];
 /* 8464 */ float pcone[8][3][4];
 /* .654: the lanes' base colour without the point lights (was the static tn_lbase: 8-byte aligned in .652 and .653, across a cache line
  * and a page; copied into base every group lit by point lights) */
 /* 8848 */ float lbase[4][4];
 /* spint, an integer specular power 2-255 (spmode 3: x^n by squaring, in place of e^(n ln x), .659).
  * .697 (board, 3DMark 2001's High Polygon Count, 8 lights, N/A on .694: five frames of 2.6 s in its 12 s, under its minimum count; VXTLP
  * 6l: the group kernels 34% of the T&L): with point lights and specular lighting, tnk_splight does the specular sums itself, light by light
  * as it goes (sdone 1: the sums b g r in sacc, the directional lights' first, then the point lights' in order, as tnk_spec added them),
  * and tnk_spec only packs them after tnk_light (.659-.696 stored each light's way, attenuation and range mask, the normal and the eye-space
  * position, and tnk_spec loaded them all again and made N.L again: the same operations, now once). pamb: bit k, point light k's
  * ambient product is not 0 (the ones that are add nothing; tnk_cv leaves their 0 alone). cvfirst / cvvary: tnk_cv makes the products
  * whose inputs do not come from the vertices once a set-up (cvvary bits: 1 the diffuse source, 2 the ambient, 4 the emissive, 8 the
  * specular is the vertex's), every group only the rest: the same products, made once */
 /* 8912 */ uint32_t sdone,spint,pamb,cvfirst;
 /* 8928 */ float sacc[3][4];
 /* 8976 */ uint32_t cvvary; uint8_t *vc; uint32_t pad18,pad19; /* .700: vc, the guard band's viewport codes by place (tn_vc; 0 without the guard band or its codes); .702: tnk_vcodes writes them, tnk_pos only sets vacc */
 /* 8992 */ float spcut[4]; /* .697: tn_setup's spcut (splat): an N.H at or below it adds no specular term */
 /* 9008 */ uint32_t vacc[4]; /* .702: tnk_pos ORs here, by lane, whether a vertex lies past the viewport's side (vc set: the guard band with its codes) */
 /* 9024 */ uint32_t kvc[4][4]; /* .702: 1 2 4 8 (the viewport codes' bits for tnk_vcodes: no constant in memory) */
 /* .707 (a review of .703: the point-light kernel, tnk_light and tnk_spec each made the group's eye-space normals, normalized them with a
  * square root and a divide, and made its eye-space position, again): the first kernel of a group that makes them keeps them here and
  * sets nready / eready; the others load them (the same operations made once: the same bits). tn_soa_finish_b clears both each group. */
 /* 9088 */ float nv[3][4];      /* the normals in eye space (normalized with NORMALIZENORMALS), x y z */
 /* 9136 */ float ev[3][4];      /* the eye-space position x y z */
 /* 9184 */ uint32_t nready,eready,pskip,pad21; /* .711: at 9184 (.707-.710 kept 128 free bytes before them, from a range-squared skip
  * removed in .708) */
 /* R1 (the T&L reworked): the fields of the tnq_ kernels below. One position formula for every path: m holds world x view x projection
  * with the viewport folded in (its x and y columns times the viewport's half sizes, its z column times the depth range), vp[0] vp[2]
  * vp[4] the window's centre and the depth range's start, so a window coordinate is one product and one sum after the reciprocal. */
 /* 9200 */ float qg[4][4];             /* [0] gxw [1] gyw: the side planes |X| <= gxw W, |Y| <= gyw W (the guard band, else the viewport); [2] zk: the far plane Z <= zk W; [3] the depth range's end (a depth is held to it) */
 /* 9264 */ float qv[2][4];             /* the viewport's half sizes (the viewport codes: |X| > vxa W, |Y| > vya W) */
 /* 9296 */ float qtwo[4],q15[4],qws[4]; /* 2.0 (the reciprocal's first Newton step), 1.5 (the reciprocal square root's); what the reciprocal is multiplied by for the record's 1/w (1, but for a projection scaled out of the floats' middle range: tn_planes) */
 /* 9344 */ uint32_t qlo[2][4],qlim[2][4]; /* tnq_pos: a record's words taken as inside when (word - lo) <= lim, unsigned, by pairs: [0] x y x y against the viewport, [1] z 1/w z 1/w against the depth range and 1 .. 7F7FFFFF; kept ready for the signed compare (lo + 80000000, lim ^ 80000000) */
 /* 9408 */ uint32_t qacc[4];           /* tnq_pos: eight 16-bit words, FFFF once a word of the range was not inside: x y x y, z 1/w z 1/w. tnq_bbxy: lanes with an x or y that is no number. tnq_vc: the codes ORed */
 /* 9424 */ float qmn[4],qmx[4];        /* tnq_bbxy: the smallest and largest window x y x y of a range (the caller starts them) */
 /* 9456 */ float qvlo[4],qvhi[4];      /* tnq_vc: the viewport's left top left top, right bottom right bottom */
 /* 9488 */ uint32_t qk12[4],qk48[4];   /* tnq_vc: 1 2 1 2, 4 8 4 8 */
 /* 9520 */ float ql[8][3][4];          /* tnq_lit: light k's direction in the mesh's own space (x y z splats) */
 /* 9904 */ float qc[8][3][4];          /* tnq_lit: light k's colour b g r: its diffuse x the material's x 255, or its diffuse alone when the vertex colour multiplies it (qvcol) */
 /* 10288 */ float qbase[3][4];         /* tnq_lit: the colour without the lights, b g r, x 255 */
 /* 10336 */ float qv0[3][4];           /* tnq_lit, qvcol: what the vertex colour multiplies before the lights (global and light ambient when the ambient source is the vertex's), b g r */
 /* 10384 */ uint32_t qalpha[4],qspec[4]; /* tnq_lit: the material's alpha byte by lane; the specular word by lane */
 /* 10416 */ uint32_t qnl,qnnorm,qvcol,qn; /* tnq_lit: lights, normals made unit length, the diffuse word as the material; qn: vertices (a multiple of four) */
 /* 10432 */ uint32_t qsstride,qdstride,qinorm,qidif; /* a source vertex's bytes, a record's, the normal's and the diffuse word's place in the vertex */
 /* 10448 */ uint32_t qadm,qadc,qado,qasm,qasc,qaso,qans,qapad; /* tnq_attr: the diffuse word (0 left, 1 copied from qado, 2 qadc), the specular word (0 left, 1 qasc, 2 the vertex's colour with alpha FF, 3 the vertex's whole), sets */
 /* 10480 */ uint32_t qato[4],qatv[4],qatd[4]; /* tnq_attr: by set, its place in the vertex (FFFFFFFF none), whether it has a second coordinate, its word in the record */
 /* 10528 */ uint32_t qtn,qtist,qtrst,qtcm,qtkept,qtpad[3]; /* tnq_cull: triangles, an index triple's bytes, a record's bytes, the cull mode (0 none, 2, 3); out: triangles kept */
 /* 10560 */ const uint8_t *qsrc;uint8_t *qdst; /* the range kernels' first vertex and first record */
 const uint8_t *qmark;uint8_t *qvc;     /* tnq_lit, tnq_attr: a byte a vertex of the range, 0 for one no kept triangle uses (0: every vertex is wanted); tnq_vc: a code a record */
 const uint8_t *qtidx;uint16_t *qtout;const uint8_t *qtrec,*qtvc;uint8_t *qtnd,*qttrash; /* tnq_cull: the triples in and out; the record, viewport code and mark of index value 0; where a dropped triangle's marks go */
 uint32_t qnpad[2];
 /* 10608 */ float qnlo[4],qnhi[4],qnup[4],qndn[4]; /* .871 (CRITIQUE_R9_868_B R9-27): tnq_lit's normal scaling: |N|^2 below FLT_MIN (rsqrtps reads a denormal
  * as 0: infinity, then no number, then no light) or above 2^100 (2^-100 headroom before an infinity): N times 2^100 / 2^-100 first, exact */
} tnk_frame;
#define TNK_OFF(f,o) typedef char tnk_off_##f[(offsetof(tnk_frame,f)==(o))?1:-1];
TNK_OFF(m,0) TNK_OFF(vp,256) TNK_OFF(e,384) TNK_OFF(nm,640) TNK_OFF(ld,784) TNK_OFF(lc,1296) TNK_OFF(base,1808) TNK_OFF(fog,1872) TNK_OFF(nl,1936) TNK_OFF(stride,1960) TNK_OFF(first,1968) TNK_OFF(reuse_diffuse,1972) TNK_OFF(eye_z_ready,1976)
TNK_OFF(gx,1984) TNK_OFF(gdc,2080) TNK_OFF(od,2112) TNK_OFF(k255,2144) TNK_OFF(kexpc,2208) TNK_OFF(kneg80,2336) TNK_OFF(kinf,2352) TNK_OFF(ksign,2368) TNK_OFF(k127,2384) TNK_OFF(kmask24,2400) TNK_OFF(kb,2416) TNK_OFF(k7f,2512) TNK_OFF(sx,2528)
#ifdef __WATCOMC__
TNK_OFF(cx,2540) TNK_OFF(cc,2560) TNK_OFF(rec,2564) TNK_OFF(scratch,2576) TNK_OFF(npl,2704) TNK_OFF(pp,2720) TNK_OFF(pr,3104) TNK_OFF(pdc,3616) TNK_OFF(pac,4000)
TNK_OFF(sdc,4384) TNK_OFF(spow,5152) TNK_OFF(klog,5168) TNK_OFF(ksqrt2,5232) TNK_OFF(kmant,5248) TNK_OFF(spec,5264)
TNK_OFF(cvn,5280) TNK_OFF(cvdir,5312) TNK_OFF(cvl,5376) TNK_OFF(cvm,7680) TNK_OFF(cvamb,7936) TNK_OFF(kff,7984)
TNK_OFF(nspot,8000) TNK_OFF(pspot,8016) TNK_OFF(pmode,8048) TNK_OFF(psd,8080) TNK_OFF(pcone,8464) TNK_OFF(lbase,8848)
TNK_OFF(sdone,8912) TNK_OFF(sacc,8928) TNK_OFF(cvvary,8976) TNK_OFF(vc,8980) TNK_OFF(spcut,8992) TNK_OFF(vacc,9008) TNK_OFF(kvc,9024) TNK_OFF(nv,9088) TNK_OFF(ev,9136) TNK_OFF(nready,9184) TNK_OFF(pskip,9192)
#endif
#if defined(__WATCOMC__)||defined(__i386__) /* R1: the tnq_ kernels read these with aligned operands (the frame is on a 64-byte line) */
#define TNK_AL(f) typedef char tnk_al_##f[(offsetof(tnk_frame,f)%16==0)?1:-1];
TNK_AL(kb) TNK_AL(k127) TNK_AL(kmant) TNK_AL(kmask24) TNK_AL(os) TNK_AL(kff) TNK_AL(gdc) TNK_AL(gsc) /* .900A (S190) */ TNK_AL(qnlo) TNK_AL(qnhi) TNK_AL(qnup) TNK_AL(qndn) TNK_AL(qg) TNK_AL(qv) TNK_AL(qtwo) TNK_AL(q15) TNK_AL(qws) TNK_AL(qlo) TNK_AL(qlim) TNK_AL(qacc) TNK_AL(qmn) TNK_AL(qmx) TNK_AL(qvlo) TNK_AL(qvhi) TNK_AL(qk12) TNK_AL(qk48) TNK_AL(ql) TNK_AL(qc) TNK_AL(qbase) TNK_AL(qv0) TNK_AL(qalpha) TNK_AL(qspec)
TNK_OFF(qtwo,9296) TNK_OFF(qlo,9344) TNK_OFF(qlim,9376) TNK_OFF(qacc,9408) TNK_OFF(qn,10428) TNK_OFF(qsstride,10432) TNK_OFF(qdstride,10436) TNK_OFF(qsrc,10560) TNK_OFF(qnlo,10608) TNK_OFF(qdst,10564) /* the hand-ordered _tnq_pos (tools/tnl_asm.py) has these places */
#endif
/* .832: vertex shader stage 2: a vs.1.1 program run four vertices at a time (vsq_run, part 3; vx_d3d_vs.inc vx_vs_run4). The frame is
 * plain words (the same layout for Watcom and clang): registers by register, channel, lane. Programs with exp, log, expp, logp or lit
 * stay on the one-vertex interpreter (vsq_ok). Sources: ty 0 r, 1 v, 2 c, 3 a0; sw the four channels read, two bits each. */
#define VSQ_NI 128
typedef struct {uint32_t ty,reg,rel,neg,sw;} vsq_src;
typedef struct {uint32_t op,dt,dreg,dmask;vsq_src s[3];} vsq_ins;
typedef struct {
 float r[12][4][4];    /* temporaries */
 float v[16][4][4];    /* inputs */
 float o[13][4][4];    /* 0 oPos, 1 oD0, 2 oD1, 3-10 oT0-oT7, 11 oFog (x), 12 oPts (x) */
 float k[9][4];        /* 0 one, 1 sign bit, 2 +infinity, 3 -1024, 4 1024, 5 2^23, 6 -1 (frc / floor), 7 the kernel's scratch, 8 zero
                          (constants read from here, not made: the board's bytes have no constant of their own) */
 int a0[4];            /* (int: tests/test_tnl_asm.c has no int32_t) */
 const float *c;       /* the 96 constants, four floats each */
 const vsq_ins *ins;uint32_t n,pad;
} vsq_frame;
/* TNK KERNELS END 1 */
#ifndef VX_TNK_FRAME_ONLY /* .744: VXKBENCH takes the frame's layout alone */
uint32_t vx_d3d_tn_pos_old; /* .743: 1 on every processor but VIA's in-order C7 family (the HAL sets it from CPUID). .746: it now picks between the kernels VXKBENCH chose on the boards: 0 tnk_pos (pos_pair_divgap) and tnk_light for every draw; 1 tnk_pos_o (pos_pair_imask), and tnk_light only for one light without fog (tnk_light_h otherwise: T745, Nano) */
static uint8_t tnk_mem[sizeof(tnk_frame)+64];static tnk_frame *tnkp; /* .751: on a 64-byte line (was 16) */ /* the frame 16-byte aligned: the kernels' memory operands (andps, mulps, paddd with [mem]) need it */
#define tnk (*tnkp)
#define TN_CH 256 /* phase T runs as the gather fills a chunk of this many places (the staging stays in L1; .544 first staged every place: 256 KiB) */
#ifdef __WATCOMC__ /* .751: the board's arrays are in src/vx_tnl_data.asm, each on a 64-byte line (T749-T750, VX900: with them wherever the compiler put them, tnk_pos_o's time in the frame went from 1250 to 1860 ms when other data was deleted) */
extern float tn_sx[TN_CH+8],tn_sy[TN_CH+8],tn_sz[TN_CH+8],tn_cx[TN_MAX+8],tn_cy[TN_MAX+8],tn_cz[TN_MAX+8],tn_cw[TN_MAX+8];
#else
static float tn_sx[TN_CH+8],tn_sy[TN_CH+8],tn_sz[TN_CH+8],tn_cx[TN_MAX+8],tn_cy[TN_MAX+8],tn_cz[TN_MAX+8],tn_cw[TN_MAX+8];
#endif
static void tnk_splat(float *o,float v) {o[0]=o[1]=o[2]=o[3]=v;}

#ifndef __WATCOMC__
/* TNK KERNELS BEGIN 2 */
#include <emmintrin.h>
#include <stddef.h>
#if defined(TNK_ALN) /* .882 (CRITIQUE_R12_880B S80, live A/B S80): the group kernels' frame and arrays are 16-byte aligned (tnk_mem, vx_tnl_data.asm's lines):
 * tools/tnl_asm.py builds _tnk_spec_a, _tnk_splight_a, _tnk_cv_a with aligned moves, which also fold into the arithmetic (no movups first) */
#define LD(p) _mm_load_ps((const float*)(p))
#define LDI(p) _mm_load_si128((const __m128i*)(p))
#define ST(p,v) _mm_store_ps((float*)(p),v)
/* (with aligned operands clang may compare against a 0 it keeps in memory: a relocation the board's bytes cannot carry. A 0 made in a
 * register and held there by an empty asm keeps it in a register) */
#define _mm_setzero_ps() __extension__({__m128 z_=_mm_setzero_ps();__asm__("" : "+x"(z_));z_;})
#else
#define LD(p) _mm_loadu_ps((const float*)(p))
#define LDI(p) _mm_loadu_si128((const __m128i*)(p))
#define ST(p,v) _mm_storeu_ps((float*)(p),v)
#endif
#if defined(TNK_ALI) /* .900A (CRITIQUE_R17C S190, live A/B): the integer frame words (k127 kmant kmask24 os kff gdc gsc, 16-byte places: TNK_AL below)
 * by aligned loads and stores too: tools/tnl_asm.py builds _tnk_spec_b, _tnk_splight_b, _tnk_cv_b with TNK_ALN and TNK_ALI. The same bits */
#define LDK(p) _mm_load_si128((const __m128i*)(p))
#define STK(p,v) _mm_store_si128((__m128i*)(p),v)
#else
#define LDK(p) _mm_loadu_si128((const __m128i*)(p))
#define STK(p,v) _mm_storeu_si128((__m128i*)(p),v)
#endif
/* R1: tnk_pos and tnk_vcodes (.544-.765) are tnq_gpos and tnq_vcodes below: the folded matrix, the reciprocal by estimate and Newton step */
/* e^x for four lanes, x <= 0 (the fog): 2^(x log2 e) = 2^i 2^g, i the floor, g in [0, 1) by a polynomial; x <= -80 gives 0, x >= 0 gives 1 */
static __m128 tnk_exp(const tnk_frame *f,__m128 x) {
 const __m128 zero=_mm_setzero_ps(),one=LD(f->kone),x0=x;
 __m128 lo=_mm_cmpgt_ps(x,LD(f->kneg80)),hi=_mm_cmplt_ps(x,zero),y,g,p,r;__m128i i;
 /* .900L (S243, R18_900K I01 S9; fixed on .900M: T900L noise, T900G's rule): every lane at or below -80 (or not a number): 0; every lane
  * 0 or above: 1, the answers the polynomial's masks give them, without it (an unfogged or a wholly fogged group, a power of 1 or below
  * 1e-35); the same bits */
 if(!_mm_movemask_ps(lo))return zero;if(_mm_movemask_ps(_mm_cmpge_ps(x0,zero))==15)return one;
 x=_mm_max_ps(x,LD(f->kneg80));x=_mm_min_ps(x,zero);
 y=_mm_mul_ps(x,LD(f->kl2e));i=_mm_cvttps_epi32(y); /* toward zero: y <= 0, so up; one down where y is not integral */
 i=_mm_sub_epi32(i,_mm_srli_epi32(_mm_castps_si128(_mm_cmplt_ps(y,_mm_cvtepi32_ps(i))),31));
 g=_mm_sub_ps(y,_mm_cvtepi32_ps(i)); /* 0 <= g < 1 */
 p=LD(f->kexpc[6]);p=_mm_add_ps(_mm_mul_ps(p,g),LD(f->kexpc[5]));p=_mm_add_ps(_mm_mul_ps(p,g),LD(f->kexpc[4]));p=_mm_add_ps(_mm_mul_ps(p,g),LD(f->kexpc[3]));
 p=_mm_add_ps(_mm_mul_ps(p,g),LD(f->kexpc[2]));p=_mm_add_ps(_mm_mul_ps(p,g),LD(f->kexpc[1]));p=_mm_add_ps(_mm_mul_ps(p,g),LD(f->kexpc[0]));
 r=_mm_mul_ps(p,_mm_castsi128_ps(_mm_slli_epi32(_mm_add_epi32(i,LDK(f->k127)),23))); /* 2^i, i in -116..0 */
 r=_mm_and_ps(_mm_and_ps(r,lo),hi); /* x <= -80: 0; x >= 0: 1; a NaN: 0 (as the one-vertex tn_exp) */
 r=_mm_or_ps(r,_mm_and_ps(one,_mm_cmpge_ps(x0,zero)));
 return r;
}
/* phase L for the four gathered lanes: the diffuse and specular words (od, os) */
/* .707: the group's eye-space normals: made by the first kernel that needs them (the operations each kernel made before, in the same
 * order: the same bits) and kept in the frame for the rest (nready) */
/* the length of a normal for normalising. .875: CRITIQUE_R10_872 R10-83's rescale (R9-27's) is in tn_normal (the clipper's and points' path)
 * only: _tnk_light and _tnk_plight are written by hand (tools/tnl_asm.py) and test_tnl_asm holds them to this C bit for bit; the kernels'
 * copy waits for those two to carry it (R10-83 stays open for the group kernels: a 2^80 or 2^-80 normal) */
/* .880 (CRITIQUE_R12_878 R10-92, the rest of R10-83): the group kernels' copy of the rescale: |N|^2 below 2^-100 or above 2^100 (a 2^-80 or
 * 2^80 normal: its square underflowed to 0 or overflowed to infinity) has N scaled by 2^100 or 2^-100 first and the square made again (one
 * compare and branch a group; almost never taken). tools/tnl_asm.py's NRESCALE is the same operations in the same order (test_tnl_asm) */
static __inline void tnk_nscale(tnk_frame *f,__m128 one,__m128 *nx,__m128 *ny,__m128 *nz,__m128 *l) {
 __m128 d=_mm_add_ps(_mm_add_ps(_mm_mul_ps(*nx,*nx),_mm_mul_ps(*ny,*ny)),_mm_mul_ps(*nz,*nz));
 {const __m128 sm=_mm_cmplt_ps(d,LD(f->qnlo)),bg=_mm_cmplt_ps(LD(f->qnhi),d),ex=_mm_or_ps(sm,bg);
  if(_mm_movemask_ps(ex)){const __m128 s=_mm_or_ps(_mm_or_ps(_mm_and_ps(sm,LD(f->qnup)),_mm_and_ps(bg,LD(f->qndn))),_mm_andnot_ps(ex,one));
   *nx=_mm_mul_ps(*nx,s);*ny=_mm_mul_ps(*ny,s);*nz=_mm_mul_ps(*nz,s);d=_mm_add_ps(_mm_add_ps(_mm_mul_ps(*nx,*nx),_mm_mul_ps(*ny,*ny)),_mm_mul_ps(*nz,*nz));}}
 *l=_mm_sqrt_ps(d);}
static __inline void tnk_nrm(tnk_frame *f,__m128 zero,__m128 one,__m128 *px,__m128 *py,__m128 *pz) {
 __m128 nx,ny,nz;
 if(f->nready){*px=LD(f->nv[0]);*py=LD(f->nv[1]);*pz=LD(f->nv[2]);return;}
 {const __m128 ux=LD(f->gnx),uy=LD(f->gny),uz=LD(f->gnz);
  nx=_mm_add_ps(_mm_add_ps(_mm_mul_ps(ux,LD(f->nm[0])),_mm_mul_ps(uy,LD(f->nm[3]))),_mm_mul_ps(uz,LD(f->nm[6])));
  ny=_mm_add_ps(_mm_add_ps(_mm_mul_ps(ux,LD(f->nm[1])),_mm_mul_ps(uy,LD(f->nm[4]))),_mm_mul_ps(uz,LD(f->nm[7])));
  nz=_mm_add_ps(_mm_add_ps(_mm_mul_ps(ux,LD(f->nm[2])),_mm_mul_ps(uy,LD(f->nm[5]))),_mm_mul_ps(uz,LD(f->nm[8])));}
 if(f->nnorm){__m128 l,m,r;tnk_nscale(f,one,&nx,&ny,&nz,&l);m=_mm_cmpgt_ps(l,zero);
  r=_mm_and_ps(_mm_div_ps(one,l),m);nx=_mm_or_ps(_mm_and_ps(_mm_mul_ps(nx,r),m),_mm_andnot_ps(m,nx));ny=_mm_or_ps(_mm_and_ps(_mm_mul_ps(ny,r),m),_mm_andnot_ps(m,ny));
  nz=_mm_or_ps(_mm_and_ps(_mm_mul_ps(nz,r),m),_mm_andnot_ps(m,nz));}
 ST(f->nv[0],nx);ST(f->nv[1],ny);ST(f->nv[2],nz);f->nready=1;
 *px=nx;*py=ny;*pz=nz;
}
/* .707: the group's eye-space position (world x view), made once and kept (eready) */
static __inline void tnk_eyepos(tnk_frame *f,__m128 *pex,__m128 *pey,__m128 *pez) {
 if(f->eready){*pex=LD(f->ev[0]);*pey=LD(f->ev[1]);*pez=LD(f->ev[2]);return;}
 {const __m128 x=LD(f->gx),y=LD(f->gy),z=LD(f->gz);
  const __m128 ex=_mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x,LD(f->e[0])),_mm_mul_ps(y,LD(f->e[4]))),_mm_mul_ps(z,LD(f->e[8]))),LD(f->e[12]));
  const __m128 ey=_mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x,LD(f->e[1])),_mm_mul_ps(y,LD(f->e[5]))),_mm_mul_ps(z,LD(f->e[9]))),LD(f->e[13]));
  const __m128 ez=_mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x,LD(f->e[2])),_mm_mul_ps(y,LD(f->e[6]))),_mm_mul_ps(z,LD(f->e[10]))),LD(f->e[14]));
  ST(f->ev[0],ex);ST(f->ev[1],ey);ST(f->ev[2],ez);f->eready=1;*pex=ex;*pey=ey;*pez=ez;}
}
static void tnk_light(tnk_frame *f) {
 const __m128 zero=LD(f->vp[6]),one=LD(f->kone),k255=LD(f->k255); /* .707: 0 from the frame (vp[6]): the board's kernel is now clang's, which put literal zeros in memory */
 __m128 cb,cg,cr,ca,fa=one,nx=zero,ny=zero,nz=zero;
 if(f->fogmode){
  __m128 d;
  if(f->eye_z_ready)d=_mm_andnot_ps(LD(f->ksign),LD(f->gz));
  else if(f->eready||f->rfog){__m128 ex,ey,ez; /* .707: the position the point-light kernel made (or made here and kept) */
   tnk_eyepos(f,&ex,&ey,&ez);
   d=_mm_andnot_ps(LD(f->ksign),ez); /* |z| */
   if(f->rfog)d=_mm_sqrt_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(ex,ex),_mm_mul_ps(ey,ey)),_mm_mul_ps(ez,ez)));
  }
  else{
   const __m128 x=LD(f->gx),y=LD(f->gy),z=LD(f->gz);
   const __m128 ez=_mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x,LD(f->e[2])),_mm_mul_ps(y,LD(f->e[6]))),_mm_mul_ps(z,LD(f->e[10]))),LD(f->e[14]));
   d=_mm_andnot_ps(LD(f->ksign),ez); /* |z| */
  }
  if(f->fogmode==3)fa=_mm_div_ps(_mm_sub_ps(LD(f->fog[1]),d),LD(f->fog[2])); /* (fe - d) / (fe - fs), the divide as tn_fin_to's (a reciprocal moved a byte); fe <= fs: left to tn_fin_to */
  else if(f->fogmode==1)fa=tnk_exp(f,_mm_sub_ps(zero,_mm_mul_ps(LD(f->fog[0]),d)));
  else{__m128 u=_mm_mul_ps(LD(f->fog[0]),d);fa=tnk_exp(f,_mm_sub_ps(zero,_mm_mul_ps(u,u)));}
 }
 if(f->lit){
  if(!f->reuse_diffuse){
   uint32_t k;
   cb=LD(f->base[0]);cg=LD(f->base[1]);cr=LD(f->base[2]);ca=LD(f->base[3]);
   if(f->haveN){
    tnk_nrm(f,zero,one,&nx,&ny,&nz); /* .707: made once a group (tnk_nrm) */
    for(k=0;k<f->nl;k++){ /* a directional light: N.L > 0 adds N.L x (diffuse x diffuse) */
     __m128 ndl=_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,LD(f->ld[k][0])),_mm_mul_ps(ny,LD(f->ld[k][1]))),_mm_mul_ps(nz,LD(f->ld[k][2])));
     ndl=_mm_and_ps(ndl,_mm_cmpgt_ps(ndl,zero));
     cb=_mm_add_ps(cb,_mm_mul_ps(ndl,LD(f->lc[k][0])));cg=_mm_add_ps(cg,_mm_mul_ps(ndl,LD(f->lc[k][1])));cr=_mm_add_ps(cr,_mm_mul_ps(ndl,LD(f->lc[k][2])));}
   }
   /* bytes: times 255, rounded to nearest, saturated to 0..255 (a NaN gives 0x80000000: 0 after the saturation), b | g << 8 | r << 16 | a << 24;
    * .880 (review of .880, R10-90): the bound first, as tnq_lit_core and tnk_spec (MINPS gives its second operand for a NaN: 255 here, 0
    * there, the same vertex two colours by path); the board's kernels put maxps [zero] before their minps [k255]: the same bytes */
   {__m128i b=_mm_cvtps_epi32(_mm_min_ps(k255,_mm_mul_ps(cb,k255))),g=_mm_cvtps_epi32(_mm_min_ps(k255,_mm_mul_ps(cg,k255))),r=_mm_cvtps_epi32(_mm_min_ps(k255,_mm_mul_ps(cr,k255))),a=_mm_cvtps_epi32(_mm_min_ps(k255,_mm_mul_ps(ca,k255))),w; /* .830 (advisor k): held at 255 before the conversion (a value past 2^31 converted to 80000000h and packed as 0, black), as minps does on the board (tools/tnl_asm.py: a NaN gives 255) */
    b=_mm_packs_epi32(b,b);b=_mm_packus_epi16(b,b);g=_mm_packs_epi32(g,g);g=_mm_packus_epi16(g,g);
    r=_mm_packs_epi32(r,r);r=_mm_packus_epi16(r,r);a=_mm_packs_epi32(a,a);a=_mm_packus_epi16(a,a);
    w=_mm_unpacklo_epi8(_mm_unpacklo_epi8(b,r),_mm_unpacklo_epi8(g,a)); /* b g r a a lane */
    _mm_storeu_si128((__m128i*)f->od,w);}
  }
  {__m128i a=_mm_cvtps_epi32(_mm_min_ps(k255,_mm_mul_ps(fa,k255)));a=_mm_packs_epi32(a,a);a=_mm_packus_epi16(a,a);a=_mm_unpacklo_epi8(a,a);
   a=_mm_slli_epi32(_mm_unpacklo_epi16(a,a),24); /* 0 0 0 a: the specular's colour is 0 (no specular lighting), the alpha the fog (.707: each
    * lane's byte spread over its word and shifted up, the same word as 0-interleaving it, with no zero for clang to put in memory) */
   STK(f->os,a);}
 }
 else{ /* unlit: the words as they came, the specular's alpha the fog (255 without fog) */
  __m128i a=_mm_cvtps_epi32(_mm_min_ps(k255,_mm_mul_ps(fa,k255)));a=_mm_packs_epi32(a,a);a=_mm_packus_epi16(a,a);a=_mm_unpacklo_epi8(a,a);a=_mm_slli_epi32(_mm_unpacklo_epi16(a,a),24); /* .707: as above */
  _mm_storeu_si128((__m128i*)f->od,LDK(f->gdc));
  STK(f->os,_mm_or_si128(_mm_and_si128(LDK(f->gsc),LDK(f->kmask24)),a));
 }
}
/* .647: the point lights for four gathered lanes, added into the lanes' base colour (base b g r) before tnk_light adds the directional
 * lights and packs the bytes. The one-vertex code's terms (tn_light_color): the eye-space position by world x view, the way to the light
 * and its length d; past the range nothing at all; the way made unit length where d > 0; attenuation 1 / (a0 + a1 d + a2 d d) where that
 * is above 0, else 1; the ambient product times it; with normals, N.L > 0 times it times the diffuse product. The selects are written as
 * xor, and, xor (the same bits as and, andnot, or) so that the board's assembly needs no spare register. */
static __m128 tnk_cone(const tnk_frame *f,uint32_t q,__m128 lx,__m128 ly,__m128 lz);
static __inline __attribute__((always_inline)) __m128 tnk_pow(const tnk_frame *f,__m128 x,const float *pw,uint32_t mode); /* .739: inlined always (the kernels may hold no call; X2's inner loop made clang keep it apart) */
/* .697: one light's specular term for four lanes, added into sb sg sr: as tnk_spec did it (.651-.696), N.L given (the same products in the
 * same order as tnk_spec's own N.L: nx lx + ny ly + nz lz); ok the lanes the light reaches (all, or a point light's range mask) */
static __inline __attribute__((always_inline)) void tnk_spec1(const tnk_frame *f,__m128 ok,__m128 ndl,__m128 att,__m128 lx,__m128 ly,__m128 lz,__m128 nx,__m128 ny,__m128 nz,
 __m128 vx,__m128 vy,__m128 vz,uint32_t s,float (*acc)[4]) { /* .697: the sums in memory (acc: b g r), not in registers (8 of them in 32-bit code) */
 const __m128 zero=_mm_setzero_ps(),one=LD(f->kone);__m128 hx,hy,hz,hl,ndh,pw;
 /* (.900L's S242, a light with no specular colour skipped: dumped .900M, T900L two rows slower, none faster) */
 ok=_mm_and_ps(ok,_mm_cmpgt_ps(ndl,zero));
 if(!_mm_movemask_ps(ok))return; /* .654: no lane lit by this light: nothing to add */
 hx=_mm_add_ps(lx,vx);hy=_mm_add_ps(ly,vy);hz=_mm_add_ps(lz,vz);
 hl=_mm_add_ps(_mm_add_ps(_mm_mul_ps(hx,hx),_mm_mul_ps(hy,hy)),_mm_mul_ps(hz,hz)); /* .656: |H|^2; 1/|H| as rsqrt and one Newton step */
 ok=_mm_and_ps(ok,_mm_cmpgt_ps(hl,LD(f->qnlo))); /* .882 (CRITIQUE_R12_880B R10-173): |H|^2 below 2^-100 (L and V nearly opposite: a denormal's rsqrt is Inf, then NaN)
  * as |H| 0: no specular from this light, as before for 0 (was > 0) */
 {const __m128 r0=_mm_rsqrt_ps(hl);hl=_mm_sub_ps(r0,_mm_mul_ps(_mm_mul_ps(_mm_sub_ps(_mm_mul_ps(_mm_mul_ps(hl,r0),r0),one),LD(f->khalf)),r0));}
 ndh=_mm_mul_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,hx),_mm_mul_ps(ny,hy)),_mm_mul_ps(nz,hz)),hl);
 ok=_mm_and_ps(ok,_mm_cmpgt_ps(ndh,LD(f->spcut))); /* .697: spcut (0 or more: tn_setup), was 0 */
 if(!_mm_movemask_ps(ok))return; /* .654: the same past the half vector */
 /* .819 (board, VXTLP GRID 6h on .818B, all three chips): N.H above 1 is held at 1 again (tnk_pow gives 1 for x >= 1), as Direct3D 8's
  * own T&L draws it; the review's x^p past 1 (rev10) made the highlights brighter than Direct3D's */
 pw=_mm_and_ps(_mm_mul_ps(att,tnk_pow(f,_mm_and_ps(ndh,ok),f->spow,f->spmode)),ok);
 ST(acc[0],_mm_add_ps(LD(acc[0]),_mm_mul_ps(pw,LD(f->sdc[s][0]))));ST(acc[1],_mm_add_ps(LD(acc[1]),_mm_mul_ps(pw,LD(f->sdc[s][1]))));ST(acc[2],_mm_add_ps(LD(acc[2]),_mm_mul_ps(pw,LD(f->sdc[s][2]))));
}
/* the lanes' unit way to the eye (LOCALVIEWER), else (0, 0, -1). .697: 1/|e| as the reciprocal square root estimate and one Newton step, as
 * the way to a light (.648), not a square root and three divides (~18 cycles each on the C7, every group): within the last bits of the
 * one-vertex code's -e / |e| */
static __inline void tnk_view(const tnk_frame *f,__m128 ex,__m128 ey,__m128 ez,__m128 *vx,__m128 *vy,__m128 *vz) {
 const __m128 zero=_mm_setzero_ps(),one=LD(f->kone);
 *vx=zero;*vy=zero;*vz=_mm_sub_ps(zero,one);
 if(f->lview){const __m128 l2=_mm_add_ps(_mm_add_ps(_mm_mul_ps(ex,ex),_mm_mul_ps(ey,ey)),_mm_mul_ps(ez,ez)),m=_mm_and_ps(_mm_cmplt_ps(LD(f->qnlo),l2),_mm_cmplt_ps(l2,LD(f->kinf))),r0=_mm_rsqrt_ps(l2); /* .880 (R10-92): a denormal or infinite |e|^2 (its rsqrt Inf or 0, the vector NaN) falls back to (0, 0, -1) as 0 did */
  const __m128 r=_mm_sub_ps(zero,_mm_sub_ps(r0,_mm_mul_ps(_mm_mul_ps(_mm_sub_ps(_mm_mul_ps(_mm_mul_ps(l2,r0),r0),one),LD(f->khalf)),r0))); /* -1/|e| */
  *vx=_mm_or_ps(_mm_and_ps(m,_mm_mul_ps(ex,r)),_mm_andnot_ps(m,*vx));*vy=_mm_or_ps(_mm_and_ps(m,_mm_mul_ps(ey,r)),_mm_andnot_ps(m,*vy));
  *vz=_mm_or_ps(_mm_and_ps(m,_mm_mul_ps(ez,r)),_mm_andnot_ps(m,*vz));}
}
static void tnk_plight(tnk_frame *f) { /* .647: point lights alone, no spot light, no specular lighting: the C of tools/tnl_asm.py's hand-written
 * _tnk_plight, which the board runs (.707: kept as .706 had it: clang's tnk_splight ran 282 instructions a group for one light, the
 * hand-written one 198). It makes its own normals and position and adds into base, which tn_soa_finish_b fills from lbase first. */
 const __m128 zero=LD(f->vp[6]), /* .653: 0 from the frame (vp[6]), as tnk_spec: clang made max(N.L, 0) of the select, with its 0 in memory */one=LD(f->kone),x=LD(f->gx),y=LD(f->gy),z=LD(f->gz);
 __m128 ex,ey,ez,nx=zero,ny=zero,nz=zero,cb=LD(f->lbase[0]),cg=LD(f->lbase[1]),cr=LD(f->lbase[2]);uint32_t k; /* .741F: from lbase, as tnk_splight (the 64-byte copy into base a group is gone) */
 ex=_mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x,LD(f->e[0])),_mm_mul_ps(y,LD(f->e[4]))),_mm_mul_ps(z,LD(f->e[8]))),LD(f->e[12]));
 ey=_mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x,LD(f->e[1])),_mm_mul_ps(y,LD(f->e[5]))),_mm_mul_ps(z,LD(f->e[9]))),LD(f->e[13]));
 ez=_mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x,LD(f->e[2])),_mm_mul_ps(y,LD(f->e[6]))),_mm_mul_ps(z,LD(f->e[10]))),LD(f->e[14]));
 if(f->haveN){
  __m128 ux=LD(f->gnx),uy=LD(f->gny),uz=LD(f->gnz);
  nx=_mm_add_ps(_mm_add_ps(_mm_mul_ps(ux,LD(f->nm[0])),_mm_mul_ps(uy,LD(f->nm[3]))),_mm_mul_ps(uz,LD(f->nm[6])));
  ny=_mm_add_ps(_mm_add_ps(_mm_mul_ps(ux,LD(f->nm[1])),_mm_mul_ps(uy,LD(f->nm[4]))),_mm_mul_ps(uz,LD(f->nm[7])));
  nz=_mm_add_ps(_mm_add_ps(_mm_mul_ps(ux,LD(f->nm[2])),_mm_mul_ps(uy,LD(f->nm[5]))),_mm_mul_ps(uz,LD(f->nm[8])));
  if(f->nnorm){__m128 l,m,r;tnk_nscale(f,one,&nx,&ny,&nz,&l);m=_mm_cmpgt_ps(l,zero);
   r=_mm_and_ps(_mm_div_ps(one,l),m);nx=_mm_or_ps(_mm_and_ps(_mm_mul_ps(nx,r),m),_mm_andnot_ps(m,nx));ny=_mm_or_ps(_mm_and_ps(_mm_mul_ps(ny,r),m),_mm_andnot_ps(m,ny));
   nz=_mm_or_ps(_mm_and_ps(_mm_mul_ps(nz,r),m),_mm_andnot_ps(m,nz));}
  ST(f->nv[0],nx);ST(f->nv[1],ny);ST(f->nv[2],nz);f->nready=1; /* .741: tnk_light_k loads these and does not make them again. eready stays 0: the board's light fog recomputes eye z, and the host must too */
 }
 for(k=0;k<f->npl;k++){
  if(f->pskip&(1UL<<k))continue; /* .741F: out of the tile's reach (tn_tile_lights): it adds nothing to any lane */
  __m128 lx=_mm_sub_ps(LD(f->pp[k][0]),ex),ly=_mm_sub_ps(LD(f->pp[k][1]),ey),lz=_mm_sub_ps(LD(f->pp[k][2]),ez),d,m,r,q,qm,att,okr;
  /* .648 (board, VXTLP 6b on .647: a point light 38.6 ms a frame against the runtime's 36.1): no square root or divide. The reciprocal
   * square root estimate (12 bits) and one Newton step, r = r0 - r0 (d2 r0 r0 - 1) / 2; then d = d2 r. A vertex on the light (d2 0) keeps
   * its vector and a distance of 0, as before */
  {const __m128 d2=_mm_add_ps(_mm_add_ps(_mm_mul_ps(lx,lx),_mm_mul_ps(ly,ly)),_mm_mul_ps(lz,lz)),r0=_mm_rsqrt_ps(d2);
   r=_mm_sub_ps(r0,_mm_mul_ps(_mm_mul_ps(_mm_sub_ps(_mm_mul_ps(_mm_mul_ps(d2,r0),r0),one),LD(f->khalf)),r0));
   m=_mm_or_ps(_mm_cmplt_ps(LD(f->qnlo),d2),_mm_cmpunord_ps(d2,zero));d=_mm_and_ps(_mm_mul_ps(d2,r),m);} /* .880 (R10-92): below 2^-100 (a denormal |l|^2: rsqrt Inf, d NaN, the light dropped) the vertex is on the light (d 0); .900A (CRITIQUE_R17D R10-412): a NaN |l|^2 (a NaN light position; unordered against the frame's 0: clang made d2, d2 into a 0 in memory) keeps d NaN, so the range test fails and the light adds nothing (it gave d 0: in range, the ambient term added whole) */
  okr=_mm_cmple_ps(d,LD(f->pr[k][0]));
  if(!_mm_movemask_ps(okr))continue; /* .741F: no lane inside the range: the attenuation is masked to 0 below, every product a 0 (as tnk_splight, .697) */
  {
  lx=_mm_xor_ps(lx,_mm_and_ps(_mm_xor_ps(_mm_mul_ps(lx,r),lx),m));
  ly=_mm_xor_ps(ly,_mm_and_ps(_mm_xor_ps(_mm_mul_ps(ly,r),ly),m));
  lz=_mm_xor_ps(lz,_mm_and_ps(_mm_xor_ps(_mm_mul_ps(lz,r),lz),m));} /* a vertex on the light keeps its way (d 0) */
  q=_mm_add_ps(_mm_add_ps(_mm_mul_ps(LD(f->pr[k][2]),d),LD(f->pr[k][1])),_mm_mul_ps(_mm_mul_ps(d,LD(f->pr[k][3])),d));
  qm=_mm_or_ps(_mm_cmplt_ps(LD(f->qnlo),q),_mm_cmpunord_ps(q,zero)); /* .880 (R10-92): a denormal q (rcp Inf, NaN) as q <= 0: 1; .900A (R10-412): a NaN q takes the reciprocal's NaN, which the ordered test below makes 0 (it took 1: unattenuated) */
  {const __m128 y0=_mm_rcp_ps(q); /* .648: 1/q as the estimate and one Newton step, y0 - y0 (q y0 - 1) */
   att=_mm_xor_ps(_mm_and_ps(_mm_xor_ps(_mm_sub_ps(y0,_mm_mul_ps(_mm_sub_ps(_mm_mul_ps(q,y0),one),y0)),one),qm),one);}
  att=_mm_and_ps(att,_mm_cmpord_ps(att,zero)); /* .880 (R10-92): q infinite (rcp 0, Inf x 0 NaN): 0, the light's reach spent (ordered against the frame's 0: clang made att, att into a 0 in memory) */
  att=_mm_and_ps(att,okr);
  if(f->pamb&(1UL<<k)){cb=_mm_add_ps(cb,_mm_mul_ps(att,LD(f->pac[k][0])));cg=_mm_add_ps(cg,_mm_mul_ps(att,LD(f->pac[k][1])));cr=_mm_add_ps(cr,_mm_mul_ps(att,LD(f->pac[k][2])));} /* .741F: an ambient product of 0 adds 0 (as tnk_splight, .697) */
  if(f->haveN){__m128 ndl=_mm_add_ps(_mm_add_ps(_mm_mul_ps(lx,nx),_mm_mul_ps(ly,ny)),_mm_mul_ps(lz,nz));
   ndl=_mm_and_ps(ndl,_mm_cmpgt_ps(ndl,zero));ndl=_mm_mul_ps(ndl,att);
   cb=_mm_add_ps(cb,_mm_mul_ps(ndl,LD(f->pdc[k][0])));cg=_mm_add_ps(cg,_mm_mul_ps(ndl,LD(f->pdc[k][1])));cr=_mm_add_ps(cr,_mm_mul_ps(ndl,LD(f->pdc[k][2])));}
 }
 ST(f->base[0],cb);ST(f->base[1],cg);ST(f->base[2],cr);ST(f->base[3],LD(f->lbase[3])); /* .741F: alpha as lbase's (the copy did it) */
 f->sdone=0;
}
static void tnk_splight(tnk_frame *f) { /* .653: the point and spot lights (.697: and the specular sums); .707: every group lit by point lights (the hand-written tnk_plight, point lights alone, retired) */
 const __m128 zero=LD(f->vp[6]), /* .653: 0 from the frame (vp[6]), as tnk_spec: clang made max(N.L, 0) of the select, with its 0 in memory */one=LD(f->kone);
 __m128 ex,ey,ez,nx=zero,ny=zero,nz=zero,cb=LD(f->lbase[0]),cg=LD(f->lbase[1]),cr=LD(f->lbase[2]),vx,vy,vz; /* .707: from lbase (the colour without the point lights): .647-.706 copied lbase into base first, every group */uint32_t k;
 const int sp=f->spec&&f->haveN; /* .697: the specular sums here (tnk_spec's lights need the normal: f->spec is only set with one) */
 tnk_eyepos(f,&ex,&ey,&ez); /* .707: made once a group and kept (tnk_light's fog and tnk_spec's view load it) */
 if(f->haveN)tnk_nrm(f,zero,one,&nx,&ny,&nz); /* .707: made once a group and kept (tnk_light and tnk_spec load them) */
 if(sp){const __m128 all=_mm_cmpeq_ps(one,one); /* .697: the directional lights' specular terms first, as tnk_spec */
  ST(f->sacc[0],zero);ST(f->sacc[1],zero);ST(f->sacc[2],zero);
  tnk_view(f,ex,ey,ez,&vx,&vy,&vz);
  for(k=0;k<f->nl;k++){const __m128 lx=LD(f->ld[k][0]),ly=LD(f->ld[k][1]),lz=LD(f->ld[k][2]);
   tnk_spec1(f,all,_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,lx),_mm_mul_ps(ny,ly)),_mm_mul_ps(nz,lz)),one,lx,ly,lz,nx,ny,nz,vx,vy,vz,k,f->sacc);}}
 else vx=vy=vz=zero;
 for(k=0;k<f->npl;k++){
  if(f->pskip&(1UL<<k))continue; /* .741F: out of the tile's reach (tn_tile_lights) */
  __m128 lx=_mm_sub_ps(LD(f->pp[k][0]),ex),ly=_mm_sub_ps(LD(f->pp[k][1]),ey),lz=_mm_sub_ps(LD(f->pp[k][2]),ez),d,m,r,q,qm,att,okr;
  /* .648 (board, VXTLP 6b on .647: a point light 38.6 ms a frame against the runtime's 36.1): no square root or divide. The reciprocal
   * square root estimate (12 bits) and one Newton step, r = r0 - r0 (d2 r0 r0 - 1) / 2; then d = d2 r. A vertex on the light (d2 0) keeps
   * its vector and a distance of 0, as before */
  {const __m128 d2=_mm_add_ps(_mm_add_ps(_mm_mul_ps(lx,lx),_mm_mul_ps(ly,ly)),_mm_mul_ps(lz,lz)),r0=_mm_rsqrt_ps(d2);
   r=_mm_sub_ps(r0,_mm_mul_ps(_mm_mul_ps(_mm_sub_ps(_mm_mul_ps(_mm_mul_ps(d2,r0),r0),one),LD(f->khalf)),r0));
   m=_mm_or_ps(_mm_cmplt_ps(LD(f->qnlo),d2),_mm_cmpunord_ps(d2,zero));d=_mm_and_ps(_mm_mul_ps(d2,r),m);} /* .880 (R10-92): below 2^-100 (a denormal |l|^2: rsqrt Inf, d NaN, the light dropped) the vertex is on the light (d 0); .900A (CRITIQUE_R17D R10-412): a NaN |l|^2 (a NaN light position; unordered against the frame's 0: clang made d2, d2 into a 0 in memory) keeps d NaN, so the range test fails and the light adds nothing (it gave d 0: in range, the ambient term added whole) */
  okr=_mm_cmple_ps(d,LD(f->pr[k][0]));
  if(!_mm_movemask_ps(okr))continue; /* .697 (tnk_splight; the hand-written tnk_plight does not skip): no lane inside the light's range: it adds nothing (the attenuation is masked to 0 below) */
  {r=_mm_and_ps(r,m);lx=_mm_mul_ps(lx,r);ly=_mm_mul_ps(ly,r);lz=_mm_mul_ps(lz,r);} /* .697 (tnk_splight): a vertex on the light (d2 0: its
   * way is 0 0 0, or so small its square is 0) gets the way 0 0 0, whose N.L and cone add nothing, as its kept way did; 4 operations, not 12 */
  q=_mm_add_ps(_mm_add_ps(_mm_mul_ps(LD(f->pr[k][2]),d),LD(f->pr[k][1])),_mm_mul_ps(_mm_mul_ps(d,LD(f->pr[k][3])),d));
  qm=_mm_or_ps(_mm_cmplt_ps(LD(f->qnlo),q),_mm_cmpunord_ps(q,zero)); /* .880 (R10-92): a denormal q (rcp Inf, NaN) as q <= 0: 1; .900A (R10-412): a NaN q takes the reciprocal's NaN, which the ordered test below makes 0 (it took 1: unattenuated) */
  {const __m128 y0=_mm_rcp_ps(q); /* .648: 1/q as the estimate and one Newton step, y0 - y0 (q y0 - 1) */
   att=_mm_xor_ps(_mm_and_ps(_mm_xor_ps(_mm_sub_ps(y0,_mm_mul_ps(_mm_sub_ps(_mm_mul_ps(q,y0),one),y0)),one),qm),one);}
  att=_mm_and_ps(att,_mm_cmpord_ps(att,zero)); /* .880 (R10-92): q infinite (rcp 0, Inf x 0 NaN): 0, the light's reach spent (ordered against the frame's 0: clang made att, att into a 0 in memory) */
  att=_mm_and_ps(att,okr);
  if(f->pspot[k])att=_mm_mul_ps(att,tnk_cone(f,k,lx,ly,lz)); /* .653 */
  if(f->pamb&(1UL<<k)){cb=_mm_add_ps(cb,_mm_mul_ps(att,LD(f->pac[k][0])));cg=_mm_add_ps(cg,_mm_mul_ps(att,LD(f->pac[k][1])));cr=_mm_add_ps(cr,_mm_mul_ps(att,LD(f->pac[k][2])));} /* .697: an ambient product of 0 adds 0 (tnk_splight; the hand-written tnk_plight adds it) */
  if(f->haveN){__m128 ndl=_mm_add_ps(_mm_add_ps(_mm_mul_ps(lx,nx),_mm_mul_ps(ly,ny)),_mm_mul_ps(lz,nz));
   if(sp)tnk_spec1(f,okr,ndl,att,lx,ly,lz,nx,ny,nz,vx,vy,vz,8+k,f->sacc); /* .697: this light's specular term now (tnk_spec's N.L: the same products) */
   ndl=_mm_and_ps(ndl,_mm_cmpgt_ps(ndl,zero));ndl=_mm_mul_ps(ndl,att);
   cb=_mm_add_ps(cb,_mm_mul_ps(ndl,LD(f->pdc[k][0])));cg=_mm_add_ps(cg,_mm_mul_ps(ndl,LD(f->pdc[k][1])));cr=_mm_add_ps(cr,_mm_mul_ps(ndl,LD(f->pdc[k][2])));}
 }
 ST(f->base[0],cb);ST(f->base[1],cg);ST(f->base[2],cr);ST(f->base[3],LD(f->lbase[3])); /* .707: alpha as lbase's (the copy did it) */
 f->sdone=sp;
}
/* .651 (board, 3DMark 2001's High Polygon Count on .650: a frame of 25 s, the test given as N/A; host: eight lights with specular
 * lighting 5 times the time without, every vertex through the one-vertex code and its double-precision power): the specular word for
 * four lanes, after tnk_light has written the fog in its alpha. For each directional and point light, as tn_light_color: only where
 * N.L > 0 (and inside a point light's range), H = L + V (V to the eye from the vertex with LOCALVIEWER, else (0, 0, -1)), N.H / |H| above
 * 0 raised to the material's power, times the attenuation, times the light's specular product. The power x^p = e^(p ln x): ln x from the
 * float's exponent and 2 atanh((m - 1) / (m + 1)) for the mantissa in [0.707, 1.414] (to z^9: 1e-9), e^y by tnk_exp; x >= 1 gives 1, as
 * tn_pow. Compiled for the board by clang from this source (tools/tnl_asm.py), so the same instructions run on both. */
static __inline __attribute__((always_inline)) __m128 tnk_pow(const tnk_frame *f,__m128 x,const float *pw,uint32_t mode) { /* .653: the power (splat) and its case as arguments (the specular power, a spot light's falloff) */
 const __m128 one=LD(f->kone);
 __m128i b,ei;__m128 m,big,ex,z,z2,lnm,r,lx,sm,k64f;
 if(mode==1)return _mm_min_ps(x,one);
 if(mode==2)return one;
 if(mode==3){uint32_t n=f->spint;__m128 r,b=_mm_min_ps(x,one);if(!n)n=1; /* .659: an integer power (2-255) by squaring (x in 0..1: no overflow, and 1
   * stays 1); r starts at the lowest set bit's square, with no 1.0 for clang to put in memory */
  while(!(n&1)){b=_mm_mul_ps(b,b);n>>=1;}
  r=b;n>>=1;
  while(n){while(!(n&1)){b=_mm_mul_ps(b,b);n>>=1;}b=_mm_mul_ps(b,b);r=_mm_mul_ps(r,b);n>>=1;} /* .739 (item X2): a clear bit only squares
   * (an inner loop clang cannot turn into a select); .659-.738 multiplied r by 1.0 for it. The same squarings and products in the same
   * order: the same bits (a product with 1.0 is exact) */
  return r;}
 x=_mm_min_ps(x,one);
 {const __m128i k64=LDK(f->kb[5]); /* .900A (CRITIQUE_R17D R10-414): a base below 2^-100 is read scaled by 2^64 (its exponent 64 less), so a
   * fractional power of it (below 1) comes out right ((2^-110)^0.01 is about 0.47; it was 0, as a denormal's exponent read -127 was wrong);
   * 2^64 and 64 made from the clip bit 64 (kb[5]): no constant in memory, which the board's bytes cannot carry */
  sm=_mm_cmplt_ps(x,LD(f->qnlo));
  b=_mm_castps_si128(_mm_or_ps(_mm_and_ps(sm,_mm_mul_ps(x,_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(one),_mm_slli_epi32(k64,23))))),_mm_andnot_ps(sm,x)));
  k64f=_mm_and_ps(sm,_mm_cvtepi32_ps(k64));}
 ei=_mm_sub_epi32(_mm_srli_epi32(b,23),LDK(f->k127)); /* x > 0, normal (or scaled to one): its exponent */
 m=_mm_castsi128_ps(_mm_or_si128(_mm_and_si128(b,LDK(f->kmant)),_mm_castps_si128(one))); /* [1, 2) */
 big=_mm_cmpgt_ps(m,LD(f->ksqrt2));
 m=_mm_or_ps(_mm_and_ps(big,_mm_mul_ps(m,LD(f->khalf))),_mm_andnot_ps(big,m));
 ex=_mm_sub_ps(_mm_add_ps(_mm_cvtepi32_ps(ei),_mm_and_ps(big,one)),k64f); /* .900A (R10-414): the scaling's 64 taken back */
 {const __m128 dn=_mm_add_ps(m,one),y0=_mm_rcp_ps(dn); /* .656 (board, 3DMark's High Polygon Count, 8 lights): 1/(m + 1) as the estimate and
   one Newton step (m + 1 in [1.7, 2.5], never 0), not the divide (a divide costs ~ 18 cycles on the board's C7, and this runs per light) */
  z=_mm_mul_ps(_mm_sub_ps(m,one),_mm_sub_ps(_mm_add_ps(y0,y0),_mm_mul_ps(_mm_mul_ps(dn,y0),y0)));}z2=_mm_mul_ps(z,z);
 r=_mm_add_ps(_mm_mul_ps(LD(f->klog[3]),z2),LD(f->klog[2]));r=_mm_add_ps(_mm_mul_ps(r,z2),LD(f->klog[1]));r=_mm_add_ps(_mm_mul_ps(r,z2),LD(f->klog[0]));
 r=_mm_add_ps(_mm_mul_ps(r,z2),one);
 lnm=_mm_mul_ps(_mm_add_ps(z,z),r);
 lx=_mm_add_ps(_mm_mul_ps(ex,LD(f->kexpc[1])),lnm); /* ln x = e ln 2 + ln m (kexpc[1] is ln 2) */
 r=_mm_andnot_ps(_mm_or_ps(_mm_and_ps(sm,_mm_cmpge_ps(LD(pw),one)),_mm_cmple_ps(x,_mm_setzero_ps())),tnk_exp(f,_mm_mul_ps(LD(pw),lx))); /* .882 (R10-173): a base below 2^-100 is 0;
  * .900A (R10-414): only for a power of 1 or more (below 1 the scaled log above gives it); 0 and below are 0 for every power */
 return _mm_or_ps(_mm_and_ps(_mm_cmpge_ps(x,one),one),_mm_andnot_ps(_mm_cmpge_ps(x,one),r));
}
/* .653 (board, 3DMark 2001 on .652: 22,843 draws one vertex at a time for a spot light): point light q's cone for four lanes, L the unit
 * way from the vertex to the light (as tn_light_color: rho = -(L . direction); 0 where rho <= cos(phi/2), 1 where rho >= cos(theta/2),
 * between them ((rho - cos(phi/2)) / (cos(theta/2) - cos(phi/2))) ^ falloff), the factor the attenuation is multiplied by */
static __m128 tnk_cone(const tnk_frame *f,uint32_t q,__m128 lx,__m128 ly,__m128 lz) {
 const __m128 one=LD(f->kone),scp=LD(f->pcone[q][0]),sct=LD(f->pcone[q][1]);
 const __m128 rho=_mm_sub_ps(_mm_setzero_ps(),_mm_add_ps(_mm_add_ps(_mm_mul_ps(lx,LD(f->psd[q][0])),_mm_mul_ps(ly,LD(f->psd[q][1]))),_mm_mul_ps(lz,LD(f->psd[q][2]))));
 const __m128 in=_mm_cmpgt_ps(rho,scp),part=_mm_cmplt_ps(rho,sct);
 /* .741F: no lane inside the outer cone: 0 for all four (what the select below gives); no inside lane in the falloff band: 1 where inside.
  * The divide and the power only when a lane needs them: the same bits */
 if(!_mm_movemask_ps(in))return _mm_and_ps(in,one);
 if(!_mm_movemask_ps(_mm_and_ps(in,part)))return _mm_and_ps(in,one);
 {
 const __m128 p=tnk_pow(f,_mm_div_ps(_mm_sub_ps(rho,scp),_mm_sub_ps(sct,scp)),f->pcone[q][2],f->pmode[q]);
 return _mm_and_ps(in,_mm_or_ps(_mm_and_ps(part,p),_mm_andnot_ps(part,one)));}
}
static void tnk_spec(tnk_frame *f) { /* .697: the directional lights only (with point lights, tnk_splight made the sums: sdone), then the packing */
 __m128 cb,cg,cr;uint32_t k;
 if(f->sdone){cb=LD(f->sacc[0]);cg=LD(f->sacc[1]);cr=LD(f->sacc[2]);}
 else{const __m128 zero=LD(f->vp[6]),one=LD(f->kone),all=_mm_cmpeq_ps(one,one);
  __m128 ex=zero,ey=zero,ez=zero,nx,ny,nz,vx,vy,vz;
  ST(f->sacc[0],zero);ST(f->sacc[1],zero);ST(f->sacc[2],zero);
  if(f->lview)tnk_eyepos(f,&ex,&ey,&ez); /* .707: only the local viewer reads the position (tnk_view); kept if a kernel made it */
  tnk_nrm(f,zero,one,&nx,&ny,&nz); /* .707: tnk_light's normals (nready), not made again */
  tnk_view(f,ex,ey,ez,&vx,&vy,&vz);
  for(k=0;k<f->nl;k++){const __m128 lx=LD(f->ld[k][0]),ly=LD(f->ld[k][1]),lz=LD(f->ld[k][2]);
   tnk_spec1(f,all,_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,lx),_mm_mul_ps(ny,ly)),_mm_mul_ps(nz,lz)),one,lx,ly,lz,nx,ny,nz,vx,vy,vz,k,f->sacc);}
  cb=LD(f->sacc[0]);cg=LD(f->sacc[1]);cr=LD(f->sacc[2]);}
 {const __m128 k255=LD(f->k255);const __m128i z0=_mm_castps_si128(LD(f->vp[6])); /* 0 from the frame (vp[6]): a literal 0 here became a constant in memory, which the board's bytes cannot carry */
  __m128i b,g,r,w;
  {const __m128 one=LD(f->kone);cb=_mm_min_ps(one,cb);cg=_mm_min_ps(one,cg);cr=_mm_min_ps(one,cr);} /* review (rev10): a sum past 2^31 / 255 converted to 80000000h, packed as 0 (black); held at 1. .880 (R10-90): the bound first: a NaN sum packs to 0 */
  b=_mm_cvtps_epi32(_mm_mul_ps(cb,k255));g=_mm_cvtps_epi32(_mm_mul_ps(cg,k255));r=_mm_cvtps_epi32(_mm_mul_ps(cr,k255));
  b=_mm_packus_epi16(_mm_packs_epi32(b,b),z0);g=_mm_packus_epi16(_mm_packs_epi32(g,g),z0);r=_mm_packus_epi16(_mm_packs_epi32(r,r),z0);
  w=_mm_unpacklo_epi8(_mm_unpacklo_epi8(b,r),_mm_unpacklo_epi8(g,z0)); /* b g r 0 a lane */
  STK(f->os,_mm_or_si128(_mm_andnot_si128(LDK(f->kmask24),LDK(f->os)),w));}
}
/* .652 (board, VXTLP 6e on .651: the groups of four 40% of the driver's T&L, 28.6 ms a frame; their lanes' colour products came from
 * scalar code, every vertex, when the colour comes from the vertices, Direct3D 8's default): a group's material colours and every light's
 * products from its four colour words at once, the same operations in the same order as tn_light_color's: a byte to 0..1 as k / 255
 * (the one-vertex code's table holds the same quotients), base = emissive + ambient x material ambient, each directional light's
 * ambient x material ambient added in order; each light's diffuse x material diffuse into its lane (lc, or pdc and pac for a point
 * light), its specular x material specular (sdc). Writes tnk.base and the lanes' base without the point lights (cvb). */
/* .900J (FINDINGS_SINCE_900B S209, live A/B): tnk_cv2, the base's directional ambients summed in one pass over cvdir with b, g, r together
 * (tnk_cv walked the lights three times, once a channel); each channel's additions in the same order: the same bits. tnk_cv_body is
 * both, `one` folded by the compiler */
static __inline __attribute__((always_inline)) void tnk_cv_body(tnk_frame *f,float (*cvb)[4],const int one) {
 const __m128 k255=LD(f->k255);const __m128i ff=LDK(f->kff);
 const __m128i dw=LDK(f->gdc),sw=LDK(f->gsc);
 __m128 vd[4],vs[4],m[4][4];uint32_t c,k,di=0,pi=0;
 /* .678: only the words a material source reads are turned into 0..1 (each is 4 divps, ~18 cycles apiece on the C7; cvconv, worked out
  * once a set-up: 1 the diffuse word's b g r, 2 its alpha, 4 the specular word's b g r, 8 its alpha). Direct3D's defaults (diffuse from
  * colour 1, the rest from the material) and a vertex without a specular word convert the diffuse word alone. The same quotients as
  * before where they are read; the words not converted are never read (alpha only through the diffuse source, base[3]). */
 const uint32_t cv=f->cvconv,ss=f->spec?f->ssrc:0;
 /* .694: a byte to 0..1 as k x (1/255) (a multiply; the divide took ~18 cycles on the C7, 4 to 8 a group): within one unit in the last place
  * of k / 255, the one-vertex table (tn_c255) holds the same products, so both paths still agree word for word */
 const __m128 kr=_mm_set1_ps(f->kr255);(void)k255;
 #define TNK_B2F(w,sh) _mm_mul_ps(_mm_cvtepi32_ps(_mm_and_si128((sh)?_mm_srli_epi32(w,sh):(w),ff)),kr)
 if(cv&1){vd[0]=TNK_B2F(dw,0);vd[1]=TNK_B2F(dw,8);vd[2]=TNK_B2F(dw,16);vd[3]=(cv&2)?TNK_B2F(dw,24):_mm_setzero_ps();}
 else vd[0]=vd[1]=vd[2]=vd[3]=_mm_setzero_ps();
 if(cv&4){vs[0]=TNK_B2F(sw,0);vs[1]=TNK_B2F(sw,8);vs[2]=TNK_B2F(sw,16);vs[3]=(cv&8)?TNK_B2F(sw,24):_mm_setzero_ps();}
 else vs[0]=vs[1]=vs[2]=vs[3]=_mm_setzero_ps();
 #undef TNK_B2F
 /* .697: the products whose inputs are all the material's are made by the set-up's first group (cvfirst) and kept; later groups make only
  * those with a source from the vertices (cvvary: 1 diffuse, 2 ambient, 4 emissive, 8 specular). The same products, in the same order for
  * the base's sum (emissive + global ambient x ambient, then each directional light's ambient x ambient in light order); a material row is
  * made only when something reads it, and each light's three channels together */
 {const uint32_t all=f->cvfirst,vd1=all|(f->cvvary&1),va=all|(f->cvvary&2),vb=all|(f->cvvary&6),vs1=f->spec&&(all|(f->cvvary&8));
  #define TNK_ROW(r,src,q) {if((src)==1){r[0]=vd[0];r[1]=vd[1];r[2]=vd[2];r[3]=vd[3];}else if((src)==2){r[0]=vs[0];r[1]=vs[1];r[2]=vs[2];r[3]=vs[3];}else{r[0]=LD(f->cvm[q][0]);r[1]=LD(f->cvm[q][1]);r[2]=LD(f->cvm[q][2]);r[3]=LD(f->cvm[q][3]);}}
  TNK_ROW(m[0],f->dsrc,0) /* the diffuse row: its alpha is the base's alpha every group */
  if(va||vb){TNK_ROW(m[1],f->asrc,1)}
  if(vb){TNK_ROW(m[2],f->esrc,2)}
  if(vs1){TNK_ROW(m[3],ss,3)}
  #undef TNK_ROW
  if(vb&&one){__m128 b0=_mm_add_ps(m[2][0],_mm_mul_ps(LD(f->cvamb[0]),m[1][0])),b1=_mm_add_ps(m[2][1],_mm_mul_ps(LD(f->cvamb[1]),m[1][1])),
    b2=_mm_add_ps(m[2][2],_mm_mul_ps(LD(f->cvamb[2]),m[1][2]));
   for(k=0;k<f->cvn;k++)if(f->cvdir[k]){b0=_mm_add_ps(b0,_mm_mul_ps(LD(f->cvl[k][1][0]),m[1][0]));b1=_mm_add_ps(b1,_mm_mul_ps(LD(f->cvl[k][1][1]),m[1][1]));
    b2=_mm_add_ps(b2,_mm_mul_ps(LD(f->cvl[k][1][2]),m[1][2]));}
   ST(cvb[0],b0);ST(cvb[1],b1);ST(cvb[2],b2);}
  else if(vb)for(c=0;c<3;c++){__m128 b=_mm_add_ps(m[2][c],_mm_mul_ps(LD(f->cvamb[c]),m[1][c]));
   for(k=0;k<f->cvn;k++)if(f->cvdir[k])b=_mm_add_ps(b,_mm_mul_ps(LD(f->cvl[k][1][c]),m[1][c]));
   ST(cvb[c],b);}
  for(c=0;c<3;c++)ST(f->base[c],LD(cvb[c]));
  for(k=0;k<f->cvn;k++){
   if(f->cvdir[k]){
    if(vs1){ST(f->sdc[di][0],_mm_mul_ps(LD(f->cvl[k][2][0]),m[3][0]));ST(f->sdc[di][1],_mm_mul_ps(LD(f->cvl[k][2][1]),m[3][1]));ST(f->sdc[di][2],_mm_mul_ps(LD(f->cvl[k][2][2]),m[3][2]));}
    if(vd1){ST(f->lc[di][0],_mm_mul_ps(LD(f->cvl[k][0][0]),m[0][0]));ST(f->lc[di][1],_mm_mul_ps(LD(f->cvl[k][0][1]),m[0][1]));ST(f->lc[di][2],_mm_mul_ps(LD(f->cvl[k][0][2]),m[0][2]));}
    di++;}
   else{
    if(va&&(f->pamb&(1UL<<pi))){ST(f->pac[pi][0],_mm_mul_ps(LD(f->cvl[k][1][0]),m[1][0]));ST(f->pac[pi][1],_mm_mul_ps(LD(f->cvl[k][1][1]),m[1][1]));ST(f->pac[pi][2],_mm_mul_ps(LD(f->cvl[k][1][2]),m[1][2]));} /* an ambient of 0: the set-up's 0 stays */
    if(vs1){ST(f->sdc[8+pi][0],_mm_mul_ps(LD(f->cvl[k][2][0]),m[3][0]));ST(f->sdc[8+pi][1],_mm_mul_ps(LD(f->cvl[k][2][1]),m[3][1]));ST(f->sdc[8+pi][2],_mm_mul_ps(LD(f->cvl[k][2][2]),m[3][2]));}
    if(vd1){ST(f->pdc[pi][0],_mm_mul_ps(LD(f->cvl[k][0][0]),m[0][0]));ST(f->pdc[pi][1],_mm_mul_ps(LD(f->cvl[k][0][1]),m[0][1]));ST(f->pdc[pi][2],_mm_mul_ps(LD(f->cvl[k][0][2]),m[0][2]));}
    pi++;}}
  ST(f->base[3],m[0][3]);ST(cvb[3],m[0][3]);
  f->cvfirst=0;}
}
static void tnk_cv(tnk_frame *f,float (*cvb)[4]) {tnk_cv_body(f,cvb,0);}
static void tnk_cv2(tnk_frame *f,float (*cvb)[4]) {tnk_cv_body(f,cvb,1);} /* .900J (S209) */
/* .741F (from the "vxstream" core's tile test): the eye-space box around n vertices (a tile of up to 32: the places in list, their source
 * vertices in sp, the position the first 12 bytes of each: 8 and 4 bytes loaded, nothing past them). The object-space minimum and maximum
 * first; the box of their image under the world x view matrix is T + the sum over the three columns of min / max (column x minimum,
 * column x maximum), which holds every vertex's eye position. scratch[6] the box's low corner (x y z in lanes 0-2), scratch[7] its high
 * corner, scratch[5] the sum of the terms' sizes (|T| + the larger |column x bound| a column): the rounding of a vertex's own eye position
 * is a small part of it (tn_tile_lights' margin). A NaN position drops out of the minimum and maximum (.765: the vertex the first operand; such a vertex takes no light: its
 * distance is no number); an infinite one makes the box infinite or no number, and no light is dropped. */
#define TNK_V3(p_) _mm_movelh_ps(_mm_castsi128_ps(_mm_loadl_epi64((const __m128i*)(const void*)(p_))),_mm_load_ss((const float*)(const void*)(p_)+2))
#define TNK_COL(c_) _mm_movelh_ps(_mm_unpacklo_ps(_mm_load_ss(f->e[(c_)*4]),_mm_load_ss(f->e[(c_)*4+1])),_mm_load_ss(f->e[(c_)*4+2]))
#define TNK_BOX(c_,sh_) {const __m128 col=TNK_COL(c_),a=_mm_mul_ps(col,_mm_shuffle_ps(mn,mn,sh_)),b=_mm_mul_ps(col,_mm_shuffle_ps(mx,mx,sh_)); \
  bl=_mm_add_ps(bl,_mm_min_ps(a,b));bh=_mm_add_ps(bh,_mm_max_ps(a,b));bm=_mm_add_ps(bm,_mm_max_ps(_mm_andnot_ps(sg,a),_mm_andnot_ps(sg,b)));}
static void tnk_bounds(tnk_frame *f,const uint8_t *const *sp,const uint16_t *list,uint32_t n) {
 const __m128 sg=LD(f->ksign);__m128 mn,mx,bl,bh,bm;uint32_t i;
 mn=mx=TNK_V3(sp[list[0]]);
 for(i=1;i<n;i++){const __m128 v=TNK_V3(sp[list[i]]);mn=_mm_min_ps(v,mn);mx=_mm_max_ps(v,mx);} /* .765 (outside audit of .757, item 4): the vertex first: minps / maxps give the second operand when either is no number, so a NaN vertex keeps the box so far (it set the box to NaN, and the next vertex then replaced it with itself, losing the earlier vertices: a light reaching them could be dropped). A NaN first vertex leaves the box no number: no light dropped */
 bl=bh=TNK_COL(3);bm=_mm_andnot_ps(sg,bl);
 TNK_BOX(0,0x00) TNK_BOX(1,0x55) TNK_BOX(2,0xAA)
 ST(f->scratch[5],bm);ST(f->scratch[6],bl);ST(f->scratch[7],bh);
}
#undef TNK_V3
#undef TNK_COL
#undef TNK_BOX
#undef LD
#undef LDI
#undef ST
/* TNK KERNELS END 2 */
/* TNK KERNELS BEGIN 3 */
/* R1 (the T&L reworked): the tnq_ kernels. What changed against tnk_pos and tnk_light, and why:
 *  - one position formula for every path (tnq_pos: a vertex range straight from the application's buffer into records; tnq_gpos:
 *    staged places, with the clip codes): X Y Z W by the folded matrix, then a window coordinate is X / W + centre. Per group of
 *    four: 12 products and 12 sums for the transform, 3 and 3 for the window (.544-.765: 6 and 6). The same operations in the same
 *    order in both kernels, so a vertex has the same words whichever path its draw takes (two passes over a mesh never differ in
 *    depth);
 *  - 1/w is the reciprocal estimate and two Newton steps, not a divide. Measured instruction times (InstLatx64's tables: VIA C7
 *    Esther, family 6 model A; VIA Nano): divps 72 cycles on the C7 and 82 on the Nano 2000 (24 on the 3000), one at a time; rcpps
 *    16-20 and 11-14, an SSE sum or product 2 cycles with 6 of latency on the C7. The second step is r + r (1 - w r): the result is
 *    within a unit and a half in the last place of the quotient and exact where w is a power of two (w = 1 gives 1, so a 2D or
 *    orthographic draw's pixel positions are the divide's);
 *  - no 16-byte load or store at an address that may not be on 16 bytes: such a load takes 9 cycles on the C7 and 21 on the Nano
 *    2000, a store 8.6 and 36 (an 8-byte half: 1 to 2). Vertices are read and records written by halves (movlps, movhps); the
 *    staged arrays are stored aligned (the callers start a draw's places on a multiple of four);
 *  - tnq_pos makes no clip codes: after a group's records are stored, their words are tested as integers against the viewport,
 *    the depth range and 1/w > 0, two operations a pair of vertices, ORed into qacc. A range with qacc clear lies wholly inside the
 *    viewport in front of the eye (most draws): nothing else is looked at. With only x or y outside, tnq_bbxy gives the range's
 *    bounds and the caller knows a draw inside the guard band or wholly beyond one side; else the clipper's path (tnq_gpos);
 *  - lighting by directional lights in the mesh's own space (tnq_lit): N.L' with L' the light's direction taken through the normal
 *    matrix once a draw (tn_qlights), so a vertex costs one dot product a light, not a normal transform first. The colours are
 *    kept times 255, so the bytes come from one conversion and three packs.
 * No kernel has a constant of its own in memory (the board's copies are bytes without relocations): constants are the frame's. */
#if defined(__i386__)
#define QA(p) _mm_load_ps((const float*)(const void*)(p))
#define QAI(p) _mm_load_si128((const __m128i*)(const void*)(p))
#define QSA(p,v) _mm_store_ps((float*)(void*)(p),v)
#define QSAI(p,v) _mm_store_si128((__m128i*)(void*)(p),v)
#else /* the 64-bit host: the frame's fields past its pointers are not on 16 bytes */
#define QA(p) _mm_loadu_ps((const float*)(const void*)(p))
#define QAI(p) _mm_loadu_si128((const __m128i*)(const void*)(p))
#define QSA(p,v) _mm_storeu_ps((float*)(void*)(p),v)
#define QSAI(p,v) _mm_storeu_si128((__m128i*)(void*)(p),v)
#endif
typedef uint32_t __attribute__((may_alias,aligned(1))) tnq_u32;
typedef uint16_t __attribute__((may_alias,aligned(1))) tnq_u16;
#define TNQ_INL static __inline __attribute__((always_inline))
/* 8 bytes into the low or the high half of a register, and out of them */
#define QLL(p) _mm_castsi128_ps(_mm_loadl_epi64((const __m128i*)(const void*)(p)))
#define QLH(v,p) _mm_loadh_pi(v,(const __m64*)(const void*)(p))
#define QSL(p,v) _mm_storel_pi((__m64*)(void*)(p),v)
#define QSH(p,v) _mm_storeh_pi((__m64*)(void*)(p),v)
/* ((x a + y b) + z c) + d for column c of the folded matrix */
#define TNQ_XF(f,x,y,z,c) _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x,QA((f)->m[c])),_mm_mul_ps(y,QA((f)->m[4+(c)]))),_mm_mul_ps(z,QA((f)->m[8+(c)]))),QA((f)->m[12+(c)]))
/* 1/w: the estimate, r0 (2 - w r0), then r + r (1 - w r) */
TNQ_INL __m128 tnq_rcp(__m128 w,__m128 one,__m128 two) {
 const __m128 r0=_mm_rcp_ps(w),r1=_mm_mul_ps(r0,_mm_sub_ps(two,_mm_mul_ps(w,r0)));
 return _mm_add_ps(r1,_mm_mul_ps(r1,_mm_sub_ps(one,_mm_mul_ps(w,r1))));
}
/* four vertices' three floats at p, ss bytes apart, as lanes x y z: x y and y z read as two 8-byte pairs each (.880, R10-91: nothing past z
 * is read; a vertex buffer ending on a page boundary faulted under the callback lock with z's pair at p+8) */
#define TNQ_IN3(p,ss,x,y,z) {const uint8_t *p0_=(p),*p1_=p0_+(ss),*p2_=p1_+(ss),*p3_=p2_+(ss); \
 const __m128 a_=QLH(QLL(p0_),p1_),b_=QLH(QLL(p2_),p3_),c_=QLH(QLL(p0_+4),p1_+4),e_=QLH(QLL(p2_+4),p3_+4); \
 x=_mm_shuffle_ps(a_,b_,0x88);y=_mm_shuffle_ps(a_,b_,0xDD);z=_mm_shuffle_ps(c_,e_,0xDD);}
/* a pair register's words not inside (qlo, qlim: all ones in the lane) */
#define TNQ_OUT(f,t,k) _mm_cmpgt_epi32(_mm_sub_epi32(_mm_castps_si128(t),QAI((f)->qlo[k])),QAI((f)->qlim[k]))

/* a range's positions: qn vertices (a multiple of four) of qsstride bytes from qsrc, their records' first four words (window x y z,
 * 1/w) at qdst, qdstride apart. qacc gathers, as eight 16-bit words (x y x y, z 1/w z 1/w), whether a word was not inside (the
 * viewport, the depth range, 1/w above 0 and finite: a word that is no number or below 0 is not inside, by its bits). */
/* (The board's copy of tnq_pos is ordered by hand for the C7, POSQ in tools/tnl_asm.py: these operations in this association;
 * tests/test_tnq_asm.c compares every word.) */
static void tnq_pos(tnk_frame *f) {
 const uint8_t *s=f->qsrc;uint8_t *d=f->qdst;const uint32_t ss=f->qsstride,ds=f->qdstride;uint32_t n=f->qn;
 const __m128 one=QA(f->kone),two=QA(f->qtwo);__m128i acc=QAI(f->qacc);
 for(;n;n-=4,s+=4*ss,d+=4*ds){
  __m128 x,y,z,X,Y,Z,W,r;
  _mm_prefetch((const char*)(s+8*ss),_MM_HINT_T0);_mm_prefetch((const char*)(s+10*ss),_MM_HINT_T0); /* (.681: the application's buffer is read cold; two groups ahead) */
  TNQ_IN3(s,ss,x,y,z)
  W=TNQ_XF(f,x,y,z,3);r=tnq_rcp(W,one,two);
  X=TNQ_XF(f,x,y,z,0);Y=TNQ_XF(f,x,y,z,1);Z=TNQ_XF(f,x,y,z,2);
  X=_mm_add_ps(_mm_mul_ps(X,r),QA(f->vp[0]));Y=_mm_add_ps(_mm_mul_ps(Y,r),QA(f->vp[2]));Z=_mm_add_ps(_mm_mul_ps(Z,r),QA(f->vp[4]));
  {const __m128 t0=_mm_unpacklo_ps(X,Y),t1=_mm_unpacklo_ps(Z,r),t2=_mm_unpackhi_ps(X,Y),t3=_mm_unpackhi_ps(Z,r); /* x0 y0 x1 y1, z0 w0 z1 w1, ... */
   QSL(d,t0);QSL(d+8,t1);QSH(d+ds,t0);QSH(d+ds+8,t1);QSL(d+2*ds,t2);QSL(d+2*ds+8,t3);QSH(d+3*ds,t2);QSH(d+3*ds+8,t3);
   acc=_mm_or_si128(acc,_mm_packs_epi32(_mm_or_si128(TNQ_OUT(f,t0,0),TNQ_OUT(f,t2,0)),_mm_or_si128(TNQ_OUT(f,t1,1),TNQ_OUT(f,t3,1))));}
 }
 QSAI(f->qacc,acc);
}
/* the smallest and largest window x and y of qn records (a multiple of four) at qdst into qmn and qmx (x y x y lanes; the caller
 * starts them); qacc: all ones in a lane with an x or y that is no number or infinite (such a word is left out of the bounds). For a
 * range tnq_pos found in front of the eye and in the depth range but not wholly in the viewport. */
static void tnq_bbxy(tnk_frame *f) {
 const uint8_t *rec=f->qdst;const uint32_t rst=f->qdstride;uint32_t n=f->qn;
 __m128 lo=QA(f->qmn),hi=QA(f->qmx);__m128i bad=_mm_castps_si128(_mm_xor_ps(lo,lo));const __m128i inf=QAI(f->kinf);
 for(;n>=2;n-=2,rec+=2*rst){const __m128 v=QLH(QLL(rec),rec+rst); /* .843 (6a): n >= 2, an odd count stops at its end */
  bad=_mm_or_si128(bad,_mm_cmpeq_epi32(_mm_and_si128(_mm_castps_si128(v),inf),inf));
  lo=_mm_min_ps(v,lo);hi=_mm_max_ps(v,hi);} /* (minps and maxps give their second operand for a NaN: the bounds so far) */
 QSA(f->qmn,lo);QSA(f->qmx,hi);QSAI(f->qacc,bad);
}
/* by record (qn of them, a multiple of four, at qdst): the viewport's sides it lies beyond, 1 x < left, 2 y < top, 4 x > right,
 * 8 y > bottom, a byte each at qvc (two bytes past the last are written too); qacc: the codes ORed. For a range wholly in front of
 * the eye (every 1/w above 0), so the window position decides. No movmskps (7 cycles on the C7): the bytes are packed. */
static void tnq_vc(tnk_frame *f) {
 const uint8_t *rec=f->qdst;const uint32_t rst=f->qdstride;uint8_t *vc=f->qvc;uint32_t n=f->qn;
 const __m128 l=QA(f->qvlo),h=QA(f->qvhi);const __m128i k1=QAI(f->qk12),k2=QAI(f->qk48);__m128i any=_mm_castps_si128(_mm_xor_ps(l,l));
 for(;n>=2;n-=2,rec+=2*rst,vc+=2){const __m128 v=QLH(QLL(rec),rec+rst); /* .843 (6a) */
  __m128i c=_mm_or_si128(_mm_and_si128(_mm_castps_si128(_mm_cmplt_ps(v,l)),k1),_mm_and_si128(_mm_castps_si128(_mm_cmplt_ps(h,v)),k2));
  c=_mm_or_si128(c,_mm_srli_epi64(c,32)); /* lanes 0 and 2: the two records' codes */
  any=_mm_or_si128(any,c);
  c=_mm_shuffle_epi32(c,0x08);c=_mm_packs_epi32(c,c);c=_mm_packus_epi16(c,c);
  *(tnq_u32*)(void*)vc=(uint32_t)_mm_cvtsi128_si32(c);}
 QSAI(f->qacc,any);
}
/* staged places first .. first+n-1 (first and n multiples of four) from lanes sx sy sz: X Y Z W into cx cy cz cw (the clipper's), the
 * codes, the records' position words. The codes: 1 Z < 0 or W <= 0, 2 Z > zk W, 8 X < -gxw W, 16 X > gxw W, 32 Y < -gyw W,
 * 64 Y > gyw W; 7F a position that is no number. 1/w is 0 where W <= 0; a depth is held to the range's end (1/w's last bit can
 * put a vertex on the far plane a step past it). The record's 1/w is the reciprocal times qws. With vc set, vacc gathers whether a
 * lane lies past a side of the viewport (tnq_vcodes then makes the codes). */
/* the viewport's codes for places first .. first+n-1 (multiples of four) from the clip arrays: 1 X < -vxa W, 2 X > vxa W, 4 Y < -vya W,
 * 8 Y > vya W. Each is a plane through the eye, so three corners beyond the same one put the triangle beyond it whatever their w; a
 * position that is no number gets no code. Run only for a draw tnq_gpos found past a side (vacc). */
/* .881 (CRITIQUE_R12_880 S74, live A/B S74): tnq_gpos and tnq_vcodes with the frame's pointers, counts and the stride in locals that
 * alias nothing (TNQ_R: restrict), and the side flags gathered in a register: the stores through the clip and record arrays no longer
 * make the compiler load the frame's pointers and constants again every four vertices. The same operations in the same order. */
#if defined(__GNUC__)
#define TNQ_R __restrict
#else
#define TNQ_R
#endif
/* .883 (T882AB): S74 hard-coded (tnq_gpos, tnq_vcodes and tnq_attr deleted: the 2 forms the only ones); S73 (the pack held: tnq_litp, tnq_lit4p
 * kept, tnq_lit / tnq_lit4 deleted), S79 (tnq_cull2 kept, tnq_cull deleted); S55 (tnq_cullc), S56 (tnq_lit1 / tnq_lit1p), S62 (tnq_packv2)
 * and S78 (tnq_pos2) dumped */
static void tnq_gpos2(tnk_frame *f) {
 uint32_t i;const uint32_t n=f->n,first=f->first,ds=f->stride;const int vcs=f->vc!=0;
 const float *TNQ_R sx=f->sx;const float *TNQ_R sy=f->sy;const float *TNQ_R sz=f->sz;
 float *TNQ_R cx=f->cx;float *TNQ_R cy=f->cy;float *TNQ_R cz=f->cz;float *TNQ_R cw=f->cw;uint8_t *TNQ_R cc=f->cc;uint8_t *TNQ_R rec=f->rec;
 const tnk_frame *F=f; /* (the stores go through the restrict pointers above: the frame's constants are not reloaded for them) */
 const __m128 zero=QA(F->vp[6]),one=QA(F->kone),two=QA(F->qtwo);const __m128i inf=QAI(F->kinf);__m128 vacc=QA(F->vacc);
 for(i=0;i<n;i+=4){
  const uint32_t o=first+i;const __m128 x=QA(sx+i),y=QA(sy+i),z=QA(sz+i);__m128 X,Y,Z,W,r,rs,px,py,pz;__m128i c,t;
  W=TNQ_XF(F,x,y,z,3);r=_mm_and_ps(tnq_rcp(W,one,two),_mm_cmpgt_ps(W,zero));
  X=TNQ_XF(F,x,y,z,0);Y=TNQ_XF(F,x,y,z,1);Z=TNQ_XF(F,x,y,z,2);
  QSA(cx+o,X);QSA(cy+o,Y);QSA(cz+o,Z);QSA(cw+o,W);
  rs=_mm_mul_ps(r,QA(F->qws));
  {const __m128 gw=_mm_mul_ps(W,QA(F->qg[0])),gh=_mm_mul_ps(W,QA(F->qg[1])),fz=_mm_mul_ps(W,QA(F->qg[2]));
   c=_mm_and_si128(_mm_castps_si128(_mm_or_ps(_mm_cmplt_ps(Z,zero),_mm_cmple_ps(W,zero))),QAI(F->kb[0]));
   c=_mm_or_si128(c,_mm_and_si128(_mm_castps_si128(_mm_cmpgt_ps(Z,fz)),QAI(F->kb[1])));
   c=_mm_or_si128(c,_mm_and_si128(_mm_castps_si128(_mm_cmplt_ps(X,_mm_sub_ps(zero,gw))),QAI(F->kb[2])));
   c=_mm_or_si128(c,_mm_and_si128(_mm_castps_si128(_mm_cmpgt_ps(X,gw)),QAI(F->kb[3])));
   c=_mm_or_si128(c,_mm_and_si128(_mm_castps_si128(_mm_cmplt_ps(Y,_mm_sub_ps(zero,gh))),QAI(F->kb[4])));
   c=_mm_or_si128(c,_mm_and_si128(_mm_castps_si128(_mm_cmpgt_ps(Y,gh)),QAI(F->kb[5])));}
  t=_mm_cmpeq_epi32(_mm_and_si128(_mm_castps_si128(X),inf),inf);t=_mm_or_si128(t,_mm_cmpeq_epi32(_mm_and_si128(_mm_castps_si128(Y),inf),inf));
  t=_mm_or_si128(t,_mm_cmpeq_epi32(_mm_and_si128(_mm_castps_si128(Z),inf),inf));t=_mm_or_si128(t,_mm_cmpeq_epi32(_mm_and_si128(_mm_castps_si128(W),inf),inf));
  t=_mm_or_si128(t,_mm_cmpeq_epi32(_mm_and_si128(_mm_castps_si128(rs),inf),inf));
  t=_mm_or_si128(t,_mm_castps_si128(_mm_and_ps(_mm_cmpgt_ps(W,zero),_mm_cmple_ps(rs,zero)))); /* .900A (CRITIQUE_R17D R10-411): W > 0 whose 1/w underflowed (W of 2^126 or more, or a small qws): rhw 0 would reach the VxD, which drops the context: marked as an Inf is */
  c=_mm_or_si128(_mm_andnot_si128(t,c),_mm_and_si128(t,QAI(F->k7f)));
  c=_mm_packus_epi16(_mm_packs_epi32(c,c),c);
  *(tnq_u32*)(cc+o)=(uint32_t)_mm_cvtsi128_si32(c);
  if(vcs){const __m128 sm=QA(F->ksign);
   vacc=_mm_or_ps(vacc,_mm_or_ps(_mm_cmplt_ps(_mm_mul_ps(W,QA(F->qv[0])),_mm_andnot_ps(sm,X)),_mm_cmplt_ps(_mm_mul_ps(W,QA(F->qv[1])),_mm_andnot_ps(sm,Y))));}
  px=_mm_add_ps(_mm_mul_ps(X,r),QA(F->vp[0]));py=_mm_add_ps(_mm_mul_ps(Y,r),QA(F->vp[2]));
  pz=_mm_min_ps(_mm_add_ps(_mm_mul_ps(Z,r),QA(F->vp[4])),QA(F->qg[3]));
  {const __m128 t0=_mm_unpacklo_ps(px,py),t1=_mm_unpacklo_ps(pz,rs),t2=_mm_unpackhi_ps(px,py),t3=_mm_unpackhi_ps(pz,rs);uint8_t *d=rec+(size_t)o*ds;
   QSL(d,t0);QSL(d+8,t1);QSH(d+ds,t0);QSH(d+ds+8,t1);QSL(d+2*ds,t2);QSL(d+2*ds+8,t3);QSH(d+3*ds,t2);QSH(d+3*ds+8,t3);}
 }
 if(vcs)QSA(f->vacc,vacc);
}
static void tnq_vcodes2(tnk_frame *f) {
 uint32_t i;const uint32_t n=f->n,first=f->first;const float *TNQ_R cx=f->cx;const float *TNQ_R cy=f->cy;const float *TNQ_R cw=f->cw;uint8_t *TNQ_R vc=f->vc;
 const __m128 zero=QA(f->vp[6]),ax=QA(f->qv[0]),ay=QA(f->qv[1]);const __m128i k0=QAI(f->kvc[0]),k1=QAI(f->kvc[1]),k2=QAI(f->kvc[2]),k3=QAI(f->kvc[3]);
 for(i=0;i<n;i+=4){
  const uint32_t o=first+i;const __m128 X=QA(cx+o),Y=QA(cy+o),W=QA(cw+o),hx=_mm_mul_ps(W,ax),hy=_mm_mul_ps(W,ay);__m128i v;
  v=_mm_and_si128(_mm_castps_si128(_mm_cmplt_ps(X,_mm_sub_ps(zero,hx))),k0);
  v=_mm_or_si128(v,_mm_and_si128(_mm_castps_si128(_mm_cmplt_ps(hx,X)),k1));
  v=_mm_or_si128(v,_mm_and_si128(_mm_castps_si128(_mm_cmplt_ps(Y,_mm_sub_ps(zero,hy))),k2));
  v=_mm_or_si128(v,_mm_and_si128(_mm_castps_si128(_mm_cmplt_ps(hy,Y)),k3));
  v=_mm_packus_epi16(_mm_packs_epi32(v,v),v);
  *(tnq_u32*)(vc+o)=(uint32_t)_mm_cvtsi128_si32(v);
 }
}
/* the lanes' diffuse words for mesh-space normals nx ny nz: the colour without the lights and, for each of qnl directional lights,
 * max(N.L', 0) times its colour, all in units of a colour byte (the set-up multiplied by 255). With qnnorm the normals are made unit
 * length: 1/|N| as the reciprocal square root estimate and two Newton steps, y = r0 (1.5 - h r0 r0) with h half of N.N, then
 * y + y (0.5 - h y y): within about a unit in the last place, and 1 for a normal of length 1 (.541-.765: sqrtps and divps, 74 and
 * 72 cycles a group of four on the C7; rsqrtps 22 and ten operations of 2). A normal of length 0 gives no number, which max turns
 * into 0: no light, as before. With qvcol the vertex's diffuse word is the
 * material: its bytes times (qv0 + the lights' sum), plus qbase, and its alpha kept. A sum that is no number packs to 0. */
/* .881 (CRITIQUE_R12_880 S73): an empty asm that holds a value in its register, so clang lowers each shuffle as written (it merged the
 * pack's pshufd / punpck steps with the stores after them into eleven instructions); nothing on a compiler without it */
#if defined(__GNUC__)
#define TNQ_BAR(v) __asm__("" : "+x"(v))
#else
#define TNQ_BAR(v)
#endif
TNQ_INL __m128i tnq_lit_core(const tnk_frame *f,__m128 nx,__m128 ny,__m128 nz,__m128i dc,const int nn,const int vcol,const int l1,const int pk) { /* .881 (S73): pk, the pack held step by step */ /* .880 (S56): l1, one light (a constant: the light loop unrolled, qnl not read) */ /* (nn and vcol constants at each call: a loop for each case, nothing chosen inside it; a product by 1 chosen at run time would also be a constant in memory) */
 const __m128 zero=QA(f->vp[6]);const uint32_t nl=l1?1U:f->qnl;uint32_t k;
 __m128 cb,cg,cr;__m128i ai;
 if(vcol){cb=QA(f->qv0[0]);cg=QA(f->qv0[1]);cr=QA(f->qv0[2]);}else{cb=QA(f->qbase[0]);cg=QA(f->qbase[1]);cr=QA(f->qbase[2]);}
 if(nl){
  __m128 rs=zero;
  if(nn){__m128 d=_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,nx),_mm_mul_ps(ny,ny)),_mm_mul_ps(nz,nz));
   {const __m128 sm=_mm_cmplt_ps(d,QA(f->qnlo)),bg=_mm_cmpgt_ps(d,QA(f->qnhi)),ex=_mm_or_ps(sm,bg); /* .871 (R9-27): a tiny or huge normal scaled by a power of two first (one compare and branch a group; almost never taken) */
    if(_mm_movemask_ps(ex)){const __m128 s=_mm_or_ps(_mm_or_ps(_mm_and_ps(sm,QA(f->qnup)),_mm_and_ps(bg,QA(f->qndn))),_mm_andnot_ps(ex,QA(f->kone)));
     nx=_mm_mul_ps(nx,s);ny=_mm_mul_ps(ny,s);nz=_mm_mul_ps(nz,s);d=_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,nx),_mm_mul_ps(ny,ny)),_mm_mul_ps(nz,nz));}}
   {const __m128 r0=_mm_rsqrt_ps(d),half=QA(f->khalf),h=_mm_mul_ps(d,half);
   const __m128 y=_mm_mul_ps(r0,_mm_sub_ps(QA(f->q15),_mm_mul_ps(_mm_mul_ps(h,r0),r0)));
   rs=_mm_add_ps(y,_mm_mul_ps(y,_mm_sub_ps(half,_mm_mul_ps(_mm_mul_ps(h,y),y))));}}
  for(k=0;k<nl;k++){
   __m128 t=_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,QA(f->ql[k][0])),_mm_mul_ps(ny,QA(f->ql[k][1]))),_mm_mul_ps(nz,QA(f->ql[k][2])));
   if(nn)t=_mm_mul_ps(t,rs);
   t=_mm_max_ps(t,zero);
   cb=_mm_add_ps(cb,_mm_mul_ps(t,QA(f->qc[k][0])));cg=_mm_add_ps(cg,_mm_mul_ps(t,QA(f->qc[k][1])));cr=_mm_add_ps(cr,_mm_mul_ps(t,QA(f->qc[k][2])));}
 }
 if(vcol){const __m128i ff=QAI(f->kff);
  cb=_mm_add_ps(QA(f->qbase[0]),_mm_mul_ps(_mm_cvtepi32_ps(_mm_and_si128(dc,ff)),cb));
  cg=_mm_add_ps(QA(f->qbase[1]),_mm_mul_ps(_mm_cvtepi32_ps(_mm_and_si128(_mm_srli_epi32(dc,8),ff)),cg));
  cr=_mm_add_ps(QA(f->qbase[2]),_mm_mul_ps(_mm_cvtepi32_ps(_mm_and_si128(_mm_srli_epi32(dc,16),ff)),cr));
  ai=_mm_srli_epi32(dc,24);}
 else ai=QAI(f->qalpha);
 {__m128i p;{const __m128 m255=QA(f->k255);cb=_mm_min_ps(m255,cb);cg=_mm_min_ps(m255,cg);cr=_mm_min_ps(m255,cr);} /* .830 (k): as above; .880 (R10-90): the bound first (MINPS gives its second operand for a NaN: a sum that is no number goes on, converts to 80000000h and packs to 0, not 255) */
  p=_mm_packus_epi16(_mm_packs_epi32(_mm_cvtps_epi32(cb),_mm_cvtps_epi32(cr)),_mm_packs_epi32(_mm_cvtps_epi32(cg),ai)); /* b b b b r r r r g g g g a a a a */
  if(pk)TNQ_BAR(p);
  p=_mm_unpacklo_epi8(p,_mm_unpackhi_epi64(p,p)); /* b g b g b g b g r a r a r a r a */
  if(pk)TNQ_BAR(p);
  p=_mm_unpacklo_epi16(p,_mm_unpackhi_epi64(p,p)); /* b g r a a lane */
  if(pk)TNQ_BAR(p);
  return p;}
}
/* a range's diffuse and specular words: qn vertices (a multiple of four) from qsrc, the normal at qinorm (read as tnq_pos reads a
 * position) and with qvcol the diffuse word at qidif; words 4 and 5 of each record at qdst (the specular word is qspec: no fog,
 * no specular lighting). With qmark, a group of four none of whose vertices a kept triangle uses is passed over. */
#define TNQ_LIT_LOOP(NN_,VC_,L1_,PK_) for(i=0;i<n;i+=4,s+=4*ss,d+=4*ds){ \
  __m128 nx=_mm_setzero_ps(),ny=nx,nz=nx;__m128i dc=_mm_setzero_si128(),w; \
  _mm_prefetch((const char*)(s+8*ss),_MM_HINT_T0);_mm_prefetch((const char*)(s+10*ss),_MM_HINT_T0); \
  if(nd&&!*(const tnq_u32*)(const void*)(nd+i))continue; \
  if(nl)TNQ_IN3(s+no,ss,nx,ny,nz) \
  if(VC_)dc=_mm_unpacklo_epi64(_mm_unpacklo_epi32(_mm_cvtsi32_si128((int)*(const tnq_u32*)(s+co)),_mm_cvtsi32_si128((int)*(const tnq_u32*)(s+ss+co))), \
   _mm_unpacklo_epi32(_mm_cvtsi32_si128((int)*(const tnq_u32*)(s+2*ss+co)),_mm_cvtsi32_si128((int)*(const tnq_u32*)(s+3*ss+co)))); \
  w=tnq_lit_core(f,nx,ny,nz,dc,NN_,VC_,L1_,PK_); \
  {const __m128 lo=_mm_castsi128_ps(_mm_unpacklo_epi32(w,sp)),hi=_mm_castsi128_ps(_mm_unpackhi_epi32(w,sp)); \
   QSL(d+16,lo);QSH(d+ds+16,lo);QSL(d+2*ds+16,hi);QSH(d+3*ds+16,hi);}}
#define TNQ_LIT_BODY(NL_,L1_,PK) { \
 const uint8_t *s=f->qsrc,*nd=f->qmark;uint8_t *d=f->qdst;const uint32_t ss=f->qsstride,ds=f->qdstride,no=f->qinorm,co=f->qidif,nl=(NL_),n=f->qn;uint32_t i; \
 const __m128i sp=QAI(f->qspec); \
 if(f->qvcol){if(f->qnnorm)TNQ_LIT_LOOP(1,1,L1_,PK)else TNQ_LIT_LOOP(0,1,L1_,PK)} \
 else{if(f->qnnorm)TNQ_LIT_LOOP(1,0,L1_,PK)else TNQ_LIT_LOOP(0,0,L1_,PK)}}
/* .880 (CRITIQUE_R12_878 S56, live A/B S56): tnq_lit for one light (qnl 1): the same operations in the same order, the light loop gone */
/* .881 (CRITIQUE_R12_880 S73, live A/B S73): both with the pack held step by step (TNQ_BAR): the same words */
static void tnq_litp(tnk_frame *f) TNQ_LIT_BODY(f->qnl,0,1)
#undef TNQ_LIT_BODY
#undef TNQ_LIT_LOOP
/* the same for four gathered lanes (gnx gny gnz, gdc): od. The staged path's, so a vertex has the same word whichever path lit it. */
#define TNQ_LIT4_BODY(PK) { \
 const __m128 nx=QA(f->gnx),ny=QA(f->gny),nz=QA(f->gnz);const __m128i dc=QAI(f->gdc); \
 if(f->qvcol){if(f->qnnorm)QSAI(f->od,tnq_lit_core(f,nx,ny,nz,dc,1,1,0,PK));else QSAI(f->od,tnq_lit_core(f,nx,ny,nz,dc,0,1,0,PK));} \
 else{if(f->qnnorm)QSAI(f->od,tnq_lit_core(f,nx,ny,nz,dc,1,0,0,PK));else QSAI(f->od,tnq_lit_core(f,nx,ny,nz,dc,0,0,0,PK));}}
static void tnq_lit4p(tnk_frame *f) TNQ_LIT4_BODY(1) /* .881 (S73) */
#undef TNQ_LIT4_BODY
/* a range's words copied from the vertices: the diffuse word (qadm: 1 from the vertex at qado, 2 the constant qadc, 0 left as the
 * lighting wrote it), the specular word (qasm: 1 qasc, 2 the vertex's colour with alpha FF, 3 the vertex's whole word, 0 left), and
 * qans coordinate sets (u and v from qato, v only with qatv; a set the vertex lacks 0 0; a coordinate that is no number 0: the VxD
 * refuses those). Any count of vertices (qn); with qmark, only the vertices a kept triangle uses. The two common shapes (one or two
 * sets read whole) have loops of their own. */
#define TNQ_UV(src_,r_,w_) {uint32_t u_=*(const tnq_u32*)(src_),v_=*(const tnq_u32*)((src_)+4);if((u_&0x7F800000UL)==0x7F800000UL)u_=0;if((v_&0x7F800000UL)==0x7F800000UL)v_=0;(r_)[w_]=u_;(r_)[(w_)+1]=v_;}
/* .892 (CRITIQUE_R16B_890 S148; .896 fixed on, T893 a win on all three boards, .881's tnq_attr2 deleted): tnq_attr2 (.881, S75: the one- and two-set loops masking coordinates that are no number in SSE2) with the mark test (nd) chosen once, outside each vertex loop (tnq_pack's way):
 * the same words in the same order */
static void tnq_attr3(tnk_frame *f) {
 const uint8_t *s=f->qsrc,*nd=f->qmark;uint8_t *d=f->qdst;const uint32_t ss=f->qsstride,ds=f->qdstride,dm=f->qadm,sm=f->qasm,ns=f->qans,n=f->qn;uint32_t i;
 const uint32_t dco=f->qado,dcc=f->qadc,scc=f->qasc,t0=f->qato[0],t1=f->qato[1];
 const int one=ns==1&&t0!=0xFFFFFFFFUL&&f->qatv[0]&&f->qatd[0]==6,two=ns==2&&t0!=0xFFFFFFFFUL&&t1!=0xFFFFFFFFUL&&f->qatv[0]&&f->qatv[1]&&f->qatd[0]==6&&f->qatd[1]==8;
 const __m128i inf=QAI(f->kinf);
 if(!((one||two)&&sm<2)){uint32_t k; /* tnq_attr's general loop (a kernel of its own: no call into another) */
#define TNQ_AG3(T_) for(i=0;i<n;i++,s+=ss,d+=ds){tnq_u32 *r=(tnq_u32*)(void*)d;T_ \
   if(dm==1)r[4]=*(const tnq_u32*)(s+dco);else if(dm==2)r[4]=dcc; \
   if(sm==1)r[5]=scc;else if(sm==2)r[5]=(*(const tnq_u32*)(s+f->qaso)&0x00FFFFFFUL)|0xFF000000UL;else if(sm==3)r[5]=*(const tnq_u32*)(s+f->qaso); \
   for(k=0;k<ns;k++){uint32_t u=0,v=0;const uint32_t to=f->qato[k]; \
    if(to!=0xFFFFFFFFUL){u=*(const tnq_u32*)(s+to);if(f->qatv[k])v=*(const tnq_u32*)(s+to+4);} \
    if((u&0x7F800000UL)==0x7F800000UL)u=0;if((v&0x7F800000UL)==0x7F800000UL)v=0; \
    r[f->qatd[k]]=u;r[f->qatd[k]+1]=v;} \
   }
  if(nd){TNQ_AG3(if(!nd[i])continue;)}else{TNQ_AG3()}
#undef TNQ_AG3
  return;}
#define TNQ_UV1(r_) {__m128i t_=_mm_castps_si128(QLL(s+t0));t_=_mm_andnot_si128(_mm_cmpeq_epi32(_mm_and_si128(t_,inf),inf),t_);QSL((uint8_t*)(void*)(r_)+24,_mm_castsi128_ps(t_));}
#define TNQ_UV2(r_) {__m128i t_=_mm_castps_si128(QLH(QLL(s+t0),s+t1));t_=_mm_andnot_si128(_mm_cmpeq_epi32(_mm_and_si128(t_,inf),inf),t_);QSL((uint8_t*)(void*)(r_)+24,_mm_castsi128_ps(t_));QSH((uint8_t*)(void*)(r_)+32,_mm_castsi128_ps(t_));}
#define TNQ_AL(D_,S_,T_) {if(nd){for(i=0;i<n;i++,s+=ss,d+=ds){tnq_u32 *r=(tnq_u32*)(void*)d;if(!nd[i])continue;D_ S_ T_}}else{for(i=0;i<n;i++,s+=ss,d+=ds){tnq_u32 *r=(tnq_u32*)(void*)d;D_ S_ T_}}}
#define TNQ_AS(D_) {if(sm){if(two)TNQ_AL(D_,r[5]=scc;,TNQ_UV2(r))else TNQ_AL(D_,r[5]=scc;,TNQ_UV1(r))}else{if(two)TNQ_AL(D_,,TNQ_UV2(r))else TNQ_AL(D_,,TNQ_UV1(r))}}
 if(dm==1)TNQ_AS(r[4]=*(const tnq_u32*)(s+dco);)
 else if(dm==2)TNQ_AS(r[4]=dcc;)
 else TNQ_AS()
#undef TNQ_AS
#undef TNQ_AL
#undef TNQ_UV2
#undef TNQ_UV1
}
#undef TNQ_UV
/* the triangles kept of qtn index triples (uint16 a b c, qtist bytes apart, at qtidx): written back to back at qtout (which may be
 * qtidx: a kept triple never lands past its source), each kept triangle's corners marked in qtnd. Dropped: with qtvc, a triangle whose
 * three viewport codes share a bit (wholly beyond one side); with qtcm, by the area of the records' window positions,
 * (x1 - x0) (y2 - y0) - (y1 - y0) (x2 - x0) in doubles (the differences and products of floats are exact there, so the sign and a zero
 * are exact): zero always, above zero with qtcm 2, below with qtcm 3; an area that is no number is kept (vx_area_cull's answers).
 * qtrec, qtvc and qtnd are the record, code and mark of index value 0. No branch on a triangle's answer: the triple is written every
 * time and the output moves on by three or by nothing, and a dropped triangle's marks go to qttrash (as large as the marks; a
 * read-modify-write of a byte in memory takes 5.5 cycles on the C7, a store 1). qtkept: the count. */
#define TNQ_XY(i_,RS_) _mm_cvtps_pd(QLL(rec+(size_t)(i_)*(RS_)))
#define TNQ_CULL(RS_) for(;n;n--,q+=ist){ \
  const uint32_t a=*(const tnq_u16*)q,b=*(const tnq_u16*)(q+2),c=*(const tnq_u16*)(q+4);uint32_t keep=1;uint8_t *m; \
  if(vc)keep=(vc[a]&vc[b]&vc[c])==0; \
  if(cm){const __m128d p0=TNQ_XY(a,RS_),d1=_mm_sub_pd(TNQ_XY(b,RS_),p0),d2=_mm_sub_pd(TNQ_XY(c,RS_),p0); \
   const __m128d pr=_mm_mul_pd(d1,_mm_shuffle_pd(d2,d2,1)); /* (x1 - x0) (y2 - y0), (y1 - y0) (x2 - x0) */ \
   keep&=~(uint32_t)_mm_movemask_pd(_mm_cmple_sd(_mm_setzero_pd(),_mm_xor_pd(_mm_sub_sd(pr,_mm_unpackhi_pd(pr,pr)),flip)));} /* 0 <= area (its sign turned for qtcm 3): culled; no number: kept */ \
  *(tnq_u32*)(void*)o=a|(b<<16);o[2]=(uint16_t)c; \
  m=keep?nd:tr;m[a]=1;m[b]=1;m[c]=1; \
  o+=keep*3;}
/* .880 (CRITIQUE_R12_878 S55, live A/B S55): tnq_cull without viewport codes (qtvc 0) and with the area test (qtcm 2 or 3), the case of
 * every range draw culled before lighting that tnq_vc did not code: neither test chosen in the loop. The same triangles, words and marks. */
/* .882 (CRITIQUE_R12_880B S79, live A/B S79): tnq_cull with the area worked out only for a triangle its clip codes keep (a branch on the
 * codes' answer; the area's doubles skipped for the rejected). The same triangles, words and marks. */
#define TNQ_CULL2(RS_) for(;n;n--,q+=ist){ \
  const uint32_t a=*(const tnq_u16*)q,b=*(const tnq_u16*)(q+2),c=*(const tnq_u16*)(q+4);uint32_t keep=1;uint8_t *m; \
  if(vc)keep=(vc[a]&vc[b]&vc[c])==0; \
  if(cm&&keep){const __m128d p0=TNQ_XY(a,RS_),d1=_mm_sub_pd(TNQ_XY(b,RS_),p0),d2=_mm_sub_pd(TNQ_XY(c,RS_),p0); \
   const __m128d pr=_mm_mul_pd(d1,_mm_shuffle_pd(d2,d2,1)); \
   keep&=~(uint32_t)_mm_movemask_pd(_mm_cmple_sd(_mm_setzero_pd(),_mm_xor_pd(_mm_sub_sd(pr,_mm_unpackhi_pd(pr,pr)),flip)));} \
  *(tnq_u32*)(void*)o=a|(b<<16);o[2]=(uint16_t)c; \
  m=keep?nd:tr;m[a]=1;m[b]=1;m[c]=1; \
  o+=keep*3;}
#undef TNQ_CULL2
/* .892 (CRITIQUE_R16B_890 S148; .896 fixed on, T893 a win on all three boards, .886's tnq_cull3 deleted): tnq_cull3 (.886, S108: tnq_cull2
 * with the clip-code test and the area test's cm chosen once, a loop for each) with the area's keep bit taken once from the compare's low lane (clang made a
 * movmskpd and a second chain from the same mask for the store and the marks). The same triangles, words and marks. */
#define TNQ_CULL4(RS_,VC_,CM_) for(;n;n--,q+=ist){ \
  const uint32_t a=*(const tnq_u16*)q,b=*(const tnq_u16*)(q+2),c=*(const tnq_u16*)(q+4);uint32_t keep=1;uint8_t *m; \
  if(VC_)keep=(vc[a]&vc[b]&vc[c])==0; \
  if((CM_)&&keep){const __m128d p0=TNQ_XY(a,RS_),d1=_mm_sub_pd(TNQ_XY(b,RS_),p0),d2=_mm_sub_pd(TNQ_XY(c,RS_),p0); \
   const __m128d pr=_mm_mul_pd(d1,_mm_shuffle_pd(d2,d2,1)); \
   const __m128d cmp=_mm_cmple_sd(_mm_setzero_pd(),_mm_xor_pd(_mm_sub_sd(pr,_mm_unpackhi_pd(pr,pr)),flip)); \
   keep=~(uint32_t)_mm_cvtsi128_si32(_mm_castpd_si128(cmp))&1U;} \
  *(tnq_u32*)(void*)o=a|(b<<16);o[2]=(uint16_t)c; \
  m=keep?nd:tr;m[a]=1;m[b]=1;m[c]=1; \
  o+=keep*3;}
#define TNQ_CULL4R(RS_) if(vc){if(cm)TNQ_CULL4(RS_,1,1)else TNQ_CULL4(RS_,1,0)}else{if(cm)TNQ_CULL4(RS_,0,1)else TNQ_CULL4(RS_,0,0)}
/* (.900C's S205 / S207 build of tnq_cull4, TNQ_CULL4B: deleted at .900H, T900G slower on 12 loads, -0.04 to -0.82%) */
static void tnq_cull4(tnk_frame *f) {
 const uint8_t *q=f->qtidx,*rec=f->qtrec,*vc=f->qtvc;uint8_t *nd=f->qtnd,*tr=f->qttrash;tnq_u16 *o=(tnq_u16*)(void*)f->qtout;const tnq_u16 *o0=o;
 const uint32_t ist=f->qtist,rst=f->qtrst,cm=f->qtcm;uint32_t n=f->qtn;
 const __m128d flip=_mm_castsi128_pd(_mm_slli_epi64(_mm_cvtsi32_si128(cm==3),63));
 if(rst==32){TNQ_CULL4R(32)}else if(rst==40){TNQ_CULL4R(40)}else{TNQ_CULL4R(rst)}
 f->qtkept=(uint32_t)(o-o0)/3U;
}
#undef TNQ_CULL4R
#undef TNQ_CULL4
#define TNQ_CULLC(RS_) for(;n;n--,q+=ist){ \
  const uint32_t a=*(const tnq_u16*)q,b=*(const tnq_u16*)(q+2),c=*(const tnq_u16*)(q+4);uint32_t keep;uint8_t *m; \
  {const __m128d p0=TNQ_XY(a,RS_),d1=_mm_sub_pd(TNQ_XY(b,RS_),p0),d2=_mm_sub_pd(TNQ_XY(c,RS_),p0); \
   const __m128d pr=_mm_mul_pd(d1,_mm_shuffle_pd(d2,d2,1)); \
   keep=1U&~(uint32_t)_mm_movemask_pd(_mm_cmple_sd(_mm_setzero_pd(),_mm_xor_pd(_mm_sub_sd(pr,_mm_unpackhi_pd(pr,pr)),flip)));} \
  *(tnq_u32*)(void*)o=a|(b<<16);o[2]=(uint16_t)c; \
  m=keep?nd:tr;m[a]=1;m[b]=1;m[c]=1; \
  o+=keep*3;}
#undef TNQ_CULLC
/* E780: FAILED (E778, deleted): the area in single precision first, the doubles only when the float answer was not sure. The same
 * triangles, but slower on the C7: T-E778 (ALL, VX855) tnq_cull 17.6 -> 25.7 ms of the pursuit frame, hardware T&L 4.7% slower over 21
 * scenes (the lights scenes 9-12%). The two compares and the branch cost more than the three conversions and the double product saved. */
#undef TNQ_CULL
#undef TNQ_XY
/* n indices from src to dst, each plus d (a packet's slots from a list's indices: the range copied in order) */
static void tnq_ixadd(uint16_t *dst,const uint8_t *src,uint32_t n,uint32_t d) {
 const __m128i dd=_mm_shufflelo_epi16(_mm_cvtsi32_si128((int)d),0);uint32_t i=0;
 for(;i+4<=n;i+=4)_mm_storel_epi64((__m128i*)(void*)(dst+i),_mm_add_epi16(_mm_loadl_epi64((const __m128i*)(const void*)(src+i*2)),dd)); /* 8 bytes at a time: neither end need be on 16 */
 for(;i<n;i++)((tnq_u16*)(void*)dst)[i]=(uint16_t)(((const tnq_u16*)(const void*)src)[i]+d);
}
/* n indices from src to dst through slot (by index value less bias: the packet slot of each kept vertex) */
static void tnq_ixmap(uint16_t *dst,const uint8_t *src,uint32_t n,const uint16_t *slot,uint32_t bias) {
 const uint16_t *const sb=slot-bias;uint32_t i; /* (the table's address for index value 0: no subtraction an index) */
 for(i=0;i<n;i++)((tnq_u16*)(void*)dst)[i]=sb[((const tnq_u16*)(const void*)src)[i]];
}
/* .886 (S108): tnq_ixmap two indices a step (one 32-bit load of the pair, two table reads, one 32-bit store); the odd last one alone */
/* records into a packet's vertex words: nv records from rec (rst bytes apart), those marked in nd (all of them when nd is 0), each as
 * 10 words (x y z 1/w diffuse specular u v, then the second set's two (form bit 1: the record's words 8 and 9) or the first set's again;
 * .848 (REVIEW_847A 8h): the 8-word form deleted with VX3DN_IX_V8, form bit 0 is gone). slot (when not 0) gets each copied record's
 * packet slot, b0 on. Returns the records copied. By halves of a register (8 bytes: neither a record nor a packet's vertex need be on 16;
 * four loads and four stores a record, 12 cycles on the C7, where eight words through a general register are 16 instructions and wait
 * on each load). */
#define TNQ_PK8(r_,w_) {const __m128 a_=QLH(QLL(r_),(r_)+8),b_=QLH(QLL((r_)+16),(r_)+24);QSL(w_,a_);QSH((w_)+8,a_);QSL((w_)+16,b_);QSH((w_)+24,b_);}
static uint32_t tnq_pack(uint32_t *dst,const uint8_t *rec,uint32_t rst,const uint8_t *nd,uint32_t nv,uint32_t form,uint16_t *slot,uint32_t b0) {
 uint32_t q,cnt=0;const uint32_t o8=(form&2U)?32U:24U;uint8_t *w=(uint8_t*)(void*)dst;
 if(nd&&slot){uint32_t sl=b0; /* the usual call (marks and a slot table): nothing but the mark tested in the loop */
  for(q=0;q<nv;q++,rec+=rst){if(!nd[q])continue;TNQ_PK8(rec,w)QSL(w+32,QLL(rec+o8));w+=40;slot[q]=(uint16_t)sl;sl++;}
  return sl-b0;}
 for(q=0;q<nv;q++,rec+=rst){
  if(nd&&!nd[q])continue;
  TNQ_PK8(rec,w)
  QSL(w+32,QLL(rec+o8));w+=40;
  if(slot)slot[q]=(uint16_t)(b0+cnt);
  cnt++;}
 return cnt;
}
/* .875 (S44, REVIEW_872A 85d: PROFV's hottest T&L lines, _tnq_pack +40-C0): the usual call (marks and a slot table) with the second set's
 * offset a constant (two loops: form bit 1 or not), so the loop holds q, rec, w and sl in registers and reloads only the marks' and slots' bases (.874's loop
 * reloaded w, o8 and slot from the stack and stored w back for every vertex copied: 3 loads and a store, now 2 loads). The same words written, the same slots, the same count. A/B
 * against tnq_pack's usual branch: SPD875, hard-coded in .877 */
#define TNQ_PKS(o8_) for(q=0;q<nv;q++,rec+=rst){if(!nd[q])continue;TNQ_PK8(rec,w)QSL(w+32,QLL(rec+(o8_)));w+=40;slot[q]=(uint16_t)sl;sl++;}
#undef TNQ_PKS
/* .886 (S108): tnq_packs with the record's words 6-7 (bytes 24-31, loaded for the second 16 bytes) stored again for the second set when
 * form bit 1 is clear (o8 = 24: the same 8 bytes, not loaded twice). The same words, slots and count. */
static uint32_t tnq_packs3(uint32_t *dst,const uint8_t *rec,uint32_t rst,const uint8_t *nd,uint32_t nv,uint32_t form,uint16_t *slot,uint32_t b0) {
 uint32_t q,sl=b0;uint8_t *w=(uint8_t*)(void*)dst;
 if(form&2U){for(q=0;q<nv;q++,rec+=rst){if(!nd[q])continue;TNQ_PK8(rec,w)QSL(w+32,QLL(rec+32U));w+=40;slot[q]=(uint16_t)sl;sl++;}}
 else for(q=0;q<nv;q++,rec+=rst){__m128 a_,b_;if(!nd[q])continue;a_=QLH(QLL(rec),rec+8);b_=QLH(QLL(rec+16),rec+24);QSL(w,a_);QSH(w+8,a_);QSL(w+16,b_);QSH(w+24,b_);QSH(w+32,b_);w+=40;slot[q]=(uint16_t)sl;sl++;}
 return sl-b0;
}
/* .878 (SPD878, RESPONSE_878 94f): the copy into a video-memory slot the VxD does not check (vx_native3d.h VX3DN_PRE_SLOT), each record made
 * safe in the copy: x y z 1/w held to lim (lim[0..3] the least x y z 1/w, lim[4..7] the greatest: maxps gives its second operand, the bound,
 * for a NaN, so a NaN becomes the least value), the coordinate words 6-9 written 0 where not finite (exponent all ones), as the VxD's own
 * check would have refused them. A record inside the bounds with finite coordinates is copied as tnq_pack copies it (bit for bit; -0 at
 * the least bound 0 becomes +0). nd and slot as tnq_pack's (nd 0: every record; slot 0: no slot table). The whole vertex as one 16-byte
 * store and two 8-byte stores (video memory is write-combined: in order, no read). lim[8..11] hold 7F800000h each (the exponent mask:
 * the kernels carry no constant of their own, tools/tnl_asm.py takes no relocation). */
/* .886 (S108): tnq_packv with the usual call's tests (marks and a slot table) and the second set's offset chosen once, outside the loop.
 * The same words, slots and count. */
#define TNQ_PV(ND_,SL_,O8_) for(q=0;q<nv;q++,rec+=rst){__m128 p;__m128i t; \
  if((ND_)&&!nd[q])continue; \
  p=_mm_min_ps(_mm_max_ps(_mm_loadu_ps((const float*)(const void*)rec),lo),hi); \
  t=_mm_castps_si128(QLH(QLL(rec+24),rec+(O8_))); \
  t=_mm_andnot_si128(_mm_cmpeq_epi32(_mm_and_si128(t,ex),ex),t); \
  _mm_storeu_ps((float*)(void*)w,p);QSL(w+16,QLL(rec+16));_mm_storeu_si128((__m128i*)(void*)(w+24),t); \
  w+=40;if(SL_)slot[q]=(uint16_t)sl;sl++;}
static uint32_t tnq_packv3(uint32_t *dst,const uint8_t *rec,uint32_t rst,const uint8_t *nd,uint32_t nv,uint32_t form,uint16_t *slot,uint32_t b0,const float *lim) {
 uint32_t q,sl=b0;uint8_t *w=(uint8_t*)(void*)dst;
 const __m128 lo=_mm_loadu_ps(lim),hi=_mm_loadu_ps(lim+4);const __m128i ex=_mm_loadu_si128((const __m128i*)(const void*)(lim+8));
 if(nd&&slot){if(form&2U){TNQ_PV(1,1,32U)}else{TNQ_PV(1,1,24U)}}
 else if(form&2U){TNQ_PV(nd!=0,slot!=0,32U)}else{TNQ_PV(nd!=0,slot!=0,24U)}
 return sl-b0;
}
#undef TNQ_PV
#undef TNQ_PK8
/* o = a x b, 4x4 matrices of row vectors: row i of o is ((a[i][0] b0 + a[i][1] b1) + a[i][2] b2) + a[i][3] b3 with b's rows four wide
 * (the set-up's matrix products: 16 products and 12 sums; .536-.765 made each element on the x87, 64 and 48). o is neither a nor b. */
static void tnq_mm4(float *o,const float *a,const float *b) {
 const __m128 b0=_mm_loadu_ps(b),b1=_mm_loadu_ps(b+4),b2=_mm_loadu_ps(b+8),b3=_mm_loadu_ps(b+12);uint32_t i;
 for(i=0;i<16;i+=4)_mm_storeu_ps(o+i,_mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(a[i]),b0),_mm_mul_ps(_mm_set1_ps(a[i+1]),b1)),_mm_mul_ps(_mm_set1_ps(a[i+2]),b2)),_mm_mul_ps(_mm_set1_ps(a[i+3]),b3)));
}
/* .832: vertex shader stage 2 (vsq_frame, part 1): every instruction on four vertices, a register's channel a vector of four lanes, so a
 * swizzle is the choice of a vector and an operation is one SSE instruction. Same results as vx_vs_run (vx_d3d_vs.inc) for each lane
 * (rsq: 1 / sqrt in single precision, the interpreter's in double: within a unit in the last place; tests/vsq_host.c compares). */
TNQ_INL __m128 vsq_floor(const vsq_frame *f,__m128 x) { /* floor; |x| >= 2^23 is an integer already */
 const __m128 ax=_mm_andnot_ps(QA(f->k[1]),x),big=_mm_cmpge_ps(ax,QA(f->k[5]));
 __m128 t=_mm_cvtepi32_ps(_mm_cvttps_epi32(x));
 t=_mm_add_ps(t,_mm_and_ps(_mm_cmpgt_ps(t,x),QA(f->k[6])));
 t=_mm_or_ps(t,_mm_and_ps(x,QA(f->k[1]))); /* .873 (CRITIQUE_R10_869_U2 R10-30): x's sign kept (floor(-0) is -0, as C's; cvttps gave +0, so frc(-0) was -0, C's +0). floor(x) is negative or -0 exactly when x is: nothing else changes */
 return _mm_or_ps(_mm_and_ps(big,x),_mm_andnot_ps(big,t));
}
TNQ_INL void vsq_fetch(vsq_frame *f,const vsq_src *q,uint32_t rr,__m128 *o) {
 uint32_t k;const uint32_t reg=q->reg+rr;
 for(k=0;k<4;k++){const uint32_t ch=(q->sw>>(2*k))&3;__m128 x;
  if(q->ty==0)x=QA(f->r[reg][ch]);
  else if(q->ty==1)x=QA(f->v[reg][ch]);
  else if(q->ty==2){
   if(!q->rel)x=_mm_set1_ps(f->c[reg*4+ch]);
   else{uint32_t j;for(j=0;j<4;j++){const int i=(int)reg+f->a0[j];f->k[7][j]=(i>=0&&i<96)?f->c[(uint32_t)i*4+ch]:f->k[8][j];}x=QA(f->k[7]);}}
  else x=_mm_cvtepi32_ps(QAI(f->a0));
  o[k]=q->neg?_mm_xor_ps(x,QA(f->k[1])):x;}
}
TNQ_INL __m128 vsq_dp(const __m128 *a,const __m128 *b,uint32_t n) {
 __m128 s=_mm_add_ps(_mm_add_ps(_mm_mul_ps(a[0],b[0]),_mm_mul_ps(a[1],b[1])),_mm_mul_ps(a[2],b[2]));
 return n==4?_mm_add_ps(s,_mm_mul_ps(a[3],b[3])):s;
}
static void vsq_run(vsq_frame *f) {
 uint32_t n,k,i;const __m128 one=QA(f->k[0]),zero=QA(f->k[8]);
 for(i=0;i<12;i++)for(k=0;k<4;k++)QSA(f->r[i][k],zero);
 for(i=0;i<13;i++)for(k=0;k<4;k++)QSA(f->o[i][k],(i==1||i==11)?one:zero); /* oD0 1 1 1 1 (.831), oFog 1 */
 QSAI(f->a0,_mm_setzero_si128());
 for(n=0;n<f->n;n++){const vsq_ins *q=&f->ins[n];__m128 a[4],b[4],e[4],res[4];const uint32_t op=q->op;
  if(op>=20&&op<=24){const uint32_t len=(op==20||op==21)?4:3,rows=(op==20||op==22)?4:op==24?2:3;
   vsq_fetch(f,&q->s[0],0,a);
   for(k=0;k<4;k++)res[k]=zero;
   if(len==4)for(k=0;k<rows;k++){vsq_fetch(f,&q->s[1],k,b);res[k]=vsq_dp(a,b,4);}
   else for(k=0;k<rows;k++){vsq_fetch(f,&q->s[1],k,b);res[k]=vsq_dp(a,b,3);}} /* (two loops: one with a chosen addend made a -0.0 constant) */
  else{
   vsq_fetch(f,&q->s[0],0,a);
   if(op!=1&&op!=6&&op!=7&&op!=19)vsq_fetch(f,&q->s[1],0,b);
   if(op==4)vsq_fetch(f,&q->s[2],0,e);
   switch(op){
    case 1:for(k=0;k<4;k++)res[k]=a[k];break;
    case 2:for(k=0;k<4;k++)res[k]=_mm_add_ps(a[k],b[k]);break;
    case 3:for(k=0;k<4;k++)res[k]=_mm_sub_ps(a[k],b[k]);break;
    case 4:for(k=0;k<4;k++)res[k]=_mm_add_ps(_mm_mul_ps(a[k],b[k]),e[k]);break;
    case 5:for(k=0;k<4;k++)res[k]=_mm_mul_ps(a[k],b[k]);break;
    case 6:{const __m128 z=_mm_cmpeq_ps(a[3],zero),y=_mm_or_ps(_mm_and_ps(z,QA(f->k[2])),_mm_andnot_ps(z,_mm_div_ps(one,a[3])));for(k=0;k<4;k++)res[k]=y;}break;
    case 7:{const __m128 x=_mm_andnot_ps(QA(f->k[1]),a[3]);const __m128d o=_mm_cvtps_pd(one); /* .844 (REVIEW_841L5 10f, vs_cases random 3484): 1/sqrt in double, rounded once, as the interpreter's (float sqrt then a float divide was a last bit off: two roundings) */
     const __m128 y=_mm_movelh_ps(_mm_cvtpd_ps(_mm_div_pd(o,_mm_sqrt_pd(_mm_cvtps_pd(x)))),_mm_cvtpd_ps(_mm_div_pd(o,_mm_sqrt_pd(_mm_cvtps_pd(_mm_movehl_ps(x,x))))));for(k=0;k<4;k++)res[k]=y;}break;
    case 8:{const __m128 y=vsq_dp(a,b,3);for(k=0;k<4;k++)res[k]=y;}break;
    case 9:{const __m128 y=vsq_dp(a,b,4);for(k=0;k<4;k++)res[k]=y;}break;
    case 10:for(k=0;k<4;k++)res[k]=_mm_min_ps(a[k],b[k]);break; /* a < b ? a : b */
    case 11:for(k=0;k<4;k++){const __m128 m=_mm_cmpge_ps(a[k],b[k]);res[k]=_mm_or_ps(_mm_and_ps(m,a[k]),_mm_andnot_ps(m,b[k]));}break; /* a >= b ? a : b */
    case 12:for(k=0;k<4;k++)res[k]=_mm_and_ps(_mm_cmplt_ps(a[k],b[k]),one);break;
    case 13:for(k=0;k<4;k++)res[k]=_mm_and_ps(_mm_cmpge_ps(a[k],b[k]),one);break;
    case 17:res[0]=one;res[1]=_mm_mul_ps(a[1],b[1]);res[2]=a[2];res[3]=b[3];break;
    case 19:for(k=0;k<4;k++)res[k]=_mm_sub_ps(a[k],vsq_floor(f,a[k]));break;
    default:for(k=0;k<4;k++)res[k]=zero;break;}}
  {float (*d)[4]=0;uint32_t m=q->dmask;
   switch(q->dt){
    case 0:d=f->r[q->dreg];break;
    case 3:if(m&1){__m128 x=vsq_floor(f,res[0]),g=_mm_cmpgt_ps(x,QA(f->k[3]));x=_mm_or_ps(_mm_and_ps(g,x),_mm_andnot_ps(g,QA(f->k[3])));x=_mm_min_ps(x,QA(f->k[4]));
     QSAI(f->a0,_mm_cvttps_epi32(x));}break; /* floor, held to -1024 .. 1024 (NaN: -1024), as vx_vs_run */
    case 4:if(q->dreg==0)d=f->o[0];else if(m&1)QSA(f->o[q->dreg==1?11:12][0],res[0]);break;
    case 5:d=f->o[1+(q->dreg&1)];break;
    case 6:d=f->o[3+(q->dreg&7)];break;}
   if(d)for(k=0;k<4;k++)if(m&(1U<<k))QSA(d[k],res[k]);}}
}
#undef QA
#undef QAI
#undef QSA
#undef QSAI
#undef QLL
#undef QLH
#undef QSL
#undef QSH
/* TNK KERNELS END 3 */
#define tnk_spec_b tnk_spec /* .900A (S190): the board's TNK_ALI builds of the same C */
#define tnk_splight_b tnk_splight
#define tnk_cv2_b tnk_cv2 /* .900J (S209) */
#define TNK_LIGHT(f) tnk_light(f)
#define TNK_PLIGHT(f) tnk_plight(f)
#define TNK_BOUNDS(f,a,b,c) tnk_bounds(f,a,b,c)
#define TNK_LIGHTK(f) tnk_light(f) /* .886 (S107): the board's aligned builds (_a) are the same bytes with movaps: the host runs the C */
#define tnk_light_k tnk_light /* .707: the host runs the one C kernel for both board builds (.741: with nready set it loads nv, which is what the board's tnk_light_k does) */
#else
/* the board: src/vx_tnl_sse.asm (wasm), the same sequences; cdecl, one argument */
/* R1: the reworked kernels (compiled by clang from the C above, tools/tnl_asm.py) */
extern void __cdecl tnq_pos(tnk_frame *f);
extern uint32_t __cdecl tnq_packs3(uint32_t *dst,const uint8_t *rec,uint32_t rst,const uint8_t *nd,uint32_t nv,uint32_t form,uint16_t *slot,uint32_t b0);extern uint32_t __cdecl tnq_packv3(uint32_t *dst,const uint8_t *rec,uint32_t rst,const uint8_t *nd,uint32_t nv,uint32_t form,uint16_t *slot,uint32_t b0,const float *lim); /* .886 (S108) */
extern void __cdecl tnk_spec_b(tnk_frame *f);extern void __cdecl tnk_splight_b(tnk_frame *f);extern void __cdecl tnk_cv2_b(tnk_frame *f,float (*cvb)[4]); /* .900J (S209, live A/B) */
extern void __cdecl tnq_litp(tnk_frame *f);extern void __cdecl tnq_lit4p(tnk_frame *f); /* .881 (S73) */
extern void __cdecl tnq_gpos2(tnk_frame *f);extern void __cdecl tnq_vcodes2(tnk_frame *f); /* .881 (S74) */
extern void __cdecl tnq_attr3(tnk_frame *f);extern void __cdecl tnq_cull4(tnk_frame *f); /* .892 (S148); .896: the only forms (tnq_attr2, tnq_cull3 deleted) */
extern void __cdecl tnq_bbxy(tnk_frame *f);
extern void __cdecl tnq_vc(tnk_frame *f);
extern void __cdecl tnq_ixadd(uint16_t *dst,const uint8_t *src,uint32_t n,uint32_t d);
extern void __cdecl tnq_ixmap(uint16_t *dst,const uint8_t *src,uint32_t n,const uint16_t *slot,uint32_t bias);
extern uint32_t __cdecl tnq_pack(uint32_t *dst,const uint8_t *rec,uint32_t rst,const uint8_t *nd,uint32_t nv,uint32_t form,uint16_t *slot,uint32_t b0);
extern void __cdecl vsq_run(vsq_frame *f); /* .832: vertex shaders four at a time */
extern void __cdecl tnk_light(tnk_frame *f); /* .746: light_pack4 */
extern void __cdecl tnk_light_h(tnk_frame *f); /* the .742 kernel */
/* (.886's S107, the hand-scheduled kernels' aligned builds: T887 a loss, gone .888) */
#define TNK_PLIGHT(f) tnk_plight(f) /* .900C (S201); .900H: hard-coded (T900G), the kernel is the second build */
#define TNK_BOUNDS(f,a,b,c) tnk_bounds(f,a,b,c)
/* (.900L's S244, the _p builds packing by shifts: dumped .900M, T900L one row slower, none faster) */
#define TNK_LIGHTK(f) tnk_light_k(f)
#define TNK_LIGHT(f) do{if(vx_d3d_tn_pos_old&&(f)->nnorm)tnk_light_h(f);else tnk_light(f);}while(0) /* .748 (T747, VXKBENCH v1.4, Nano): pack4 10.8% faster with two lights and level with fog; the .742 kernel 1.2-2.6% faster only when the normals are normalized */
extern void __cdecl tnk_light_k(tnk_frame *f); /* .741: tnk_light without the normal transform (nv already made by tnk_plight or tnk_splight); .746: light_k_pack4, both processors */
extern void __cdecl tnk_spec(tnk_frame *f); /* .651: compiled from the C above by clang (tools/tnl_asm.py) */
extern void __cdecl tnk_cv(tnk_frame *f,float (*cvb)[4]); /* .652 */
extern void __cdecl tnk_splight(tnk_frame *f); /* .653 */
extern void __cdecl tnk_plight(tnk_frame *f); /* .647: hand-written (tools/tnl_asm.py) */
extern void __cdecl tnk_bounds(tnk_frame *f,const uint8_t *const *sp,const uint16_t *list,uint32_t n); /* .741F: compiled from the C above by clang */
#endif
/* .832: vertex shaders four at a time (vx_d3d_vs.inc vx_vs_run4): its frame and program are the kernel's, word for word */
#include "vx_d3d_vs.inc"
#define VSQ_SAME(a,b) typedef char vsq_same_##a[(sizeof(a)==sizeof(b))?1:-1];
VSQ_SAME(vsq_ins,vx_vsq_ins) VSQ_SAME(vsq_frame,vx_vsq_frame)
typedef char vsq_off_c[(offsetof(vsq_frame,c)==offsetof(vx_vsq_frame,c)&&offsetof(vsq_frame,a0)==offsetof(vx_vsq_frame,a0)&&offsetof(vsq_frame,n)==offsetof(vx_vsq_frame,n))?1:-1];
/* .900L (R18_900K I02 B7): every field of both frames and programs at the same offset (the kernel reads each by its offset), not only three */
#define VSQ_OFF(t,u,f) typedef char vsq_off_##t##_##f[(offsetof(t,f)==offsetof(u,f))?1:-1];
VSQ_OFF(vsq_frame,vx_vsq_frame,r) VSQ_OFF(vsq_frame,vx_vsq_frame,v) VSQ_OFF(vsq_frame,vx_vsq_frame,o) VSQ_OFF(vsq_frame,vx_vsq_frame,k)
VSQ_OFF(vsq_frame,vx_vsq_frame,ins) VSQ_OFF(vsq_frame,vx_vsq_frame,pad)
VSQ_OFF(vsq_ins,vx_vsq_ins,op) VSQ_OFF(vsq_ins,vx_vsq_ins,dt) VSQ_OFF(vsq_ins,vx_vsq_ins,dreg) VSQ_OFF(vsq_ins,vx_vsq_ins,dmask) VSQ_OFF(vsq_ins,vx_vsq_ins,s)
VSQ_OFF(vsq_src,vx_vsq_src,ty) VSQ_OFF(vsq_src,vx_vsq_src,reg) VSQ_OFF(vsq_src,vx_vsq_src,rel) VSQ_OFF(vsq_src,vx_vsq_src,neg) VSQ_OFF(vsq_src,vx_vsq_src,sw)
VSQ_SAME(vsq_src,vx_vsq_src)
uint32_t vx_vs_quad_on=1; /* (cleared with SSE2 off: vx_vsq_kernel) */
void vx_vsq_kernel(vx_vsq_frame *f) {vsq_run((vsq_frame*)(void*)f);}

#define tn_lbase (tnk.lbase) /* .654: in the frame (16-byte aligned) */
/* .652 (board, 3DMark 2001's High Polygon Count on .651: still a frame of about 30 s, 15.9 million vertices one at a time, cause unseen):
 * why a draw's vertices are finished one at a time (tn_soa_why, set by tn_soa_prepare's full build and kept with the set-up), counted
 * by draw and by vertex in tn_draw (vx_d3d_tn_why, QueryPhases 403-412): [0] the fog mode, [1] specular lighting without normals,
 * [2] more than 8 directional lights, [3] a spot light, [4] more than 8 point lights, [5] a generated or transformed coordinate set,
 * [6] a coordinate set the vertex lacks, [7] the group path switched off; [8] draws, [9] their vertices. .653: [3], [5] and [6] are no
 * longer causes (spot lights and every coordinate set go in groups); the words stay so the monitor's layout does not move */
static uint32_t tn_soa_why,tn_soa_tex;uint32_t vx_d3d_tn_why[10];
/* R1: tn_ql, the set-up's lighting is the tnq_lit kernels' (tn_soa_prepare_b decides it); vx_d3d_tn_qlit_on: 0 in the host test that
 * compares them with the eye-space kernels (tests/tnl_range_cases.py); not a registry value */
static uint32_t tn_ql;uint32_t vx_d3d_tn_qlit_on=1;
/* R1: tn_ra, the set-up's colour words and coordinate sets are tnq_lit's and tnq_attr's for a range draw (decided with the frame) */
static uint32_t tn_ra; /* .647: the lanes' base colour without the point lights (tnk_plight adds them into tnk.base every group) */
uint32_t vx_d3d_tn_soa_on=1;static int tn_soa_kept_ok;static uint32_t tn_soa_kept_on; /* .647: the frame kept with the set-up (tn_same) */ /* .643: 0 in host tests that compare the group path with the one-vertex code */
/* .766: the second kept set-up (see vx_d3d_tnl.inc, vx_d3d_tn_alt_on): everything a full set-up makes, kept aside with its own group
 * frame. A full build first puts the kept set-up here (tn_alt_save) and builds into the other frame; a draw whose key is this one's swaps
 * the two (tn_alt_take). The frame is a pointer swap; the rest, about 1.8 KB, is copied. A command that would drop the kept set-up drops
 * this one too (tn_alt_inval); a world matrix or material change marks it as it marks the kept one (tn_alt_dirty). */
typedef struct {struct tn_key_s key;tn_setup s;tnk_frame *frame;
 uint32_t fvf,gb,msrc[3],ostride,proj[3],qs,r3,sets,stage_set[8],noset,wp,wp3,wpi[4],wpd[4],tfog,toff[3],soa_why,soa_tex,soa_kept_on,soa_stale,soa_matstale,world_dirty,mat_dirty,ql,ra,tablev;int soa_kept_ok,soa_kept_valid; /* .894 (CRITIQUE_R16A_890 R10-336): tablev (R10-259's tn_tablev) kept with the set-up */ /* .768: ql, ra (R1's tn_ql and tn_ra: made by a full frame build, which a set-up taken back does not run) */
 float gxl,gxr,gyt,gyb,sdir[16][3],sct[16],scp[16],sfall[16];} tn_snap;
/* E779 (T-E775: tn_snap_get and tn_snap_put 1.2% of the pursuit frame): two places and a pointer. Going back to the kept set-up copied
 * a snapshot three times (the current one out, the kept one in, the first into the kept place); now the current one goes into the
 * free place, the kept one comes in, and the pointer moves: two copies. */
static tn_snap tn_alt2[2],*tn_altp=&tn_alt2[0];static int tn_alt_valid;
#define tn_alt (*tn_altp)
static uint8_t tnk_mem2[sizeof(tnk_frame)+64];
static void tn_snap_get(tn_snap *d) {
 d->key=tn_key;d->s=tn_s;d->frame=tnkp;
 d->fvf=tn_fvf;d->gb=tn_gb;memcpy(d->msrc,tn_msrc,sizeof(d->msrc));d->ostride=tn_ostride;memcpy(d->proj,tn_proj,sizeof(d->proj));d->qs=tn_qs;d->r3=tn_r3;d->sets=tn_sets;
 memcpy(d->stage_set,tn_stage_set,sizeof(d->stage_set));d->noset=tn_noset; /* .877 */d->wp=tn_wp;d->wp3=tn_wp3;memcpy(d->wpi,tn_wpi,sizeof(d->wpi));memcpy(d->wpd,tn_wpd,sizeof(d->wpd)); /* .878 */d->tfog=tn_tfog;d->tablev=tn_tablev;memcpy(d->toff,tn_toff,sizeof(d->toff));
 d->soa_why=tn_soa_why;d->soa_tex=tn_soa_tex;d->soa_kept_on=tn_soa_kept_on;d->soa_stale=tn_soa_stale;d->soa_matstale=tn_soa_matstale;d->soa_kept_ok=tn_soa_kept_ok;d->soa_kept_valid=tn_soa_kept_valid;d->ql=tn_ql;d->ra=tn_ra;
 d->world_dirty=tn_world_dirty;d->mat_dirty=tn_mat_dirty;
 d->gxl=tn_gxl;d->gxr=tn_gxr;d->gyt=tn_gyt;d->gyb=tn_gyb;memcpy(d->sdir,tn_sdir,sizeof(d->sdir));memcpy(d->sct,tn_sct,sizeof(d->sct));memcpy(d->scp,tn_scp,sizeof(d->scp));memcpy(d->sfall,tn_sfall,sizeof(d->sfall));
}
static void tn_snap_put(const tn_snap *d) {
 tn_key=d->key;tn_s=d->s;tnkp=d->frame;
 tn_fvf=d->fvf;tn_gb=d->gb;memcpy(tn_msrc,d->msrc,sizeof(d->msrc));tn_ostride=d->ostride;memcpy(tn_proj,d->proj,sizeof(d->proj));tn_qs=d->qs;tn_r3=d->r3;tn_sets=d->sets;
 memcpy(tn_stage_set,d->stage_set,sizeof(d->stage_set));tn_noset=d->noset;tn_wp=d->wp;tn_wp3=d->wp3;memcpy(tn_wpi,d->wpi,sizeof(d->wpi));memcpy(tn_wpd,d->wpd,sizeof(d->wpd));if(tn_tfog!=d->tfog){tn_tfog=d->tfog;template_reset();}if(tn_tablev!=d->tablev){tn_tablev=d->tablev;template_reset();} /* .894 (R10-336) */memcpy(tn_toff,d->toff,sizeof(d->toff)); /* the fog unit's mode: the template made again, as a full build does */
 tn_soa_why=d->soa_why;tn_soa_tex=d->soa_tex;tn_soa_kept_on=d->soa_kept_on;tn_soa_stale=d->soa_stale;tn_soa_matstale=d->soa_matstale;tn_soa_kept_ok=d->soa_kept_ok;tn_soa_kept_valid=d->soa_kept_valid;tn_ql=d->ql;tn_ra=d->ra;
 tn_world_dirty=d->world_dirty;tn_mat_dirty=d->mat_dirty;
 tn_gxl=d->gxl;tn_gxr=d->gxr;tn_gyt=d->gyt;tn_gyb=d->gyb;memcpy(tn_sdir,d->sdir,sizeof(d->sdir));memcpy(tn_sct,d->sct,sizeof(d->sct));memcpy(tn_scp,d->scp,sizeof(d->scp));memcpy(tn_sfall,d->sfall,sizeof(d->sfall));
}
static void tn_alt_inval(void) {tn_alt_valid=0;}
static void tn_alt_dirty(uint32_t chg) {if(tn_alt_valid){if(chg&1)tn_alt.world_dirty=1;if(chg&4)tn_alt.mat_dirty=1;}} /* .900D: S169's eight kept set-ups deleted */
static void tn_alt_save(void) {
 tnk_frame *spare;
 if(!vx_d3d_tn_alt_on||!tn_key.valid||!tnkp){tn_alt_valid=0;return;} /* nothing kept to put aside (or no frame made yet) */
 spare=tn_alt.frame;
 if(!spare){spare=(tnk_frame*)(void*)(tnk_mem2+((64-((size_t)tnk_mem2&63))&63));memcpy(spare,tnkp,sizeof(tnk_frame));} /* the frame's constants */
 tn_snap_get(&tn_alt);tn_alt_valid=1;tnkp=spare;tn_soa_kept_valid=0;vx_d3d_tn_why3[22]++;
}
static int tn_alt_take(const tnl_state *t,const vx_d3d_input *src,const vx_d3d_state *st,const int32_t *vp) {
 if(!vx_d3d_tn_alt_on||!tn_alt_valid||!tnkp||!tn_alt.frame||!tn_key_eq(&tn_alt.key,t,src,st,vp))return 0;
 {tn_snap *const o=tn_altp==&tn_alt2[0]?&tn_alt2[1]:&tn_alt2[0];tn_snap_get(o);tn_snap_put(tn_altp);tn_altp=o;tn_alt_valid=o->key.valid;}vx_d3d_tn_why3[21]++;
 return 1;
}
/* the frame's constants for the draw (after tn_prepare filled tn_s); 1 when the group path can finish this draw's vertices */
static int tn_soa_prepare_b(void);
/* R1: tnq_lit's colours, in units of a colour byte: what the material enters (made again after a material-only set-up). The material's
 * own colours (mconst): the base and each directional light's diffuse product, as tn_setup has them, times 255, and the diffuse
 * alpha's byte. The vertex's diffuse word as the diffuse colour: C + byte x (V0 + the lights' sum), with C the emissive colour (and
 * the ambient terms when the ambient colour is the material's), V0 the ambient terms when it is the vertex's, the lights' own colours. */
static void tn_soa_qcol(void) {
 const tn_setup *s=&tn_s;const tnl_state *t=s->ts;uint32_t k,q,n=0;
 if(s->mconst){float a4[4];uint32_t ab;
  for(q=0;q<3;q++)tnk_splat(tnk.qbase[q],s->base4[q]*255.0f);
  a4[0]=a4[1]=a4[2]=0.0f;a4[3]=s->base4[3]; /* .855 (REVIEW_853B 47i): a huge, infinite or NaN material alpha held to 1: .888 (R10-305) at its set-up (vx_d3d_tnl.inc), for every kernel */
  ab=tn_pk4(a4,tn_255,tn_255)>>24;for(q=0;q<4;q++)tnk.qalpha[q]=ab;
  for(k=0;k<s->nl&&n<tnk.qnl;k++)if(s->ldir[k]){for(q=0;q<3;q++)tnk_splat(tnk.qc[n][q],s->ld4[k][q]*255.0f);n++;}
 }else{float cb[3],v0[3];
  for(q=0;q<3;q++){cb[q]=s->memi[2-q];v0[q]=0.0f;if(s->asrc)v0[q]=s->amb[2-q];else cb[q]+=s->amb[2-q]*s->mamb[2-q];}
  for(k=0;k<s->nl;k++)if(s->ldir[k]){const tnl_light *l=&t->light[s->li[k]];
   for(q=0;q<3;q++){if(s->asrc)v0[q]+=l->amb[2-q];else cb[q]+=l->amb[2-q]*s->mamb[2-q];}
   if(n<tnk.qnl){for(q=0;q<3;q++)tnk_splat(tnk.qc[n][q],l->dif[2-q]);n++;}}
  for(q=0;q<3;q++){tnk_splat(tnk.qbase[q],cb[q]*255.0f);tnk_splat(tnk.qv0[q],v0[q]);}
 }
}
/* R1: the frame's constants the world matrix enters (a full build, and again when only the world matrix changed) */
static void tn_soa_mx(void) {
 const tn_setup *s=&tn_s;uint32_t k,q;
 for(k=0;k<16;k++)tnk_splat(tnk.m[k],s->mf[k]);
 tnk.eye_z_ready=s->fog_clip_w;
 if(tnk.npl||tnk.spec)for(k=0;k<16;k++)tnk_splat(tnk.e[k],s->wv[k]);
 else if(s->fog){
  if(s->fog_clip_w)for(k=2;k<16;k+=4)tnk_splat(tnk.e[k],s->mf[k+1]); /* clip W is eye z: W's own coefficients as the eye row, so a range draw (which keeps no tn_cw) makes the same number from the position */
  else{const uint32_t step=s->rfog?1:4;for(k=s->rfog?0:2;k<16;k+=step)tnk_splat(tnk.e[k],s->wv[k]);}}
 if(s->lit&&tnk.haveN&&!(tn_ql&&!tnk.qnnorm))for(k=0;k<9;k++)tnk_splat(tnk.nm[k],s->nrm[k]); /* (tnq_lit without NORMALIZENORMALS never leaves the draw to the eye-space kernels) */
 if(tn_ql)for(k=0;k<tnk.qnl;k++)for(q=0;q<3;q++)tnk_splat(tnk.ql[k][q],s->qlv[k][q]);
}
/* .757: after a material-only set-up (tn_mat_again, .756) the group frame is not filled again in full: tn_soa_mat puts in only the
 * constants the material enters, in the places tn_soa_prepare_b gives them (the specular power and cut, each light's products with
 * the material, the base colour, and the material's own colours for the kernels that take a colour from the vertex). The lights'
 * directions and positions, the fog, the viewport and the kernels chosen are as they were. tn_soa_matstale: a material-only set-up
 * was made and the kept frame does not have it yet (declared in vx_d3d_tnl.inc). */
static void tn_soa_mat(void) {
 const tn_setup *s=&tn_s;uint32_t k,q,nl=0,np=0;
 if(tnk.spec){tnk_splat(tnk.spow,s->mpow);tnk_splat(tnk.spcut,s->spcut);tnk.spmode=s->mpow==1.0f?1U:!(s->mpow>0.0f)?2U:0U;
  if(!tnk.spmode&&s->mpow>=2.0f&&s->mpow<=255.0f&&(float)(int)s->mpow==s->mpow){tnk.spmode=3;tnk.spint=(uint32_t)(int)s->mpow;}}
 if(!s->lit)return;
 for(k=0;k<s->nl;k++){
  if(s->ldir[k]){
   if(nl<8){for(q=0;q<3;q++)tnk_splat(tnk.lc[nl][q],s->ld4[k][q]);
    if(tnk.spec)for(q=0;q<3;q++)tnk_splat(tnk.sdc[nl][q],s->ts->light[s->li[k]].spe[2-q]*s->mspec[2-q]);
    nl++;}}
  else if(np<8){const tnl_light *l=&s->ts->light[s->li[k]];
   for(q=0;q<3;q++){tnk_splat(tnk.pdc[np][q],s->ld4[k][q]);tnk_splat(tnk.pac[np][q],s->la4[k][q]);}
   if(tnk.spec)for(q=0;q<3;q++)tnk_splat(tnk.sdc[8+np][q],l->spe[2-q]*s->mspec[2-q]);
   np++;}}
 for(q=0;q<4;q++){tnk_splat(tnk.base[q],s->base4[q]);tnk_splat(tn_lbase[q],s->base4[q]);}
 if(!s->mconst){const float *mm[4];uint32_t c;mm[0]=s->mdif;mm[1]=s->mamb;mm[2]=s->memi;mm[3]=s->mspec;
  for(q=0;q<4;q++)for(c=0;c<4;c++)tnk_splat(tnk.cvm[q][c],mm[q][c<3?2-c:3]);tnk.cvfirst=1;}
 if(tn_ql)tn_soa_qcol(); /* R1 */
}
static int tn_soa_prepare(void) {uint32_t o=TNP(0);int r=tn_soa_prepare_b();TNP_BACK(o);return r;}
static int tn_soa_prepare_b(void) {
 const tn_setup *s=&tn_s;uint32_t k,q;int ok=vx_d3d_tn_soa_on!=0;
 static const float expc[7]={1.0f,0.6931471805599453f,0.2402265069591007f,0.0555041086648216f,0.0096181291076285f,0.0013333558146428f,0.0001540353039338f};
 if(tn_same&&tn_soa_kept_valid&&tn_soa_kept_on==vx_d3d_tn_soa_on){ /* .647: the set-up kept: only the matrices again when the world matrix changed */
  if(tn_same==1||tn_soa_stale){tn_soa_stale=0;tn_soa_mx();}
  if(tn_soa_matstale){tn_soa_matstale=0;tn_soa_mat();} /* .757 */
  return tn_soa_kept_ok;}
 tn_soa_kept_valid=0;tn_soa_stale=0;tn_soa_matstale=0;
 tn_soa_why=ok?0:128; /* .652: why the draw is finished one vertex at a time (vx_d3d_tn_why; kept with the set-up) */
 if(!tnkp){
  tnkp=(tnk_frame*)(void*)(tnk_mem+((64-((size_t)tnk_mem&63))&63));
  memset(tnkp,0,sizeof(*tnkp));
  tnk_splat(tnk.kone,1.0f);tnk_splat(tnk.k255,255.0f);tnk.kr255=1.0f/255.0f;tnk_splat(tnk.khalf,0.5f);tnk_splat(tnk.kl2e,1.4426950408889634f);tnk_splat(tnk.kneg80,-80.0f);
  for(k=0;k<7;k++)tnk_splat(tnk.kexpc[k],expc[k]);{vx_fu u;u.n=0x7F800000UL;tnk_splat(tnk.kinf,u.f);u.n=0x80000000UL;tnk_splat(tnk.ksign,u.f);}
  {static const float kl[4]={1.0f/3,1.0f/5,1.0f/7,1.0f/9};for(k=0;k<4;k++)tnk_splat(tnk.klog[k],kl[k]);tnk_splat(tnk.ksqrt2,1.4142135623730951f);} /* .651 */
  tnk_splat(tnk.qtwo,2.0f);tnk_splat(tnk.q15,1.5f);for(k=0;k<4;k++){tnk.qk12[k]=1UL<<(k&1);tnk.qk48[k]=4UL<<(k&1);} /* R1 */
  for(k=0;k<4;k++){tnk.qnlo[k]=7.8886091e-31f; /* .880 (R10-93): 2^-100 (FLT_MIN left [2^-126, 2^-125) unscaled: its half went subnormal) */tnk.qnhi[k]=1.2676506e30f;tnk.qnup[k]=1.2676506e30f;tnk.qndn[k]=7.8886091e-31f; /* .871 (R9-27): FLT_MIN, 2^100, 2^100, 2^-100 */
   tnk.kff[k]=0xFFUL;tnk.kmant[k]=0x007FFFFFUL;tnk.k127[k]=127;tnk.kmask24[k]=0x00FFFFFFUL;tnk.k7f[k]=0x7F;tnk.kvc[0][k]=1;tnk.kvc[1][k]=2;tnk.kvc[2][k]=4;tnk.kvc[3][k]=8;tnk.kb[0][k]=1;tnk.kb[1][k]=2;tnk.kb[2][k]=8;tnk.kb[3][k]=16;tnk.kb[4][k]=32;tnk.kb[5][k]=64;}
 }
 /* R1: the window's centre and the depth range's start (the scales are in the matrix), the planes of the folded space */
 tnk_splat(tnk.vp[0],s->vx0);tnk_splat(tnk.vp[1],0.0f);tnk_splat(tnk.vp[2],s->vy0);tnk_splat(tnk.vp[3],0.0f);tnk_splat(tnk.vp[4],s->kz0);tnk_splat(tnk.vp[5],0.0f);tnk_splat(tnk.vp[6],0.0f);
 tnk_splat(tnk.qg[0],s->gxw);tnk_splat(tnk.qg[1],s->gyw);tnk_splat(tnk.qg[2],s->zk);tnk_splat(tnk.qg[3],s->kzhi);tnk_splat(tnk.qv[0],s->vxa);tnk_splat(tnk.qv[1],s->vya);
 tnk_splat(tnk.qws,s->wsc);
 /* tnq_pos's inside test: a window word is inside when its bits lie between the bounds' bits (floats of 0 and above order as their
  * bits do; a word below 0 or no number has bits above every bound's). rng: the bounds are of that kind (tn_planes). .900A (CRITIQUE_R17C
  * R10-409): the range path runs only with rng set (tn_draw's gate); without it the limits are l = h = FFFFFFFF, under which no word but
  * FFFFFFFF (not a float the T&L writes) tests inside (.899's l 1, h 0 made the limit 7FFFFFFF: every word inside, the opposite of what it said) */
 for(k=0;k<4;k++){const uint32_t y=k&1;
  const uint32_t l0=s->rng?tn_bits(y?s->vt:s->vl):0xFFFFFFFFUL,h0=s->rng?tn_bits(y?s->vb:s->vr):0xFFFFFFFFUL,l1=s->rng?(y?1UL:tn_bits(s->kz0)):0xFFFFFFFFUL,h1=s->rng?(y?0x7F7FFFFFUL:tn_bits(s->kzhi)):0xFFFFFFFFUL;
  tnk.qlo[0][k]=l0+0x80000000UL;tnk.qlim[0][k]=(h0-l0)^0x80000000UL;tnk.qlo[1][k]=l1+0x80000000UL;tnk.qlim[1][k]=(h1-l1)^0x80000000UL;
  tnk.qvlo[k]=y?s->vt:s->vl;tnk.qvhi[k]=y?s->vb:s->vr;}
 tnk.eye_z_ready=s->fog_clip_w;
 tnk.lit=s->lit;tnk.nnorm=s->nnorm;tnk.haveN=s->lit&&s->nl&&s->inormal!=0xFFFFFFFFUL;tnk.rfog=s->rfog;tnk.fogmode=s->fog?s->fmode:0;
 if(s->fog){
  tnk_splat(tnk.fog[0],s->fd);tnk_splat(tnk.fog[1],s->fe);tnk_splat(tnk.fog[2],s->fe-s->fs); /* exp and exp2 read fd; linear fe and fe-fs */
  if(s->fmode!=1&&s->fmode!=2&&s->fmode!=3){ok=0;tn_soa_why|=1;}
  if(s->fmode==3&&s->fe==s->fs){ok=0;tn_soa_why|=1;}} /* linear fog with fe = fs (a step) is the one-vertex code's; .810: fe < fs is the same divide here (it was left to that code, which made it 1) */
 tnk.nl=0;tnk.npl=0;tnk.nspot=0;tnk.pamb=0;tnk.sdone=0;
 /* .651: specular lighting in groups too (tnk_spec; .645-.650 sent every such vertex through the one-vertex code) */
 tnk.spec=s->spec_on&&tnk.haveN;
 if(tnk.spec){tnk_splat(tnk.spow,s->mpow);tnk_splat(tnk.spcut,s->spcut);tnk.spmode=s->mpow==1.0f?1U:!(s->mpow>0.0f)?2U:0U;tnk.lview=s->localview;
  if(!tnk.spmode&&s->mpow>=2.0f&&s->mpow<=255.0f&&(float)(int)s->mpow==s->mpow){tnk.spmode=3;tnk.spint=(uint32_t)(int)s->mpow;}} /* .659: an integer power by squaring */
 else if(s->spec_on){ok=0;tn_soa_why|=2;}
 if(s->lit){
  /* .642: a material colour from the vertices no longer leaves the group path: tn_soa_finish fills the base and the lights' colours lane by lane */
  /* .647 (board, VXTLP WHY on .640: one point light 1.6 times the runtime's time, every vertex through the one-vertex code): point lights
   * go in groups too (tnk_plight); .651 specular (tnk_spec); .653 spot lights (tnk_splight) */
  for(k=0;k<s->nl;k++){
   if(s->ldir[k]){
    if(tnk.nl<8){tnk_splat(tnk.ld[tnk.nl][0],s->ld[k][0]);tnk_splat(tnk.ld[tnk.nl][1],s->ld[k][1]);tnk_splat(tnk.ld[tnk.nl][2],s->ld[k][2]);
     for(q=0;q<3;q++)tnk_splat(tnk.lc[tnk.nl][q],s->ld4[k][q]);tnk_splat(tnk.lc[tnk.nl][3],0.0f);
     if(tnk.spec)for(q=0;q<3;q++)tnk_splat(tnk.sdc[tnk.nl][q],s->ts->light[s->li[k]].spe[2-q]*s->mspec[2-q]); /* .651 (b g r) */
     tnk.nl++;}
    else{ok=0;tn_soa_why|=4;}}
   else if(tnk.npl<8){const tnl_light *l=&s->ts->light[s->li[k]];const uint32_t p=tnk.npl;
    tnk.pspot[p]=(s->spotmask&(1UL<<k))!=0; /* .653: a spot light is a point light with its cone (tnk_splight) */
    if(tnk.pspot[p]){const float fa=tn_sfall[k];tnk.nspot++;for(q=0;q<3;q++)tnk_splat(tnk.psd[p][q],tn_sdir[k][q]);
     tnk_splat(tnk.pcone[p][0],tn_scp[k]);tnk_splat(tnk.pcone[p][1],tn_sct[k]);tnk_splat(tnk.pcone[p][2],fa);tnk.pmode[p]=fa==1.0f?1U:!(fa>0.0f)?2U:0U;}
    for(q=0;q<3;q++){tnk_splat(tnk.pp[p][q],s->lpos[k][q]);tnk_splat(tnk.pdc[p][q],s->ld4[k][q]);tnk_splat(tnk.pac[p][q],s->la4[k][q]);}
    if(l->amb[0]!=0.0f||l->amb[1]!=0.0f||l->amb[2]!=0.0f)tnk.pamb|=1UL<<p; /* .697 */
    tnk_splat(tnk.pr[p][0],l->range);tnk_splat(tnk.pr[p][1],l->a0);tnk_splat(tnk.pr[p][2],l->a1);tnk_splat(tnk.pr[p][3],l->a2);
    if(tnk.spec)for(q=0;q<3;q++)tnk_splat(tnk.sdc[8+p][q],l->spe[2-q]*s->mspec[2-q]); /* .651 */
    tnk.npl++;}
   else{ok=0;tn_soa_why|=16;}}
  for(q=0;q<4;q++){tnk_splat(tnk.base[q],s->base4[q]);tnk_splat(tn_lbase[q],s->base4[q]);}
  if(!s->mconst){const tnl_state *t=s->ts;const float *mm[4];uint32_t c; /* .652: tnk_cv's constants, b g r (a) */
   mm[0]=s->mdif;mm[1]=s->mamb;mm[2]=s->memi;mm[3]=s->mspec;
   tnk.dsrc=s->dsrc;tnk.asrc=s->asrc;tnk.esrc=s->esrc;tnk.ssrc=s->ssrc;{const uint32_t ss=tnk.spec?s->ssrc:0; /* .678: tnk_cv's cvconv (tnk.spec is set above) */
    tnk.cvconv=(s->dsrc==1||s->asrc==1||s->esrc==1||ss==1?1u:0u)|(s->dsrc==1?2u:0u)|(s->dsrc==2||s->asrc==2||s->esrc==2||ss==2?4u:0u)|(s->dsrc==2?8u:0u);
    tnk.cvvary=(s->dsrc?1u:0u)|(s->asrc?2u:0u)|(s->esrc?4u:0u)|(ss?8u:0u);tnk.cvfirst=1;} /* .697: the material-only products made once */
   {const uint32_t nq=!tnk.spec?3U:4U; /* .900A (CRITIQUE_R17C S193, live A/B): the specular material row (cvm[3]) and each light's specular (cvl[k][2]) are read only with specular on (tnk_cv's vs1); a point light's ambient (cvl[k][1]) only with its pamb bit */
   for(q=0;q<nq;q++)for(c=0;c<4;c++)tnk_splat(tnk.cvm[q][c],mm[q][c<3?2-c:3]);}
   for(c=0;c<3;c++)tnk_splat(tnk.cvamb[c],s->amb[2-c]);
   tnk.cvn=s->nl>16?16:s->nl;
   for(k=0;k<tnk.cvn;k++){const tnl_light *lt=&t->light[s->li[k]];tnk.cvdir[k]=s->ldir[k]!=0;
    {const int amb=s->ldir[k]||lt->amb[0]!=0.0f||lt->amb[1]!=0.0f||lt->amb[2]!=0.0f;
     for(c=0;c<3;c++){tnk_splat(tnk.cvl[k][0][c],lt->dif[2-c]);if(amb)tnk_splat(tnk.cvl[k][1][c],lt->amb[2-c]);if(tnk.spec)tnk_splat(tnk.cvl[k][2][c],lt->spe[2-c]);}}
    }}
  }
 /* R1: tnq_lit's lighting: directional lights alone (no point or spot light, no specular lighting, no fog worked out here), the
  * material's own colours or the vertex's diffuse word as the diffuse colour (the ambient the material's or the same word, the
  * emissive the material's): Direct3D's defaults with and without a vertex colour. With NORMALIZENORMALS only under a world x view
  * matrix that scales all three axes alike (tn_qlights: qnu, looked at again at each draw). The specular word is FF000000. */
 tn_ql=0;tnk.qnl=0;tnk.qnnorm=0;tnk.qvcol=0;
 if(ok&&vx_d3d_tn_qlit_on&&s->lit&&!tnk.fogmode&&!tnk.spec&&!tnk.npl&&!s->spec_on&&(s->mconst||(s->dsrc==1&&!s->esrc&&s->asrc<2&&!s->ssrc))){
  tn_ql=1;tnk.qnl=tnk.haveN?tnk.nl:0;tnk.qnnorm=tnk.qnl&&s->nnorm;tnk.qvcol=!s->mconst;
  for(k=0;k<4;k++)tnk.qspec[k]=0xFF000000UL;
  tn_soa_qcol();}
 tn_soa_mx();
 /* .653 (board, 3DMark 2001 on .652: 21,071 draws one vertex at a time for a generated or transformed set, 23,709 for a set the vertex
  * lacks): both in the group path now, the sets written by the one-vertex code's tn_texsets (generated, transformed) or 0 (lacking) */
 tn_soa_tex=tn_r3!=0||tn_wp!=0; /* .878: passed slots are tn_texsets' */for(k=0;k<tn_sets;k++)if(s->gen[k]||(s->ttf[k]&0xFF))tn_soa_tex=1;
  /* R1: a range draw's attributes by the range kernels: no fog worked out here, every set read straight from the vertex (or absent), and
   * unlit (the vertex's colours copied, tn_attributes_b's words) or lit by tnq_lit. Else the eye-space kernels finish its vertices. */
  tn_ra=ok&&!s->fog&&!tn_soa_tex&&!tn_qs&&tn_sets<=3&&(!s->lit||tn_ql);
  tnk.qinorm=s->inormal;tnk.qidif=s->idif;
  tnk.qadm=s->lit?0:(s->idif!=0xFFFFFFFFUL?1:2);tnk.qado=s->idif;tnk.qadc=0xFFFFFFFFUL;
  tnk.qasm=s->lit?0:(s->ispe==0xFFFFFFFFUL?1:(!s->fog&&!tn_tfog?3:2)); /* .848 (REVIEW_847A 9c): vertex fog done, not FOGVERTEXMODE alone */tnk.qasc=0xFF000000UL;tnk.qaso=s->ispe;
  tnk.qans=tn_sets<=3?tn_sets:0;
  for(k=0;k<tnk.qans;k++){const uint32_t ix=s->idx[k];const int has=ix<s->ins;tnk.qato[k]=has?s->itex[ix]:0xFFFFFFFFUL;tnk.qatv[k]=has&&s->itn[ix]>1;tnk.qatd[k]=tn_toff[k];} /* a set read straight from the vertex, or none (.663: an r set: tn_texsets writes it) */
 tnk.stride=tn_ostride;tnk.rec=tn_buf;tnk.sx=tn_sx;tnk.sy=tn_sy;tnk.sz=tn_sz;tnk.cx=tn_cx;tnk.cy=tn_cy;tnk.cz=tn_cz;tnk.cw=tn_cw;tnk.rw=0;tnk.cc=tn_cc;
 tn_soa_kept_ok=ok;tn_soa_kept_valid=1;tn_soa_kept_on=vx_d3d_tn_soa_on;
 return ok;
}
/* R1: the depth words of n records from the kernels' z / w (0 .. 1) when the depth range is not folded into the matrix (zmax <= zmin):
 * z0 + (z / w) zs, held inside the range, as .544-.765 made every depth */
static void tn_zfix(uint8_t *r,uint32_t n) {
 const float z0=tn_s.z0,zs=tn_s.zs,lo=tn_s.zlo,hi=tn_s.zhi;uint32_t k;
 for(k=0;k<n;k++,r+=tn_ostride){float z=z0+*(const vx_f32a*)(r+8)*zs;if(!(z>=lo))z=lo;if(z>hi)z=hi;*(vx_f32a*)(r+8)=z;}
}
/* phase T over places first .. first+n-1 (n <= TN_CH, staged in tn_sx tn_sy tn_sz lanes 0 .. n-1): the records' position words, tn_cc, the clip arrays */
static void tn_soa_pos(uint32_t first,uint32_t n) {
 uint32_t k,po=TNP(1);
 tnk.first=first;tnk.n=(n+3)&~3U;tnk.vc=tn_gb?tn_vc:0;
#ifndef __WATCOMC__
 if(first&3)__builtin_trap(); /* R1 (host): the kernels store the clip arrays with aligned operands: a draw's places start on a multiple of four (tn_draw) */
#endif /* .739: mode 2 (the band without the codes, .702) deleted: T724 PURC 8% slower */ /* .700 */
 tnq_gpos2(tnkp); /* R1; .883: S74 hard-coded */
 memset(tn_done+first,0,n); /* .707: cleared at once, and tn_cc read four places a word for 0x7F (tn_hasb); a hit checked byte by byte */
 for(k=first;k<first+n;){
  if(k+4<=first+n&&!tn_hasb(tn_w4(tn_cc+k),0x7F7F7F7FUL)){k+=4;continue;}
  {const uint32_t e=k+4<=first+n?k+4:first+n;for(;k<e;k++)if(tn_cc[k]==0x7F){memset(tn_buf+k*tn_ostride,0,tn_ostride);tn_done[k]=1;}}
 } /* a position not finite: the record zeros, never sent */
 /* .698-.699: tn_vc, the viewport's own sides by place (1 left, 2 right, 4 top, 8 bottom), so a triangle wholly beyond one of them is
  * still dropped with the guard band; .700: made by tnk_pos with the positions (tnk.vc, set above), not a second loop here */
 if(!tn_s.zfold)tn_zfix(tn_buf+first*tn_ostride,n); /* R1: a depth range that is empty or runs backwards is not in the matrix: applied here */
 TNP_BACK(po);
}
/* .702: after a draw's positions (places P0 .. P0+used-1): the viewport's codes only if tnk_pos saw a vertex past a side (tn_vany: the
 * drop tests read tn_vc only then); vacc cleared for the next draw */
static uint32_t tn_vany,tn_voff; /* .703: tn_voff, the draw's places past a side of the viewport (counted when tn_vany) */
static void tn_vdone(uint32_t P0,uint32_t used) {
 tn_vany=0;tn_voff=0;
 if(tnk.vc&&(tnk.vacc[0]|tnk.vacc[1]|tnk.vacc[2]|tnk.vacc[3])){uint32_t k;tnk.first=P0;tnk.n=(used+3)&~3U;tnq_vcodes2(tnkp);tn_vany=1;vx_d3d_vcd[1]++;
  for(k=0;k+4<=used;k+=4)tn_voff+=tn_nz4(tn_w4(tn_vc+P0+k));for(;k<used;k++)tn_voff+=tn_vc[P0+k]!=0;} /* .707: four places a word */
 else if(tnk.vc)vx_d3d_vcd[0]++;
 tnk.vacc[0]=tnk.vacc[1]=tnk.vacc[2]=tnk.vacc[3]=0;
}
/* .741F (the "vxstream" core's idea, in this core's own terms): point and spot lights that cannot reach a tile of up to 32 vertices are
 * left out of its eight groups (tnk.pskip, a bit a light: tnk_plight and tnk_splight pass over it). A light is dropped only when the gap
 * between its position and the tile's eye-space box on one axis is more than its range and a margin (1% of the range, and 1e-5 of the
 * sizes that made the box and of the light's coordinate): every vertex is then farther than the range, the kernel's own range test would
 * mask its attenuation to 0 and every product it adds would be 0, so the words are the same. No number in any of it (NaN, an infinite
 * range): the comparison is false and the light stays. vx_d3d_tn_tile: [0] tiles tested, [1] lights dropped (summed over tiles),
 * [2] tiles that dropped none. A tile that drops none puts the test off for the next 1 tile, then 3, 7, 15 and at most 31 while the
 * misses go on (kept from draw to draw: lights in reach of one mesh are mostly in reach of the next); a tile that drops one starts again.
 * Whether a tile is tested never changes a word, only the work. */
uint32_t vx_d3d_tn_tile[3],vx_d3d_tn_tile_all; /* vx_d3d_tn_tile_all: groups whose tile dropped every point light (no point-light kernel run) */
static uint32_t tn_tile_wait,tn_tile_back;uint32_t vx_d3d_tn_tile_on=1; /* .742: 0 in the host test that compares the tile test's words with none (tests/tnl_dense_cases.py); not a registry value */
static uint32_t tn_tile_lights(void) {
 const float *bm=tnk.scratch[5],*lo=tnk.scratch[6],*hi=tnk.scratch[7];uint32_t k,a,m=0;
 for(k=0;k<tnk.npl;k++){const float r=tnk.pr[k][0][0];
  for(a=0;a<3;a++){const float p=tnk.pp[k][a][0],g=p<lo[a]?lo[a]-p:p>hi[a]?p-hi[a]:0.0f;
   if(g>r*1.01f+(bm[a]+(p<0.0f?-p:p))*1e-5f){m|=1UL<<k;break;}}}
 return m;
}
/* phase L: the places in list (n of them) finished by groups of four (a group's spare lanes repeat its last place) */
static void tn_soa_finish_b(const uint16_t *list,uint32_t n);
static void tn_soa_finish(const uint16_t *list,uint32_t n) {uint32_t o=TNP(2);tn_soa_finish_b(list,n);TNP_BACK(o);}
static void tn_soa_finish_b(const uint16_t *list,uint32_t n) {
 const tn_setup *s=&tn_s;
 uint32_t i,j,key[3],tile,tso[3],tsv[3],tdo[3]; /* .741F */
 /* .642 (board, VXTLP WHY and GTA3's profile on .640/.641: with the diffuse, ambient or emissive colour taken from the vertices, Direct3D
  * 8's default, every vertex went through the one-vertex code, tn_attributes: 3 of the T&L's 11 ms a frame): the kernel reads its base
  * colour and each light's colour as four lanes, so a vertex's own products are written into its lane (the one-vertex code's sums, in its
  * order) and the kernel does the rest as for a constant material. */
 const int vmat=s->lit&&!s->mconst;
 /* R1: qln, this draw's lighting is tnq_lit's (tn_ql, and with NORMALIZENORMALS a world matrix of one scale): tnq_lit4 makes the group's
  * diffuse words from the same operations as the range kernel, so a vertex has the same word whichever path its draw took. ezr: a
  * range draw keeps no tn_cw, so its fog depth is made from the position (the eye row holds W's coefficients: tn_soa_mx) */
 const int qln=tn_ql&&!(tnk.qnnorm&&s->qnu);const uint32_t ezr=tnk.eye_z_ready;
 /* .644: with the colour a material source, a draw whose vertices all carry one colour (and one normal) is lit once, as a constant
  * material's is (.643 lit every group: the grid scene's one colour had been one cached answer in the one-vertex code); and a lane
  * whose vertex has the colour its last vertex had kept its products (.644-.651; .652: tnk_cv makes a group's products at once) */
 int uniform=(tnk.haveN||vmat)&&n>=8&&!tnk.npl&&!tnk.spec;uint32_t kd=0,ks=0; /* .647: not with point lights (they depend on the vertex's place) */
#define TN_DC(v_) ((s->mat_sources&1)?(s->idif!=0xFFFFFFFFUL?u32((v_)+s->idif):0xFFFFFFFFUL):0)
#define TN_SC(v_) ((s->mat_sources&2)?(s->ispe!=0xFFFFFFFFUL?u32((v_)+s->ispe):0):0)
#define TN_SAME(v_) ((!tnk.haveN||(u32((v_)+s->inormal)==key[0]&&u32((v_)+s->inormal+4)==key[1]&&u32((v_)+s->inormal+8)==key[2]))&&(!vmat||(TN_DC(v_)==kd&&TN_SC(v_)==ks)))
 /* Try reuse only when the first eight normals agree. The first group
  * still runs the full SSE2 kernel and supplies the diffuse words. */
 if(uniform){
  const uint8_t *p=tn_sp[list[0]];
  key[0]=key[1]=key[2]=0;
  if(tnk.haveN){key[0]=u32(p+s->inormal);key[1]=u32(p+s->inormal+4);key[2]=u32(p+s->inormal+8);}
  if(vmat){kd=TN_DC(p);ks=TN_SC(p);}
  for(j=1;j<8;j++){
   p=tn_sp[list[j]];
   if(!TN_SAME(p)){uniform=0;break;}
  }
 }
 if(tn_frn)tnk.eye_z_ready=0;
 if(qln)tnk.os[0]=tnk.os[1]=tnk.os[2]=tnk.os[3]=0xFF000000UL;
 {uint32_t k;for(k=0;k<3;k++){tso[k]=0xFFFFFFFFUL;tsv[k]=0;tdo[k]=0;}
  for(k=0;k<tn_sets&&k<3;k++){tdo[k]=tn_toff[k];if(s->idx[k]<s->ins){tso[k]=s->itex[s->idx[k]];tsv[k]=s->itn[s->idx[k]]>1;}}}
 /* .741F: the tile test only where it can pay: three or more point or spot lights with a finite range, 16 places or more */
 {uint32_t k,fin=0;tile=0;tnk.pskip=0;
  if(vx_d3d_tn_tile_on&&tnk.lit&&tnk.npl>=3&&n>=16){for(k=0;k<tnk.npl;k++)if(tnk.pr[k][0][0]<1e18f)fin++;tile=fin>=3;}}
 for(i=0;i<n;i+=4){
  uint32_t o4[4];
  if(tile&&!(i&31)){
   if(tn_tile_wait){tn_tile_wait--;tnk.pskip=0;}
   else{uint32_t k,m;TNK_BOUNDS(tnkp,tn_sp,list+i,n-i>32?32:n-i);m=tn_tile_lights();tnk.pskip=m;vx_d3d_tn_tile[0]++;
    if(m){for(k=0;k<8;k++)vx_d3d_tn_tile[1]+=(m>>k)&1;tn_tile_back=0;}
    else{vx_d3d_tn_tile[2]++;if(tn_tile_back<5)tn_tile_back++;tn_tile_wait=(1UL<<tn_tile_back)-1UL;}}}
  /* .743: the merged core's prefetch of the next group's vertex and normal removed (T742, VX855: the gather 11% slower; VX900 no gain) */
  if(uniform&&i>=8){
   for(j=0;j<4&&i+j<n;j++){
    const uint8_t *p=tn_sp[list[i+j]];
    if(!TN_SAME(p)){uniform=0;break;}
   }
  }
  tnk.reuse_diffuse=uniform&&i!=0;
  for(j=0;j<4;j++){uint32_t o=list[i+j<n?i+j:n-1];const uint8_t *v=tn_sp[o];o4[j]=o;
   if(tnk.eye_z_ready)tnk.gz[j]=tn_cw[o];
   else if(tnk.fogmode||tnk.npl||tnk.spec){tnk.gx[j]=tf(v);tnk.gy[j]=tf(v+4);tnk.gz[j]=tf(v+8);}
   if(tnk.haveN&&!tnk.reuse_diffuse){tnk.gnx[j]=tf(v+s->inormal);tnk.gny[j]=tf(v+s->inormal+4);tnk.gnz[j]=tf(v+s->inormal+8);}
   if(vmat&&!tnk.reuse_diffuse){tnk.gdc[j]=s->idif!=0xFFFFFFFFUL?u32(v+s->idif):0xFFFFFFFFUL;tnk.gsc[j]=s->ispe!=0xFFFFFFFFUL?u32(v+s->ispe):0;} /* .652: the colour words for tnk_cv */
   if(!tnk.lit){tnk.gdc[j]=s->idif!=0xFFFFFFFFUL?u32(v+s->idif):0xFFFFFFFFUL;tnk.gsc[j]=s->ispe!=0xFFFFFFFFUL?u32(v+s->ispe):0;
    if(!tnk.fogmode){tnk.od[j]=tnk.gdc[j];tnk.os[j]=(!s->fog&&!tn_tfog&&s->ispe!=0xFFFFFFFFUL)? /* .848 (9c) */tnk.gsc[j]:(tnk.gsc[j]&0x00FFFFFFUL)|0xFF000000UL;}} /* .765 (item 3): with FOGVERTEXMODE NONE the specular alpha passed through */ /* .643: unlit, no fog: the kernel's answer, without the call */
  }
  {const uint32_t ko=TNP(7); /* .652: the kernels apart from the gather and the records (vx_d3d_tnp[7]) */
  tnk.nready=0;tnk.eready=0; /* .707: this group's normals and position not made yet (tnk_nrm, tnk_eyepos); review (rev10): before the
   * tnq_lit branch too, which makes neither: a generated set read the last eye-space draw's normals (nv) there */
  if(qln){if(!tnk.reuse_diffuse)tnq_lit4p(tnkp);}else{ /* .883: S73 hard-coded */
  if(vmat&&!tnk.reuse_diffuse)tnk_cv2_b(tnkp,tn_lbase); /* .900J (S209); .900L hard-coded (T900J: noise on four boards, on as they ran): the one-pass build only */ /* .900D: S190 hard-coded (the _a builds deleted) */ /* .883: S80 hard-coded */ /* .652: every lane's products at once (the scalar loop and its lane cache removed) */
  tnk.sdone=0; /* .697: set by tnk_splight when it made the specular sums */
  if(tnk.lit&&tnk.npl){ /* .707: with spot lights or specular lighting clang's tnk_splight, reading lbase and keeping the normals and
   * position for tnk_light and tnk_spec; point lights alone the hand-written tnk_plight as before (fewer instructions), from base */
   if(tnk.pskip==(1UL<<tnk.npl)-1UL){memcpy(tnk.base,tn_lbase,sizeof(tn_lbase));vx_d3d_tn_tile_all++;} /* .741F: the tile test dropped every point and
    * spot light: the group as one of a draw with none (the base colour as it is; tnk_light makes the normals and tnk_spec the directional
    * lights' specular sums, the operations tnk_splight would have done first: the same bits) */
   else{if(tnk.nspot||tnk.spec)tnk_splight_b(tnkp);else TNK_PLIGHT(tnkp); /* .883: S80 hard-coded */ /* .741F: tnk_plight reads lbase itself */
   vx_d3d_tn_plg++;}} /* .659: with specular lighting the C kernel (.697: which makes the specular sums too) */ /* .647; vx_d3d_tn_plg: groups of four lit by point lights (QueryPhases 393) */
  if((!tnk.reuse_diffuse||tnk.fogmode)&&(tnk.lit||tnk.fogmode)){if(tnk.nready)TNK_LIGHTK(tnkp);else TNK_LIGHT(tnkp);} /* .746 */ /* .741: light_k when the point-light kernel already normalized (it loads nv); tnk_light when it must make the normal. Same products either way */
  if(tnk.spec)tnk_spec_b(tnkp);} /* .651; .883: S80 hard-coded */
  TNP_BACK(ko);}
  for(j=0;j<4&&i+j<n;j++){const uint32_t o=o4[j];uint32_t *r=(uint32_t*)(void*)(tn_buf+o*tn_ostride),k;const uint8_t *v=tn_sp[o];
   r[4]=tnk.od[j];r[5]=tnk.os[j];
   if(tn_soa_tex){float e[4]={0,0,0,0},nn[4]={0,0,0,0};const int hn=s->inormal!=0xFFFFFFFFUL; /* .653: as tn_attributes */
    /* .709 (speed list; owner: last-bit differences accepted): a generated set's eye-space position and normal from the group's (ev, nv:
     * made by tnk_splight, SIMD) when they were made, not again by the one-vertex code (tn_x4, and tn_normal's square root by three
     * Newton divides and three divides: 6i's tn_sqrt 5% and part of tn_texsets' 11%); the normal can differ in its last bits */
    if(s->gen_eye){if(tnk.eready){e[0]=tnk.ev[0][j];e[1]=tnk.ev[1][j];e[2]=tnk.ev[2][j];}else tn_x4(s->wv,(const float*)(const void*)v,e);}
    if(hn&&s->gen_normal){if(tnk.nready){nn[0]=tnk.nv[0][j];nn[1]=tnk.nv[1][j];nn[2]=tnk.nv[2][j];}else tn_normal(s,v,nn);}
    tn_texsets(o,v,e,nn,hn,r);}
   else for(k=0;k<tn_sets;k++){uint32_t u=0,vv=0; /* .741F: each set's source offset, second coordinate and output word worked out once a call (tso, tsv, tdo) */
    if(tso[k]!=0xFFFFFFFFUL){const uint8_t *q=v+tso[k];u=u32(q);vv=tsv[k]?u32(q+4):0;} /* .653: a set the vertex lacks: 0, as tn_attributes */
    if((u&0x7F800000UL)==0x7F800000UL)u=0;if((vv&0x7F800000UL)==0x7F800000UL)vv=0; /* a non-finite coordinate: 0 (the VxD refuses them) */
    r[tdo[k]]=u;r[tdo[k]+1]=vv;}
   tn_done[o]=1;}
  vx_d3d_tn[8]+=s->lit?(i+4<=n?4:n-i):0;if(s->fog)vx_d3d_tn[9]+=i+4<=n?4:n-i;
 }
 tnk.pskip=0; /* .741F: no tile's answer left for another draw */
 tnk.eye_z_ready=ezr;
#undef TN_DC
#undef TN_SC
#undef TN_SAME
}
#endif /* VX_TNK_FRAME_ONLY */
