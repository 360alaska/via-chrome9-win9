"""test_ps3set.py (.833): a pixel shader reading three textures on three coordinate sets (VXDX8 VS 19p, nothing drawn on every chip from
.830 to .832: the core gave unit 2 set C, the VxD's packet test refused set C under a pixel program). The packet must pass the VxD's
test and carry set C's S and T in the 12-word vertex; with unit 2 on set 1 the 10-word vertex as before; a dependent read on unit 2
(the bump programs) is not given set C."""
import sys,struct,ctypes as C,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import test_core as T
lib=T.lib
PSV=0xFFFF0101;PSE=0xFFFF
def PD(ty,n,m=0xF,mod=0):return 0x80000000|(ty<<28)|(m<<16)|mod|n
def PSRC(ty,n):return 0x80000000|(ty<<28)|(0xE4<<16)|n
TK3=[PSV,66,PD(3,0),66,PD(3,1),66,PD(3,2),2,PD(0,0),PSRC(3,0),PSRC(3,1),2,PD(0,0),PSRC(0,0),PSRC(3,2),PSE]
class Ps3(unittest.TestCase):
 setUp=T.Contract.setUp;run_dp2=T.Contract.run_dp2;tri=T.Contract.tri
 def draw(self,sets):
  tok=(C.c_uint32*len(TK3))(*TK3);self.assertEqual(lib.vx_d3d_ps_compile(tok,len(TK3),C.byref(self.context.ps)),1);self.context.ps[0]=1
  for k in range(3):
   t=self.context.state.tss[k];t[0]=5;t[1]=4;t[2]=2;t[3]=1;t[4]=2;t[5]=2;t[11]=sets[k]
  self.context.state.tss[3][1]=1
  vs=b''.join(struct.pack('<ffffI6f',x,y,0.5,1.0,0xffffffff,0.25,0.5,0.25,0.5,0.75,0.625) for x,y in ((8,8),(56,8),(8,56)))
  self.calls.clear();self.assertEqual(self.run_dp2(self.tri(),vs,stride=44,fvf=0x44|(3<<8)),(0,0));self.assertEqual(len(self.calls),1)
  p=self.calls[0];tr=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:tr.append(v)),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:None),T.TIME(lambda _:0))
  self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0,'the VxD refuses the packet')
  io=T.IO(None,*refs);last=T.U();self.assertEqual(lib.vx3dn_execute(C.byref(p),C.byref(io),C.byref(last)),0)
  return p,tr
 def test_three_sets(self):
  p,tr=self.draw((0,1,2))
  self.assertIn(0xA8000C,tr);self.assertEqual(tr.count(0x3F400000),3);self.assertEqual(tr.count(0x3F200000),3) # set C's S 0.75, T 0.625, each vertex
 def test_unit2_on_set1(self):
  p,tr=self.draw((0,1,1))
  self.assertEqual(tr.count(0x3F200000),0) # set C not sent (unit 2 reads set 1's slot)
class Bem(unittest.TestCase):
 """.833: texbem t1, t0 drawn as the bump program: the packet passes the VxD's test, carries stage 1's matrix in c11 (M00 M10 M01 M11)
 and the TAU words, and puts unit 1 on slot B even when both stages use set 0"""
 setUp=T.Contract.setUp;run_dp2=T.Contract.run_dp2;tri=T.Contract.tri
 def test_texbem(self):
  tk=[PSV,66,PD(3,0),67,PD(3,1),PSRC(3,0),1,PD(0,0),PSRC(3,1),PSE];tok=(C.c_uint32*len(tk))(*tk)
  self.assertEqual(lib.vx_d3d_ps_compile(tok,len(tk),C.byref(self.context.ps)),1);self.context.ps[0]=1
  f=lambda x:struct.unpack('<I',struct.pack('<f',x))[0]
  t=self.context.state.tss[0];t[0]=11;t[1]=4;t[11]=0
  t=self.context.state.tss[1];t[0]=5;t[1]=4;t[11]=0;t[7]=f(1.0);t[8]=f(0.25);t[9]=f(-0.5);t[10]=f(2.0)
  self.context.state.tss[2][1]=1
  vs=b''.join(struct.pack('<ffffI2f',x,y,0.5,1.0,0xffffffff,0.25,0.5) for x,y in ((8,8),(56,8),(8,56)))
  self.calls.clear();self.assertEqual(self.run_dp2(self.tri(),vs,stride=28,fvf=0x44|(1<<8)),(0,0));self.assertEqual(len(self.calls),1)
  p=self.calls[0];self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0)
  st=p.stages;self.assertEqual((st.ps,st.ntau,st.tau[0],st.tau[1],st.h95),(1,2,0x201001B0,0x311001B1,2))
  self.assertEqual(st.kc_reg[0],11);self.assertEqual(list(st.kc[0]),[f(1.0),f(-0.5),f(0.25),f(2.0)])
  self.assertEqual(st.set[1],1,'unit 1 on slot B')
class Coord(unittest.TestCase):
 """.836: texcoord t1 and texkill t1 with no texture on stage 1: unit 1 is a coordinate unit on slot B carrying stage 1's own set, given
 unit 0's surface (nothing is sampled); the packet passes the VxD's test (texcoord refused on the VX900, where reading a set in the ALU is
 not proven); a 3D set on that slot is left out, never drawn wrong"""
 setUp=T.Contract.setUp;run_dp2=T.Contract.run_dp2;tri=T.Contract.tri
 def draw(self,tk,fvf_sizes=0):
  tok=(C.c_uint32*len(tk))(*tk);self.assertEqual(lib.vx_d3d_ps_compile(tok,len(tk),C.byref(self.context.ps)),1);self.context.ps[0]=1
  t=self.context.state.tss[0];t[0]=5;t[1]=4;t[11]=0
  t=self.context.state.tss[1];t[0]=0;t[1]=1;t[11]=1
  if fvf_sizes:vs=b''.join(struct.pack('<ffffI2f3f',x,y,0.5,1.0,0xffffffff,0.25,0.5,0.75,-0.5,0.5) for x,y in ((8,8),(56,8),(8,56)));stride=40
  else:vs=b''.join(struct.pack('<ffffI2f2f',x,y,0.5,1.0,0xffffffff,0.25,0.5,0.75,-0.5) for x,y in ((8,8),(56,8),(8,56)));stride=36
  self.calls.clear();self.assertEqual(self.run_dp2(self.tri(),vs,stride=stride,fvf=0x44|(2<<8)|fvf_sizes),(0,0))
  return self.calls
 def check(self,tk,tau1):
  calls=self.draw(tk);self.assertEqual(len(calls),1);p=calls[0];st=p.stages
  self.assertEqual((st.ps,st.units,st.set[1]),(1,2,1),'unit 1 on slot B')
  self.assertEqual(st.unit[0].surface.offset,p.tex.surface.offset,"unit 0's surface")
  return p
 def test_texkill_taken(self):
  # .858 (REVIEW_857B 56a, 56b): texkill t1 after tex t0 (3DMark's shader 3) taken on every chip: the TEXKILL word, and the VxD takes the
  # packet as the VX855 and as the VX900 (.850-.857 refused it on the VX900)
  p=self.check([PSV,66,PD(3,0),65,PD(3,1),1,PD(0,0),PSRC(3,0),PSE],0)
  self.assertEqual((p.stages.ntau,p.stages.tau[1]),(2,0x304011B1))
  chip=C.c_uint32.in_dll(lib,'vx3dn_chip900');old=chip.value
  try:
   for c in (0,1):chip.value=c;self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0)
  finally:chip.value=old
 def test_texcoord(self):
  p=self.check([PSV,66,PD(3,0),64,PD(3,1),5,PD(0,0),PSRC(3,0),PSRC(3,1),PSE],0)
  self.assertEqual((p.stages.ntau,p.stages.h90),(1,0x18002))
  self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0)
  chip=C.c_uint32.in_dll(lib,'vx3dn_chip900');old=chip.value;chip.value=1
  try:self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0,'the VX900 refuses it (.836: taken on every chip; VXDX8 decides)')
  finally:chip.value=old
 def test_no_texture(self):
  # 3DMark 2001's ocean: texcoord t0; mov r0, t0 with no texture: unit 0 a stand-in surface, no TAU word, the program started in the ALU
  tk=[PSV,64,PD(3,0),1,PD(0,0),PSRC(3,0),PSE];tok=(C.c_uint32*len(tk))(*tk)
  self.assertEqual(lib.vx_d3d_ps_compile(tok,len(tk),C.byref(self.context.ps)),1);self.context.ps[0]=1
  t=self.context.state.tss[0];t[0]=0;t[1]=1;t[11]=0;self.context.state.tss[1][1]=1
  vs=b''.join(struct.pack('<ffffI2f',x,y,0.5,1.0,0xffffffff,0.25,0.5) for x,y in ((8,8),(56,8),(8,56)))
  self.calls.clear();self.assertEqual(self.run_dp2(self.tri(),vs,stride=28,fvf=0x44|(1<<8)),(0,0));self.assertEqual(len(self.calls),1)
  p=self.calls[0];st=p.stages
  self.assertEqual((st.ps,st.ntau,st.h90,p.tex.enable,p.tex.surface.width,p.tex.surface.pitch),(1,0,0x58001,1,8,32))
  self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0)
 def test_3d_set_wide(self): # .877 (XPSPEC T21, VIA's XP draws it): a texcoord unit on a TEXCOORDSIZE3 set is drawn in the wide form (.836-.876 left it out)
  c=self.draw([PSV,66,PD(3,0),64,PD(3,1),5,PD(0,0),PSRC(3,0),PSRC(3,1),PSE],fvf_sizes=1<<18)
  self.assertEqual(len(c),1);p=c[0]
  self.assertEqual((p.pre_on,(p.stages.s3>>8)&15,(p.stages.s3>>12)&3,(p.stages.s3>>14)&3),(4,2,1,2))
  self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0)
if __name__=='__main__':
 r=unittest.main(exit=False,verbosity=1).result;print('test_ps3set: %d failure(s)'%(len(r.failures)+len(r.errors)));sys.exit(1 if r.failures or r.errors else 0)
