#!/usr/bin/env python3
"""test_899.py (.899): T897 on all three boards (the VX900, the Nano and the Eden VX855). Fixed on: S146 (the DRV's StretchDIBits 1:1 and
DIB bounds without divides: +2.4% to +3.9% stretched, the pictures identical), S156 (the VxD's palette range streamed: -25% to -28% a
full-palette change), S155 and S157 (OpenGL, noise). Deleted: S158 (the fused kernel's per-light 1 / kc and once-a-vertex eye vector:
-1.4% to -2.4% on pitlane on all three; its entry carried more instructions and stack references): the plain entry is .896's bytes again.
The sixth word holds S159 alone (0x400); VXREG v4.43 without the DRV switch's code; VXSDIB deleted (no off path left); VXPAL8 v1.7 (the
DAC checked once); VXREV v1.4 (5b: a refused copy into the current context is right, as WGL forbids it; 5c: the allowed copy works).
python3 tests/test_899.py     (exit 1 on a difference)"""
import re,os,sys,subprocess,zipfile,glob
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900=['version: build 899', 'the sixth word: S159 alone', "the emulated VxD's word 0x400", 'VXREG v4.43', 'S146 fixed on: 1:1 and the DIB bounds'] # .900 (CRITIQUE_R17A_897: S160 - S165 live, the DRV's path mask again, VXREG v4.44): test_900.py
_SUP900A=['S158 deleted: the C, the generator', 'the kernel holds two entries', 'the emulator runs the two entries'] # .900A (T899: S159 deleted, one entry again): test_900a.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900A) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 if any(name.startswith(x) for x in _SUP900) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=900:
  print('gone  '+name+' (.900: see test_900.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=R('build.py')
check('DRV_VER_BUILD=899' in bp and 'DRV_VER_BUILD=898' not in bp and '10.899.0.0' in R('src','res','vx85598.inf'),'version: build 899 in build.py and the INF source')
sp=nc(R('src','vx_spd880.h'))
check('#define SPD6_ALL (SPD6_S159)' in sp and not re.search(r'SPD6_S15[5-8]',sp),'the sixth word: S159 alone (0x400), S155-S158 gone')
code=''
for d in ('src','gl'):
 for dp,_,fs in os.walk(os.path.join(root,d)):
  for f in fs:
   if f.endswith(('.c','.h','.inc')):code+=nc(open(os.path.join(dp,f),encoding='latin-1').read())
check(not re.search(r'SPD6_S15[5-8]\b|VXL_S146|cd_s146|kc_rcp|VXK_S158',code),'no code reads S146, S155-S158 any more')
check("getattr(self,'spd888',0x400)" in R('verification','directdraw.py') and 'assert w0==0x400' in R('verification','d3d_callbacks.py'),'the emulated VxD\'s word 0x400')
reg=R('src','vx_reg_test.c')
rows=re.findall(r'\{"(S\d+|SPD888|SPDEND)",0x',reg)
check('VXREG v4.43' in reg and rows==['SPD888','S159','SPDEND'] and '0xDB000000UL' not in nc(reg) and 'vx_hatch_diag.h' not in nc(reg),'VXREG v4.43: AB SPD888, S159, SPDEND; the DRV switch\'s code gone (%s)'%rows)
# S146
dib=R('src','dibcall.c');en=R('src','enable.c')
check(re.search(r'#define VXL_ALL\s+0x00FFU',dib) is not None and 'vx_dib_mask = 0x00FF;' in en and 'if(dw == sw && dh == sh) {kx = 1; ky = 1;}' in dib
      and 'if(cd_one) {cd_c0 = (DWORD)(vc_l - dx);' in dib and 'const DWORD nsrc = cd_nsrc;' in dib and 've_first = cd_vefirst;' in dib,'S146 fixed on: 1:1 and the DIB bounds without divides, zoom_row\'s values once a DIB; the path mask 0xFF')
check(not os.path.exists(os.path.join(root,'src','vx_sdib_test.c')) and 'VXSDIB' not in nc(bp).replace('# .899: VXSDIB gone','') and "if 'SDIB' in extra:" not in R('tools','pkg','make_quick.py'),'S146: VXSDIB deleted (no off path to compare)')
# S155, S157
st=R('gl','vxgl_state.c');gh=R('gl','vxgl.h');tx=R('gl','vxgl_tex.c');ss=R('gl','vxgl_ssepass.c')
check('if(c->tex_changed||st_differ(c,&old,&c->core.state)){' in st and 'if(c->core.state.viewport.left<0)c->core.state.viewport.left=0;' not in st and '#define VXGL_NST 4' in gh
      and 'x->old_from=0;}else if(' not in tx,'S155 fixed on: the dead clamps gone, the short compare, stages 0-3, old_from kept')
check('  else st->s3=st->base3;' in ss and 'for(v=0;v<n;v++){GLfloat f=st->den.f[v];if(!((f>1e-30F' not in ss,'S157 fixed on: the base colour copied, the attenuation test by SSE only')
# S156
vs=R('src','vxd_vesa.c')
m=re.search(r'BOOL FBHDA_palette_range\(.*?\n\}\n',vs,re.S)
check(m is not None and 'spd888' not in m.group(0) and 'while(count--) FBHDA_palette_set' not in m.group(0) and 'if(start >= 256 || !count || count > 256 - start) return FALSE;' in m.group(0),
      'S156 fixed on: the range streamed to the DAC is the only path')
pal=R('src','vx_pal8_test.c')
check('VXPAL8 v1.7' in pal and 's156(' not in pal and 'static int spd(' not in pal and 'DAC: %d entries differ from the system palette' in pal and 'VXPAL8 v1.7' in R('tools','pkg','make_quick.py'),
      'VXPAL8 v1.7: the DAC checked once, S156\'s runs gone')
# S158 deleted
k=R('gl','vxgl_fuse_k.inc');fu=R('gl','vxgl_fuse.c');ga=R('tools','gl_fuse_asm.py');asm=R('gl','vxgl_fuse_k.asm')
check('VXK_S158' not in nc(k) and "VARIANTS = [([], ENTRY, 'vxk_k'), (['-DVXK_S159'], ENTRY + '_s159', 'vxk_k159')]" in ga
      and '#define FUSE_FAST(f) (SPD6_ON(SPD6_S159)?vxgl_fuse_kernel_s159(f):vxgl_fuse_kernel(f))' in fu and 'r=SPD6_ON(SPD6_S159)?vxkt_run(f):vxkf_run(f);' in fu,
      'S158 deleted: the C, the generator\'s entries, the ICD\'s and the host\'s pick')
procs={m.group(1):m.group(2) for m in re.finditer(r'\n(_\w+) proc near\n(.*?)\n\1 endp',asm,re.S)}
check(sorted(procs)==['_vxgl_fuse_kernel','_vxgl_fuse_kernel_s159'],'the kernel holds two entries (%s)'%sorted(procs))
same=None
for z in sorted(glob.glob('/mnt/user-data/outputs/VIA_Chrome9_896_src.zip')):
 zz=zipfile.ZipFile(z);n=[x for x in zz.namelist() if x.endswith('gl/vxgl_fuse_k.asm')]
 if n:
  o={m.group(1):m.group(2) for m in re.finditer(r'\n(_\w+) proc near\n(.*?)\n\1 endp',zz.read(n[0]).decode(),re.S)}
  same=o.get('_vxgl_fuse_kernel')==procs.get('_vxgl_fuse_kernel')
if same is not None:check(same,'S158 deleted: the plain entry is .896\'s bytes again')
emu=R('tests','gl_fuse_emu.py')
check("for name, arg in (('_vxgl_fuse_kernel', ''), ('_vxgl_fuse_kernel_s159', '159')):" in emu and '_s158' not in emu,'the emulator runs the two entries')
r=subprocess.run([sys.executable,os.path.join(root,'tools','gl_fuse_asm.py'),'--check'],capture_output=True,text=True)
check(r.returncode==0,'gl/vxgl_fuse_k.asm is what clang makes of the C now')
# VXREV v1.4
rv=R('src','vx_rev_test.c')
check('VXREV v1.4' in rv and 'if(px[0]<0xF0||px[1]>0x0F||px[2]>0x0F)fails++;' in rv and 'if(!r||px[0]<0xF0' not in rv and '5c. wglCopyContext into a context current nowhere' in rv
      and 'if(!r||q[1]<0xF0||q[0]>0x0F||q[2]>0x0F)fails++;' in rv,'VXREV v1.4: 5b takes a refusal (WGL forbids a current destination), 5c checks the allowed copy')
print('%s: %d wrong'%('FAILED' if fails else 'PASSED',fails));sys.exit(1 if fails else 0)
