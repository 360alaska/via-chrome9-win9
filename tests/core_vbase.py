#!/usr/bin/env python3
"""core_vbase.py (.900A, SPEED_MW_899 S168): the core's binding token (VX_D3D_OP_VBASE) against separate calls. Draws from vertex buffer A,
the token, draws from B (and back to A), in one call, must give the same packets' primitives as one call a buffer: in the T&L (untransformed
vertices: lit meshes) and with transformed vertices. The token is taken only while vx_d3d_vbase_fn is set; without it the core leaves the
token to the runtime's parser as before (UNPARSED). A token whose binding the layer refuses fails the call at the token.
usage: core_vbase.py [root] [cases] [seed]"""
import struct,sys,random,math,ctypes as C
from pathlib import Path
root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 and not sys.argv[1].isdigit() else Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tests'))
from test_core import *
nums=[a for a in sys.argv[1:] if a.isdigit()];CASES=int(nums[0]) if nums else 150;SEED=int(nums[1]) if len(nums)>1 else 168
g=lambda n:U.in_dll(lib,n);FN=C.c_void_p.in_dll(lib,'vx_d3d_vbase_fn');VBASE=C.CFUNCTYPE(U,U)
ID=[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]
def prims(t):
 for p in t.calls:assert lib.vx3dn_validate(C.byref(p),C.byref(t.info))==0
 return [q[1] for q in packet_prims([bytes(p) for p in t.calls]) if q[1]] # the primitives' vertices (packet_prims: batches split or merged give the same list)
def mesh(R,gw,tl):
 vs=[]
 for j in range(gw+1):
  for i in range(gw+1):
   if tl:a,b=R.uniform(-1,1),R.uniform(-1,1);n=math.sqrt(a*a+b*b+1);vs.append(struct.pack('<6fI2f',-.8+1.6*i/gw+R.uniform(-.05,.05),-.8+1.6*j/gw,R.uniform(.2,.8),a/n,b/n,-1/n,R.getrandbits(32),R.random(),R.random()))
   else:vs.append(struct.pack('<4fI',2+60*i/gw+R.uniform(0,1),2+60*j/gw,R.uniform(.1,.9),1.0,R.getrandbits(32)))
 return b''.join(vs)
def draw(R,gw,tl):
 ix=[]
 for j in range(gw):
  for i in range(gw):
   a=j*(gw+1)+i
   if R.random()<.8:ix+=[(a,a+gw+1,a+1),(a+1,a+gw+1,a+gw+2)]
 if not ix:ix=[(0,1,gw+1)]
 return cmd(26,len(ix),struct.pack('<H',0)+b''.join(struct.pack('<3H',*x) for x in ix))
def light(R,i):
 c=[R.uniform(0,1) for _ in range(3)]
 return struct.pack('<II',i,2)+struct.pack('<I',R.choice((1,3)))+struct.pack('<25f',*c,1,0,0,0,1,.1,.1,.1,1,R.uniform(-1,1),R.uniform(-1,1),R.uniform(-2,-.5),0,0,1.0,1000,0,1,0,0,.5,1.0)+struct.pack('<II',i,0)
def run(t,cmds,bufs,tl,stride,fvf,cur,use_fn,refuse=None):
 """one call; the binding is bufs[cur[0]] (the token sets cur[0] = its number - 1 +... as the layer's dx8_rbq does: here number k means bufs[k])"""
 keep=[C.create_string_buffer(b) for b in bufs]
 def bind(_,inp):
  b=keep[cur[0]];inp[0].vertices=C.addressof(b);inp[0].vertex_bytes=len(bufs[cur[0]]);inp[0].vertex_count=len(bufs[cur[0]])//stride;inp[0].vertex_stride=stride;inp[0].fvf=fvf;return 0
 def vb(k):
  if refuse is not None and k==refuse:return INVALID
  if k>=len(bufs):return INVALID
  cur[0]=k;return 0
 bf=BIND(bind);vf=VBASE(vb);t.services.bind_vertices=bf
 FN.value=C.cast(vf,C.c_void_p).value if use_fn else None
 try:r=t.run_dp2(cmds,bufs[0],stride=stride,fvf=fvf)
 finally:FN.value=None
 t.services.bind_vertices=BIND(0)
 return r
def setup(tl):
 t=Contract('test_tnl');t.setUp()
 for n,v in [('vx_d3d_tnl',1 if tl else 0)]:g(n).value=v
 return t
tok=lambda k:struct.pack('<BBHI',0xF0,0,1,k)
fails=0;n_tok=0
for it in range(CASES):
 R=random.Random(SEED*1000+it);tl=it%2==0;gw=R.randint(2,7);stride,fvf=(36,0x152) if tl else (20,0x44)
 nb=R.randint(2,4);bufs=[mesh(R,gw,tl) for _ in range(nb)]
 pre=cmd(28,1,struct.pack('<4I',0,0,64,64))
 if tl:pre+=cmd(36,3,struct.pack('<I',1)+struct.pack('<16f',*ID)+struct.pack('<I',2)+struct.pack('<16f',*ID)+struct.pack('<I',3)+struct.pack('<16f',*ID))+rs((22,1),(137,1),(139,0xFF202020))+cmd(34,2,light(R,0))
 seq=[R.randrange(nb) for _ in range(R.randint(2,6))];seq[0]=0;draws=[draw(R,gw,tl) for _ in seq]
 # one call: the draws, a token before each change of buffer
 one=pre;last=0
 for k,b in enumerate(seq):
  if b!=last:one+=tok(b);n_tok+=1
  last=b
  one+=draws[k]
 t=setup(tl);r1=run(t,one,bufs,tl,stride,fvf,[0],1);p1=prims(t)
 # the reference: the same commands with each binding's draws in a call of their own (the state commands kept in order)
 t2=setup(tl);r2=(0,0)
 calls=[];buf=[];prev=0
 for k,b in enumerate(seq):
  if b!=prev and buf:calls.append((prev,b''.join(buf)));buf=[]
  prev=b;buf.append(draws[k])
 calls.append((prev,b''.join(buf)))
 for j,(b,c) in enumerate(calls):
  rr=run(t2,(pre if j==0 else b'')+c,[bufs[b]],tl,stride,fvf,[0],1)
  if rr[0]:r2=rr
 p2=prims(t2)
 if r1[0] or r2[0] or p1!=p2:print('FAIL case',it,'tl',tl,'rc',r1,r2,'prims',len(p1),len(p2));fails+=1
# without the layer's function set, the token is the runtime's (UNPARSED)
t=setup(0);R=random.Random(1);bufs=[mesh(R,3,0),mesh(R,3,0)]
r=run(t,draw(R,3,0)+tok(1)+draw(R,3,0),bufs,0,20,0x44,[0],0)
if r[0]!=UNPARSED:print('FAIL the token without the layer:',hex(r[0]));fails+=1
# a binding the layer refuses fails the call at the token
t=setup(0);d0=draw(R,3,0);r=run(t,d0+tok(1)+draw(R,3,0),bufs,0,20,0x44,[0],1,refuse=1)
if r!=(INVALID,len(d0)):print('FAIL a refused binding:',hex(r[0]),r[1],len(d0));fails+=1
print('cases',CASES,'tokens',n_tok,'failures',fails);sys.exit(1 if fails else 0)
