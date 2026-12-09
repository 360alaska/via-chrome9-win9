#!/usr/bin/env python3
"""test_858.py (.858): texm3x3 (texm3x3pad / texm3x3tex / texm3x3spec / texm3x3vspec, the ocean and lake water) through the core and the
 VxD built for the host. A Direct3D 8 context with the program set, stage 0 a texture, stage 3 a cube map, a vertex with four coordinate
 sets (set 0 two floats, sets 1-3 the rows: three, four for vspec): the core sends the wide vertex form (pre.on 4: X Y Z W diffuse
 specular, then the slots' components, 17 or 20 words a vertex) with unit 1 the cube (its faces, no set: the ALU's slot 1), the TAU
 words 301001B0 311111B1 and the schedule; the VxD takes it on the VX855 and the VX900 (vspec's four-float sets on the VX900 only with
 VXPSQ F's permission); a triangle cut by the clip keeps each slot's values interpolated; vspec is not compiled where the chip has no
 four-float sets (.868: the flag gone, REVIEW_866A 74b: four-float sets on every chip).
  python3 tests/test_858.py [core.so]     (exit 1 on a difference)"""
import sys,os,struct,ctypes as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import test_core as T
if len(sys.argv)>1:T.lib=C.CDLL(os.path.abspath(sys.argv[1]))
lib=T.lib;U=T.U
def fb(f):return struct.unpack('<I',struct.pack('<f',f))[0]
def fl(u):return struct.unpack('<f',struct.pack('<I',u))[0]
PSV=0xFFFF0101;PSE=0xFFFF
def PD(ty,n,m=0xF,mod=0):return 0x80000000|(ty<<28)|(m<<16)|mod|n
def PS_(ty,n,sw=0xE4,md=0):return 0x80000000|(ty<<28)|(sw<<16)|(md<<24)|n
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp();info=t.info
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def prog(kind):
 tk=[PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=4),73,PD(3,2),PS_(3,0,md=4),kind,PD(3,3),PS_(3,0,md=4)]+([PS_(2,0)] if kind==76 else [])+[1,PD(0,0),PS_(3,3),PSE]
 return (C.c_uint32*len(tk))(*tk),len(tk)
CUBE=[0x30000+k*0x100 for k in range(6)]
CHIP=U.in_dll(lib,'vx3dn_chip900') # (.875: the spec / vspec gate gone)
def draw(kind,pts,rows,sz):
 t.setUp();t.cubes[5]=CUBE
 tok,n=prog(kind);r=lib.vx_d3d_ps_compile(tok,n,C.byref(t.context.ps))
 if r!=1:return None,r
 t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
 t.context.state.tss[0][0]=7;t.context.state.tss[0][1]=4;t.context.state.tss[3][0]=5
 vb=b''
 for j,(x,y) in enumerate(pts):
  vb+=struct.pack('<4fI2f',x,y,.5,1.,0xFFFFFFFF,0.25,0.5)
  for rw in rows(j,x,y):vb+=struct.pack('<%df'%sz,*rw[:sz])
 stride=16+4+8+12*sz;sizes=(1 if sz==3 else 2);fvf=0x44|(4<<8)|(sizes<<18)|(sizes<<20)|(sizes<<22)
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=stride,fvf=fvf)
 return t.calls,rc
def run(p):
 r=lib.vx3dn_validate(C.byref(p),C.byref(info))
 tr=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:tr.append((r,v))),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:None),T.TIME(lambda _:0))
 io=T.IO(None,*refs);last=U();e=lib.vx3dn_execute(C.byref(p),C.byref(io),C.byref(last)) if r==0 else None
 return r,e,[v for a,v in tr if a==0x440]
ROWS=lambda j,x,y:[(0,0,1,0),(0,1,0,0),(1,0,0,0)]
PTS=[(8,8),(56,8),(8,56)]
calls,rc=draw(74,PTS,ROWS,3)
check(calls is not None and rc==(0,0) and len(calls)==1,'texm3x3tex: one packet (%r)'%(rc,))
if calls:
 p=calls[0];st=p.stages
 check(p.pre_on==4 and st.s3==(4<<8)|(1<<12)|(2<<14)|(2<<16)|(2<<18),'the wide form, four slots: 2, 3, 3, 3 components (pre.on %u, s3 %X)'%(p.pre_on,st.s3))
 check(st.units==2 and st.ulayout[0]==1 and list(st.uface[0])==CUBE and st.ntau==2 and st.tau[0]==0x301001B0 and st.tau[1]==0x311111B1 and st.h90==0x1800E and st.h93==3 and st.h95==4,
  'unit 1 the cube (its faces), TAU 301001B0 311111B1, 01/90 1800E, 93 3, 95 4 (units %u layout %u ntau %u tau %08X %08X)'%(st.units,st.ulayout[0],st.ntau,st.tau[0],st.tau[1]))
 w=[p.pre_w[k] for k in range(17*3)]
 want0=[fb(8),fb(8),fb(.5),fb(1.),0xFFFFFFFF,None,fb(.25),fb(.5),0,0,fb(1),0,fb(1),0,fb(1),0,0]
 check(all(a is None or a==b for a,b in zip(want0,w[:17])),'vertex 0: X Y Z W diffuse specular, set 0 (0.25, 0.5), the rows (0 0 1) (0 1 0) (1 0 0): 17 words')
 for chip in (0,1):
  CHIP.value=chip;r,e,data=run(p)
  check(r==0 and e==0,'%s: taken and drawn (validate %r, execute %r)'%('VX900' if chip else 'VX855',r,e))
  if r==0:check(0x01212521 not in data and any(v>>24==0x01 and (v&0xFF)==0x21 for v in data),'%s: FE/01 routes slot 0 2D, slots 1-2 3D'%('VX900' if chip else 'VX855'))
 CHIP.value=0
# a triangle cut at the left edge (x from -24): row 1's x is x / 64 at every vertex; the clipped vertices keep it
calls,rc=draw(74,[(-24,8),(56,8),(-24,56)],lambda j,x,y:[(x/64.,0,1,0),(0,1,0,0),(1,0,0,0)],3)
ok=calls is not None and rc==(0,0) and len(calls)>=1
if ok:
 for p in calls:
  for k in range(p.vertex_count):
   x=fl(p.pre_w[k*17]);v=fl(p.pre_w[k*17+8])
   if x<-0.51 or abs(v-x/64.)>1e-4:ok=False # .892 (R10-353): the guard band always on: the left edge at -0.5
check(ok,'clipped at the left edge: every vertex inside, each slot value interpolated with it (row 1 x = x / 64)')
calls,rc=draw(76,PTS,lambda j,x,y:[(1,0,0,0),(0,1,0,0),(0,0,1,0)],3)
check(calls is not None and rc==(0,0) and len(calls)==1 and calls[0].pre_on==4 and calls[0].stages.h95==1<<11 and lib.vx3dn_validate(C.byref(calls[0]),C.byref(info))==0,'texm3x3spec: drawn, 12 instructions before the second read (.873: VIA\'s T03 template, was 7), taken by the VxD')
calls,rc=draw(77,PTS,lambda j,x,y:[(1,0,0,1.),(0,1,0,0),(0,0,1,1.8)],4)
check(calls is not None and rc==(0,0) and len(calls)==1,'texm3x3vspec: one packet')
if calls:
 p=calls[0]
 check(p.pre_on==4 and p.stages.s3==(4<<8)|(1<<12)|(3<<14)|(3<<16)|(3<<18) and p.pre_w[11]==fb(1.) and p.pre_w[19]==fb(1.8),'four slots 2, 4, 4, 4; the eye vector in the rows\' w (20 words a vertex)')
 CHIP.value=0;r,e,_=run(p);check(r==0 and e==0,'VX855: vspec taken')
 CHIP.value=1;r,e,_=run(p);check(r==0 and e==0,'VX900: taken (.866, REVIEW_865B 71e: four floats on every chip since VXPSQ F passed there, T864)')
 CHIP.value=0
# .859 (REVIEW_858A 57b): a texture that cannot be sampled is noted (unit, stage, handle): stage 3's texture handle unknown to the resolve
T400=(U*4).in_dll(lib,'vx_d3d_t400');t400=lambda k:T400[k]
n0=t400(3)
t.setUp();t.cubes[5]=CUBE;tok,n=prog(74);lib.vx_d3d_ps_compile(tok,n,C.byref(t.context.ps));t.context.ps[0]=1
for k in range(8):
 sx=t.context.state.tss[k];sx[0]=0;sx[1]=1;sx[11]=k
t.context.state.tss[0][0]=7;t.context.state.tss[3][0]=99 # (99: no such handle)
vb=b''.join(struct.pack('<4fI2f9f',x,y,.5,1.,0xFFFFFFFF,.25,.5,*([0.]*9)) for x,y in PTS)
t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=64,fvf=0x44|(4<<8)|(1<<18)|(1<<20)|(1<<22))
check(len(t.calls)==0 and t400(3)==n0+1 and t400(0)==(1<<8)|3 and t400(1)==99,'a stage-3 texture that does not resolve: left out, noted as unit 1 stage 3 handle 99 (%X %u)'%(t400(0),t400(1)))
print('test_858: %d failure(s)'%fails)
sys.exit(1 if fails else 0)
