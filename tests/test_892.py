#!/usr/bin/env python3
"""test_892.py (.892): CRITIQUE_R16B_890 (R10-342 to R10-353, S147 to S150).
Behaviour where the host runs it: each speed item on against off on the same input (S147's bound, S148's T&L kernels in the core's
T&L scenes, S149's band floats and busy count, S150's ring-0 set-up writes for every primed state), word for word; R10-353 by the
whole suite (the feature word gone: every contract test runs the one path there is) and by source here. The kernels' bytes against
their C (tnq_cull4, tnq_attr3) are in tests/test_tnq_asm.c (the suite runs it).
python3 tests/test_892.py     (exit 1 on a difference)"""
import re,os,sys,struct,random,subprocess,tempfile,ctypes as C
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
sys.path.insert(0,here)
def _check0(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
_SUP893=['version: build 892', 'the sixth word: S147-S150 added', 'VXREG v4.36: AB rows S147-S150'] # .893: decided after T890 (VX855) or the word / VXREG / build moved on: checked by test_893.py from .893 on
_SUP896=['S150: the three primed paths'] # .896 (T893 on both VX855 units and the VX900: S123-S153 fixed on or deleted; the build, the word, VXREG and VXPAL8 moved on): test_896.py
_SUP900L=('R10-342:','R10-351:',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 if any(name.startswith(x) for x in _SUP896) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=896:
  print('gone  '+name+' (.896: see test_896.py)');return
 if any(name.startswith(x) for x in _SUP893) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=893:
  print('gone  '+name+' (.893: see test_893.py)');return
 _check0(ok,name)
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
bp=open(os.path.join(root,'build.py')).read();sp=S('vx_spd880.h');reg=S('vx_reg_test.c')
check("DRV_VER_BUILD=892" in bp and "DRV_VER_BUILD=891" not in bp and '10.892.0.0' in S('vx85598.inf','src/res'),'version: build 892 in build.py and the INF source')
import test_core as T
lib=T.lib;U=T.U
want=0x7F93B7|(0xF<<24)
w6=U.in_dll(lib,'vx_d3d_spd888');w3=U.in_dll(lib,'vx3dn_spd888')
check(want==0xF7F93B7 and w6.value==want and w3.value==want and 'SPD_FITS(150,123,s150)' in sp and all('#define SPD6_S%d SPD6_BIT(%d)'%(k,k) in sp for k in (147,148,149,150)),
      'the sixth word: S147-S150 added (bits 24-27; bit 23 held for S146), every item on at boot (0xF7F93B7)')
check(all('{"S%d",0x%XUL,1,'%(k,0x4D00000+((k-123)<<4)) in reg for k in (147,148,149,150)) and 'VXREG v4.36 AB' in reg and "getattr(self,'spd888',0xF7F93B7)" in S('directdraw.py','verification'),
      'VXREG v4.36: AB rows S147-S150; the emulated VxD answers the new word')
# ---- R10-342 .. R10-352 by source
vxd=S('vx_native3d_vxd.c');hw=S('vx_native3d_hw.c');hal=S('vx_d3d_hal.c');tnl=S('vx_d3d_tnl.inc');lb=S('vxd_lib.c');fl=S('vx855_flip.c');vm=S('vxd_main.c')
check('const uint32_t opcf=p?(p->op|(p->clear_flags&0xFFFFFFUL)<<8):0' in vxd,'R10-342: the slow submit\'s record taken from the packet before the lock, once')
check('again=p->op==VX3DN_DRAW&&vx3dn_stage<3;' in vxd,'R10-343: a packet lost before any primitive word (stage 0 too) is sent once more')
check('if(!vx3dn_fr_pend){cs_leave();break;}' in vxd and 'if(fr_seq!=seq){seq=fr_seq;t0=tp=now;ext=0;' in vxd,'R10-344: the ring flip wait follows a newer flip (its own clock) instead of leaving')
check('if(xp_tag<0x800000UL)xp_tag=0xFFFFFDUL;' in hw,'R10-345: the XP tag wraps to FFFFFD (FFFFFE is the reset value)')
check('fpu_wait_n++' in hal and 'fpu_bad_n=n;fpu_wait_n=wn;if(fpu_bad_all&&free_)fpu_bad_all=0;' in hal and 'b=fpu_bad_all||((fpu_bad_n||fpu_wait_n)?fpu_bad_me():0)' in hal,
      'R10-346: a waiting verdict refuses its own process only; every process only when neither table has room; counts stored once')
check(hal.count('!(p->dwFlags&3)')==2,'R10-347: the T&L whole-buffer bind and the zero-length exception test both flags')
check('InterlockedExchange(&fq_over,1);InterlockedExchange(&q_dirty,1);' in hal and 'vx_d3d_fq_lost_done++' in hal,'R10-348: a forget queue that gave up marks every live context lost at the next drain')
check('if(!(ndl>0.0f))continue;' in tnl and 'if(tn_inf(qq))qq=1.0f;' in tnl,'R10-349: a NaN N.L adds nothing; an infinite q divides as 1')
check('RegReadConfBuf_t RegReadConfBuf;' in lb and 'static RegReadConfBuf_t' not in lb,'R10-350: RegReadConf\'s buffer on the caller\'s stack (two callers at once had one buffer)')
check('vx_flip_noblank_once&&(inj&1)' in fl and '(vx_flip_lost_once&&(inj&2))' in fl and '(params->tagProcess==vx_inj_proc[1]?1UL:0UL)|(params->tagProcess==vx_inj_proc[2]?2UL:0UL)' in vm
      and 'const DWORD cmd=inBuf[0];' in vm,'R10-351: the flip one-shots told to the flip code as a mask (not hidden and put back); 2D_CTRL reads its word once')
check('if(op<4&&GB_BENCHED_ME()){vx3dn_giveup_guard[4]++;cs_leave();return VX3DN_LOST;}' in vxd,'R10-352: a benched process\'s queries answer LOST')
# ---- R10-353: the feature word and the guard switch gone
src=''.join(open(os.path.join(dp,f),encoding='latin-1').read() for d in ('src','gl') for dp,_,fs in os.walk(os.path.join(root,d)) for f in fs if f.endswith(('.c','.h','.inc')))
code=re.sub(r'/\*.*?\*/','',src,flags=re.S) # (the code without its comments)
check(not re.search(r'\bvx_d3d_feat\b',code) and 'vx_d3d_feat_cfg=' not in src and not re.search(r'#define VX_F_',src),'R10-353: vx_d3d_feat, vx_d3d_feat_cfg and the VX_F_ bits gone')
check(not re.search(r'\bvx3dn_guard\b',code) and '0xFFFFFE30UL' not in S('vx855_2d.c') and not re.search(r'\bvxd_guard\b',re.sub(r'/\*.*?\*/','',S('vx_game_test.c'),flags=re.S)),
      'R10-353: the guard switch gone (vx3dn_guard, control 0xFFFFFE30-32, VXGAME\'s noguard calls)')
check('if(o[3]&0x80000000UL)vx_d3d_prepack=(o[3]>>26)&1;' in hal and 'out[3]=0x84000000UL;' in S('vx855_2d.c'),'R10-353: the HAL takes only the prepack bit of the VxD\'s word (bit 31 valid, bit 26 prepack)')
check('o[7]>>23' not in hal and 'off<=shared_hal->vramSize&&VX3DN_HS_SLOTS*VX3DN_HS_SLOT<=shared_hal->vramSize-off' in hal and '|0x800000UL /* .878: bit 23 SPD878 */' not in vm,
      'R10-353: word 7 bit 23 freed and no longer tested; the slots\' range test overflow-safe')
check('p->dwTextureCaps=1|2|4|8|0x400|0x800;' in hal and 'global_caps.dwNumTextureFormats=13;' in hal and 'p->dwTextureAddressCaps=1|2|4|0x10|8;' in hal and 'out[1086]=1;' in hal,
      'R10-353: the caps offer what the driver always draws (projected, cube, border, bump formats, four stages)')
core=S('vx_d3d_core.c')
cc_=re.sub(r'/\*.*?\*/','',core,flags=re.S)
check('one_pk' not in cc_ and 'close_slot' not in cc_ and 'tc.guard' not in cc_ and ',one,' not in cc_,'R10-353: the unbatched single packet (one_pk, close_slot) and tc.guard deleted')
# overflow-safe range: an offset near the top of 32 bits passed the old sum
r=subprocess.run(['gcc','-x','c','-','-o',os.path.join(tempfile.gettempdir(),'t892r')],input=r'''#include <stdio.h>
#include <stdint.h>
int main(void){uint32_t vs=0x8000000u,slot=4096u*64u,off=0xFFFFF000u;int old=off+slot<=vs,nw=off<=vs&&slot<=vs-off;printf("%d %d\n",old,nw);return !(old==1&&nw==0);}''',capture_output=True,text=True)
o=subprocess.run([os.path.join(tempfile.gettempdir(),'t892r')],capture_output=True,text=True) if r.returncode==0 else None
check(o is not None and o.returncode==0,'R10-353: an offset whose end wraps past 4 GB passed the old test and is refused now (%s)'%(o.stdout.strip() if o else r.stderr[:80]))
# ---- S147: the bound, old against new, over random FBHDA fields (powers of two and others)
a3=S('3d_accel.h');defs='\n'.join(l for l in a3.split('\n') if l.startswith(('#define VX_PRIM_ROUND','#define VX_PRIM_BYTES','#define VX_MONO_CURSOR_OFF')))
fv=re.search(r'#define FB_VESA_MODES\s+(\S+)',a3)
mb=re.search(r'#define VX_MONO_CURSOR_BYTES\s+(\S+)',a3+S('vx_native3d.h')+S('vx855_2d.h'))
pb=vxd[vxd.index('static uint32_t prim_bound(void) {'):vxd.index('static void info_x(vx3dn_info *i,int note);')]
prog=r'''#include <stdio.h>
#include <stdint.h>
typedef struct {uint32_t flags,pitch,stride,system_surface;} fb_t;static fb_t H,*hda=&H;static uint32_t vx3dn_spd888;
#define SPD6_S147 (1UL<<24)
#define FB_VESA_MODES %s
#define VX_MONO_CURSOR_BYTES %s
%s
%s
static uint32_t rs=147;static uint32_t rn(void){rs=rs*1103515245u+12345u;return rs>>1;}
int main(void){int i,bad=0;static const uint32_t pp[]={640,1024,1280,1600,2048,2560,4096,800,3200,5120,1366*4,1920*4,7680};
 for(i=0;i<400000;i++){uint32_t a,b;H.flags=(rn()&3)?FB_VESA_MODES:0;H.pitch=(rn()&7)?pp[rn()%%13]:(rn()&1?0:rn()%%9000);H.stride=rn()%%(H.pitch?H.pitch*2000u:9000000u);
  H.system_surface=rn()&0x3FFFFFF;vx3dn_spd888=0;a=prim_bound();vx3dn_spd888=SPD6_S147;b=prim_bound();if(a!=b){bad++;if(bad<4)printf("%%u %%u %%u: %%u %%u\n",H.pitch,H.stride,H.flags,a,b);}}
 printf("%%d\n",bad);return bad!=0;}'''%(fv.group(1) if fv else '1',mb.group(1) if mb else '1024',defs,pb)
exe=os.path.join(tempfile.gettempdir(),'t892b')
r=subprocess.run(['gcc','-x','c','-','-O1','-o',exe],input=prog,capture_output=True,text=True)
o=subprocess.run([exe],capture_output=True,text=True) if r.returncode==0 else None
check(fv is not None and mb is not None and o is not None and o.returncode==0,'S147: prim_bound on and off give the same bound, 400000 random modes (%s)'%((o.stdout.strip() if o else r.stderr[:120])))
# ---- S148 / S149: the core's packets with the item on and off (T&L scenes for S148; fast triangles across the band for S149)
def used(p):d=T.Packet();lib.vx_d3d_packet_copy(C.byref(d),C.byref(p));return bytes(d)
src839=open(os.path.join(here,'test_839.py')).read();src839=src839[:src839.index('import json,hashlib')]
g={'__name__':'t892','__file__':os.path.join(here,'test_839.py')}
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()):exec(compile(src839,'test_839.py','exec'),g)
def tl_scenes():
 out=[]
 for N,lit,cull,seed in ((10,0,1,1),(10,1,3,2),(24,0,3,1),(24,1,1,2),(24,1,3,1)):
  U.in_dll(lib,'vx_d3d_tnl').value=1
  for n in ('vx_d3d_prepack','vx_d3d_ixpass','vx_d3d_indexed'):U.in_dll(lib,n).value=1
  t,cmds,vb=g['scene'](N,lit,cull,seed);t.calls.clear();rc=t.run_dp2(cmds,vb,stride=36,fvf=0x152);out.append((rc,[used(p) for p in t.calls]))
 return out
def onoff(bit,fn):
 w6.value=want&~bit;a=fn();w6.value=want;b=fn();return a,b
a,b=onoff(1<<25,tl_scenes)
check(a==b and sum(len(x[1]) for x in a)>20,'S148: the T&L scenes\' packets the same with tnq_cull4 / tnq_attr3 and with tnq_cull3 / tnq_attr2 (%d packets)'%sum(len(x[1]) for x in a))
def fast_tris():
 out=[];rnd=random.Random(149)
 for it in range(300):
  t=T.Contract('test_tnl');t.setUp();n=rnd.randint(3,40)
  pts=[(rnd.choice([rnd.uniform(-40,104),rnd.uniform(-0.6,0.6),rnd.uniform(63.4,64.6),-0.5,64.0]),rnd.choice([rnd.uniform(-40,104),-0.5,rnd.uniform(-0.6,0.6)])) for _ in range(n)]
  vb=b''.join(struct.pack('<4fI',x,y,.5,1.,0xA5000000|k) for k,(x,y) in enumerate(pts))
  tris=[tuple(rnd.randrange(n) for _ in range(3)) for _ in range(rnd.randint(1,30))]
  if it%3==0:t.context.state.rs[28]=0
  t.calls.clear();rc=t.run_dp2(t._itl(tris),vb);out.append((rc,[used(p) for p in t.calls]))
 return out
a,b=onoff(1<<26,fast_tris)
check(a==b and sum(len(x[1]) for x in a)>100,'S149: random triangles around the clip edges (the band at -0.5, inside, outside): the same packets with the floats kept and made each time (%d packets)'%sum(len(x[1]) for x in a))
hn=(U*8).in_dll(lib,'vx_d3d_hs_n');lib.vx_d3d_hs_mask.argtypes=[U,U];rnd=random.Random(1490);bad=0
for k in range(20000):
 lo=rnd.getrandbits(32) if k%5 else (0,0xFFFFFFFF,1,0x80000000,0x55555555)[k//5%5];hi=rnd.getrandbits(32) if k%7 else 0
 w6.value=want&~(1<<26);lib.vx_d3d_hs_mask(lo,hi);x=hn[6];w6.value=want;lib.vx_d3d_hs_mask(lo,hi);y=hn[6]
 if x!=y or y!=bin(lo).count('1')+bin(hi).count('1'):bad+=1
check(bad==0,'S149: vx_d3d_hs_mask\'s count by SWAR the same as the 64-step count, 20000 masks')
# ---- S150: ring 0's set-up, every write, with the item on and off, for each primed state and a wide draw before
def trace(p):
 tr=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:tr.append((r,v))),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:None),T.TIME(lambda _:0))
 io_=T.IO(None,*refs);last=U();rc=lib.vx3dn_execute(C.byref(p),C.byref(io_),C.byref(last));return rc,tr
pk=[]
t=T.Contract('test_tnl');t.setUp();r=t.context.state.rs
streams=[(t.tri(),None),(T.rs((15,1),(24,0x40),(25,5))+t.tri(),None),(T.rs((26,1))+t.tri(),None),(T.rs((27,1),(19,5),(20,6))+t.tri(),None)]
for s,_ in streams:t.calls.clear();t.run_dp2(s);pk+=[T.Packet.from_buffer_copy(bytes(p)) for p in t.calls]
t.context.depth=T.Surface(0x10000,256,64,64,13);t.calls.clear();t.run_dp2(T.rs((52,1),(53,1),(54,1),(55,3),(56,8),(57,1),(58,255),(59,255))+t.tri());pk+=[T.Packet.from_buffer_copy(bytes(p)) for p in t.calls]
t=T.Contract('test_tnl');t.setUp();T2,D,CUR=2,0,1;t._stages([(5,4,T2,D,2,T2,D,0)])
for wrap in (0,1,3,15):
 vb=b''.join(struct.pack('<4fI2f',x,y,.5,1.,0xA0C08040,x/64,y/64) for x,y in [(8,8),(56,8),(8,56)]);t.context.state.rs[128]=wrap;t.calls.clear();t.run_dp2(t.tri(),vb,stride=28,fvf=0x144)
 pk+=[T.Packet.from_buffer_copy(bytes(p)) for p in t.calls]
t._reset_stages()
cg=U.in_dll(lib,'vx3dn_cgroups');wd=U.in_dll(lib,'vx3dn_wide_dirty');w3c=w3.value;bad=0;n=0;nw=[0,0]
for p in pk:
 for g_ in (0,1,2,3):
  for d_ in (0,1):
   res=[]
   for on in (0,1):
    cg.value=g_;wd.value=d_;w3.value=want if on else want&~(1<<27);res.append(trace(p))
   n+=1;nw[0]+=len(res[0][1]);nw[1]+=len(res[1][1])
   if res[0]!=res[1]:bad+=1
cg.value=0;wd.value=0;w3.value=w3c
check(bad==0 and n>=60 and len(pk)>=9,'S150: ring 0\'s writes the same with the primed set-up direct and the wrap loop skipped: %d packets x 4 primed states x a wide draw before or not (%d writes each way)'%(len(pk),nw[0]))
hws=S('vx_native3d_hw.c')
check('k<4&&(w||!(vx3dn_spd888&SPD6_S150))' in hws and hws.count('(vx3dn_spd888&SPD6_S150)')==4,'S150: the three primed paths and the wrap loop under the live switch')
check('S138 (va_filled by a multiply)' in S('SPEED.TXT','.') and 'S147' in S('SPEED.TXT','.'),'S147: va_filled\'s divide by a multiply not taken again (S72, dumped in .882B); SPEED.TXT says so')
print('test_892: %d failure(s)'%fails);sys.exit(1 if fails else 0)
