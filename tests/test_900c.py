#!/usr/bin/env python3
"""test_900c.py (.900C): the third release candidate's changes, read from the sources.
The owner's call on capability drops (2026-12-06): with logging on (ACCEL_D3D_LOG, or a tester's TEXDBG BC 4DF0005), a draw left out because
the driver cannot do its state is drawn pink (stage 0 SELECTARG1 TFACTOR FF00FF, no units, blend / alpha test / fog / specular / key off,
depth as the game set it), counted (QueryPhases 1197-1202); invalid input still left out; VXD3DMON v11.17; VXCKLM v1.3's keyed DXT1 case;
tests/test_core.py test_pink_draws_900c.
CRITIQUE_R17D S201-S203 (live A/B S201, bit 29): the light kernels' second builds (_tnk_light2, _tnk_light_k2, _tnk_light_h2, _tnk_plight2):
no unused pushes, paddd for psrld + psubd, fog mode 0's alpha by pcmpeqd / pslld; S205-S207 (live A/B S205, bit 30): _tnq_cull4_b (cm == 0
first, cmpnle keep, & 6 step) and _tnq_attr3_b (restrict). test_tnl_asm and test_tnq_asm hold the new builds to the C.
python3 tests/test_900c.py     (exit 1 on a difference)"""
import re,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900D=['version: build 900, letter C', 'VXD3DMON v11.17', 'the sixth word at boot'] # .900G (letter G; T900B's verdicts, first built in .900D): test_900g.py
def _gone900d(name):
 if any(name.startswith(x) for x in _SUP900D) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=4:
  print('gone  '+name+' (.900G: see test_900g.py)');return True
 return False
_SUP900H=['the sixth word: S201 bit 29', 'the new kernels in the .asm', 'S201: the board picks', 'S205 - S207: the _b builds', 'S205: the board picks', 'VXREG rows S201, S205', 'run.py: the new builds against the C'] # .900H (T900G's verdicts: S160 - S165, S194, S201 hard-coded, S205 deleted): test_900h.py
def _ver900h():b=open(os.path.join(root,'build.py'),encoding='latin-1').read();return int(re.search(r"DRV_VER_LETTER=(\d+)",b).group(1))
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900H) and _ver900h()>=8:
  print('gone  '+name+' (.900H: see test_900h.py)');return
 if _gone900d(name):return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
bp=R('build.py')
check(bp.count("'-DDRV_VER_BUILD=900','-DDRV_VER_LETTER=3'")==bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: build 900, letter C (3) everywhere the build is given')
co=R('src','vx_d3d_core.c');hl=R('src','vx_d3d_hal.c');vm=R('src','vxd_main.c');mo=R('src','vx_d3d_mon.c');ck=R('src','vx_cklm_test.c')
check('#define PINK_CAPS 0x000492A0UL' in co and 'static vx_d3d_context *pink_make(const vx_d3d_context *c) {' in co and 'pinkc.state.rs[60]=0xFFFF00FFUL;' in co,'pink: the capability bits and the pink state (TFACTOR FF00FF, every stage off, blend / alpha test / fog / specular / key off)')
check('return pink_prim(c,in,sv,idx,nv,completed,sk);' in co and 'pink_prim(c,in,sv,idx,nv,completed,0x40000UL)' in co,'pink: the primitive sites (0x400, 0x1000, 0x8000, 0x40000)')
check(co.count('vx_d3d_context *pk=pink_tok(c);drop(c);if(!pk){tn_more=0;pos+=len;continue;}pk_real=c;c=pk;}')==3 and co.count('if(pk_real){c=pk_real;pk_real=0;tc.valid=0;}')==3,'pink: the three command sites; the real context back at the next command, at fail and at the end')
check('if(!w||(w&~(PINK_CAPS&0x2A0UL)))return 0;' in co,'pink: a command only when every bit its state set is a capability (0x20, 0x80, 0x200)')
check('vx_d3d_pink_on=event_log_file?1U:0U;' in hl and 'i==0x4DF0005UL' in vm,'pink: on with logging (ACCEL_D3D_LOG), or forced by a tester (TEXDBG BC 4DF0005)')
check('out[1197+k]=vx_d3d_pink[k]' in hl and ('nret=n>1203?1203:n;' in hl or 'nret=n>1214?1214:n;' in hl), # .900HA: 1203-1213 added (test_900ha.py)
'pink: QueryPhases 1197-1202')
check('VXD3DMON v11.17%s' in mo and 'Drawn pink' in mo,'VXD3DMON v11.17: the pink line')
check('VXCKLM v1.3' in ck and 'static void pink_case(void)' in ck and 'pink_force(0);' in ck,'VXCKLM v1.3: the keyed DXT1 case drawn pink; the force off at the end')
check('def test_pink_draws_900c(self):' in R('tests','test_core.py'),'test_core: the pink draws (primitive and command sites, invalid input left out)')
sp=R('src','vx_spd880.h');so=R('src','vx_d3d_tnl_soa.inc');tl=R('src','vx_d3d_tnl.inc');ta=R('tools','tnl_asm.py');asm=R('src','vx_tnl_sse.asm');rg=R('src','vx_reg_test.c')
check('#define SPD6_S201 (1UL<<29)' in sp and '#define SPD6_S205 (1UL<<30)' in sp and '|SPD6_S201|SPD6_S205)' in sp,'the sixth word: S201 bit 29, S205 bit 30 (0x6BD0F800 at boot)')
check(all('public %s\n'%k in asm for k in ('_tnk_light2','_tnk_light_k2','_tnk_light_h2','_tnk_plight2','_tnq_cull4_b','_tnq_attr3_b')),'the new kernels in the .asm')
check('def s201(name,text' in ta and 'def to_text(name,code):' in ta,'tnl_asm: the S201 - S203 edits as text (the kept bytes listed back)')
check('tnk_plight2(f);else tnk_plight(f);' in so and 'tnk_light_k2(f);else tnk_light_k(f);' in so and 'tnk_light_h2(f);else tnk_light_h(f);' in so,'S201: the board picks the second builds (live)')
check('if(!cm){if(vc)TNQ_CULL4(rst,1,0)else TNQ_CULL4(rst,0,0)}' in so and '_mm_cmpnle_sd' in so and '(km&6U)' in so and 'const uint8_t *TNQ_RB s=f->qsrc' in so,'S205 - S207: the _b builds\' C (TNQ_B)')
check('tnq_cull4_b(f_);else tnq_cull4(f_);' in tl and 'tnq_attr3_b(f_);else tnq_attr3(f_);' in tl,'S205: the board picks the _b builds (live)')
check('{"S201",0x4D001D0UL,1,' in rg and '{"S205",0x4D001E0UL,1,' in rg,'VXREG rows S201, S205')
rp=R('tests','run.py')
check('_tnk_light2' in rp and '_tnq_cull4_b' in rp,'run.py: the new builds against the C')
check('0x6BD0F800' in R('verification','directdraw.py') and '0x6BD0F800' in R('verification','d3d_callbacks.py'),'the sixth word at boot in the mock and the assert')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
