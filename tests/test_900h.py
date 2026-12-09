#!/usr/bin/env python3
"""test_900h.py (.900H): CRITIQUE_R18A (R18 partial 1, the 16-bit display driver), read from the sources.
Bugs: R10-441 (PhysicalEnable's second set: a kept mode is the new mode, success), R10-442 (no gamma at 8 bits: caps and the call),
R10-443 (the cursor-path wrappers read their parameters in the asm, no statics), R10-444 (DirectDraw's driver object after the engine
bind), R10-445 (the pending repaint cleared before USER's repaint), R10-446 (ValidateMode answers UNKNOWN), R10-447 (the serial log stops
after its first timeout).
Speed (live A/Bs on the DRV's path mask, now a DWORD; VXREG AB S225 - S231, VXGDIAB v1.1): S225 the 8-bit line fill by REP STOSD, S226
vk_expand's 2x loops, S227 the stretch arithmetic, S228 requests as selector:offset (the VxD maps them), S229 vx_fill_build, S230 the DIB
kernels (vk_run_w: kinds 12-17), S231 the RLE decode. tests/gdi_kernels_900h.py runs S225, S226 and S230 in the built DRV against the
paths they replace.
python3 tests/test_900h.py     (exit 1 on a difference)"""
import re,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
def check(ok,name):
 if any(name.startswith(x) for x in ['S225: the 8-bit line fill', 'S226: vk_expand']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=12:
  print('gone  '+name+' (.900L, T900J\'s verdicts: see test_900l.py)');return
 if any(name.startswith(x) for x in ['version: build 900, letter H', 'the DRV mask a DWORD: S225 - S231', 'S227: one divide', 'S228: the three submissions', 'VXREG v4.50: AB S225 - S231', 'VXGDIAB v1.1', 'T900G: S163, S164, S165, S194, S201', 'T900G: S160 - S162 hard-coded', "T900G: VXREG's and VXGDIAB's rows"]) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=9:
  print('gone  '+name+' (.900I: see test_900i.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=R('build.py');md=R('src','modes.c');en=R('src','enable.c');dib=R('src','dibcall.c');pm=R('src','pm16_calls.c');sc=R('src','scrsw.c');db=R('src','dbgprint.c');vm=R('src','vxd_main.c')
check(bp.count("'-DDRV_VER_LETTER=8','-DDRV_VER_SUB=0'")==bp.count("'-DDRV_VER_BUILD=900'")>=8 or bp.count("'-DDRV_VER_LETTER=8','-DDRV_VER_SUB=2'")==bp.count("'-DDRV_VER_BUILD=900'")>=8, # .900HA: H's second letter A (test_900ha.py)
'version: build 900, letter H (8) everywhere the build is given')
check('if(!SetDisplayMode(wScrX,wScrY,0) && !mode_kept()) {' in md and 'if( mode_kept() ) {wPhysUntouched = 1; return 0;}' not in md and 'wPhysUntouched = mode_kept(); /* .900 (R10-378)' in md,
      'R10-441: the second set\'s kept mode is the new mode (success); the first set\'s refusal still "untouched"')
check('if( wBpp > 8 ) lpInfo->dpCaps1 |= C1_GAMMA_RAMP;' in en and 'C1_GLYPH_INDEX | C1_GAMMA_RAMP' not in en and 'if(wBpp <= 8 || !(wEnabled & 0x7FFF)) return FALSE;' in dib,'R10-442: no gamma at 8 bits or switched away')
fa=pm[pm.index('void FBHDA_access_begin'):pm.index('void FBHDA_clean')];mm=pm[pm.index('void mouse_move'):pm.index('void mouse_move')+900]
check('static DWORD' not in nc(fa) and 'mov ecx, [flags]' in fa and 'mov ebx, [left]' in fa and 'static DWORD' not in nc(mm) and 'movsx esi, word ptr [x]' in mm,'R10-443: the cursor-path wrappers read their parameters, no statics')
i=en.index('if(VX_accel_bind(&lpEng->deFlags, &wEnabled)==VX2D_LOST)');j=en.index('DDCreateDriverObject(1);')
check(j>i and en.count('DDCreateDriverObject(1);')==1,'R10-444: DirectDraw\'s driver object made after the engine bind')
check(sc.index('bPaintPending = 0; /* .900H')<sc.index('RepaintScreen();\n    }'),'R10-445: the pending repaint cleared before USER\'s repaint')
check('rc = VALMODE_NO_UNKNOWN; /* .900H' in md and 'VALMODE_NO_NOMEM' not in nc(md),'R10-446: ValidateMode answers UNKNOWN')
check('if(serial_inited==2) return;' in db and 'else serial_inited=2;' in db,'R10-447: the serial log stops after its first timeout')
check(re.search(r'#define VXL_S225\s+0x0800UL',dib) and re.search(r'#define VXL_S231\s+0x20000UL',dib) and re.search(r'#define VXL_ALL\s+0x3F8FFUL',dib) and 'DWORD vx_dib_mask = VXL_ALL;' in dib
      and 'vx_dib_mask = c.reserved & VXL_ALL;' in dib and '{extern DWORD vx_dib_mask; vx_dib_mask = 0x3F8FFUL;}' in en,'the DRV mask a DWORD: S225 - S231 at 0x800 - 0x20000, all on at load and at each Enable')
check('test word ptr [vx_dib_mask],0800h' in dib and ' PH8C:' in dib,'S225: the 8-bit line fill by REP STOSD behind 0x800')
check('test word ptr [vx_dib_mask],1000h' in dib and ' X32L:' in dib and ' X16L:' in dib,'S226: vk_expand\'s 2x loops behind 0x1000')
check('cd_clast = kx == 1 ?' in dib and 'if(dw >= sw && dh >= sh) {const WORD qx = dw / sw, qy = dh / sh;' in dib,'S227: one divide for the last column, none on an axis of 1; StretchDIBits one DIV an axis')
check(pm.count('if(vx_dib_mask & VXL_S228) {')==3 and pm.count('mov esi,dword ptr [request]')==3 and vm.count('p=vx_far16(p);} /* .900H (S228)')==3 and 'static DWORD vx_far16(DWORD p)' in vm,
      'S228: the three submissions pass selector:offset (ECX bit 31); the VxD maps it')
check('vx_rev8[(BYTE)~b->dp32BrushMono[yy*4]]' in dib and 'if(!more && p != fg)' in dib and 'const DWORD cb = dm->bkColor & 0xFFUL, cf = dm->TextColor & 0xFFUL;' in dib,'S229: the bit-reversal table, the three-colour stop, the hoisted colours')
check('static void vk_run_w(void)' in dib and 'if(vk_kind >= 12) {vk_run_w(); vk_kind = k0; return;}' in dib and all((' W%sR:'%k) in dib for k in (1,2,3,5,6,7)) and 'mov ecx,dword ptr [vk_x1]' in dib,'S230: kinds 12-17 in vk_run_w (rows looped there, two-pixel loops, the 565 packs interleaved, vk_x1 in ECX)')
check('_fmemset(vk_rle_row + x, (BYTE)b1, b0);' in dib and '_fmemcpy(vk_rle_row + x, s + (WORD)i, b1);' in dib,'S231: RLE runs by string fills and moves, RLE4 two pixels a step')
rg=R('src','vx_reg_test.c');ga=R('src','vx_gdiab_test.c')
check('VXREG v4.50' in rg and all(('{"S%d",0xDB%06XUL,1,'%(n,b)) in rg for n,b in ((225,0x800),(226,0x1000),(227,0x2000),(228,0x4000),(229,0x8000),(230,0x10000),(231,0x20000))) and 'ab[k].code&0xFFFFFFUL' in rg,'VXREG v4.50: AB S225 - S231 (24-bit DRV mask)')
check('VXGDIAB v1.1' in ga and '#define NIT 13' in ga and '{"S231",1,0x20000UL}' in ga,'VXGDIAB v1.1: S225 - S231 pictured and timed')
check("tests/gdi_kernels_900h.py" in R('tests','run.py') and "if n&0x80000000:" in R('verification','frontend.py'),'the suite runs the DRV kernels; the front-end mock maps selector:offset')
# T900G's verdicts (the owner, 2026-12-07; VXGDIAB and ABEACH on the Eden VX855)
sp=R('src','vx_spd880.h');srcs=''.join(R('src',f) for f in os.listdir(os.path.join(root,'src')) if f.endswith(('.c','.h','.inc')))
check(('#define SPD6_ALL 0UL' in sp or '#define SPD6_ALL SPD6_CKA' in sp) and not any(('SPD6_'+k) in srcs for k in ('S163','S164','S165','S194','S201','S205')),'T900G: S163, S164, S165, S194, S201 hard-coded, S205 deleted: no switch left, the sixth word empty')
check('VXL_S16' not in dib and 'else vk_kind = k0 == VK_24_32 ? 9 :' in dib and '\n K1:\n' not in dib and '\n K6:\n' not in dib and ' K6T:' in dib,'T900G: S160 - S162 hard-coded; S161\'s old kernels K1, K2, K6 gone (K6T kept: K6N\'s tail)')
asm=R('src','vx_tnl_sse.asm');ta=R('tools','tnl_asm.py')
check('_tnq_cull4_b' not in asm and 'tnk_light2' not in asm and "text=text.replace(name+'2:',name+':',1)" in ta and not re.search(r'TNQ_B\b',R('src','vx_d3d_tnl_soa.inc')),'T900G: the S201 builds under the kernels\' own names, the S205 builds and TNQ_B gone')
check('#ifdef VX_ALPHA_REF' in R('src','vx_alpha.h') and 'vx_alpha_pixel(' not in nc(R('src','vx_ddraw.c')) and '#define VX_ALPHA_REF' in R('tests','alpha2_check.c'),'T900G: S194 hard-coded (the one-lane form only the test\'s reference)')
rg=R('src','vx_reg_test.c');ga=R('src','vx_gdiab_test.c')
check(not any(('{"%s",'%k) in rg for k in ('S160','S161','S162','S163','S164','S165','S194','S201','S205')) and '#define IT0 6' in ga,'T900G: VXREG\'s and VXGDIAB\'s rows of the decided items gone')
check('assert w0==0,hex(w0)' in R('verification','d3d_callbacks.py') and "getattr(self,'spd888',0)" in R('verification','directdraw.py'),'T900G: the sixth word 0 at boot in the mock and the assert')
dt=R('src','vx_depth_test.c')
check('VXDEPTH v1.4' in dt and 'static void second_refused(DWORD bpp)' in dt and 'probe(v,3,8,o)' in dt and 'if(pr_take(8)) pr_arm |= 1;' in vs if (vs:=R('src','vxd_vesa.c')) else False,'VXDEPTH v1.4: R10-441 by the arm\'s bit 3 (the second set refused)')
check('GetDeviceGammaRamp(g,ramp)' in dt and 'const BOOL want=b>8;' in dt,'VXDEPTH v1.4: R10-442, the gamma ramp TRUE above 8 bits, FALSE at 8')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
