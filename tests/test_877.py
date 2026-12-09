#!/usr/bin/env python3
"""test_877.py (.877): four texture units (VIA's T07, the water's), cmp / dp4, on the host.
  python3 tests/test_876.py     (exit 1 on a difference)"""
import ctypes as C,os,struct,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src')
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def rd(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
r=subprocess.run(['gcc','-std=c99','-shared','-fPIC','-O2',os.path.join(src,'vx_d3d_core.c'),os.path.join(src,'vx_native3d_hw.c'),'-o',os.path.join(here,'core.so')],capture_output=True,text=True)
if r.returncode:print(r.stderr[:1500]);check(False,'core.so built');sys.exit(1)
sys.path.insert(0,here);import test_core as T
lib=T.lib;U=T.U;PSV=0xFFFF0101;PSE=0xFFFF
def PD(ty,n,m=0xF,mod=0):return 0x80000000|(ty<<28)|(m<<16)|mod|n
def PS_(ty,n,sw=0xE4,md=0):return 0x80000000|(ty<<28)|(sw<<16)|(md<<24)|n
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp();info=t.info
def draw(tk,nst=2):
 t.setUp()
 a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
 if rr!=1:return None,rr
 t.context.ps[0]=1
# four textures (VIA's T07): tex t0..t3; add the four
def draw4(nst=4,cube3=False):
 t.setUp()
 if cube3:t.cubes[5]=[0x30000+k*0x100 for k in range(6)]
 tk=[PSV,66,PD(3,0),66,PD(3,1),66,PD(3,2),66,PD(3,3),1,PD(0,0),PS_(3,0),2,PD(0,0),PS_(0,0),PS_(3,1),2,PD(0,0),PS_(0,0),PS_(3,2),2,PD(0,0),PS_(0,0),PS_(3,3),PSE]
 a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
 if rr!=1:return None,rr
 t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
 for k in range(nst):t.context.state.tss[k][0]=[7,5,7,5][k]
 t.context.state.tss[0][1]=4
 vb=b''.join(struct.pack('<4fI8f',x,y,.5,1.,0xFFFFFFFF,.1,.2,.3,.4,.5,.6,.7,.8) for x,y in ((8,8),(56,8),(8,56)))
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=16+4+32,fvf=0x44|(4<<8))
 return list(t.calls),rc
calls,rc=draw4();ok=calls is not None and len(calls)==1
check(ok,'four textures: compiled and drawn (%r)'%(rc,))
if ok:
 p=calls[0]
 check((p.stages.units,p.stages.h90,p.stages.h91,p.stages.h93,p.stages.ntau,list(p.stages.tau))==(4,0x10000,0xF,8,4,[0x301001B0,0x311111B1,0x321221B2,0x331331B3]),
       'four textures: VIA\'s set-up (01/90 10000, 91 F, 93 8, TAU 301001B0 311111B1 321221B2 331331B3; got %d %X %X %X %d %s)'%(p.stages.units,p.stages.h90,p.stages.h91,p.stages.h93,p.stages.ntau,['%08X'%x for x in p.stages.tau]))
 check(p.pre_on==4 and ((p.stages.s3>>8)&15)==4 and all(((p.stages.s3>>(12+2*k))&3)==1 for k in range(4)),'four textures: the wide form, four slots of two (s3 %05X)'%p.stages.s3)
 w=list(p.pre_w[:p.vertex_count*14])
 import struct as S
 fl=[S.unpack('<f',S.pack('<I',x))[0] for x in w[6:14]]
 check([round(x,3) for x in fl]==[.1,.2,.3,.4,.5,.6,.7,.8],'four textures: each vertex carries the four sets in slot order (%s)'%[round(x,3) for x in fl])
 check(p.stages.unit[2].surface.width!=0 and p.stages.unit[2].surface.format==p.stages.unit[0].surface.format,'four textures: unit 3\'s texture (stage 3, the same handle as stage 1) in unit[2] (format %d)'%p.stages.unit[2].surface.format)
 check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'four textures: the VxD takes the packet')
 tr=[];fbw=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:tr.append((r,v))),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:fbw.append((r,v))),T.TIME(lambda _:0))
 io=T.IO(None,*refs);last=U();rce=lib.vx3dn_execute(C.byref(p),C.byref(io),C.byref(last))
 hdr=[v for r,v in tr if r==0x43C]
 check(rce==0 and 0x03020000 in hdr and 0x23020000 in hdr and 0x10030018 in hdr,'four textures: the emitter sets unit 3 up (texture 03020000, sampler 23020000, levels 10030018; rc %d)'%rce)
 q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p));q.pre_on=0;q.vertex_count=3
 check(lib.vx3dn_validate(C.byref(q),C.byref(info))!=0,'four units outside the wide form: refused')
calls,rc=draw4(cube3=True)
check(calls is not None and not calls,'four textures with a cube on a unit: left out (the slots carry two coordinates) (%r)'%(rc,))
# the water (VIA's T18): tex t0; texbem t1, t0; tex t2; tex t3; mul r0, t1, t2; add r0, r0, t3
T18=[0x00C10640,0x40091064,0x00F00006,0x00000C20, 0x000C0640,0x400916A4,0x00300022,0x00000460, 0x0140B6D0,0x30201053,0x00F20005,0x00000C20, 0x02020530,0x30140924,0x00F20C05,0x00000820]
def draww(tail=None):
 t.setUp()
 tk=[PSV,66,PD(3,0),67,PD(3,1),PS_(3,0),66,PD(3,2),66,PD(3,3)]+(tail if tail else [5,PD(0,0),PS_(3,1),PS_(3,2),2,PD(0,0),PS_(0,0),PS_(3,3)])+[PSE]
 a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
 if rr!=1:return None,rr
 t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
 for k in range(4):t.context.state.tss[k][0]=[7,5,7,5][k]
 t.context.state.tss[0][1]=4
 import struct as S
 for j,v in zip((7,8,9,10),(0.5,0.25,-0.25,0.75)):t.context.state.tss[1][j]=S.unpack('<I',S.pack('<f',v))[0]
 vb=b''.join(struct.pack('<4fI8f',x,y,.5,1.,0xFFFFFFFF,.1,.2,.3,.4,.5,.6,.7,.8) for x,y in ((8,8),(56,8),(8,56)))
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=16+4+32,fvf=0x44|(4<<8))
 return list(t.calls),rc
calls,rc=draww();ok=calls is not None and len(calls)==1
check(ok,'the water: compiled and drawn (%r)'%(rc,))
if ok:
 p=calls[0];w=list(p.shader.words[:p.shader.count*4])
 diff=[i for i in range(16) if i<len(w) and w[i]!=T18[i] and not (i==15 and w[i]^T18[i]==0x1000)]
 check(p.shader.count==4 and not diff,'the water: VIA\'s T18 words (differ at %s: %s)'%(diff,['%08X'%w[i] for i in diff]))
 check((p.stages.units,p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.ntau,list(p.stages.tau))==(4,0x18000,0xF,0xC,2,4,[0x301001B0,0x321121B2,0x331231B3,0x311011B1]),
       'the water: VIA\'s set-up (01/90 18000, 91 F, 93 C, 95 2, TAU 301001B0 321121B2 331231B3 311011B1; got %X %X %X %X %d %s)'%(p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.ntau,['%08X'%x for x in p.stages.tau]))
 import struct as S
 kc={p.stages.kc_reg[k]:[S.unpack('<f',S.pack('<I',p.stages.kc[k][j]))[0] for j in range(4)] for k in range(p.stages.nkc)}
 check(kc.get(17)==[0.5,0.75,0.25,-0.25],'the water: the matrix in c17 as VIA reads it (M00, M11, M01, M10; got %s)'%kc.get(17))
 check(p.pre_on==4 and ((p.stages.s3>>8)&15)==4,'the water: the wide form, four slots')
 check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'the water: the VxD takes the packet (slot 1 read through C, as XP\'s T147)')
calls,rc=draww([1,PD(0,0),PS_(3,0)])
check(calls is None,'the water with t0 read: refused (its du dv)')
calls,rc=draww([5,PD(0,0),PS_(3,1),PS_(3,2)])
check(calls is None,'the water with t3 loaded but never read: refused (its TAU register never released)')
# XPSPEC T20 / T21 (.876 on the boards: nothing drawn; VIA's XP drew both): texkill / texcoord on three-float sets, drawn in the wide form
def drawc(tk,sets,ntex,fvfsz=1,ncomp=3):
 t.setUp()
 a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
 if rr!=1:return None,rr
 t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
 for k in range(ntex):t.context.state.tss[k][0]=7
 fvf=0x004|0x040|0x080|0x400|(fvfsz<<16)|(fvfsz<<18)|(fvfsz<<20)|(fvfsz<<22)
 vb=b''.join(struct.pack('<4fII%df'%(4*ncomp),x,y,.5,1.,0xFFFFFFFF,0,*[c for s in sets for c in s[:ncomp]]) for x,y in ((8,8),(56,8),(8,56)))
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=4*(4+2+4*ncomp),fvf=fvf)
 return list(t.calls),rc
import struct as S
F=lambda u:round(S.unpack('<f',S.pack('<I',u))[0],3)
calls,rc=drawc([PSV,66,PD(3,0),65,PD(3,1),1,PD(0,0),PS_(3,0),PSE],[(0.5,0.5,0),(1,1,1),(0.5,0.5,0),(0.5,0.5,0)],1)
ok=calls is not None and len(calls)==1
check(ok,'XPSPEC T20 (tex t0; texkill t1, three-float sets): drawn (%r)'%(rc,))
if ok:
 p=calls[0];w=list(p.pre_w[:14])
 check(p.pre_on==4 and p.stages.s3==0x9200 and [F(x) for x in w[6:11]]==[.5,.5,1.,1.,1.],'T20: the wide form, unit 0 two components, the kill unit three (s3 %X, slots %s)'%(p.stages.s3,[F(x) for x in w[6:11]]))
 check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'T20: the VxD takes the packet')
calls,rc=drawc([PSV,64,PD(3,0),1,PD(0,0),PS_(3,0),PSE],[(0.25,0.5,0.75),(0.5,0.5,0),(0.5,0.5,0),(0.5,0.5,0)],0)
ok=calls is not None and len(calls)==1
check(ok,'XPSPEC T21 (texcoord t0, three-float sets): drawn (%r)'%(rc,))
if ok:
 p=calls[0];w=list(p.shader.words[:12])
 check(p.pre_on==4 and p.stages.s3==0x2100 and [F(x) for x in list(p.pre_w[:9])[6:9]]==[.25,.5,.75],'T21: one slot of three, (0.25, 0.5, 0.75)')
 check(((w[2]>>20)&15,(w[6]>>20)&15)==(7,8),'T21: the prelude writes x y z (saturated) and w 1.0 (masks %X %X)'%((w[2]>>20)&15,(w[6]>>20)&15))
 check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'T21: the VxD takes the packet')
calls,rc=drawc([PSV,64,PD(3,0),1,PD(0,0),PS_(3,0),PSE],[(0.25,0.5,0.75),(0.5,0.5,0),(0.5,0.5,0),(0.5,0.5,0)],0,fvfsz=0,ncomp=2)
check(calls is not None and len(calls)==1 and calls[0].pre_on!=4,'T21 on two-float sets: the narrow form as before')
calls,rc=drawc([PSV,64,PD(3,0),1,PD(0,0),PS_(3,0),PSE],[(0.25,0.5,0.75,0.9),(0.5,0.5,0,0),(0.5,0.5,0,0),(0.5,0.5,0,0)],0,fvfsz=2,ncomp=4)
check(calls is not None and len(calls)==1 and calls[0].pre_on==4 and calls[0].stages.s3==0x2100,'T21 on four-float sets: the wide form, the first three')
calls,rc=drawc([PSV,64,PD(3,0),1,PD(0,0),PS_(3,0),PSE],[(0.25,),(0.5,),(0.5,),(0.5,)],0,fvfsz=3,ncomp=1)
check(calls is not None and len(calls)==1 and calls[0].pre_on==4 and [F(x) for x in list(calls[0].pre_w[:9])[6:9]]==[.25,0.,0.],'T21 on one-float sets: (u, 0, 0)')
# REVIEW_877B 1: four textures under the driver's T&L (VXDX8 PSGEN's hardware pass): the wide form on the T&L's output sets
Tn=U.in_dll(lib,'vx_d3d_tnl')
def draw4tl(own=False):
 t.setUp()
 tk=[PSV,66,PD(3,0),66,PD(3,1),66,PD(3,2),66,PD(3,3),1,PD(0,0),PS_(3,0),2,PD(0,0),PS_(0,0),PS_(3,1),2,PD(0,0),PS_(0,0),PS_(3,2),2,PD(0,0),PS_(0,0),PS_(3,3),PSE]
 a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps));t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k if own else 0
 for k in range(4):t.context.state.tss[k][0]=[7,5,7,5][k]
 t.context.state.tss[0][1]=4
 I=bytes(struct.pack('<16f',*[1.0 if k%5==0 else 0.0 for k in range(16)]))
 xf=T.cmd(36,3,b''.join(struct.pack('<I',q)+I for q in (1,2,3)));vp=T.cmd(28,1,struct.pack('<4I',0,0,64,64))
 vb=b''.join(struct.pack('<3f8f' if own else '<3f2f',x,y,.5,*([.1,.2,.3,.4,.5,.6,.7,.8] if own else [.25,.75])) for x,y in ((-.5,-.5),(.5,-.5),(-.5,.5)))
 Tn.value=1
 try:t.calls.clear();rc=t.run_dp2(vp+xf+T.rs((137,0))+t.tri(),vb,stride=44 if own else 20,fvf=0x402 if own else 0x102)
 finally:Tn.value=0
 return list(t.calls),rc
calls,rc=draw4tl();ok=bool(calls)
check(ok,'four textures under the driver\'s T&L: drawn (%r)'%(rc,))
if ok:
 p=calls[0]
 check(p.stages.units==4 and p.pre_on==4 and ((p.stages.s3>>8)&15)==4,'four textures under the T&L: four units, the wide form (s3 %X)'%p.stages.s3)
 check([F(x) for x in list(p.pre_w[:14])[6:14]]==[.25,.75]*4,'four textures under the T&L: every slot the one output set (%s)'%[F(x) for x in list(p.pre_w[:14])[6:14]])
 check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'four textures under the T&L: the VxD takes the packet')
calls,rc=draw4tl(True) # .878 (OCEAN_877 92c): the T&L passes the program's four slots through: each stage's own set (.877 left the draw out)
ok=bool(calls);check(ok,'four textures on four sets under the T&L: drawn, each slot its own set (.878; %r)'%(rc,))
if ok:check([F(x) for x in list(calls[0].pre_w[:14])[6:14]]==[.1,.2,.3,.4,.5,.6,.7,.8],'four textures on four sets under the T&L: the four sets in slot order (%s)'%[F(x) for x in list(calls[0].pre_w[:14])[6:14]])
print('test_877: %d failure(s)'%fails);sys.exit(1 if fails else 0)
