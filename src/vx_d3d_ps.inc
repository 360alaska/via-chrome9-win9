/* vx_d3d_ps.inc (.805): Direct3D 8 pixel shaders, stage 1: a ps.1.0 (.826) or ps.1.1 program compiled to the Chrome9's pixel program (the ALU
 * words the fixed-function composer above already writes: docs/PIXEL_SHADER_ANSWERS.md, section 3, VIA's own field names).
 *
 * What stage 1 takes (everything the packet carries: .842: 16 ALU instructions and the eight constants, 8 and 4 before; 3 texture units):
 *   tex t_n                          a texture read: the n-th stage's texture and sampler states, coordinate set TEXCOORDINDEX of stage n
 *   mov add sub mul mad lrp dp3 cnd (.850: ps.1.2's dp4 / cmp parked) with every source modifier of ps.1.1 (negate, bias, bias-negate, bx2, bx2-negate, complement), the
 *                                    .a and .b replicates, write masks, _sat, _x2 _x4 _d2, and co-issued pairs
 *   def c_n, c0 - c7                 constants (eight since .842; .837: a program with no t register too, through a stand-in unit 0)
 * What it leaves for stage 2 (the program is kept as "not drawable": its draws are left out and counted, never drawn wrong):
 *   (.850: texkill in its two valid forms; .858: texm3x3pad / texm3x3tex / texm3x3spec / texm3x3vspec) texreg2ar/gb, texm3x2*, ps.1.4; a fourth texture (.833 took texbem(l), .836 texcoord; .836 took texkill too and
 *   .836B took it out again: its TAU word hung the VX900; .842 a ninth to sixteenth instruction and constants five to eight).
 *
 * Registers: Direct3D's r0, r1 are the engine's r12, r13 (destination bank 3 index 0, 1; read as bank 0 index 12, 13), as VIA's
 * composer keeps intermediate values; a texture register read by the program is temporary r_u, u the unit that loads it (TAU word
 * 301001B0 + u * 01011001: unit u, coordinate slot u, into r_u); v0, v1 are bank 1; c_n is constant slot 20h + n (22030080 + 16 n:
 * the fixed-function programs' constants, slots 0-16h and 2Bh, are left alone). The result is r0: the last instruction that writes
 * all of r0, when nothing reads r0 after it, writes the output oC0 instead; otherwise MOV oC0, r12 is added.
 * MAD is A * B + C: add = A + C with B the inline 1, sub = A - C, mul with C the inline 0; LRP is native (C, A, B) for Direct3D's
 * (s0, s1, s2); DP3 reads .xyz0 of both; CND is (A > 0.5) ? B : C. Register last reads are marked by last_reads() above (XP's rule). */
#define PSR_NONE 0xFFUL
typedef char ps_room_check[sizeof(((vx_d3d_xp*)0)->words)>=24*16&&sizeof(((vx_d3d_xp*)0)->kc_reg)>=10*4&&sizeof(((vx_d3d_ps*)0)->con)>=8*4?1:-1]; /* .842 (a review: con[] stayed 4 and the fifth constant overwrote def c0) */
typedef struct {uint32_t reg,bank,idx,swz,mod;} ps_src; /* reg: the engine's temporary (0-3, 12, 13) or PSR_NONE */
typedef struct {uint32_t op,dst,mask,sat,scale,co,ns;ps_src s[3];uint32_t subk;} ps_ins; /* .888 (R10-292): subk, a SUB whose second source's _bx2 negation was folded into its constant slot */
uint32_t vx_d3d_ps_sub2; /* .843: sub with a 1-x second source, drawn as two adds */
uint32_t vx_d3d_ps_hitmp; /* .888 (R10-265): t-register temporaries placed in r14 / r15 */
static uint32_t ps_pack(uint32_t *out,uint32_t op,uint32_t dbank,uint32_t didx,uint32_t mask,const ps_src *a,const ps_src *b,const ps_src *c,uint32_t scale,uint32_t sat) {
 out[0]=((b->mod&0xF)<<28)|((c->bank&7)<<22)|((c->idx&0x3F)<<16)|((c->swz&0xFFF)<<4)|(c->mod&0xF);
 out[1]=((a->swz&0xF)<<28)|((a->mod&0xF)<<24)|((b->bank&7)<<18)|((b->idx&0x3F)<<12)|(b->swz&0xFFF);
 out[2]=((mask&0xF)<<20)|((a->bank&7)<<14)|((a->idx&0x3F)<<8)|((a->swz>>4)&0xFF);
 out[3]=((op&0x1F)<<16)|((scale&7)<<13)|((sat&1)<<12)|((dbank&3)<<10)|((didx&0xF)<<6)|0x20;
 return 4;
}
/* the channels of its register a source's swizzle takes for the destination channels in `mask` (bit 0 x .. bit 3 w); dp3: x y z */
static uint32_t ps_chan(const ps_src *s,uint32_t mask,int dp3) { /* dp3: x y z read whatever the mask */
 uint32_t j,m=0;if(dp3==2)mask=15U;else if(dp3)mask=7U; /* .877 (REVIEW_877B 3): dp4 (2) reads x y z w whatever its mask */
 for(j=0;j<4;j++)if(mask&(1UL<<j)){uint32_t sel=(s->swz>>(9-3*j))&7;if(sel<4)m|=1UL<<sel;}
 return m;
}
static int ps_reads(const ps_ins *i,uint32_t reg,uint32_t *chan) {
 uint32_t k,m=0;int r=0;
 for(k=0;k<i->ns;k++)if(i->s[k].reg==reg){r=1;m|=(i->op==80&&k==0)?8U:ps_chan(&i->s[k],i->mask,i->op==9?2:i->op==8);} /* .888 (CRITIQUE_R15B_888 R10-293): cnd's first source is r0.a whatever its swizzle (ps.1.1 - 1.3): a co-issued cnd after a write of r0.a reads it */
 if(chan)*chan=m;return r;
}
/* 1: compiled into p->x (the program, its units' stages, the constants it reads); 0: not a program stage 1 draws (p->why says why:
 * 1 version, 2 an instruction not taken, 3 a register or modifier not taken, 4 too many textures or temporaries, 5 too many
 * instructions, 6 too many constants or a constant without a texture, 7 a co-issued pair that reads what its partner writes, 8 no
 * result, 9 the tokens end early) */
/* .850 (REVIEW_849A 27, 3DMark 2001 SE's water): texkill's two valid forms, as VXPSP v1.6 form M proved the TEXKILL word on the VX855 and
 * VX800 (T843: "texkill t0" on a coordinate set with no texture, the diffuse program, 01/90 bit 20, word 304001B1; K, L and N hung, the
 * VX900 not probed): texkill t_n with t_n not loaded by tex (Direct3D 8 refuses "tex t_n; texkill t_n": error X5053). t_n becomes a
 * coordinate unit read only by the TAU (stage bit 28: no 01/90 ALU bit, no stand-in surface read), its slot named in 01/91; the
 * TEXKILL word 304001B1 | slot << 12 after the texture reads (01/93: the last TAU word hands over), 01/90 bit 20 and the start in the
 * TAU. Forms: "texkill t0; mov r0, v0" (form M exactly) and "tex t0; texkill t1; mov r0, t0" (3DMark's shader 3: VXDX8 PS checks
 * both). Taken on all three chips (.858: the VX900 by PROBE.BAT on T857, VXPSQ D and VXDX7's keyed
 * cases; .850-.857 refused it there). vx_d3d_ps_kills: programs compiled with it (QP 920) */
uint32_t vx_d3d_ps_kills,vx_d3d_ps_m3,vx_d3d_ps_max=0x0101UL; /* .875 (REVIEW_874B 87a.1): the spec / vspec gate gone (both compiled from VIA's words; .867-.874 vx_d3d_ps_spec) */
int vx_d3d_ps_compile(const uint32_t *tok,uint32_t ntok,vx_d3d_ps *p) {
 ps_ins ins[20];uint32_t ni=0,i=1,k,j,texn[4],ntl=0,treg[4],ntex=0,ntmp=0,cuse=0,cbx=0,cnbx=0,bem=0,nunit,ncrd=0,cu[4],ncu=0,kill=0,ku=0,bemrd=0; /* .850 (34c): bemrd, t1 read after texbem */ /* .850: kill = texkill's t_n + 1, ku its unit; bem: .833 texbem (1) / texbeml (2) t1, t0 */uint8_t tload[4]={0,0,0,0},tread[4]={0,0,0,0},twr[4]={0,0,0,0};
 uint32_t m3=0,m3pad=0,m3mod=0,m3k=0,m3rd=0,m3pre=0,m2=0; /* .858: texm3x3: m3 1 tex, 2 spec, 3 vspec; m3pad the pads seen; m3mod t0's modifier (0 or _bx2's 5); m3k spec's constant; m3rd t3 read; m3pre the instructions put first */
 uint8_t tcrd[4]={0,0,0,0}; /* .836: texcoord t_n (a coordinate unit: no texture read, unit 0's surface given to its sampler) */
 static const ps_src nul={PSR_NONE,7,0,0x053,0},one={PSR_NONE,5,0,0x924,0},zero={PSR_NONE,5,0,0xB6D,0};
 memset(p,0,sizeof(*p));
 #define PS_FAIL(w) do{p->why=(w);return 0;}while(0)
 if(!ntok||tok[0]<0xFFFF0100UL||tok[0]>(0xFFFF0000UL|vx_d3d_ps_max)) /* .877: up to vx_d3d_ps_max (0101: ps.1.1, the version offered; raised to 0102 with the caps once every ps.1.2 op compiles: REVIEW_876A, the advisor's 6) */ /* .850 (REVIEW_849A 28b): ps.1.0 and 1.1 only, the version offered (.877: dp4 / cmp compiled, the parked copy deleted).  .826 (owner: GTA3's car shaders are ps.1.0, refused for the version alone): ps.1.0, DirectX 8.0's, is a subset of 1.1 and takes its rules; .805-.825 left it out */{p->badop=ntok?tok[0]:0;PS_FAIL(1);}
 for(k=0;k<4;k++)treg[k]=PSR_NONE;
 for(;;){uint32_t t,op,ns=0;ps_ins *q;
  if(i>=ntok)PS_FAIL(9);
  t=tok[i++];op=t&0xFFFFUL;
  if(op==0xFFFFUL)break;
  if(op==0xFFFEUL){i+=(t>>16)&0x7FFFUL;continue;} /* a comment */
  if(op==0)continue;
  if(op==81){uint32_t d;if(i+5>ntok)PS_FAIL(9);d=tok[i];if(((d>>28)&7)!=2||(d&0x7FF)>7)PS_FAIL(3); /* def c_n */
   for(k=0;k<4;k++)p->def[d&7][k]=tok[i+1+k];p->defmask|=1UL<<(d&7);i+=5;continue;}
  if(op==66){uint32_t d;if(i>=ntok)PS_FAIL(9);d=tok[i++];if(((d>>28)&7)!=3||(d&0x7FF)>3||ni||(bem&&!(bem==1&&(d&0x7FF)>=2))||m3pad||tcrd[d&3]||(kill&&kill-1==(d&3)))PS_FAIL(3); /* tex t_n; .877: tex t2 / t3 after texbem (the water, VIA's T18) */
   if(!tload[d&3]){tload[d&3]=1;texn[ntl++]=d&3;}continue;}
  /* .836: texcoord t_n (64): t_n is stage n's coordinate set as a colour, (u, v, 0, 1) clamped to 0..1, a coordinate unit: a unit with
   * no texture read, its set on its own slot (the draw is left out unless that set has two coordinates: vx_d3d_core.c); two ALU
   * instructions first, MOV_SAT r_u.xy, t_u (source bank 3, VXPSP F-I; T836: right on the VX900 too) and MOV r_u.zw, (0, 1) (inline
   * bank 5). texkill (65) is not taken (.836B): .836's TEXKILL TAU word (20401101 | slot, after the texture reads, 01/90 bit 20) hung the
   * VX900's engine at its first draw (T836, VXDX8 PS: a give-up, then the program failed); its form needs a probe first (VXPSP). */
  if(op==65){uint32_t d;if(i>=ntok)PS_FAIL(9);d=tok[i++]; /* .850: texkill t_n (above) */
   if(((d>>28)&7)!=3||(d&0x7FF)>3||ni||bem||kill||tload[d&3]||tcrd[d&3]||m3pad||m3){p->badop=op;PS_FAIL(3);} /* .861 (REVIEW_860A 62f): not after a texm3x3 sequence */
   kill=(d&3)+1;continue;}
  if(op==64){uint32_t d;if(i>=ntok)PS_FAIL(9);d=tok[i++];
   if(((d>>28)&7)!=3||(d&0x7FF)>3||ni||bem||tload[d&3]||tcrd[d&3]||(kill&&kill-1==(d&3))||m3pad||m3){p->badop=op;PS_FAIL(3);} /* .861 (62f): nor texcoord (the m3 prelude starts at word 0) */
   tcrd[d&3]=1;twr[d&3]=0xF;ncrd++;
   cu[ncu++]=d&3;continue;}
  /* .833: texbem / texbeml t1, t0 (ps.1.1): texture 1 read at its coordinates moved by stage 1's BUMPENVMAT times t0's du dv (texbeml
   * also scales it by stage 1's BUMPENVLSCALE and LOFFSET times t0's blue). Drawn as the fixed-function bump program (vx_d3d_core.c
   * compose_bump: XP's CLXP3D T146-T148 words, proven on the boards): its coordinate instructions, the two TAU words, then the program's
   * own instructions with t1 the dependent read's texel (engine r0). Only that form: tex t0 first, t1 the destination, t0 not read by the
   * instructions after (its register holds the du dv texel), no other texture. */
  if(op==67||op==68||op==69||op==70){uint32_t d,sr;if(i+2>ntok)PS_FAIL(9); /* .876: and texreg2ar / texreg2gb t1, t0 (bem 3 / 4: VIA's T08 / T09) */d=tok[i++];sr=tok[i++];
   if(((d>>28)&7)!=3||(d&0x7FF)!=1||((sr>>28)&7)!=3||(sr&0x7FF)!=0||ni||bem||kill||ntl!=1||texn[0]!=0||ncu||m3pad||m3){p->badop=op;PS_FAIL(2);} /* .861 (62f) */
   bem=op==67?1U:op==68?2U:op==69?3U:4U;continue;}
  /* .858 (the ocean and lake water, PLAN_SPEED part 27): texm3x3pad t1, t0; texm3x3pad t2, t0; then texm3x3tex t3, t0 (the texture of stage 3
   * read at the vector M t0, M's rows stages 1-3's coordinate sets), texm3x3spec t3, t0, c_n (read at the reflection of the eye vector
   * c_n about M t0) or texm3x3vspec t3, t0 (the eye vector the rows' fourth coordinates). ps.1.1 has four t registers, so the one form:
   * tex t0 first, t0 the source of all three (plain or _bx2), t1 and t2 not readable or writable after, t3 the result. Drawn as VXPSQ
   * C and E proved on all three chips: the wide vertex form carries four interpolated slots (slot 0 stage 0's set, slots 1-3 the rows),
   * the TAU loads t0's texel, the ALU writes the lookup vector into slot 1 (DP3s, the rows on the A operand as E's words), and the TAU
   * reads stage 3's texture (unit 1, a flat, cube or volume texture) from it (word 311111B1, XP's bump read). spec / vspec: VIA's own
   * words since .873 / .875 (below: the true reflection 2 (N.E) / (N.N) N - E into slot 0, read by 311001B1) */
  if(op==71||op==72||op==73||op==74||op==76||op==77){uint32_t d,s,ck=0,md; /* .876: and texm3x2pad t1, t0 / texm3x2tex t2, t0 (m2; m3 4: VIA's T11) */if(i+2+(op==76?1U:0U)>ntok)PS_FAIL(9);d=tok[i++];s=tok[i++];if(op==76)ck=tok[i++];md=(s>>24)&0xF;
   if(((d>>28)&7)!=3||(d&0x7FF)!=1+m3pad||((s>>28)&7)!=3||(s&0x7FF)!=0||((s>>16)&0xFF)!=0xE4||(md!=0&&md!=4)||ni||bem||kill||ncu||m3||ntl!=1||texn[0]!=0||
      (op==71?m3pad!=0:op==72?(!m2||m3pad!=1):op==73?(m2||m3pad>=2):(m2||m3pad!=2))||(m3pad&&m3mod!=(md?5U:0U))){p->badop=op;PS_FAIL(2);}
   m3mod=md?5U:0U;
   if(op==73||op==71){m3pad++;if(op==71)m2=1;continue;}
   if(op==72){m3=4;tload[2]=1;continue;}
   if(op==76){if(((ck>>28)&7)!=2||(ck&0x7FF)>7||((ck>>16)&0xFF)!=0xE4||((ck>>24)&0xF)){p->badop=op;PS_FAIL(3);}m3k=ck&7;cuse|=1UL<<m3k;}
   m3=op==74?1U:op==76?2U:3U;tload[3]=1;continue;}
  switch(op){case 1:ns=1;break;case 2:case 3:case 5:case 8:case 9:ns=2;break;case 4:case 18:case 80:case 88:ns=3;break;default:p->badop=op;PS_FAIL(2);} /* .877 (REVIEW_876A 88b): dp4 (9) and cmp (88) compiled (VIA's T22 / T23 words); reached only once ps.1.2 is offered */
  if((op==9||op==88)&&(tok[0]&0xFFFFUL)<0x0102UL){p->badop=op;PS_FAIL(2);} /* .877 (REVIEW_877B 2): dp4 and cmp are ps.1.2's: a ps.1.0 / 1.1 stream with them is refused */
  if(ni==20)PS_FAIL(5);
  if(i+1+ns>ntok)PS_FAIL(9);
  q=&ins[ni++];memset(q,0,sizeof(*q));q->op=op;q->ns=ns;q->co=(t>>30)&1;
  {uint32_t d=tok[i++],ty=(d>>28)&7,n=d&0x7FF,sh=(d>>24)&0xF;
   q->mask=(d>>16)&0xF;if(!q->mask)q->mask=0xF;q->sat=(d>>20)&1;
   if(((d>>20)&0xF)>1)PS_FAIL(3);
   q->scale=sh==0?0:sh==1?1:sh==2?2:sh==0xF?5:0xFF;if(q->scale==0xFF)PS_FAIL(3);
   if(ty==0&&n<2)q->dst=12+n;else if(ty==3&&n<4&&!(m3pad&&n))q->dst=0x100|n;else PS_FAIL(3);} /* .858: an m3 program's t1-t3 are not written */ /* .810: a texture register's written channels counted after the sources (below) */
  for(k=0;k<ns;k++){uint32_t s=tok[i++],ty=(s>>28)&7,n=s&0x7FF,sw=(s>>16)&0xFF,md=(s>>24)&0xF;ps_src *o=&q->s[k];
   static const uint8_t mods[7]={0,8,1,9,5,0xD,2};
   /* .888 (CRITIQUE_R15B_888 R10-292): SUB's second source is negated (case 3, mod ^ 8); a constant read _bx2 or -_bx2 is a slot holding
    * 2c - 1 or 1 - 2c, which a negation would read negated (the engine's negated negative constant: 0, T854 45b). The negation goes into
    * the slot instead: _bx2 takes 1 - 2c's, -_bx2 2c - 1's, each read plain (subk: case 3 leaves it as it is) */
   if(op==3&&k==1&&ty==2&&(md==4||md==5)){md^=1;q->subk=1;}
   o->swz=sw==0xE4?0x053UL:sw==0xFF?0x6DBUL:sw==0xAA?0x492UL:0xFFFFUL;if(o->swz==0xFFFFUL||md>6)PS_FAIL(3);
   o->mod=mods[md];o->reg=PSR_NONE;
   if(ty==0&&n<2){o->bank=0;o->idx=12+n;o->reg=12+n;}
   else if(ty==1&&n<2){o->bank=1;o->idx=n;}
   else if(ty==2&&n<8){o->bank=2;o->idx=0x20+n;
    /* .852 (REVIEW_850C 40c, T850 on all three chips: _bx2 on a constant wrong, on a texture right): a constant read with _bx2 or -_bx2 is
     * read plain (or negated) from a slot of its own holding 2c - 1, clamped as the engine holds a constant (ps_xp); idx 40h + n until
     * the slots are given out below */
    if(o->mod==5){o->mod=0;o->idx=0x40+n;cbx|=1UL<<n;}
    /* .856 (T854 45b, every chip: -c1_bx2 read its slot's -0.6 and -0.8 as 0 where a def'd -0.9 and -0.6 read negated came out right):
     * -_bx2 reads a slot of its own holding 1 - 2c, plain (the negation folded into the value, no negative constant negated) */
    else if(o->mod==0xD){o->mod=0;o->idx=0x48+n;cnbx|=1UL<<n;}else cuse|=1UL<<n;}
   else if(ty==3&&n<4){uint32_t rd; /* .810 (review of .809, PS-1): the channels read, against those written so far: a channel not written
     * yet is the loaded texture's (`tex t0; mul t0, t0, v0` read t0 after its own write was counted and gave t0 no unit); a register
     * never loaded read on a channel never written is refused */
    o->bank=0;o->reg=0x100|n;rd=sw==0xFF?8U:sw==0xAA?4U:op==8?7U:op==9?15U:q->mask;if(bem&&n==1)bemrd=1;
    if(m3pad&&(n==1||(n==2&&!m2)))PS_FAIL(3);if(m3&&n==(m2?2U:3U))m3rd=1; /* .858: t1, t2 (pads) not readable; t3 the lookup's texel */
    if(rd&~twr[n]){if(!tload[n]&&!(bem&&n==1))PS_FAIL(3);if(!(bem&&n==1)&&!(m3&&n==(m2?2U:3U)))tread[n]=1;}} /* (its register is given below); .833: t1 after texbem */
   else PS_FAIL(3);}
  if(q->dst&0x100)twr[q->dst&3]|=(uint8_t)q->mask; /* .810 (PS-1): written after its own sources are read */
 }
 if(m3pad&&!m3)PS_FAIL(3); /* .858: pads with no texm3x3tex / spec / vspec after them */
 if(m3){ /* .858: unit 0 stage 0 (t0's texel, engine r0), unit 1 stage 3 (the lookup's texel, r1); t3 must be read (the TAU loads r1, as texbem's t1) */
  if(!m3rd||twr[m2?2:3])PS_FAIL(3);
  if(m3==4&&(tread[0]||twr[0]||tread[3]||twr[3]))PS_FAIL(3); /* .876: texm3x2tex's t2 is r0: t0 not readable after it; t3 unused */
  if(m3>=2&&(twr[0]||(m3==3&&tread[0])))PS_FAIL(3); /* .875 (REVIEW_874B 86a): spec reads t0 after it from r15 (below); vspec does not yet (T04 uses r12-r15); .873: spec's template copies t0's texel out of r0, which then holds stage 3's (t0 not readable after); review A2: nor written (t0 and t3 are both r0: a write to t0 replaced t3's texel) */
  treg[0]=m3==2&&tread[0]?15U:0U;if(m3==4)treg[2]=0;else treg[3]=m3>=2?0U:1U;p->stage[0]=0;p->stage[1]=m3==4?2U:3U;ntex=2;m3pre=m3==1?3U:m3==2?(tread[0]?13U:12U):m3==4?5U:m3mod?16U:12U;} /* .875 (86a): spec with t0 read after it: MOV r15, r0 after word 0, t0 read from r15 (13 words, 01/95 1000) */ /* .873: spec's t3 is r0 (VIA's 311001B1 reads into r0); .875: vspec's too, 16 words with _bx2 (T04), 12 without (T05) */
 if(bem==1&&(tload[2]||tload[3])){ /* .877 (REVIEW_871C 84d, VIA's T18: 3DMark's water): tex t0; texbem t1, t0; tex t2; tex t3: the four units, t1 r0 (the
  * dependent read last), t2 r1, t3 r2; t0 not readable (its du dv), nothing written but r0 / r1 */
  /* .879 (XP's T28, captured on T878: VIA's words for the water with three textures, tex t0; texbem t1, t0; tex t2: t1 r0, t2 r1; t3 neither
   * loaded nor read; p->water 3 for it) */
  const uint32_t w4=tload[3]!=0;
  if(!tload[2]||ntl!=(w4?3U:2U)||tread[0]||twr[0]||twr[1]||twr[2]||twr[3]||!bemrd||!tread[2]||(w4&&!tread[3]))PS_FAIL(3); /* (t2 and t3 read: a TAU result never read is never released, as texbem's t1) */
  treg[1]=0;treg[2]=1;if(w4)treg[3]=2;for(k=0;k<(w4?4U:3U);k++)p->stage[k]=k;ntex=w4?4:3;p->water=w4?1U:3U;}
 else if(bem){ /* .833: t1 is the dependent read's texel (engine r0, TAU 1), t0 is not readable (its du dv); no temporary texture register */
  if(tread[0]||twr[0]||twr[2]||twr[3]||tread[2]||tread[3]||twr[1]||!bemrd)PS_FAIL(3); /* .850 (REVIEW_849F 34c): t1 never read: the TAU loads r0 and nothing releases it (the scoreboard's stall): refused */
  treg[1]=0;p->stage[0]=0;p->stage[1]=1;ntex=2;}
 /* the texture registers: one read as loaded is a unit's (in the order of the tex instructions); one only written is a temporary after them */
 if(!bem&&!m3)for(k=0;k<ntl;k++)if(tread[texn[k]]){if(ntex==4)PS_FAIL(4); /* .877: four textures (VIA's T07) */treg[texn[k]]=ntex;p->stage[ntex]=texn[k];ntex++;}
 /* .836: the coordinate units after the texture units (with no texture unit the core gives unit 0 a stand-in surface: 3DMark 2001's ocean is `texcoord t0; mov r0, t0`); a texcoord register is its
  * unit's r_u, written by the two instructions put first */
 nunit=ntex;
 for(k=0;k<ncu;k++){if(nunit>=3)PS_FAIL(4);p->stage[nunit]=cu[k]|0x40000000UL;if(tcrd[cu[k]])treg[cu[k]]=nunit;nunit++;}
 /* .850: texkill's coordinate unit, read by the TAU only (its t register is not the program's to read or write: refused) */
 if(kill){if(tread[kill-1]||twr[kill-1])PS_FAIL(3);
  if(ncu||!((!ntl&&!ntex&&kill==1)||(ntl==1&&ntex==1&&texn[0]==0&&kill==2)))PS_FAIL(3); /* (the .850 review: only the two forms, 'texkill t0' alone and 'tex t0; texkill t1', not other units or slots) */
  if(nunit>=3)PS_FAIL(4);ku=nunit;p->stage[nunit]=(kill-1)|0x50000000UL;nunit++;}
 /* .837 (MASTER_836D C-4, a gap): constants with no t register at all (def c0; mov r0, c0): the constants go only with a pixel program,
  * which the VxD takes only with a texture unit: a stand-in unit 0 (bit 30 a coordinate unit, bit 29 reading nothing: no slot, no 01/90
  * bit), the core's stand-in surface on its sampler */
 if((cuse|cbx|cnbx)&&!nunit){p->stage[0]=0x60000000UL;nunit=1;}
 /* .888 (CRITIQUE_R14D_886 R10-265, the temporary part): a t register only written, past three units, goes to the engine's r14 / r15 (the
  * temporaries after ps r0 / r1 at r12 / r13; a texm3x3 program uses r12-r15 itself: still refused there). VXPSQ T case on the board */
 if(!bem){uint32_t hi=0;for(k=0;k<4;k++)if(treg[k]==PSR_NONE&&twr[k]){if(nunit+ntmp<3)treg[k]=nunit+ntmp;else{if(m3||hi>=2)PS_FAIL(4);treg[k]=14U+hi;hi++;vx_d3d_ps_hitmp++;}ntmp++;}}
 for(k=0;k<ni;k++){if(ins[k].dst&0x100)ins[k].dst=treg[ins[k].dst&3];
  for(j=0;j<ins[k].ns;j++)if(ins[k].s[j].reg!=PSR_NONE&&(ins[k].s[j].reg&0x100)){ins[k].s[j].reg=treg[ins[k].s[j].reg&3];ins[k].s[j].idx=ins[k].s[j].reg;}}
 /* .843 (REVIEW_841K 9a B4): sub d, a, 1-b has no single form: two adds, d = a - 1 (a + -one: in -1..0 for a colour, so the engine's
  * -1..1 registers never clamp it; a + b first could reach 2), then d = d + b, with the scale and saturate on the second only. When b
  * reads d, or the sub is co-issued, refused as before */
 for(k=0;k<ni;k++)if(ins[k].op==3&&ins[k].s[1].mod==2){ps_ins *q=&ins[k],x,y;const uint32_t d=q->dst;
  if(q->co||(k+1<ni&&ins[k+1].co))continue; /* (refused at emission: PS_FAIL 3) */
  if(q->s[1].reg==d)continue; /* (b reads d: refused; the other order's b - 1 cannot be shown to be 0..1 either: a register the program writes) */
  /* .843 (review of .843 #6): only when the operand of the first add is known to be 0..1 (a v register, or a texture's texel never
   * written by the program, with no modifier): anything else may be below 0 and x - 1 then clamps in the engine's -1..1 registers */
  {const ps_src *o=&q->s[0];const uint32_t md=o->mod;int pos=0;
   if(!md&&o->bank==1)pos=1;
   else if(!md&&o->bank==0&&!bem){const uint32_t st=m3>=2?(o->reg==0?(m3==4?2U:3U):o->reg==15?0U:0xFFU):o->reg<ntex?(p->stage[o->reg]&3):0xFFU; /* .875 (review A 3): spec / vspec's r0 holds stage 3's texel, r15 t0's */
    if(st!=0xFFU&&!twr[st]){pos=1;p->con_bx2|=0x1000000UL<<st;}} /* .875 (CRITIQUE_R10_872 R10-48): bit 24 + stage, the texel taken as 0..1: the draw is left out when that stage's texture is a signed (bump) format */
   if(!pos)continue;}
  if(ni==20)PS_FAIL(5);
  memmove(&ins[k+1],&ins[k],(ni-k)*sizeof(ins[0]));ni++;q=&ins[k];
  {ps_src m1={PSR_NONE,5,0,0x924,8},rd,o;o=q->s[1];o.mod=0;rd.reg=d;rd.bank=0;rd.idx=d;rd.swz=0x053;rd.mod=0; /* (m1: -1.0) */
   x=*q;x.op=2;x.ns=2;x.s[0]=q->s[0];x.s[1]=m1;x.scale=0;x.sat=0;
   y=*q;y.op=2;y.ns=2;y.s[0]=rd;y.s[1]=o;}
  ins[k]=x;ins[k+1]=y;vx_d3d_ps_sub2++;k++;}
 /* a co-issued pair runs side by side: the second must not read what the first writes */
 for(k=1;k<ni;k++)if(ins[k].co){uint32_t ch=0;if(ps_reads(&ins[k],ins[k-1].dst,&ch)&&(ch&ins[k-1].mask))PS_FAIL(7);}
 /* the result */
 {int last=-1;uint32_t direct=0;
  for(k=0;k<ni;k++)if(ins[k].dst==12)last=(int)k;
  if(last<0)PS_FAIL(8);
  direct=ins[last].mask==0xF&&(uint32_t)last==ni-1; /* (only as the program's last instruction: the output is written once, at the end) */
  /* .854 (REVIEW_852C 45b: a last add past 1.0 with no _sat drew wrong): the output written saturated. Exact: Direct3D holds the pixel
   * shader's output to 0..1; only the write to the output gets it (r0 itself, read before, keeps its range) */
  if(direct){ps_ins *q=&ins[last];int in01=(q->op==1||q->op==5)&&!q->scale;
   for(j=0;j<q->ns&&in01;j++){const ps_src *o=&q->s[j];if(o->mod||o->bank!=1)in01=0;} /* (a mov or mul of v registers stays 0..1: left as XP's proven words. Texels not: a signed format's run -1..1, review of .854) */
   q->dst=0x200;if(!in01)q->sat=1;}
  else{ps_ins *q;if(ni==20)PS_FAIL(5);q=&ins[ni++];memset(q,0,sizeof(*q));q->op=1;q->ns=1;q->mask=0xF;q->dst=0x200;q->sat=1;q->s[0].bank=0;q->s[0].idx=12;q->s[0].reg=12;q->s[0].swz=0x053;}}
 if(ni+(bem?(bem<=2?bem*2U:1U):0U)+2U*ncrd+m3pre>24)PS_FAIL(5); /* .875: 24 (96 words, REVIEW_871C 84b); .842: 16 (the packet's 64 words; the engine takes 96, docs/PIXEL_SHADER_ANSWERS.md 01/92); 8 before */ /* (texbem's two coordinate instructions, texbeml's four, come first; .836: texcoord's two each) */
 {uint32_t nc=0,used=cuse|cbx|cnbx,bslot[8];
  /* .852 (40c): c_n read only with _bx2: its own slot holds 2c - 1; read both ways: a free slot (one of c0-c7 the program does not read) for
   * the 2c - 1 copy; none free: refused as a ninth constant would be */
  /* .856: c_n's own slot to its first form (plain, _bx2, -_bx2), a free slot to each other form it is read in */
  uint32_t nslot[8];
  for(k=0;k<8;k++){bslot[k]=k;nslot[k]=k;if((cbx&(1UL<<k))&&(cuse&(1UL<<k))){for(j=0;j<8&&(used&(1UL<<j));j++);if(j==8)PS_FAIL(6);used|=1UL<<j;bslot[k]=j;}
   if((cnbx&(1UL<<k))&&((cuse|cbx)&(1UL<<k))){for(j=0;j<8&&(used&(1UL<<j));j++);if(j==8)PS_FAIL(6);used|=1UL<<j;nslot[k]=j;}}
  for(k=0;k<ni;k++)for(j=0;j<ins[k].ns;j++)if(ins[k].s[j].bank==2&&ins[k].s[j].idx>=0x40&&ins[k].s[j].idx<0x50)ins[k].s[j].idx=0x20+(ins[k].s[j].idx<0x48?bslot[ins[k].s[j].idx-0x40]:nslot[ins[k].s[j].idx-0x48]);
  for(k=0;k<8;k++){if(cuse&(1UL<<k)){if(!nunit)PS_FAIL(6);p->con_slot[nc]=(uint8_t)k;p->con[nc++]=k;}
   if(cbx&(1UL<<k)){if(!nunit)PS_FAIL(6);p->con_slot[nc]=(uint8_t)bslot[k];p->con_bx2|=1UL<<nc;p->con[nc++]=k;}
   if(cnbx&(1UL<<k)){if(!nunit)PS_FAIL(6);p->con_slot[nc]=(uint8_t)nslot[k];p->con_bx2|=0x10001UL<<nc;p->con[nc++]=k;}} /* .856: bit 16 + entry: 1 - 2c */
  p->ncon=nc;cuse=used;} /* (cuse from here: the slots taken, c3's for texbeml below) */ /* .842: all eight (the packet's ten with texbeml's two); four less texbem's before */
 /* .842: texbeml's LSCALE / LOFFSET are constant slot 35 (23h, compose_bump's), which is c3's (20h + 3): c3 moves to slot 28h for it (free: the
  * fixed-function programs use 0-16h and 2Bh); before, a texbeml program reading c3 read LSCALE / LOFFSET, or they its c3 */
 if(bem==2&&(cuse&8U))for(k=0;k<ni;k++)for(j=0;j<ins[k].ns;j++)if(ins[k].s[j].bank==2&&ins[k].s[j].idx==0x23)ins[k].s[j].idx=0x28;
 {const uint32_t bpre=bem?(bem<=2?bem*2U:1U):0U,pre=bpre+2U*ncrd+m3pre; /* .833: texbem's coordinate instructions (compose_bump's pre0 / pre1, as XP's); .836 texcoord's */
  static const uint32_t pre0[8]={0x02C10530UL,0x0008B092UL,0x00300000UL,0x00000C20UL,0x020C06C0UL,0x9008B2EDUL,0x00F00024UL,0x00000420UL};
  static const uint32_t pre1[16]={0x00C10530UL,0x0008B092UL,0x00300000UL,0x00000C20UL,0x00A3B4D0UL,0x500A3B45UL,0x004000B5UL,0x00001420UL,
   0x020C06C0UL,0x9008B2EDUL,0x00F00024UL,0x00000460UL,0x0140B6D0UL,0x302C0492UL,0x00F00005UL,0x00000020UL}; /* .894 (CRITIQUE_XP18 R10-369): the
   * luminance multiply writes xyzw with L replicated (MAD r0.xyzw, r0.xyzw, t0.zzzz'): Direct3D's texbeml scales the texel's alpha too, as VIA's
   * T38 (0140B6D0 3000C053 00F2C005: mask F) draws it; was mask 7 (RGB: 502C0495 00700005). The fixed-function luminance (compose_bump) keeps
   * XP's RGB-only form. */
  static const uint32_t prer2[4]={0x01C00530UL,0x301C0053UL,0x00F00005UL,0x000D0420UL}; /* .876 (REVIEW_871C appendix T08 / T09): MOV T0, r0: t0's texel into slot 0 */
  static const uint32_t prew[8]={0x00C10640UL,0x40091064UL,0x00F00006UL,0x00000C20UL,0x000C0640UL,0x400916A4UL,0x00300022UL,0x00000460UL}; /* .877: VIA's T18 words 0-1:
   * MAD r12, r0.xy11, c17.xy11, t1.xy11 (C: slot 1, the base coordinates); MAD T1.xy, r0.yx11, c17.wz11, r12.xy11 (the moved coordinates into slot 1) */
  for(k=0;k<bpre*4;k++)p->x.words[k]=p->water?prew[k]:bem>=3?prer2[k]:bem==2?pre1[k]:pre0[k];
  {uint32_t m=bpre;for(k=ntex;k<nunit;k++)if(tcrd[p->stage[k]&3]){static const ps_src zw={PSR_NONE,5,0,0xB6C,0};ps_src tb=zw;tb.bank=3;tb.idx=k;tb.swz=0x053; /* (zw: z 0.0, w 1.0) */
    ps_pack(p->x.words+m*4,0x0D,0,k,0x3,&tb,&nul,&nul,0,1);ps_pack(p->x.words+(m+1)*4,0x0D,0,k,0xC,&zw,&nul,&nul,0,0);m+=2;}}
 for(k=0;k<ni;k++){const ps_ins *q=&ins[k];uint32_t *w=p->x.words+(pre+k)*4,db,di;ps_src a,b,c;
  if(q->dst==0x200){db=2;di=0;}else if(q->dst>=12){db=3;di=q->dst-12;}else{db=0;di=q->dst;}
  switch(q->op){
   case 1:ps_pack(w,0x0D,db,di,q->mask,&q->s[0],&nul,&nul,q->scale,q->sat);break;
   case 2:ps_pack(w,0x00,db,di,q->mask,&q->s[0],&one,&q->s[1],q->scale,q->sat);break;
   case 3:c=q->s[1];if(c.mod==2)PS_FAIL(3);if(!q->subk)c.mod^=8;ps_pack(w,0x00,db,di,q->mask,&q->s[0],&one,&c,q->scale,q->sat);break; /* (a - (1 - b) has no single form) */
   case 5:ps_pack(w,0x00,db,di,q->mask,&q->s[0],&q->s[1],&zero,q->scale,q->sat);break;
   case 4:ps_pack(w,0x00,db,di,q->mask,&q->s[0],&q->s[1],&q->s[2],q->scale,q->sat);break;
   case 18:ps_pack(w,0x11,db,di,q->mask,&q->s[1],&q->s[2],&q->s[0],q->scale,q->sat);break;
   case 80:ps_pack(w,0x0A,db,di,q->mask,&q->s[0],&q->s[1],&q->s[2],q->scale,q->sat);break;
   case 88:ps_pack(w,0x09,db,di,q->mask,&q->s[0],&q->s[1],&q->s[2],q->scale,q->sat);break; /* .877: CMP A, B, C = s0 >= 0 ? s1 : s2 (VIA's T23: 00400530 30081053 00F0A005 00090820) */
   case 9:ps_pack(w,0x03,db,di,q->mask,&q->s[0],&q->s[1],&nul,q->scale,q->sat);break; /* .877: DP4 (VIA's T22, opcode 03) */
   case 8:a=q->s[0];b=q->s[1];a.swz=(a.swz&~7UL)|5;b.swz=(b.swz&~7UL)|5;ps_pack(w,0x02,db,di,q->mask,&a,&b,&nul,q->scale,q->sat);break;
  }}
  /* .858: texm3x3's instructions, first: N = M t0 (three DP3s, the row the A operand: bank 3, slot 1-3, .xyz0; t0's texel, r0, with its
   * modifier the B operand); tex writes N into slot 1 (its x, y, z: each DP3 reads its row before the write); spec / vspec into r2, then
   * E (vspec: r3.xyz = the rows' w; spec: c_n read as it is, never negated: the engine's negated constants), r2.w = N.E, r3.w = N.N / 2,
   * r2 = N (N.E), slot 1 = E (-N.N / 2) + r2 */
  /* .873 (REVIEW_871C 84b, REVIEW_872A 85a: VXPSQ U, VIA's T03 words raw, every pixel right on the C7 VX855): texm3x3spec is VIA's own
   * program (XP's s3g, T03), 12 words: MOV r12, r0 (the texel out of the TAU's register); MAD x2 r13 / r14, r12, 1, c22.y (_bx2 as 2 (x - 0.5),
   * a copy for each DP3); DP3 r13.x, t1, r13; DP3 r13.y, t2, r14; MAD x2 r12, r12, 1, c22.y; DP3 r13.z, t3, r12 (N = M t0 in r13);
   * DP3 r12.x, N, N; DP3 r12.y, N, E; RCP r12.x; MAD x2 r12.x, r12.x, r12.y, 0 (2 (N.E) / (N.N)); MAD T0, r13, r12.x, -E (the true reflection
   * into slot 0, read by stage 3's unit 1 with 311001B1 into r0). Only E's constant changes (words 8 B and 11 C: c_n's slot 20h + n);
   * c22 = VIA's (22030058, x->c22). t0 without _bx2: the three MAD x2 words are MOVs of r12 (word 5 a MOV r12, r12, keeping 01/95 0x800) */
  if(m3==2){static const uint32_t sp[48]={0x01C00530UL,0x301C0053UL,0x00F00005UL,0x000D0C20UL, 0x00962490UL,0x30140924UL,0x00F00C05UL,0x00002C60UL,
    0x00962490UL,0x30140924UL,0x00F00C05UL,0x00002CA0UL, 0x01C00530UL,0x4000D054UL,0x0012C105UL,0x00020C60UL, 0x01C00530UL,0x4020E054UL,0x0022C205UL,0x00020C60UL,
    0x00962490UL,0x30140924UL,0x00F00C05UL,0x00002C20UL, 0x01C00530UL,0x3000C053UL,0x0042C305UL,0x00020C60UL, 0x01C00530UL,0x3000D053UL,0x00100D05UL,0x00020C20UL,
    0x01C00530UL,0x30080053UL,0x00200D05UL,0x00020C20UL, 0x01C00530UL,0x001C0053UL,0x00100C00UL,0x04060C20UL, 0x0140B6D0UL,0x0000C249UL,0x00100C00UL,0x00002C20UL,
    0x00800538UL,0x3020C000UL,0x00F20D05UL,0x00000420UL};
   for(k=0;k<48;k++)p->x.words[k]=sp[k];
   p->x.words[33]=(sp[33]&~(0x3FUL<<12))|((0x20UL+m3k)<<12);p->x.words[44]=(sp[44]&~(0x3FUL<<16))|((0x20UL+m3k)<<16); /* E: c_n */
   if(!m3mod){const ps_src r12s={12,0,12,0x053,0};ps_pack(p->x.words+4,0x0D,3,1,0xF,&r12s,&nul,&nul,0,0);ps_pack(p->x.words+8,0x0D,3,2,0xF,&r12s,&nul,&nul,0,0);ps_pack(p->x.words+20,0x0D,3,0,0xF,&r12s,&nul,&nul,0,0);}
   if(m3pre==13){for(k=47;k>=4;k--)p->x.words[k+4]=p->x.words[k]; /* .875 (86a): MOV r15, r0 (word 0 into r15: destination register 3 of bank 3) as word 1, the rest one later */
    p->x.words[4]=p->x.words[0];p->x.words[5]=p->x.words[1];p->x.words[6]=p->x.words[2];p->x.words[7]=(p->x.words[3]&~(15UL<<6))|(3UL<<6);}}
  /* .875 (REVIEW_874B 87a.1, REVIEW_871C 84b / 84c: VXPSQ W, VIA's T05 words raw, +Z magenta on all four boards): texm3x3vspec is VIA's own
   * program. t0 plain: XP's T05 (3DMark 2001's), 12 words: MOV r12.x / y / z, t1-t3.w (E, the rows' w); DP3 T0.x / y / z, t1-t3, r0 (N = M t0
   * into slot 0, the texel read straight from r0); DP3 r13.x, t0, t0 (N.N); DP3 r13.y, t0, r12 (N.E); RCP r13.x; MAD x2 r13.x, r13.x, r13.y, 0
   * (2 (N.E) / (N.N)); MAD r13, t0, r13.x, 0; MAD T0, r13, 1, -r12 (the true reflection into slot 0, read by unit 1 with 311001B1 into r0).
   * t0_bx2: XP's T04, 16 words: E into r12 as T05; MOV r13, r0; MAD x2 r14 / r15, r13, 1, c22.y (_bx2 as 2 (x - 0.5), a copy for each DP3);
   * DP3 r14.x, t1, r14; DP3 r14.y, t2, r15; MAD x2 r13, r13, 1, c22.y; DP3 r14.z, t3, r13 (N in r14); DP3 T0.x, N, N (slot 0 a scratch);
   * DP3 r13.y, N, E; RCP r13.x, t0.x; MAD x2; MAD r13, N, r13.x, 0; MAD T0, r13, 1, -r12. No constant of the program's (E is per vertex) */
  else if(m3==4){static const uint32_t t11[20]={0x00962490UL,0x30140924UL,0x00F00005UL,0x00002C20UL, 0x00962490UL,0x30140924UL,0x00F00005UL,0x00002C60UL,
    0x01C00530UL,0x4000C054UL,0x0012C105UL,0x00020C20UL, 0x01C00530UL,0x4020D054UL,0x0022C205UL,0x00020C20UL, 0x01C00530UL,0x401C0053UL,0x00F20C06UL,0x000D0420UL};
   /* .876 (REVIEW_871C appendix T11, VIA's texm3x2pad / texm3x2tex): MAD x2 r12 / r13, r0, 1, c22.y (_bx2 as 2 (x - 0.5), a copy for each
    * DP3); DP3 r12.x, t1, r12; DP3 r12.y, t2, r13; MOV T0, r12.xy11 (the 2D coordinate into slot 0, read by unit 1 with 311001B1 into r0:
    * VIA's unit-2 word 321001B2 as unit 1, as spec's). t0 without _bx2: words 0 and 1 MOVs of r0 */
   for(k=0;k<20;k++)p->x.words[k]=t11[k];
   if(!m3mod){const ps_src r0s={0,0,0,0x053,0};ps_pack(p->x.words,0x0D,3,0,0xF,&r0s,&nul,&nul,0,0);ps_pack(p->x.words+4,0x0D,3,1,0xF,&r0s,&nul,&nul,0,0);}}
  else if(m3==3){static const uint32_t t5[48]={0x01C00530UL,0xB01C0053UL,0x0010C16DUL,0x000D0C20UL, 0x01C00530UL,0xB01C0053UL,0x0020C26DUL,0x000D0C20UL,
    0x01C00530UL,0xB01C0053UL,0x0040C36DUL,0x000D0C20UL, 0x01C00530UL,0x40000054UL,0x0012C105UL,0x04020420UL, 0x01C00530UL,0x40000054UL,0x0022C205UL,0x00020420UL,
    0x01C00530UL,0x40000054UL,0x0042C305UL,0x00020420UL, 0x01C00530UL,0x400C0054UL,0x0010C005UL,0x00020C60UL, 0x01C00530UL,0x4000C054UL,0x0020C005UL,0x00020C60UL,
    0x01C00530UL,0x001C0053UL,0x00100D00UL,0x04060C60UL, 0x0140B6D0UL,0x0000D249UL,0x00100D00UL,0x00002C60UL, 0x0140B6D0UL,0x3000D000UL,0x00F0C005UL,0x00000C60UL,
    0x020C0538UL,0x30140924UL,0x00F20D05UL,0x00000420UL};
   static const uint32_t t4[64]={0x01C00530UL,0xB01C0053UL,0x0010C16DUL,0x000D0C20UL, 0x01C00530UL,0xB01C0053UL,0x0020C26DUL,0x000D0C20UL,
    0x01C00530UL,0xB01C0053UL,0x0040C36DUL,0x000D0C20UL, 0x01C00530UL,0x301C0053UL,0x00F00005UL,0x000D0C60UL, 0x00962490UL,0x30140924UL,0x00F00D05UL,0x00002CA0UL,
    0x00962490UL,0x30140924UL,0x00F00D05UL,0x00002CE0UL, 0x01C00530UL,0x4000E054UL,0x0012C105UL,0x00020CA0UL, 0x01C00530UL,0x4020F054UL,0x0022C205UL,0x00020CA0UL,
    0x00962490UL,0x30140924UL,0x00F00D05UL,0x00002C60UL, 0x01C00530UL,0x4000D054UL,0x0042C305UL,0x00020CA0UL, 0x01C00530UL,0x4000E054UL,0x00100E05UL,0x00020420UL,
    0x01C00530UL,0x4000C054UL,0x00200E05UL,0x00020C60UL, 0x01C00530UL,0x001C0053UL,0x0010C000UL,0x04060C60UL, 0x0140B6D0UL,0x0000D249UL,0x00100D00UL,0x00002C60UL,
    0x0140B6D0UL,0x3000D000UL,0x00F20E05UL,0x00000C60UL, 0x020C0538UL,0x30140924UL,0x00F20D05UL,0x00000420UL};
   if(m3mod)for(k=0;k<64;k++)p->x.words[k]=t4[k];else for(k=0;k<48;k++)p->x.words[k]=t5[k];}
  else if(m3){ps_src a,b;uint32_t m=0,r; /* texm3x3tex alone now (.875): N into slot 1 (destination bank 1) */
   for(r=0;r<3;r++){a.reg=PSR_NONE;a.bank=3;a.idx=1+r;a.swz=0x055;a.mod=0;b.reg=0;b.bank=0;b.idx=0;b.swz=0x055;b.mod=m3mod;
    ps_pack(p->x.words+m*4,0x02,1,1,1UL<<r,&a,&b,&nul,0,0);m++;}
  }
 last_reads(p->x.words+bpre*4,pre-bpre+ni); /* (the coordinate instructions keep XP's flags; texcoord's are marked with the program's) */
 /* .879 (VIA's T18 and T28, the second review): a bump coordinate word's C read of r12 (the program's r0: MAD T1, ..., r12) is marked as
  * its last read (w0 bit 25) only when no instruction after the coordinate words reads r12, XP's last-read rule over the whole program:
  * T18 reads r0 again (add r0, r0, t3): 000C0640; T28 does not: 020C0640 (XP's T16 / T17, texbem / texbeml then mov r0, t1: marked). The
  * other marks in these words do not depend on the program (word 0's slot read keeps XP's). */
 {uint32_t j;for(k=0;k<bpre;k++){uint32_t *w=p->x.words+k*4,later=0;if(f_creg(w)!=XR_R0)continue;
   for(j=bpre;j<pre+ni&&!later;j++)if(reads(p->x.words+j*4,XR_R0))later=1;
   if(later)w[0]&=~0x2000000UL;else w[0]|=0x2000000UL;}}
 p->x.count=pre+ni;p->x.textured=nunit!=0;p->x.units=nunit;p->x.ps=nunit!=0;
 p->x.h90=ntex?0x18000UL:0x58000UL; /* (.836: no TAU word at all: the program starts in the ALU, VXPSP F's 058001) */p->x.h91=(1UL<<ntex)-1;p->x.h93=ntex?1UL<<(ntex-1):0;p->x.h95=0;p->x.ntau=ntex;
 for(k=0;k<ntex;k++)p->x.tau[k]=0x301001B0UL+k*0x01011001UL;
 if(kill){p->x.tau[ntex]=0x304001B1UL|(ku<<12);p->x.ntau=ntex+1;p->x.h90=(p->x.h90&~0x40000UL)|0x118000UL;p->x.h91|=1UL<<ku;p->x.h93=1UL<<ntex;vx_d3d_ps_kills++;} /* .850: TEXKILL after the texture reads, the program started in the TAU, 01/90 bit 20 */
 for(k=ntex;k<nunit;k++)if(!(p->stage[k]&0x30000000UL))p->x.h90|=1UL<<k;
 if(ntex==4){p->x.h90=0x10000UL;p->x.wide=4;for(k=0;k<4;k++){p->x.wset[k]=p->stage[k]&3;p->x.wdim[k]=2;}} /* .877 (REVIEW_871C 84d, VIA's T07): four textures:
  * 01/90 010000, 91 F, 93 8, TAU 301001B0 311111B1 321221B2 331331B3 (unit k from slot k), the wide vertex form's four slots of two (flat
  * textures only: the core) */ /* .836: the coordinate units read in the ALU (01/90 bits 14:0); .837: not the stand-in */
 if(bem>=3){p->x.h90=0x18000UL;p->x.h91=1;p->x.h93=3;p->x.h95=1;p->x.ntau=2;p->x.tau[0]=0x201001B0UL;p->x.tau[1]=bem==3?0x31100C01UL:0x311006A1UL;} /* .876 (REVIEW_871C 84d, VIA's T08 / T09): texreg2ar /
  * texreg2gb: TAU 0 t0's texel (bit 28 clear: the ALU writes slot 0), MOV T0, r0, TAU 1 unit 1 from slot 0 into r0 with the channels a, r
  * (bits 11:4 C0h) or g, b (6Ah); 01/95 1 (the MOV the first word); t1 is r0, t0 not readable after */
 else if(p->water){p->x.h90=0x18000UL;p->x.h91=0xF;p->x.h93=0xC;p->x.h95=2;p->x.ntau=4;p->x.tau[0]=0x301001B0UL;p->x.tau[1]=0x321121B2UL;p->x.tau[2]=0x331231B3UL;p->x.tau[3]=0x311011B1UL;
  p->x.wide=4;for(k=0;k<4;k++){p->x.wset[k]=k;p->x.wdim[k]=2;} /* .877 (VIA's T18): t0, t2, t3, then unit 1 from slot 1 (written by the ALU) into r0; four slots of two; no bump marker (stage[2] is unit 2's) */
  if(p->water==3){p->x.h91=7;p->x.h93=6;p->x.ntau=3;p->x.tau[2]=0x311011B1UL;p->x.tau[3]=0;p->x.wide=3;p->x.wset[3]=0;p->x.wdim[3]=0;}} /* .879 (VIA's T28): 01/90 18000, 91 7, 92 30003, 93 6, 95 2; TAU t0, t2, then the dependent t1 (301001B0 321121B2 311011B1); three slots of two */
 else if(bem){const int lum=bem==2;p->x.h90=lum?0x18001UL:0x18002UL;p->x.h91=lum?3:1;p->x.h93=3;p->x.h95=lum?4:2;p->x.ntau=2; /* compose_bump's */
  p->x.tau[0]=lum?0x301001B0UL:0x201001B0UL;p->x.tau[1]=lum?0x311011B1UL:0x311001B1UL;p->stage[2]=0x80000000UL|bem;}
 /* .858: texm3x3: TAU 0 (t0's texel, slot 0), the ALU (01/90 bits 1-3: it reads slots 1-3), TAU 1 (unit 1 from slot 1: 311111B1, the default word),
  * the ALU again; four slots, dimensions 2 and the rows' 3 (vspec 4: the eye vector in w). x.wset holds the stage until ps_xp */
 if(m3){p->x.h90=m3==4?0x18006UL:0x1800EUL;p->x.h91=3;p->x.h93=3;p->x.h95=1UL<<(m3pre-1);p->x.wide=m3==4?3U:4U;for(k=0;k<p->x.wide;k++){p->x.wset[k]=k;p->x.wdim[k]=!k?2U:m3==3?4U:3U;}vx_d3d_ps_m3++;
  if(m3>=2){p->x.h91=1;p->x.tau[0]=0x201001B0UL;p->x.tau[1]=0x311001B1UL;p->x.c22=m3==2||m3mod;}}} /* .876: texm3x2tex too (VIA's T11: 01/90 18006, 95 10h, c22 for _bx2; three slots) */ /* .875: vspec as spec (T04's c22.y for _bx2; T05 needs none) */ /* .873: VIA's spec set-up (01/91 1, 01/95 800h: the MAD into T0 the twelfth word; TAU 201001B0 (bit 28 clear: the ALU writes slot 0 later), 311001B1 (unit 1 from slot 0 into r0); c22 for _bx2) */
 p->ok=1;return 1;
 #undef PS_FAIL
}
/* .856 (REVIEW_854B 52f): the constants of the last composed program as they go into the packet (QueryPhases 966-1016: the count, then
 * each one's slot and four words), for VXDX8 PS to print after its _bx2 cases: whether 2c - 1 is computed wrong or written over later */
uint32_t vx_d3d_ps_kc[51];
static void vx_d3d_ps_kc_note(const vx_d3d_xp *x) {uint32_t k,j,n=x->nkc>10?10:x->nkc;vx_d3d_ps_kc[0]=n;for(k=0;k<n;k++){vx_d3d_ps_kc[1+5*k]=x->kc_reg[k];for(j=0;j<4;j++)vx_d3d_ps_kc[2+5*k+j]=x->kc[k][j];}}
/* the composed program of the context's pixel shader, with this moment's stage coordinate sets and constants */
static int ps_xp(const vx_d3d_context *c,vx_d3d_xp *x,uint32_t *err) {
 static const uint32_t t13[4]={0x01C00530UL,0x301C0053UL,0x00F04005UL,0x000D0820UL};uint32_t k,j;
 *err=0;
 if(!c->ps.ok){memset(x,0,sizeof(*x));x->count=1;memcpy(x->words,t13,sizeof(t13));return 0;} /* (its draws are left out by the template: skip 8000) */
 *x=c->ps.x;
 for(k=0;k<x->units;k++){x->unit_stage[k]=c->ps.stage[k]&7;x->unit_set[k]=c->state.tss[c->ps.stage[k]&7][11]&0xFFFFUL;} /* .836: bit 30 a coordinate unit */
 for(k=0;k<x->wide&&k<4;k++)x->wset[k]=c->state.tss[c->ps.x.wset[k]&7][11]&0xFFFFUL; /* .858: each wide slot's stage to that stage's set */
 x->nkc=c->ps.ncon;for(k=0;k<x->nkc;k++){x->kc_reg[k]=0x20+c->ps.con_slot[k];for(j=0;j<4;j++)x->kc[k][j]=c->psk[c->ps.con[k]][j];
  if(c->ps.con_bx2&(1UL<<k))for(j=0;j<4;j++){union{uint32_t u;float f;}v;v.u=x->kc[k][j];v.f=(c->ps.con_bx2&(0x10000UL<<k))?1.0f-v.f*2.0f:v.f*2.0f-1.0f;if(!(v.f==v.f))v.f=0.0f;else if(v.f>1.0f)v.f=1.0f;else if(v.f<-1.0f)v.f=-1.0f;x->kc[k][j]=v.u;}} /* .852 (40c): 2c - 1, clamped to [-1, 1] */
 if((c->ps.stage[2]&0x80000003UL)==0x80000002UL)for(k=0;k<x->nkc;k++)if(x->kc_reg[k]==0x23)x->kc_reg[k]=0x28; /* .842: texbeml's c3 (vx_d3d_ps_compile) */
 if(c->ps.stage[2]&0x80000000UL){const uint32_t *t1=c->state.tss[1],n=x->nkc,lum=(c->ps.stage[2]&3)==2; /* .833 texbem / texbeml: stage 1's
  * matrix (D3D: the destination register's stage) in c11 as compose_bump orders it (M00 M10 M01 M11), texbeml's LSCALE LOFFSET in c35 */
  for(k=n;k>0;k--){x->kc_reg[k+lum]=x->kc_reg[k-1];for(j=0;j<4;j++)x->kc[k+lum][j]=x->kc[k-1][j];}
  x->kc_reg[0]=11;x->kc[0][0]=t1[7];x->kc[0][1]=t1[9];x->kc[0][2]=t1[8];x->kc[0][3]=t1[10];
  if(lum){x->kc_reg[1]=35;x->kc[1][0]=t1[22];x->kc[1][1]=t1[23];x->kc[1][2]=0;x->kc[1][3]=0;}
  x->nkc=n+1+lum;}
 if(c->ps.water){const uint32_t *t1=c->state.tss[1],n=x->nkc; /* .877: the water's matrix (stage 1's BUMPENVMAT) in c17 as VIA's T18 reads it:
  * T1.x = du M00 + dv M10 + u, T1.y = du M01 + dv M11 + v from (c17.x, c17.y, c17.z, c17.w) = (M00, M11, M01, M10) */
  if(n<10){x->kc_reg[n]=17;x->kc[n][0]=t1[7];x->kc[n][1]=t1[10];x->kc[n][2]=t1[8];x->kc[n][3]=t1[9];x->nkc=n+1;}}
 vx_d3d_ps_kc_note(x); /* .856 (52f) */
 return 0;
}
