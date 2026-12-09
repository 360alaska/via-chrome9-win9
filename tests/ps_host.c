/* ps_host.c (.805): the pixel shader compiler (src/vx_d3d_ps.inc) on the host. Every case of src/vx_ps_cases.h, and random programs,
 * are compiled; the engine's words that come out are run by a model of the pixel program written from VIA's field layout
 * (docs/PIXEL_SHADER_ANSWERS.md, section 3) and compared, over random register values, with the reference in vx_ps_cases.h, which
 * works from the Direct3D tokens alone. Also checked: the words of the simplest programs against the fixed-function composer's proven
 * ones, the last-read marks, and that what stage 1 does not take is refused and not compiled wrong. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "../src/vx_native3d.h"
#include "../src/vx_d3d_core.h"
#include "../src/vx_ps_cases.h"
#include "../src/vx_psgen_cases.h" /* .864 (REVIEW_860E 66d): the generator's drawable forms */
static float R[16][4],V[2][4],C[64][4],T4[4][4],OUT[4],TC[4][4]; /* .836: TC the interpolated sets (source bank 3) */
static float mod(float x,uint32_t m){switch(m){case 8:return -x;case 1:return x-0.5f;case 9:return -(x-0.5f);case 5:return 2*x-1;case 0xD:return -(2*x-1);case 2:return 1-x;case 4:return 2*x;case 0xC:return -2*x;}return x;}
static void src(uint32_t bank,uint32_t idx,uint32_t swz,uint32_t md,float o[4]) {
 const float *p=bank==0?R[idx&15]:bank==1?V[idx&1]:bank==2?C[idx&63]:bank==3?TC[idx&3]:0;int k;
 for(k=0;k<4;k++){uint32_t sel=(swz>>(9-3*k))&7;float x=sel==4?1.0f:sel==5?0.0f:p?p[sel&3]:0.0f;o[k]=mod(x,md);}
}
static int run(const uint32_t *w,uint32_t n) {
 uint32_t i;int k;
 for(i=0;i<n;i++){const uint32_t *a=w+i*4;float A[4],B[4],Cc[4],r[4],*d;
  uint32_t op=(a[3]>>16)&0x1F,sc=(a[3]>>13)&7,sat=(a[3]>>12)&1,db=(a[3]>>10)&3,di=(a[3]>>6)&15,mask=(a[2]>>20)&15;
  src((a[2]>>14)&7,(a[2]>>8)&0x3F,((a[2]&0xFF)<<4)|(a[1]>>28),(a[1]>>24)&15,A);
  src((a[1]>>18)&7,(a[1]>>12)&0x3F,a[1]&0xFFF,a[0]>>28,B);
  src((a[0]>>22)&7,(a[0]>>16)&0x3F,(a[0]>>4)&0xFFF,a[0]&15,Cc);
  for(k=0;k<4;k++)switch(op){
   case 0:r[k]=A[k]*B[k]+Cc[k];break;case 0xD:r[k]=A[k];break;case 0x11:r[k]=Cc[k]*A[k]+(1-Cc[k])*B[k];break;
   case 0xA:r[k]=A[k]>0.5f?B[k]:Cc[k];break;case 2:r[k]=A[0]*B[0]+A[1]*B[1]+A[2]*B[2];break;
   case 3:r[k]=A[0]*B[0]+A[1]*B[1]+A[2]*B[2]+A[3]*B[3];break;case 9:r[k]=A[k]>=0.0f?B[k]:Cc[k];break;case 6:r[k]=1.0f/A[k];break;default:return 0;} /* .873: RCP (VIA's T03 word 9, op 6) */ /* .832: DP4, CMP (VIA's table) */
  for(k=0;k<4;k++){if(sc==1)r[k]*=2;else if(sc==2)r[k]*=4;else if(sc==5)r[k]*=0.5f;else if(sc)return 0;if(sat){if(r[k]<0)r[k]=0;if(r[k]>1)r[k]=1;}}
  d=db==0?R[di]:db==3?R[12+di]:db==2?OUT:db==1?TC[di&3]:0; /* .858: bank 1, an interpolated slot written (texm3x3) */if(!d||(a[3]&0x3F)!=0x20)return 0;
  for(k=0;k<4;k++)if(mask&(1u<<k))d[k]=r[k];}
 return 1;
}
static float frand(void){return (float)(rand()%1001)/1000.0f;}
static int check(const unsigned long *tok,const char *name,int want_ok,int verbose) {
 uint32_t t32[128],n=0,it;vx_d3d_ps p;int fails=0;
 do t32[n]=(uint32_t)tok[n];while((t32[n++]&0xFFFF)!=0xFFFF||n==1);
 if(!vx_d3d_ps_compile(t32,n,&p)){if(want_ok){printf("WRONG %s: not compiled (reason %u)\n",name,p.why);return 1;}if(verbose)printf("ok    %s: refused (reason %u)\n",name,p.why);return 0;}
 if(!want_ok){printf("WRONG %s: compiled, expected refused\n",name);return 1;}
 if(p.x.count<1||p.x.count>24||p.x.units>4||p.ncon>8){printf("WRONG %s: outside the packet (%u instructions, %u units, %u constants)\n",name,p.x.count,p.x.units,p.ncon);return 1;}
 for(it=0;it<200;it++){float t[4][4],v[2][4],c[8][4],want[4];int k,j;uint32_t u;
  for(k=0;k<4;k++)for(j=0;j<4;j++)t[k][j]=frand();for(k=0;k<2;k++)for(j=0;j<4;j++)v[k][j]=frand();for(k=0;k<8;k++)for(j=0;j<4;j++)c[k][j]=frand();
  ps_ref(tok,t,v,c,want);
  memset(R,0,sizeof(R));memset(C,0,sizeof(C));memcpy(V,v,sizeof(V));for(k=0;k<8;k++)memcpy(C[0x20+k],c[k],16);
  for(k=0;k<8;k++)if(p.defmask&(1UL<<k)){int q;memcpy(C[0x20+k],p.def[k],16);for(q=0;q<4;q++){float x=C[0x20+k][q];C[0x20+k][q]=!(x==x)?0.0f:x>1.0f?1.0f:x<-1.0f?-1.0f:x;}} /* (.843, 7b: as the layer stores them, dx8_psk_put) */ /* .842: a def's values are the constant's (vx_d3d_dx8.inc at SetPixelShader), as the reference reads them */
  {float raw[8][4];int q;memcpy(raw,C[0x20],sizeof(raw)); /* .852 (40c): each _bx2 entry's slot holds 2c - 1, clamped, as ps_xp loads it */
   for(k=0;k<(int)p.ncon;k++)if(p.con_bx2&(1UL<<k))for(q=0;q<4;q++){float x=(p.con_bx2&(0x10000UL<<k))?1-2*raw[p.con[k]][q]:2*raw[p.con[k]][q]-1; /* .856: -_bx2's slot 1 - 2c */C[0x20+p.con_slot[k]][q]=x>1?1:x<-1?-1:x;}}
  for(k=0;k<16;k++)for(j=0;j<4;j++)R[k][j]=77.0f; /* a register read before it is written shows */
  for(u=0;u<p.x.units;u++)if(!(p.stage[u]&0x40000000UL))memcpy(R[u],t[p.stage[u]&3],16); /* unit u loads stage[u]'s texture into r_u (.836: not a coordinate unit) */
  OUT[0]=OUT[1]=OUT[2]=OUT[3]=-9;
  if(!run(p.x.words,p.x.count)){printf("WRONG %s: a word the model does not know\n",name);return 1;}
  for(k=0;k<4;k++)if(fabs(OUT[k]-want[k])>1e-4){if(!fails)printf("WRONG %s: channel %d is %f, the reference says %f\n",name,k,OUT[k],want[k]);fails=1;}
  if(fails)break;}
 /* each temporary's last read is marked once, on its last reader */
 {uint32_t i,reg;for(reg=0;reg<16&&!fails;reg++){int lastr=-1,marks=0;for(i=0;i<p.x.count;i++){const uint32_t *a=p.x.words+i*4;int rd=0,mk=0;
    if(((a[2]>>14)&7)==0&&((a[2]>>8)&0x3F)==reg){rd=1;mk|=(a[2]>>17)&1;}
    if(((a[1]>>18)&7)==0&&((a[1]>>12)&0x3F)==reg&&(a[1]&0xFFF)!=0x924&&(a[1]&0xFFF)!=0xB6D){rd=1;mk|=(a[1]>>21)&1;}
    if(((a[0]>>22)&7)==0&&((a[0]>>16)&0x3F)==reg){rd=1;mk|=(a[0]>>25)&1;}
    if(rd)lastr=(int)i;if(mk){marks++;if(!rd)fails=1;}
    if(i==p.x.count-1&&lastr>=0){const uint32_t *b=p.x.words+lastr*4;int m=(((b[2]>>14)&7)==0&&((b[2]>>8)&0x3F)==reg&&((b[2]>>17)&1))||(((b[1]>>18)&7)==0&&((b[1]>>12)&0x3F)==reg&&((b[1]>>21)&1))||(((b[0]>>22)&7)==0&&((b[0]>>16)&0x3F)==reg&&((b[0]>>25)&1));
     if(!m||marks!=1){printf("WRONG %s: r%u's last read is not marked once on its last reader (%d marks)\n",name,reg,marks);fails=1;}}}}}
 if(verbose&&!fails)printf("ok    %s: %u instruction(s), %u unit(s), %u constant(s)\n",name,p.x.count,p.x.units,p.ncon);
 return fails;
}
/* .858: texm3x3pad / tex / spec / vspec (vx_d3d_ps.inc): the schedule and slots, then the instructions put first run by the model with t0's
 * texel in r0 and the rows in slots 1-3: tex leaves M t0_bx2 in slot 1, spec / vspec a vector pointing where 2 (N.E) / (N.N) N - E does
 * (a cube lookup takes the direction); then t3's texel in r1 and the rest against the reference */
static int check_m3(int kind,int bx,int rd0) { /* .875 (86a): rd0, the program reads t0 after the lookup (spec: from r15) */
 static const char *const nm[4]={"","texm3x3tex","texm3x3spec","texm3x3vspec"};
 unsigned long tok[40];uint32_t t32[40],n=0,it,pre,k;vx_d3d_ps p;int fails=0,j;const unsigned long sm=bx?4:0;
 tok[n++]=PSV;tok[n++]=66;tok[n++]=PD(3,0,0xF,0);
 tok[n++]=73;tok[n++]=PD(3,1,0xF,0);tok[n++]=PS_(3,0,0xE4,sm);tok[n++]=73;tok[n++]=PD(3,2,0xF,0);tok[n++]=PS_(3,0,0xE4,sm);
 tok[n++]=kind==1?74:kind==2?76:77;tok[n++]=PD(3,3,0xF,0);tok[n++]=PS_(3,0,0xE4,sm);if(kind==2)tok[n++]=PSRC(2,0);
 tok[n++]=5;tok[n++]=PD(0,0,0xF,0);tok[n++]=PSRC(3,3);tok[n++]=rd0?PSRC(3,0):PSRC(1,0);tok[n++]=PSE;
 for(k=0;k<n;k++)t32[k]=(uint32_t)tok[k];
 if(!vx_d3d_ps_compile(t32,n,&p)){printf("WRONG %s%s: not compiled (reason %u, op %u)\n",nm[kind],bx?" (t0_bx2)":"",p.why,p.badop);return 1;}
 if(p.x.wide!=4||p.x.wdim[0]!=2||p.x.wdim[1]!=(kind==3?4U:3U)||p.x.units!=2||p.stage[0]!=0||p.stage[1]!=3||p.x.ntau!=2||p.x.tau[0]!=(kind>=2?0x201001B0UL:0x301001B0UL)||p.x.tau[1]!=(kind>=2?0x311001B1UL:0x311111B1UL)||
    p.x.h90!=0x1800EUL||p.x.h91!=(kind>=2?1U:3U)||p.x.h93!=3||p.x.c22!=(kind==2||(kind==3&&bx)?1U:0U)){ /* .875: vspec as VIA's T04 / T05 (c22 for T04's _bx2) */ /* .873: spec as VIA's T03 (TAU 201001B0 311001B1, 01/91 1, c22) */printf("WRONG %s: its layout (wide %u dims %u %u, units %u, stages %X %X, TAU %08X %08X, 01/90 %X 91 %X 93 %X)\n",nm[kind],p.x.wide,p.x.wdim[0],p.x.wdim[1],p.x.units,p.stage[0],p.stage[1],p.x.tau[0],p.x.tau[1],p.x.h90,p.x.h91,p.x.h93);return 1;}
 for(pre=0;pre<32&&!(p.x.h95&(1UL<<pre));pre++);pre++;
 if(pre!=(kind==1?3U:kind==2?(rd0?13U:12U):bx?16U:12U)||pre>=p.x.count){printf("WRONG %s: %u instructions before the second texture read\n",nm[kind],pre);return 1;}
 for(it=0;it<300&&!fails;it++){float t[4][4],v[2][4],c[8][4],want[4],N[3],E[3],Rf[3],nt[3],d,cr,ln,lr;
  for(k=0;k<4;k++)for(j=0;j<4;j++)t[k][j]=frand();for(k=0;k<2;k++)for(j=0;j<4;j++)v[k][j]=frand();for(k=0;k<8;k++)for(j=0;j<4;j++)c[k][j]=frand()*2-1;
  memset(R,0,sizeof(R));for(k=0;k<16;k++)for(j=0;j<4;j++)R[k][j]=77.0f;memset(C,0,sizeof(C));memcpy(V,v,sizeof(V));for(k=0;k<8;k++)memcpy(C[0x20+k],c[k],16);
  for(k=0;k<4;k++)for(j=0;j<4;j++)TC[k][j]=frand()*4-2;
  memcpy(R[0],t[0],16);C[0x16][0]=0.318f;C[0x16][1]=-0.5f;C[0x16][2]=0.4545f;C[0x16][3]=0; /* .873: c22 as the VxD loads it (VIA's) */
  for(k=0;k<3;k++)nt[k]=bx?2*t[0][k]-1:t[0][k];
  for(k=0;k<3;k++)N[k]=TC[1+k][0]*nt[0]+TC[1+k][1]*nt[1]+TC[1+k][2]*nt[2];
  for(k=0;k<3;k++)E[k]=kind==3?TC[1+k][3]:c[0][k];
  if(!run(p.x.words,pre)){printf("WRONG %s: a word the model does not know\n",nm[kind]);return 1;}
  if(kind==1){for(k=0;k<3;k++)if(fabs(TC[1][k]-N[k])>1e-3){printf("WRONG %s: slot 1 %c is %f, M t0 gives %f\n",nm[kind],"xyz"[k],TC[1][k],N[k]);fails=1;break;}}
  else{float nn=N[0]*N[0]+N[1]*N[1]+N[2]*N[2],ne=N[0]*E[0]+N[1]*E[1]+N[2]*E[2];
   if(nn<1e-2)continue;
   for(k=0;k<3;k++)Rf[k]=2*ne/nn*N[k]-E[k];
   {const float *sl=TC[kind>=2?0:1]; /* .873: spec's template writes slot 0, the true reflection (its length too); .875: vspec's too */
   if(kind>=2){for(k=0;k<3;k++)if(fabs(sl[k]-Rf[k])>1e-3f*(1+fabs(Rf[k]))){printf("WRONG %s: slot 0 %c is %f, the reflection %f\n",nm[kind],"xyz"[k],sl[k],Rf[k]);fails=1;break;}}
   d=sl[0]*Rf[0]+sl[1]*Rf[1]+sl[2]*Rf[2];ln=sqrtf(sl[0]*sl[0]+sl[1]*sl[1]+sl[2]*sl[2]);lr=sqrtf(Rf[0]*Rf[0]+Rf[1]*Rf[1]+Rf[2]*Rf[2]);}
   cr=ln*lr>1e-6f?d/(ln*lr):1.0f;
   if(lr>1e-3f&&cr<0.9999f){printf("WRONG %s: slot 1 (%f %f %f) does not point as the reflection (%f %f %f): cos %f\n",nm[kind],TC[1][0],TC[1][1],TC[1][2],Rf[0],Rf[1],Rf[2],cr);fails=1;}}
  memcpy(R[kind>=2?0:1],t[3],16);OUT[0]=OUT[1]=OUT[2]=OUT[3]=-9;
  if(!run(p.x.words+pre*4,p.x.count-pre)){printf("WRONG %s: a word the model does not know (after)\n",nm[kind]);return 1;}
  ps_ref(tok,t,v,c,want);
  for(k=0;k<4;k++)if(fabs(OUT[k]-want[k])>1e-4){printf("WRONG %s: channel %u is %f, the reference says %f\n",nm[kind],k,OUT[k],want[k]);fails=1;break;}}
 /* r0 (t0's texel) last read once, on the third DP3 (nothing after reads t0) */
 if(kind==1&&!rd0){int m=0;uint32_t i;for(i=0;i<p.x.count;i++){const uint32_t *a=p.x.words+i*4;if(((a[1]>>18)&7)==0&&((a[1]>>12)&0x3F)==0&&((a[1]>>21)&1))m+=i==2?1:100;if(((a[2]>>14)&7)==0&&((a[2]>>8)&0x3F)==0&&((a[2]>>17)&1))m+=100;}
  if(m!=1){printf("WRONG %s: r0's last read not marked once on the third DP3 (%d)\n",nm[kind],m);fails=1;}}
 if(!fails)printf("ok    %s%s%s: wide slots 2 %u %u %u, %u instructions first, the vector and the program right\n",nm[kind],bx?" (t0_bx2)":"",rd0?" (t0 read after: mul r0, t3, t0)":"",p.x.wdim[1],p.x.wdim[2],p.x.wdim[3],pre);
 return fails;
}
int main(void) {
 int fails=0;uint32_t i;
 { /* .877 (REVIEW_876A 88b): ps.1.2's cmp and dp4 (compiled, offered once every ps.1.2 op is): VIA's T23 / T22 operand order, against the reference */
  extern uint32_t vx_d3d_ps_max;static const unsigned long c1[]={0xFFFF0102UL,88,0x800F0000UL,0xA0E40000UL,0xA0E40001UL,0x90E40000UL,0xFFFFUL},
   c2[]={0xFFFF0102UL,66,0xB00F0000UL,88,0x800F0000UL,0x91E40000UL,0xB0E40000UL,0x90E40001UL,0xFFFFUL},
   d1[]={0xFFFF0102UL,9,0x800F0000UL,0xA0E40000UL,0xA0E40001UL,0xFFFFUL},d2[]={0xFFFF0102UL,66,0xB00F0000UL,9,0x800F0000UL,0xB0E40000UL,0x90E40000UL,0xFFFFUL};
  vx_d3d_ps_max=0x102;fails+=check(c1,"cmp r0, c0, c1, v0 (T23)",1,1);fails+=check(c2,"cmp r0, v1_bias, t0, v1",1,1);fails+=check(d1,"dp4 r0, c0, c1 (T22)",1,1);fails+=check(d2,"dp4 r0, t0, v0",1,1);
  vx_d3d_ps_max=0x101;fails+=check(c1,"cmp at ps.1.1 (not offered): refused",0,1);}
 { /* .852 (40c): c0-c7 all read plain and c0 also with _bx2: no ninth slot, refused (reason 6); c0-c6 plain and c0_bx2: c7's slot taken */
  static const uint32_t all8[]={0xFFFF0101UL,0x00000004UL,0x800F0000UL,0xA0E40000UL,0xA0E40001UL,0xA0E40002UL,0x00000004UL,0x800F0000UL,0x80E40000UL,0xA0E40003UL,0xA0E40004UL,
   0x00000004UL,0x800F0000UL,0x80E40000UL,0xA0E40005UL,0xA0E40006UL,0x00000004UL,0x800F0000UL,0x80E40000UL,0xA0E40007UL,0xA4E40000UL,0x0000FFFFUL};
  vx_d3d_ps p8;
  if(vx_d3d_ps_compile(all8,sizeof(all8)/4,&p8)||p8.why!=6){printf("WRONG .852 40c: eight constants and c0_bx2 not refused as a ninth slot (why %u)\n",p8.why);fails++;}
  else printf("ok    .852 40c: eight constants and c0_bx2: refused (reason 6)\n");
 }
 srand(805);
 /* .858: four-float sets offered (the VX800 and VX855) */
 {int bx;for(bx=0;bx<2;bx++){ /* .876: texm3x2pad / texm3x2tex (VIA's T11): slot 0 holds (row1 . t0', row2 . t0', 1, 1) after the five words, t2 r0 */
  unsigned long tok[24];uint32_t t32[24],n=0,it,k;vx_d3d_ps p;int bad=0,j;const unsigned long sm=bx?4:0;
  tok[n++]=PSV;tok[n++]=66;tok[n++]=PD(3,0,0xF,0);tok[n++]=71;tok[n++]=PD(3,1,0xF,0);tok[n++]=PS_(3,0,0xE4,sm);tok[n++]=72;tok[n++]=PD(3,2,0xF,0);tok[n++]=PS_(3,0,0xE4,sm);
  tok[n++]=1;tok[n++]=PD(0,0,0xF,0);tok[n++]=PSRC(3,2);tok[n++]=PSE;for(k=0;k<n;k++)t32[k]=(uint32_t)tok[k];
  if(!vx_d3d_ps_compile(t32,n,&p)){printf("WRONG texm3x2tex%s: not compiled (reason %u)\n",bx?" (t0_bx2)":"",p.why);fails++;continue;}
  if(p.x.wide!=3||p.x.h90!=0x18006UL||p.x.h95!=0x10||p.x.c22!=(bx?1U:0U)||p.stage[1]!=2||p.x.count!=6){printf("WRONG texm3x2tex: its layout (wide %u 90 %X 95 %X c22 %u stage %X count %u)\n",p.x.wide,p.x.h90,p.x.h95,p.x.c22,p.stage[1],p.x.count);fails++;continue;}
  for(it=0;it<300&&!bad;it++){float t0[4],want[2];
   memset(R,0,sizeof(R));memset(C,0,sizeof(C));for(k=0;k<4;k++){t0[k]=frand();for(j=0;j<4;j++)TC[k][j]=frand()*4-2;}
   memcpy(R[0],t0,16);C[0x16][1]=-0.5f;
   for(k=0;k<2;k++){float a=0;for(j=0;j<3;j++)a+=TC[1+k][j]*(bx?2*t0[j]-1:t0[j]);want[k]=a;}
   if(!run(p.x.words,5)){printf("WRONG texm3x2tex: a word the model does not know\n");bad=1;break;}
   for(k=0;k<2;k++)if(fabs(TC[0][k]-want[k])>1e-3f*(1+fabs(want[k]))){printf("WRONG texm3x2tex%s: slot 0 %c %f, want %f\n",bx?" (t0_bx2)":"","xy"[k],TC[0][k],want[k]);bad=1;break;}}
  if(bad)fails++;else printf("ok    texm3x2tex%s: VIA's five words put (M t0) in slot 0\n",bx?" (t0_bx2)":"");}}
 {int kd,bx;for(kd=1;kd<=3;kd++)for(bx=0;bx<2;bx++)fails+=check_m3(kd,bx,0);for(bx=0;bx<2;bx++)fails+=check_m3(2,bx,1);} /* .858 */
 for(i=0;i<PS_NCASE;i++)fails+=check(ps_cases[i].tok,ps_cases[i].name,ps_cases[i].drawable,1);
 {int f0=fails;for(i=0;i<PSG_N;i++)if(!psg[i].kind)fails+=check(psg_tok+psg[i].at,psg[i].text,1,0); /* (.865: texcoord and texkill forms on the board only: the model has no coordinate units) */ /* .864 (66d): every PSGEN case's words run by the model against the reference */
  printf("%s   the generator's %u drawable forms (vx_psgen_cases.h): the engine words against the reference, 200 inputs each\n",fails==f0?"ok ":"WRONG",(unsigned)PSG_N);}
 /* .850 (REVIEW_849A 27): texkill's two valid forms: refused where the chip does not take it; form M's words where it does */
 {static const unsigned long f1[]={PSV,65,PD(3,0,0xF,0),1,PD(0,0,0xF,0),PSRC(1,0),PSE},
   f2[]={PSV,TEXT(0),65,PD(3,1,0xF,0),1,PD(0,0,0xF,0),PSRC(3,0),PSE},bad[]={PSV,TEXT(0),65,PD(3,0,0xF,0),1,PD(0,0,0xF,0),PSRC(3,0),PSE},
   rd[]={PSV,65,PD(3,1,0xF,0),5,PD(0,0,0xF,0),PSRC(1,0),PSRC(3,1),PSE};
  uint32_t t32[16],k;vx_d3d_ps p;int r;
  #define KC(a) do{for(k=0;k<sizeof(a)/sizeof(a[0]);k++)t32[k]=(uint32_t)a[k];r=vx_d3d_ps_compile(t32,(uint32_t)(sizeof(a)/sizeof(a[0])),&p);}while(0)
  KC(f1);
  if(!r||p.x.ntau!=1||p.x.tau[0]!=0x304001B1UL||p.x.h90!=0x118000UL||p.x.h91!=1||p.x.h93!=1||p.x.units!=1||p.stage[0]!=0x50000000UL){printf("WRONG: texkill t0; mov r0, v0 is not form M (%d: tau %08X h90 %06X h91 %X h93 %X units %u stage %08X)\n",r,p.x.tau[0],p.x.h90,p.x.h91,p.x.h93,p.x.units,p.stage[0]);fails++;}
  else printf("ok    texkill t0; mov r0, v0: form M's TAU word, 01/90 118000, 01/91 1, 01/93 1\n");
  KC(f2);
  if(!r||p.x.ntau!=2||p.x.tau[0]!=0x301001B0UL||p.x.tau[1]!=0x304011B1UL||p.x.h90!=0x118000UL||p.x.h91!=3||p.x.h93!=2||p.x.units!=2||p.stage[1]!=0x50000001UL){printf("WRONG: tex t0; texkill t1; mov r0, t0 (%d: tau %08X %08X h90 %06X h91 %X h93 %X units %u stage1 %08X)\n",r,p.x.tau[0],p.x.tau[1],p.x.h90,p.x.h91,p.x.h93,p.x.units,p.stage[1]);fails++;}
  else printf("ok    tex t0; texkill t1; mov r0, t0 (3DMark 2001 SE's shader 3): TEXLD t0, TEXKILL slot 1, 01/91 3, 01/93 2\n");
  KC(bad);if(r){printf("WRONG: tex t0; texkill t0 compiled (Direct3D 8 refuses it; so does the driver)\n");fails++;}
  KC(rd);if(r){printf("WRONG: a program that reads texkill's register compiled\n");fails++;}
  #undef KC
 }
 /* the simplest program is the composer's proven one: MOV oC0, v0 is XP's T13 */
 {static const unsigned long t[]={PSV,1,PD(0,0,0xF,0),PSRC(1,0),PSE};uint32_t t32[8],k;vx_d3d_ps p;static const uint32_t t13[4]={0x01C00530UL,0x301C0053UL,0x00F04005UL,0x000D0820UL};
  for(k=0;k<5;k++)t32[k]=(uint32_t)t[k];
  if(!vx_d3d_ps_compile(t32,5,&p)||p.x.count!=1||memcmp(p.x.words,t13,16)){printf("WRONG: mov r0, v0 is not T13's words (%08X %08X %08X %08X)\n",p.x.words[0],p.x.words[1],p.x.words[2],p.x.words[3]);fails++;}
  else printf("ok    mov r0, v0 gives XP's T13 word for word\n");}
 /* tex t0; mul r0, t0, v0 is the composer's MODULATE(texture, diffuse) word for word: .854 (REVIEW_852C 45b) saturates the output write
  * as Direct3D does (a signed texture's texel can be below 0), as the composer always did (before, the saturate bit was left off) */
 {static const unsigned long t[]={PSV,TEXT(0),5,PD(0,0,0xF,0),PSRC(3,0),PSRC(1,0),PSE};uint32_t t32[10],k;vx_d3d_ps p;static const uint32_t m[4]={0x0140B6D0UL,0x30040053UL,0x00F20005UL,0x00001820UL};
  for(k=0;k<8;k++)t32[k]=(uint32_t)t[k];
  if(!vx_d3d_ps_compile(t32,8,&p)||p.x.count!=1||memcmp(p.x.words,m,16)||p.x.tau[0]!=0x301001B0UL||p.x.h90!=0x18000UL||p.x.h91!=1||p.x.h93!=1){printf("WRONG: tex t0; mul r0, t0, v0 is not the proven MODULATE (%08X %08X %08X %08X)\n",p.x.words[0],p.x.words[1],p.x.words[2],p.x.words[3]);fails++;}
  else printf("ok    tex t0; mul r0, t0, v0 gives the proven MODULATE words, TAU word and header\n");}
 /* random programs: 1 to 6 instructions over r0, r1, the loaded textures, v0, v1, c0-c3, every modifier, masks, _sat and shifts */
 {uint32_t it,done=0,refused=0;
  for(it=0;it<20000;it++){unsigned long tk[96];uint32_t n=0,ntex=1+rand()%3,ni=1+rand()%8,k,wrote0=0,wrote1=0;
   static const uint32_t ops[7]={1,2,3,5,4,18,8}; /* .850: dp4 and cmp (ps.1.2) parked */
   tk[n++]=PSV;if(rand()%3==0){uint32_t dn=rand()%8,q;tk[n++]=81;tk[n++]=PD(2,dn,0xF,0);for(q=0;q<4;q++){union{float f;uint32_t u;}x;x.f=frand();tk[n++]=x.u;}} /* .842: a def (c0 too: the review's case) */
   for(k=0;k<ntex;k++){tk[n++]=66;tk[n++]=PD(3,k,0xF,0);}
   for(k=0;k<ni;k++){uint32_t op=ops[rand()%7],ns=op==1?1:(op==4||op==18)?3:2,j,dreg=(k==ni-1)?0:rand()%2,mask=(op==8||k==ni-1)?0xF:(rand()%3==0?0x7:rand()%3==0?0x8:0xF);
    unsigned long dm=(rand()%4==0?P_SAT:0)|(rand()%5==0?P_X2:rand()%7==0?P_D2:0);
    tk[n++]=op;tk[n++]=PD(0,dreg,mask,dm);
    for(j=0;j<ns;j++){uint32_t ty=rand()%4,num,md=rand()%7,sw=rand()%4==0?0xFF:0xE4;
     if(ty==0){num=rand()%2;if(!(num?wrote1:wrote0)){ty=1;num=rand()%2;}}else if(ty==1)num=rand()%2;else if(ty==2)num=rand()%8;else num=rand()%ntex; /* .842: c0-c7 (the eight constants) */
     if(op==3&&j==1&&md==6)md=0;
     tk[n++]=PS_(ty,num,sw,md);}
    if(mask==0xF){if(dreg)wrote1=1;else wrote0=1;}}
   tk[n++]=PSE;
   {uint32_t t32[64],q;vx_d3d_ps p;for(q=0;q<n;q++)t32[q]=(uint32_t)tk[q];
    if(!vx_d3d_ps_compile(t32,n,&p)){refused++;if(p.why!=5&&p.why!=6){printf("WRONG: a random program refused for reason %u\n",p.why);fails++;break;}continue;}}
   if(check(tk,"a random program",1,0)){fails++;{uint32_t q;printf("   tokens:");for(q=0;q<n;q++)printf(" %08lX",tk[q]);printf("\n");}break;}
   done++;}
  printf("random programs: %u compiled and compared over 200 register sets each, %u refused for size (instructions or constants)\n",done,refused);}
 /* .826: ps.1.0 (GTA3's) takes 1.1's rules: every case gives the same answer and the same words under 1.0; 1.4 and 0.x are still refused */
 {uint32_t c,k,n10=0;for(c=0;c<PS_NCASE;c++){uint32_t t32[80],u32[80],n=0;vx_d3d_ps a,b;int ra,rb;
   while(n<80){t32[n]=(uint32_t)ps_cases[c].tok[n];u32[n]=t32[n];if(t32[n]==0xFFFFUL)break;n++;}n++;
   u32[0]=0xFFFF0100UL;ra=vx_d3d_ps_compile(t32,n,&a);rb=vx_d3d_ps_compile(u32,n,&b);
   if(ra!=rb||(ra&&(a.x.count!=b.x.count||memcmp(a.x.words,b.x.words,a.x.count*16)))){printf("WRONG: %s differs as ps.1.0\n",ps_cases[c].name);fails++;}else n10++;
   u32[0]=0xFFFF0104UL;if(vx_d3d_ps_compile(u32,n,&b)||b.why!=1){printf("WRONG: %s as ps.1.4 not refused for its version\n",ps_cases[c].name);fails++;}
   u32[0]=0xFFFF00FFUL;if(vx_d3d_ps_compile(u32,n,&b)||b.why!=1){printf("WRONG: %s as ps.0.255 not refused\n",ps_cases[c].name);fails++;}}
  printf("ok    ps.1.0: %u of %u cases the same as ps.1.1, word for word; ps.1.4 and ps.0.255 refused for the version\n",n10,(unsigned)PS_NCASE);}
 /* .836: texcoord t1 (stage 1's set as (u, v, 0, 1), clamped) and texkill t1 (TEXKILL on slot 1): a coordinate unit after the texture
  * unit, its stage marked (bit 30); texcoord's two instructions first (MOV_SAT r1.xy, bank 3 t1; MOV r1.zw, (0, 1)) and 01/90 bit 1;
  * texkill's TAU word 20401101 (slot 1, x y x x) after the texture read, 01/90 bit 20, 01/91 both slots, 01/93 the last TAU */
 {static const unsigned long tc_[]={PSV,TEXT(0),64,PD(3,1,0xF,0),5,PD(0,0,0xF,0),PSRC(3,0),PSRC(3,1),PSE};
  static const unsigned long tk_[]={PSV,TEXT(0),65,PD(3,1,0xF,0),1,PD(0,0,0xF,0),PSRC(3,0),PSE};
  static const unsigned long bad[5][16]={{PSV,TEXT(0),65,PD(3,1,0xF,0),1,PD(0,0,0xF,0),PSRC(3,1),PSE}, /* a killed register read (2) */
   {PSV,TEXT(0),65,PD(3,1,0xF,0),1,PD(0,0,0xF,0),PSRC(3,1),PSE},   /* a killed register read */
   {PSV,64,PD(3,0,0xF,0),TEXT(0),1,PD(0,0,0xF,0),PSRC(3,0),PSE},   /* tex on a texcoord register */
   {PSV,TEXT(0),64,PD(3,1,0xF,0),67,PD(3,2,0xF,0),PSRC(3,0),1,PD(0,0,0xF,0),PSRC(3,2),PSE}, /* with texbem */
   {PSV,TEXT(0),TEXT(1),64,PD(3,2,0xF,0),65,PD(3,3,0xF,0),5,PD(0,0,0xF,0),PSRC(3,0),PSRC(3,1),PSE}}; /* a fourth unit */
  uint32_t t32[16],n,k,it,f0=fails;vx_d3d_ps p;
  for(n=0;(n==0||(tc_[n-1]&0xFFFF)!=0xFFFF);n++)t32[n]=(uint32_t)tc_[n];
  if(!vx_d3d_ps_compile(t32,n,&p)||p.x.units!=2||p.stage[0]!=0||p.stage[1]!=0x40000001UL||p.x.ntau!=1||p.x.tau[0]!=0x301001B0UL||p.x.h90!=0x18002UL||p.x.h91!=1||p.x.h93!=1||p.x.count!=3){printf("WRONG texcoord t1: units %u stage %08X ntau %u h90 %X count %u (reason %u)\n",p.x.units,p.stage[1],p.x.ntau,p.x.h90,p.x.count,p.why);fails++;}
  else for(it=0;it<500&&fails==f0;it++){float t0[4],u=frand()*2-0.5f,v=frand()*2-0.5f,want[4];
   for(k=0;k<4;k++)t0[k]=frand();
   want[0]=t0[0]*(u<0?0:u>1?1:u);want[1]=t0[1]*(v<0?0:v>1?1:v);want[2]=0;want[3]=t0[3];
   for(k=0;k<16;k++){R[k][0]=R[k][1]=R[k][2]=R[k][3]=77.0f;}memcpy(R[0],t0,16);
   TC[1][0]=u;TC[1][1]=v;TC[1][2]=-5.0f;TC[1][3]=-7.0f; /* (what slot 1 holds past u and v is not read) */
   OUT[0]=OUT[1]=OUT[2]=OUT[3]=-9;
   if(!run(p.x.words,p.x.count)){printf("WRONG texcoord t1: a word the model does not know\n");fails++;break;}
   for(k=0;k<4;k++)if(fabs(OUT[k]-want[k])>1e-5){printf("WRONG texcoord t1: channel %u %f, want %f (u %f v %f)\n",k,OUT[k],want[k],u,v);fails++;break;}}
  if(fails==f0&&(p.x.words[2]&0x20000UL)==0){printf("WRONG texcoord t1: bank 3's read not marked last\n");fails++;}
  for(n=0;(n==0||(tk_[n-1]&0xFFFF)!=0xFFFF);n++)t32[n]=(uint32_t)tk_[n];
  if(!vx_d3d_ps_compile(t32,n,&p)||p.x.tau[1]!=0x304011B1UL){printf("WRONG texkill t1 (.858: taken on every chip): not compiled as 3DMark's shader 3 (reason %u)\n",p.why);fails++;}
  for(k=0;k<5;k++){for(n=0;(n==0||(bad[k][n-1]&0xFFFF)!=0xFFFF);n++)t32[n]=(uint32_t)bad[k][n];
   if(vx_d3d_ps_compile(t32,n,&p)){printf("WRONG texcoord / texkill refusal %u: compiled\n",k);fails++;}}
  /* .858: texkill on every chip: "tex t0; texkill t0" refused (X5053: a register read and killed, reason 3); 3DMark's and form M taken */
  {static const unsigned long ok1[]={PSV,TEXT(0),65,PD(3,0,0xF,0),5,PD(0,0,0xF,0),PSRC(3,0),PSRC(1,0),PSE},
    no1[]={PSV,TEXT(0),65,PD(3,1,0xF,0),1,PD(0,0,0xF,0),PSRC(3,0),PSE},no4[]={PSV,65,PD(3,0,0xF,0),1,PD(0,0,0xF,0),PSRC(1,0),PSE};
   const unsigned long *nos[3]={ok1,no1,no4};uint32_t t32[64],n,q;vx_d3d_ps p;
   for(q=0;q<3;q++){for(n=0;nos[q][n]!=0xFFFFUL;n++)t32[n]=(uint32_t)nos[q][n];t32[n++]=0xFFFFUL;memset(&p,0,sizeof(p));
    {const int r=vx_d3d_ps_compile(t32,n,&p);if(q==0?(r||p.why!=3):!r){printf("WRONG texkill form %u (.858): %s (why %u)\n",q,q?"not compiled":"not refused",p.why);fails++;}}}
   if(fails==f0)printf("ok    texkill: tex t0; texkill t0 refused, the two valid forms taken (.858)\n");}
  /* no texture at all (3DMark 2001's ocean): texcoord t0 alone starts in the ALU (058001, no TAU word); texkill t0 alone refused (.836B) */
  {static const unsigned long a0[]={PSV,64,PD(3,0,0xF,0),1,PD(0,0,0xF,0),PSRC(3,0),PSE},k0[]={PSV,65,PD(3,0,0xF,0),1,PD(0,0,0xF,0),PSRC(1,0),PSE};
   for(n=0;(n==0||(a0[n-1]&0xFFFF)!=0xFFFF);n++)t32[n]=(uint32_t)a0[n];
   if(!vx_d3d_ps_compile(t32,n,&p)||p.x.units!=1||p.stage[0]!=0x40000000UL||p.x.ntau!=0||p.x.h90!=0x58001UL||p.x.h91!=0||p.x.h93!=0||!p.x.textured||!p.x.ps){printf("WRONG texcoord t0 alone: units %u ntau %u h90 %X (reason %u)\n",p.x.units,p.x.ntau,p.x.h90,p.why);fails++;}
   else{for(k=0;k<16;k++){R[k][0]=R[k][1]=R[k][2]=R[k][3]=77.0f;}TC[0][0]=1.25f;TC[0][1]=0.75f;TC[0][2]=-3;TC[0][3]=-3;run(p.x.words,p.x.count);
    if(OUT[0]!=1.0f||OUT[1]!=0.75f||OUT[2]!=0.0f||OUT[3]!=1.0f){printf("WRONG texcoord t0 alone: %f %f %f %f\n",OUT[0],OUT[1],OUT[2],OUT[3]);fails++;}}
   for(n=0;(n==0||(k0[n-1]&0xFFFF)!=0xFFFF);n++)t32[n]=(uint32_t)k0[n];
   if(!vx_d3d_ps_compile(t32,n,&p)){printf("WRONG texkill t0 alone: not compiled (.858: form M, every chip)\n");fails++;}}
  printf("%s texcoord t1 and t0 alone (.836): the coordinate unit, header and words, texcoord's clamp over 500 sets; texkill's forms; 5 others refused\n",fails==f0?"ok   ":"WRONG");}
 /* .833: texbem / texbeml t1, t0 compiled as compose_bump's program: its coordinate words first (XP's), its TAU words and header, then
  * the program with t1 read from engine r0; the forms not taken are refused */
 {static const uint32_t p0[8]={0x02C10530UL,0x0008B092UL,0x00300000UL,0x00000C20UL,0x020C06C0UL,0x9008B2EDUL,0x00F00024UL,0x00000420UL};
  static const unsigned long a[]={PSV,TEXT(0),67,PD(3,1,0xF,0),PSRC(3,0),5,PD(0,0,0xF,0),PSRC(3,1),PSRC(1,0),PSE};
  static const unsigned long l[]={PSV,TEXT(0),68,PD(3,1,0xF,0),PSRC(3,0),1,PD(0,0,0xF,0),PSRC(3,1),PSE};
  static const unsigned long bad1[]={PSV,TEXT(0),67,PD(3,1,0xF,0),PSRC(3,0),2,PD(0,0,0xF,0),PSRC(3,1),PSRC(3,0),PSE}; /* reads t0 after */
  static const unsigned long bad2[]={PSV,TEXT(0),TEXT(1),67,PD(3,2,0xF,0),PSRC(3,1),1,PD(0,0,0xF,0),PSRC(3,2),PSE}; /* t2, t1 */
  uint32_t t32[16],n,k;vx_d3d_ps p;int f0=fails;
  for(n=0;(t32[n]=(uint32_t)a[n])!=0xFFFFUL;n++);n++;
  if(!vx_d3d_ps_compile(t32,n,&p)||p.x.count!=3||memcmp(p.x.words,p0,32)||p.x.ntau!=2||p.x.tau[0]!=0x201001B0UL||p.x.tau[1]!=0x311001B1UL||p.x.h90!=0x18002UL||p.x.h91!=1||p.x.h93!=3||p.x.h95!=2||p.x.units!=2||p.stage[2]!=0x80000001UL)fails++;
  else{const uint32_t *w=p.x.words+8;if(((w[2]>>14)&7)!=0||((w[2]>>8)&0x3F)!=0||((w[3]>>10)&3)!=2)fails++;} /* mul oC0, r0 (t1), v0 */
  for(n=0;(t32[n]=(uint32_t)l[n])!=0xFFFFUL;n++);n++;
  if(!vx_d3d_ps_compile(t32,n,&p)||p.x.count!=5||p.x.h95!=4||p.x.tau[0]!=0x301001B0UL||p.x.tau[1]!=0x311011B1UL||p.stage[2]!=0x80000002UL)fails++;
  for(n=0;(t32[n]=(uint32_t)bad1[n])!=0xFFFFUL;n++);n++;if(vx_d3d_ps_compile(t32,n,&p))fails++;
  for(n=0;(t32[n]=(uint32_t)bad2[n])!=0xFFFFUL;n++);n++;if(vx_d3d_ps_compile(t32,n,&p))fails++;
  (void)k;printf("%s texbem / texbeml t1, t0: the bump program's words, TAU words and header; t0 read after and texbem t2, t1 refused\n",fails==f0?"ok   ":"WRONG");}
 {/* .842: texbeml with c3: c3 (slot 23h) is texbeml's LSCALE / LOFFSET (slot 35): the program reads c3 from slot 28h; texbem leaves it at 23h */
  static const unsigned long tl[]={PSV,TEXT(0),68,PD(3,1,0xF,0),PSRC(3,0),5,PD(0,0,0xF,0),PSRC(3,1),PSRC(2,3),PSE},tm[]={PSV,TEXT(0),67,PD(3,1,0xF,0),PSRC(3,0),5,PD(0,0,0xF,0),PSRC(3,1),PSRC(2,3),PSE};
  uint32_t t32[24],n,k,f0=fails,r[2]={0,0};vx_d3d_ps p;int m;
  for(m=0;m<2;m++){const unsigned long *q=m?tm:tl;for(n=0;(t32[n]=(uint32_t)q[n])!=0xFFFFUL;n++);n++;
   if(!vx_d3d_ps_compile(t32,n,&p)||p.ncon!=1||p.con[0]!=3){fails++;continue;}
   for(k=m?2U:4U;k<p.x.count;k++){const uint32_t *w=p.x.words+k*4; /* (after the bump program's own instructions, which read slots 11 and 35) */
    if(((w[2]>>14)&7)==2)r[m]|=1U<<(((w[2]>>8)&0x3F)==0x28?1:((w[2]>>8)&0x3F)==0x23?0:2);
    if(((w[1]>>18)&7)==2)r[m]|=1U<<(((w[1]>>12)&0x3F)==0x28?1:((w[1]>>12)&0x3F)==0x23?0:2);
    if(((w[0]>>22)&7)==2)r[m]|=1U<<(((w[0]>>16)&0x3F)==0x28?1:((w[0]>>16)&0x3F)==0x23?0:2);}}
  if(fails==f0&&(r[0]!=2U||r[1]!=1U))fails++;
  printf("%s texbeml reads c3 from slot 28h, texbem from 23h (.842: texbeml's LSCALE is slot 35 = 23h)\n",fails==f0?"ok   ":"WRONG");}
 printf("ps_host: %d failure(s)\n",fails);
 return fails!=0;
}
