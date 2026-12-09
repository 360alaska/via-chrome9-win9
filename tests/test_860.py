#!/usr/bin/env python3
"""test_860.py (.860, REVIEW_859A 59b c, 59d; .883: R10-188, four stages in one pass, a fifth counted): a fixed-function draw with a fourth active stage is drawn with its first three stages (a packet
 goes out, the same program as the same draw with stage 3 off), ValidateDevice's texture status says TOOMANYOPERATIONS and the draw is
 counted (vx_d3d_stage4); the prepacked vertex helpers' stride (PRE_STRIDE) is the wide form's for a wide packet.
  python3 tests/test_860.py [core.so]     (exit 1 on a difference)"""
import sys,os,struct,ctypes as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import test_core as T
if len(sys.argv)>1:T.lib=C.CDLL(os.path.abspath(sys.argv[1]))
lib=T.lib;U=T.U
class B(T.Contract):
 def runTest(self):pass
t=B();t.setUp()
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def draw(n):
 t.setUp()
 for k in range(8):
  s=t.context.state.tss[k];s[0]=0;s[1]=1;s[4]=1;s[11]=0
 for k in range(n):
  s=t.context.state.tss[k];s[0]=5;s[1]=2 if k==0 else 4;s[2]=2;s[3]=1;s[4]=2;s[5]=2
 vb=b''.join(struct.pack('<4fI2f',x,y,.5,1.,0xFFFFFFFF,.25,.5) for x,y in ((8,8),(56,8),(8,56)))
 t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=28,fvf=0x44|(1<<8))
 return rc,list(t.calls),lib.vx_d3d_texture_status(C.byref(t.context))
st4=U.in_dll(lib,'vx_d3d_stage4');ff4=U.in_dll(lib,'vx_d3d_ff4');n0=st4.value;f0=ff4.value
# .883 (CRITIQUE_R12_880C R10-188): four stages are drawn in one pass (the four-TAU wide form), status 0; a fifth is drawn with four, TOOMANYOPERATIONS
rc3,c3,s3=draw(3);rc4,c4,s4=draw(4);f1=ff4.value;rc5,c5,s5=draw(5)
check(rc3==(0,0) and len(c3)==1 and s3==0,'three active stages: drawn, status 0')
check(rc4==(0,0) and len(c4)==1 and c4[0].stages.units==4 and s4==0,'four active stages: drawn with four units, status 0 (%r, %d packets, status %08X)'%(rc4,len(c4),s4&0xFFFFFFFF))
check(f1>f0,'the four-unit program counted (vx_d3d_ff4 %d -> %d)'%(f0,f1))
check(rc5==(0,0) and len(c5)==1 and c5[0].stages.units==4,'five active stages: drawn with their first four (%r, %d packets)'%(rc5,len(c5)))
if c4 and c5:
 a,b=c4[0].shader,c5[0].shader
 check(a.count==b.count and list(a.words[:a.count*4])==list(b.words[:b.count*4]),'with its first four stages: the program of the four-stage draw')
check(s5==0x8876081D,'ValidateDevice\'s texture status TOOMANYOPERATIONS for five (%08X)'%(s5&0xFFFFFFFF))
check(st4.value>n0,'the fifth stage counted (vx_d3d_stage4 %d -> %d)'%(n0,st4.value))
print('test_860: %d failure(s)'%fails)
sys.exit(1 if fails else 0)
