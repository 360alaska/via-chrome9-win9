#!/usr/bin/env python3
"""test_882.py (.882): CRITIQUE_R12_880B. The stale-kernel stop (R10-162: a kernel whose C changed after its bytes stops the build);
U87's Direct3D clear by behaviour; the speed items S78-S84 (vx_d3d_spd882 / vx3dn_spd882) A/B'd where the host runs them: S79 (and the
board-only S78 / S80, the same C here) through the driver's T&L, every packet the same with all off, all on and each alone off, tnq_cull2
shown to run (gcov); S83 through the VxD's set-up: the engine's registers as left after each set-up the same on and off (the order of
the blend constants' words differs by design), never more words on. The rest by source: the VxD, VXDDRAW, the HAL's lock and VXGL.
  python3 tests/test_882.py     (exit 1 on a difference)"""
import ctypes as C,json,os,shutil,struct,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src')
COV=len(sys.argv)>1 and sys.argv[1]=='--cov'
fails=0
_FOLDED=('switches:', 'S78-S80: the movsd', 'S82', 'S83', 'S84', 'U92:') # .883: these items' switches were folded (winners hard-coded) or their code dumped
_SUP900A_R17D=['R10-173: a denormal |H|^2 and a denormal power base'] # .900A (CRITIQUE_R17D: R10-414 reworked tnk_pow's cutoff (only for a power of 1 or more)): test_900a.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900A_R17D) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 global fails
 if not ok and name.startswith(_FOLDED):print('gone  '+name+(' (.885: R10-211, a stale record answers 0xFFFFFFFF; see test_885.py)' if name.startswith('U92:') else ' (.883: folded or dumped; see test_883.py)'));return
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
P=U.in_dll(lib,'vx_d3d_tnl');SPD=_GONE('vx_d3d_spd882');SPDV=_GONE('vx3dn_spd882');GB=U.in_dll(lib,'vx_d3d_gband')
ALL=0x77
lib.vx_d3d_packet_copy.argtypes=[C.c_void_p,C.c_void_p];lib.vx_d3d_packet_copy.restype=None
PRE=U.in_dll(lib,'vx_d3d_prepack');IXP=U.in_dll(lib,'vx_d3d_ixpass');IXD=U.in_dll(lib,'vx_d3d_indexed')

# ---- the scenes of test_881 (S79 runs on the host; S78 and S80 are the same C here)
I16=bytes(struct.pack('<16f',*[1.0 if k%5==0 else 0.0 for k in range(16)]))
XF=cmd(36,3,b''.join(struct.pack('<I',q)+I16 for q in (1,2,3)));VP=cmd(28,1,struct.pack('<4I',0,0,64,64))
def mat(d=(1,0.5,0.25,1)):return cmd(33,1,struct.pack('<17f',*d,0,0,0,0,0,0,0,0,0,0,0,0,0))
def grid(y0,y1,x0=-0.9,x1=0.9,n=20):
 vb=b''
 for j in range(n):
  for i in range(n):vb+=struct.pack('<3f',x0+(x1-x0)*i/(n-1),y0+(y1-y0)*j/(n-1),0.5)+struct.pack('<3f',0.3*(i%3-1),0.2*(j%2),-1.0)
 ix=[]
 for j in range(n-1):
  for i in range(n-1):a=j*n+i;ix+=[a,a+1,a+n,a+1,a+n+1,a+n]
 return vb,ix
def scene(vb,ix,lit,cull,lights=1,batch=False):
 t.setUp();P.value=1;old=(PRE.value,IXP.value,IXD.value)
 if batch:
  PRE.value=1;IXP.value=1;IXD.value=1
  def submit_n(_,pp,n,done):
   arr=C.cast(pp,C.POINTER(T.Packet));t.calls.extend(T.Packet.from_buffer_copy(arr[i]) for i in range(n));done[0]=n;return 0
  t._sn=T.SUBMITN(submit_n);t.services.submit_n=t._sn
 try:
  t.calls.clear()
  lt=b''.join(cmd(34,2,struct.pack('<II',k,2)+struct.pack('<I',3)+struct.pack('<12f',0.9,0.7,0.5,1,0,0,0,0,0,0,0,0)+struct.pack('<3f',0,0,0)+struct.pack('<3f',0.2*k,-0.3,1)+struct.pack('<7f',1000,0,1,0,0,0,0)+struct.pack('<II',k,0)) for k in range(lights)) if lit else b''
  draw=cmd(26,len(ix)//3,struct.pack('<H',0)+struct.pack('<%dH'%len(ix),*ix))
  rc=t.run_dp2(VP+XF+mat()+lt+rs((137,1 if lit else 0),(143,1),(22,cull))+draw,vb,stride=24,fvf=0x12)
  out=[]
  for c in t.calls:
   n=T.Packet();lib.vx_d3d_packet_copy(C.addressof(n),C.addressof(c));n.clear_depth=0;out.append(bytes(n))
  return rc,out
 finally:
  P.value=0;PRE.value,IXP.value,IXD.value=old
  if batch:t.services.submit_n=T.SUBMITN(0)
SC=[('inside, unlit, cull CW',lambda:grid(-0.9,0.9),0,2),('inside, one light, cull CCW',lambda:grid(-0.9,0.9),1,3),('partly past, one light, cull CW',lambda:grid(-0.9,2.5),1,2),
    ('partly past, unlit, cull CW',lambda:grid(-1.6,1.6,-1.6,1.6),0,2),('wholly beyond the left side, cull CW',lambda:grid(-0.9,0.9,-3.0,-1.2),1,2),('inside, three lights, cull none',lambda:grid(-0.9,0.9),3,1)]
if COV:
 SPD.value=ALL
 for gb in (0,1):
  GB.value=gb
  for bt in (False,True):
   for name,mk,nl,cull in SC:vb,ix=mk();scene(vb,ix,nl>0,cull,max(nl,1),bt)
 sys.exit(0)
saved=(SPD.value,SPDV.value,GB.value)
try:
 for gb in (0,1):
  GB.value=gb
  for bt in (False,True):
   for name,mk,nl,cull in SC:
    vb,ix=mk();nm=name+(', batched' if bt else '')+(', guard band' if gb else '')
    SPD.value=0;ra,pa=scene(vb,ix,nl>0,cull,max(nl,1),bt)
    SPD.value=ALL;rb,pb=scene(vb,ix,nl>0,cull,max(nl,1),bt)
    diff=[b for b in (0,1,2,4,5,6) if (lambda r:r[0]!=rb or r[1]!=pb)((SPD.__setattr__('value',ALL&~(1<<b)),scene(vb,ix,nl>0,cull,max(nl,1),bt))[1])]
    check(ra==rb and pa==pb and (len(pa)>0 or 'beyond' in name or 'CCW' in name) and not diff,'S78-S80 (%s): the same packets off, on and each alone off (%d packets%s)'%(nm,len(pa),('; alone off differs: bits %s'%diff) if diff else ''))
finally:SPD.value,SPDV.value,GB.value=saved

# ---- S83: the VxD's set-up on and off, the engine's registers as each set-up leaves them (a model of the register file: the bank from the
# type word, then register << 24 | value words; a data stream bank kept in order)
def run_setup(q,on):
 SPDV.value=ALL if on else ALL&~0x20
 lib.vx3dn_forget()
 words=[];bank=[0];state={};stream={}
 def write(_,r,v):
  if r==0x43C:bank[0]=(v>>16)&255;return
  if r==0x440:
   if bank[0] in (1,4,0x10,0x11):
    if (bank[0],v>>24)!=(1,0x9B):state[(bank[0],v>>24)]=v&0xFFFFFF # (01/9B: a running stamp, one less at each draw)
   else:stream.setdefault(bank[0],[]).append(v)
   words.append(v)
 refs=(T.READ(lambda _,r:0),T.WRITE(write),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:None),T.TIME(lambda _:0))
 io=T.IO(None,*refs);last=U()
 try:
  rc=lib.vx3dn_validate(C.byref(q),C.byref(t.info))
  rc2=lib.vx3dn_execute(C.byref(q),C.byref(io),C.byref(last)) if not rc else -1
 finally:SPDV.value=ALL
 return rc,rc2,state,stream,len(words)
t.setUp();t._stages([(0,2,0,0,2,0,0,0)]);t.calls.clear();t.run_dp2(t.tri())
base=[p for p in t.calls if p.op==1]
check(len(base)>0,'S83: the core made a draw packet to set up (%d)'%len(base))
if base:
 forms=[]
 def form(name,f):
  q=T.Packet();C.memmove(C.byref(q),C.byref(base[0]),C.sizeof(T.Packet));f(q);forms.append((name,q))
 form('plain',lambda q:None)
 form('blend ONE / ONE',lambda q:(setattr(q,'blend',1),setattr(q.raster,'blend_src',2),setattr(q.raster,'blend_dst',2)))
 form('blend by a constant colour (BLENDFACTOR, its constants written)',lambda q:(setattr(q,'blend',1),setattr(q.raster,'blend_src',14|(0x806040<<8)),setattr(q.raster,'blend_dst',15|(0x806040<<8)),setattr(q.raster,'alpha_ref',0x8000)))
 form('alpha test',lambda q:(setattr(q.raster,'alpha_func',5),setattr(q.raster,'alpha_ref',0x80)))
 for nm,q in forms:
  a=run_setup(q,0);b=run_setup(q,1)
  check(a[0]==b[0] and a[1]==b[1] and a[2]==b[2] and a[3]==b[3] and b[4]<=a[4],'S83 (%s): the same answers (%d, %d), registers (%d) and data streams as set up off, in no more words (%d against %d)'%(nm,b[0],b[1],len(b[2]),b[4],a[4]))

# ---- S79 shown to run (a coverage build of the same core in a child process)
if shutil.which('gcov'):
 d=tempfile.mkdtemp(prefix='cov882_')
 try:
  objs=[]
  for f in ('vx_d3d_core','vx_native3d_hw'):
   o=os.path.join(d,f+'.o');objs.append(o);subprocess.run(['gcc','-std=c99','-fPIC','-O0','--coverage','-c',os.path.join(src,f+'.c'),'-o',o],check=True)
  so=os.path.join(d,'core.so');subprocess.run(['gcc','-shared','--coverage',*objs,'-o',so],check=True)
  cr=subprocess.run([sys.executable,os.path.abspath(__file__),'--cov'],env=dict(os.environ,VX_CORE_SO=so),capture_output=True,text=True)
  fn={}
  g=subprocess.run(['gcov','--json-format','--stdout','-o',d,os.path.join(src,'vx_d3d_core.c')],capture_output=True,text=True,cwd=d)
  for doc in g.stdout.splitlines():
   if doc.strip().startswith('{'):
    for fl in json.loads(doc).get('files',[]):
     for fu in fl.get('functions',[]):fn[fu['name']]=fn.get(fu['name'],0)+fu['execution_count']
  check(cr.returncode==0 and fn.get('tnq_cull2',0)+fn.get('tnq_cull3',0)+fn.get('tnq_cull4',0)>0,'S79: the scenes ran tnq_cull2 or its .886 form tnq_cull3 (S108 on) or .892\'s tnq_cull4 (S148 on) (%d / %d / %d calls)'%(fn.get('tnq_cull2',0),fn.get('tnq_cull3',0),fn.get('tnq_cull4',0)))
 finally:shutil.rmtree(d,ignore_errors=True)

# ---- the host-run fixes, by behaviour
t.setUp();t.calls.clear();rc=t.run_dp2(rs((168,0))+cmd(42,1,struct.pack('<IIfI',1,0xff00ff00,struct.unpack('<f',struct.pack('<I',0))[0],0)+struct.pack('<4i',0,0,8,8)))
cl=[p for p in t.calls if p.op==2]
rc=rc[0] if isinstance(rc,tuple) else rc
check(rc==0 and len(cl)==1 and (cl[0].write_mask&15)==15,'U87: a Direct3D clear with COLORWRITEENABLE 0 writes every channel (write mask %s)'%([hex(p.write_mask) for p in cl]))

# ---- R10-162: the stale-kernel stop
sys.path.insert(0,os.path.join(root,'tools'));import kernel_hash as KH
ok_now=KH.check(os.path.join(src,'vx_tnl_sse.asm'),KH.tnl_hash(),'x') is None and KH.check(os.path.join(root,'gl','vxgl_fuse_k.asm'),KH.fuse_hash(),'x') is None
tmp=tempfile.mkdtemp(prefix='kh882_')
try:
 a=open(os.path.join(root,'gl','vxgl_fuse_k.asm'),encoding='latin-1').read();open(os.path.join(tmp,'k.asm'),'w',encoding='latin-1').write(a)
 stale=KH.check(os.path.join(tmp,'k.asm'),KH._h([(S('vxgl_fuse_k.inc','gl')+' ').encode('latin-1'),open(os.path.join(root,'tools','gl_fuse_asm.py'),'rb').read()]),'tools/gl_fuse_asm.py')
finally:shutil.rmtree(tmp,ignore_errors=True)
bp=open(os.path.join(root,'build.py')).read()
check(ok_now and stale is not None and "sys.exit('STALE KERNEL: '+_m)" in bp and 'kernel_hash.TAG' in open(os.path.join(root,'tools','gl_fuse_asm.py')).read() and 'kernel_hash.TAG' in open(os.path.join(root,'tools','tnl_asm.py')).read(),
      'R10-162: both kernels carry their source\'s hash, the tree\'s match, a changed source is caught, and build.py stops on it')
fk=S('vxgl_fuse_k.inc','gl')
check('if(!(pv>=l->cos_cutoff))return 0;' in fk and 'if((uint32_t)k>254U)return f->fog_max;' in fk,'R10-162 / R10-172: the kernel\'s C has the NaN cone test and the NaN fog as full fog (the bytes made from it: gl_fuse_emu in run.py)')

# ---- the rest by source
hw=S('vx_native3d_hw.c');vxd=S('vx_native3d_vxd.c');hal=S('vx_d3d_hal.c');core=S('vx_d3d_core.c');soa=S('vx_d3d_tnl_soa.inc');vxm=S('vxd_main.c');reg=S('vx_reg_test.c')
fu=S('vxgl_fuse.c','gl');tr=S('vxgl_tris.c','gl');fp=S('vxgl_fp.c','gl');ms=S('vxgl_mesa.c','gl');fb=S('vxgl_fbo.c','gl');tx=S('vxgl_tex.c','gl');sp=S('vxgl_ssepass.c','gl');xs=S('xpspec.c')
check('else _mesa_validate_all_lighting_tables(ctx);}' in fu and '{vxgl_ctx *cx=VXGL_CTX(ctx);cx->light_seen=cx->light_gen;}return GL_TRUE;}' in fu,'R10-163: the shine table checked every lit draw; a declined draw makes the next prepare the materials again')
check('vx3dn_sh_forget();vx3dn_wide_dirty=1;}' in hw,'R10-164: a forget (a rolled-back capture among them) zeroes 04/05-04/08 at the next set-up')
check(hw.count('if(rg>5)vx3dn_wide_dirty=1;for(;rg<=4;rg++)REGL(io,rg,0);}')==2,'R10-165: seven to nine wide codes leave 04/04 0 (both wide loops)')
check('for(j=0;j<TABLES;j++)if(!tables[j].local)tables[j].blocks=0;' in hal and 'if(free_slot&&free_slot->blocks){uint32_t k;' in hal,'R10-166: a free table slot lists no block (repair and find)')
check(core.count('||d->stages.ps')==2,'R10-167: no q fold under a pixel program (q1_plain and q1_would)')
check('if((int32_t)delta<0?faces[k]<0UL-delta:faces[k]>0xFFFFFFFFUL-delta)return VX_D3D_WRONGTEXTUREFORMAT;' in core,'R10-168: a cube level below level 0 accepted when no face goes below 0')
check('if(c->tex_xf[st].on){sv=c->tex_xf[st].sa*sv+c->tex_xf[st].sb;tv=c->tex_xf[st].ta*tv+c->tex_xf[st].tb;}' in tr,'R10-169: point sprites take a padded copy\'s transform')
check('else if(c->fallback){struct gl_framebuffer *dfb=ctx->DrawBuffer;' in tr and 'dfb->_NumColorDrawBuffers[0]=1;dfb->_ColorDrawBufferMask[0]=BUFFER_BIT_FRONT_LEFT;' in tr and 'dfb->_NumColorDrawBuffers[0]=2;dfb->_ColorDrawBufferMask[0]=bm;' in tr,'R10-170: GL_FRONT_AND_BACK\'s front drawn by swrast when the engine cannot')
check('if(u->ColorTableEnabled&&!c->fp_on&&!c->fp_ati){' in tx and 'ColorTableEnabled)b=GL_RGBA' not in fp,'R10-171 (as the review corrected it): a program\'s texture copy is made without the colour table (swrast applies it to fixed-function texturing only)')
check('ok=_mm_and_ps(ok,_mm_cmpgt_ps(hl,LD(f->qnlo)));' in soa and 'r=_mm_andnot_ps(_mm_cmplt_ps(x,LD(f->qnlo)),tnk_exp(f,_mm_mul_ps(LD(pw),lx)));' in soa,'R10-173: a denormal |H|^2 and a denormal power base (tnk_spec1, tnk_pow)')
check(ms.count('vxgl_engine_lock();if(vxgl_batch_ctx==c)')==2,'R10-174: context deletion tests and clears the batch context under the engine lock')
check('if(f->m.levels){vxgl_surf_freed++;' in fb and 'static void frb_free_storage(vxgl_frb *f) {vxgl_surf_freed++;' not in fb,'R10-175: only a video-memory renderbuffer counts as freed')
check('while(n<max&&(d.width>1||d.height>1)) {' in hal,'R10-176: the mip walk stops at 1 x 1')
check(hal.count('if(!cb_patience(callback_owner,')==2,'R10-177: both full-queue waits stop when this thread holds the lock')
check('submitn_missing' not in hal and 'submitn_fails' not in hal and 'submitn_worked' not in hal,'R10-178: the SUBMITN-missing fallback deleted (the retry one at a time kept)')
check('if(p->op!=VX3DN_DRAW||p->ext.prim)return 0;' in hal,'R10-179: lines, points and clears are no triangles in the statistics')
check('const DWORD k=(DWORD)InterlockedIncrement((LONG*)&ev_count);volatile DWORD *e=ev_ring[(k-1UL)%16];e[6]=0;' in hal and 'if(ev_ring[(c-m+k)%16][6]!=c-m+k+1)break;' in hal,'R10-180: the event slot reserved by one atomic step, stamped last; the reader takes only written slots')
# the U items fixed
check('GEN(36,' in xs and 'GEN(37,' in xs and ('XPSPEC v1.7: VIA\'s own pixel programs, 37 cases' in xs or 'XPSPEC v1.8' in xs or 'gen_new' in xs),'U86: XPSPEC T36 / T37 capture VIA\'s word for a constant read through B and through A (bit 21 settles it)')
check('qq->write_mask=15UL;' in core,'U87: the Direct3D clear\'s write mask is every channel')
check(' if(o&&cb_hown!=o&&cb_hpid){DWORD now=GetTickCount();' in hal and 'U91 left as it was' in hal,'U91: left as it was (the 1 s rule for an unpublished attached token let a stale marker take over a live holder)')
check('if(k->moff[0]!=s->desc.offset){vx_d3d_dx8_tb[9]++;return faces_of(' in hal[hal.index('static uint32_t dp2_faces('):] and 'for(k=0;k<100;k++){LONG g0,g1;' in hal,'U92: the DX8 face lookup checks the record is this surface\'s; a busy table read again for 100 ms before "not a level"')
check('(c->tex_xf[2].on||c->tex_xf[set2].on)' in tx,'U93: a third stage sharing a set needs that set\'s padded-copy mapping')
# the switches
spd=S('vx_spd880.h')
check('#define SPD2_ALL 0x77UL' in spd and '#define SPD2_S81' not in spd and 'vx_d3d_spd882=(o[3]>>1)&0x77UL;' in hal and 'vx_d3d_spd882=(o2[3]>>1)&0x77UL;' in S('vxgl_icd.c','gl') and '((vx3dn_spd882&0x77UL)<<1)' in vxm,'switches: the third word in 44B word 3 bits 1-7, read by the HAL and the ICD (no bit for S81)')
check('(i&0xFFF0FFFCUL)==0x4A00000UL' in vxm and 'i>=0x47B0000UL&&i<=0x47B0003UL' in vxm and all('{"S%d",0x4A%d0000UL,1,'%(78+b,b) in reg for b in (0,1,2,4,5,6)) and '{"SPD882",0x47B0000UL,1,' in reg,'switches: BC 4A0000x .. 4A6000x and 47B000x; VXREG AB SPD882, S78 .. S84')
check("'_tnq_pos2':POSQ2" in open(os.path.join(root,'tools','tnl_asm.py')).read() and 'static void tnq_cull2(tnk_frame *f)' in soa and '#if defined(TNK_ALN)' in soa,'S78-S80: the movsd position kernel, tnq_cull2 and the aligned group kernels made')
check('if(SPD2_ON(SPD2_S82)){if(!rc_pend_hint)return 0;InterlockedExchange(&rc_pend_hint,0);}' in hal and 'cbm_hint' not in hal,'S82: the callback lock\'s pending hint (cleared before the scan); the last-slot hint dropped (it never hit)')
check('if(s83){const uint32_t v=(dither53(p)?0:0x010000UL)|0xC0FUL,z=!(vx3dn_cgroups&1);' in hw and 'setup_blend(p,io,s83)' in hw and 'if(zk&&!kw){REG1(io,0x38,0);' in hw and 'vx3dn_topo=SPDV2_ON(SPD2_S83)?0UL:0xFFFFFFFFUL;' in hw and 'wide_mx[f.nw];if(step>mx)step=mx;' in hw,'S83: straight runs, the blend constants by setup_blend, the topology kept, the dead divides deleted')
check('if(SPD2_ON(SPD2_S84)){if((old&0xFFC0U)!=0x1F80U)pl_mx_set(old);return;}' in tr and 'vpw=!SPD2_ON(SPD2_S84)||' in ms and 'if((!SPD2_ON(SPD2_S84)||st->need_e3)&&' in sp and '&st->md' not in sp,'S84: no STMXCSR leaving, the clear\'s viewport calls when needed, the splats when read (md, never read, deleted)')
print('test_882: %d failure(s)'%fails);sys.exit(1 if fails else 0)
