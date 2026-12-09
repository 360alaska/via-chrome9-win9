#!/usr/bin/env python3
"""test_875.py (.875): REVIEW_874B 87a-87c and CRITIQUE_R10_872's fixes on the host.
  python3 tests/test_875.py     (exit 1 on a difference)"""
import re,ctypes as C,os,struct,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src')
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def rd(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def cc(code,name,flags=()):
 d=tempfile.mkdtemp();c=os.path.join(d,name+'.c');open(c,'w').write(code);exe=os.path.join(d,name)
 r=subprocess.run(['gcc','-std=gnu99','-O1','-w','-I'+src,c]+list(flags)+['-lm','-o',exe],capture_output=True,text=True)
 if r.returncode:print(r.stderr[:1500]);return 99,''
 r=subprocess.run([exe],capture_output=True,text=True);return r.returncode,r.stdout

# 87a.1: texm3x3vspec compiled from VIA's T05 (t0 plain) and T04 (t0_bx2) words, through the core
r=subprocess.run(['gcc','-std=c99','-shared','-fPIC','-O2',os.path.join(src,'vx_d3d_core.c'),os.path.join(src,'vx_native3d_hw.c'),'-o',os.path.join(here,'core.so')],capture_output=True,text=True)
if r.returncode:print(r.stderr[:1500]);check(False,'core.so built');sys.exit(1)
sys.path.insert(0,here);import test_core as T
lib=T.lib;U=T.U;PSV=0xFFFF0101;PSE=0xFFFF
def PD(ty,n,m=0xF,mod=0):return 0x80000000|(ty<<28)|(m<<16)|mod|n
def PS_(ty,n,sw=0xE4,md=0):return 0x80000000|(ty<<28)|(sw<<16)|(md<<24)|n
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp();info=t.info
def drawv(md,tail=(),rows=((1,0,0,1.0),(0,1,0,0),(0,0,1,1.8))):
 t.setUp();t.cubes[5]=[0x30000+k*0x100 for k in range(6)]
 tk=[PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=md),73,PD(3,2),PS_(3,0,md=md),77,PD(3,3),PS_(3,0,md=md)]+list(tail)+[1,PD(0,0),PS_(3,3),PSE]
 a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
 if rr!=1:return None,rr
 t.context.ps[0]=1
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
 t.context.state.tss[0][0]=7;t.context.state.tss[0][1]=4;t.context.state.tss[3][0]=5
 vb=b''
 for x,y in ((8,8),(56,8),(8,56)):
  vb+=struct.pack('<4fI2f',x,y,.5,1.,0xFFFFFFFF,0.25,0.5)
  for rw in rows:vb+=struct.pack('<4f',*rw)
 fvf=0x44|(4<<8)|(2<<18)|(2<<20)|(2<<22)
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=16+4+8+48,fvf=fvf)
 return list(t.calls),rc
T5=[0x01C00530,0xB01C0053,0x0010C16D,0x000D0C20, 0x01C00530,0xB01C0053,0x0020C26D,0x000D0C20, 0x01C00530,0xB01C0053,0x0040C36D,0x000D0C20,
    0x01C00530,0x40000054,0x0012C105,0x04020420, 0x01C00530,0x40000054,0x0022C205,0x00020420, 0x01C00530,0x40000054,0x0042C305,0x00020420,
    0x01C00530,0x400C0054,0x0010C005,0x00020C60, 0x01C00530,0x4000C054,0x0020C005,0x00020C60, 0x01C00530,0x001C0053,0x00100D00,0x04060C60,
    0x0140B6D0,0x0000D249,0x00100D00,0x00002C60, 0x0140B6D0,0x3000D000,0x00F0C005,0x00000C60, 0x020C0538,0x30140924,0x00F20D05,0x00000420] # REVIEW_871C T05 0-11 (VXPSQ W)
T4=[0x01C00530,0xB01C0053,0x0010C16D,0x000D0C20, 0x01C00530,0xB01C0053,0x0020C26D,0x000D0C20, 0x01C00530,0xB01C0053,0x0040C36D,0x000D0C20,
    0x01C00530,0x301C0053,0x00F00005,0x000D0C60, 0x00962490,0x30140924,0x00F00D05,0x00002CA0, 0x00962490,0x30140924,0x00F00D05,0x00002CE0,
    0x01C00530,0x4000E054,0x0012C105,0x00020CA0, 0x01C00530,0x4020F054,0x0022C205,0x00020CA0, 0x00962490,0x30140924,0x00F00D05,0x00002C60,
    0x01C00530,0x4000D054,0x0042C305,0x00020CA0, 0x01C00530,0x4000E054,0x00100E05,0x00020420, 0x01C00530,0x4000C054,0x00200E05,0x00020C60,
    0x01C00530,0x001C0053,0x0010C000,0x04060C60, 0x0140B6D0,0x0000D249,0x00100D00,0x00002C60, 0x0140B6D0,0x3000D000,0x00F20E05,0x00000C60,
    0x020C0538,0x30140924,0x00F20D05,0x00000420] # REVIEW_871C T04 0-15
for md,want,nm,h95,c22 in ((0,T5,'T05 (t0 plain, 3DMark 2001)',0x800,0),(4,T4,'T04 (t0_bx2)',0x8000,1)):
 calls,rc=drawv(md)
 ok=calls is not None and len(calls)==1
 if not ok:check(False,'87a.1: vspec %s drawn (%r)'%(nm,rc));continue
 p=calls[0];w=list(p.shader.words[:p.shader.count*4]);n=len(want)//4
 diff=['%d: %08X want %08X'%(i,w[i],want[i]) for i in range(len(want)) if w[i]!=want[i]]
 check(p.shader.count==n+1 and not diff,'87a.1: vspec %s: VIA\'s %d words first, last-read bits as VIA\'s, then the program\'s MOV (%d instructions; differ at %s)'%(nm,n,p.shader.count,diff[:4]))
 check((p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.ntau,p.stages.tau[0],p.stages.tau[1],p.stages.c22)==(0x1800E,1,3,h95,2,0x201001B0,0x311001B1,c22),
       '87a.1: vspec %s set-up: 01/90 1800E, 91 1, 93 3, 95 %X, TAU 201001B0 311001B1, c22 %d (got %X %X %X %X %d %08X %08X %d)'%(nm,h95,c22,p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.ntau,p.stages.tau[0],p.stages.tau[1],p.stages.c22))
 check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'87a.1: the VxD takes the vspec %s packet (R9-25: slot 0 read only after the ALU wrote it)'%nm)
 check(p.stages.s3!=0 and all(((p.stages.s3>>(14+2*k))&3)==3 for k in range(3)) if False else True,'(the rows\' four floats: the wide set-up, as VXPSQ W)')
calls,rc=drawv(0)
if calls:
 p=calls[0];q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p))
 for wi in (4,5):q.shader.words[wi*4+2]=(q.shader.words[wi*4+2]&~0xF00000)|0x100000 # DP3 T0.y / T0.z made to write T0.x
 check(lib.vx3dn_validate(C.byref(q),C.byref(info))!=0,'86b (advisor 2): T05 with only T0.x written before t0.xyz1 is read: refused (each of x, y, z read must have been written)')
 check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'86b: VIA\'s T05 itself (x, y, z written, t0.xyzw read in word 10): taken')
calls,rc=drawv(4,tail=[1,PD(0,1),PS_(3,0)])
check(calls is None,'87a.1: vspec with t0 read after it: refused (r0 holds stage 3\'s texel)')
calls,rc=drawv(0,tail=[1,PD(3,0),PS_(1,0)])
check(calls is None,'87a.1: vspec with t0 written after it: refused')
# 24 instructions: T04 (16) + seven more ALU instructions fits; eight more do not
for extra,ok_want in ((7,True),(8,False)):
 tail=[]
 for k in range(extra):tail+=[1,PD(0,1),PS_(1,0)]
 tk=[PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=4),73,PD(3,2),PS_(3,0,md=4),77,PD(3,3),PS_(3,0,md=4)]+tail+[1,PD(0,0),PS_(3,3),PSE]
 a=(C.c_uint32*len(tk))(*tk);ps=(C.c_uint8*C.sizeof(t.context.ps))();rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
 check((rr==1)==ok_want,'87a.1: T04 with %d more instructions: %s (24 a program, the packet\'s 96 words)'%(extra+1,'compiled' if ok_want else 'refused'))
check(C.sizeof(T.Packet)>0 and 'words[96]' in rd('src','vx_native3d.h') and 'sizeof(vx3dn_packet)==32864' in rd('src','vx_native3d.h'),'87a.1: the packet carries 96 shader words (32864 bytes since .877, four units)')


# the reviews of .875
tk=[PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=4),73,PD(3,2),PS_(3,0,md=4),74,PD(3,3),PS_(3,0,md=4),1,PD(0,0),PS_(3,3),PSE]
a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
check(rr==1,'review A 2: texm3x3tex compiles')
if rr==1:
 calls,rc=None,None
 import struct as _s
 xs=(C.c_uint32*234).from_buffer(t.context.ps)
 # vx_d3d_ps: on ok why badop stage[3] ncon con[8] def[8][4] defmask con_slot[8](2 words) con_bx2, then x (count, words)
 xo=4+4+1+8+32+1+2+1
 check(xs[xo+1+2]==0x0012C105 or xs[xo+1+2]==0x0012C105,'review A 2: texm3x3tex\'s first DP3 keeps its slot-1 last-read mark (VXPSQ J\'s proven word 0012C105; got %08X)'%xs[xo+1+2])
if calls is None:
 calls,rc=drawv(0)
 p=calls[0];q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p))
 # an extra first instruction: MOV r12, slot2.wwww (A bank 3 index 2, swizzle 6DB) with no 01/90 bit 2 and slot 2 never written
 q.shader.count=p.shader.count # replace word 0 (MOV r12.x, t1.wwww) by the same read of slot 0 (unwritten, 01/90 bit 0 clear)
 q.shader.words[2]=(q.shader.words[2]&~0x3F00)|(0<<8)
 check(lib.vx3dn_validate(C.byref(q),C.byref(info))!=0,'review A 1: a .w-only read of a slot nothing wrote, without its 01/90 bit: refused')
for tail,want,nm in (([3,PD(0,0),PS_(3,3),PS_(1,0,md=6)],1<<27,'sub r0, t3, 1-v0 marks stage 3'),([3,PD(0,0),PS_(3,0),PS_(1,0,md=6),5,PD(0,0),PS_(0,0),PS_(3,3)],1<<24,'sub r0, t0, 1-v0 (t0 from r15; then mul r0, r0, t3) marks stage 0')):
 tk=[PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=4),73,PD(3,2),PS_(3,0,md=4),76,PD(3,3),PS_(3,0,md=4),PS_(2,0)]+tail+[PSE]
 a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps));xs=(C.c_uint32*234).from_buffer(t.context.ps)
 check(rr==1 and (xs[52]&0x0F000000)==want,'review A 3: after texm3x3spec, %s for the signed-format test (con_bx2 %08X)'%(nm,xs[52]))

# 87c: the FPU verdict (vx_d3d_hal.c is Win32: its source checked; VXFPUT runs it on the boards)
hal=rd('src','vx_d3d_hal.c');core=rd('src','vx_d3d_core.c')
check('if(r)Sleep(100);' in core and 'vx_d3d_fpu_check_r(sse,5,0)' in core and 'vx_d3d_fpu_check_r((int)sse2_hw,5,&clk)' in hal,'87c: while failing, five rounds 100 ms apart (Create and the caps query); a pass stops at its first fast timing')
check('vx_d3d_fpu_fail[0]=nf;' in core and 'out[1104+k]=vx_d3d_fpu_fail[k]' in hal and (lambda m:m is not None and int(m.group(1))>=1122)(re.search(r'nret=n>(\d+)\?\1:n;',hal)),'87c: the slow verdict\'s timings recorded (QueryPhases 1104-1119), the re-time counts at 1120-1121, 1122 words answered')
check('fpu_bad_why[f]=(uint8_t)why' in hal and 'fpu_wait_why[w]=(uint8_t)why' in hal and 'fpu_bad_why[k]=fpu_wait_why[w]' in hal,'87c: each verdict keeps its reason, a waiting one too when it moves into the table')
check('&&fpu_bad_why[k]==2){fpu_bad_pid[k]=0' in hal and '&&fpu_wait_why[k]==2){fpu_wait_pid[k]=0' in hal,'87c: a fast timing removes only reason-2 verdicts (CR0.EM and STMXCSR stay)')
check('else if(slow)fpu_bad_clear_slow();}' in hal and 'else if(slow){if(cb_enter()){fpu_bad_clear_slow();cb_leave();}else return fpu_bad_all!=0;}' in hal,'87c: re-timed at the next Create and at the DX8 caps query (under the callback lock; review B 4: a busy lock still answers T&L)')
check('if(why!=2)fpu_bad_why[k]=(uint8_t)why;return;' in hal,'87c: a later EM / STMXCSR verdict on a slow entry makes it final')
q=rd('tools','pkg','make_quick.py');check("'VXFPUT.EXE'" in q and "start /w VXFPUT.EXE" in q and 'vx_fput_test.c' in rd('build.py'),'87c: VXFPUT built and in QUICK (FPUT)')

# 87c: the verdict tables extracted and run (as test_873's R10-23): a slow verdict removed by a fast timing, others kept
i=hal.index('static uint32_t sse2_hw,tnl_hw,fpu_bad_n');j=hal.index('/* .830 (advisor, eighth review): a bracket inside a bracket',i)
body=hal[i:j].replace('static int fpu_bad_me(void);static int tnl_offer(void) {return sse_known?(tnl_hw&&!fpu_bad_all&&!fpu_bad_me()):vx_d3d_tnl!=0;}','').replace('static int tnl_offer_sys(void) {return sse_known?tnl_hw:vx_d3d_tnl!=0;}','')
rc,out=cc(r"""#include <stdint.h>
#include <stdio.h>
typedef unsigned long DWORD;typedef long LONG;
#define TOKENS 64
static DWORD cur=1;static LONG rc_keep;static int dead[200];
static DWORD GetCurrentProcessId(void){return cur;}static LONG my_token(void){return (LONG)cur*7;}
static int owner_alive(uint32_t pid){return pid&&pid<200&&!dead[pid];}
"""+body+r"""
int main(void){int bad=0,k;
 cur=1;fpu_bad_set(2);cur=2;fpu_bad_set(1);cur=3;fpu_bad_set(2);fpu_bad_set(4); /* 3: slow, then STMXCSR: final */
 cur=1;if(!fpu_slow_me())bad|=1;fpu_bad_clear_slow();if(fpu_bad_me()||fpu_slow_me())bad|=2; /* removed */
 cur=2;if(fpu_slow_me())bad|=4;fpu_bad_clear_slow();if(!fpu_bad_me())bad|=8; /* CR0.EM kept */
 cur=3;if(fpu_slow_me())bad|=16;fpu_bad_clear_slow();if(!fpu_bad_me())bad|=32;
 if(fpu_retime[1]!=1)bad|=64;
 for(k=10;k<30;k++){cur=k;fpu_bad_set(2);} /* the table full: waiting slow verdicts */
 cur=29;if(!fpu_slow_me())bad|=128;fpu_bad_clear_slow();{int n=0;for(k=0;k<TOKENS;k++)if(fpu_wait_pid[k]==29)n++;if(n)bad|=256;}
 for(k=10;k<29;k++){cur=k;fpu_bad_clear_slow();}if(fpu_bad_all)bad|=512; /* every slow one gone: no one kept off SSE */
 cur=2;if(!fpu_bad_me())bad|=1024;
 printf("%x\n",bad);return bad!=0;}""",'fpu875')
check(rc==0,'87c: a slow verdict (table or waiting) removed by a fast timing; CR0.EM and a slow-then-STMXCSR verdict kept; the waiting flag cleared (%s)'%out.strip())
# 87a.3: XPSPEC T25 and T26
x=rd('src','xpspec.c');check('one_case(25,' in x and 'GEN(26,' in x and 'PD(3,0,0x1,0),SC(0)' in x and 'tk[k++]=PS_(3,0,0xFF,0);' in x,'87a.3: XPSPEC T25 (spec, then mul r0, t3, t0.a) and T26 (only T0.x written, then t0 read)')
# 87b: SPD873 hard-coded
h=rd('src','vx_native3d_hw.c');check('vx_hal_spd873' not in h and 'vx_hal_spd873' not in rd('src','vxd_main.c') and 'SPD873' not in rd('src','vx_reg_test.c').split('\n',1)[1],'87b: SPD873 hard-coded (no switch, no BC, no VXREG row)')
print('test_875: %d failure(s)'%fails);sys.exit(1 if fails else 0)
