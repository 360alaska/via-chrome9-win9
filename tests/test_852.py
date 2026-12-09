#!/usr/bin/env python3
"""test_852.py (.852): the core changes of REVIEW_850C and 849I, against the core built for the host.
 36j: state blocks from a pool shared by the contexts: twenty blocks in one context (eight was the limit), each applied gives its own
      value; a context made again at the same address owns none of the old ones (their slots free); the pool full answers UNSUPPORTED.
 35k: a block captured and applied by its masks' set bits gives the captured state (CORESPD, hard-coded in .854).
 35c: FOGEND and FOGDENSITY start at 1.0.
  python3 tests/test_852.py [core.so]     (exit 1 on a difference)"""
import sys,os,struct,ctypes as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import test_core as T
if len(sys.argv)>1:T.lib=C.CDLL(os.path.abspath(sys.argv[1]))
lib=T.lib;U=T.U;cmd=T.cmd;rs=T.rs;pack=T.pack
class B(T.Contract):
 def runTest(self):pass
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def blocks(n):
 t=B();t.setUp();res=[]
 for h in range(1,n+1):res.append(t.run_dp2(cmd(39,1,pack(0,h,0))+rs((22,1+h%3),(9,h&1))+cmd(39,1,pack(1,h,0)))[0])
 got=[]
 for h in range(1,n+1):
  t.run_dp2(rs((22,3),(9,2))+cmd(39,1,pack(3,h,0)));got.append((t.context.state.rs[22],t.context.state.rs[9]))
 return t,res,got
t,res,got=blocks(20)
check(all(r==0 for r in res) and got==[(1+h%3,h&1) for h in range(1,21)],'36j: twenty state blocks in one context, each applied gives its own values (eight was the limit: the ninth BeginStateBlock was UNSUPPORTED)')
# capture (op 4) then apply (.854: the mask walk only, CORESPD hard-coded)
t2,_,_=blocks(3);t2.run_dp2(rs((22,2),(9,0))+cmd(39,1,pack(4,2,0))+rs((22,3),(9,1))+cmd(39,1,pack(3,2,0)))
check((t2.context.state.rs[22],t2.context.state.rs[9])==(2,0),'35k: a block captured and applied gives the captured values')
# a context made again at the same address: its old blocks are free, so the whole pool can be taken again
t3=B();t3.setUp();n=0
while n<200:
 r=t3.run_dp2(cmd(39,1,pack(0,1000+n,0))+cmd(39,1,pack(1,1000+n,0)))[0]
 if r:break
 n+=1
full=n
lib.vx_d3d_init(C.byref(t3.context),C.byref(t3.target),None,7)
m=0
while m<200:
 r=t3.run_dp2(cmd(39,1,pack(0,3000+m,0))+cmd(39,1,pack(1,3000+m,0)))[0]
 if r:break
 m+=1
check(full>=100 and m>=full,'36j: the pool fills (%d blocks, then UNSUPPORTED); the same context made again takes as many again (%d): the old ones were freed'%(full,m))
t4=B();t4.setUp()
check(t4.context.state.rs[37]==0x3F800000 and t4.context.state.rs[38]==0x3F800000,'35c: FOGEND and FOGDENSITY start at 1.0')
print('.852 core checks: %d wrong'%fails)
sys.exit(1 if fails else 0)
