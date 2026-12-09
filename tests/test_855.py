#!/usr/bin/env python3
"""test_855.py (.855): VXPSQ's four probe packets (src/vx_psq_test.c: the control cube, the cube lookup from ALU-written coordinates,
 texm3x3's three DP3s, texkill) through the VxD's checks and packer built for the host, as the VX855 / VX800 and as the VX900: each is
 taken and written (.858: texkill on the VX900 too, the probe's permission gone); the programs and
 schedules go out as given (01/90-95, the ALU block 20030000, the TAU word, the constants at 22030080).
  python3 tests/test_855.py [core.so]     (exit 1 on a difference)"""
import sys,os,struct,ctypes as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import test_core as T
if len(sys.argv)>1:T.lib=C.CDLL(os.path.abspath(sys.argv[1]))
import test_core as T
lib=T.lib;U=T.U
def fb(f):return struct.unpack('<I',struct.pack('<f',f))[0]
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp();info=t.info
RT=0x200000;CUBE=[0x300000+k*0x800 for k in range(6)];PLAIN=0x310000
def base():
 p=T.Packet();p.cb=C.sizeof(p);p.abi=0x00010005;p.arm=0x33445856;p.generation=info.generation
 p.target.offset=RT;p.target.pitch=128;p.target.width=64;p.target.height=64;p.target.format=2
 p.clip.right=64;p.clip.bottom=64;p.z_func=8;p.write_mask=15;return p
vx=[2,62,2];vy=[2,2,62]
def tri(p,cube):
 p.op=1;p.vertex_count=3
 for k in range(3):
  v=p.vertices[k];v.x=fb(vx[k]);v.y=fb(vy[k]);v.z=fb(.5);v.rhw=fb(1.);v.color=0xFF000000|(0xFF<<(16-8*k))
  if cube:p.tex.uv[k][0]=fb((vx[k]-32)/30.);p.tex.uv[k][1]=fb((vy[k]-32)/150.);p.stages.q[k]=fb(.6)
  else:p.tex.uv[k][0]=fb(vx[k]/64.-.25);p.tex.uv[k][1]=fb(vy[k]/64.)
def cube(p):
 p.tex.enable=1;s=p.tex.surface;s.offset=CUBE[0];s.pitch=64;s.width=32;s.height=32;s.format=6
 p.tex.filter=0;p.tex.address_u=1;p.tex.address_v=1;p.tex.mode=1;p.mip.levels=1;p.mip.aniso=1;p.stages.units=0;p.stages.layout=1
 for k in range(6):p.stages.face[k]=CUBE[k]
def ins(p,i,w):
 for k in range(4):p.shader.words[i*4+k]=w[k]
forms={}
p=base();cube(p);tri(p,1);p.shader.count=1;ins(p,0,[0x01C00530,0x301C0053,0x00F20005,0x000D0820]);forms['A']=p
p=base();cube(p);tri(p,1);p.shader.count=2;ins(p,0,[0x01C00530,0x301C0053,0x0072C005,0x000D0420]);ins(p,1,[0x01C00530,0x301C0053,0x00F20005,0x000D0820])
s=p.stages;s.ps=1;s.h90=0x58001;s.h91=1;s.h93=1;s.h95=1;s.ntau=1;s.tau[0]=0x301001B0;forms['B']=p
p=base();cube(p);tri(p,1);p.shader.count=4
ins(p,0,[0x01C00530,0x500A0055,0x0010C005,0x00020420]);ins(p,1,[0x01C00530,0x500A1055,0x0020C005,0x00020420]);ins(p,2,[0x01C00530,0x500A2055,0x0042C005,0x00020420]);ins(p,3,[0x01C00530,0x301C0053,0x00F20005,0x000D0820])
s=p.stages;s.ps=1;s.h90=0x58001;s.h91=1;s.h93=1;s.h95=4;s.ntau=1;s.tau[0]=0x301001B0;s.nkc=3
for k in range(3):
 s.kc_reg[k]=0x20+k
 for j in range(4):s.kc[k][j]=fb((-1. if k==0 else 1.) if j==k else 0.)
forms['C']=p
p=base();p.tex.enable=1;sf=p.tex.surface;sf.offset=PLAIN;sf.pitch=128;sf.width=64;sf.height=64;sf.format=6;p.mip.levels=1;p.mip.aniso=1;p.tex.address_u=1;p.tex.address_v=1;p.tex.mode=1;p.stages.units=0;tri(p,0)
p.shader.count=1;ins(p,0,[0x01C00530,0x301C0053,0x00F04005,0x000D0820]);s=p.stages;s.ps=1;s.h90=0x118000;s.h91=1;s.h93=1;s.h95=0;s.ntau=1;s.tau[0]=0x304001B1;forms['D']=p

fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def run(p):
 r=lib.vx3dn_validate(C.byref(p),C.byref(info))
 trace=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:trace.append((r,v))),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:None),T.TIME(lambda _:0))
 io=T.IO(None,*refs);last=U();e=lib.vx3dn_execute(C.byref(p),C.byref(io),C.byref(last)) if r==0 else None
 return r,e,[v for a,v in trace]
want={'B':([0x01C00530,0x301C0053,0x0072C005,0x000D0420],0x301001B0,(0x90058001,0x95000001)),'C':([0x01C00530,0x500A0055,0x0010C005,0x00020420],0x301001B0,(0x90058001,0x95000004)),
      'D':([0x01C00530,0x301C0053,0x00F04005,0x000D0820],0x304001B1,(0x90118000,0x95000000))}
for chip in (0,1):
 U.in_dll(lib,'vx3dn_chip900').value=chip
 if 1:
  for f,p in forms.items():
   r,e,w=run(p);nm='%s, form %s'%('VX900' if chip else 'VX855',f) # .858: texkill taken on the VX900 too
   ok=r==0 and e==0
   if ok and f in want:
    a,tau,hd=want[f];i=w.index(0x20030000) if 0x20030000 in w else -1;j=w.index(0x21030000) if 0x21030000 in w else -1
    ok=i>=0 and w[i+1:i+5]==a and j>=0 and w[j+1]==tau and all(h in w for h in hd)
   if ok and f=='C':ok=0x22030080 in w
   check(ok,nm+': taken, its program, TAU word and schedule written as given')
U.in_dll(lib,'vx3dn_chip900').value=0
print('test_855: %d failure(s)'%fails)
sys.exit(1 if fails else 0)
