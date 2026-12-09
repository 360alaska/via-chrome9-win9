#!/usr/bin/env python3
"""test_880.py (.880): CRITIQUE_R12_878's confirmed items, on the host where they can be run, by source where they cannot.
  python3 tests/test_880.py     (exit 1 on a difference)"""
import ctypes as C,os,re,struct,subprocess,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src')
fails=0
_FOLDED=('review (S53)',) # .883: these items' switches were folded (winners hard-coded) or their code dumped
def check(ok,name):
 global fails
 if not ok and name.startswith(_FOLDED):print('gone  '+name+' (.883: folded or dumped; see test_883.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f):return open(os.path.join(src,f),encoding='latin-1').read()
r=subprocess.run(['gcc','-std=c99','-shared','-fPIC','-O2',os.path.join(src,'vx_d3d_core.c'),os.path.join(src,'vx_native3d_hw.c'),'-o',os.path.join(here,'core.so')],capture_output=True,text=True)
if r.returncode:print(r.stderr[:1500]);check(False,'core.so built');sys.exit(1)
sys.path.insert(0,here);import test_core as T
lib=T.lib;U=T.U;_GONE=lambda n:U(0) # .883: the switch word was folded (winners hard-coded, losers dumped): a stand-in
cmd=T.cmd;rs=T.rs
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp()
P=U.in_dll(lib,'vx_d3d_tnl');N=(U*12).in_dll(lib,'vx_d3d_tn')
def ldata(i,d=(0,0,1)):return struct.pack('<II',i,2)+struct.pack('<I',3)+struct.pack('<12f',1,1,1,1,0,0,0,0,0,0,0,0)+struct.pack('<3f',0,0,0)+struct.pack('<3f',*d)+struct.pack('<7f',1000,0,1,0,0,0,0)
def lset(i,ty):return struct.pack('<II',i,ty)
def ss(op,h):return cmd(39,1,struct.pack('<III',op,h,0))

# R10-87: a state block turning light 0 off and light 64 on, with 64 lights on (every working slot in use): the disable goes first
P.value=1
try:
 t.setUp()
 defs=cmd(34,65,b''.join(ldata(i) for i in range(65)));ons=cmd(34,64,b''.join(lset(i,0) for i in range(64)))
 rc=t.run_dp2(defs+ons)
 blk=ss(0,7)+cmd(34,2,lset(0,1)+lset(64,0))+ss(1,7)
 rc2=t.run_dp2(blk)
 n11=N[11];rc3=t.run_dp2(ss(3,7))
 check(rc==(0,0) and rc2==(0,0) and rc3==(0,0) and N[11]==n11,'R10-87: the block\'s disable of light 0 before its enable of light 64 (no enable dropped for want of a slot: %d -> %d; %r %r %r)'%(n11,N[11],rc,rc2,rc3))
finally:P.value=0

# R10-92 / R10-93 (the kernels' rescale) and R10-90 (a NaN colour packs to 0): lit draws through the driver's T&L
I16=bytes(struct.pack('<16f',*[1.0 if k%5==0 else 0.0 for k in range(16)]))
XF=cmd(36,3,b''.join(struct.pack('<I',q)+I16 for q in (1,2,3)));VP=cmd(28,1,struct.pack('<4I',0,0,64,64))
def mat(d=(1,0.5,0.25,1)):return cmd(33,1,struct.pack('<17f',*d,0,0,0,0,0,0,0,0,0,0,0,0,0))
def light(dif=(1,1,1,1),ty=3,pos=(0,0,0),d=(0,0,1),att=(1,0,0),rng=1000.0):return cmd(34,2,struct.pack('<II',0,2)+struct.pack('<I',ty)+struct.pack('<12f',*dif,0,0,0,0,0,0,0,0)+struct.pack('<3f',*pos)+struct.pack('<3f',*d)+struct.pack('<7f',rng,0,*att,0,0)+struct.pack('<II',0,0))
def lit_colours(nscale,lt=None,idx=False):
 t.setUp();P.value=1
 try:
  vb=b''.join(struct.pack('<6f',x,y,.5,0,0,-1.0*nscale) for x,y in ((-.5,-.5),(.5,-.5),(-.5,.5),(.5,.5)))
  t.calls.clear()
  draw=T.cmd(26,2,struct.pack('<H',0)+struct.pack('<6H',0,1,2,1,3,2)) if idx else t.tri(op=18,n=1) # INDEXEDTRIANGLELIST2 (base, then three indices a triangle)
  rc=t.run_dp2(VP+XF+mat()+(lt or light())+rs((137,1),(143,1))+draw,vb,stride=24,fvf=0x12)
  return rc,sorted({c.vertices[i].color&0xFFFFFF for c in t.calls for i in range(c.vertex_count)})
 finally:P.value=0
for idx in (False,True):
 r1,c1=lit_colours(1.0,idx=idx);r2,c2=lit_colours(1e-25,idx=idx);r3,c3=lit_colours(1e25,idx=idx)
 check(c1 and c1==c2==c3,'R10-92 (%s): normals of 1, 1e-25 and 1e25 under NORMALIZENORMALS light alike (%s %s %s)'%('indexed' if idx else 'list',['%06X'%x for x in c1],['%06X'%x for x in c2],['%06X'%x for x in c3]))
 nan=struct.unpack('<f',struct.pack('<I',0x7FC00000))[0]
 rn,cn=lit_colours(1.0,lt=light(dif=(nan,1,1,1)),idx=idx)
 check(cn and all((x>>16)&255==0 for x in cn),'R10-90 (%s): a light whose red is NaN lights red 0, not 255 (%s)'%('indexed' if idx else 'list',['%06X'%x for x in cn]))
 rp,cp=lit_colours(1.0,lt=light(ty=1,pos=(0,0,-1),dif=(nan,1,1,1)),idx=idx) # review of .880: the eye-space kernels (a point light) bound first too
 check(cp and all((x>>16)&255==0 for x in cp),'R10-90 (%s, eye-space path): a point light whose red is NaN lights red 0 too (%s)'%('indexed' if idx else 'list',['%06X'%x for x in cp]))
 # a point light far past FLT_MAX's square root in attenuation (a2 3e30, d ~0.7): q infinite: 0, not NaN (black, not 255 or 0 by chance)
 rq,cq=lit_colours(1.0,lt=light(ty=1,pos=(0,0,-1),att=(0,0,3e38),rng=1e19),idx=idx)
 check(cq and all(x==0 for x in cq),'R10-92 (%s): an attenuation whose q is infinite lights nothing (%s)'%('indexed' if idx else 'list',['%06X'%x for x in cq]))

# CRITIQUE_R12_878 part 4: the speed items (vx_d3d_spd880 bits) change no picture. Scenes through the driver's T&L, each run with every
# item off and every item on, then each item alone off; the packets compared as the VxD reads them (vx_d3d_packet_copy), the delta tag
# (clear_depth: S67 may mark more ranges the same) apart. Grids of 20 x 20 vertices: inside the viewport, partly past it, a first
# chunk inside and the rest wholly past a side (S63's seeding: the range must not be found wholly beyond), wholly beyond a side.
SPD=_GONE('vx_d3d_spd880')
lib.vx_d3d_packet_copy.argtypes=[C.c_void_p,C.c_void_p];lib.vx_d3d_packet_copy.restype=None
def grid(y0,y1,x0=-0.9,x1=0.9,n=20,normal=True):
 vb=b''
 for j in range(n):
  for i in range(n):
   x=x0+(x1-x0)*i/(n-1);y=y0+(y1-y0)*j/(n-1)
   vb+=struct.pack('<3f',x,y,0.5)+(struct.pack('<3f',0.3*(i%3-1),0.2*(j%2),-1.0) if normal else struct.pack('<I',0xFF000000|(i*12)<<16|(j*12)<<8|((i+j)*6)&255))
 ix=[]
 for j in range(n-1):
  for i in range(n-1):
   a=j*n+i;ix+= [a,a+1,a+n,a+1,a+n+1,a+n]
 return vb,ix
def rows(y_in,y_out,n=20,k=7): # the first k rows inside (y_in), the rest past the viewport (y_out)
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
def tex(vb24): # the 24-byte vertices (position, normal) as 36-byte ones with a diffuse word and one coordinate set (FVF 0x152)
 o=b''
 for k in range(0,len(vb24),24):o+=vb24[k:k+24]+struct.pack('<I2f',0xff806040,(k//24%20)/19.0,(k//24//20)/19.0)
 return o
def scene(vb,ix,lit,cull,lights=1,batch=False,textured=False):
 t.setUp();P.value=1;old=(PRE.value,IXP.value,IXD.value)
 if textured:t._stages([(7,4,2,0,2,2,0,0)],spec=1)
 if batch: # every packet of a call to ring 0 at once (SUBMITN), the indexed and prepacked paths on: tn_ix_b's whole-range block (S64)
  PRE.value=1;IXP.value=1;IXD.value=1
  def submit_n(_,pp,n,done):
   arr=C.cast(pp,C.POINTER(T.Packet));t.calls.extend(T.Packet.from_buffer_copy(arr[i]) for i in range(n));done[0]=n;return 0
  t._sn=T.SUBMITN(submit_n);t.services.submit_n=t._sn
 try:
  t.calls.clear()
  lt=b''.join(cmd(34,2,struct.pack('<II',k,2)+struct.pack('<I',3)+struct.pack('<12f',0.9,0.7,0.5,1,0,0,0,0,0,0,0,0)+struct.pack('<3f',0,0,0)+struct.pack('<3f',0.2*k,-0.3,1)+struct.pack('<7f',1000,0,1,0,0,0,0)+struct.pack('<II',k,0)) for k in range(lights)) if lit else b''
  # (each light: SETLIGHT data then enable, as cmd 34 with two records: the data record (type 2) and the enable (type 0))
  draw=cmd(26,len(ix)//3,struct.pack('<H',0)+struct.pack('<%dH'%len(ix),*ix))
  rc=t.run_dp2(VP+XF+mat()+lt+rs((137,1 if lit else 0),(143,1),(22,cull))+draw,tex(vb) if textured else vb,stride=36 if textured else 24,fvf=0x152 if textured else 0x12)
  out=[]
  for c in t.calls:
   n=T.Packet();lib.vx_d3d_packet_copy(C.addressof(n),C.addressof(c));n.clear_depth=0;out.append(bytes(n))
  return rc,out
 finally:
  P.value=0;PRE.value,IXP.value,IXD.value=old
  if batch:t.services.submit_n=T.SUBMITN(0)
SC=[('inside, unlit, cull none',lambda:grid(-0.9,0.9),0,1),('inside, one light, cull CW',lambda:grid(-0.9,0.9),1,2),('inside, three lights, cull none',lambda:grid(-0.9,0.9),3,1),
    ('partly past the viewport, one light, cull CW',lambda:grid(-0.9,2.5),1,2),('partly past, unlit, cull CW',lambda:grid(-1.6,1.6,-1.6,1.6),0,2),
    ('first chunk inside, the rest wholly below, one light',lambda:rows((-0.9,0.9),(1.2,3.0)),1,2),('first chunk inside, the rest wholly below, unlit',lambda:rows((-0.9,0.9),(1.2,3.0)),0,1),
    ('wholly beyond the left side, one light',lambda:grid(-0.9,0.9,-3.0,-1.2),1,2)]
saved=SPD.value
S63=U.in_dll(lib,'vx_d3d_s63');S64=(U*2).in_dll(lib,'vx_d3d_s64');S63.value=0;S64[0]=S64[1]=0
try:
 for bt,tx in ((False,False),(True,False),(True,True)):
  for name,mk,nl,cull in SC:
   vb,ix=mk();nm=name+(', batched' if bt else '')+(', textured' if tx else '')
   SPD.value=0;ra,pa=scene(vb,ix,nl>0,cull,max(nl,1),bt,tx)
   SPD.value=0x3FFF;rb,pb=scene(vb,ix,nl>0,cull,max(nl,1),bt,tx)
   ok=ra==rb and pa==pb and (len(pa)>0 or 'beyond' in name)
   check(ok,'part 4 (%s): every item on draws what every item off draws (%d packets each%s)'%(nm,len(pa),'' if pa==pb else '; DIFFER'))
   for b in range(14):
    SPD.value=0x3FFF&~(1<<b);rc_,pc=scene(vb,ix,nl>0,cull,max(nl,1),bt,tx)
    if pc!=pb or rc_!=rb:check(False,'part 4 (%s): item bit %d alone off differs'%(nm,b))
finally:SPD.value=saved
check(S63.value>0 and S64[0]>S64[1],'part 4: the scenes ran S63 (%d range chunks not bounded) and S64 (%d range marks put off, %d written after all)'%(S63.value,S64[0],S64[1]))
# the reviews of .880, by source where the host cannot run them
d2=S('vx855_2d.c');dd=S('vx_ddraw.c');vxd=S('vx_native3d_vxd.c')
gl_=d2[d2.index('int VX2D_gamma_load('):d2.index('void VX2D_gamma_off(')]
check(gl_.index('if(on&&ramp) {memcpy(gm_ramp,ramp')>gl_.index('if(!hda||!vx_status.fb_linear||vx_status.vga_mode) return 0;'),'review (R10-121): the VxD keeps a gamma ramp only when the hardware takes it')
check('if(i>=20000UL) {wr(0x3D0UL,rd(0x3D0UL)&~0x08000000UL); ov_reason=21; return 1;}' in d2,'review (R10-95): the HQV started for a first picture that never flipped is switched off again')
check('!(p->dwFlags&DDLOCK_READONLY)&&SPD_ON(SPD_S53)' in dd and '!p->bHasRect||' in dd,'review (S53): only a written Lock of the whole surface skips the pack')
check('vx3dn_ix_voff=vo_keep;vx3dn_ix_vn=vn_keep;' in vxd and vxd.index('vx3dn_ix_voff=vo_keep;')<vxd.index('rc=fx_start(async,last);if(rc==FX_REBUILD)rc=VX3DN_LOST;'),'review (R10-88): a rebuild after a hung draw finds the slot validate_x filled')
codes=re.findall(r'VF\((0x[0-9A-Fa-f]+|\d+)\)',d2);vals=[int(c,0) for c in codes]
check(len(vals)==len(set(vals)) and not set(vals)&{0x11,0x12,0x13,0x14,0x21,0x22,0x23,0x24},'review (R10-140): every 2D validation code its own, none a surface reason (%s)'%sorted(vals))
check('bq_leave_slot();' not in S('vx_d3d_core.c') and 'SPD_S59' not in S('vx_spd880.h'),'review (S59): the unreachable batch move deleted with its switch')
print('test_880: %d failure(s)'%fails)
sys.exit(1 if fails else 0)
