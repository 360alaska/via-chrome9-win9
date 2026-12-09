#!/usr/bin/env python3
"""test_844.py (.844, REVIEW_841L4 S1-S3): the speed items give the packets they replace, word for word.
 S1 (BLOCK) deleted in .847 with the block rejection.
 S2: the clip counts by plane (vx_d3d_tn_nf) add up: every triangle cut at the near or far plane is in the T&L's clipped count.
 S3: a SETRENDERTARGET to the bound target and depth surface between draws: the same packets as without it, no extra packet, counted
     in vx_d3d_rt_same[0]; one to another target and back takes the full path (counted in [1]).
  python3 tests/test_844.py [core.so]     (exit 1 on a difference)"""
import sys,os,struct,random,ctypes as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import test_core as T
if len(sys.argv)>1:T.lib=C.CDLL(os.path.abspath(sys.argv[1]))
lib=T.lib;U=T.U
class B(T.Contract):
 def runTest(self):pass
m4=lambda *m:struct.pack('<16f',*m);I=m4(1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1);zn,zf=1.0,200.0
P=m4(1.5,0,0,0,0,2,0,0,0,0,zf/(zf-zn),1,0,0,-zn*zf/(zf-zn),0)
def scene(N,lit,seed,wide):
 vb=b'';tris=[]
 for j in range(N+1):
  for i in range(N+1):vb+=struct.pack('<6fI2f',(i-N/2)*wide,0,j,0.3,1,0.1,0xff806040+(i*7+j*13&0x3f),i/N,j/N)
 for j in range(N):
  for i in range(N):a=j*(N+1)+i;tris+=[(a,a+N+1,a+1),(a+1,a+N+1,a+N+2)]
 t=B();t.setUp()
 light=T.cmd(34,2,struct.pack('<II',0,2)+struct.pack('<I',3)+struct.pack('<12f',1,1,1,1,0,0,0,0,.2,.2,.2,1)+struct.pack('<6f',0,0,0,.3,-1,.2)+struct.pack('<7f',1000,0,1,0,0,0,0)+struct.pack('<II',0,0))
 rnd=random.Random(seed);draws=b''
 for k in range(12):
  kind=k%3;x={0:rnd.uniform(-3,3),1:rnd.uniform(-20,20),2:rnd.uniform(-2,2)}[kind]
  y={0:rnd.uniform(-6,-3),1:rnd.uniform(-8,-3),2:rnd.uniform(-2,0)}[kind]
  z={0:rnd.uniform(20,60),1:rnd.uniform(5,40),2:rnd.uniform(-N+0.5,0.5)}[kind]
  draws+=T.cmd(36,1,struct.pack('<I',1)+m4(1,0,0,0,0,1,0,0,0,0,1,0,x,y,z,1))+t._itl(tris)
 draws+=T.cmd(36,1,struct.pack('<I',1)+m4(0.05/wide,0,0,0,0,1,0,0,0,0,1,0,0,-0.3,-2.37,1))+t._itl(tris) # (S2: a narrow grid from behind the eye forward, in front of it: across the near plane inside the view)
 cmds=T.cmd(28,1,struct.pack('<4I',0,0,64,64))+T.cmd(36,2,struct.pack('<I',2)+I+struct.pack('<I',3)+P)+T.cmd(33,1,struct.pack('<17f',1,1,1,1,.3,.3,.3,1,0,0,0,0,0,0,0,0,0))+light
 cmds+=T.rs((137,1 if lit else 0),(139,0xff404040),(145,1),(147,0),(148,0),(28,0),(22,1))+draws
 t._stages([(7,4,2,0,2,2,0,0)])
 return t,cmds,vb
def packets(N,lit,seed,wide,rng):
 U.in_dll(lib,'vx_d3d_tnl').value=1;
 for n in ('vx_d3d_prepack','vx_d3d_ixpass','vx_d3d_indexed'):U.in_dll(lib,n).value=1
 U.in_dll(lib,'vx_d3d_tn_range_on').value=rng
 t,cmds,vb=scene(N,lit,seed,wide);t.calls.clear();rc=t.run_dp2(cmds,vb,stride=36,fvf=0x152)
 out=[]
 for p in t.calls:
  b=[p.bursts.b[i] for i in range(p.bursts.n)];nv=p.vertex_count;vs=8 if b and b[0]&0x04000000 else 10
  w=list(p.pre_w)[:nv*vs] if p.pre_on else [(v.x,v.y,v.z,v.rhw,v.color) for v in p.vertices[:nv]]
  ix=bytes(p.vertices)[:(b[0]&0xFFFF)*2] if p.pre_on==2 and b else b''
  out.append((p.pre_on,nv,tuple(b),tuple(w),ix))
 return rc,out
bad=0
nf=(U*5).in_dll(lib,'vx_d3d_tn_nf');tn=(U*12).in_dll(lib,'vx_d3d_tn');n0=list(nf);c0=tn[3];m5=tn[5]
# .847: S1 (BLOCK) deleted with the block rejection (T846 9c, a measured loss); the grids still run for S2's counts
for N in (24,40):
 for lit in (0,1):
  for rng in (0,1):
   for seed in (1,2):
    for wide in (1,40):
     packets(N,lit,seed,wide,rng)
U.in_dll(lib,'vx_d3d_tn_range_on').value=1
dn=[nf[k]-n0[k] for k in range(5)];clipped=tn[3]-c0
made=tn[5]-m5
ok=dn[0]>0 and dn[0]+dn[1]-dn[2]<=clipped and dn[3]>=dn[0] and dn[3]+dn[4]<=made
print(('ok  ' if ok else 'FAIL'),'S2 cut at the near plane %d (%d vertices), at the far plane %d (%d), both %d; the T&L clipped %d triangles in all, making %d vertices'%(dn[0],dn[3],dn[1],dn[4],dn[2],clipped,made))
if not ok:bad+=1
# S3
rt=(U*2).in_dll(lib,'vx_d3d_rt_same')
def s3(extra):
 t=B();t.setUp();t.run_dp2(T.cmd(41,1,T.pack(3,4)))
 c=b''.join(t.tri(start=0)+(extra if k<7 else b'') for k in range(8))
 t.calls.clear();rc=t.run_dp2(c)
 return rc,[bytes(p) for p in t.calls]
r0=list(rt);a=s3(b'');r1=list(rt);b=s3(T.cmd(41,1,T.pack(3,4))*3);r2=list(rt);c=s3(T.cmd(41,1,T.pack(3,0))+T.cmd(41,1,T.pack(3,4)));r3=list(rt) # (the depth surface taken off and put back: two changes)
ok=a==b and a[0]==(0,0) and r2[0]-r1[0]>=21 and c[0]==(0,0) and len(c[1])>len(a[1]) and r3[1]-r2[1]>=14
print(('ok  ' if ok else 'FAIL'),'S3 the bound target and depth set 21 times between 8 draws: %d packets against %d without, %d counted as changing nothing; the depth surface off and back on 7 times: %d packets, %d counted as changes'%(len(b[1]),len(a[1]),r2[0]-r1[0],len(c[1]),r3[1]-r2[1]))
if not ok:bad+=1
print('PASS' if not bad else 'FAILED: %d'%bad)
sys.exit(1 if bad else 0)
