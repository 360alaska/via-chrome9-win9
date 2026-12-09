/* vx_ps_cases.h (.805): the pixel shaders of VXDX8 PS and of the host test (tests/ps_host.c), as Direct3D 8 tokens, and a reference
 * that works a shader out from its tokens alone (no part of the driver's compiler), so both can say what colour a shader must give.
 * Tokens (d3d8types.h): the version FFFF0101; an instruction's opcode (bit 30: co-issued with the one before); a destination
 * 80000000 | type << 28 | mask << 16 | _sat 00100000 | shift << 24 (1 _x2, 2 _x4, F _d2) | number; a source 80000000 | type << 28 |
 * swizzle << 16 (E4 none, FF .a, AA .b) | modifier << 24 (1 negate, 2 bias, 3 bias-negate, 4 bx2, 5 bx2-negate, 6 complement) | number.
 * Types: 0 r, 1 v, 2 c, 3 t. Opcodes (.858: texm3x3pad 73, texm3x3tex 74, texm3x3spec 76, texm3x3vspec 77): mov 1, add 2, sub 3, mad 4, mul 5, dp3 8, dp4 9, lrp 18, cmp 88, texcoord 64, tex 66, cnd 80, def 81. */
#ifndef VX_PS_CASES_H
#define VX_PS_CASES_H
#define PSV 0xFFFF0101UL
#define PSE 0x0000FFFFUL
#define PD(ty,n,mask,mod) (0x80000000UL|((unsigned long)(ty)<<28)|((unsigned long)(mask)<<16)|(mod)|(n))
#define PS_(ty,n,sw,md) (0x80000000UL|((unsigned long)(ty)<<28)|((unsigned long)(sw)<<16)|((unsigned long)(md)<<24)|(n))
#define PSRC(ty,n) PS_(ty,n,0xE4,0)
#define P_SAT 0x00100000UL
#define P_X2 0x01000000UL
#define P_X4 0x02000000UL
#define P_D2 0x0F000000UL
#define P_CO 0x40000000UL
#define TEXT(n) 66,PD(3,n,0xF,0)
typedef struct {const char *name;int ntex,drawable;unsigned long tok[80];} ps_case; /* .842: 80 */ /* drawable 0: stage 1 leaves its draws out (the background stays) */
static const ps_case ps_cases[]={
 {"tex t0; mov r0, t0",1,1,{PSV,TEXT(0),1,PD(0,0,0xF,0),PSRC(3,0),PSE}},
 {"tex t0; mul r0, t0, v0",1,1,{PSV,TEXT(0),5,PD(0,0,0xF,0),PSRC(3,0),PSRC(1,0),PSE}},
 {"tex t0; tex t1; mul r0, t0, t1",2,1,{PSV,TEXT(0),TEXT(1),5,PD(0,0,0xF,0),PSRC(3,0),PSRC(3,1),PSE}},
 {"tex t0; tex t1; lrp r0, v0, t0, t1",2,1,{PSV,TEXT(0),TEXT(1),18,PD(0,0,0xF,0),PSRC(1,0),PSRC(3,0),PSRC(3,1),PSE}},
 {"tex t0; mad r0, t0, c0, c1",1,1,{PSV,TEXT(0),4,PD(0,0,0xF,0),PSRC(3,0),PSRC(2,0),PSRC(2,1),PSE}},
 {"tex t0; dp3_sat r0, t0_bx2, c0_bx2",1,1,{PSV,TEXT(0),8,PD(0,0,0xF,P_SAT),PS_(3,0,0xE4,4),PS_(2,0,0xE4,4),PSE}},
 /* .850 (REVIEW_849A 28c: VXPSCAP's dp3_sat of two _bx2 sources gave half the value; the case above has a negative dot, 0 both ways):
  * each part apart, every dot positive, a half value distinguishable: DP3 alone; _bx2 on a constant at source A and at source B; _bx2 on a
  * texture at source B; _bx2 on a texture and on a constant inside dp3; both (t0 CC6633, v0 99CC66, c0 0.5 0.25 0.75) */
 {"dp3 r0, v0, c0  (.850 28c: 0.8)",0,1,{PSV,8,PD(0,0,0xF,0),PSRC(1,0),PSRC(2,0),PSE}},
 {"mul r0, c0_bx2, v0  (.850 28c: _bx2 on a constant, source A)",0,1,{PSV,5,PD(0,0,0xF,0),PS_(2,0,0xE4,4),PSRC(1,0),PSE}},
 {"mul r0, v0, c0_bx2  (.850 28c: _bx2 on a constant, source B)",0,1,{PSV,5,PD(0,0,0xF,0),PSRC(1,0),PS_(2,0,0xE4,4),PSE}},
 {"tex t0; mul r0, v0, t0_bx2  (.850 28c: _bx2 on a texture, source B)",1,1,{PSV,TEXT(0),5,PD(0,0,0xF,0),PSRC(1,0),PS_(3,0,0xE4,4),PSE}},
 {"tex t0; dp3_sat r0, -t0_bx2, c0  (.850 28c: 0.2)",1,1,{PSV,TEXT(0),8,PD(0,0,0xF,P_SAT),PS_(3,0,0xE4,5),PSRC(2,0),PSE}},
 {"dp3_sat r0, v0, -c0_bx2  (.850 28c: 0.2)",0,1,{PSV,8,PD(0,0,0xF,P_SAT),PSRC(1,0),PS_(2,0,0xE4,5),PSE}},
 {"tex t0; dp3_sat r0, -t0_bx2, c0_bx2  (.850 28c: 0.2)",1,1,{PSV,TEXT(0),8,PD(0,0,0xF,P_SAT),PS_(3,0,0xE4,5),PS_(2,0,0xE4,4),PSE}},
/* .852 (REVIEW_850C 40c: _bx2 on a constant read 2c - 1 from a slot of its own): c0 read plain and with _bx2 in one program (two slots);
 * -c1_bx2 alone (its own slot holds 2c - 1, read negated) */
 {"mad r0, c0, v0, c0_bx2  (.852 40c: c0 both ways)",0,1,{PSV,4,PD(0,0,0xF,0),PSRC(2,0),PSRC(1,0),PS_(2,0,0xE4,4),PSE}},
 {"add r0, v0, -c1_bx2  (.852 40c: -_bx2 on a constant)",0,1,{PSV,2,PD(0,0,0xF,0),PSRC(1,0),PS_(2,1,0xE4,5),PSE}},
 /* .854 (REVIEW_852C 45b: "add r0, v0, -c1_bx2" drew 9CCECD, FFFFCC wanted: red and green, the channels whose sum passes 1.0, came out as v0
  * alone). Four probes: (A) a constant below about -0.5 mishandled; (B) the result past 1.0 not held to 1 without _sat or a scale. .854
  * puts _sat on the instruction that writes the output (exact: Direct3D holds the output to 0..1), so (B)'s two pass by it; (A)'s two
  * say whether the constants are the cause still */
 {"mov r0, -c1_bx2  (.854 45b probe A: constants -0.6 -0.8 -0.4 read negated, no sum past 1)",0,1,{PSV,1,PD(0,0,0xF,0),PS_(2,1,0xE4,5),PSE}},
 {"add r0, v0, v0  (.854 45b probe B: a sum past 1.0, no constant)",0,1,{PSV,2,PD(0,0,0xF,0),PSRC(1,0),PSRC(1,0),PSE}},
 {"add_sat r0, v0, -c1_bx2  (.854 45b probe: as case 14 with _sat)",0,1,{PSV,2,PD(0,0,0xF,P_SAT),PSRC(1,0),PS_(2,1,0xE4,5),PSE}},
 /* .856 (45b on T854: -c1_bx2's slot, 2c - 1 read negated, drew -0.6 and -0.8 as 0 where a def'd -0.9 / -0.6 negated drew right):
  * -_bx2 now reads a slot of its own holding 1 - 2c; c1 read both ways in one program (two slots: 2c - 1 and 1 - 2c) */
 {"def c2 0.9,0.8,0.7,0; mov r0, c2_bx2  (.856, REVIEW_854B 52f: every channel above 0.5, 2c - 1 positive: lost channels or lost negatives)",0,1,{PSV,81,PD(2,2,0xF,0),0x3F666666UL,0x3F4CCCCDUL,0x3F333333UL,0x00000000UL,1,PD(0,0,0xF,0),PS_(2,2,0xE4,4),PSE}},
 {"def c2 1,1,1,1; add r0, c1_bx2, c2  (.857, REVIEW_856A 54b: a SetPixelShaderConstant value whose 2c - 1 is below -0.5, read plain)",0,1,{PSV,81,PD(2,2,0xF,0),0x3F800000UL,0x3F800000UL,0x3F800000UL,0x3F800000UL,2,PD(0,0,0xF,0),PS_(2,1,0xE4,4),PSRC(2,2),PSE}},
 {"mad r0, c1_bx2, v0, -c1_bx2  (.856: c1 read with _bx2 and -_bx2, two slots)",0,1,{PSV,4,PD(0,0,0xF,0),PS_(2,1,0xE4,4),PSRC(1,0),PS_(2,1,0xE4,5),PSE}},
 {"def c2 -0.9,-0.6,-0.3,0; mov r0, -c2  (.854 45b probe A: plain constants below -0.5, no _bx2)",0,1,{PSV,81,PD(2,2,0xF,0),0xBF666666UL,0xBF19999AUL,0xBE99999AUL,0x00000000UL,1,PD(0,0,0xF,0),PS_(2,2,0xE4,1),PSE}},
 /* .861 (REVIEW_860A 62w: sub compiles as a + (-c), the constant's slot negated; for c_bx2 the slot holds 2c - 1, for -c_bx2 1 - 2c,
  * either can be negative, and a negated negative constant is the engine fault 52f / 55a found): each sub next to its add form, every
  * one t0 + 0.6 (CC6633 + 0.6: FFFFCC); the fault reads t0 alone (CC6633) */
 {"def c2 0.2; tex t0; sub r0, t0, c2_bx2  (.861 62w: the slot -0.6, negated)",1,1,{PSV,81,PD(2,2,0xF,0),0x3E4CCCCDUL,0x3E4CCCCDUL,0x3E4CCCCDUL,0x00000000UL,TEXT(0),3,PD(0,0,0xF,0),PSRC(3,0),PS_(2,2,0xE4,4),PSE}},
 {"def c2 0.2; tex t0; add r0, t0, -c2_bx2  (.861 62w: its add form)",1,1,{PSV,81,PD(2,2,0xF,0),0x3E4CCCCDUL,0x3E4CCCCDUL,0x3E4CCCCDUL,0x00000000UL,TEXT(0),2,PD(0,0,0xF,0),PSRC(3,0),PS_(2,2,0xE4,5),PSE}},
 {"def c2 0.8; tex t0; sub r0, t0, -c2_bx2  (.861 62w: the slot 1 - 2c = -0.6, negated)",1,1,{PSV,81,PD(2,2,0xF,0),0x3F4CCCCDUL,0x3F4CCCCDUL,0x3F4CCCCDUL,0x00000000UL,TEXT(0),3,PD(0,0,0xF,0),PSRC(3,0),PS_(2,2,0xE4,5),PSE}},
 {"def c2 0.8; tex t0; add r0, t0, c2_bx2  (.861 62w: its add form)",1,1,{PSV,81,PD(2,2,0xF,0),0x3F4CCCCDUL,0x3F4CCCCDUL,0x3F4CCCCDUL,0x00000000UL,TEXT(0),2,PD(0,0,0xF,0),PSRC(3,0),PS_(2,2,0xE4,4),PSE}},
 {"def c2 -0.6; tex t0; sub r0, t0, c2  (.861 62w: a def'd -0.6, negated)",1,1,{PSV,81,PD(2,2,0xF,0),0xBF19999AUL,0xBF19999AUL,0xBF19999AUL,0x00000000UL,TEXT(0),3,PD(0,0,0xF,0),PSRC(3,0),PSRC(2,2),PSE}},
 {"def c2 -0.6; tex t0; add r0, t0, -c2  (.861 62w: its add form)",1,1,{PSV,81,PD(2,2,0xF,0),0xBF19999AUL,0xBF19999AUL,0xBF19999AUL,0x00000000UL,TEXT(0),2,PD(0,0,0xF,0),PSRC(3,0),PS_(2,2,0xE4,1),PSE}},
 {"tex t0; add_sat r0, t0, v1",1,1,{PSV,TEXT(0),2,PD(0,0,0xF,P_SAT),PSRC(3,0),PSRC(1,1),PSE}},
 {"tex t0; mul_x2 r0, t0, v0",1,1,{PSV,TEXT(0),5,PD(0,0,0xF,P_X2),PSRC(3,0),PSRC(1,0),PSE}},
 {"tex t0; sub r0, t0, c0; mul r0, r0, c1",1,1,{PSV,TEXT(0),3,PD(0,0,0xF,0),PSRC(3,0),PSRC(2,0),5,PD(0,0,0xF,0),PSRC(0,0),PSRC(2,1),PSE}},
 {"tex t0; tex t1; mul r0.rgb, t0, v0; +mov r0.a, t1",2,1,{PSV,TEXT(0),TEXT(1),5,PD(0,0,0x7,0),PSRC(3,0),PSRC(1,0),1|P_CO,PD(0,0,0x8,0),PSRC(3,1),PSE}},
 {"tex t0; mov r1, t0; mul r1, r1, c0; add r0, r1, v0",1,1,{PSV,TEXT(0),1,PD(0,1,0xF,0),PSRC(3,0),5,PD(0,1,0xF,0),PSRC(0,1),PSRC(2,0),2,PD(0,0,0xF,0),PSRC(0,1),PSRC(1,0),PSE}},
 {"tex t0; tex t1; mov r0, t0; cnd r0, r0.a, t1, v0",2,1,{PSV,TEXT(0),TEXT(1),1,PD(0,0,0xF,0),PSRC(3,0),80,PD(0,0,0xF,0),PS_(0,0,0xFF,0),PSRC(3,1),PSRC(1,0),PSE}},
 {"tex t0; mul r0, 1-t0, t0.a",1,1,{PSV,TEXT(0),5,PD(0,0,0xF,0),PS_(3,0,0xE4,6),PS_(3,0,0xFF,0),PSE}},
 {"tex t0; tex t1; tex t2; mul r1, t0, t1; mad r0, t2, v0, r1",3,1,{PSV,TEXT(0),TEXT(1),TEXT(2),5,PD(0,1,0xF,0),PSRC(3,0),PSRC(3,1),4,PD(0,0,0xF,0),PSRC(3,2),PSRC(1,0),PSRC(0,1),PSE}},
 {"tex t0; add_d2 r0, t0, v0; mul_x4 r0, r0, c0",1,1,{PSV,TEXT(0),2,PD(0,0,0xF,P_D2),PSRC(3,0),PSRC(1,0),5,PD(0,0,0xF,P_X4),PSRC(0,0),PSRC(2,0),PSE}},
 {"tex t0; mul r0, t0_bias, -v0  (then) add r0, r0, c0",1,1,{PSV,TEXT(0),5,PD(0,0,0xF,0),PS_(3,0,0xE4,2),PS_(1,0,0xE4,1),2,PD(0,0,0xF,0),PSRC(0,0),PSRC(2,0),PSE}},
 {"mul r0, v0, v1  (no texture)",0,1,{PSV,5,PD(0,0,0xF,0),PSRC(1,0),PSRC(1,1),PSE}},
 {"def c0 2,2,2,2; tex t0; mul r0, t0, c0  (.843, 7b: the constant held to 1: the texture unchanged)",1,1,{PSV,81,PD(2,0,0xF,0),0x40000000UL,0x40000000UL,0x40000000UL,0x40000000UL,TEXT(0),5,PD(0,0,0xF,0),PSRC(3,0),PSRC(2,0),PSE}},
 {"sub r0, v0, 1-c0  (.843: two adds)",0,1,{PSV,3,PD(0,0,0xF,0),PSRC(1,0),PS_(2,0,0xE4,6),PSE}},
 {"tex t0; sub r0, t0, 1-v0  (.843: two adds, a texel first)",1,1,{PSV,TEXT(0),3,PD(0,0,0xF,0),PSRC(3,0),PS_(1,0,0xE4,6),PSE}},
 {"mad r0, v0, c0, c1  (constants, no t register: .837)",0,1,{PSV,4,PD(0,0,0xF,0),PSRC(1,0),PSRC(2,0),PSRC(2,1),PSE}},
 {"tex t0; def c2-c7; mov r1, t0; mul, add, mad, sub, mul r1 by c0, c2-c6; add r0, r1, c7; mul r0.rgb, r0, v0  (.842: 9 engine instructions, 7 constants)",1,1,{PSV,81,PD(2,2,0xF,0),0x3DCCCCCDUL,0x3E4CCCCDUL,0x3DCCCCCDUL,0x00000000UL,81,PD(2,3,0xF,0),0x3F4CCCCDUL,0x3F666666UL,0x3F000000UL,0x3F800000UL,81,PD(2,4,0xF,0),0x3D4CCCCDUL,0x3D4CCCCDUL,0x3DCCCCCDUL,0x00000000UL,81,PD(2,5,0xF,0),0x3DCCCCCDUL,0x3D4CCCCDUL,0x3DCCCCCDUL,0x00000000UL,81,PD(2,6,0xF,0),0x3F666666UL,0x3F4CCCCDUL,0x3F800000UL,0x3F800000UL,81,PD(2,7,0xF,0),0x3DCCCCCDUL,0x3DCCCCCDUL,0x3D4CCCCDUL,0x00000000UL,TEXT(0),1,PD(0,1,0xF,0),PSRC(3,0),5,PD(0,1,0xF,0),PSRC(0,1),PSRC(2,0),2,PD(0,1,0xF,0),PSRC(0,1),PSRC(2,2),4,PD(0,1,0xF,0),PSRC(0,1),PSRC(2,3),PSRC(2,4),3,PD(0,1,0xF,0),PSRC(0,1),PSRC(2,5),5,PD(0,1,0xF,0),PSRC(0,1),PSRC(2,6),2,PD(0,0,0xF,0),PSRC(0,1),PSRC(2,7),5,PD(0,0,0x7,0),PSRC(0,0),PSRC(1,0),PSE}},
 /* .888 (CRITIQUE_R15B_888 R10-292): sub's second source a _bx2 constant: c0_bx2 is (0, -0.5, 0.5), so v0 - c0_bx2 needs -(-0.5) (99FF00; the
  * negated negative constant read as 0 drew 99CC00); c1_bx2 (-0.6, -0.8, -0.4): FFFFCC */
 {"sub r0, v0, c0_bx2  (.888 R10-292: 99FF00)",0,1,{PSV,3,PD(0,0,0xF,0),PSRC(1,0),PS_(2,0,0xE4,4),PSE}},
 {"sub r0, v0, c1_bx2  (.888 R10-292: FFFFCC)",0,1,{PSV,3,PD(0,0,0xF,0),PSRC(1,0),PS_(2,1,0xE4,4),PSE}},
};
#define PS_NCASE (sizeof(ps_cases)/sizeof(ps_cases[0]))
/* the reference: t[] the textures' colours, v[] diffuse and specular, c[] the constants; all r g b a, 0..1. out = r0 */
static float psr_mod(float x,unsigned long md) {return md==1?-x:md==2?x-0.5f:md==3?-(x-0.5f):md==4?2*x-1:md==5?-(2*x-1):md==6?1-x:x;}
static void psr_src(unsigned long s,float r[2][4],float t[4][4],float v[2][4],float c[8][4],float o[4]) {
 unsigned long ty=(s>>28)&7,n=s&0x7FF,sw=(s>>16)&0xFF,md=(s>>24)&0xF;const float *p=ty==0?r[n&1]:ty==1?v[n&1]:ty==2?c[n&7]:t[n&3];int k;
 for(k=0;k<4;k++)o[k]=psr_mod(p[(sw>>(2*k))&3],md);
}
static void ps_ref(const unsigned long *tok,float t[4][4],float v[2][4],float cin[8][4],float out[4]) {
 float r[2][4],c[8][4],pend[4];float *pdst=0;unsigned long pmask=0;int i=1,k;
 memset(r,0,sizeof(r));memcpy(c,cin,sizeof(c));
 for(;;){unsigned long tk=tok[i++],op=tk&0xFFFF,d,ty,n,mask,sh;float s[3][4],res[4],*dst;int ns,co;
  if(op==0xFFFF)break;
  if(op==81){d=tok[i];for(k=0;k<4;k++){union{unsigned long u;float f;}q;q.u=tok[i+1+k];c[d&7][k]=!(q.f==q.f)?0.0f:q.f>1.0f?1.0f:q.f<-1.0f?-1.0f:q.f;}i+=5;continue;} /* .843 (7b): a constant is -1..1 (MaxPixelShaderValue 1), a NaN 0 */
  if(op==0)continue; /* .864 (REVIEW_860E 66d): nop (it read the next instruction as its operands) */
  if(op==65){i++;continue;} /* .865 (REVIEW_864A 69e): texkill (a pixel drawn has nothing changed; it read the next tokens as operands) */
  if(op==66||op==64){i++;continue;}
  if(op==73||op==74||op==77){i+=2;continue;}if(op==76){i+=3;continue;} /* .858: texm3x3pad / tex / vspec, spec: t3 is the texture given (the lookup is the caller's) */
  ns=op==1?1:(op==4||op==18||op==80||op==88)?3:2; /* .877: cmp (88) and dp4 (9) too */co=(int)((tk>>30)&1);
  d=tok[i++];ty=(d>>28)&7;n=d&0x7FF;mask=(d>>16)&0xF;if(!mask)mask=0xF;sh=(d>>24)&0xF;dst=ty==0?r[n&1]:t[n&3];
  /* a co-issued instruction reads the registers as they were before its partner wrote */
  if(!co&&pdst){for(k=0;k<4;k++)if(pmask&(1UL<<k))pdst[k]=pend[k];pdst=0;}
  for(k=0;k<ns;k++)psr_src(tok[i++],r,t,v,c,s[k]);
  for(k=0;k<4;k++)res[k]=op==1?s[0][k]:op==2?s[0][k]+s[1][k]:op==3?s[0][k]-s[1][k]:op==5?s[0][k]*s[1][k]:op==4?s[0][k]*s[1][k]+s[2][k]:
                     op==18?s[0][k]*s[1][k]+(1-s[0][k])*s[2][k]:op==80?(s[0][k]>0.5f?s[1][k]:s[2][k]):op==88?(s[0][k]>=0.0f?s[1][k]:s[2][k]):op==9?s[0][0]*s[1][0]+s[0][1]*s[1][1]+s[0][2]*s[1][2]+s[0][3]*s[1][3]:
                     s[0][0]*s[1][0]+s[0][1]*s[1][1]+s[0][2]*s[1][2];
  for(k=0;k<4;k++){if(sh==1)res[k]*=2;else if(sh==2)res[k]*=4;else if(sh==0xF)res[k]*=0.5f;if(d&P_SAT){if(res[k]<0)res[k]=0;if(res[k]>1)res[k]=1;}}
  if(pdst){for(k=0;k<4;k++)if(pmask&(1UL<<k))pdst[k]=pend[k];pdst=0;for(k=0;k<4;k++)if(mask&(1UL<<k))dst[k]=res[k];}
  else{memcpy(pend,res,sizeof(pend));pdst=dst;pmask=mask;}
 }
 if(pdst)for(k=0;k<4;k++)if(pmask&(1UL<<k))pdst[k]=pend[k];
 for(k=0;k<4;k++)out[k]=r[0][k]<0.0f?0.0f:r[0][k]>1.0f?1.0f:r[0][k]; /* .854 (45b): the output held to 0..1, as Direct3D does */
}
#endif
