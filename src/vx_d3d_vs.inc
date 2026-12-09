/* vx_d3d_vs.inc (.829): Direct3D 8 vertex shaders, stage 1: a vs.1.0 / vs.1.1 program decoded once (vx_vs_compile) and run one vertex at
 * a time (vx_vs_run) by these rules, which the host test (tests/vs_host.c) checks against an independent reference:
 *   registers   v0-v15 inputs (from the declaration; an input it does not load is 0, 0, 0, 1), r0-r11 temporaries (0 at the start),
 *               c0-c95 constants (one out of range, by a0 or not, reads 0), a0.x (an integer: mov a0.x takes floor of the source),
 *               outputs oPos, oD0, oD1, oT0-oT7, oFog (x), oPts (x); an output not written is 0, 0, 0, 0 except oD0 (1, 1, 1, 1:
 *               white, Direct3D 8's own engine, .831) and oFog (1: no fog).
 *   sources     a swizzle and a negate; c[a0.x + n] relative addressing on constants
 *   scalar ops  rcp, rsq, exp, log, expp, logp take the source's w after its swizzle (a replicate swizzle makes it the named one)
 *   rcp         1 / x; x 1 gives 1 exactly, x 0 gives +infinity
 *   rsq         1 / sqrt(|x|); 1 gives 1, 0 gives +infinity
 *   exp         2^x in every channel;  log: log2(|x|) in every channel, 0 gives -FLT_MAX
 *   expp        (2^floor(x), x - floor(x), 2^x, 1);  logp: (exponent of |x|, mantissa of |x| in [1, 2), log2(|x|), 1); 0: (-FLT_MAX, 1, -FLT_MAX, 1)
 *   lit         (1, max(x, 0), x > 0 and y > 0 ? y^w : 0, 1), w held to -128 .. 128
 *   dst         (1, a.y * b.y, a.z, b.w);  frc: x - floor(x);  slt / sge: 1 or 0;  min / max per channel
 *   m4x4, m4x3, m3x4, m3x3, m3x2: dp4 / dp3 of the source against the next 4 / 3 / 2 registers from the second source's
 *   a write takes effect after the instruction's sources are read; a write mask leaves the other channels.
 * Not checked here (the runtime validates a program before the driver sees it): register-port limits, read-before-write. */
#ifndef VX_D3D_VS_INC
#define VX_D3D_VS_INC
#include <math.h>
#include <float.h>
#include <string.h>
#define VX_VS_MAXI 128U
static float vx_vs_inf(void) {union{uint32_t u;float f;}x;x.u=0x7F800000UL;return x.f;}
#define VX_FLOOR(x) ((float)floor((double)(x)))
#define VX_FABS(x) ((float)fabs((double)(x)))
#define VX_VS_NC 96U
typedef struct {uint8_t type,neg,rel,pad;uint16_t reg;uint8_t sw[4];} vx_vs_src; /* sw[k]: the source channel read for channel k */
typedef struct {uint8_t op,dtype,dmask,pad;uint16_t dreg,pad2;vx_vs_src s[3];} vx_vs_ins;
/* .832: the program for the four-vertex kernel (vsq_run, vx_d3d_tnl_soa.inc part 3: the same layout as its vsq_ins, checked there) */
typedef struct {uint32_t ty,reg,rel,neg,sw;} vx_vsq_src;
typedef struct {uint32_t op,dt,dreg,dmask;vx_vsq_src s[3];} vx_vsq_ins;
typedef struct {uint32_t ok,why,ver,n,outs,tmask;uint32_t ndef;uint16_t defreg[VX_VS_NC];float def[VX_VS_NC][4];vx_vs_ins i[VX_VS_MAXI];
 uint32_t qok;vx_vsq_ins q[VX_VS_MAXI];uint32_t vmask;} vx_vs_prog; /* .836: vmask the v registers read */ /* qok: every instruction one the kernel runs (not exp, log, lit, expp, logp) */
/* outs: bit 0 oPos, 1 oD0, 2 oD1, 3 oFog, 4 oPts written; tmask: the oT registers written */
typedef struct {float pos[4],d[2][4],t[8][4],fog,pts;} vx_vs_out;
/* why: 1 version, 2 an instruction, 3 a register, 4 too many instructions, 5 the tokens end early */
static int vx_vs_nsrc(uint32_t op) {
 switch(op){case 0:return 0;case 1:case 6:case 7:case 14:case 15:case 16:case 19:case 78:case 79:return 1;
  case 2:case 3:case 5:case 8:case 9:case 10:case 11:case 12:case 13:case 17:case 20:case 21:case 22:case 23:case 24:return 2;
  case 4:return 3;}
 return -1;
}
static int vx_vs_compile(const uint32_t *tok,uint32_t ntok,vx_vs_prog *p) {
 uint32_t k=1;
 memset(p,0,sizeof(*p));
 #define VS_FAIL(w) do{p->why=(w);return 0;}while(0)
 if(!ntok)VS_FAIL(5);
 p->ver=tok[0];
 if(tok[0]!=0xFFFE0100UL&&tok[0]!=0xFFFE0101UL)VS_FAIL(1);
 for(;;){uint32_t t,op,j;int ns;vx_vs_ins *q;
  if(k>=ntok)VS_FAIL(5);
  t=tok[k++];op=t&0xFFFFUL;
  if(op==0xFFFFUL)break;
  if(op==0xFFFEUL){k+=(t>>16)&0x7FFFUL;continue;}
  if(op==81){uint32_t d;if(k+5>ntok)VS_FAIL(5);d=tok[k]; /* def c_n */
   if(((d>>28)&7)!=2||(d&0x7FF)>=VX_VS_NC)VS_FAIL(3);
   if(p->ndef<VX_VS_NC){p->defreg[p->ndef]=(uint16_t)(d&0x7FF);for(j=0;j<4;j++){union{uint32_t u;float f;}c;c.u=tok[k+1+j];p->def[p->ndef][j]=c.f;}p->ndef++;}
   k+=5;continue;}
  ns=vx_vs_nsrc(op);if(ns<0)VS_FAIL(2);
  if(op==0)continue;
  if(p->n>=VX_VS_MAXI)VS_FAIL(4);
  q=&p->i[p->n];memset(q,0,sizeof(*q));q->op=(uint8_t)op;
  if(k+1+(uint32_t)ns>ntok)VS_FAIL(5);
  {uint32_t d=tok[k++],ty=(d>>28)&7,r=d&0x7FF;
   q->dtype=(uint8_t)ty;q->dreg=(uint16_t)r;q->dmask=(uint8_t)((d>>16)&0xF);if(!q->dmask)q->dmask=0xF;
   if(ty==0){if(r>=12)VS_FAIL(3);}
   else if(ty==3){if(r!=0)VS_FAIL(3);}                 /* a0 */
   else if(ty==4){if(r>2)VS_FAIL(3);p->outs|=r==0?1U:r==1?8U:16U;}
   else if(ty==5){if(r>1)VS_FAIL(3);p->outs|=r?4U:2U;}
   else if(ty==6){if(r>7)VS_FAIL(3);p->tmask|=1U<<r;}
   else VS_FAIL(3);}
  for(j=0;j<(uint32_t)ns;j++){uint32_t s=tok[k++],ty=(s>>28)&7,r=s&0x7FF,sw=(s>>16)&0xFF,m=(s>>24)&0xF,c;vx_vs_src *o=&q->s[j];
   o->type=(uint8_t)ty;o->reg=(uint16_t)r;o->rel=(uint8_t)((s>>13)&1);
   if(m!=0&&m!=1){VS_FAIL(3);}
   o->neg=(uint8_t)m;
   for(c=0;c<4;c++)o->sw[c]=(uint8_t)((sw>>(2*c))&3);
   if(ty==0){if(r>=12)VS_FAIL(3);}else if(ty==1){if(r>=16)VS_FAIL(3);}else if(ty==2){if(!o->rel&&r>=VX_VS_NC)VS_FAIL(3);}else if(ty==3){if(r)VS_FAIL(3);}else VS_FAIL(3);
   if(o->rel&&ty!=2)VS_FAIL(3);
   if(ty==1){p->vmask|=1UL<<r;if(op>=20&&op<=24&&j==1){uint32_t rw;for(rw=1;rw<4&&r+rw<16;rw++)p->vmask|=1UL<<(r+rw);}}} /* .836 (a matrix's rows from v too) */
  if(op>=20&&op<=24){const vx_vs_src *m=&q->s[1];const uint32_t rows=op==20||op==22?4U:op==24?2U:3U,last=(uint32_t)m->reg+rows-1U; /* .830 (advisor 6i): every row of a matrix in range */
   if((m->type==0&&last>=12U)||(m->type==1&&last>=16U)||(m->type==2&&!m->rel&&last>=VX_VS_NC))VS_FAIL(3);}
  p->n++;}
 #undef VS_FAIL
 {uint32_t n,j;p->qok=1; /* .832: the four-vertex kernel's form */
  for(n=0;n<p->n;n++){const vx_vs_ins *q=&p->i[n];vx_vsq_ins *o=&p->q[n];
   if(q->op==14||q->op==15||q->op==16||q->op==78||q->op==79)p->qok=0;
   o->op=q->op;o->dt=q->dtype;o->dreg=q->dreg;o->dmask=q->dmask;
   for(j=0;j<3;j++){const vx_vs_src *a=&q->s[j];o->s[j].ty=a->type;o->s[j].reg=a->reg;o->s[j].rel=a->rel;o->s[j].neg=a->neg;
    o->s[j].sw=(uint32_t)a->sw[0]|(uint32_t)a->sw[1]<<2|(uint32_t)a->sw[2]<<4|(uint32_t)a->sw[3]<<6;}}}
 p->ok=1;return 1;
}
typedef struct {float r[12][4];int32_t a0;} vx_vs_regs;
static void vx_vs_fetch(const vx_vs_src *s,const vx_vs_regs *g,const float (*v)[4],const float (*c)[4],float *o) {
 const float *p;static const float zero[4]={0,0,0,0};uint32_t k;
 switch(s->type){
  case 0:p=g->r[s->reg];break;
  case 1:p=v[s->reg];break;
  case 2:{long i=(long)s->reg+(s->rel?(long)g->a0:0L);p=(i>=0&&i<(long)VX_VS_NC)?c[i]:zero;}break;
  default:{static float a[4];a[0]=a[1]=a[2]=a[3]=(float)g->a0;p=a;}break;}
 for(k=0;k<4;k++){float x=p[s->sw[k]];o[k]=s->neg?-x:x;}
}
static float vx_vs_dp(const float *a,const float *b,int n) {float s=a[0]*b[0]+a[1]*b[1]+a[2]*b[2];if(n==4)s+=a[3]*b[3];return s;}
/* one vertex: v[16][4] the inputs, c[96][4] the constants; o the outputs */
static void vx_vs_run(const vx_vs_prog *p,const float (*v)[4],const float (*c)[4],vx_vs_out *o) {
 vx_vs_regs g;uint32_t n;
 memset(&g,0,sizeof(g));memset(o,0,sizeof(*o));o->fog=1.0f;o->d[0][0]=o->d[0][1]=o->d[0][2]=o->d[0][3]=1.0f; /* .831 (VXCRACK N21d, T830: Direct3D 8's own engine draws white for a program that writes no oD0): oD0 starts as 1 1 1 1 */
 for(n=0;n<p->n;n++){const vx_vs_ins *q=&p->i[n];float a[4],b[4],e[4],res[4];uint32_t k;
  if(vx_vs_nsrc(q->op)>=1)vx_vs_fetch(&q->s[0],&g,v,c,a);
  if(vx_vs_nsrc(q->op)>=2&&q->op<20)vx_vs_fetch(&q->s[1],&g,v,c,b);
  if(vx_vs_nsrc(q->op)>=3)vx_vs_fetch(&q->s[2],&g,v,c,e);
  switch(q->op){
   case 1:for(k=0;k<4;k++)res[k]=a[k];break;
   case 2:for(k=0;k<4;k++)res[k]=a[k]+b[k];break;
   case 3:for(k=0;k<4;k++)res[k]=a[k]-b[k];break;
   case 4:for(k=0;k<4;k++)res[k]=a[k]*b[k]+e[k];break;
   case 5:for(k=0;k<4;k++)res[k]=a[k]*b[k];break;
   case 6:{float x=a[3],y=x==1.0f?1.0f:x==0.0f?vx_vs_inf():1.0f/x;for(k=0;k<4;k++)res[k]=y;}break;
   case 7:{float x=VX_FABS(a[3]),y=x==1.0f?1.0f:x==0.0f?vx_vs_inf():(float)(1.0/sqrt((double)x));for(k=0;k<4;k++)res[k]=y;}break;
   case 8:{float s=vx_vs_dp(a,b,3);for(k=0;k<4;k++)res[k]=s;}break;
   case 9:{float s=vx_vs_dp(a,b,4);for(k=0;k<4;k++)res[k]=s;}break;
   case 10:for(k=0;k<4;k++)res[k]=a[k]<b[k]?a[k]:b[k];break;
   case 11:for(k=0;k<4;k++)res[k]=a[k]>=b[k]?a[k]:b[k];break;
   case 12:for(k=0;k<4;k++)res[k]=a[k]<b[k]?1.0f:0.0f;break;
   case 13:for(k=0;k<4;k++)res[k]=a[k]>=b[k]?1.0f:0.0f;break;
   case 14:{float y=(float)pow(2.0,(double)a[3]);for(k=0;k<4;k++)res[k]=y;}break;
   case 15:{float x=VX_FABS(a[3]),y=x==0.0f?-FLT_MAX:(float)(log((double)x)/log(2.0));for(k=0;k<4;k++)res[k]=y;}break;
   case 16:{float x=a[0],y=a[1],w=a[3];if(w<-128.0f)w=-128.0f;if(w>128.0f)w=128.0f;
    res[0]=1.0f;res[1]=x>0.0f?x:0.0f;res[2]=(x>0.0f&&y>0.0f)?(float)pow((double)y,(double)w):0.0f;res[3]=1.0f;}break;
   case 17:res[0]=1.0f;res[1]=a[1]*b[1];res[2]=a[2];res[3]=b[3];break;
   case 19:for(k=0;k<4;k++)res[k]=a[k]-VX_FLOOR(a[k]);break;
   case 20:case 21:case 22:case 23:case 24:{
    const int len=(q->op==20||q->op==21)?4:3,rows=q->op==20||q->op==22?4:q->op==24?2:3;int rr;
    for(k=0;k<4;k++)res[k]=0.0f;
    for(rr=0;rr<rows;rr++){vx_vs_src s=q->s[1];s.reg=(uint16_t)(s.reg+rr);vx_vs_fetch(&s,&g,v,c,b);res[rr]=vx_vs_dp(a,b,len);}}
    break;
   case 78:{float x=a[3],f=VX_FLOOR(x);res[0]=(float)pow(2.0,(double)f);res[1]=x-f;res[2]=(float)pow(2.0,(double)x);res[3]=1.0f;}break;
   case 79:{float x=VX_FABS(a[3]);
    if(x==0.0f||!(x==x)){res[0]=-FLT_MAX;res[1]=1.0f;res[2]=-FLT_MAX;res[3]=1.0f;}
    else if(x>FLT_MAX){res[0]=FLT_MAX;res[1]=1.0f;res[2]=FLT_MAX;res[3]=1.0f;} /* .862 (REVIEW_860F 67s): infinity (frexp leaves its exponent unset) */
    else{int ex;double m=frexp((double)x,&ex);res[0]=(float)(ex-1);res[1]=(float)(m*2.0);res[2]=(float)(log((double)x)/log(2.0));res[3]=1.0f;}}
    break;
   default:for(k=0;k<4;k++)res[k]=0.0f;break;}
  {float *d=0;
   switch(q->dtype){
    case 0:d=g.r[q->dreg];break;
    case 3:if(q->dmask&1){const float f=VX_FLOOR(res[0]);g.a0=!(f>-1024.0f)?-1024:f>1024.0f?1024:(int32_t)f;}break; /* .830: held to +-1024 before the conversion (NaN: -1024, read as 0); floor or nearest: VXCRACK N21 decides */
    case 4:if(q->dreg==0)d=o->pos;else if(q->dreg==1){if(q->dmask&1)o->fog=res[0];}else{if(q->dmask&1)o->pts=res[0];}break;
    case 5:d=o->d[q->dreg&1];break;
    case 6:d=o->t[q->dreg&7];break;}
   if(d)for(k=0;k<4;k++)if(q->dmask&(1U<<k))d[k]=res[k];}}
}
/* .832 (vertex shader stage 2): four vertices at once. The frame is the kernel's vsq_frame (vx_d3d_tnl_soa.inc part 1, the same words:
 * checked there); vx_vsq_kernel runs it (the SSE kernel vsq_run, the board's bytes or the host's C). in[l] lane l's 16 inputs; o[l] its
 * outputs; lanes 1-4 (the unused ones run on lane 0's inputs and are not read). A program the kernel does not take runs lane by lane. */
typedef struct {float r[12][4][4],v[16][4][4],o[13][4][4],k[9][4];int a0[4];const float *c;const vx_vsq_ins *ins;uint32_t n,pad;} vx_vsq_frame;
extern uint32_t vx_vs_quad_on,vx_d3d_sse2; /* the kernel used: the switch, and SSE2 present for this call (vx_d3d_hal.c save_mx) */
extern void vx_vsq_kernel(vx_vsq_frame *f);
static void vx_vs_run4(const vx_vs_prog *p,const float (*const *in)[4],uint32_t lanes,const float (*c)[4],vx_vs_out *o) {
 static uint8_t mem[sizeof(vx_vsq_frame)+64];vx_vsq_frame *f=(vx_vsq_frame*)(void*)(((uintptr_t)mem+63)&~(uintptr_t)63);uint32_t l,r,k;
 if(!p->qok||!vx_vs_quad_on||!vx_d3d_sse2){for(l=0;l<lanes;l++)vx_vs_run(p,in[l],c,&o[l]);return;}
 /* .836 (T835: 19s the driver 0.07x Direct3D's own; host profile: the 16 x 4 x 4 copy in and 13 x 4 out were most of the time, the kernel
  * 15%): only the v registers the program reads go in, only the outputs it writes come out (the rest take their defaults) */
 for(r=0;r<16;r++)if(p->vmask&(1UL<<r)){float *d=&f->v[r][0][0];const float *s0=in[0][r],*s1=in[lanes>1?1:0][r],*s2=in[lanes>2?2:0][r],*s3=in[lanes>3?3:0][r];
  for(k=0;k<4;k++){d[4*k]=s0[k];d[4*k+1]=s1[k];d[4*k+2]=s2[k];d[4*k+3]=s3[k];}}
 for(l=0;l<4;l++){union{uint32_t u;float x;}sg,inf;sg.u=0x80000000UL;inf.u=0x7F800000UL;
  f->k[0][l]=1.0f;f->k[1][l]=sg.x;f->k[2][l]=inf.x;f->k[3][l]=-1024.0f;f->k[4][l]=1024.0f;f->k[5][l]=8388608.0f;f->k[6][l]=-1.0f;f->k[7][l]=0.0f;f->k[8][l]=0.0f;}
 f->c=&c[0][0];f->ins=p->q;f->n=p->n;
 vx_vsq_kernel(f);
 for(l=0;l<lanes;l++){vx_vs_out *q=&o[l];
  for(k=0;k<4;k++){q->pos[k]=(p->outs&1U)?f->o[0][k][l]:0.0f;q->d[0][k]=(p->outs&2U)?f->o[1][k][l]:1.0f;q->d[1][k]=(p->outs&4U)?f->o[2][k][l]:0.0f;}
  for(r=0;r<8;r++)if(p->tmask&(1U<<r))for(k=0;k<4;k++)q->t[r][k]=f->o[3+r][k][l];else q->t[r][0]=q->t[r][1]=q->t[r][2]=q->t[r][3]=0.0f;
  q->fog=(p->outs&8U)?f->o[11][0][l]:1.0f;q->pts=(p->outs&16U)?f->o[12][0][l]:0.0f;}
}
/* The declaration of a programmable shader: each input register's stream, offset and type (D3DVSDT: 0 FLOAT1, 1 FLOAT2, 2 FLOAT3, 3 FLOAT4,
 * 4 D3DCOLOR, 5 UBYTE4, 6 SHORT2, 7 SHORT4), and the constants it sets (loaded when the shader is set) */
typedef struct {uint32_t have;uint8_t stream[16],type[16];uint16_t off[16];uint16_t smask,sneed[16];uint32_t nconst;uint16_t creg[VX_VS_NC];float cval[VX_VS_NC][4];} vx_vs_decl;
static int vx_vs_decl_parse(const uint8_t *d,uint32_t bytes,vx_vs_decl *o) {
 static const uint8_t size[8]={4,8,12,16,4,4,4,8};
 uint32_t k,n=bytes/4,stream=0,soff[16];
 memset(o,0,sizeof(*o));memset(soff,0,sizeof(soff));
 if(bytes&3)return 0; /* .900L (H04 B5): whole tokens only */
 for(k=0;k<n;k++){uint32_t t=(uint32_t)d[k*4]|(uint32_t)d[k*4+1]<<8|(uint32_t)d[k*4+2]<<16|(uint32_t)d[k*4+3]<<24,ty=t>>29;
  if(t==0xFFFFFFFFUL)break;
  if(ty==0)continue;
  if(ty==1){if(t&0x10000000UL)return 0;stream=t&15;continue;}
  if(ty==2){uint32_t reg,dt;
   if(t&0x10000000UL){soff[stream]+=((t>>16)&15)*4;continue;}
   reg=t&31;dt=(t>>16)&15;if(reg>15||dt>7)return 0;
   o->have|=1UL<<reg;o->stream[reg]=(uint8_t)stream;o->type[reg]=(uint8_t)dt;o->off[reg]=(uint16_t)soff[stream];
   soff[stream]+=size[dt];if(soff[stream]>2048U)return 0;
   o->smask|=(uint16_t)(1U<<stream);if(soff[stream]>o->sneed[stream])o->sneed[stream]=(uint16_t)soff[stream];
   continue;}
  if(ty==4){uint32_t cnt=(t>>25)&15,addr=t&127,j,c;
   if(k+cnt*4>=n)return 0;
   for(j=0;j<cnt;j++){if(addr+j<VX_VS_NC&&o->nconst<VX_VS_NC){o->creg[o->nconst]=(uint16_t)(addr+j);
     for(c=0;c<4;c++){const uint8_t *q=d+(k+1+j*4+c)*4;union{uint32_t u;float f;}x;x.u=(uint32_t)q[0]|(uint32_t)q[1]<<8|(uint32_t)q[2]<<16|(uint32_t)q[3]<<24;o->cval[o->nconst][c]=x.f;}
     o->nconst++;}}
   k+=cnt*4;continue;}
  if(ty==5){k+=(t>>24)&31;if(k>=n)return 0;continue;} /* .830: cut short */
  return 0;} /* the tessellator */
 if(k>=n)return 0; /* .900L (R18_900K H04 B5): no END token: a cut declaration */
 return 1;
}
/* .862 (REVIEW_860F 67t): D3DCOLOR's k / 255 from a table (the same division, done once: exact) */
static float vx_vs_c255[256];static int vx_vs_c255_ok;
static void vx_vs_c255_init(void) {uint32_t k;for(k=0;k<256;k++){volatile float d=(float)k;vx_vs_c255[k]=d/255.0f;}vx_vs_c255_ok=1;}
/* one input register from its element */
static void vx_vs_load(uint32_t type,const uint8_t *p,float *o) {
 uint32_t k;union{uint32_t u;float f;}x;
 o[0]=o[1]=o[2]=0.0f;o[3]=1.0f;
 switch(type){
  case 0:case 1:case 2:case 3:for(k=0;k<=type;k++){x.u=(uint32_t)p[k*4]|(uint32_t)p[k*4+1]<<8|(uint32_t)p[k*4+2]<<16|(uint32_t)p[k*4+3]<<24;o[k]=x.f;}break;
  case 4:if(!vx_vs_c255_ok)vx_vs_c255_init();o[0]=vx_vs_c255[p[2]];o[1]=vx_vs_c255[p[1]];o[2]=vx_vs_c255[p[0]];o[3]=vx_vs_c255[p[3]];break;
  case 5:for(k=0;k<4;k++)o[k]=(float)p[k];break;
  case 6:o[0]=(float)(int16_t)(p[0]|p[1]<<8);o[1]=(float)(int16_t)(p[2]|p[3]<<8);break;
  case 7:for(k=0;k<4;k++)o[k]=(float)(int16_t)(p[k*2]|p[k*2+1]<<8);break;}
}
/* .900L (S241, R18_900K H04 S6): vx_vs_load with FLOAT1-FLOAT4 read as whole words (x86 reads them unaligned; the same bits as the byte
 * assembly, little-endian); the other types as vx_vs_load */
#if defined(__GNUC__)
typedef uint32_t __attribute__((may_alias,aligned(1))) vx_vs_u32a;
#else
typedef uint32_t vx_vs_u32a;
#endif
static void vx_vs_load_w(uint32_t type,const uint8_t *p,float *o) {
 if(type<=3){union{uint32_t u;float f;}x;const vx_vs_u32a *w=(const vx_vs_u32a*)p;
  x.u=w[0];o[0]=x.f;if(type>=1){x.u=w[1];o[1]=x.f;}else o[1]=0.0f;if(type>=2){x.u=w[2];o[2]=x.f;}else o[2]=0.0f;if(type>=3){x.u=w[3];o[3]=x.f;}else o[3]=1.0f;return;}
 vx_vs_load(type,p,o);
}
/* ---- clipping and projection (the T&L's job for a shader's outputs) ----
 * A vertex as the clipper holds it: the clip-space position and every output it carries, interpolated linearly in clip space (as
 * Direct3D's own clipper does). Planes, in this order: 0 <= z, z <= w (near and far), then x and y against the band b[0..3] (NDC: x0 <= x/w
 * <= x1, y0 <= y/w <= y1), the fixed-function T&L's guard band (tc.gb: half a viewport past each side plus 2 pixels, held inside the
 * engine's -4096..4095). .830 (advisor 6c, 6d, 6f): an edge is always cut from its inside vertex toward the outside one, so two triangles
 * sharing it get the same point; only a strict crossing cuts (a vertex on a plane adds no copy of itself); a position that is not finite,
 * or a w that is not above 0 after clipping, leaves its primitive out (before .830 a NaN reached the emitter and the packet check refused
 * the whole packet); the band is per side (one number from the viewport's centre could reach past 4095 for a small viewport far right). */
#define VX_VS_NA 41 /* d0 4, d1 4, fog 1, t 32 */
typedef struct {float p[4],a[VX_VS_NA];} vx_vs_cv;
/* .843 (REVIEW_841K 7a): the colours (oD0, oD1) and the fog factor held to 0..1 here, before a clipped triangle interpolates them, as
 * Direct3D clamps the outputs first and then clips (-0.5 and 1.0 at an edge's ends gave 0.25 at its middle, Direct3D 0.5); a NaN is 0, as
 * vx_vs_byte made it */
static float vx_vs_c01(float x) {return x>0.0f?(x<1.0f?x:1.0f):0.0f;}
static int vx_vs_fin1(float x); /* (below) */
static void vx_vs_cv_from(const vx_vs_out *o,vx_vs_cv *v) {int k;memcpy(v->p,o->pos,16);for(k=0;k<8;k++)v->a[k]=vx_vs_c01(o->d[k>>2][k&3]);v->a[8]=vx_vs_c01(o->fog);for(k=0;k<32;k++){const float t=o->t[k>>2][k&3];v->a[9+k]=vx_vs_fin1(t)?t:0.0f;}} /* .871 (CRITIQUE_R9_868_B R9-28): a texture output
 * that is no number is 0 before the clipper interpolates it (inf mixed with a finite value stayed inf, then vx_vs_emit made it 0): new
 * vertices interpolate toward 0, as the fixed-function path cleans its sets before clipping (tn_texsets); vx_vs_emit keeps its own test */
/* .869 (CRITIQUE_R8_866_U2 14): in double (b * w past ~1.7e38 overflowed to infinity in float: the cut's t was NaN and the primitive, the
 * case .852's 39o keeps, was dropped) */
static double vx_vs_plane(const float *p,int k,const float *b) {
 switch(k){case 0:return p[2];case 1:return (double)p[3]-p[2];case 2:return p[0]-(double)b[0]*p[3];case 3:return (double)b[1]*p[3]-p[0];case 4:return p[1]-(double)b[2]*p[3];default:return (double)b[3]*p[3]-p[1];}
}
/* .852 (REVIEW_850C 39o): finite by the bits (past 3.0e38 called infinite: a legal clip coordinate up to 3.4e38, divided by W, lost its primitive) */
static int vx_vs_fin1(float x) {union{float f;uint32_t u;}c;c.f=x;return (c.u&0x7F800000UL)!=0x7F800000UL;}
static int vx_vs_finite(const float *p) {return vx_vs_fin1(p[0])&&vx_vs_fin1(p[1])&&vx_vs_fin1(p[2])&&vx_vs_fin1(p[3]);}
static uint32_t vx_vs_code(const float *p,const float *b) {uint32_t c=0;int k;for(k=0;k<6;k++)if(!(vx_vs_plane(p,k,b)>=0.0))c|=1U<<k;return c;}
/* .852 (39o): in double, a * (1 - t) + b * t (as 850B 37q for the fixed-function clipper): distances of 2e38 and -2e38 overflowed to
 * infinity in float, and a + (b - a) * t lost the near end */
static void vx_vs_lerp(const vx_vs_cv *a,const vx_vs_cv *b,double t,vx_vs_cv *o) {
 const double r=1.0-t;int k;for(k=0;k<4;k++)o->p[k]=(float)(a->p[k]*r+b->p[k]*t);for(k=0;k<VX_VS_NA;k++)o->a[k]=(float)(a->a[k]*r+b->a[k]*t);
}
/* the point where the edge from `in` (inside, din >= 0) to `out` (dout < 0) meets plane k; on the near or far plane z is put exactly on it
 * (0, or W), so a rounding does not leave the vertex just outside (the core's fast path refused it and the screen clipper cut it again) */
static void vx_vs_cut(const vx_vs_cv *in,const vx_vs_cv *out,double din,double dout,int k,vx_vs_cv *o) {
 vx_vs_lerp(in,out,din/(din-dout),o);if(k==0)o->p[2]=0.0f;else if(k==1)o->p[2]=o->p[3];}
/* a polygon of n vertices (in place, room for n + 6) clipped by every plane its vertices cross: the new count (0: nothing left) */
/* .873 (CRITIQUE_R10_869_U2 R10-29): a w the projection can use: 1/w, rounded to a float as vx_vs_emit makes it, positive and finite (as the
 * fixed-function TN_OKR tests it). .862 asked w >= FLT_MIN, which refused w in [2^-127, 2^-126) though 1/w is finite there */
#define VX_VS_WMIN 1.17549435e-38f /* FLT_MIN: a w at or above it is always usable (the triangle path's quick test; smaller ones go to the clipper, which asks vx_vs_wok) */
static int vx_vs_wok(float w) {volatile float rw;uint32_t u;if(!(w>0.0f))return 0;rw=1.0f/w;{const float f=rw;memcpy(&u,&f,4);}return u-1UL<0x7F7FFFFFUL;}
static int vx_vs_clip_poly(vx_vs_cv *poly,int n,const float *b,vx_vs_cv *tmp) {
 int k;uint32_t any=0,all=0x3F;
 for(k=0;k<n;k++){uint32_t c;if(!vx_vs_finite(poly[k].p))return 0;c=vx_vs_code(poly[k].p,b);any|=c;all&=c;}
 if(all)return 0;
 if(any)for(k=0;k<6&&n;k++){int i,m=0;
  if(!(any&(1U<<k)))continue;
  for(i=0;i<n;i++){const vx_vs_cv *a=&poly[i],*c=&poly[i+1<n?i+1:0]; /* .852 (39t, CORESPD): a compare, not a divide */const double da=vx_vs_plane(a->p,k,b),dc=vx_vs_plane(c->p,k,b);
   /* .873 (R10-29): tested before each append (poly / tmp hold 16; .869's m > 14 ahead of the edge refused 15 vertices whose last edge
    * added none or one) */
   if(da>=0.0){if(m>=16)return 0;tmp[m++]=*a;}
   if(da>0.0&&dc<0.0){if(m>=16)return 0;vx_vs_cut(a,c,da,dc,k,&tmp[m++]);}
   else if(da<0.0&&dc>0.0){if(m>=16)return 0;vx_vs_cut(c,a,dc,da,k,&tmp[m++]);}}
  for(i=0;i<m;i++){poly[i]=tmp[i];}
  n=m;if(n<3)return 0;}
 for(k=0;k<n;k++)if(!vx_vs_wok(poly[k].p[3]))return 0; /* .873 (R10-29): 1/w finite (was w >= FLT_MIN) */
 return n;
}
/* a line clipped (2 vertices in place): 0 when nothing is left */
static int vx_vs_clip_line(vx_vs_cv *l,const float *b) {
 int k;
 if(!vx_vs_finite(l[0].p)||!vx_vs_finite(l[1].p))return 0;
 for(k=0;k<6;k++){const double da=vx_vs_plane(l[0].p,k,b),db=vx_vs_plane(l[1].p,k,b);vx_vs_cv t;
  if(da<0.0&&db<0.0)return 0;
  if(da<0.0&&db>0.0){vx_vs_cut(&l[1],&l[0],db,da,k,&t);l[0]=t;}
  else if(db<0.0&&da>0.0){vx_vs_cut(&l[0],&l[1],da,db,k,&t);l[1]=t;}
  else if(da<0.0||db<0.0)return 0;} /* one end outside, the other on the plane: nothing of it is inside */
 return vx_vs_wok(l[0].p[3])&&vx_vs_wok(l[1].p[3]); /* .873 (R10-29) */
}
/* the projection: x0, y0, w, h the viewport, z0, z1 the depth range */
typedef struct {float x0,y0,w,h,z0,z1,b[4];uint32_t nt,tsz[8],stride,fvf,vfog;} vx_vs_view; /* b: the band in NDC (vx_vs_band); vfog: oFog goes in the specular alpha (.830, 6l) */
static uint32_t vx_vs_byte(float v) {if(!(v>0.0f))return 0;if(v>=1.0f)return 255;return (uint32_t)(v*255.0f+0.5f);}
static void vx_vs_emit(const vx_vs_view *vw,const vx_vs_cv *v,uint8_t *o) {
 const float rw=1.0f/v->p[3];float f[4];uint32_t k,j,at=24;
 f[0]=vw->x0+(v->p[0]*rw+1.0f)*vw->w*0.5f;f[1]=vw->y0+(1.0f-v->p[1]*rw)*vw->h*0.5f;f[2]=vw->z0+v->p[2]*rw*(vw->z1-vw->z0);f[3]=rw;
 if(f[0]<-4096.0f)f[0]=-4096.0f;if(f[0]>4095.0f)f[0]=4095.0f;if(f[1]<-4096.0f)f[1]=-4096.0f;if(f[1]>4095.0f)f[1]=4095.0f; /* a rounding past the band's edge */
 {const float zl=vw->z0<vw->z1?vw->z0:vw->z1,zh=vw->z0<vw->z1?vw->z1:vw->z0;if(!(f[2]>=zl))f[2]=zl;if(f[2]>zh)f[2]=zh;if(f[2]==0.0f)f[2]=0.0f;} /* .852 (39o): z inside the depth range too, -0.0 as 0 (the core's fast path refused them) */
 memcpy(o,f,16);
 {uint32_t d=vx_vs_byte(v->a[3])<<24|vx_vs_byte(v->a[0])<<16|vx_vs_byte(v->a[1])<<8|vx_vs_byte(v->a[2]);memcpy(o+16,&d,4);}
 {uint32_t s=vx_vs_byte(vw->vfog?v->a[8]:v->a[7])<<24|vx_vs_byte(v->a[4])<<16|vx_vs_byte(v->a[5])<<8|vx_vs_byte(v->a[6]);memcpy(o+20,&s,4);}
 for(k=0;k<vw->nt;k++)for(j=0;j<vw->tsz[k];j++){float t=v->a[9+k*4+j];if(!(t>=-FLT_MAX&&t<=FLT_MAX))t=0.0f;memcpy(o+at,&t,4);at+=4;} /* .862 (REVIEW_860F 67s): a non-finite oT as 0 (one refused the whole packet), as the fixed-function path does */
}
/* the band (vx_d3d_core.c's tc.gb with the guard band): half a viewport past each side plus 2 pixels, inside -4095..4094 (a pixel in from
 * the engine's window for rounding), in NDC for the clipper */
static void vx_vs_band(vx_vs_view *vw) {
 float l=vw->x0-vw->w*0.5f-2.0f,r=vw->x0+vw->w*1.5f+2.0f,t=vw->y0-vw->h*0.5f-2.0f,bo=vw->y0+vw->h*1.5f+2.0f;
 if(l<-4095.0f)l=-4095.0f;if(r>4094.0f)r=4094.0f;if(t<-4095.0f)t=-4095.0f;if(bo>4094.0f)bo=4094.0f;
 vw->b[0]=(l-vw->x0)*2.0f/vw->w-1.0f;vw->b[1]=(r-vw->x0)*2.0f/vw->w-1.0f;
 vw->b[2]=1.0f-(bo-vw->y0)*2.0f/vw->h;vw->b[3]=1.0f-(t-vw->y0)*2.0f/vw->h;
}
/* the output vertex: XYZRHW, diffuse, specular (oFog or oD1.w in its alpha), nt sets of tsz floats */
static void vx_vs_layout(vx_vs_view *vw,uint32_t tmask,const uint32_t *tsz) {
 static const uint32_t code[5]={0,3,0,1,2};uint32_t k;
 vw->nt=0;for(k=0;k<8;k++)if(tmask&(1U<<k))vw->nt=k+1;
 vw->stride=24;vw->fvf=0x004|0x040|0x080|(vw->nt<<8);
 for(k=0;k<vw->nt;k++){vw->tsz[k]=tsz[k]>=1&&tsz[k]<=4?tsz[k]:2;vw->stride+=vw->tsz[k]*4;vw->fvf|=code[vw->tsz[k]]<<(16+2*k);}
}
#endif
