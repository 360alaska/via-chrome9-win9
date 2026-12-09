"""test_837.py (.837): the fixes of the advisor's MASTER_836D that the core library can show on the host, one test each.
A2: a DirectX 8 context (vx_d3d_soft_lost) is never lost by a refused packet: the packet is dropped and the call goes on."""
import sys,ctypes as C,unittest
U=C.c_uint32
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import test_core as T
lib=T.lib
class A2(unittest.TestCase):
 setUp=T.Contract.setUp
 def test_soft_lost(self):
  soft=C.c_uint32.in_dll(lib,'vx_d3d_soft_lost');drops=C.c_uint32.in_dll(lib,'vx_d3d_soft_drops');d0=drops.value
  lib.vx_d3d_submit_result.restype=C.c_uint32
  soft.value=1
  try:self.assertEqual(lib.vx_d3d_submit_result(C.byref(self.context),4,0),0)   # VX3DN_LOST: dropped
  finally:soft.value=0
  self.assertEqual(self.context.lost,0);self.assertEqual(drops.value,d0+1)
  self.assertEqual(lib.vx_d3d_submit_result(C.byref(self.context),4,0),0x887601C2) # a DirectX 7 context: lost, as before
  self.assertEqual(self.context.lost,1)
import struct
PSV=0xFFFF0101;PSE=0xFFFF
def PD(ty,n,m=0xF,mod=0):return 0x80000000|(ty<<28)|(m<<16)|mod|n
def PSRC(ty,n):return 0x80000000|(ty<<28)|(0xE4<<16)|n
class PS(unittest.TestCase):
 """C-1: a texcoord unit in third place takes slot C with its own set even when another unit shares it; the VxD takes the packet.
 C-2: a set-size skip is one format's: the next format is checked again. C-4: constants with no t register drawn (a stand-in unit 0)."""
 setUp=T.Contract.setUp;run_dp2=T.Contract.run_dp2;tri=T.Contract.tri
 def compile(self,tk):
  tok=(C.c_uint32*len(tk))(*tk);self.assertEqual(lib.vx_d3d_ps_compile(tok,len(tk),C.byref(self.context.ps)),1);self.context.ps[0]=1
 def test_c1_third_unit_shared_set(self):
  self.compile([PSV,66,PD(3,0),66,PD(3,1),64,PD(3,2),5,PD(0,0),PSRC(3,0),PSRC(3,1),2,PD(0,0),PSRC(0,0),PSRC(3,2),PSE])
  for k,(h,s) in enumerate(((5,0),(5,1),(0,1))):
   t=self.context.state.tss[k];t[0]=h;t[1]=4;t[2]=2;t[11]=s
  self.context.state.tss[3][1]=1
  vs=b''.join(struct.pack('<ffffI4f',x,y,0.5,1.0,0xffffffff,0.25,0.5,0.75,0.625) for x,y in ((8,8),(56,8),(8,56)))
  self.calls.clear();self.assertEqual(self.run_dp2(self.tri(),vs,stride=36,fvf=0x44|(2<<8)),(0,0));self.assertEqual(len(self.calls),1)
  p=self.calls[0];self.assertEqual((p.stages.units,p.stages.set[2]),(3,2),'unit 2 on slot C')
  self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0,'the VxD refuses it')
 def test_c2_skip_not_sticky(self):
  self.compile([PSV,64,PD(3,0),1,PD(0,0),PSRC(3,0),PSE])
  t=self.context.state.tss[0];t[0]=0;t[1]=1;t[11]=0;self.context.state.tss[1][1]=1
  v3=b''.join(struct.pack('<ffffI3f',x,y,0.5,1.0,0xffffffff,0.25,0.5,0.5) for x,y in ((8,8),(56,8),(8,56)))
  v2=b''.join(struct.pack('<ffffI2f',x,y,0.5,1.0,0xffffffff,0.25,0.5) for x,y in ((8,8),(56,8),(8,56)))
  # .877: a three-float set is drawn in the wide form (crd_wide; .837-.876 left it out); the two-float format after it goes back to the narrow form
  self.calls.clear();self.run_dp2(self.tri(),v3,stride=32,fvf=0x44|(1<<8)|(1<<16));self.assertEqual(len(self.calls),1,'a 3D set left out');self.assertEqual(self.calls[0].pre_on,4)
  self.calls.clear();self.run_dp2(self.tri(),v2,stride=28,fvf=0x44|(1<<8));self.assertEqual(len(self.calls),1,'the 2D set after it left out');self.assertNotEqual(self.calls[0].pre_on,4)
  self.calls.clear();self.run_dp2(self.tri(),v3,stride=32,fvf=0x44|(1<<8)|(1<<16));self.assertEqual(len(self.calls),1,'the 3D set again');self.assertEqual(self.calls[0].pre_on,4)
 def test_c4_constants_only(self):
  self.compile([PSV,4,PD(0,0),PSRC(1,0),PSRC(2,0),PSRC(2,1),PSE])
  self.assertEqual(self.context.ps[4],0x60000000)
  t=self.context.state.tss[0];t[0]=0;t[1]=1;self.context.state.tss[1][1]=1
  vs=b''.join(struct.pack('<ffffI',x,y,0.5,1.0,0xffffffff) for x,y in ((8,8),(56,8),(8,56)))
  self.calls.clear();self.assertEqual(self.run_dp2(self.tri(),vs,stride=20,fvf=0x44),(0,0));self.assertEqual(len(self.calls),1)
  p=self.calls[0];self.assertEqual((p.stages.ps,p.stages.ntau,p.stages.h90,p.stages.nkc),(1,0,0x58000,2))
  self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0)
class Cull(unittest.TestCase):
 """The engine's back-face cull (.837 A/B): switch 0 culls on the CPU; 1 sends both triangles with VX3DN_EXT_CULL | CCW under CULL_CCW
 (01/01 bit 7 and 04/23 bit 8 in the set-up and the burst); 2 the other winding; the VxD honours the bits whenever a packet carries them (.840; .837B ignored them with its switch off)."""
 setUp=T.Contract.setUp;run_dp2=T.Contract.run_dp2
 def tris(self):
  n=0
  for p in self.calls:
   if p.pre_on==2 and p.bursts.n:n+=(p.bursts.b[0]&0xFFFF)//3
   else:n+=p.vertex_count//3
  return n
 def draw(self,hw):
  sw=U.in_dll(lib,'vx_d3d_hwcull');sw.value=hw;self.context.state.rs[22]=3
  pre=U.in_dll(lib,'vx_d3d_prepack');ixp=U.in_dll(lib,'vx_d3d_ixpass');ixd=U.in_dll(lib,'vx_d3d_indexed')
  old=(pre.value,ixp.value,ixd.value);pre.value=1;ixp.value=1;ixd.value=1 # the board's defaults (as test_core's indexed tests)
  vb=T.vertices([(8,8),(56,8),(8,56),(60,60)])
  self.calls.clear()
  try:rc=self.run_dp2(T.cmd(26,2,struct.pack('<H',0)+struct.pack('<6H',0,1,2,0,2,1)),verts=vb)
  finally:sw.value=0;pre.value,ixp.value,ixd.value=old
  self.assertEqual(rc,(0,0));return self.calls
 def test_switch_off_cpu_culls(self):
  c=self.draw(0);self.assertEqual(self.tris(),1);self.assertFalse(any(p.ext.dither&0xC0000 for p in c))
 def test_switch_on_engine_culls(self):
  c=self.draw(1);self.assertEqual(self.tris(),2,'both triangles go to the engine')
  p=c[-1];self.assertEqual(p.ext.dither&0xC0000,0xC0000,'CULL and CCW under CULL_CCW')
  hw=U.in_dll(lib,'vx3dn_hwcull')
  self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0,'.837B: taken with the VxD switch off (drawn without the cull)')
  tr0=[];io0=T.IO(None,T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:tr0.append((r,v))),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:None),T.TIME(lambda _:0));l0=U()
  lib.vx3dn_execute(C.byref(p),C.byref(io0),C.byref(l0));self.assertIn(0x01CE15C0,[v for r,v in tr0 if r==0x440],'.840: the bits honoured whenever a packet carries them (the T&L no longer culls those draws on the CPU)')
  hw.value=1
  try:
   self.assertEqual(lib.vx3dn_validate(C.byref(p),C.byref(self.info)),0)
   trace=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:trace.append((r,v))),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:None),T.TIME(lambda _:0))
   io=T.IO(None,*refs);last=U();lib.vx3dn_execute(C.byref(p),C.byref(io),C.byref(last)) # (the host has no vertex area: the set-up is what is traced)
   w=[v for r,v in trace if r==0x440]
   self.assertIn(0x01CE15C0,w,'01/01 as XP T65 under CULL_CCW: bit 7 in the set-up')
   # the burst head's 04/23 bit 8: on a plain triangle packet given the bits (the core sends them on indexed packets only)
   self.calls.clear();self.context.state.rs[22]=1;self.assertEqual(self.run_dp2(T.Contract.tri(self)),(0,0));q=self.calls[0];q.ext.dither|=0xC0000
   self.assertEqual(lib.vx3dn_validate(C.byref(q),C.byref(self.info)),0)
   trace.clear();self.assertEqual(lib.vx3dn_execute(C.byref(q),C.byref(io),C.byref(last)),0)
   self.assertTrue(any(v>>24==0x23 and (v&0xFFFF)==0xCF02 for r,v in trace if r==0x440),'04/23 = CF02 (XP T65)')
  finally:hw.value=0
 def test_switch_2_other_winding(self):
  c=self.draw(2);self.assertEqual(c[-1].ext.dither&0xC0000,0x40000)
 def test_points_carry_no_cull(self):
  sw=U.in_dll(lib,'vx_d3d_hwcull');sw.value=1;self.context.state.rs[22]=3
  try:self.calls.clear();self.assertEqual(self.run_dp2(T.cmd(1,1,struct.pack('<HH',3,0))),(0,0))
  finally:sw.value=0
  for p in self.calls:self.assertEqual(p.ext.dither&0xC0000,0)
class Units(unittest.TestCase):
 """E T1: a texture unit no instruction reads (SELECTARG1 TEX1 after MODULATE TEX0) is not given a TAU unit."""
 setUp=T.Contract.setUp;run_dp2=T.Contract.run_dp2;tri=T.Contract.tri
 def test_unread_unit_dropped(self):
  d0=U.in_dll(lib,'vx_d3d_unit_drops').value
  t=self.context.state.tss;t[0][0]=5;t[0][1]=4;t[0][2]=2;t[0][3]=0;t[0][11]=0;t[1][0]=5;t[1][1]=2;t[1][2]=2;t[1][11]=1;t[2][1]=1
  t[0][4]=2;t[0][5]=0;t[1][4]=2;t[1][5]=2 # alpha: stage 0 the diffuse, stage 1 its texture: texture 0 read by nothing kept
  vs=b''.join(struct.pack('<ffffI4f',x,y,0.5,1.0,0xffffffff,0.25,0.5,0.75,0.625) for x,y in ((8,8),(56,8),(8,56)))
  self.calls.clear();self.assertEqual(self.run_dp2(self.tri(),vs,stride=36,fvf=0x44|(2<<8)),(0,0))
  self.assertEqual(len(self.calls),1);p=self.calls[0]
  self.assertEqual(U.in_dll(lib,'vx_d3d_unit_drops').value,d0+1);self.assertEqual(p.stages.units,0,'one unit (0: the texture alone): the second stage'"'"'s')
if __name__=='__main__':
 r=unittest.main(exit=False,verbosity=1).result;print('test_837: %d failure(s)'%(len(r.failures)+len(r.errors)));sys.exit(1 if r.failures or r.errors else 0)
