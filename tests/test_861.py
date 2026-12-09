#!/usr/bin/env python3
"""test_861.py (.861, REVIEW_860A part 62): a texm3x3 draw through the core and the VxD built for the host:
 62a  a line (FILLMODE WIREFRAME) under the program is left out (reason bit 40000), never a wide packet with a primitive kind;
 62b  WRAP0 left on: the wide packet carries no WRAP bits, and the VxD takes it;
 62s  the guard band (vx_d3d_gband) is not set on a wide packet;
 62c  vx_d3d_packet_copy copies a wide packet's vertices at their own stride (17 words), not 40 bytes;
 62f  texcoord, texkill and texbem after a texm3x3 sequence are refused;
 62v  texm3x3spec with a flat texture on unit 1: left out (a cube only) until .876; drawn since (VIA's words: the true reflection).
  python3 tests/test_861.py [core.so]     (exit 1 on a difference)"""
import sys,os,struct,ctypes as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import test_core as T
if len(sys.argv)>1:T.lib=C.CDLL(os.path.abspath(sys.argv[1]))
lib=T.lib;U=T.U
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
def m3(kind,tail=()):
 return [PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=4),73,PD(3,2),PS_(3,0,md=4),kind,PD(3,3),PS_(3,0,md=4)]+([PS_(2,0)] if kind==76 else [])+list(tail)+[1,PD(0,0),PS_(3,3),PSE]
def compile_(tk):
 a=(C.c_uint32*len(tk))(*tk);return lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
CUBE=[0x30000+k*0x100 for k in range(6)]
def draw(kind=74,rs=(),cube=True):
 t.setUp()
 if cube:t.cubes[5]=CUBE
 r=compile_(m3(kind))
 if r!=1:return None,r
 t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
 t.context.state.tss[0][0]=7;t.context.state.tss[0][1]=4;t.context.state.tss[3][0]=5
 for i,v in rs:t.context.state.rs[i]=v
 vb=b''
 for x,y in ((8,8),(56,8),(8,56)):
  vb+=struct.pack('<4fI2f',x,y,.5,1.,0xFFFFFFFF,0.25,0.5)
  for rw in ((0,0,1),(0,1,0),(1,0,0)):vb+=struct.pack('<3f',*rw)
 fvf=0x44|(4<<8)|(1<<18)|(1<<20)|(1<<22)
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=16+4+8+36,fvf=fvf)
 return list(t.calls),rc
# 62a
d0=T.dropped().value
calls,rc=draw(rs=((8,2),))
check(calls is not None and rc==(0,0) and not calls and T.dropped().value>d0 and (T.drop_why().value&0x40000),'62a: wireframe under texm3x3: left out, reason bit 40000 (%r, %d packets)'%(rc,len(calls or [])))
# 62b, 62s
G=U.in_dll(lib,'vx_d3d_gband');g0=G.value;G.value=1
WW=U.in_dll(lib,'vx_d3d_wide_wrap');w0=WW.value
calls,rc=draw(rs=((128,1),(129,1),(130,1),(131,1)))
check(calls is not None and not calls and WW.value>w0,'62b (.883, R10-196): WRAP0-3 on: the wide draw left out and counted, not drawn without its WRAP (%r, %d packets)'%(rc,len(calls or [])))
calls,rc=draw()
G.value=g0
if calls:
 p=calls[0]
 check(not (p.ext.dither&0x100),'62s: no guard band on the wide packet')
 r=lib.vx3dn_validate(C.byref(p),C.byref(info))
 check(r==0,'62s: the VxD takes the wide packet (validate %d)'%r)
 # 62c
 d=T.Packet();lib.vx_d3d_packet_copy(C.byref(d),C.byref(p))
 n=p.vertex_count*17
 check(list(d.pre_w[:n])==list(p.pre_w[:n]) and n>p.vertex_count*10,'62c: the copy carries %d words (17 a vertex), not 10 a vertex'%n)
else:check(False,'62s: no packet (%r)'%(rc,))
# 62f
tk=[PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=4),73,PD(3,2),PS_(3,0,md=4),74,PD(3,3),PS_(3,0,md=4),64,PD(3,1),1,PD(0,0),PS_(3,3),PSE]
check(compile_(tk)!=1,'62f: texcoord after a texm3x3 sequence refused')
tk=[PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=4),73,PD(3,2),PS_(3,0,md=4),74,PD(3,3),PS_(3,0,md=4),65,PD(3,1),1,PD(0,0),PS_(3,3),PSE]
check(compile_(tk)!=1,'62f: texkill after a texm3x3 sequence refused')
tk=[PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=4),73,PD(3,2),PS_(3,0,md=4),74,PD(3,3),PS_(3,0,md=4),67,PD(3,1),PS_(3,0),1,PD(0,0),PS_(3,3),PSE]
check(compile_(tk)!=1,'62f: texbem after a texm3x3 sequence refused')
check(compile_(m3(74))==1,'the plain texm3x3tex still compiles')
# 62v
d0=T.dropped().value
calls,rc=draw(kind=76,cube=False)
check(calls is not None and len(calls)==1 and T.dropped().value==d0 and lib.vx3dn_validate(C.byref(calls[0]),C.byref(info))==0,'62v (.876): texm3x3spec with a flat texture on unit 1: drawn (VIA\'s true reflection: the cube-only rule gone) (%r)'%(rc,))
calls,rc=draw(kind=74,cube=False)
check(calls is not None and len(calls)==1,'texm3x3tex with a flat texture on unit 1: drawn (%r)'%(rc,))
calls,rc=draw(kind=76,cube=True)
check(calls is not None and len(calls)==1,'texm3x3spec with a cube: drawn (%r)'%(rc,))
# 63c a (REVIEW_860B, T860 VX855: under the T&L a fourth active fixed-function stage was left out as bad vertices, and the draws after it
# lost): the T&L draws it with its first three stages (the packets of the same scene with three), and a one-stage scene after it is drawn
# as on a fresh context
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'test_844.py')).read();src=src[:src.index('bad=0\n')]
g={'__name__':'t861','__file__':os.path.join(os.path.dirname(os.path.abspath(__file__)),'test_844.py')};exec(compile(src,'test_844.py','exec'),g)
def tl(stages,ctx=None):
 U.in_dll(lib,'vx_d3d_tnl').value=1;
 for n in ('vx_d3d_prepack','vx_d3d_ixpass','vx_d3d_indexed'):U.in_dll(lib,n).value=1
 tt,cmds,vb=g['scene'](8,0,1,1)
 if ctx is not None:tt.context=ctx
 tt._stages(stages);d0=T.dropped().value
 tt.calls.clear();rc=tt.run_dp2(cmds,vb,stride=36,fvf=0x152)
 def used(q):d=T.Packet();lib.vx_d3d_packet_copy(T.C.byref(d),T.C.byref(q));return bytes(d) # .892 (R10-353: always batched): what ring 0 reads (a batch's unused tails keep an earlier call's words)
 return rc,[used(q) for q in tt.calls],T.dropped().value-d0,tt.context,[q.stages.units for q in tt.calls]
S0=(7,4,2,0,2,2,0,0);SN=(7,4,2,1,2,2,0,0)
r3=tl([S0,SN,SN]);r4=tl([S0,SN,SN,SN])
check(r4[0]==(0,0) and r4[2]==0 and r4[1] and all(u==4 for u in r4[4]),'63c a (.883, R10-188): the T&L with four active stages: drawn with four units (%r, %d packets, left out %d, units %r)'%(r4[0],len(r4[1]),r4[2],sorted(set(r4[4]))))
r1=tl([S0]);r1b=tl([S0],r4[3])
check(r1b[0]==(0,0) and r1b[2]==0 and r1b[1]==r1[1],'63c b: a one-stage T&L scene after it on the same context: as on a fresh one (%d packets, left out %d)'%(len(r1b[1]),r1b[2]))
U.in_dll(lib,'vx_d3d_tnl').value=0
print('test_861: %d failure(s)'%fails)
sys.exit(1 if fails else 0)
