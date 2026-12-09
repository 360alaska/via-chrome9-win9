#!/usr/bin/env python3
"""test_893.py (.893): T890's verdicts on the VX855 (the sixth word one item at a time, A-B-B-A; with the advisor's reading of the
same logs): S130, S131, S132, S141, S143 won and S138, S140 were noise: hard-coded on, their switches gone. S139 and S142 lost: deleted.
S127 (VXI_HW -0.84% on the VX855, -0.49% with every item on on the VX900, against VXJ_HW +1.05%) split into its three parts as live
items S151 (the fast path's x / y as floats), S152 (the pre-transformed vertex's specular word direct), S153 (gl_ix_fan's add by
VXS_ADD16), so the part that costs VXI can be found. S151 and S152 are run on and off here on the same draws (the same packets); S153's
add against the loop it replaces; the kernels S138 / S140 made the only form by tests/test_hal_asm.c (the suite runs it).
python3 tests/test_893.py     (exit 1 on a difference)"""
import re,os,sys,struct,random,subprocess,tempfile,ctypes as C
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
sys.path.insert(0,here)
_SUP894=['version: build 893','the sixth word: S127','VXREG v4.37','S151-S153: each part'] # .895: S151 deleted (T893) too # .894: the build, the word and VXREG moved on (S155-S157 on bits 4, 7, 8): checked by test_894.py
def check(ok,name):
 global fails
 if any(name.startswith(x) for x in _SUP894) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=894:
  print('gone  '+name+' (.894: see test_894.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S) # (the code without comments)
bp=open(os.path.join(root,'build.py')).read();sp=S('vx_spd880.h');reg=S('vx_reg_test.c')
check("DRV_VER_BUILD=893" in bp and "DRV_VER_BUILD=892" not in bp and '10.893.0.0' in S('vx85598.inf','src/res'),'version: build 893 in build.py and the INF source')
import test_core as T
lib=T.lib;U=T.U
bits=(123,124,125,128,135,144,145,147,148,149,150,151,152,153);want=0
for b in bits:want|=1<<(b-123)
w6=U.in_dll(lib,'vx_d3d_spd888');w3=U.in_dll(lib,'vx3dn_spd888')
gone=(127,130,131,132,138,139,140,141,142,143)
check(want==0x7F601027 and w6.value==want and w3.value==want and 'SPD_FITS(153,123,s153)' in sp and all('#define SPD6_S%d SPD6_BIT(%d)'%(k,k) in sp for k in (151,152,153))
      and not any('#define SPD6_S%d '%k in sp for k in gone),'the sixth word: S127, S130-S132, S138-S143 gone (bits free), S151-S153 added, every live item on at boot (0x7F601027)')
check(all('{"S%d",0x%XUL,1,'%(k,0x4D00000+((k-123)<<4)) in reg for k in (151,152,153)) and not any('{"S%d",'%k in reg for k in gone) and 'VXREG v4.37' in reg
      and "getattr(self,'spd888',0x7F601027)" in S('directdraw.py','verification'),'VXREG v4.37: AB rows S151-S153, the decided rows gone; the emulated VxD answers the new word')
src=nc(''.join(open(os.path.join(dp,f),encoding='latin-1').read() for d in ('src','gl') for dp,_,fs in os.walk(os.path.join(root,d)) for f in fs if f.endswith(('.c','.h','.inc'))))
check(not re.search(r'SPD6_S(127|13[0-2]|13[89]|14[0-3])\b',src),'no switch test left for a decided item')
# ---- the winners, hard-coded
dd=S('vx_ddraw.c');ves=S('vxd_vesa.c');tnl=S('vx_d3d_tnl.inc');core=S('vx_d3d_core.c');x8=S('vx_d3d_dx8.inc');hal=S('vx_d3d_hal.c');span=S('vx_d3d_span.inc')
check(' if(!pa_live)return 0;' in dd,'S130: Unlock takes no access-record lock while no record is open (always)')
check('\tif(!cur_drawn && (cur_hw || !wram->regs.s.cursor_visible)) return 0;' in ves,'S131: the draw\'s cursor-exclusion look without the FBHDA lock when no software cursor can be drawn (always)')
check(' else if(op==35||op==44){}' in tnl,'S132: CREATELIGHT and SETCLIPPLANE keep the T&L set-up (always)')
check('#define PK_FAST() (vx_d3d_sse2)' in core,'S141: the packet\'s state spans by the 8-byte kernels whenever SSE2 is there')
check('dx8_ctx *x=&dx8_cs[(uint32_t)(((uint32_t)((const char*)c-(const char*)contexts)>>DX8_TZ)*DX8_INV)];' in x8,'S143: dx8_of\'s slot by the multiply (always)')
asm=S('vx_hal_sse.asm');hs=open(os.path.join(here,'hal_kernels.s')).read();ha=open(os.path.join(root,'tools','hal_asm.py')).read()
def body(t,n):
 a=t.index(n+':');b=t.find('\n_vxs_',a+len(n)+1);return t[a:b if b>0 else len(t)]
six=('_vxs_check','_vxs_conv','_vxs_max16','_vxs_cmm16','_vxs_mm16','_vxs_add16')
check(not re.search(r'_vxs_\w+h\b',asm+hs) and all('movhps' in body(hs,n) and 'movdqu' not in re.sub(r'movdqu\s+xmm\d+,\s*(xmmword ptr )?\[ebp[^\]]*\]','',body(hs,n)) for n in six if n!='_vxs_check')
      and 'movhps' in body(hs,'_vxs_check') and 'movhps' not in body(hs,'_vxs_eqw'),'S138, S140: the six kernels are the 8-byte-half forms under their own names (no twins); S139: vxs_eqw keeps its 16-byte moves')
rp=open(os.path.join(here,'run.py')).read()
check('tests/test_hal_asm.c' in rp and "-DSFX" not in rp and 'test_hal_asmh' not in rp and 'test_fpenv' not in rp,'the suite runs the kernels against the C once (no twin build); the short-save test gone with S142')
check('fnstenv' not in nc(hal) and 'fldenv' not in nc(hal) and 'static void save_fp(uint32_t *p) {fnsave_(p);save_mx(p);}' in hal and 'fpe_n' not in nc(hal) and 'frstor_(p);vx_d3d_sse2=p[29]' in hal,
      'S142 deleted: the callbacks save with FNSAVE / FRSTOR; QueryPhases 1152-1153 no longer filled')
fp=S('vx_fpst_test.c')
check('VXFPST v1.1 (driver .893)' in fp and '4D0013' not in fp and 'ph1[1152]' not in fp,'VXFPST v1.1: the x87 words across EndScene and Present, one run, no switch')
check(not os.path.exists(os.path.join(here,'test_fpenv.c')),'tests/test_fpenv.c gone with S142')
# ---- S151, S152: the same packets on and off
def used(p):d=T.Packet();lib.vx_d3d_packet_copy(C.byref(d),C.byref(p));return bytes(d)
def onoff(bit,fn):
 w6.value=want&~bit;a=fn();w6.value=want;b=fn();return a,b
def fast_tris():
 out=[];rnd=random.Random(151)
 for it in range(300):
  t=T.Contract('test_tnl');t.setUp();n=rnd.randint(3,40)
  pts=[(rnd.choice([rnd.uniform(-40,104),rnd.uniform(-0.6,0.6),64.0,-0.5,rnd.uniform(0,64)]),rnd.choice([rnd.uniform(-40,104),-0.5,rnd.uniform(0,64)])) for _ in range(n)]
  vb=b''.join(struct.pack('<4fI',x,y,rnd.random(),rnd.uniform(0.01,2),0xA5000000|k) for k,(x,y) in enumerate(pts))
  tris=[tuple(rnd.randrange(n) for _ in range(3)) for _ in range(rnd.randint(1,30))]
  t.context.state.rs[22]=rnd.choice([1,2,3])
  if it%2:t.calls.clear();rc=t.run_dp2(t._itl(tris),vb)
  else:t.calls.clear();rc=t.run_dp2(b''.join(t.tri() for _ in range(0)) or t._itl(tris),vb)
  out.append((rc,[used(p) for p in t.calls]))
 return out
a,b=onoff(1<<(151-123),fast_tris)
check(a==b and sum(len(x[1]) for x in a)>100,'S151: random triangles (inside, outside, on the band, every cull): the same packets with x / y loaded as floats and as words (%d packets)'%sum(len(x[1]) for x in a))
def spec_tris():
 out=[];rnd=random.Random(152)
 for it in range(200):
  t=T.Contract('test_tnl');t.setUp();n=rnd.randint(3,24)
  vb=b''.join(struct.pack('<4fII2f',rnd.uniform(0,64),rnd.uniform(0,64),rnd.random(),1.,rnd.getrandbits(32),rnd.getrandbits(32),rnd.random(),rnd.random()) for _ in range(n))
  tris=[tuple(rnd.randrange(n) for _ in range(3)) for _ in range(rnd.randint(1,20))]
  t.context.state.rs[29]=rnd.choice([0,1]);t.context.state.rs[28]=rnd.choice([0,1])
  t.calls.clear();rc=t.run_dp2(t._itl(tris),vb,stride=32,fvf=0x1C4);out.append((rc,[used(p) for p in t.calls]))
 return out
for pp in (0,1):
 U.in_dll(lib,'vx_d3d_prepack').value=pp
 a,b=onoff(1<<(152-123),spec_tris)
 check(a==b and sum(len(x[1]) for x in a)>50,'S152: pre-transformed vertices with a specular colour (specular and fog on or off), prepack %d: the same packets with the word copied and made (%d packets)'%(pp,sum(len(x[1]) for x in a)))
U.in_dll(lib,'vx_d3d_prepack').value=1
# ---- S153: VXS_ADD16 (vxs_add16_c here; the kernel against it in test_hal_asm) against the loop gl_ix_fan had
sa=S('vx_d3d_span.inc');i=sa.index('static void vxs_add16_c(');j=sa.index('\n',i)
while not sa[i:j].rstrip().endswith('}') or sa[i:j].count('{')!=sa[i:j].count('}'):j=sa.index('\n',j+1)
prog=r'''#include <stdint.h>
#include <stdio.h>
%s
static uint32_t rs=153;static uint32_t rn(void){rs=rs*1103515245u+12345u;return rs>>1;}
int main(void){int it,bad=0;static uint16_t a[4000],b[4000],k[4000];
 for(it=0;it<20000;it++){uint32_t n=rn()%%3000,d=(it%%5)?rn()&0xFFFF:(uint32_t)(65536-(rn()%%4)),j;for(j=0;j<n;j++)k[j]=(uint16_t)rn();
  vxs_add16_c(a,(const uint8_t*)k,n,d);for(j=0;j<n;j++)b[j]=(uint16_t)(k[j]+d);for(j=0;j<n;j++)if(a[j]!=b[j]){bad++;break;}}
 printf("%%d\n",bad);return bad!=0;}'''%sa[i:j]
exe=os.path.join(tempfile.gettempdir(),'t893a')
r=subprocess.run(['gcc','-x','c','-','-O1','-o',exe],input=prog,capture_output=True,text=True)
o=subprocess.run([exe],capture_output=True,text=True) if r.returncode==0 else None
check(o is not None and o.returncode==0,'S153: VXS_ADD16 against gl_ix_fan\'s loop, 20000 random index runs and biases (wraps at 65536 too) (%s)'%(o.stdout.strip() if o else r.stderr[:120]))
check(core.count('SPD6_ON(SPD6_S151)')==2 and core.count('SPD6_ON(SPD6_S152)')==1 and core.count('SPD6_ON(SPD6_S153)')==1,'S151-S153: each part of S127 under its own live switch')
print('test_893: %d failure(s)'%fails);sys.exit(1 if fails else 0)
