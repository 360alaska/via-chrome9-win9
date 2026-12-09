#!/usr/bin/env python3
"""test_887.py (.887): five more live switches for the overnight A/B: S118 (Blt tables only while profiling), S119 (crtc_set's second IGA2
look skipped), S120-S122 (S108's three packet kernels split from tnq_cull3), and SPDEND (the group switch again at the end of the night).
  python3 tests/test_887.py     (exit 1 on a difference)"""
import ctypes as C,os,re,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_FOLDED=('version:','VXREG v4.31') # .888: the number moved on; the sixth word's rows joined (test_888.py)
_T887=re.compile(r'(switches|S(9[1-9]|1[01][0-9]|12[0-2])\b|S120-S122|S108|SPD885|VXREG v4\.(29|30|31))') # .888: T887's verdicts hard-coded (the fifth word gone; test_888.py)
def check(ok,name):
 global fails
 if not ok and _T887.match(name):print('gone  '+name+' (.888: T887\'s verdicts hard-coded; see test_888.py)');return
 if not ok and name.startswith(_FOLDED):print('gone  '+name+' (.888: see test_888.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
bp=open(os.path.join(root,'build.py')).read();sp=S('vx_spd880.h');dd=S('vx_ddraw.c');fl=S('vx855_flip.c');tnl=S('vx_d3d_tnl.inc');reg=S('vx_reg_test.c')
check("DRV_VER_BUILD=887" in bp and "DRV_VER_BUILD=886" not in bp and all('10.887.0.0' in open(os.path.join(root,'driver',f),encoding='latin-1').read() for f in os.listdir(os.path.join(root,'driver')) if f.upper().endswith('.INF')) and '10.887.0.0' in S('vx85598.inf','src/res'),'version: build 887 in build.py, the INF source and every INF')
ITEMS=(91,92,93,94,95,96,97,98,99,100,101,104,105,106,107,108,109,110,111,112,114,115,116,117,118,119,120,121,122);bits=0
for k in ITEMS:bits|=1<<(k-91)
lib=C.CDLL(os.path.join(here,'core.so'))
def _u32(n):
 try:return C.c_uint32.in_dll(lib,n).value
 except ValueError:return None # .888: the fifth word gone
check(all(re.search(r'#define SPD5_S%d\s+SPD5_BIT\(%d\)'%(k,k),sp) for k in ITEMS) and _u32('vx_d3d_spd885')==bits and _u32('vx3dn_spd885')==bits,'switches: 29 items in the fifth word, all on at boot in the core and the VxD (%X)'%bits)
check(all('{"S%d",0x%XUL,1,'%(k,0x4C00000+((k-91)<<4)) in reg for k in ITEMS) and '{"SPDEND",0x4CF0000UL,1,' in reg and 'VXREG v4.31 AB' in reg,'VXREG v4.31: a row for each item, SPD885 and SPDEND')
check('if(!SPD5_ON(SPD5_S118)||vx_d3d_ftprof){bk_note(p,dt);bs_note(p,dt,rc,(const DWORD*)&t);}' in dd,'S118: the Blt tables only while a monitor profiles')
check(fl.count('iga2_fresh=iga2_seen&&(vx3dn_spd885&SPD5_S119)!=0;')==2 and fl.count('if(!apply(off)) {iga2_fresh=0; return VXF_FAILED;} iga2_fresh=0;')==2 and 'if(iga2_fresh) iga2_fresh=0; else iga2_look();' in fl,'S119: the flag set only around flip_to\'s two applies and cleared on every way out')
check('SPD5_ON(SPD5_S122)?tnq_packv3(' in tnl and 'SPD5_ON(SPD5_S121)?tnq_packs3(' in tnl and 'if(SPD5_ON(SPD5_S120))tnq_ixmap3(' in tnl and 'if(SPD5_ON(SPD5_S108))tnq_cull3(tnkp);' in tnl,'S120-S122: S108\'s kernels each on a switch of its own')
print('test_887: %d failure(s)'%fails);sys.exit(1 if fails else 0)
