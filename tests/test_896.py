#!/usr/bin/env python3
"""test_896.py (.896): T893 on both VX855 units (and the VX900, .895) decided every item of the sixth word that .888 - .893 added.
Fixed on (wins and noise): S123, S124, S125, S128, S135, S144, S147, S148, S149, S150, S152, S153. Deleted (losses): S145 (and S151, .895).
The word now holds only S155-S157 (bits 4, 7, 8: 0x190); every other bit reaches nothing. S128 is the DRV's only palette path (one VxD call
a palette change); S148's kernels are the only ones (tnq_attr2 and tnq_cull3 gone from the C, the asm and the sizes); S144's bumps are
gone (Lock and Unlock bump only for a surface that is no execute buffer, as with S144 on). VXREG v4.40, VXPAL8 v1.6 (S128's F0 / F1 / G gone).
python3 tests/test_896.py     (exit 1 on a difference)"""
import re,os,sys,subprocess
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP897=['version: build 896','the sixth word: only S155-S157','every live item on at boot (0x190)',"the core's word at load: 0x190",'VXREG v4.40'] # .897: S158 (bit 9) added, the build and VXREG moved on: test_897.py
_SUP899=['VXPAL8 v1.6', 'QUICK: VXPAL8 v1.6'] # .899 (T897 on all three boards: S146, S155-S157 fixed on, S158 deleted; the build, the word, VXREG, VXPAL8 and the kernel's entries moved on): test_899.py
_SUP900A_R17D=['S150 fixed on: the primed set-ups','S148 fixed on: the T&L calls'] # (.900C: S205's _b builds beside tnq_attr3 / tnq_cull4: test_900c.py) # .900A (CRITIQUE_R17D: S198 is a live switch in vx_native3d_hw.c again): test_900a.py
def check(ok,name):
 if any(name.startswith(x) for x in ['S147 fixed on: the primary']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=10:
  print('gone  '+name+' (.900J: see test_900j.py)');return
 if any(name.startswith(x) for x in _SUP900A_R17D) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 if any(name.startswith(x) for x in _SUP899) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=899:
  print('gone  '+name+' (.899: see test_899.py)');return
 if any(name.startswith(x) for x in _SUP897) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=897:
  print('gone  '+name+' (.897: see test_897.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=open(os.path.join(root,'build.py')).read()
check('DRV_VER_BUILD=896' in bp and 'DRV_VER_BUILD=895' not in bp and '10.896.0.0' in S('vx85598.inf','src/res'),'version: build 896 in build.py and the INF source')
DEC=(123,124,125,128,135,144,145,147,148,149,150,152,153)
sp=nc(S('vx_spd880.h'))
check('#define SPD6_ALL (SPD6_S155|SPD6_S156|SPD6_S157)' in sp and not any('SPD6_S%d '%s in sp for s in DEC) and 'SPD_FITS' not in sp,
      'the sixth word: only S155-S157 defined, SPD6_ALL their three bits')
check("getattr(self,'spd888',0x190)" in S('directdraw.py','verification') and 'uint32_t vx3dn_spd888=SPD6_ALL;' in S('vx_native3d_hw.c'),'every live item on at boot (0x190): the VxD and the emulated one')
# no code reads a decided item's bit any more (comments may name them)
code=''
for d in ('src','gl'):
 for dp,_,fs in os.walk(os.path.join(root,d)):
  for f in fs:
   if f.endswith(('.c','.h','.inc')):code+=nc(open(os.path.join(dp,f),encoding='latin-1').read())
left=[s for s in DEC if re.search(r'SPD6_S%d\b'%s,code)]
check(not left,'no code reads S123-S153 (left: %s)'%left)
reg=S('vx_reg_test.c')
check('VXREG v4.40' in reg and not any('{"S%d",0x4D00'%s in reg for s in DEC) and '{"S155",0x4D00040UL' in reg and '{"S156",0x4D00070UL' in reg
      and '{"S157",0x4D00080UL' in reg and '{"S146",0xDB000100UL' in reg and '{"SPD888",0x4DF0000UL' in reg,'VXREG v4.40: the decided rows gone; SPD888, S146, S155-S157 kept')
# S128: the palette range the DRV's one path
vm=S('vxd_main.c');pm=S('pm16_calls.c');pa=S('palette.c');ah=S('3d_accel.h')
m=re.search(r'case OP_FBHDA_PALETTE_SET:(.*?)break;',vm,re.S);m2=re.search(r'case OP_FBHDA_PALETTE_RANGE:(.*?)break;',vm,re.S)
check(m is not None and 'Client_ECX =' not in nc(m.group(1)) and m2 is not None and 'spd888' not in m2.group(1),'S128 fixed on: the VxD\'s single colour no longer answers a switch; its range takes every good range')
check('fbhda_pal_range' not in pm+pa+ah and 'if( bCount && FBHDA_palette_range( bStart, bCount, &lpPal[bStart] ) ) return;' in pa and 'return status != 0;' in pm,
      'S128 fixed on: the DRV asks for the range every palette change (one a colour only when the VxD refuses a range)')
# S145 deleted
tnl=S('vx_d3d_tnl.inc')
check('(ssrc||((s->mspec[0]!=0.0f' in tnl and '(s->ssrc||((s->mspec[0]!=0.0f' in tnl and 'SPD6_S145' not in nc(tnl),'S145 deleted: a vertex-colour specular source lights as before .891 (both spec_on tests)')
check('.896: S145 deleted' in open(os.path.join(root,'tests','tnl_light_cases.py')).read(),'S145: tests/tnl_light_cases.py still lights black lights to a specular of 0 with bit 22 set and clear (the suite runs it)')
# S148 fixed on: the old kernels gone everywhere
soa=nc(S('vx_d3d_tnl_soa.inc'));asm=open(os.path.join(root,'src','vx_tnl_sse.asm'),encoding='latin-1').read();sz=S('vx_tnl_sizes.inc')
ta=open(os.path.join(root,'tools','tnl_asm.py')).read();ks=open(os.path.join(root,'tests','tnl_kernels.s'),encoding='latin-1').read()
check('#define TNQ_ATTR(f_) tnq_attr3(f_)' in tnl and re.search(r'\btnq_cull4\(tnkp\);',nc(tnl)) and 'tnq_cull3' not in nc(tnl) and 'tnq_attr2' not in nc(tnl),'S148 fixed on: the T&L calls tnq_attr3 and tnq_cull4 only')
check(not re.search(r'tnq_(attr2|cull3)\b',soa+asm+sz+ks) and "'_tnq_attr2'" not in ta and "'_tnq_cull3'" not in ta and '_tnq_attr3' in asm and '_tnq_cull4' in asm,
      'S148: tnq_attr2 and tnq_cull3 gone from the C, the assembled kernels, their sizes and the generator')
tq=open(os.path.join(root,'tests','test_tnq_asm.c'),encoding='latin-1').read()
check('tnq_attr2' not in nc(tq) and 'tnq_cull3' not in nc(tq) and 'tnq_attr3_asm(&fb)' in tq and 'tnq_cull4_asm(&fb)' in tq,'S148: the kernel byte test compares attr3 and cull4, C against kernel')
# S144 fixed on
dd=nc(S('vx_ddraw.c'));hal=nc(S('vx_d3d_hal.c'));dx8=nc(S('vx_d3d_dx8.inc'))
check('TPL_BUMP' not in dd and 'RS_BUMP_S114' not in hal and 'vx_d3d_rs_epoch++' not in dx8,'S144 fixed on: the bumps only S114 needed are gone (DirectDraw, the HAL, the DirectX 8 shader changes)')
lk=re.search(r'DWORD WINAPI VXLock\(.*?return r;\}',dd,re.S);ul=re.search(r'DWORD WINAPI VXUnlock\(.*?return r;\}',dd,re.S)
check(lk and ul and all('if(!eb)RS_BUMP();vx_dd_cbid=' in re.sub(r'\s+','',x.group(0)).replace('if(!eb)RS_BUMP();vx','if(!eb)RS_BUMP();vx') and 'else' not in x.group(0) for x in (lk,ul)),
      'S144: Lock and Unlock bump for a surface that is no execute buffer, and always mark the callback done (no else left over)')
# S147, S149, S150, S152, S153 fixed on
n3v=nc(S('vx_native3d_vxd.c'));hw=nc(S('vx_native3d_hw.c'));core=nc(S('vx_d3d_core.c'))
pb=re.search(r'static uint32_t prim_bound\(void\) \{.*?\+VX_MONO_CURSOR_BYTES;\}',n3v,re.S)
check('vx3dn_spd888' not in n3v and pb is not None and pb.group(0).count('return')==1,'S147 fixed on: the primary\'s bound has one form')
check('n=pop32(lo)+pop32(hi);vx_d3d_hs_n[6]=n;' in core and 'const float gxl=tc.gbf[0],gxr=tc.gbf[1],gyt=tc.gbf[2],gyb=tc.gbf[3];' in core,'S149 fixed on: the SWAR count and the float band only')
check(hw.count('if(vx3dn_cgroups&1){')>=2 and 'if((vx3dn_cgroups&2)&&!vx3dn_wide_dirty){' in hw and 'for(k=0;k<4&&w;k++){' in hw and 'SPD6' not in hw.replace('SPD6_ALL',''),'S150 fixed on: the primed set-ups and no wrap loop without a wrap')
check('w[5]=soff?(pc==p?u32(p+soff):cs_spec(p,pc,soff)):0xFF000000UL;' in core and 'gix_add16(ix,(const uint8_t*)gix_keep,3*nk,d);' in core and 'ix[j]=(uint16_t)(gix_keep[j]+d)' not in core,'S152, S153 fixed on')
# GL: S123, S124, S125, S135
icd=nc(S('vxgl_icd.c','gl'));sse=nc(S('vxgl_ssepass.c','gl'));fu=nc(S('vxgl_fuse.c','gl'))
check('if(!st_want&&!log_on)r=DeviceIoControl(' in icd and 'if(vs_per&&vs_gen_ok&&vs_gen==vxgl_mode_gen)return vs_per;' in icd and 'static __int64 vs_q(__int64 a,__int64 per) {if(a>=0){' in icd,'S123, S124 fixed on')
check('LANE_U(st->sh[0],v)<=0x437F0000UL' in sse and 's135' not in sse and 'if(keep!=1){' in sse and 'if(vxgl_ssepass_sse2){vk_pack(' in sse and 'const int skip=!ctx->Light.ColorMaterialEnabled&&' in fu,'S125, S135 fixed on')
# the core: every former bit reaches nothing (random fast triangles, the word 0x190, 0 and all ones)
sys.path.insert(0,here);os.chdir(root)
r=subprocess.run(['gcc','-std=c99','-shared','-fPIC','-O2','src/vx_d3d_core.c','src/vx_native3d_hw.c','-o','tests/core.so'],capture_output=True,text=True)
check(r.returncode==0,'the core builds')
import ctypes as C,random,struct
import test_core as T
lib=T.lib
w6=C.c_uint32.in_dll(lib,'vx_d3d_spd888')
check(w6.value==0x190,'the core\'s word at load: 0x190 (%08X)'%w6.value)
def used(p):d=T.Packet();lib.vx_d3d_packet_copy(C.byref(d),C.byref(p));return bytes(d)
def fast_tris(spec):
 out=[];rnd=random.Random(896)
 for it in range(160):
  t=T.Contract('test_tnl');t.setUp();n=rnd.randint(3,40)
  pts=[(rnd.choice([rnd.uniform(-40,104),rnd.uniform(-0.6,0.6),64.0,-0.5,rnd.uniform(0,64)]),rnd.choice([rnd.uniform(-40,104),-0.5,rnd.uniform(0,64)])) for _ in range(n)]
  if spec:
   vb=b''.join(struct.pack('<4fII',x,y,rnd.random(),rnd.uniform(0.01,2),0xA5000000|k,0x80000000|(k*0x10101)) for k,(x,y) in enumerate(pts));fvf=0x0C4;stride=24
  else:
   vb=b''.join(struct.pack('<4fI',x,y,rnd.random(),rnd.uniform(0.01,2),0xA5000000|k) for k,(x,y) in enumerate(pts));fvf=None;stride=None
  tris=[tuple(rnd.randrange(n) for _ in range(3)) for _ in range(rnd.randint(1,30))]
  t.context.state.rs[22]=rnd.choice([1,2,3]);t.calls.clear()
  rc=t.run_dp2(t._itl(tris),vb) if not spec else t.run_dp2(t._itl(tris),vb,stride=stride,fvf=fvf)
  out.append((rc,[used(p) for p in t.calls]))
 return out
for spec in (0,1):
 try:
  w6.value=0x190;a=fast_tris(spec);w6.value=0;b=fast_tris(spec);w6.value=0xFFFFFFFF;c=fast_tris(spec);w6.value=0x190
  check(a==b==c and sum(len(x[1]) for x in a)>60,'%s: random triangles give the same packets with the word 0x190, 0 and all ones (%d packets)'%('specular vertices' if spec else 'colour vertices',sum(len(x[1]) for x in a)))
 except TypeError as e:
  w6.value=0x190;check(False,'the harness takes a stride and FVF (%s)'%e)
pal=S('vx_pal8_test.c')
check('VXPAL8 v1.6' in pal and 's128(' not in pal and "'0',\"F with S128 off" not in pal and 's156(order[r])' in pal,'VXPAL8 v1.6: S128\'s F0, F1 and G gone; variant F checks the range path, S156 still A/B\'d')
mq=open(os.path.join(root,'tools','pkg','make_quick.py')).read()
check('VXPAL8 v1.6' in mq and "if 'SDIB' in extra:" in mq and "if 'XPNEW' in extra:" in mq,'QUICK: VXPAL8 v1.6, VXSDIB, XPSPEC new')
print('%s: %d wrong'%('FAILED' if fails else 'PASSED',fails));sys.exit(1 if fails else 0)
