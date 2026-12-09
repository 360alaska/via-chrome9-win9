#!/usr/bin/env python3
"""test_879.py (.879): XP's T28, the water with three textures (tex t0; texbem t1, t0; tex t2; mul r0, t1, t2), compiled to VIA's
words as captured on XP in T878 (XPSPEC v1.5), on the host; and the T&L's three-slot form of it.
  python3 tests/test_879.py     (exit 1 on a difference)"""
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
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp();info=t.info
# XPSPEC T28's tokens exactly as XP's runtime took them (XPSPEC.TXT, T878)
T28_TOK=[0xFFFF0101,0x00000042,0xB00F0000,0x00000043,0xB00F0001,0xB0E40000,0x00000042,0xB00F0002,0x00000005,0x800F0000,0xB0E40001,0xB0E40002,PSE]
# VIA's words (T28.RNG, 43C burst 20030000): the program, then the set-up (01/90-9B burst) and the TAU (21030000)
T28=[0x00C10640,0x40091064,0x00F00006,0x00000C20, 0x020C0640,0x400916A4,0x00300022,0x00000460, 0x0140B6D0,0x30201053,0x00F20005,0x00000820]
T28_TAU=[0x301001B0,0x321121B2,0x311011B1]
def draw(tok,nsets=3,fvfsz=None):
 t.setUp()
 a=(C.c_uint32*len(tok))(*tok);rr=lib.vx_d3d_ps_compile(a,len(tok),C.byref(t.context.ps))
 if rr!=1:return None,rr
 t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
 for k in range(4):t.context.state.tss[k][0]=[7,5,7,5][k]
 t.context.state.tss[0][1]=4
 for j,v in zip((7,8,9,10),(0.5,0.25,-0.25,0.75)):t.context.state.tss[1][j]=struct.unpack('<I',struct.pack('<f',v))[0]
 vb=b''.join(struct.pack('<4fI%df'%(2*nsets),x,y,.5,1.,0xFFFFFFFF,*[.1*(i+1) for i in range(2*nsets)]) for x,y in ((8,8),(56,8),(8,56)))
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=20+8*nsets,fvf=0x44|(nsets<<8))
 return list(t.calls),rc
for nsets in (3,4):
 calls,rc=draw(T28_TOK,nsets);ok=calls is not None and len(calls)==1
 check(ok,'T28 (%d coordinate sets): compiled and drawn (%r)'%(nsets,rc))
 if not ok:continue
 p=calls[0];w=list(p.shader.words[:p.shader.count*4])
 diff=[i for i in range(12) if i>=len(w) or (w[i]!=T28[i] and not (i==11 and w[i]^T28[i]==0x1000))] # (the output's saturate bit, w3 bit 12: as test_877 takes T18's last word)
 check(p.shader.count==3 and not diff,'T28: VIA\'s words (differ at %s: %s)'%(diff,['%08X'%w[i] for i in diff if i<len(w)]))
 st=(p.stages.units,p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.ntau,list(p.stages.tau)[:3])
 check(st==(3,0x18000,7,6,2,3,T28_TAU),'T28: VIA\'s set-up (3 units, 01/90 18000, 91 7, 93 6, 95 2, three TAU words %s; got %s)'%(['%08X'%x for x in T28_TAU],
       (st[0],'%X'%st[1],'%X'%st[2],'%X'%st[3],'%X'%st[4],st[5],['%08X'%x for x in st[6]])))
 kc={p.stages.kc_reg[k]:[struct.unpack('<f',struct.pack('<I',p.stages.kc[k][j]))[0] for j in range(4)] for k in range(p.stages.nkc)}
 check(kc.get(17)==[0.5,0.75,0.25,-0.25],'T28: stage 1\'s matrix in c17 as VIA reads it (M00, M11, M01, M10; got %s)'%kc.get(17))
 check(p.pre_on==4 and ((p.stages.s3>>8)&15)==3,'T28: the wide form, three slots of two (pre.on %d, slots %d)'%(p.pre_on,(p.stages.s3>>8)&15))
 check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'T28: the VxD takes the packet')
# the four-texture water (VIA's T18) unchanged: its word 1 has no C last-read mark (000C0640)
T18_TOK=[0xFFFF0101,0x42,0xB00F0000,0x43,0xB00F0001,0xB0E40000,0x42,0xB00F0002,0x42,0xB00F0003,5,0x800F0000,0xB0E40001,0xB0E40002,2,0x800F0000,0x80E40000,0xB0E40003,PSE]
calls,rc=draw(T18_TOK,4)
if calls is None or len(calls)!=1:print('   T18: rc %r, calls %r'%(rc,calls))
check(calls is not None and len(calls)==1 and calls[0].shader.words[4]==0x000C0640 and calls[0].stages.ntau==4 and calls[0].stages.h91==0xF,'T18 (four textures) unchanged: word 4 000C0640, four TAU words, 91 F')
# the second review: r12's (the program's r0's) C read in the bump coordinate word is its last read only when nothing after reads r0
W3=[0xFFFF0101,0x42,0xB00F0000,0x43,0xB00F0001,0xB0E40000,0x42,0xB00F0002];W4=W3+[0x42,0xB00F0003];BM=[0xFFFF0101,0x42,0xB00F0000,0x43,0xB00F0001,0xB0E40000]
V0=0x90E40000;V1=0x90E40001
for name,tok,wi,want in (
  ('three textures, mul r0, t1, t2; add r0, r0, t1',W3+[5,0x800F0000,0xB0E40001,0xB0E40002,2,0x800F0000,0x80E40000,0xB0E40001,PSE],4,0x000C0640),
  ('three textures, mul r0, t1, t2; mul r0, r0, v0',W3+[5,0x800F0000,0xB0E40001,0xB0E40002,5,0x800F0000,0x80E40000,V0,PSE],4,0x000C0640),
  ('four textures, mad r0, t1, t2, t3',W4+[4,0x800F0000,0xB0E40001,0xB0E40002,0xB0E40003,PSE],4,0x020C0640),
  ('texbem, mul r0, t1, v0; add r0, r0, v1',BM+[5,0x800F0000,0xB0E40001,V0,2,0x800F0000,0x80E40000,V1,PSE],4,0x000C06C0),
  ('texbem, mov r0, t1 (XP\'s T16)',BM+[1,0x800F0000,0xB0E40001,PSE],4,0x020C06C0)):
 calls,rc=draw(tok,4)
 got=calls[0].shader.words[wi] if calls else None
 check(got==want,'r12\'s last-read mark: %s: word %d %s (got %s, rc %r)'%(name,wi,'%08X'%want,'%08X'%got if got is not None else None,rc))
# refused: t2 loaded and never read (its TAU result never released); t0 read (its du dv); t3 read without being loaded
calls,rc=draw([0xFFFF0101,0x42,0xB00F0000,0x43,0xB00F0001,0xB0E40000,0x42,0xB00F0002,1,0x800F0000,0xB0E40001,PSE])
check(calls is None,'the water with t2 loaded and not read: refused')
calls,rc=draw([0xFFFF0101,0x42,0xB00F0000,0x43,0xB00F0001,0xB0E40000,0x42,0xB00F0002,5,0x800F0000,0xB0E40000,0xB0E40002,PSE])
check(calls is None,'the three-texture water reading t0: refused (its du dv)')
calls,rc=draw([0xFFFF0101,0x42,0xB00F0000,0x43,0xB00F0001,0xB0E40000,0x42,0xB00F0002,5,0x800F0000,0xB0E40001,0xB0E40003,PSE])
check(calls is None,'the three-texture water reading t3 (never loaded): refused')
# under the driver's T&L: XYZ | DIFFUSE | TEX3 (2 / 2 / 2) and TEX4 (2 / 2 / 2 / 2) through the T&L, identity matrices (XPSPEC T31's shape with three textures)
Tn=U.in_dll(lib,'vx_d3d_tnl')
I16=bytes(struct.pack('<16f',*[1.0 if k%5==0 else 0.0 for k in range(16)]))
XF=T.cmd(36,3,b''.join(struct.pack('<I',q)+I16 for q in (1,2,3)));VP=T.cmd(28,1,struct.pack('<4I',0,0,64,64))
def tl(tok,nsets):
 t.setUp()
 a=(C.c_uint32*len(tok))(*tok);rr=lib.vx_d3d_ps_compile(a,len(tok),C.byref(t.context.ps))
 if rr!=1:return None,rr
 t.context.ps[0]=1
 for k in range(8):
  q=t.context.state.tss[k];q[0]=0;q[1]=1;q[11]=k;q[24]=0
 for k in range(4):t.context.state.tss[k][0]=[7,5,7,5][k]
 t.context.state.tss[0][1]=4
 for j,v in zip((7,8,9,10),(0.5,0.25,-0.25,0.75)):t.context.state.tss[1][j]=struct.unpack('<I',struct.pack('<f',v))[0]
 vb=b''.join(struct.pack('<3fI%df'%(2*nsets),x,y,.5,0xFFFFFFFF,*[.1*(i+1) for i in range(2*nsets)]) for x,y in ((-.5,-.5),(.5,-.5),(-.5,.5)))
 Tn.value=1
 try:t.calls.clear();rc=t.run_dp2(VP+XF+T.rs((137,0))+t.tri(),vb,stride=16+8*nsets,fvf=0x002|0x040|(nsets<<8))
 finally:Tn.value=0
 return list(t.calls),rc
for nsets in (3,4):
 calls,rc=tl(T28_TOK,nsets);ok=bool(calls)
 check(ok,'T28 under the driver\'s T&L (TEX%d of two floats): drawn (%r)'%(nsets,rc))
 if ok:
  p=calls[0]
  check(p.pre_on==4 and ((p.stages.s3>>8)&15)==3 and p.stages.ntau==3,'T28 under the T&L: the wide form, three slots, three TAU words')
  w=[round(struct.unpack('<f',struct.pack('<I',x))[0],3) for x in list(p.pre_w[:12])[6:12]]
  check(w==[.1,.2,.3,.4,.5,.6],'T28 under the T&L: each vertex carries sets 0-2 as sent (%s)'%w)
  check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'T28 under the T&L: the VxD takes the packet')
print('test_879: %d failure(s)'%fails)
sys.exit(1 if fails else 0)
