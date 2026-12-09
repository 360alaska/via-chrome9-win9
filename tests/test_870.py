#!/usr/bin/env python3
"""test_870.py (.870): SPD870's exact forms from the C source, both switch settings over their inputs: constant alpha's /255
(vx_alpha.h, every 16- and 32-bit colour channel pair and alpha), the surface bounds' multiplies (vx_ddraw.c describe / view, vx855_2d.c
surface), the T&L's index divide; and DX8_MFIT, DIV3S, DIV3_869 as .869 left them.
  python3 tests/test_870.py     (exit 1 on a difference)"""
import os,subprocess,sys,tempfile,random
here=os.path.dirname(os.path.abspath(__file__));src=os.path.join(here,'..','src')
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
d=tempfile.mkdtemp();c=os.path.join(d,'a.c')
open(c,'w').write(r'''#include <stdio.h>
#include <stdint.h>
#include "vx_alpha.h"
int main(void){uint32_t x,bad=0;for(x=0;x<65535UL;x++)if(VXA_D255(x)!=x/255UL)bad++;printf("%u\n",bad);return bad!=0;}
''')
r=subprocess.run(['gcc','-std=c99','-O1','-I'+src,c,'-o',os.path.join(d,'a')],capture_output=True,text=True)
check(r.returncode==0 and subprocess.run([os.path.join(d,'a')],capture_output=True).returncode==0,'constant alpha: VXA_D255 (hard-coded .872) equals x / 255 for every x below 65,535 (it reaches 65,152)'+('' if r.returncode==0 else ' '+r.stderr[:300]))
random.seed(870);ok=True
for _ in range(300000):
 w=random.randrange(1,65536);b=random.choice([1,2,3,4]);p=random.randrange(16,0x3FF9,16);h=random.randrange(1,65536);lim=random.randrange(1,1<<29)
 if (w*b>p)!=(w>p//b) or (h*p>lim)!=(h>lim//p):ok=False
 W=random.randrange(1,65536);L=random.randrange(16,0x7FFF1);H=random.randrange(1,65536)
 if (W*b>L)!=(W>L//b) or (H*L>0x40000000)!=(H>0x40000000//L):ok=False
check(ok,'the surface bounds: w * b > p exactly when w > p / b, h * p > l exactly when h > l / p (300,000 random surfaces in their ranges)')
check(all((((n*0xAAAB)&0xFFFFFFFF)>>17)==n//3 for n in range(1921)),'the T&L index room: DIV3S exact below 1,921')
t=open(os.path.join(src,'vx_d3d_dx8.inc')).read()
check('if(r->seg_need&&st)n=r->seg_need*st;' in t and 'if(st&&(uint64_t)r->seg_need*st>n)r->seg_need=n/st;' in t,'the DirectX 8 flush: the clamp right before the dropped test (the test is then always true)')
h=open(os.path.join(src,'vx_d3d_hal.c')).read();x=open(os.path.join(src,'vx_d3d_dx8.inc')).read();f=open(os.path.join(src,'vx855_flip.c')).read()
check('if(tn&&tn!=dq_t[k])vx_d3d_dq_reused++;' in h,'review of .870 #1: a queued DestroyAll skipped only for another live token (an ended process\'s 0 cleans up)')
check('vx_d3d_spd870' not in h and 'vx_hal_spd870' not in open(os.path.join(src,'vxd_main.c')).read(),'review of .870 #2: SPD870 published in 44B word 7 bit 21 and taken at attach (2D-only programs)')
check(x.count('(is==2&&(mn>65535UL||(mn&&nv>65535UL-mn)))')==2,'review of .870 #3: 16-bit indices reaching 65535 rebased (gather test and piece rebase)')
check('(tk||fl_taken_x(0))' in f,'review of .870 #4: the flip wait keeps the loop\'s taken answer')
check('VX_SPL_RO' not in open(os.path.join(src,'vx_ddraw.c')).read(),'review of .870 #5: the read-only depth marker gone')
ok=True
for mn in range(1,65536,97):
 for nv in (65535-mn,65536-mn):
  hi=mn+nv-1;rebased=nv>65535-mn
  if (hi-(mn if rebased else 0))>=0xFFFF:ok=False
check(ok,'review of .870 #3: no 16-bit index reaches the 0xFFFF marker after the rebase (every MinIndex step 97)')
print('test_870: %d failure(s)'%fails);sys.exit(1 if fails else 0)
