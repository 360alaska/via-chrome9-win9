#!/usr/bin/env python3
"""test_900g.py (.900G): the changes since .900CC, read from the sources.
R10-431 (CRITIQUE_900CC): the scaled low-resolution modes' two scan-out buffers are reserved only while such a mode is up, sized for it
(two buffers of the shown mode at its depth), below the boot's reserved top, and given back at the next other set: DirectDraw's heap is
.900C's in every other mode. A mode is listed only when its own buffers fit with 8 MB left. VXLOWRES v1.5 prints DirectDraw's free video
memory before, in and after the scaled modes.
T900B's verdicts again (first built in .900D, rolled back with the .900C restart): S168 +12.9 to 13.8% on software T&L everywhere,
hard-coded on; S185, S187, S188, S190, S193 hard-coded on (noise, never a loss, less work; S190: the _b kernels only); S169 deleted. The
sixth word at boot 0x61003800 (S163, S164, S165, S194, S201, S205 still live). VXREG v4.49, VXD3DMON v11.18.
python3 tests/test_900g.py     (exit 1 on a difference)"""
import re,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900H=['version: build 900, letter G', 'the sixth word: S163, S164', 'the sixth word at boot 0x61003800'] # .900H (CRITIQUE_R18A: the DRV mask a DWORD with S225 - S231; R10-441: the second set's kept mode is success): test_900h.py
def _ver900h():b=open(os.path.join(root,'build.py'),encoding='latin-1').read();return int(re.search(r"DRV_VER_LETTER=(\d+)",b).group(1))
def check(ok,name):
 if any(name.startswith(x) for x in ['QUICK: VXLOWRES v1.5']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=10:
  print('gone  '+name+' (.900J: see test_900j.py)');return
 if any(name.startswith(x) for x in _SUP900H) and _ver900h()>=8:
  print('gone  '+name+' (.900H: see test_900h.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
bp=R('build.py')
check(bp.count("'-DDRV_VER_LETTER=7','-DDRV_VER_SUB=0'")==bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: build 900, letter G (7) everywhere the build is given')
vs=R('src','vxd_vesa.c');vm=R('src','vxd_main.c')
check('vx_lowres_base = fbhda->overlays_size;' in vm and 'vx_lowres_pres_off' not in vm,'R10-431: no present block at boot; the reserved top kept as the base')
check('hda->overlays_size = hda->vram_size_virt - at; vx_lowres_pres_off = at; vx_lowres_pres_size = 2 * one;' in vs and 'hda->overlays_size = vx_lowres_base; /* .900G (R10-431)' in vs,
      'R10-431: the buffers reserved at a scaled set, sized for it, given back at every other set')
check('hda->vram_size_virt < vx_lowres_base + 2 * one + 0x00800000UL' in vs and 'if(at + 2 * one > VX_FB_LIMIT) return 0;' in vs,'R10-431: 8 MB left and inside the engines\' reach')
check("if(vesa_modes[i].lowres && lr_place(lr_one(i, 0)))" in vs,'R10-431: VX_probe 8 lists a mode only when its own buffers fit')
check("assert (512,384,16) in got and (320,240,32) in got and (400,300,32) in got and (512,384,32) not in got" in R('verification','directdraw.py'),'R10-431: the mode-table check of the per-mode fit')
lt=R('src','vx_lowres_test.c')
check('VXLOWRES v1.5 (driver .900G)' in lt and 'static DWORD vfree(LPDIRECTDRAW7 dd,DWORD *total)' in lt and 'FAIL (not given back)' in lt and 'RDW_UPDATENOW' in lt,'VXLOWRES v1.5: the free video memory before, in and after; v1.4\'s black window kept')
check('4l. VXLOWRES v1.5' in R('tools','pkg','make_quick.py'),'QUICK: VXLOWRES v1.5')
sp=R('src','vx_spd880.h')
check('#define SPD6_ALL (SPD6_S163|SPD6_S164|SPD6_S165|SPD6_S194|SPD6_S201|SPD6_S205)' in sp,'the sixth word: S163, S164, S165, S194, S201, S205 left live')
srcs=''.join(R('src',f) for f in os.listdir(os.path.join(root,'src')) if f.endswith(('.c','.h','.inc')))
for k in ('S168','S169','S185','S187','S188','S190','S193'):
 check(('SPD6_'+k) not in srcs,k+': no switch left in the sources')
check('tn_lkey' not in srcs and 'TN_RING' not in srcs,'S169 deleted: no ring of set-ups, no lights in the key')
asm=R('src','vx_tnl_sse.asm');ta=R('tools','tnl_asm.py')
check(not re.search(r'public _tn[kq]_\w+_a\n',asm) and 'tnk_splight_b' in R('src','vx_kbench.c'),'S190: only the _b kernels in the .asm; VXKBENCH times the _b build')
so=R('src','vx_d3d_tnl_soa.inc')
check('SPD6_ON' not in so or all(('SPD6_'+k) not in so for k in ('S190','S193')),'S190, S193: the soa file calls the decided paths unconditionally')
check('0x61003800' in R('verification','directdraw.py') and 'assert w0==0x61003800' in R('verification','d3d_callbacks.py'),'the sixth word at boot 0x61003800 in the mock and the assert')
rg=R('src','vx_reg_test.c')
check('VXREG v4.49' in rg and not any(('{"%s",'%k) in rg for k in ('S168','S169','S185','S187','S188','S190','S193')),'VXREG v4.49: the seven AB rows gone')
mo=R('src','vx_d3d_mon.c')
check('VXD3DMON v11.18%s' in mo and 'S169 lights switched' not in mo,'VXD3DMON v11.18: the S169 line gone')
dh=R('tests','dx8_host.c');rp=R('tests','run.py')
check('S168OFF' not in dh and 'S168OFF' not in rp and 'tnl_s169_cases' not in rp and not os.path.exists(os.path.join(root,'tests','tnl_s169_cases.py')),'dx8_host / run.py: the S168 off run and the S169 test gone')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
