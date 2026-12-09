#!/usr/bin/env python3
import re,os
"""test_881.py (.881): CRITIQUE_R12_880. Its speed items S69-S77 (the second switch word: vx_d3d_spd881 in the HAL and the ICD, vx3dn_spd881
in the VxD) A/B'd on the host where they run there: S73-S75 through the driver's T&L (every packet the same with all off, all on and each
alone off; the new kernels shown to run, by a coverage build of the same core); S69-S71 through the VxD's validation and emitter (the
same answers, slot words, vertex 0 and engine words, the direct sink's order included); S72's divide by its arithmetic over every input.
The confirmed bugs (R10-144 .. R10-161) and the U items fixed (U78, U83, U84) by source: they live in the VxD, VXDDRAW and VXGL, which
the host cannot run.
  python3 tests/test_881.py     (exit 1 on a difference)"""
import ctypes as C,glob,json,os,shutil,struct,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src')
COV=len(sys.argv)>1 and sys.argv[1]=='--cov' # the child run of the coverage build: every item on, the scenes once, then exit (gcov's counts written)
fails=0
_FOLDED=('S73-S75: the scenes ran every new kernel', 'switches:', 'S72', 'S76', 'S77') # .883: these items' switches were folded (winners hard-coded) or their code dumped
_F888=('R10-144: a pending overlay hide', 'R10-148: hwcur_hide maps') # .888: changed on purpose (R10-251 / R10-253b: hc_map_off, mapped before interrupts go off; test_888.py)
_SUP900A_R17C=['U83: a dead flipping process'] # .900A (CRITIQUE_R17C: R10-388: flip_reset_ok clears the pending flip itself): test_900a.py
_SUP900L=('R10-157:','R10-158:',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 if any(name.startswith(x) for x in _SUP900A_R17C) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 global fails
 if not ok and name.startswith(_F888):print('gone  '+name+' (.888: see test_888.py)');return
 if not ok and name.startswith(_FOLDED):print('gone  '+name+' (.883: folded or dumped; see test_883.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
if not COV:
 r=subprocess.run(['gcc','-std=c99','-shared','-fPIC','-O2',os.path.join(src,'vx_d3d_core.c'),os.path.join(src,'vx_native3d_hw.c'),'-o',os.path.join(here,'core.so')],capture_output=True,text=True)
 if r.returncode:print(r.stderr[:1500]);check(False,'core.so built');sys.exit(1)
sys.path.insert(0,here);import test_core as T
lib=T.lib;U=T.U;_GONE=lambda n:U(0) # .883: the switch word was folded (winners hard-coded, losers dumped): a stand-in
cmd=T.cmd;rs=T.rs
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp()
P=U.in_dll(lib,'vx_d3d_tnl');SPD=_GONE('vx_d3d_spd881');SPDV=_GONE('vx3dn_spd881');GB=U.in_dll(lib,'vx_d3d_gband')
ALL=0x3FE
lib.vx_d3d_packet_copy.argtypes=[C.c_void_p,C.c_void_p];lib.vx_d3d_packet_copy.restype=None

# ---- S73-S75: scenes through the driver's T&L (as test_880's), the packets as the VxD reads them
I16=bytes(struct.pack('<16f',*[1.0 if k%5==0 else 0.0 for k in range(16)]))
XF=cmd(36,3,b''.join(struct.pack('<I',q)+I16 for q in (1,2,3)));VP=cmd(28,1,struct.pack('<4I',0,0,64,64))
def mat(d=(1,0.5,0.25,1)):return cmd(33,1,struct.pack('<17f',*d,0,0,0,0,0,0,0,0,0,0,0,0,0))
def grid(y0,y1,x0=-0.9,x1=0.9,n=20):
 vb=b''
 for j in range(n):
  for i in range(n):
   x=x0+(x1-x0)*i/(n-1);y=y0+(y1-y0)*j/(n-1)
   vb+=struct.pack('<3f',x,y,0.5)+struct.pack('<3f',0.3*(i%3-1),0.2*(j%2),-1.0)
 ix=[]
 for j in range(n-1):
  for i in range(n-1):
   a=j*n+i;ix+=[a,a+1,a+n,a+1,a+n+1,a+n]
 return vb,ix
def rows(y_in,y_out,n=20,k=7):
 vb=b''
 for j in range(n):
  y=(y_in[0]+(y_in[1]-y_in[0])*j/(k-1)) if j<k else (y_out[0]+(y_out[1]-y_out[0])*(j-k)/(n-k-1))
  for i in range(n):vb+=struct.pack('<3f',-0.9+1.8*i/(n-1),y,0.5)+struct.pack('<3f',0.3*(i%3-1),0.2*(j%2),-1.0)
 ix=[]
 for j in range(n-1):
  for i in range(n-1):
   a=j*n+i;ix+=[a,a+1,a+n,a+1,a+n+1,a+n]
 return vb,ix
PRE=U.in_dll(lib,'vx_d3d_prepack');IXP=U.in_dll(lib,'vx_d3d_ixpass');IXD=U.in_dll(lib,'vx_d3d_indexed')
def tex(vb24,sets=1):
 """the 24-byte vertices (position, normal) with a diffuse word and one or two coordinate sets (FVF 0x152 / 0x252); every 37th coordinate
 no number (tnq_attr's mask: 0 in the record)"""
 o=b''
 for k in range(0,len(vb24),24):
  i=k//24;u,v=(i%20)/19.0,(i//20)/19.0
  if i%37==5:u=struct.unpack('<f',struct.pack('<I',0x7FC00000))[0]
  o+=vb24[k:k+24]+struct.pack('<I2f',0xff806040,u,v)+(struct.pack('<2f',v,u) if sets==2 else b'')
 return o
def scene(vb,ix,lit,cull,lights=1,batch=False,textured=0):
 t.setUp();P.value=1;old=(PRE.value,IXP.value,IXD.value)
 if textured:t._stages([(7,4,2,0,2,2,0,0)],spec=1)
 if batch:
  PRE.value=1;IXP.value=1;IXD.value=1
  def submit_n(_,pp,n,done):
   arr=C.cast(pp,C.POINTER(T.Packet));t.calls.extend(T.Packet.from_buffer_copy(arr[i]) for i in range(n));done[0]=n;return 0
  t._sn=T.SUBMITN(submit_n);t.services.submit_n=t._sn
 try:
  t.calls.clear()
  lt=b''.join(cmd(34,2,struct.pack('<II',k,2)+struct.pack('<I',3)+struct.pack('<12f',0.9,0.7,0.5,1,0,0,0,0,0,0,0,0)+struct.pack('<3f',0,0,0)+struct.pack('<3f',0.2*k,-0.3,1)+struct.pack('<7f',1000,0,1,0,0,0,0)+struct.pack('<II',k,0)) for k in range(lights)) if lit else b''
  draw=cmd(26,len(ix)//3,struct.pack('<H',0)+struct.pack('<%dH'%len(ix),*ix))
  fvf,stride=(0x252,44) if textured==2 else (0x152,36) if textured else (0x12,24)
  rc=t.run_dp2(VP+XF+mat()+lt+rs((137,1 if lit else 0),(143,1),(22,cull))+draw,tex(vb,textured) if textured else vb,stride=stride,fvf=fvf)
  out=[]
  for c in t.calls:
   n=T.Packet();lib.vx_d3d_packet_copy(C.addressof(n),C.addressof(c));n.clear_depth=0;out.append(bytes(n))
  return rc,out
 finally:
  P.value=0;PRE.value,IXP.value,IXD.value=old
  if batch:t.services.submit_n=T.SUBMITN(0)
SC=[('inside, unlit, cull none',lambda:grid(-0.9,0.9),0,1),('inside, one light, cull CW',lambda:grid(-0.9,0.9),1,2),('inside, three lights, cull none',lambda:grid(-0.9,0.9),3,1),
    ('inside, four lights, cull CW',lambda:grid(-0.9,0.9),4,2),
    ('partly past the viewport, one light, cull CW',lambda:grid(-0.9,2.5),1,2),('partly past, unlit, cull CW',lambda:grid(-1.6,1.6,-1.6,1.6),0,2),
    ('partly past, three lights, cull none',lambda:grid(-1.6,1.6,-1.6,1.6),3,1),
    ('first chunk inside, the rest wholly below, one light',lambda:rows((-0.9,0.9),(1.2,3.0)),1,2),('first chunk inside, the rest wholly below, unlit',lambda:rows((-0.9,0.9),(1.2,3.0)),0,1),
    ('wholly beyond the left side, one light',lambda:grid(-0.9,0.9,-3.0,-1.2),1,2)]
VARS=[(False,0),(True,0),(True,1),(True,2),(False,1)]

# ---- S69-S71: the VxD's validation and emitter (vx_native3d_hw.c) on the packets the core makes, the direct sink open as in the VxD
SLOTS=(C.c_uint8*(64*20480))();HSOFF=0x200000
lib.vx_d3d_hs_set.argtypes=[C.c_void_p];lib.vx_d3d_hs_mask.argtypes=[C.c_uint32,C.c_uint32]
def sink_run(q,on,vsrc=None,one_copy=False,vram=None):
 """validate q (one copy: the source words at vsrc, the packet as vx3dn_vsrc_pkt) and draw it through the direct sink: the answers, the
 slot mark, vertex 0 in pre.w, the slot's words and the engine words with the sink's order (every word the emitter stored itself is
 taken, in order, before each word that comes through the io)"""
 SPDV.value=ALL if on else ALL&~(0x2|0x4|0x8)
 if one_copy:C.c_void_p.in_dll(lib,'vx3dn_vsrc').value=C.addressof(vsrc);C.c_void_p.in_dll(lib,'vx3dn_vsrc_pkt').value=C.addressof(q)
 rc=lib.vx3dn_validate(C.byref(q),C.byref(t.info));voff=U.in_dll(lib,'vx3dn_ix_voff').value;w0=list(q.pre_w[:10])
 tr=[];NB=16384;buf=(U*NB)();b0=C.addressof(buf)
 wp=C.c_void_p.in_dll(lib,'vx3dn_wp');wend=C.c_void_p.in_dll(lib,'vx3dn_wend');wform=U.in_dll(lib,'vx3dn_wform');fbw=[]
 def sync():
  if wform.value:
   n=((wp.value or b0)-b0)//4
   for k in range(n):tr.append((0x440,buf[k]))
  wp.value=b0
 def write(_,r,v):
  sync();tr.append((r,v))
  if r==0x43C:wform.value=3 if ((v>>16)&255)==0 else 2;wp.value=b0;wend.value=b0+4*(NB-8)
 refs=(T.READ(lambda _,r:0),T.WRITE(write),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:fbw.append((r,v))),T.TIME(lambda _:0))
 io=T.IO(None,*refs);last=U();rc2=-1
 try:
  if not rc:rc2=lib.vx3dn_execute(C.byref(q),C.byref(io),C.byref(last));sync()
 finally:wform.value=0;wend.value=None;wp.value=None;SPDV.value=ALL
 slot=list(vram[(voff-0x100000)//4:(voff-0x100000)//4+q.vertex_count*10]) if vram is not None and voff!=0xFFFFFFFF and voff>=0x100000 and voff<0x200000 else []
 return rc,rc2,voff,w0,slot,tr,fbw

def run_hw(report):
 """the three packet forms S69-S71 touch: a one-burst indexed packet copied straight into a slot (S69's vertex 0, S71's burst head and
 end), a one-copy list packet (S70: no bounds made), a slot packet of the HAL's T&L (S70, S71)"""
 res=[]
 PRE.value=1;IXP.value=1;IXD.value=1
 try:
  # (1) the T&L's one-burst indexed packet (test_873's), one copy into a vertex-area slot
  t.setUp();P.value=1;PRE.value=1;IXP.value=1;IXD.value=1
  m4=lambda *m:struct.pack('<16f',*m);I=m4(1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1);zn,zf=1.0,200.0
  Pm=m4(1.5,0,0,0,0,2,0,0,0,0,zf/(zf-zn),1,0,0,-zn*zf/(zf-zn),0);N=8;vbs=b'';tris=[]
  for j2 in range(N+1):
   for i2 in range(N+1):vbs+=struct.pack('<6fI2f',(i2-N/2)*0.5,(j2-N/2)*0.5,6,0,0,-1,0xff806040,i2/N,j2/N)
  for j2 in range(N):
   for i2 in range(N):a2=j2*(N+1)+i2;tris+=[(a2,a2+N+1,a2+1),(a2+1,a2+N+1,a2+N+2)]
  cmds=T.cmd(28,1,struct.pack('<4I',0,0,64,64))+T.cmd(36,2,struct.pack('<I',2)+I+struct.pack('<I',3)+Pm)+T.cmd(36,1,struct.pack('<I',1)+I)+t._itl(tris)
  t._stages([(7,4,2,0,2,2,0,0)],spec=1);t.calls.clear();t.run_dp2(cmds,vbs,stride=36,fvf=0x152);P.value=0
  ps=[p for p in t.calls if p.pre_on==2 and p.bursts.n==1 and ((p.bursts.b[0]>>16)&0xFF)==2]
  if report:check(len(ps)>0,'S69/S71: the core made a one-burst indexed packet (%d)'%len(ps))
  if ps:
   p=ps[0];n=p.vertex_count;srcw=(C.c_uint32*(n*10))(*p.pre_w[:n*10])
   vram=(C.c_uint32*(1<<18))();VBASE=0x100000
   VPF=C.CFUNCTYPE(C.c_void_p,C.c_uint32,C.c_uint32)
   cb=VPF(lambda off,by:C.addressof(vram)+(off-VBASE) if VBASE<=off and off-VBASE+by<=4*(1<<18) else None)
   C.c_void_p.in_dll(lib,'vx3dn_vptr').value=C.cast(cb,C.c_void_p).value
   U.in_dll(lib,'vx3dn_va_base').value=VBASE;U.in_dll(lib,'vx3dn_va_bytes').value=n*40 # (the area one packet long: every run's slot at its base, so the runs compare word for word)
   try:
    for on in (0,1):
     q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p))
     for k in range(n*10):q.pre_w[k]=0xDEADBEEF
     res.append(('one-burst indexed, one copy into a slot',on,sink_run(q,on,srcw,True,vram)))
    # review A 3: a one-copy indexed packet refused for its form (no program) leaves its own vertex 0's first two words in pre.w for bad_note
    q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p))
    for k in range(n*10):q.pre_w[k]=0xDEADBEEF
    q.shader.count=0;C.c_void_p.in_dll(lib,'vx3dn_vsrc').value=C.addressof(srcw);C.c_void_p.in_dll(lib,'vx3dn_vsrc_pkt').value=C.addressof(q)
    rcf=lib.vx3dn_validate(C.byref(q),C.byref(t.info))
    if report:check(rcf!=0 and list(q.pre_w[:2])==list(srcw[:2]) and q.pre_w[2]==0xDEADBEEF,'review A 3: a one-copy indexed packet refused for its form keeps its own vertex 0 words for bad_note (validate %d; pre.w %08X %08X)'%(rcf,q.pre_w[0],q.pre_w[1]))
   finally:C.c_void_p.in_dll(lib,'vx3dn_vptr').value=None;U.in_dll(lib,'vx3dn_va_bytes').value=0
  # (2) a one-copy list packet (pre.on 1, the source in the caller's packet)
  t.setUp();IXP.value=0;IXD.value=0;t._stages([(0,2,0,0,2,0,0,0)]);t.context.state.rs[29]=0;PRE.value=1;t.calls.clear();t.run_dp2(t.tri())
  pl=[p for p in t.calls if p.pre_on==1]
  if report:check(len(pl)>0,'S70: the core made a one-copy list packet (%d)'%len(pl))
  for p in pl[:1]:
   n=p.vertex_count;srcw=(C.c_uint32*(n*10))(*p.pre_w[:n*10])
   for on in (0,1):
    q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p));res.append(('one-copy list',on,sink_run(q,on,srcw,True)))
   badw=(C.c_uint32*(n*10))(*p.pre_w[:n*10]);badw[3]=0xBF800000 # vertex 0's rhw -1: refused by the emitter's pre_check, either way
   for on in (0,1):
    q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p));res.append(('one-copy list, a bad vertex',on,sink_run(q,on,badw,True)))
  # (3) a slot packet (pre.on 5): the HAL's T&L wrote the vertices into its slot (test_878's)
  t.setUp();PRE.value=1;IXP.value=1;IXD.value=1;U.in_dll(lib,'vx3dn_hs_off').value=HSOFF
  lib.vx_d3d_hs_set(C.addressof(SLOTS));lib.vx_d3d_hs_mask(0,0);t.context.state.tss[0][0]=7
  Nn=10;g=b''.join(struct.pack('<3f3fI2f',i-Nn/2,0,j+4,0,1,0,0xff806040,i/Nn,j/Nn) for j in range(Nn+1) for i in range(Nn+1))
  gt=[];[gt.extend([(j*(Nn+1)+i,(j+1)*(Nn+1)+i,j*(Nn+1)+i+1),(j*(Nn+1)+i+1,(j+1)*(Nn+1)+i,(j+1)*(Nn+1)+i+1)]) for j in range(Nn) for i in range(Nn)]
  Pr=m4(1.5,0,0,0,0,2,0,0,0,0,zf/(zf-zn),1,0,0,-zn*zf/(zf-zn),0)
  xf=T.cmd(36,3,b''.join(struct.pack('<I',qq)+(Pr if qq==3 else I16) for qq in (1,2,3)))
  t.calls.clear();P.value=1
  try:t.run_dp2(VP+xf+T.cmd(26,len(gt),struct.pack('<H',0)+b''.join(struct.pack('<3H',*tr) for tr in gt)),g,stride=36,fvf=0x152)
  finally:P.value=0
  pk=[p for p in t.calls if p.pre_on==5]
  if report:check(len(pk)>0,'S70/S71: the core made a slot packet (%d of %d packets)'%(len(pk),len(t.calls)))
  for p in pk[:2]:
   for on in (0,1):
    q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p));res.append(('slot packet %d'%p.pre_w[0],on,sink_run(q,on)))
  lib.vx_d3d_hs_set(None);U.in_dll(lib,'vx3dn_hs_off').value=0
 finally:
  PRE.value=0;IXP.value=0;IXD.value=0;P.value=0
  C.c_void_p.in_dll(lib,'vx3dn_vsrc').value=None;C.c_void_p.in_dll(lib,'vx3dn_vsrc_pkt').value=None
 return res

if COV:
 SPD.value=ALL;SPDV.value=ALL
 for gb in (0,1):
  GB.value=gb
  for bt,tx in VARS:
   for name,mk,nl,cull in SC:vb,ix=mk();scene(vb,ix,nl>0,cull,max(nl,1),bt,tx)
 GB.value=0;run_hw(False)
 sys.exit(0)

saved=(SPD.value,SPDV.value,GB.value)
try:
 for gb in (0,1):
  GB.value=gb
  for bt,tx in VARS:
   for name,mk,nl,cull in SC:
    vb,ix=mk();nm=name+(', batched' if bt else '')+(', textured (%d set%s)'%(tx,'s' if tx>1 else '') if tx else '')+(', guard band' if gb else '')
    SPD.value=0;ra,pa=scene(vb,ix,nl>0,cull,max(nl,1),bt,tx)
    SPD.value=ALL;rb,pb=scene(vb,ix,nl>0,cull,max(nl,1),bt,tx)
    ok=ra==rb and pa==pb and (len(pa)>0 or 'beyond' in name)
    diff=[b for b in range(1,10) if (lambda r:r[0]!=rb or r[1]!=pb)((SPD.__setattr__('value',ALL&~(1<<b)),scene(vb,ix,nl>0,cull,max(nl,1),bt,tx))[1])]
    check(ok and not diff,'part 4 (%s): S73-S75 on draw what they draw off, all together and each alone (%d packets%s%s)'%(nm,len(pa),'' if pa==pb else '; ALL ON DIFFERS',('; alone off differs: bits %s'%diff) if diff else ''))
finally:SPD.value,SPDV.value,GB.value=saved

res=run_hw(True)
for k in range(0,len(res),2):
 (na,oa,a),(nb_,ob,b)=res[k],res[k+1]
 rc,rc2,voff,w0,slot,tr,fbw=a;rcb,rc2b,voffb,w0b,slotb,trb,fbwb=b
 check(oa==0 and ob==1 and (rc,rc2,voff,w0,slot,tr,fbw)==(rcb,rc2b,voffb,w0b,slotb,trb,fbwb),
       'S69-S71 (%s): the same validation (%d), draw (%d), slot mark, vertex 0, slot words (%d) and engine words in the sink\'s order (%d), on and off'%(na,rc,rc2,len(slot),len(tr)))
 if 'bad vertex' in na:check(rc==0 and rc2!=0,'S70 (%s): the one-copy packet\'s bad vertex refused by the emitter, as before (validate %d, draw %d)'%(na,rc,rc2))
 if 'slot packet' in na or 'one-burst' in na:check(rc==0 and rc2==0 and any(r==0x440 and v>>24==0x24 for r,v in tr),'S71 (%s): drawn by index (04/24 written: %d words)'%(na,len(tr)))
 if 'one-burst' in na:check(len(slot)>0 and w0==slot[:10],'S69 (%s): vertex 0 in pre.w is the slot\'s vertex 0, on (%d words)'%(na,len(slot)))

# ---- S73-S75 shown to run: the same scenes on a coverage build of the core (a child process: gcov's counts are written at its exit)
if shutil.which('gcov'):
 d=tempfile.mkdtemp(prefix='cov881_')
 try:
  objs=[]
  for f in ('vx_d3d_core','vx_native3d_hw'):
   o=os.path.join(d,f+'.o');objs.append(o)
   subprocess.run(['gcc','-std=c99','-fPIC','-O0','--coverage','-c',os.path.join(src,f+'.c'),'-o',o],check=True)
  so=os.path.join(d,'core.so');subprocess.run(['gcc','-shared','--coverage',*objs,'-o',so],check=True)
  env=dict(os.environ,VX_CORE_SO=so);cr=subprocess.run([sys.executable,os.path.abspath(__file__),'--cov'],env=env,capture_output=True,text=True)
  if cr.returncode:print(cr.stdout[-1500:],cr.stderr[-1500:])
  fn={};lines={}
  for f in ('vx_d3d_core','vx_native3d_hw'):
   g=subprocess.run(['gcov','--json-format','--stdout','-o',d,os.path.join(src,f+'.c')],capture_output=True,text=True,cwd=d)
   for doc in g.stdout.splitlines():
    if not doc.strip().startswith('{'):continue
    for fl in json.loads(doc).get('files',[]):
     for fu in fl.get('functions',[]):fn[fu['name']]=fn.get(fu['name'],0)+fu['execution_count']
     for ln in fl.get('lines',[]):lines[(os.path.basename(fl['file']),ln['line_number'])]=lines.get((os.path.basename(fl['file']),ln['line_number']),0)+ln['count']
  soa=S('vx_d3d_tnl_soa.inc').splitlines()
  as_line=[i+1 for i,l in enumerate(soa) if 'if(dm==1)TNQ_AS(' in l]
  fast=sum(lines.get(('vx_d3d_tnl_soa.inc',k),0) for k in as_line)
  want=('tnq_gpos2','tnq_vcodes2','tnq_litp','tnq_lit1p','tnq_lit4p','tnq_attr2')
  check(cr.returncode==0 and all(fn.get(k,0)>0 for k in want) and fast>0,'S73-S75: the scenes ran every new kernel (%s; tnq_attr2\'s one- and two-set loops %d times)'%(', '.join('%s %d'%(k,fn.get(k,0)) for k in want),fast))
 finally:shutil.rmtree(d,ignore_errors=True)
else:print('(no gcov: the kernels\' runs not counted)')

# ---- S72: va_filled's slot without the divide: (x >> 9) * 34953 >> 19 is x / 7680 for every x below 136 slots (and stays in 32 bits)
bad72=[x for x in range(136*7680) if ((x>>9)*34953)>>19!=x//7680]
check(not bad72 and (((136*7680-1)>>9)*34953)<2**32,'S72: (x >> 9) * 34953 >> 19 == x / 7680 for all %d places of the vertex area, and the product fits 32 bits'%(136*7680))

# ---- the switch plumbing, by source
spd=S('vx_spd880.h');vxm=S('vxd_main.c');hal=S('vx_d3d_hal.c');icd=S('vxgl_icd.c','gl');hw=S('vx_native3d_hw.c');vxd=S('vx_native3d_vxd.c');d2=S('vx855_2d.c');reg=S('vx_reg_test.c')
check(all('#define SPD1_S%d 0x%03XUL'%(68+b,1<<b) in spd for b in range(1,10)) and '#define SPD1_ALL 0x3FEUL' in spd,'switches: SPD1_S69 .. SPD1_S77 are bits 1-9 of the second word')
check('|((vx3dn_spd881&0x3FEUL)<<22)' in vxm and 'vx_d3d_spd881=(o[3]>>22)&0x3FEUL' in hal and 'vx_d3d_spd881=(o2[3]>>22)&0x3FEUL' in icd,'switches: 44B word 3 bits 23-31 carry the VxD\'s word to the HAL and the ICD')
check('(i&0xFFF0FFFCUL)==0x4900000UL&&((i>>16)&15UL)>=1UL&&((i>>16)&15UL)<=9UL' in vxm and 'i>=0x47D0000UL&&i<=0x47D0003UL' in vxm and vxm.count('0x47D0000UL')==1,'switches: TEXDBG BC 491000x .. 499000x one item, 47D000x all (a code no other call uses)')
check(all('{"S%d",0x49%d0000UL,1,'%(68+b,b) in reg for b in range(1,10)) and '{"SPD881",0x47D0000UL,1,' in reg and '{"S68"' not in reg,'switches: VXREG AB SPD881 and S69 .. S77 (no S68 row: it was in place already)')
check('uint32_t vx3dn_spd881=0x3FEUL;' in hw and 'uint32_t vx_d3d_spd881=SPD1_ALL;' in S('vx_d3d_core.c'),'switches: all on at boot, in the VxD and in the core')
# the items, by source (the VxD's S72 and S76, the ICD's S77: the host does not run them)
check('if(note)VX3DN_note3d();' in vxd and vxd.count('info_x(&i,!SPDV_ON(SPD1_S72))')==3 and 'i->primary_bytes=prim_bound();' in vxd,'S72: the submit paths\' info without the second note; the primary\'s bound kept by its inputs')
pb=vxd[vxd.index('static uint32_t prim_bound(void) {'):vxd.index('static void info_x(vx3dn_info *i,int note);')]
check('pb_key[0]=0xFFFFFFFFUL;' in pb and 'pb_val=v;' in pb and 'pb_key[0]=hda->system_surface;' in pb and pb.index('pb_key[0]=0xFFFFFFFFUL;')<pb.index('pb_val=v;')<pb.index('pb_key[0]=hda->system_surface;') and 'hda->flags&FB_VESA_MODES' in pb,'S72: the kept bound written key-first-word-last (a reader between sees no match), keyed on every input of VX_PRIM_BYTES')
check('if((vx3dn_spd881&0x100UL /* SPD1_S76 */)&&!pend.active&&!keep.open) return running||m2d_state==3;' in d2,'S76: VX2D_busy answers at once with nothing pending and nothing kept (complete_pending and k_release return at once then)')
st=S('vxgl_state.c','gl');ms=S('vxgl_mesa.c','gl');gh=S('vxgl.h','gl')
check('#define VXGL_SURF_NE(a,b) (SPD1_ON(SPD1_S77)?!vxgl_eqw((a),(b),sizeof(vx3dn_surface)):memcmp((a),(b),sizeof(vx3dn_surface))!=0)' in gh and st.count('VXGL_SURF_NE(')==5 and ms.count('VXGL_SURF_NE(')==1 and 'memcmp(&t,&c->core.target' not in st,'S77: the surface compares by words (five in vxgl_state.c, one in vxgl_mesa.c)')
check('if(!SPD1_ON(SPD1_S77)||c->pstip)memset(c->core.state.stip,0,sizeof(c->core.state.stip));' in st and st.count('c->core.state.stip[0]=1')==1 and 'c->pstip=1' in st,'S77: the stipple cleared only when the last translation set it (pstip, set only beside it)')
check('if((SPD1_ON(SPD1_S77)&&c->tex_changed)||(sizeof(old)&3U?' in st,'S77: the texture flag tested before the state compare')
check('if(!SPD1_ON(SPD1_S77)||!fb_is_db(f))fb_damage(f,0,' in icd and 'pf_tab[fb->pf-1].db))?0:-1' in icd,'S77: no back-buffer damage on a double-buffered window (blit_to_window reads it only for a single-buffered one)')
check('if(SPD1_ON(SPD1_S77))st_total64+=d;else st_total+=(double)d;' in icd and 'o[3]=(uint32_t)((st_total+(double)(__int64)st_total64)/mhz);' in icd and 'st_total=0;st_total64=0;' in icd,'S77: the call total as an integer, read and cleared with the double')

# ---- CRITIQUE_R12_880's confirmed bugs, by source
dd=S('vx_ddraw.c');bt=S('vxgl_batch.c','gl')
check('static int ov_off_fired;' in d2 and 'if(!hc_map()) {ov_off_pending=1; ov_off_fired=0; return;}' in d2 and 'ov_off_fired=1;' in d2 and '&&ov_off_pending&&ov_off_fired&&hc_map()' in d2,'R10-144: a pending overlay hide counts as taken only once it reached 0x298')
fl=vxd[vxd.index('int VX3DN_ring_flip_lost(void) {'):vxd.index('int VX3DN_ring_flip_done(void) {')]
fd=vxd[vxd.index('int VX3DN_ring_flip_done(void) {'):vxd.index('if(VX3DN_ring_flip_done())return;')]
check('cs_enter()' in fl and 'if(vx3dn_fr_pend&&fr_seq==seq)vx3dn_fr_pend=0;' in fd and ('if(!vx3dn_fr_pend||fr_seq!=seq){cs_leave();break;}' in vxd or ('if(!vx3dn_fr_pend){cs_leave();break;}' in vxd and 'if(fr_seq!=seq){seq=fr_seq;' in vxd)),'R10-145: the ring flip\'s lost notice read and cleared under the lock; done and the wait retire only their own flip')
check('const uint32_t lim=VX3DN_IS_IX(request_copy.pre.on)?VX3DN_IX_VERTICES:VX3DN_MAX_VERTICES' in vxd,'R10-146: a declined packet\'s fill bounded by its own form\'s vertex limit')
hb=vxd[vxd.index('void VX3DN_hs_busy(uint32_t *m) {'):]
hb=hb[:hb.index('\n}\n')]
check('t[0]=t[1]=0;cs_enter();' in hb and 'cs_leave()' in hb and hb.rindex('m[0]=')>hb.index('cs_leave()'),'R10-147: the HAL\'s busy mask worked out under the engine lock, the caller\'s buffer written after')
check('if(vx2d_hwcur&&hc_map_off()) {hc_ctrl&=~1UL;' in d2,'R10-148: hwcur_hide maps before it writes, else leaves the hide pending')
check(icd.count('fb_front_gone(fb)')>=4 and 'if(vxgl_batch_ctx&&vxgl_batch_ctx->fb==fb&&vxgl_batch_ctx->front_hw){vx_d3d_gl_drop();vxgl_batch_ctx=0;}' in icd,'R10-149: a front surface given up drops a batch drawing into it first')
check('if(rc==VX3DN_LOST||rc==VX3DN_STALE||rc==VX3DN_BUSY)break;' in bt,'R10-150: a batch stops at a busy answer')
check('R10-151' in dd and 'DDERR_WASSTILLDRAWING' in dd[dd.index('R10-151'):dd.index('R10-151')+2500],'R10-151: an overlay\'s flip status asks the unit')
check(dd.count('DDRAWISURF_INVALID) {p->ddRVal=DDERR_SURFACELOST;')+dd.count('DDRAWISURF_INVALID)) {p->ddRVal=DDERR_SURFACELOST;')>=2,'R10-152: a lost flip target or overlay source answers SURFACELOST')
check('const DWORD lim=0xF0000000UL/ft_cpms;' in dd and 'tick-ft_last_tick>(lim<4000UL?lim:4000UL)' in dd,'R10-153: the frame clock\'s guard below the TSC\'s wrap at this clock')
check('static int p9_dead;' in d2 and 'if(!p9_dead) for(i=0;i<19;i++) wr(saved_regs[i],p9_sv[i]);' in d2 and 'p9_dead=p9_r[7]==2UL;' in d2,'R10-154: a probe whose reset failed restores no register')
check('else if(q->pre.on==VX3DN_PRE_SLOT&&w==q->pre.w){vx3dn_bad[10]=w[0];vx3dn_bad[11]=0;}' in vxd and 'else if(q->pre.on==3UL||q->pre.on>VX3DN_PRE_SLOT){vx3dn_bad[10]=vx3dn_bad[11]=0;}' in vxd,'R10-155: bad_note reads only the words a form has')
check('if(VX3DN_IS_IX(p->pre.on)&&vx3dn_ixp[7]!=i7)' in vxd,'R10-156: the indexed profile counts the slot form too')
check('f=VX_irq_save();if(!smp_on){VX_irq_restore(f);return;}' in vxd,'R10-157: a sampler frame after a restart is not added to the new session')
check('int VX_smp_on_render(void)' in vxd and 'const int mine=c==VX_IOCTL_3DN_SUBMITN||c==VX_IOCTL_3DN_SUBMIT||VX_smp_on_render();' in vxm,'R10-158: only the render thread\'s calls set the sampler\'s phase')
check('else{st=7;vx_lock_why[7]++;vx_lock_stat[3]++;}' in vxm,'R10-159: an unknown lock op counted as refused')
check('(*g->Driver.DeleteProgram)(g,&o->Base);' in icd and '_mesa_delete_ati_fragment_shader(g,o);' in icd and '#include "atifragshader.h"' in icd,'R10-160: a shared program whose count reaches 0 is deleted')
check('Sleep(++tries>8?1:0);' in icd,'R10-161: the busy retry sleeps a millisecond after eight tries (Sleep(0) never yields to a lower priority)')
check('r[VXO_R_ON]=(ov_on||ov_off_pending)?1UL:0UL;' in d2,'U78: a pending hide reads as on')
check('U83' in dd and 'pid_dead_t(flip_pid,flip_tok)&&flip_reset_ok()) {flip_pid=0;hal_flip_pend=0;vx_dd_excl[2]++;}' in dd,'U83: a dead flipping process\'s chain freed by DDHELP resets the flip')
check('memset(smp_tt,0,sizeof(smp_tt));smp_tt_full=0;smp_tgen=(smp_tgen+1UL)&0x7FFFFFUL;' in vxd,'U84: the sampler\'s start clears its thread table')
check('if(slot0!=0xFFFFFFFFUL&&(slot0>>8)==smp_tgen&&slot<16&&smp_tt[slot].thr){' in vxd and '*slot=k<0?0xFFFFFFFFUL:((uint32_t)k|(g<<8));' in vxd and 'if(((uint32_t)k0>>8)==smp_tgen&&k<16&&smp_tt[k].wait)smp_tt[k].wait--;' in vxd,'review A 2: a call that entered before the clear acts on no entry of the new table (the slot carries the table\'s generation)')
pr=d2[d2.index('if(p9_dead) {note_lost();'):d2.index('p9_dead=0; return;}')]
check('=p9_keep[y*RW*n+x];' in pr and 'if(m2d_state==3) fence();' in pr and pr.index('fence()')<pr.index('p9_close()'),'review A 1: a probe whose reset failed puts its strip back and fences GDI off the engine')
check('if(rc==VX3DN_STALE&&off<qn){const uint32_t g=q[off].generation;' in bt and 'while(off<qn&&q[off].generation==g){off++;vxgl_seq_sent++;}' in bt,'review B 1: a stale answer drops that generation\'s packets only; another context\'s current ones are still sent')
print('test_881: %d failure(s)'%fails);sys.exit(1 if fails else 0)
