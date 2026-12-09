#!/usr/bin/env python3
"""test_900a.py (.900A): CRITIQUE_R17B_897 (R17 partial 2: A04 display, an outside review), checked against .897, and the release lettering.
R10-384: R10-378's rule at every caller of SetDisplayMode: RestoreDesktopMode (the VDD's, after a DOS box) carries on when the VxD set the
desktop's mode again whole; PhysicalEnable's second set returns "hardware untouched"; ReEnable repaints after such a refusal (the BIOS's set
cleared the screen); the VxD sets a kept mode up as a success's (MTRR, clear, cursor) and clears the flag at each set. VXDEPTH v1.2 makes
a size refuse (the driver's timing made to fail once) and counts the mode sets. S166 (the owner's call): the GDI call capture deleted:
Pixel, Strblt, ScanLR, FastBorder, DibToDevice_fwd and StretchDIBits_fwd are plain jumps; VX2DTD, VX2PRIM, VX2STRX, VX2SDI2 deleted.
A04 #3: res/config.c's colours commented as COLORREFs. The release: DRV_VER_BUILD stays 900, DRV_VER_LETTER 1 (A); TEXDBG 74 answers both,
VXREG prints .900A.
T899 (three boards): S159 a loss everywhere (deleted: the generator's one entry, FUSE_FAST the plain kernel); VXREV 5c (a context made current
after another drew in it read white): make_current flushes the old context's current attributes (FLUSH_CURRENT) as well as its vertices.
SPEED_MW_899 (the Morrowind run; NOTE_SPEED_MW_899): S168 (a stream-0 change keeps the DirectX 8 segment: dx8_rebind, the core's
VX_D3D_OP_VBASE), S169 (the lights in force in the kept set-ups' key; eight kept set-ups), S181 (the lookups memoised four deep), each a
live switch (the sixth word's bits 14-16; VXREG v4.45 AB rows); S180 needs nothing (dx8_find has had no tombstones since .810); MON-1 to
MON-6 (QueryPhases 1154-1187, TEXDBG BC 9A0-9B0, VXD3DMON v11.14); VXOBJ v1.0 (the A/B load); the dynamic tests (tnl_s169_cases.py,
core_vbase.py, dx8_host SAMESTRIDE) run from run.py.
R10-385 (built at .900A) removed at .900B (FIX_R10-418: Rally needed a full repaint at 640x480, not the shown frame kept).
CRITIQUE_R17C_897 (R17 partial 3): R10-386 to R10-409 (DirectDraw's DONOTWAIT and NOTEARING, flip reset, share slots, overlay
source rounding, flip timing, the colour-op shapes, flat lines and GL_POINT polygons, follow()'s probe, the T&L light NaNs and limits);
S182-S188, S190, S192-S194 live switches (the sixth word's bits 17-27, VXREG v4.46); S189, S195 deleted dead tests; S196; S191 not taken
(S139 again); S197 done at .900.
R10-410 (the owner's FIX_R10-410_CKEY_LIGHTMAP_900, Expendable): a keyed two-stage draw with specular composed again without specular
(T125's form) and keyed, counted (1188); R10-410b: two units write C0 whole at ALU 1; 0x1000 by site (1189-1195); VXD3DMON v11.15,
VXREG v4.47 CKEY, VXCKLM v1.1.
CRITIQUE_R17D_897 (R17 partial 4): R10-411 - R10-417 (1/w underflow, NaN lights, tn_pk4's clamp, fractional powers of tiny bases,
the default material, freed surfaces, call_reset on pressure reclaims); S198 live (bit 28), S199 / S200 exact; S201-S207 to .900B.
python3 tests/test_900a.py     (exit 1 on a difference)"""
import re,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900B=['R10-410 3:','MON-1, MON-2, MON-4','VXD3DMON v11.14','the sixth word: bits 11-28','S150 still fixed on','version: build 900, letter A (1)', 'VXDEPTH v1.2', 'the sixth word: S168, S169, S181', 'VXREG v4.45: AB rows S168, S169, S181', 'S181:', 'VXD3DMON v11.15', 'S182:', 'S183:', 'S184:', 'S186:', 'S192', 'SPD6_ALL', 'VXREG v4.46', 'R10-410b:', 'R10-410 2-3', 'S198:', 'VXCKLM v1.1', 'the colour key'] # .900B (T900A's verdicts, R10-410c, VXDEPTH v1.3, VXD3DMON v11.16, VXCKLM v1.2): test_900b.py
_SUP900D=['S168: the binding finished', 'S169:', 'S185: the live', 'S187: no divide', 'S188: SETRENDERTARGET', 'S193: specular', 'S190: the _b', 'run.py: tnl_s169_cases'] # .900G (letter G; T900B's verdicts, first built in .900D): test_900g.py; test_900d.py
def _gone900d(name):
 if any(name.startswith(x) for x in _SUP900D) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=4:
  print('gone  '+name+' (.900G: see test_900g.py)');return True
 return False
_SUP900H=['R10-384: every caller of SetDisplayMode', 'S194: the two-lane blend'] # .900H (CRITIQUE_R18A: the DRV mask a DWORD with S225 - S231; R10-441: the second set's kept mode is success): test_900h.py
def _ver900h():b=open(os.path.join(root,'build.py'),encoding='latin-1').read();return int(re.search(r"DRV_VER_LETTER=(\d+)",b).group(1))
def check(ok,name):
 if any(name.startswith(x) for x in ['R10-417: call_reset only after something dead']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=9:
  print('gone  '+name+' (.900I: see test_900i.py)');return
 if any(name.startswith(x) for x in _SUP900H) and _ver900h()>=8:
  print('gone  '+name+' (.900H: see test_900h.py)');return
 if _gone900d(name):return
 if any(name.startswith(x) for x in _SUP900B) and int(re.search(r"DRV_VER_LETTER=(\d+)",R('build.py')).group(1))>=2:
  print('gone  '+name+' (.900B: see test_900b.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=R('build.py')
check(bp.count("'-DDRV_VER_BUILD=900','-DDRV_VER_LETTER=1'")==bp.count("'-DDRV_VER_BUILD=900'") and bp.count("'-DDRV_VER_BUILD=900'")>=8 and '10.900.0.0' in R('src','res','vx85598.inf'),
      'version: build 900, letter A (1) everywhere the build is given')
vm=R('src','vxd_main.c');vh=R('src','version.h');rg=R('src','vx_reg_test.c')
check('if(inBuf[0]==0x74){outBuf[0]=0x74;outBuf[1]=DRV_VER_BUILD;outBuf[2]=DRV_VER_LETTER;' in vm and 'outBuf[0]=0x75;outBuf[1]=DRV_VER_BUILD; /* v10.214' in vm and '#define DRV_VER_LETTER 0' in vh,
      'TEXDBG 74 answers the build and its letter; 75 keeps the plain number (testers read it raw)')
check(rg.count('i74=0x74')==2 and "(int)('A'-1+lt[2])" in rg,'VXREG prints the letter (.900A)')
md=R('src','modes.c');en=R('src','enable.c');vs=R('src','vxd_vesa.c')
check('static int mode_kept( void ) {return (hda->flags & FB_VX_MODE_KEPT) != 0;}' in md and 'wPhysUntouched = mode_kept();' in md
      and 'if( mode_kept() ) {wPhysUntouched = 1; return 0;}' in md and 'if(!SetDisplayMode( wScreenX, wScreenY, 0 ) && !mode_kept()) {' in md,
      'R10-384: every caller of SetDisplayMode keeps a mode the VxD set again whole (PhysicalEnable both sets, RestoreDesktopMode)')
check('if( !rc && bReEnabling && wPhysUntouched ) {' in en and 'if(wPhysUntouched) {if(RepaintFunc) RepaintFunc();}' in en and 'else if(Enable( lpDevice, 0, NULL, NULL, NULL )) {' in en,'R10-384: ReEnable repaints after a refusal that kept the old mode (no second set)')
check('if(hda) hda->flags &= ~FB_VX_MODE_KEPT;' in vs and 'if(valid || (hda->flags & FB_VX_MODE_KEPT))' in vs,'R10-384: the VxD clears the flag at each set and sets a kept mode up as a success\'s')
dp=R('src','vx_depth_test.c')
check('VXDEPTH v1.2' in dp and 'static void refused(DWORD bpp)' in dp and 'n1-n0==2' in dp and 'probe(v,3,1,o)' in dp,'VXDEPTH v1.2: a refused size, the desktop kept, two mode sets (R10-378 / R10-384)')
th=R('src','dibthunk.asm');dc=R('src','dibcall.c');hd=R('src','vx_hatch_diag.h')
check('CAPBODY' not in th.replace('(','') .replace('CAPBODY ','') or 'CAPBODY\tmacro' not in th,'S166: CAPBODY gone')
check(all(x in th for x in ('DIBFWD\tPixel','DIBFWD\tStrblt','DIBFWD\tScanLR','DIBFWD\tFastBorder','DIBFWDN\tDibToDevice, DibToDevice_fwd','DIBFWDN\tStretchDIBits, StretchDIBits_fwd'))
      and '_vx_rawcap' not in th,'S166: the six entries are plain jumps (DIBFWD / DIBFWDN)')
check('vx_rawcap' not in nc(dc) and 'vxo_record' not in dc and 'VXH_ARM_CALLS' not in nc(dc) and '#define VXH_ARM_CALLS' not in hd and 'VXH_TAG_OUTP' not in hd,'S166: the capture\'s C side and its header entries gone')
check(not any(os.path.exists(os.path.join(root,'src',f)) for f in ('vx2dtd.c','vx2prim.c','vx2strx.c','vx2sdi2.c')) and not re.search(r"-fe=VX2(DTD|PRIM|STRX|SDI2)\.EXE",bp),'S166: VX2DTD, VX2PRIM, VX2STRX, VX2SDI2 deleted, not built')
fe=R('verification','frontend.py')
check("assert esc(4)==0" in fe and "'_vx_rawcap_on' not in f.sym" in fe,'S166: the compiled-code harness checks the plain forwards and the refused command 4')
check('USER reads these as COLORREFs' in R('src','res','config.c'),'A04 #3: res/config.c\'s colours commented (COLORREF order)')
# ---- T899 ----
ga=R('tools','gl_fuse_asm.py');gf=R('gl','vxgl_fuse.c');gk=R('gl','vxgl_fuse_k.inc');gm=R('gl','vxgl_mesa.c');sp=R('src','vx_spd880.h')
check("VARIANTS = [([], ENTRY, 'vxk_k')]" in ga and 'vxgl_fuse_kernel_s159' not in nc(gf) and '#define FUSE_FAST(f) vxgl_fuse_kernel(f)' in gf and 'VXK_S159' not in nc(gk)
      and 'SPD6_S159' not in nc(sp) and '"S159"' not in rg,'T899: S159 deleted (one kernel entry; its switch, its VXREG row)')
check('_vxgl_fuse_kernel_s159' not in R('gl','vxgl_fuse_k.asm'),'T899: the regenerated kernel has the plain entry alone')
check('if(o){FLUSH_VERTICES(cur,0);FLUSH_CURRENT(cur,0);' in gm,'T899 VXREV 5c: the old context\'s current attributes flushed at make_current')
# ---- SPEED_MW_899 ----
check('#define SPD6_S168 (1UL<<14)' in sp and '#define SPD6_S169 (1UL<<15)' in sp and '#define SPD6_S181 (1UL<<16)' in sp,'the sixth word: S168, S169, S181 at bits 14-16')
check(all(x in rg for x in ('{"S168",0x4D000E0UL,1,','{"S169",0x4D000F0UL,1,','{"S181",0x4D00100UL,1,')),'VXREG v4.45: AB rows S168, S169, S181')
d8=R('src','vx_d3d_dx8.inc');co=R('src','vx_d3d_core.c');ch=R('src','vx_d3d_core.h')
check('static int dx8_rebind(dx8_run_t *r) {' in d8 and 'if(r.draws&&SPD6_ON(SPD6_S168)&&!rec_st&&r.kind==1&&!r.x->s0um&&st==r.x->s0stride&&r.x->mode==1){rc=dx8_chg_note(&r,16,2,&esrc);' in d8
      and 'static uint32_t dx8_vb_q(dx8_run_t *r,vx_ddi_dp2 *q,uint32_t st) {' in d8 and d8.count('if(r->nrb)dx8_bind_at(r,at); /* .900A (S168) */')==2
      and 'if(r->nrb)dx8_bind_at(r,at0); /* .900A (S168) */' in d8 and 'vx_d3d_vbase_fn=0;dx8_rbr=0; /* .900A (S168) */' in d8,
      'S168: the binding finished and a token written at a stream change; each core call (the busy resends too) starts from the binding in force')
check('#define VX_D3D_OP_VBASE 0xF0U' in ch and 'if(op==VX_D3D_OP_VBASE&&vx_d3d_vbase_fn){' in co and 'tn_bound=0;if(!tn_on){bound=0;vv_fresh=0;}pos+=4;continue;}' in co,
      'S168: the core takes the token only from the layer (vx_d3d_vbase_fn set) and binds at the next draw')
check('static DDRAWI_DDRAWSURFACE_LCL *dx8_mru_get(' in d8 and d8.count('SPD6_ON(SPD6_S181)')>=3,'S181: stream 0 and the index buffer memoised four deep (the flush\'s lookup too)')
tl=R('src','vx_d3d_tnl.inc');so=R('src','vx_d3d_tnl_soa.inc')
check('if(kk->rs[0]&&!tn_lkey_eq(kk,t))return 0;' in tl and 'tn_lkey(t,&tn_key);' in tl and 'if(pure){chg|=8;vx_d3d_s169[0]++;}else{chg|=2;vx_d3d_tn_why2[5]++;}' in tl,
      'S169: the lights in force in the key; an enable / disable in its own slot keeps the set-ups')
check('#define TN_RING 8' in so and 'static void tn_ring_save(void) {' in so and 'static int tn_ring_take(' in so and 'if(SPD6_ON(SPD6_S169)){if(vx_d3d_tn_alt_on)tn_ring_save();return;}' in so
      and 'for(k=0;k<TN_RING;k++)tn_rs[k]->key.valid=0;' in so,'S169: eight kept set-ups (dropped and marked with the second one)')
check('uint32_t vx_d3d_mon1[5];' in tl and 'uint32_t vx_d3d_mon2[10];' in tl and 'uint32_t vx_d3d_mon6[4];' in co and 'uint32_t vx_mon4[5];' in R('src','vx_d3d_hal.c')
      and '#define IsBadReadPtr(p,n) vx_isbad_r((p),(n))' in R('src','vx_d3d_hal.h') and 'nret=n>1196?1196:n;' in R('src','vx_d3d_hal.c'),'MON-1, MON-2, MON-4, MON-6: counted, QueryPhases 1154-1187')
v2=R('src','vx855_2d.c')
check('uint32_t vx2d_mon3[16][2],vx2d_site;' in v2 and 'static int idle_n_b(int want) {' in v2 and "(i&0xFFFFFFF0UL)==0x9A0UL" in vm and 'i==0x9B0UL' in vm,'MON-3: the 2D idle waits by entry (TEXDBG BC 9A0-9AF, 9B0 clears)')
mo=R('src','vx_d3d_mon.c')
check('VXD3DMON v11.15%s' in mo and 'static const char *k32_name(DWORD a,DWORD *off)' in mo and '(v11.14, MON-5) this run only' in mo and 'MON-3 the 2D engine' in mo and 'hal_phases(z,1188)==1188' in mo,
      'VXD3DMON v11.14: MON-1 to MON-6 printed; KERNEL32 named by export; the ring-flip waits of this run')
ob=R('src','vx_obj_test.c')
check('VXOBJ v1.0' in ob and '#define NOBJ 300' in ob and 'VXOBJ.REF' in ob and 'VXO_01.CSV' in ob and "-fe=VXOBJ.EXE" in bp,'VXOBJ v1.0: built; 300 objects, the probe pixels against the first run, VXO_01.CSV for ABREPORT')
check('dx8_find' in d8 and 'no tombstones' in d8,'S180: dx8_find has no tombstones (a forgotten entry\'s chain closed up behind it since .810): nothing to build')
rp=R('tests','run.py')
check('tests/tnl_s169_cases.py' in rp and 'tests/core_vbase.py' in rp and 'SAMESTRIDE' in rp,'run.py: tnl_s169_cases, core_vbase, dx8_host SAMESTRIDE (S168 on and off)')
dd=R('src','vx_ddraw.c')
check(not any(t in dd for t in ('kp_','vx_dd_keep','R10-385','QueryKeep')) and 'VX_DD_kp_drawn' not in R('src','vx_d3d_hal.c') and 'QueryKeep' not in bp and 'vx_keep_test' not in bp
      and not os.path.exists(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'src','vx_keep_test.c')) and 'def keep_checks' not in R('verification','directdraw.py'),
      '.900B: R10-385 removed whole (FIX_R10-418: a wrong diagnosis): no kp_ state, no copies, no export, no VXKEEP; Flip, Blt, Lock as .900 apart from R17C')
# ---- CRITIQUE_R17C_897 ----
fh=R('src','vx855_flip.h');fc=R('src','vx855_flip.c');hl=R('src','vx_d3d_hal.c');sp=R('src','vx_spd880.h');rg=R('src','vx_reg_test.c')
check('#define VXF_R_OLDFRONT 5' in fh and 'r[VXF_R_OLDFRONT]=vx_flip_old_front;' in fc and 'static int front_wait(LPDDRAWI_DDRAWSURFACE_LCL s,int nowait) {' in dd
      and dd.count('if(fw==2){p->ddRVal=DDERR_WASSTILLDRAWING;')==2,'R10-386: Blt and Lock with DONOTWAIT on the surface a flip is leaving answer WASSTILLDRAWING')
check('#define NTW_WAIT()' in dd and 'int engine,ntw=0;' in dd,'R10-387: the NOTEARING blank wait made once the blit is known to draw, never under DONOTWAIT')
check('InterlockedExchange((LONG*)&hal_flip_pend,0);return 1;}' in dd,'R10-388: a flip reset clears the pending flip')
check('vx_cas(&sh_tid[k],-1,0)==0' in dd and 't&&t!=-1&&sh_pid[k]==me' in dd,'R10-389: a share slot claimed with -1 and published whole')
check('const DWORD e1=GetLastError(); /* .900A (R10-390)' in dd,'R10-390: the refusal\'s error taken before CloseHandle')
check('(cap&DDSCAPS_PRIMARYSURFACE)&&(hal->pFBHDA32->pitch&31)) return DDHAL_DRIVER_HANDLED;' in dd,'R10-391: CanCreateSurface refuses a primary CreateSurface would refuse')
check('!(vx3dn_rt_why=2,VX3D_busy())&&(m2d_state==0||m2d_state==1)&&!vx_native_display_hold&&e_begin()' in v2,'R10-392: the proof tests the 2D state and the display hold again after VX3D_busy')
check('if(ov_off_pending) {ov_odd=odd0; rc=3; break;}' in v2,'R10-393: a clipped UPDATE that hides puts the field parity back')
check(v2.count('{ov_reason=22; return 1;}')>=2 and 'VX2OVL v1.8' in R('src','vx2ovl.c'),'R10-394: the overlay source start rounded to the unit\'s step (VX2OVL v1.8 asks the cropped-source question)')
check('static int fl_vbto;' in fc and 'if(in_blank(p)&&!vb_wait(p,0,40))fl_vbto=1;' in fc,'R10-395: a timed-out blank-end wait marks the flip timed')
check('CRITIQUE_R17C R10-396' in fc,'R10-396: a present of the wrong size moves nothing')
check('if(c->state.rs[29]&&p.shader.count>2){' in co,'R10-397: the specular recompose only for a program past the key')
check('if(op>=18&&op<=21&&(a1&15)==1&&!shapeB){*err=VX_D3D_COLOROP;return -2;}' in co,'R10-398: ops 18-21 with arg1 CURRENT only in shape B')
check('c->state.rs[9]==1||(nv==1&&in==&gl_in))return 0;' in co,'R10-399: fast_pl declines flat lines')
check('rc=point_square(c,sv,&verts[0][j],in==&gl_in,completed);' in co,'R10-400: GL_POINT polygons take OpenGL\'s point rule')
check('if(n>1152)out[1152]=0;if(n>1153)out[1153]=0;' in hl,'R10-401: QueryPhases 1152-1153 written')
check('static uint32_t fw_ok[2];' in hl and 'IsBadReadPtr' in hl,'R10-402: follow() probes the pointer it follows (two keys memoised)')
check('if(!c->rt_tex||!old->format)return 1;' in hl,'R10-403: rt_leave skips a target already unbound')
check('if(kind==1&&a){int q;for(q=0;q<8;q++)if(vx_cas(&dq_lost_h[q],a,0)==0)' in hl,'R10-404: dq_post only for a real context')
check('if(hr)p->ddrval=(HRESULT)hr; /* .900A (CRITIQUE_R17C R10-405)' in hl,'R10-405: SETRENDERTARGET returns the send\'s own answer')
check('else{r->seg_set=0;r->seg_off=0;r->seg_need=0;r->seg_mk=0;}}' in d8,'R10-406: a segment past 65,535 with no draws cleared')
check('if(TN_COP(st,3)!=1&&(tn_psm||(TN_COP(st,0)!=1&&TN_COP(st,1)!=1&&TN_COP(st,2)!=1))){' in tl,'R10-407: stage 3 searched only when it exists')
check('if(!(dd<=l->range))continue;' in tl and 'att=q>7.8886091e-31f?1.0f/q:q==q?1.0f:0.0f;' in tl and 'if(!(rho>tn_scp[k]))continue;' in tl,'R10-408: NaN range, attenuation and rho as the kernels take them')
check('l0=s->rng?tn_bits(y?s->vt:s->vl):0xFFFFFFFFUL' in so,'R10-409: no range: limits FFFFFFFF')
check('!(rhw0_fix&&SPD6_ON(SPD6_S182))' in co,'S182: rhw-0 tokens skip fast_triangle (live)')
check('(pbad||!SPD6_ON(SPD6_S183))&&bad_prim(' in co,'S183: points and lines validate once (live)')
check('if(SPD6_ON(SPD6_S184)&&(!tc.valid||' in co,'S184: the template built before triangle 0 (live)')
check('eq=sh_eq(&a->shader,&b->shader)' in co and 'SPD6_ON(SPD6_S185)?sh_eq(&bq.shader,&t->shader)' in co,'S185: the live shader words compared (live)')
check('const int direct=SPD6_ON(SPD6_S186)&&!((uintptr_t)r->x->vsc&15U)' in d8,'S186: vertex shader constants read in place (live)')
check(hl.count('SPD6_ON(SPD6_S187)')==3,'S187: no divide in the pitch tests, three sites (live)')
check('surface_find(SPD6_ON(SPD6_S188)?src->tb:table_find(' in hl,'S188: SETRENDERTARGET from the call\'s table (live)')
check('const uint32_t nq=SPD6_ON(SPD6_S193)&&!tnk.spec?3U:4U' in so,'S193: specular splats only with specular (live)')
check('static uint32_t vx_alpha_pixel2(uint32_t s,uint32_t d,uint32_t a,uint32_t bpp) {' in R('src','vx_alpha.h') and dd.count('SPD6_ON(SPD6_S194)?vx_alpha_pixel2(')==2 and 'tests/alpha2_check.c' in rp,'S194: the two-lane blend (live), alpha2_check exhaustive in run.py')
check('CRITIQUE_R17C S189' in co and 'CRITIQUE_R17C S195' in v2 and 'lk_timed=vx2d_prof; /* .900A (CRITIQUE_R17C S196)' in v2,'S189, S195 dead tests deleted; S196 the contended hold timed only when profiling')
ha=R('tools','hal_asm.py');ta=R('tools','tnl_asm.py')
check("('_vxs_cull2',CULL2)" in ha and 'SPD6_ON(SPD6_S192)?vxs_cull2(f):vxs_cull(f)' in R('src','vx_d3d_span.inc') and 'which?vxs_cull2(f):vxs_cull1(f)' in R('tests','test_cull_asm.c'),
      'S192: vxs_cull2 counts once at the end (live); test_cull_asm runs both kernels')
check("('_tnk_cv_b','tnk_cv'" in ta and "'-DTNK_ALI=1'" in ta and 'if(SPD6_ON(SPD6_S190))tnk_spec_b(tnkp);' in so and '__asm__("_tnk_spec_b")' in R('tests','test_tnl_asm.c'),
      'S190: the _b kernels with aligned integer loads (live); test_tnl_asm checks them against the C')
check("('_vxs_eqw2'" not in ha and '/* (.900A: CRITIQUE_R17C S191 is this S139 again: not taken) */' in co,'S191: not taken (it is S139, a measured loss at .893)')
check('#define SPD6_ALL (SPD6_S163|SPD6_S164|SPD6_S165|SPD6_S168|SPD6_S169|SPD6_S181|SPD6_S182|SPD6_S183|SPD6_S184|SPD6_S185|SPD6_S186|SPD6_S187|SPD6_S193|SPD6_S194|SPD6_S188|SPD6_S192|SPD6_S190|SPD6_S198)' in sp
      and '#define SPD6_S190 (1UL<<27)' in sp and '#define SPD6_S198 (1UL<<28)' in sp,'the sixth word: bits 11-28 (0x1FFFF800 at boot)')
check(all(('{"%s",0x4D00%02X0UL,1,'%(n,b)) in rg for n,b in (('S182',17),('S183',18),('S184',19),('S185',20),('S186',21),('S187',22),('S193',23),('S194',24),('S188',25),('S192',26),('S190',27))),
      'VXREG v4.46: AB rows for S182-S188, S190, S192-S194')
# ---- R10-410 (FIX_R10-410_CKEY_LIGHTMAP_900; VXCKLM) ----
check(re.search(r'static int ckey_nospec\(const vx_d3d_context \*c,vx_d3d_xp \*x,uint32_t fmt,uint32_t key(,int cka)?\) \{',co) and re.search(r'\(ckey_c0\(&xp,ts\.format,key(,[^)]*)?\)\|\|ckey_nospec\(c,&xp,ts\.format,key(,ck_alpha)?\)\)',co), # .900K / .900L: ckey_c0's alpha-seen and copy flags, ckey_nospec's copy flag
      'R10-410: a keyed draw with specular and a second stage composed again without specular and keyed (T125\'s form), counted (1188)')
check('if(x->units==2&&((x->words[2]>>20)&15)!=15)for(i=1;i<n;i++){' in co and ' if(x->units==2)w[6]|=0x00F00000UL;' in co,'R10-410b: with two units C0 written whole at ALU 1 (T73\'s one-unit mask 7 kept)')
check(co.count('tc.skip=0x1000;tc_s1000=')==10 and 'if(tc.skip==0x1000)vx_d3d_s1000[tc_s1000&7]++;' in co and 'out[1188]=vx_d3d_ckey_spec_dropped' in hl,'R10-410 3: the 0x1000 drops counted by site (QueryPhases 1189-1195)')
check('"texture form (0x1000: by site in its own line)"' in mo and 'Colour key (R10-410)' in mo and 'VXREG v4.47 CKEY' in rg,'R10-410 2-3: VXD3DMON v11.15 and VXREG CKEY show the key\'s counters and the sites')
check('def test_colour_key_light_map_r10_410(self):' in R('tests','test_core.py') and "('VXCKLM.EXE','vx_cklm_test.c')" in bp and 'VXCKLM v1.1' in R('src','vx_cklm_test.c'),'R10-410: test_core\'s six cases; VXCKLM v1.1 built')
# ---- CRITIQUE_R17D_897 ----
nh=R('src','vx_native3d_hw.c');tn=R('tools','tnl_asm.py')
check('_mm_castps_si128(_mm_and_ps(_mm_cmpgt_ps(W,zero),_mm_cmple_ps(rs,zero))));' in so and 'a place with no code has rhw <= 0 (R10-411)' in R('tests','test_tnq_asm.c'),'R10-411: an underflowed 1/w marked (no rhw 0 to the VxD); test_tnq_asm checks every unmarked place')
check(so.count('m=_mm_or_ps(_mm_cmplt_ps(LD(f->qnlo),d2),_mm_cmpunord_ps(d2,zero));')==2 and so.count('qm=_mm_or_ps(_mm_cmplt_ps(LD(f->qnlo),q),_mm_cmpunord_ps(q,zero));')==2
      and tn.count('cmpunordps xmm0,xmm0')>=1 and 'cmpunordps xmm0,xmm4' in tn and 'q==q?1.0f:0.0f;' in tl,'R10-412: NaN light position or attenuation adds nothing: C kernels, _tnk_plight, the scalar path')
check('0x0F 0x10 0x09 0x0F 0x5D 0xC8 0x66 0x0F 0x5B 0xC1' in tl and 'tn_pk4(f4,tn_one,tn_255)' in tl,'R10-413: tn_pk4 holds a channel at 255 before converting (a NaN still 0)')
check('if(x<7.8886091e-31f&&p>=1.0f)return 0.0f;' in tl and 'sm=_mm_cmplt_ps(x,LD(f->qnlo));' in so and 'tn_log(x*18446744073709551616.0f)-44.361419555836500' in tl,'R10-414: a fractional power of a tiny base computed (scaled by 2^64) in both paths')
check('t->mat[0]=t->mat[1]=t->mat[2]=1.0f;}' in tl,'R10-415: the default material\'s diffuse (1, 1, 1, 0)')
check(hl.count('DDRAWISURFGBL_MEMFREE')>=3 and '(l->dwFlags&DDRAWISURF_INVALID)||(l->lpGbl->dwGlobalFlags&DDRAWISURFGBL_MEMFREE))return 0;' in hl,'R10-416: follow and aol_describe refuse a freed surface')
check('if(dead||reclaimed!=r0)call_reset();' in hl and 'static int dx8_pid_dead(void) {' in d8,'R10-417: call_reset only after something dead was taken back')
check('(quick||(vx3dn_spd888&SPD6_S198))&&vx3dn_vptr' in nh and '{"S198",0x4D001C0UL,1,' in rg,'S198: the direct slot fill with any viewport (live, bit 28; VXREG row)')
check(nh.count('if(vx3dn_cgroups&1){')>=2 and 'if((vx3dn_cgroups&2)&&!vx3dn_wide_dirty){' in nh and set(re.findall(r'SPD6_\w+',nh))=={'SPD6_ALL','SPD6_S198'},'S150 still fixed on; S198 the only switch in vx_native3d_hw.c (test_896 handed over)')
check('r=_mm_andnot_ps(_mm_or_ps(_mm_and_ps(sm,_mm_cmpge_ps(LD(pw),one)),_mm_cmple_ps(x,_mm_setzero_ps())),tnk_exp(f,_mm_mul_ps(LD(pw),lx)));' in so,'R10-173 as R10-414 left it: below 2^-100 cut only for a power of 1 or more (test_882 handed over)')
check('const int sten=stenciled(p),xst=vx3dn_stencil_zw&&sten,d53=dither53(p),fog=fogged(p);' in nh and 'const uint32_t f2=(c3&&n>2)?c3_fe2(p):0;' in nh,'S199 (setup), S200 (c3_fe2 once): exact, no switch')
print('%s: %d wrong'%('FAILED' if fails else 'PASSED',fails));sys.exit(1 if fails else 0)
