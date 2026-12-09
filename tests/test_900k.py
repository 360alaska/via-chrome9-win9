#!/usr/bin/env python3
"""test_900k.py (.900K): the two reviews of .900I / .900J (independent agents), read from the sources.
R10-456 again: a wide slot's stage from the program's table only for a compiled wide program; the fixed-function four-stage form and
crd_wide take each slot's unit's stage (.900I read stage 0 for every slot there). R10-452 again: MODULATE2X / 4X refused only when the
draw's alpha is seen (blend or alpha test on): .900B - .900H drew those keyed draws. R10-450 again: the open-Lock count goes down on every
primary Unlock (SURFACELOST too) and starts at 0 with each new primary. R10-448: the extra look after the mode set deleted (it ran before
the new pitch). VXLOWRES v1.8: step g says the flip state (DIRECT: R10-449b's branch not exercised). S224: the kept fog quotient keyed on
the x87 precision too.
python3 tests/test_900k.py     (exit 1 on a difference)"""
import re,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
def check(ok,name):
 global fails
 if any(name.startswith(x) for x in ['version: build 900, letter K','R10-452: MODULATE2X']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
bp=R('build.py');core=R('src','vx_d3d_core.c');dd=R('src','vx_ddraw.c');vs=R('src','vxd_vesa.c');fl=R('src','vx855_flip.c');lr=R('src','vx_lowres_test.c')
fu=R('gl','vxgl_fuse.c');sp=R('gl','vxgl_ssepass.c')
check(bp.count("'-DDRV_VER_LETTER=11','-DDRV_VER_SUB=0'")==bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: build 900, letter K (11) everywhere the build is given')
check('const int pw=c->ps.on&&c->ps.ok&&c->ps.x.wide;' in core and 'WRAP_OF(pw?c->ps.x.wset[u]:xp.unit_stage[u])' in core,'R10-456: the program\'s slot table only for a compiled wide program; else each slot\'s unit\'s stage')
# the forms that make xp wide without c->ps.x: their slots are their units
ff4=core[core.index('x->wide=4;vx_d3d_ff4++;')-400:core.index('x->wide=4;vx_d3d_ff4++;')]
cw=core[core.index('static int crd_wide('):core.index('static int crd_wide(')+900]
check('x->wset[k]=x->unit_set[k]&7UL' in ff4 and 'xp->wide=xp->units;' in cw and 'xp->wset[u]=xp->unit_set[u];' in cw and '||xp->wide||' in cw,'R10-456: ff4 and crd_wide are unit-for-slot (wide == units) and run only when the program is not wide itself')
check('static int ckey_c0(vx_d3d_xp *x,uint32_t fmt,uint32_t key,int aused)' in core and 'if(which<0||(aused&&(f0[3]&0x6000UL)))return 0;' in core and core.count('c->state.rs[27]||c->state.rs[15]')==2,
      'R10-452: MODULATE2X / 4X refused only when the alpha is seen (both callers pass blend || alpha test)')
check('lr_lock_open=0;lr_lock_n=0;} /* .900K' in dd and ' if(p&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)){if(lr_lock_open>0)lr_lock_open--;' in dd
      and 'if(p->ddRVal){if(!lr_lock_open)lr_lock_n=0;}else if(lr_lock_n){' in dd,'R10-450: counted down on every primary Unlock; the union forgotten at the last; both 0 at a new primary')
check('VX_flip_iga2()' not in vs and 'const DWORD want=(vx_lowres_on&&hda)?vx_lowres_tp:(hda?hda->pitch:0);' in fl,'R10-448: the look stays in iga2_look; the no-effect call after the mode set gone')
check('VXLOWRES v1.8 (driver .900K' in lr and 'static DWORD flip_state(void)' in lr and 'the one R10-449b changed, is not exercised here' in lr,'VXLOWRES v1.8: step g reports the flip state')
check('kpc!=pc' in fu and 'kpc!=pc' in sp and 'value [eax] modify exact [eax];' in fu,'S224: the kept quotient keyed on the x87 precision')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
