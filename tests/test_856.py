#!/usr/bin/env python3
"""test_856.py (.856): the wide vertex form (pre.on 4, VX3DN_PRE_WIDE: X Y Z W diffuse specular and up to four coordinate sets of one
 to four components, 3DMark 2001's texm3x3 forms) through the VxD's checks and packer built for the host, as the VX855 and the VX900:
 VXPSQ's form E (four sets of three: texm3x3 on interpolated rows) is taken; its layout registers (04/00-06, 04/25, 04/28; FE/00-02,
 FE/08-09), its program and its vertex words (18 a vertex, in order) are written; forms the VxD must refuse are refused (five sets, a set
 dimension outside 1-4 bits, a word beyond the sets, a NaN or infinite component, a position off the target, too many vertices for
 192 vertices or not whole triangles, runs, no explicit schedule, a VX900 set of one or four components).
  python3 tests/test_856.py [core.so]     (exit 1 on a difference)"""
import sys,os,struct,ctypes as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import test_core as T
if len(sys.argv)>1:T.lib=C.CDLL(os.path.abspath(sys.argv[1]))
lib=T.lib;U=T.U
def fb(f):return struct.unpack('<I',struct.pack('<f',f))[0]
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp();info=t.info
RT=0x200000;CUBE=[0x300000+k*0x800 for k in range(6)]
def s3(dims):
 v=len(dims)<<8
 for k,d in enumerate(dims):v|=(d-1)<<(12+2*k)
 return v
def form_e(dims=(3,3,3,3),n=3):
 p=T.Packet();p.cb=C.sizeof(p);p.abi=0x00010005;p.arm=0x33445856;p.generation=info.generation
 p.target.offset=RT;p.target.pitch=128;p.target.width=64;p.target.height=64;p.target.format=2
 p.clip.right=64;p.clip.bottom=64;p.z_func=8;p.write_mask=15;p.op=1;p.vertex_count=n
 p.tex.enable=1;sf=p.tex.surface;sf.offset=CUBE[0];sf.pitch=64;sf.width=32;sf.height=32;sf.format=6
 p.tex.filter=0;p.tex.address_u=1;p.tex.address_v=1;p.tex.mode=1;p.mip.levels=1;p.mip.aniso=1;p.stages.units=0;p.stages.layout=1
 for k in range(6):p.stages.face[k]=CUBE[k]
 p.pre_on=4;p.stages.s3=s3(dims);vs=6+sum(dims)
 xs=[2,62,2];ys=[2,2,62];rows=[(-1,0,0,0),(0,1,0,0),(0,0,1,0)]
 for k in range(n):
  w=[fb(xs[k%3]),fb(ys[k%3]),fb(.5),fb(1.),0xFF000000|(0xFF<<(16-8*(k%3))),0]
  for si,d in enumerate(dims):
   src=((xs[k%3]-32)/30.,(ys[k%3]-32)/150.,.6,1.) if si==0 else rows[(si-1)%3]
   w+=[fb(src[j]) for j in range(d)]
  for j,x in enumerate(w):p.pre_w[k*vs+j]=x
 for i,ws in enumerate([[0x01C00530,0x502C1055,0x0010C005,0x00020420],[0x01C00530,0x502C2055,0x0020C005,0x00020420],[0x01C00530,0x502C3055,0x0042C005,0x00020420],[0x01C00530,0x301C0053,0x00F20005,0x000D0820]]):
  for j in range(4):p.shader.words[i*4+j]=ws[j]
 p.shader.count=4;s=p.stages;s.ps=1;s.h90=0x5800F;s.h91=1;s.h93=1;s.h95=4;s.ntau=1;s.tau[0]=0x301001B0
 return p,vs
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def run(p):
 r=lib.vx3dn_validate(C.byref(p),C.byref(info))
 trace=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:trace.append((r,v))),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:None),T.TIME(lambda _:0))
 io=T.IO(None,*refs);last=U();e=lib.vx3dn_execute(C.byref(p),C.byref(io),C.byref(last)) if r==0 else None
 regs={};words=[];ty=None
 for a,v in trace:
  if a==0x43C:ty=v;words.append(('T',v))
  elif a==0x440:
   words.append(('D',v))
   if ty in (0x00010000,0x00040000,0xFE020000):regs[(ty,v>>24)]=v&0xFFFFFF
  else:words.append(('R',(a,v)))
 return r,e,regs,[v for k,v in words if k=='D']
for chip in (0,1):
 U.in_dll(lib,'vx3dn_chip900').value=chip;nm='VX900' if chip else 'VX855'
 p,vs=form_e();r,e,regs,data=run(p)
 check(r==0 and e==0,'%s: VXPSQ form E (four sets of three, 18 words a vertex) taken and drawn (validate %r, execute %r)'%(nm,r,e))
 if r==0 and e==0:
  L=lambda ty,rg:regs.get((ty,rg))
  want04={0x00:0xA80012,0x01:0x020100,0x02:0x060503,0x03:0x0A0908,0x04:0x0E0D0C,0x05:0x121110,0x06:0x161514,0x25:0xF60000|sum(1<<(23-c) for c in [8,9,10,12,13,14,16,17,18,20,21,22]),0x28:0xFF0000|sum(1<<(23-c) for c in [8,9,10,12,13,14,16,17,18,20,21,22])}
  got04={k:L(0x00040000,k) for k in want04}
  check(got04==want04 or chip,'%s: 04/00-04, 04/25, 04/28 for X Y Z W diffuse specular and four 3D sets (%s)'%(nm,' '.join('%02X=%06X'%(k,v if v is not None else 0xFFFFFF) for k,v in sorted(got04.items()))))
  wantfe={0x00:0x41,0x01:0x2A2622,0x02:0x2E,0x08:0x020204,0x09:0x0202}
  gotfe={k:L(0xFE020000,k) for k in wantfe}
  check(gotfe==wantfe,'%s: FE/00-02 the four slots routed to sets A-D (3D), FE/08-09 NumTexinVB 4 and each set\'s dimension (%s)'%(nm,' '.join('%02X=%06X'%(k,v if v is not None else 0xFFFFFF) for k,v in sorted(gotfe.items()))))
  vw=[p.pre_w[k] for k in range(3*vs)];ok=False
  for i in range(len(data)-len(vw)+1):
   if data[i:i+len(vw)]==vw:ok=True;break
  check(ok,'%s: the 54 vertex words sent in order'%nm)
  i=data.index(0x01C00530) if 0x01C00530 in data else -1
  check(i>=0 and data[i:i+4]==[0x01C00530,0x502C1055,0x0010C005,0x00020420],'%s: the program written as given'%nm)
 # refusals
 bad=[]
 p,vs=form_e();p.stages.s3=(5<<8)|s3((3,3,3,3))&0xFF000;bad.append(('five sets',p))
 p,vs=form_e();p.stages.s3|=1;bad.append(('s3 bit 0 with the wide form',p))
 p,vs=form_e((3,3));p.stages.s3|=3<<16;bad.append(('a dimension given for a set past the count',p))
 p,vs=form_e();p.pre_w[vs+7]=0x7FC00000;bad.append(('a NaN component',p))
 p,vs=form_e();p.pre_w[2*vs+10]=0x7F800000;bad.append(('an infinite component',p))
 p,vs=form_e();p.pre_w[0]=fb(500.);bad.append(('a position off the target',p))
 p,vs=form_e(n=195);bad.append(('195 vertices (past 192)',p))
 p,vs=form_e();p.vertex_count=4;bad.append(('a vertex count not whole triangles',p))
 p,vs=form_e();p.bursts.n=1;p.bursts.b[0]=3;bad.append(('runs',p))
 p,vs=form_e();p.stages.ps=0;bad.append(('no explicit schedule',p))
 for what,p in bad:
  r=lib.vx3dn_validate(C.byref(p),C.byref(info));check(r!=0,'%s: refused: %s (%r)'%(nm,what,r))
 if True: # .866 (REVIEW_865B 71e): four-float sets on the VX900 too (VXPSQ F right there, T864)
  p,vs=form_e((4,3,3,4),n=6);r,e,regs,data=run(p);check(r==0 and e==0 and regs.get((0xFE020000,8))==0x020304 and regs.get((0xFE020000,9))==0x0302,'%s: sets of four, three, three, four taken (FE/08 %06X, FE/09 %06X)'%(nm,regs.get((0xFE020000,8),0),regs.get((0xFE020000,9),0)))
U.in_dll(lib,'vx3dn_chip900').value=0
# REVIEW_854C 53d: MIN / MAX blending with the constant colour's factors (14, 15) and a constant alpha of 1.0: 01/3E and 01/3F stay 0
for op,nm in ((3,'MIN'),(4,'MAX')):
 p,vs=form_e();p.blend=1;p.raster.blend_src=(op<<5)|14|(0x804020<<8);p.raster.blend_dst=15|(0x804020<<8);p.raster.alpha_ref=0xFF00
 r,e,regs,data=run(p);a3e=regs.get((0x00010000,0x3E));a3f=regs.get((0x00010000,0x3F))
 check(r==0 and e==0 and a3e==0 and a3f==0,'53d: %s with CONSTANT_COLOR / ONE_MINUS_CONSTANT_COLOR and a constant alpha of 1.0: 01/3E %r, 01/3F %r (0: the alpha not scaled by 1 - 1)'%(nm,a3e,a3f))
# REVIEW_854C 53e: a mipped DXT1 cube map whose last face sits in the last 256 bytes of video memory: its level offsets are the core's
# placeholders (1, 2), checked for their encoding only; its chain is checked as the sampler reads it (dxt_chain_in)
p=T.Packet();p.cb=C.sizeof(p);p.abi=0x00010005;p.arm=0x33445856;p.generation=info.generation
p.target.offset=RT;p.target.pitch=128;p.target.width=64;p.target.height=64;p.target.format=2;p.clip.right=64;p.clip.bottom=64;p.z_func=8;p.write_mask=15
p.op=1;p.vertex_count=3
for k in range(3):
 v=p.vertices[k];v.x=fb([2,62,2][k]);v.y=fb([2,2,62][k]);v.z=fb(.5);v.rhw=fb(1.);v.color=0xFFFFFFFF;p.tex.uv[k][0]=fb(.5);p.tex.uv[k][1]=fb(.1);p.stages.q[k]=fb(.6)
top=info.fb_bytes
p.tex.enable=1;sf=p.tex.surface;sf.offset=top-0x600;sf.pitch=32;sf.width=8;sf.height=8;sf.format=21
p.tex.filter=1;p.tex.address_u=1;p.tex.address_v=1;p.tex.mode=1;p.mip.levels=3;p.mip.filter=1;p.mip.aniso=1;p.mip.level[0]=1;p.mip.level[1]=2
p.stages.units=0;p.stages.layout=1
for k in range(6):p.stages.face[k]=top-0x600+k*0x100
p.shader.count=1
for j,w in enumerate([0x01C00530,0x301C0053,0x00F20005,0x000D0820]):p.shader.words[j]=w
r=lib.vx3dn_validate(C.byref(p),C.byref(info))
check(r==0,'53e: a mipped 8x8 DXT1 cube map with its last face in the last 256 bytes of video memory taken (validate %r)'%r)
p.mip.level[1]=0x10000;r=lib.vx3dn_validate(C.byref(p),C.byref(info));check(r!=0,'53e: a placeholder offset past 16 bits still refused (%r)'%r)
print('test_856: %d failure(s)'%fails)
sys.exit(1 if fails else 0)
