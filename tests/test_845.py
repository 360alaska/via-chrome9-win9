#!/usr/bin/env python3
"""test_845.py (.845, REVIEW_844F step 1): the kept T&L set-ups belong to the switches and the program they were built under.
 - A lit scene drawn with the range path and tnq_lit off (RANGE 0), then the same scene with both on (RANGE 3): the second draw builds
   its set-up in full (it took the first's before .845) and its packets are those of a run made at RANGE 3 from the start.
 - The same scene drawn for owner 1, then for owner 2 (another program's context at the same address): owner 2 builds its own.
 - The same scene twice for one owner and one setting: the set-up is kept (no full build), as before.
  python3 tests/test_845.py [core.so]     (exit 1 on a difference)"""
import sys,os,ctypes as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'test_844.py')).read()
src=src[:src.index('bad=0\n')] # (test_844's scene and packets helpers)
g={'__name__':'t845','__file__':os.path.join(os.path.dirname(os.path.abspath(__file__)),'test_844.py')};exec(compile(src,'test_844.py','exec'),g)
T=g['T'];lib=g['lib'];U=g['U']
setup=(U*3).in_dll(lib,'vx_d3d_tn_setup');own=U.in_dll(lib,'vx_d3d_tn_owner');keyx=U.in_dll(lib,'vx_d3d_tn_keyx')
rng=U.in_dll(lib,'vx_d3d_tn_range_on');ql=U.in_dll(lib,'vx_d3d_tn_qlit_on')
def run(r,q,o,ctx=None):
 rng.value=r;ql.value=q;own.value=o
 U.in_dll(lib,'vx_d3d_tnl').value=1;
 for n in ('vx_d3d_prepack','vx_d3d_ixpass','vx_d3d_indexed'):U.in_dll(lib,n).value=1
 t,cmds,vb=g['scene'](24,1,1,1)
 if ctx is not None:t.context=ctx # (the same context record: a second program's context made at the same address)
 f0=setup[0];t.calls.clear();rc=t.run_dp2(cmds,vb,stride=36,fvf=0x152)
 def used(p):d=T.Packet();lib.vx_d3d_packet_copy(C.byref(d),C.byref(p));return bytes(d) # .892 (R10-353: always batched): as ring 0 reads it
 return rc,[used(p) for p in t.calls],setup[0]-f0,t.context
bad=0
# a reference: RANGE 3 from a fresh context
ref=run(1,1,1)
# RANGE 0 then RANGE 3 on the same context record (a program after the switch was changed)
a=run(0,0,1);k0=keyx.value;b=run(1,1,1,a[3])
ok=b[2]>=1 and keyx.value>k0 and b[1]==ref[1]
print(('ok  ' if ok else 'FAIL'),'RANGE 0 -> 3: the next draw built its set-up in full (%d builds, %d refused for their switches); its packets %s a RANGE 3 run\'s'%(b[2],keyx.value-k0,'are' if b[1]==ref[1] else 'are NOT'))
bad+=not ok
# owner 1 then owner 2 on the same context record
c=run(1,1,1);k0=keyx.value;d=run(1,1,2,c[3])
ok=d[2]>=1 and keyx.value>k0 and d[1]==ref[1]
print(('ok  ' if ok else 'FAIL'),'another program at the same context address: its own set-up (%d builds, %d refused for their program)'%(d[2],keyx.value-k0))
bad+=not ok
# the same owner and setting again: kept
e=run(1,1,3);f=run(1,1,3,e[3])
ok=f[1]==ref[1] and f[2]<=e[2]
print(('ok  ' if ok else 'FAIL'),'the same program and setting again: %d full builds (first %d): the set-up kept as before'%(f[2],e[2]))
bad+=not ok
# .846 (REVIEW_845C 2g): the second kept set-up across a switch: lit, then unlit (the lit set-up put aside), the switch changed, then
# lit again: the set-up put aside is not taken back (it was built under the other setting)
why3=(U*24).in_dll(lib,'vx_d3d_tn_why3')
def two(r0,q0,r1,q1):
 rng.value=r0;ql.value=q0;own.value=5
 U.in_dll(lib,'vx_d3d_tnl').value=1;
 for n in ('vx_d3d_prepack','vx_d3d_ixpass','vx_d3d_indexed'):U.in_dll(lib,n).value=1
 t,cmds,vb=g['scene'](24,1,1,1)
 i=cmds.index(T.rs((137,1),(139,0xff404040),(145,1),(147,0),(148,0),(28,0),(22,1)))
 draws=cmds[i+len(T.rs((137,1),(139,0xff404040),(145,1),(147,0),(148,0),(28,0),(22,1))):]
 t.run_dp2(cmds+T.rs((137,0))+draws,vb,stride=36,fvf=0x152) # lit, then unlit: the lit set-up put aside
 rng.value=r1;ql.value=q1;k0=keyx.value;a0=why3[21]
 t.calls.clear();t.run_dp2(T.rs((137,1))+draws,vb,stride=36,fvf=0x152) # lit again
 return keyx.value-k0,why3[21]-a0
kx,tk=two(1,1,0,0)
ok=kx>=1 and tk==0
print(('ok  ' if ok else 'FAIL'),'the second kept set-up across RANGE 3 -> 0: taken back %d times (want 0), refused for its switches %d'%(tk,kx))
bad+=not ok
kx,tk=two(1,1,1,1)
ok=tk>=1
print(('ok  ' if ok else 'FAIL'),'the second kept set-up with the setting unchanged: taken back %d times (want at least 1)'%tk)
bad+=not ok
print('PASS' if not bad else 'FAILED: %d'%bad)
sys.exit(1 if bad else 0)
