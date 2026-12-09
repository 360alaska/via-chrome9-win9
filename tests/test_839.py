#!/usr/bin/env python3
"""test_839.py (.839, .840): the T&L range passes a chunk at a time (tn_rg_chunks) give the packets the whole-range passes gave,
word for word (.840: the whole-range passes are deleted; their packets, recorded on .839 where both ran and matched, are in
test_839_golden.json as a digest a scene): unlit and lit grids of 121 and 625 vertices (a chunk is 128), inside the viewport, across its sides and the guard band,
across the near plane, beyond one side, with CULLMODE none and CCW. And the chunk path was taken (vx_d3d_tnch_n).
  python3 tests/test_839.py [core.so]     (exit 1 on a difference)"""
import sys,os,struct,random,ctypes as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import test_core as T
if len(sys.argv)>1:T.lib=C.CDLL(os.path.abspath(sys.argv[1]))
lib=T.lib;U=T.U
class B(T.Contract):
 def runTest(self):pass
m4=lambda *m:struct.pack('<16f',*m);I=m4(1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1);zn,zf=1.0,200.0
P=m4(1.5,0,0,0,0,2,0,0,0,0,zf/(zf-zn),1,0,0,-zn*zf/(zf-zn),0)
f2u=lambda f:struct.unpack('<I',struct.pack('<f',f))[0]
def scene(N,lit,cull,seed,mirror=0):
 vb=b'';tris=[]
 for j in range(N+1):
  for i in range(N+1):vb+=struct.pack('<6fI2f',i-N/2,0,j,0.3,1,0.1,0xff806040+(i*7+j*13&0x3f),i/N,j/N)
 for j in range(N):
  for i in range(N):a=j*(N+1)+i;tris+=[(a,a+N+1,a+1),(a+1,a+N+1,a+N+2)]
 t=B();t.setUp()
 light=T.cmd(34,2,struct.pack('<II',0,2)+struct.pack('<I',3)+struct.pack('<12f',1,1,1,1,0,0,0,0,.2,.2,.2,1)+struct.pack('<6f',0,0,0,.3,-1,.2)+struct.pack('<7f',1000,0,1,0,0,0,0)+struct.pack('<II',0,0))
 rnd=random.Random(seed);draws=b''
 # placements: inside, partly off the sides, far off one side, across the near plane (z -2 .. 0 with the grid running towards the eye)
 for k in range(24):
  kind=k%4;x={0:rnd.uniform(-2,2),1:rnd.uniform(-30,30),2:rnd.choice((-400,400)),3:rnd.uniform(-3,3)}[kind]
  y={0:rnd.uniform(-6,-3),1:rnd.uniform(-20,10),2:rnd.uniform(-6,-3),3:rnd.uniform(-2,0)}[kind]
  z={0:rnd.uniform(30,80),1:rnd.uniform(5,60),2:rnd.uniform(30,80),3:rnd.uniform(-N+0.5,0.5)}[kind]
  sx=-1 if mirror and k&1 else 1 # (mirror: every other grid turned over in x: its triangles wound the other way, half of them culled)
  draws+=T.cmd(36,1,struct.pack('<I',1)+m4(sx,0,0,0,0,1,0,0,0,0,1,0,x,y,z,1))+t._itl(tris)
 cmds=T.cmd(28,1,struct.pack('<4I',0,0,64,64))+T.cmd(36,2,struct.pack('<I',2)+I+struct.pack('<I',3)+P)+T.cmd(33,1,struct.pack('<17f',1,1,1,1,.3,.3,.3,1,0,0,0,0,0,0,0,0,0))+light
 cmds+=T.rs((137,1 if lit else 0),(139,0xff404040),(145,1),(147,0),(148,0),(28,0),(22,cull))+draws
 t._stages([(7,4,2,0,2,2,0,0)])
 return t,cmds,vb
def packets(N,lit,cull,seed,ch=1):
 U.in_dll(lib,'vx_d3d_tnl').value=1;
 for n in ('vx_d3d_prepack','vx_d3d_ixpass','vx_d3d_indexed'):U.in_dll(lib,n).value=1
 t,cmds,vb=scene(N,lit,cull,seed);t.calls.clear();rc=t.run_dp2(cmds,vb,stride=36,fvf=0x152)
 out=[]
 for p in t.calls:
  b=[p.bursts.b[i] for i in range(p.bursts.n)];nv=p.vertex_count
  vs=8 if b and b[0]&0x04000000 else 10 # .843 (REVIEW_841K 9b T3): an indexed V8 packet's vertices are 8 words (10 took stale words)
  w=list(p.pre_w)[:nv*vs] if p.pre_on else [(v.x,v.y,v.z,v.rhw,v.color) for v in p.vertices[:nv]]
  ix=bytes(p.vertices)[:(b[0]&0xFFFF)*2] if p.pre_on==2 and b else b''
  out.append((p.pre_on,nv,tuple(b),tuple(w),ix))
 return rc,out
import json,hashlib
# .892 (CRITIQUE_R16B_890 R10-353: the guard band always on, the feature word gone): re-recorded; checked first that .891's core with
# its guard bit set gives the same packets' triangles, scene for scene (128160 triangles, the same packet counts)
# .900L (R18_900K H03 B2: a clip-made vertex's colours kept unrounded for the next plane): re-recorded; against the core without the change
# the only words that differ are 56 diffuse colours of clip-made vertices, each byte by at most one step (positions, specular, texture words the same)
gold=json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'test_839_golden.json')))
bad=0;n0=(U*4).in_dll(lib,'vx_d3d_tnch_n');before=list(n0)
for N in (10,24):
 for lit in (0,1):
  for cull in (1,3):
   for seed in (1,2):
    ra,a=packets(N,lit,cull,seed,1);g=gold['%d_%d_%d_%d'%(N,lit,cull,seed)]
    same=list(ra)==g[0] and len(a)==g[1] and hashlib.sha256(repr(a).encode()).hexdigest()==g[2]
    if os.environ.get('VX839_RECORD'):gold['%d_%d_%d_%d'%(N,lit,cull,seed)]=[list(ra),len(a),hashlib.sha256(repr(a).encode()).hexdigest()] # (.843: re-recorded with the V8 stride, on a tree whose old-stride digests all matched .839's)
    if not same:bad+=1
    print(('ok  ' if same else 'FAIL'),'grid %d, %s, cull %d, seed %d: %d packets'%(N,'lit' if lit else 'unlit',cull,seed,len(a)),'' if same else '(the recorded: rc %s, %d packets)'%(g[0],g[1]))
if os.environ.get('VX839_RECORD'):json.dump(gold,open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'test_839_golden.json'),'w'))
d=[n0[i]-before[i] for i in range(4)]
print('chunk path: %d ranges, %d given their attributes with the positions, %d ended early, %d chunks'%tuple(d))
if not(d[0] and d[1] and d[2] and d[3]>d[0]):print('FAIL: a part of the chunk path was not taken');bad+=1
# .840: the T&L's unlit draws culled by the engine (vx_d3d_tncull with vx_d3d_hwcull): a CULL_CCW scene's range draws go whole to the
# packets with the engine's cull bits, as many as with CULL_NONE; switched off, the CPU culls as before; a lit scene is culled on the CPU either way
def tris(out):
 t=0
 for pre,nv,b,w,ix in out:t+=(b[0]&0xFFFF)//3 if pre==2 and b else nv//3
 return t
def run_ec(lit,cull,hw,tc):
 U.in_dll(lib,'vx_d3d_hwcull').value=hw;U.in_dll(lib,'vx_d3d_tncull').value=tc
 try:
  t,cmds,vb=scene(10,lit,cull,1,mirror=1) # (the harness's setUp first: it resets the switches below)
  U.in_dll(lib,'vx_d3d_tnl').value=1;U.in_dll(lib,'vx_d3d_hwcull').value=hw;U.in_dll(lib,'vx_d3d_tncull').value=tc
  for n in ('vx_d3d_prepack','vx_d3d_ixpass','vx_d3d_indexed'):U.in_dll(lib,n).value=1
  t.calls.clear();rc=t.run_dp2(cmds,vb,stride=36,fvf=0x152)
  return rc,tris([(p.pre_on,p.vertex_count,[p.bursts.b[i] for i in range(p.bursts.n)],0,0) for p in t.calls]),[p.ext.dither&0xC0000 for p in t.calls if p.pre_on==2]
 finally:U.in_dll(lib,'vx_d3d_hwcull').value=0;U.in_dll(lib,'vx_d3d_tncull').value=0
e0=list((U*2).in_dll(lib,'vx_d3d_tncull_n'))
_,none_,_=run_ec(0,1,1,1);_,cpu,_=run_ec(0,3,1,0);rc,eng,bits=run_ec(0,3,1,1);_,litc,_=run_ec(1,3,1,1);_,litn,_=run_ec(1,1,1,1)
e1=list((U*2).in_dll(lib,'vx_d3d_tncull_n'))
ok=rc==(0,0) and cpu<eng<=none_ and bits and all(b==0xC0000 for b in bits) and litc<litn and e1[0]>e0[0]
print(('ok  ' if ok else 'FAIL'),'engine cull of unlit T&L draws: CULL_NONE %d triangles, CULL_CCW on the CPU %d, left to the engine %d (packets with CULL|CCW: %d of %d); lit CULL_CCW %d of %d; ranges counted %d'%(none_,cpu,eng,sum(1 for b in bits if b==0xC0000),len(bits),litc,litn,e1[0]-e0[0]))
if not ok:bad+=1
print('PASS' if not bad else 'FAILED %d'%bad);sys.exit(1 if bad else 0)
