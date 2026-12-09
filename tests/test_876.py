#!/usr/bin/env python3
"""test_876.py (.876): pixel-shader ops from VIA's words, the reviews' items, speed items on the host.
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
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
 for k in range(nst):t.context.state.tss[k][0]=7 if k==0 else 5
 t.context.state.tss[0][1]=4
 vb=b''.join(struct.pack('<4fI4f',x,y,.5,1.,0xFFFFFFFF,.25,.5,.75,.25) for x,y in ((8,8),(56,8),(8,56)))
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=36,fvf=0x44|(2<<8))
 return list(t.calls),rc
# texreg2ar / texreg2gb (VIA's T08 / T09): tex t0; texreg2xx t1, t0; mov r0, t1
for op,tau1,nm in ((69,0x31100C01,'texreg2ar (T08)'),(70,0x311006A1,'texreg2gb (T09)')):
 calls,rc=draw([PSV,66,PD(3,0),op,PD(3,1),PS_(3,0),1,PD(0,0),PS_(3,1),PSE])
 ok=calls is not None and len(calls)==1
 check(ok,'%s: compiled and drawn (%r)'%(nm,rc))
 if ok:
  p=calls[0];w=list(p.shader.words[:p.shader.count*4])
  want=[0x01C00530,0x301C0053,0x00F00005,0x000D0420,0x01C00530,0x301C0053,0x00F20005,0x000D0820]
  diff=[i for i in range(8) if i<len(w) and w[i]!=want[i] and not (i==7 and w[i]^want[i]==0x1000)]
  check(p.shader.count==2 and not diff,'%s: VIA\'s two words (MOV T0, r0; MOV oC0, r0; differ at %s; got %s)'%(nm,diff,['%08X'%x for x in w]))
  check((p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.ntau,p.stages.tau[0],p.stages.tau[1])==(0x18000,1,3,1,2,0x201001B0,tau1),
        '%s: VIA\'s set-up (01/90 18000, 91 1, 93 3, 95 1, TAU 201001B0 %08X; got %X %X %X %X %d %08X %08X)'%(nm,tau1,p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.ntau,p.stages.tau[0],p.stages.tau[1]))
  check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'%s: the VxD takes the packet'%nm)
 calls,rc=draw([PSV,66,PD(3,0),op,PD(3,1),PS_(3,0),2,PD(0,0),PS_(3,1),PS_(3,0),PSE])
 check(calls is None,'%s: t0 read after it: refused (r0 holds t1\'s texel)'%nm)
 calls,rc=draw([PSV,66,PD(3,0),op,PD(3,1),PS_(3,0),1,PD(0,0),PS_(1,0),PSE])
 check(calls is None,'%s: t1 never read: refused (the TAU\'s load never released, as texbem)'%nm)
# texm3x2pad / texm3x2tex (VIA's T11): tex t0; texm3x2pad t1, t0_bx2; texm3x2tex t2, t0_bx2; mov r0, t2
T11=[0x00962490,0x30140924,0x00F00005,0x00002C20, 0x00962490,0x30140924,0x00F00005,0x00002C60, 0x01C00530,0x4000C054,0x0012C105,0x00020C20,
     0x01C00530,0x4020D054,0x0022C205,0x00020C20, 0x01C00530,0x401C0053,0x00F20C06,0x000D0420, 0x01C00530,0x301C0053,0x00F20005,0x000D0820]
def draw_m2(md):
 t.setUp()
 tk=[PSV,66,PD(3,0),71,PD(3,1),PS_(3,0,md=md),72,PD(3,2),PS_(3,0,md=md),1,PD(0,0),PS_(3,2),PSE]
 a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
 if rr!=1:return None,rr
 t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
 t.context.state.tss[0][0]=7;t.context.state.tss[0][1]=4;t.context.state.tss[2][0]=5
 vb=b''
 for x,y in ((8,8),(56,8),(8,56)):
  vb+=struct.pack('<4fI2f',x,y,.5,1.,0xFFFFFFFF,0.25,0.5)
  for rw in ((0.5,0,0),(0,0.5,0)):vb+=struct.pack('<3f',*rw)
 fvf=0x44|(3<<8)|(1<<18)|(1<<20)
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=16+4+8+24,fvf=fvf)
 return list(t.calls),rc
for md,nm in ((4,'t0_bx2'),(0,'t0 plain')):
 calls,rc=draw_m2(md);ok=calls is not None and len(calls)==1
 check(ok,'texm3x2tex (%s): compiled and drawn (%r)'%(nm,rc))
 if ok:
  p=calls[0];w=list(p.shader.words[:p.shader.count*4])
  if md==4:
   diff=[i for i in range(24) if w[i]!=T11[i] and not (i==23 and w[i]^T11[i]==0x1000)]
   check(p.shader.count==6 and not diff,'texm3x2tex (t0_bx2): VIA\'s T11 words (differ at %s)'%diff)
  check((p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.tau[0],p.stages.tau[1],p.stages.c22)==(0x18006,1,3,0x10,0x201001B0,0x311001B1,1 if md else 0),
        'texm3x2tex (%s): VIA\'s set-up, unit 1 from slot 0 (got %X %X %X %X %08X %08X c22 %d)'%(nm,p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.tau[0],p.stages.tau[1],p.stages.c22))
  check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'texm3x2tex (%s): the VxD takes the packet (slots 1, 2 by 01/90 bits; slot 0 the ALU\'s)'%nm)
check('ul[u-1]!=VX3DN_LAYOUT_CUBE){vx_d3d_ps_stat[1]++;vx_d3d_ps_stat[2]=12;' not in rd('src','vx_d3d_core.c'),'.876: spec / vspec / texm3x2tex take a flat or volume texture (the cube-only rule gone: VIA\'s true reflection)')
# S51: stretch_body's source row by steps (vx855_2d.c), against the divide for every top / dy / ky / height in a range
d2=rd('src','vx855_2d.c');ok=('for(y=r.top;y<r.bottom;y++,(inc&&++rr==r.ky)?(rr=0,rq++):0)' in d2 and 'rowsrc=inc?rq:(uint32_t)((int32_t)y-sdy)/r.ky;' in d2) or \
   ('for(y=r.top;y<r.bottom;y++,(++rr==r.ky)?(rr=0,rq++):0)' in d2 and 'rowsrc=rq;' in d2) # .900 (R10-383): str_valid refuses a top above dy: always by steps
for top in range(0,40,3):
 for dy in range(-5,30,4):
  for ky in range(1,9):
   inc=top>=dy;rq=rr=0
   if inc:rq=(top-dy)//ky;rr=(top-dy)-rq*ky
   for y in range(top,top+50):
    got=rq if inc else ((y-dy)&0xFFFFFFFF)//ky
    if got!=((y-dy)&0xFFFFFFFF)//ky:ok=False
    if inc:
     rr+=1
     if rr==ky:rr=0;rq+=1
check(ok,'S51: the stretch\'s source row by steps equals the divide (every top, dy, ky tried)')
print('test_876: %d failure(s)'%fails);sys.exit(1 if fails else 0)
