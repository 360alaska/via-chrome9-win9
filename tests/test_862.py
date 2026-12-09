#!/usr/bin/env python3
"""test_862.py (.862, REVIEW_860F 67s and 67t):
 67s  vx_vs_emit writes a non-finite oT as 0 (the rest kept); the line clipper refuses a subnormal w; D3DCOLOR's table is k / 255;
 67t  SUBMITN's (cb + 4480) >> 15 is cb / 32756 (.875; 32628 before) for every whole batch (1..32) and fails the multiply test otherwise;
      the wide form's burst table is DIV3(576 / nw) * 3; s % 3 for s < 4; vv_limit's form without the divide.
  python3 tests/test_862.py     (exit 1 on a difference)"""
import os,subprocess,sys
here=os.path.dirname(os.path.abspath(__file__));src=os.path.join(here,'..','src')
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
exe='/tmp/vs862_host'
r=subprocess.run(['gcc','-std=c99','-O1','-I'+src,os.path.join(here,'vs862.c'),'-lm','-o',exe],capture_output=True,text=True)
check(r.returncode==0,'67s harness builds')
if r.returncode==0:
 o=subprocess.run([exe],capture_output=True,text=True)
 check(o.returncode==0,'67s oT, w and colour table ('+o.stdout.strip()+')')
S=32864 # .877 (four units); .875 32756 (96 shader words)
ok=all(((S*n+4480)>>15)==n for n in range(1,33))
ok&=all((((cb+4480)>>15)*S==cb)==(cb%S==0 and 1<=cb//S<=32) for cb in range(1,S*33+5,7) if ((cb+4480)>>15)<=32 and ((cb+4480)>>15)>=1)
check(ok,'67t SUBMITN shift')
tab=[0]+[(576//nw)//3*3 for nw in range(1,23)]
txt=open(os.path.join(src,'vx_native3d_hw.c')).read()
check('static const uint16_t wide_mx[23]={'+','.join(map(str,tab))+'}' in txt,'67t wide_mx table')
check(all((s%3)==(s if s<3 else 0) for s in range(4)),'67t s % 3')
ok=True
for vc in range(1,300):
 for st in range(4,80,3):
  for sz in range(4,st+1,5):
   if ((vc*st-sz)//st+1)!=vc:ok=False
check(ok,'67t vv_limit without the divide')
print('test_862: %d failure(s)'%fails);sys.exit(1 if fails else 0)
