#!/usr/bin/env python3
"""test_878.py (.878, OCEAN_877 92c): a wide pixel program under the driver's T&L: the program's slots passed through
(3DMark 2001's ocean: texm3x3vspec on XYZ | DIFFUSE | TEX4 of 2 / 4 / 4 / 4 floats, hardware vertex processing).
  python3 tests/test_878.py     (exit 1 on a difference)
Also SPD878 (the T&L's vertices written once into slots in video memory) and the two reviews' fixes."""
import ctypes as C,os,struct,subprocess,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src')
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
r=subprocess.run(['gcc','-std=c99','-shared','-fPIC','-O2',os.path.join(src,'vx_d3d_core.c'),os.path.join(src,'vx_native3d_hw.c'),'-o',os.path.join(here,'core.so')],capture_output=True,text=True)
if r.returncode:print(r.stderr[:1500]);check(False,'core.so built');sys.exit(1)
sys.path.insert(0,here);import test_core as T
lib=T.lib;U=T.U;PSE=0xFFFF
def PD(ty,n,m=0xF,mod=0):return 0x80000000|(ty<<28)|(m<<16)|mod|n
def PS_(ty,n,sw=0xE4,md=0):return 0x80000000|(ty<<28)|(sw<<16)|(md<<24)|n
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp();info=t.info
F=lambda u:round(struct.unpack('<f',struct.pack('<I',u))[0],3)
Tn=U.in_dll(lib,'vx_d3d_tnl')
I16=bytes(struct.pack('<16f',*[1.0 if k%5==0 else 0.0 for k in range(16)]))
XF=T.cmd(36,3,b''.join(struct.pack('<I',q)+I16 for q in (1,2,3)));VP=T.cmd(28,1,struct.pack('<4I',0,0,64,64))
SETS=[(.25,.75),(1,0,0,1.0),(0,1,0,0.0),(0,0,1,1.8)]
def ocean(tk,sizes=(2,4,4,4),ttf3=0,gen3=0,pts=((-.5,-.5,.5),(.5,-.5,.5),(-.5,.5,.5)),sets=None,proj=None):
 """3DMark's shader shape (tk) drawn from XYZ | DIFFUSE | TEX4 vertices through the driver's T&L (identity matrices)"""
 t.setUp()
 a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
 if rr!=1:return None,rr
 t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k;s[24]=0
 t.context.state.tss[0][0]=7;t.context.state.tss[3][0]=5;t.cubes[5]=[0x30000+k*0x100 for k in range(6)]
 t.context.state.tss[3][24]=ttf3;t.context.state.tss[3][11]=3|(gen3<<16)
 code={2:0,3:1,4:2,1:3}
 fvf=0x002|0x040|(4<<8)|sum(code[n]<<(16+2*k) for k,n in enumerate(sizes))
 vs=sets or [SETS]*3;vb=b''
 for (x,y,z),ss in zip(pts,vs):
  fl=[c for s,n in zip(ss,sizes) for c in (list(s)+[0,0,0,0])[:n]];vb+=struct.pack('<3fI%df'%len(fl),x,y,z,0xFFFFFFFF,*fl)
 xf=XF if proj is None else T.cmd(36,3,b''.join(struct.pack('<I',q)+(proj if q==3 else I16) for q in (1,2,3)))
 Tn.value=1
 try:t.calls.clear();rc=t.run_dp2(VP+xf+T.rs((137,0))+t.tri(),vb,stride=16+4*len(fl),fvf=fvf)
 finally:Tn.value=0
 return list(t.calls),rc
# T05's shape: ps.1.0; tex t0; texm3x3pad t1, t0; texm3x3pad t2, t0; texm3x3vspec t3, t0; mov r0.rgb, t3 + mov r0.a, v0.a
T05=[0xFFFF0100,66,PD(3,0),73,PD(3,1),PS_(3,0),73,PD(3,2),PS_(3,0),77,PD(3,3),PS_(3,0),1,PD(0,0,0x7),PS_(3,3),0x40000001,PD(0,0,0x8),PS_(1,0,0xFF),PSE]
calls,rc=ocean(T05);ok=bool(calls)
check(ok,'the ocean (texm3x3vspec, TEX4 of 2 / 4 / 4 / 4 floats) under the driver\'s T&L: drawn (%r)'%(rc,))
if ok:
 p=calls[0];s3=p.stages.s3
 check(p.pre_on==4 and ((s3>>8)&15)==4 and [((s3>>(12+2*k))&3)+1 for k in range(4)]==[2,4,4,4],'the ocean: the wide form, slots of 2 / 4 / 4 / 4 (s3 %X)'%s3)
 w=[F(x) for x in list(p.pre_w[:20])[6:20]]
 check(w==[.25,.75,1,0,0,1.0,0,1,0,0.0,0,0,1,1.8],'the ocean: each vertex carries the four sets as sent (%s)'%w)
 check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'the ocean: the VxD takes the packet')
 check(U.in_dll(lib,'vx_d3d_tn_wp_n').value>=1,'the ocean: the set-up counted as passed through')
calls,rc=ocean(T05,sizes=(2,3,3,3));ok=bool(calls)
check(ok,'vspec on three-float rows under the T&L: drawn (%r)'%(rc,))
if ok:
 w=[F(x) for x in list(calls[0].pre_w[:20])[6:20]]
 check(w==[.25,.75,1,0,0,1.0,0,1,0,1.0,0,0,1,1.0],'vspec on three-float rows: the fourth component 1 (the pretransformed wide path\'s rule; %s)'%w)
calls,rc=ocean(T05,ttf3=3)
check(calls==[],'the ocean with stage 3 transformed (TEXTURETRANSFORMFLAGS COUNT3): left out as before (%r)'%(rc,))
calls,rc=ocean(T05,gen3=2)
check(calls==[],'the ocean with stage 3\'s set generated (CAMERASPACEPOSITION): left out as before (%r)'%(rc,))
# 94e: the clipper on passed slots. Identity matrices (w = 1), one vertex behind the near plane (z < 0): the new vertices' slots are
# interpolated in all four components (tn_lerp from word 6 to the record's end)
P=bytes(struct.pack('<16f',1,0,0,0, 0,1,0,0, 0,0,1,1, 0,0,-.1,0))
A=[(.25,.75),(1,0,0,0.0),(0,1,0,0.0),(0,0,1,0.0)];Bv=[(.75,.25),(0,1,0,1.0),(1,0,0,1.0),(0,1,0,1.0)]
calls,rc=ocean(T05,pts=((-.5,-.5,.8),(.5,-.5,.8),(-.5,.5,-.8)),sets=[A,A,Bv]);ok=bool(calls)
check(ok,'the ocean across the near plane: drawn (%r)'%(rc,))
if ok:
 vs=[[F(x) for x in list(p.pre_w)[k*20+6:k*20+20]] for p in calls for k in range(p.vertex_count)]
 mids=[v for v in vs if v and 0<v[0]<1 and v[0] not in (.25,.75)]
 check(bool(mids) and all(abs(v[0]+v[1]-1)<1e-3 and abs(v[5]-(v[0]-.25)*2)<1e-3 and abs(v[13]-(v[0]-.25)*2)<1e-3 for v in mids),'the ocean across the near plane: the new vertices\' four slots interpolated in every component (%s)'%mids[:2])
# a slot wider than two takes no guard band: a triangle across a side is clipped to the viewport on the CPU (x inside 0..64)
calls,rc=ocean(T05,pts=((-3,-.5,.5),(.5,-.5,.5),(-.5,.5,.5)));ok=bool(calls)
check(ok,'the ocean across a side plane: drawn (%r)'%(rc,))
if ok:
 xs=[struct.unpack('<f',struct.pack('<I',p.pre_w[k*20]))[0] for p in calls for k in range(p.vertex_count)]
 check(all(-0.01<=x<=64.01 for x in xs) and any(abs(x)<0.01 for x in xs),'the ocean across a side plane: clipped to the viewport, not left to a guard band (x %s)'%[round(x,2) for x in xs])
# ---- SPD878 (RESPONSE_878 94f): the T&L's vertices written once, into the HAL's slots in video memory
lib.vx_d3d_hs_set.argtypes=[C.c_void_p];lib.vx_d3d_hs_mask.argtypes=[C.c_uint32,C.c_uint32]
SLOTS=(C.c_uint8*(64*20480))();HSOFF=0x200000
HSN=(U*8).in_dll(lib,'vx_d3d_hs_n')
def board():
 for nm,v in (('vx_d3d_prepack',1),('vx_d3d_ixpass',1),('vx_d3d_indexed',1)):U.in_dll(lib,nm).value=v
def tl_draws(slots,draws,lit=False,fog=False):
 """untransformed textured draws (XYZ | NORMAL | DIFFUSE | TEX1) through the driver's T&L, slots on or off: the packets"""
 t.setUp();board();U.in_dll(lib,'vx3dn_hs_off').value=HSOFF
 lib.vx_d3d_hs_set(C.addressof(SLOTS) if slots else None);lib.vx_d3d_hs_mask(0,0)
 t.context.state.tss[0][0]=7
 m4=lambda *m:struct.pack('<16f',*m);zn,zf=1.0,200.0
 P=m4(1.5,0,0,0,0,2,0,0,0,0,zf/(zf-zn),1,0,0,-zn*zf/(zf-zn),0)
 xf=T.cmd(36,3,b''.join(struct.pack('<I',q)+(P if q==3 else I16) for q in (1,2,3)))
 cmds=VP+xf+T.rs((137,1 if lit else 0),(28,1 if fog else 0),(36,0x3F800000),(37,0x42C80000),(35,3))
 if lit:cmds+=T.cmd(34,2,struct.pack('<II',0,2)+struct.pack('<I',3)+struct.pack('<12f',1,1,1,1,0,0,0,0,.2,.2,.2,1)+struct.pack('<6f',0,0,0,.3,-1,.2)+struct.pack('<7f',1000,0,1,0,0,0,0)+struct.pack('<II',0,0))+T.cmd(35,1,struct.pack('<I',0))+T.cmd(33,1,struct.pack('<17f',1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0))
 out=[]
 for vb,tris in draws:
  t.calls.clear();Tn.value=1
  try:rc=t.run_dp2(cmds+T.cmd(26,len(tris),struct.pack('<H',0)+b''.join(struct.pack('<3H',*tr) for tr in tris)),vb,stride=36,fvf=0x152) # INDEXEDTRIANGLELIST2
  finally:Tn.value=0
  out+=list(t.calls)
 return out
def tris_of(pks):
 """every triangle as its three vertices' ten words, the packets' order (pre.w, or the slot the packet names)"""
 r=[];forms=[]
 for p in pks:
  if p.pre_on not in (2,5):continue
  forms.append(p.pre_on);ni=p.bursts.b[0]&0xFFFF;ix=list(struct.unpack('<%dH'%ni,bytes(p.vertices)[:2*ni]) if False else [])
  raw=C.string_at(C.addressof(p.vertices),2*ni);ix=list(struct.unpack('<%dH'%ni,raw))
  if p.pre_on==5:base=p.pre_w[0]*20480;words=lambda i:list(struct.unpack('<10I',bytes(SLOTS[base+i*40:base+i*40+40])))
  else:words=lambda i,p=p:list(p.pre_w[i*10:i*10+10])
  r+=[tuple(tuple(words(i)) for i in ix[j:j+3]) for j in range(0,ni,3)]
 return r,forms
import random
rnd=random.Random(878);N=10;grid=b''.join(struct.pack('<3f3fI2f',i-N/2,0,j,0,1,0,0xff806040,i/N,j/N) for j in range(N+1) for i in range(N+1))
gt=[];[gt.extend([(j*(N+1)+i,(j+1)*(N+1)+i,j*(N+1)+i+1),(j*(N+1)+i+1,(j+1)*(N+1)+i,(j+1)*(N+1)+i+1)]) for j in range(N) for i in range(N)]
def moved(dx,dy,dz):return b''.join(struct.pack('<3f',*(a+b for a,b in zip(struct.unpack('<3f',grid[k*36:k*36+12]),(dx,dy,dz))))+grid[k*36+12:k*36+36] for k in range(len(grid)//36))
draws=[(moved(rnd.uniform(-6,6),rnd.uniform(-3,-1),rnd.uniform(-4,40)),gt) for _ in range(24)]
for lit in (False,True):
 a=tl_draws(False,draws,lit);b=tl_draws(True,draws,lit)
 ta,fa=tris_of(a);tb,fb=tris_of(b)
 check(ta==tb and len(ta)>200,'SPD878 %s grids (some across the near plane, some off the screen): the same triangles, word for word, slots on and off (%d / %d triangles)'%('lit' if lit else 'unlit',len(ta),len(tb)))
 check(5 in fb and 5 not in fa and all(lib.vx3dn_validate(C.byref(p),C.byref(info))==0 for p in b),'SPD878 %s: slot packets made (%d of %d), every packet taken by the VxD'%('lit' if lit else 'unlit',fb.count(5),len(fb)))
# the safe copy: a coordinate not finite is written 0 (the VxD refused such a packet before), a position held to the bounds
bad=b''.join(struct.pack('<3f3fI2I',x,y,.5,0,0,1,0xffffffff,u,v) for (x,y),(u,v) in zip(((-.5,-.5),(.5,-.5),(-.5,.5)),((0x7FC00000,0),(0x7F800000,0x3F800000),(0x3F000000,0xFF800000))))
a=tl_draws(False,[(bad,[(0,1,2)])]);b=tl_draws(True,[(bad,[(0,1,2)])])
check(len(a)==len(b) and all(lib.vx3dn_validate(C.byref(p),C.byref(info))==0 for p in a+b),'SPD878: u or v not finite: the HAL does as before either way (%d / %d packets, each taken)'%(len(a),len(b)))
# the safe copy itself (tnq_packv): x y z 1/w held to the bounds (a NaN to the least), u v u1 v1 not finite written 0, a record inside copied bit for bit
lib.vx_d3d_test_packv.argtypes=[C.c_void_p,C.c_void_p,C.c_uint32,C.c_uint32,C.c_uint32,C.c_void_p]
f2u=lambda f:struct.unpack('<I',struct.pack('<f',f))[0];NAN=0x7FC00000;INF=0x7F800000;NINF=0xFF800000
lim=(C.c_float*12)(-8,-8,0,1.175494351e-38,72,72,1,3.402823466e38);C.cast(C.byref(lim,32),C.POINTER(C.c_uint32*4))[0][:]=[0x7F800000]*4
recs=[[f2u(10.5),f2u(20.25),f2u(.5),f2u(1),0xFF112233,0xFF445566,f2u(.25),f2u(.75),f2u(.125),f2u(.5)],
      [NAN,f2u(-100),f2u(-.0),NAN,1,2,NAN,INF,NINF,f2u(3)],
      [f2u(1e30),f2u(-1e30),f2u(5),INF,3,4,f2u(1e-40),0x80000000,f2u(2),0x7F800001],
      [f2u(1e-42),f2u(64),0x80000000,f2u(1e-42),5,6,0,0,0,0]]
for form in (0,2):
 src=(C.c_uint32*40)(*[w for r in recs for w in r]);dst=(C.c_uint32*40)(*([0x5A5A5A5A]*40))
 n=lib.vx_d3d_test_packv(dst,src,40,4,form,lim);o=[list(dst[k*10:k*10+10]) for k in range(4)]
 s2=[(6,7,8,9) if form else (6,7,6,7)]
 exp=[[recs[k][j] for j in (0,1,2,3,4,5,6,7)]+[recs[k][8+0] if form else recs[k][6],recs[k][9] if form else recs[k][7]] for k in range(4)]
 def safe(e):
  x=[struct.unpack('<f',struct.pack('<I',w))[0] for w in e[:4]];lo=[-8,-8,0,1.175494351e-38];hi=[72,72,1,3.402823466e38]
  mx=lambda a,b:a if a>b else b;mn=lambda a,b:a if a<b else b # maxps / minps: the second operand when equal or a NaN
  pos=[f2u(mn(mx(v,l),h)) for v,l,h in zip(x,lo,hi)]
  return pos+e[4:6]+[0 if (w&0x7F800000)==0x7F800000 else w for w in e[6:10]]
 want=[safe(e) for e in exp]
 check(n==4 and o==want,'SPD878 tnq_packv (form %d): positions held (a NaN to the least), u v not finite 0, the inside record bit for bit (%s)'%(form,[['%08X'%w for w in r] for r in o] if o!=want else 'ok'))
# the busy mask: the next slot busy -> the packet keeps pre.w; slots taken in turn
t.setUp();board();U.in_dll(lib,'vx3dn_hs_off').value=HSOFF;lib.vx_d3d_hs_set(C.addressof(SLOTS))
n1=HSN[1];lib.vx_d3d_hs_mask(0xFFFFFFFF,0xFFFFFFFF)
b=tl_draws(True,draws[:1]);_,fb=tris_of(b)
check(5 in fb,'SPD878: a draw after a free mask takes a slot (tl_draws sets the mask free)')
def one(maskfree):
 t.setUp();board();U.in_dll(lib,'vx3dn_hs_off').value=HSOFF;lib.vx_d3d_hs_set(C.addressof(SLOTS));lib.vx_d3d_hs_mask(*maskfree)
 t.context.state.tss[0][0]=7;t.calls.clear();Tn.value=1
 try:t.run_dp2(VP+XF+T.rs((137,0))+t.tri(),b''.join(struct.pack('<3f3fI2f',x,y,.5,0,0,1,0xffffffff,0,0) for x,y in ((-.5,-.5),(.5,-.5),(-.5,.5))),stride=36,fvf=0x152)
 finally:Tn.value=0
 return list(t.calls)
ks=[]
for k in range(70):
 pk=one((0,0));ks+=[p.pre_w[0] for p in pk if p.pre_on==5]
check(ks[:66]==[(ks[0]+i)%64 for i in range(66)],'SPD878: the slots taken in turn, round again after 64 (%s ...)'%ks[:6])
nx=ks[-1]+1;busy=[0,0];busy[(nx%64)>>5]|=1<<((nx%64)&31)
n1=HSN[1];pk=one(tuple(busy))
check([p.pre_on for p in pk]==[2] and HSN[1]==n1+1,'SPD878: the next slot busy in the VxD\'s mask: pre.w instead, counted (%s)'%[p.pre_on for p in pk])
pk=one((0,0))
check([p.pre_w[0] for p in pk if p.pre_on==5]==[nx%64],'SPD878: and the slot taken when the mask frees it (not one skipped ahead: %s)'%[p.pre_w[0] for p in pk])
# the VxD's checks of the slot form
pk=one((0,0));p=pk[0];q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p))
check(lib.vx3dn_validate(C.byref(q),C.byref(info))==0,'SPD878: the VxD takes a slot packet')
q.pre_w[0]=64;check(lib.vx3dn_validate(C.byref(q),C.byref(info))!=0,'SPD878: a slot past the last refused')
q.pre_w[0]=p.pre_w[0];U.in_dll(lib,'vx3dn_hs_off').value=0;check(lib.vx3dn_validate(C.byref(q),C.byref(info))!=0,'SPD878: no slot area: refused');U.in_dll(lib,'vx3dn_hs_off').value=HSOFF
U.in_dll(lib,'vx3dn_chip900').value=1;check(lib.vx3dn_validate(C.byref(q),C.byref(info))!=0,'SPD878: the VX900: refused (no slot area there)');U.in_dll(lib,'vx3dn_chip900').value=0
ix0=q.vertices[0].x;raw=bytearray(C.string_at(C.addressof(q.vertices),6));raw[0:2]=struct.pack('<H',q.vertex_count);C.memmove(C.addressof(q.vertices),bytes(raw),6)
check(lib.vx3dn_validate(C.byref(q),C.byref(info))!=0,'SPD878: an index at the vertex count refused')
C.memmove(C.byref(q),C.byref(p),C.sizeof(p));q.vertex_count=513;check(lib.vx3dn_validate(C.byref(q),C.byref(info))!=0,'SPD878: more vertices than a slot holds refused')
# the emitter draws from the slot: 04/21 = its offset, no vertex word in the command
C.memmove(C.byref(q),C.byref(p),C.sizeof(p))
tr=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:tr.append((r,v))),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:tr.append((r|0x1000000,v))),T.TIME(lambda _:0))
io=T.IO(None,*refs);last=U()
ok=lib.vx3dn_validate(C.byref(q),C.byref(info))==0;rce=lib.vx3dn_execute(C.byref(q),C.byref(io),C.byref(last))
off=HSOFF+p.pre_w[0]*20480;w21=[v for r,v in tr if r==0x440 and (v>>24)==0x21]
check(ok and rce==0 and (0x21000000|(off&0xFFFFFF)) in [v for r,v in tr],'SPD878: the emitter draws by index from the slot (04/21 = %06X; rc %d)'%(off&0xFFFFFF,rce))
check(not [1 for r,v in tr if r>=0x1000000],'SPD878: nothing written to video memory by the VxD (the vertices are there already)')
# a slot packet sent alone: no mask back, every slot busy until the next batch
u4=HSN[4];lib.vx_d3d_hs_unknown();check(HSN[4]==u4+1 and U.in_dll(lib,'vx_d3d_hs_busy').value==0xFFFFFFFF,'SPD878: a packet sent alone sets every slot busy')
# the first review (1): the base gone while the slots still read on (another process turned the switch off between tn_ix_b and ix_open)
t.setUp();board();U.in_dll(lib,'vx3dn_hs_off').value=HSOFF;lib.vx_d3d_hs_set(C.addressof(SLOTS));lib.vx_d3d_hs_mask(0,0)
C.c_void_p.in_dll(lib,'vx_d3d_hs_base').value=None
t.context.state.tss[0][0]=7;t.calls.clear();Tn.value=1
try:t.run_dp2(VP+XF+T.rs((137,0))+t.tri(),b''.join(struct.pack('<3f3fI2f',x,y,.5,0,0,1,0xffffffff,0,0) for x,y in ((-.5,-.5),(.5,-.5),(-.5,.5))),stride=36,fvf=0x152)
finally:Tn.value=0
check([p.pre_on for p in t.calls]==[2],'SPD878: no slot base, the slots still on: pre.w, nothing written through a null base (%s)'%[p.pre_on for p in t.calls])
lib.vx_d3d_hs_set(None);check(U.in_dll(lib,'vx_d3d_hs_on').value==0 and not C.c_void_p.in_dll(lib,'vx_d3d_hs_base').value,'SPD878: vx_d3d_hs_set(0) turns the slots off and clears the base')
# the first review (2) and both reviews (the counters): the slot form not wanted after a dead call; the counters reset with the rest
SRC=os.path.join(root,'src');cs=open(os.path.join(SRC,'vx_d3d_core.c'),encoding='latin-1').read();hal=open(os.path.join(SRC,'vx_d3d_hal.c'),encoding='latin-1').read()
i=cs.index('void vx_d3d_tn_reset(void) {');j=cs.index('static uint32_t dp2_body(vx_d3d_context *c,const vx_d3d_input *in,const vx_d3d_services *sv,uint32_t *error) {')
check('ix_want_slot=0;' in cs[i:cs.index('}',i)] and 'bq_on=0;ix_want_slot=0;' in cs[j:j+700],'SPD878: the slot form cleared by vx_d3d_tn_reset (call_reset) and at each DrawPrimitives2')
check('for(k=0;k<8;k++)vx_d3d_tn_rgv[k]=0;for(k=0;k<6;k++)vx_d3d_hs_n[k]=0;' in hal,'QueryPhases reset: the range path\'s breakdown (1130-1136) and the slot counts (1122-1127) cleared with the rest')
vxd=open(os.path.join(SRC,'vxd_main.c'),encoding='latin-1').read()
check('vx3dn_va_off && vx_chip_id != 0x7122UL &&' in vxd,'SPD878: the slot area not reserved on the VX900')
print('test_878: %d failure(s)'%fails);sys.exit(1 if fails else 0)
