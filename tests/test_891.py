#!/usr/bin/env python3
"""test_891.py (.891): CRITIQUE_R15E_890 (R10-321, S145) and CRITIQUE_890 (S144). Behaviour where the host runs it: S145's on / off
comparison in tests/tnl_light_cases.py (24 scenes, with and without fog), S144's epoch in verification/d3d_callbacks.py (the recorded-back
states with it on); R10-321 by VXGL v6.6's scene against the ICD's software path on the board, and by source here.
python3 tests/test_891.py     (exit 1 on a difference)"""
import re,os,sys,ctypes as C
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
def _check0(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
_SUP893=['the sixth word: S144, S145 added', 'VXREG v4.35: AB rows S144, S145'] # .893: decided after T890 (VX855) or the word / VXREG / build moved on: checked by test_893.py from .893 on
_SUP896=['S145: both spec_on tests', 'S145: tests/tnl_light_cases.py compares', 'S144: Lock, Unlock', "S144: the HAL's seven", 'S144: the callback harness'] # .896 (T893 on both VX855 units and the VX900: S123-S153 fixed on or deleted; the build, the word, VXREG and VXPAL8 moved on): test_896.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP896) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=896:
  print('gone  '+name+' (.896: see test_896.py)');return
 if any(name.startswith(x) for x in _SUP893) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=893:
  print('gone  '+name+' (.893: see test_893.py)');return
 _check0(ok,name)
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
bp=open(os.path.join(root,'build.py')).read();sp=S('vx_spd880.h');tnl=S('vx_d3d_tnl.inc');tex=S('vxgl_tex.c','gl');dd=S('vx_ddraw.c');hal=S('vx_d3d_hal.c');x8=S('vx_d3d_dx8.inc');reg=S('vx_reg_test.c')
_B=int(re.search(r'DRV_VER_BUILD=(\d+)',bp).group(1))
if _B==891:check("DRV_VER_BUILD=891" in bp and "DRV_VER_BUILD=890" not in bp and '10.891.0.0' in S('vx85598.inf','src/res'),'version: build 891 in build.py and the INF source')
else:print('gone  version: build 891 in build.py and the INF source (.%d: see test_%d.py)'%(_B,_B))
lib=C.CDLL(os.path.join(here,'core.so'))
want=0x1F93B7|(1<<21)|(1<<22)
check(want==0x7F93B7 and C.c_uint32.in_dll(lib,'vx_d3d_spd888').value&want==want and C.c_uint32.in_dll(lib,'vx3dn_spd888').value&want==want and ('SPD_FITS(145,123,s145)' in sp)
      and '#define SPD6_S144 SPD6_BIT(144)' in sp and '#define SPD6_S145 SPD6_BIT(145)' in sp,'the sixth word: S144, S145 added, every item on at boot (0x7F93B7)')
check('{"S144",0x4D00150UL,1,' in reg and '{"S145",0x4D00160UL,1,' in reg and re.search(r'VXREG v4\.(3[5-9]|[4-9]\d) AB',reg) and re.search(r"getattr\(self,'spd888',0x[0-9A-F]*7F93B7\)",S('directdraw.py','verification')),'VXREG v4.35: AB rows S144, S145; the emulated VxD answers the new word')
# R10-321
check((' if(c->fp_ati){first=0;lastl=0;pl->mm=0;}' in tex or ' if(c->fp_ati){first=0;lastl=0;pl->mm=2;}' in tex) and # .898 (S02 #2): an ATI shader's textures planned MAG (2)
      ' else if(!mip){first=0;lastl=0;}' in tex and 'if(!mip||c->fp_ati){first=0;lastl=0;pl->mm=0;}' not in tex
      and 'else if(pl.mm==1)tss[stage][16]=tss[stage][17];' in tex,'R10-321: a texture without mipmaps keeps lod_plan\'s minify / magnify decision (only an ATI shader clears it)')
gs=S('vx_gl_scenes.h');gt=S('vx_gl_test.c')
check('static void s_lodnomip(void)' in gs and '{"LOD clamps on a texture without mipmaps (.891, R10-321)",s_lodnomip},' in gs and gs.index('s_lodnomip},')<gs.index('{"speed: lit sphere')
      and 'GL_TEXTURE_MIN_LOD,0.5f' in gs and 'GL_TEXTURE_MAX_LOD,-0.5f' in gs and 'VXGL v6.6 (driver .891' in gt,'R10-321: VXGL v6.6\'s scene (MIN_LOD 0.5 with MIN NEAREST / MAG LINEAR magnified; MAX_LOD -0.5 with MIN LINEAR / MAG NEAREST minified), judged against the ICD\'s software path')
# S145
check(tnl.count('(ssrc&&(!SPD6_ON(SPD6_S145)||tn_lspec_any(t,s)))')==1 and tnl.count('(s->ssrc&&(!SPD6_ON(SPD6_S145)||tn_lspec_any(t,s)))')==1,'S145: both spec_on tests (the set-up and tn_mat_again) under the live switch')
lc=open(os.path.join(here,'tnl_light_cases.py')).read()
check("S145: vertices the same with the switch on and off" in lc and 'sw.value=w0|(1<<22)' in lc,'S145: tests/tnl_light_cases.py compares the switch on and off (the suite runs it)')
# S144
check('volatile uint32_t vx_d3d_rs_epoch;' in S('vx_d3d_core.c') and not re.search(r'vx_d3d_tpl_epoch\s*(\+\+|;)',S('vx_d3d_core.c')+dd+hal+x8),'S144: the epoch renamed vx_d3d_rs_epoch')
check('#define RS_BUMP() (vx_d3d_rs_epoch++)' in dd and '#define TPL_BUMP() do{if(!SPD6_ON(SPD6_S144))vx_d3d_rs_epoch++;}while(0)' in dd
      and 'vx_dd_cbn++;RS_BUMP();r=VXBlit_o(p);RS_BUMP();' in dd and 'if(!eb)RS_BUMP();r=VXLock_o(p);if(!eb)RS_BUMP();else TPL_BUMP();' in dd and 'if(!eb)RS_BUMP();r=VXUnlock_o(p);if(!eb)RS_BUMP();else TPL_BUMP();' in dd
      and dd.count('TPL_BUMP();r=VX')==4 and 'TPL_BUMP();vx_dd_flips_n++;r=VXFlip_o(p);TPL_BUMP();' in dd and dd.count('TPL_BUMP(); /* .885 (S114); .891: off with S144 */')==4,'S144: Lock, Unlock (not of a vertex or index buffer) and Blt always bump; Create, Flip, DestroySurface, SetExclusive, ColorKey, the palette calls and a buffer\'s lock only with S144 off')
check(hal.count('RS_BUMP_S114();')==7 and 'vx_d3d_rs_epoch++; /* .885 (S114) */' not in hal and x8.count('r.tpl|=2;if(!SPD6_ON(SPD6_S144))vx_d3d_rs_epoch++;')==3,'S144: the HAL\'s seven S114 bumps and the DirectX 8 shader changes\' three only with S144 off')
cb=S('d3d_callbacks.py','verification')
check(".891 (S144): S114-only epoch bumps gone with S144 on" in cb,'S144: the callback harness checks the epoch with S144 on and off and the recorded-back states with it on')
en=S('enable.c')
a=en.index('UINT WINAPI __loadds ReEnable(');b=en.index('bReEnabling = 1;',a)
check('wBpp != wLastValidBpp' not in en[a:b] and 'return 0;' not in en[a:b] and en.count("lpInfo->dpDEVICEsize += sizeof( BITMAPINFOHEADER ) + 256 * 4;")==1
      and en.index("lpInfo->dpDEVICEsize += sizeof( BITMAPINFOHEADER ) + 256 * 4;")>en.index("lpInfo->dpDEVICEsize += sizeof( BITMAPINFOHEADER ) + 256 * 4;".replace('+= sizeof','+= sizeof'))-1
      and 'wDIBPdevSize = lpInfo->dpDEVICEsize;' in en and 'wScrX = wLastValidX;' in en[b:],'R10-322: ReEnable takes another colour depth again (R10-283a\'s refusal gone); the PDEVICE sized for the 8-bit palette at every depth; the restore on a failed Enable kept')
g=en[en.index('lpInfo->dpNumBrushes = -1;'):en.index("lpInfo->dpDEVICEsize += sizeof( BITMAPINFOHEADER ) + 256 * 4;")]
check('dpDEVICEsize' not in g,'R10-322: no depth-dependent size added before the one for every depth (the old 8 + 4 * 2^bpp and true-colour forms gone)')
mq=open(os.path.join(root,'tools','pkg','make_quick.py')).read()
check('VXDEPTH v1.0' in S('vx_depth_test.c') and "('VXDEPTH.EXE','vx_depth_test.c')" in bp and "if exist VXDEPTH.BAD echo ****** VXDEPTH: A COLOUR-DEPTH CHANGE WAS REFUSED" in mq,'R10-322: VXDEPTH v1.0 (every depth at the desktop\'s size and 640x480), QUICK prints a loud line when one is refused')
print('test_891: %d failure(s)'%fails);sys.exit(1 if fails else 0)
