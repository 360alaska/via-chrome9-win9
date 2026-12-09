#!/usr/bin/env python3
"""test_900b.py (.900B): the second release candidate's changes, read from the sources.
R10-385 / R10-385b removed whole (FIX_R10-418: the Flip, Blt and Lock paths are .900's again; VXKEEP gone).
R10-418: the DirectDraw-only low-resolution modes 320x200, 320x240, 400x300, 512x384 and 640x400 at 8, 16 and 32 bits, made on the BIOS's
640x480 mode with the monitor's 640x400 / 640x480 / 800x600 / 1024x768 timing, doubled (SR01's dot clock / 2 with the horizontal counts
halved, CR09's double scan); the four gates (VX_mode_allowed, FixModeInfo / IsModeOK, VESA_modechoice / setmode, DirectDraw's table) agree;
VX_probe 8 / 9; the flip VxD's line counter divided; VXLOWRES v1.2 and VXFLIPCHK v1.1 in QUICK.
R10-410c: a keyed two-unit program whose last instruction read stage 0's alpha straight (texture or diffuse) has that alpha moved into C0
at instruction 0, so the last instruction reads C0 as the MODULATE form does (T900A: both chips reset their 3D engine on the other form);
R10-410b's blanket C0 mask gone; QueryPhases 1196 counts it (VXD3DMON v11.16, VXCKLM v1.2 names a case that reset the engine).
T900A's speed verdicts (both boards): S183, S184, S186, S198 hard-coded on; S181, S182, S192 deleted; S168, S169, S185, S187, S188, S190,
S193 stay live for their own A/B on the software T&L loads (ABEACH :TLP); S194 live (no load).
VXDEPTH v1.3: the refused size only where the driver times sizes itself (VX_probe 1 [15]: not the VX900), and the mode sets listed
(VX_probe 4): the VxD's restore is one set; the arm taken once (pr_take).
python3 tests/test_900b.py     (exit 1 on a difference)"""
import re,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900C=['version: build 900, letter B', 'R10-410c: QueryPhases 1196', 'VXD3DMON v11.16', 'VXCKLM v1.2', 'the sixth word: the decided items', 'the sixth word at boot 0x0BD0F800'] # .900C (letter C, QueryPhases 1203, VXD3DMON v11.17, VXCKLM v1.3, S201 / S205 in the sixth word): test_900c.py
_SUP900CC=['R10-418: the five sizes and the monitor mode', 'R10-418: a low-resolution set programs the doubled timing', 'R10-418: the flip VxD\'s line counter divided', 'R10-418: VX_probe 8 (the list', 'VXLOWRES v1.2'] # .900CC (the owner: scaled onto the BIOS's own modes, no timing changes: test_900cc.py)
_SUP900D=['the undecided items stay live (VXREG AB rows)'] # .900G (letter G): T900B's verdicts, test_900g.py
def _ver():b=open(os.path.join(root,'build.py'),encoding='latin-1').read();l=int(re.search(r"DRV_VER_LETTER=(\d+)",b).group(1));m=re.search(r"DRV_VER_SUB=(\d+)",b);return l*100+(int(m.group(1)) if m else 0)
def _gone900d(name):
 if any(name.startswith(x) for x in _SUP900D) and _ver()>=700:
  print('gone  '+name+' (.900G: see test_900g.py)');return True
 return False
def check(ok,name):
 if _gone900d(name):return
 if any(name.startswith(x) for x in _SUP900CC) and _ver()>=303:
  print('gone  '+name+' (.900CC: see test_900cc.py)');return
 if any(name.startswith(x) for x in _SUP900C) and int(re.search(r"DRV_VER_LETTER=(\d+)",R('build.py')).group(1))>=3:
  print('gone  '+name+' (.900C: see test_900c.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=R('build.py')
check(bp.count("'-DDRV_VER_BUILD=900','-DDRV_VER_LETTER=2'")==bp.count("'-DDRV_VER_BUILD=900'") and bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: build 900, letter B (2) everywhere the build is given')
# R10-385 removed
dd=R('src','vx_ddraw.c');hl=R('src','vx_d3d_hal.c')
check(not any(t in nc(dd) for t in ('kp_','vx_dd_keep','QueryKeep')) and 'VX_DD_kp_drawn' not in hl and not os.path.exists(os.path.join(root,'src','vx_keep_test.c')) and 'VXKEEP' not in bp,
      'R10-385 / 385b removed whole, VXKEEP gone')
# R10-418
vs=R('src','vxd_vesa.c');vi=R('src','vx855_vbe_init.inc');md=R('src','modes.c');en=R('src','enable.c');al=R('src','vx85598.c');fl=R('src','vx855_flip.c')
check(all(x in vs for x in ('{320,200,640,400}','{320,240,640,480}','{400,300,800,600}','{512,384,1024,768}','{640,400,640,400}')),'R10-418: the five sizes and the monitor mode each is doubled from')
check('static void vx_lowres_rebuild(void)' in vs and vs.count('vx_lowres_rebuild();')>=3 and 'vx_lowres_rebuild();' in vi,'R10-418: the low-resolution entries rebuilt after each mode-table change (boot, EDID, NOEDIDHIGHRES)')
check('if(vesa_modes[mode].lowres)' in vs and 'VX_lowres_timing(w, h, vesa_modes[mode].lowres >> 16' in vs and 'vx_lowres_off();' in vs,'R10-418: a low-resolution set programs the doubled timing; any other set turns it off')
check('(id==VX_MODE_OWN && VX_lowres_size(w,h))' in al and 'VX_mode_allowed(VX_MODE_OWN, vx_lowres_set[k].w' in vs,'R10-418 gate 1: VX_mode_allowed takes the low-resolution sizes for the driver\'s own entries only (a BIOS mode of that size refused) and the rebuild asks it')
check('static int IsLowres(' in md and 'wLowresOK++; ok=FixModeInfo(&mode); wLowresOK--;' in md.replace('\n',' ').replace('  ',' ') or ('wLowresOK++' in md and 'IsLowres' in md),'R10-418 gate 2: FixModeInfo lets them through for IsModeOK and ReEnable only')
check('wLowresOK++; ReadDisplayConfig(); wLowresOK--;' in en,'R10-418: ReEnable reads a low-resolution size; the boot keeps the 640x480 floor')
check('in[0]=8;in[1]=0;' in dd and 'DDMODEINFO_PALETTIZED' in dd,'R10-418 gate 4: DirectDraw\'s table gets the VxD\'s low-resolution modes (VX_probe 8)')
check('#define FL_ROW(raw) (((raw)>>16)/vx_scan_div)' in fl,'R10-418: the flip VxD\'s line counter divided while rows are doubled')
check('else if(sub == 8)' in vs and 'else if(sub == 9)' in vs,'R10-418: VX_probe 8 (the list and the last set\'s registers) and 9 (the method)')
lr=R('src','vx_lowres_test.c');mq=R('tools','pkg','make_quick.py')
check('VXLOWRES v1.2' in lr and "('VXLOWRES','vx_lowres_test.c')" in bp and "('VXFLIPCHK','vx_flipchk.c')" in bp and "'LOWRES'" in mq and "'FLIPCHK'" in mq,'VXLOWRES v1.2 and VXFLIPCHK v1.1 built and in QUICK')
# R10-410c
co=R('src','vx_d3d_core.c')
check('vx_d3d_ckey_c0a++' in co and 'x->words[2]|=0x00F20000UL;s_areg(x->words+(n-1)*4,XR_R0);' in co and ' if(x->units==2)w[6]|=0x00F00000UL;' not in co,
      'R10-410c: stage 0\'s alpha moved into C0 for the last instruction; R10-410b\'s blanket mask gone')
check('out[1196]=vx_d3d_ckey_c0a' in hl and 'nret=n>1197?1197:n;' in hl,'R10-410c: QueryPhases 1196')
mo=R('src','vx_d3d_mon.c');ck=R('src','vx_cklm_test.c')
check('VXD3DMON v11.16%s' in mo and 'y[1196]' in mo and 'S181 DirectX 8 lookups' not in mo,'VXD3DMON v11.16: R10-410c\'s count; the S181 line gone')
check('VXCKLM v1.2' in ck and 'THE 3D ENGINE WAS RESET' in ck and 'static void recover(void)' in ck and 'qphases(o,1197)' in ck,'VXCKLM v1.2: a case that reset the engine named; the surfaces restored for the next')
check('def test_colour_key_light_map_r10_410(self):' in R('tests','test_core.py') and '0x01C00530' in R('tests','test_core.py'),'R10-410c: test_core checks the program words')
# T900A's verdicts
sp=R('src','vx_spd880.h');d8=R('src','vx_d3d_dx8.inc');nh=R('src','vx_native3d_hw.c');sn=R('src','vx_d3d_span.inc');ha=R('tools','hal_asm.py');rg=R('src','vx_reg_test.c')
check(not any('#define SPD6_%s '%k in sp for k in ('S181','S182','S183','S184','S186','S192','S198')) and
      '#define SPD6_ALL (SPD6_S163|SPD6_S164|SPD6_S165|SPD6_S168|SPD6_S169|SPD6_S185|SPD6_S187|SPD6_S193|SPD6_S194|SPD6_S188|SPD6_S190)' in sp,'the sixth word: the decided items out of it')
check(not any('SPD6_%s'%k in nc(t) for k in ('S181','S182','S183','S184','S186','S192','S198') for t in (co,d8,nh,sn,hl)),'no switch left for a decided item')
check(co.count('pbad&&bad_prim(')==2,'S183 hard-coded: points and lines validated once')
check('if(fast<0){if((!tc.valid||' in co,'S184 hard-coded: the template built before triangle 0')
check('const int direct=!((uintptr_t)r->x->vsc&15U);' in d8,'S186 hard-coded: vertex shader constants read in place')
check('if(vx3dn_vptr&&!vx3dn_chip900&&p->bursts.n==1' in nh,'S198 hard-coded: the direct slot fill with any viewport')
check('if(fast&&!zinf_fix) {' in co and 'rhw0_fix&&SPD6' not in co,'S182 deleted')
check('dx8_mru_get' not in d8 and 'vx_d3d_s181' not in d8 and 'vx_d3d_s181' not in hl,'S181 deleted')
check('vxs_cull2' not in ha and 'vxs_cull2' not in sn and 'vxs_cull2' not in R('tests','test_cull_asm.c') and '#define VXS_CULL(f) (vx_d3d_sse2?vxs_cull(f):vxs_cull_c(f))' in sn,'S192 deleted (the kernel as .900)')
check(not any('{"%s",'%k in rg for k in ('S181','S182','S183','S184','S186','S192','S198')) and 'VXREG v4.48' in rg,'VXREG v4.48: the decided items\' AB rows gone')
check("0xBD0F800" in R('verification','directdraw.py') and "0xBD0F800" in R('verification','d3d_callbacks.py'),'the sixth word at boot 0x0BD0F800 (mock and assert)')
check(all(('{"%s",'%k) in rg for k in ('S168','S169','S185','S187','S188','S190','S193','S194')),'the undecided items stay live (VXREG AB rows)')
check("tl=x.endswith(':TLP')" in mq and "4 if x.endswith(':TLP')" in mq,'ABEACH: the :TLP form (VXTLP GRID AB alone, software and hardware T&L)')
# VXDEPTH
dp=R('src','vx_depth_test.c')
check('VXDEPTH v1.3' in dp and 'if(!o[15])' in dp and 'probe(v,4,0,o)' in dp,'VXDEPTH v1.3: only where the driver times sizes itself; the sets listed')
check('if(on) pr_arm&=~bit;' in vs,'VXPROBE\'s arm taken once (it stayed armed for 20 s)')
check("pr_set[10] = 2; /* .900B" in vs and "if(back) {hda->flags |= FB_VX_MODE_KEPT; pr_set[10] = 3;}" in vs and '(o[12]==2||o[12]==3)?"REFUSED' in R('src','vxprobe.c'),'the refused set and its restore each marked in the history')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
