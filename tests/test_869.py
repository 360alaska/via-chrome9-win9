#!/usr/bin/env python3
"""test_869.py (.869): the layout slots under their table lock (CRITIQUE_R8_866_U2 2-4, the fourth fresh review of .868), cut from
src/vx_ddraw.c and run on the host (tests/lks869.c), and the harness shown to fail the old forms; SPD868's macros from the C source.
  python3 tests/test_869.py     (exit 1 on a difference)"""
import os,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));src=os.path.join(here,'..','src')
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
t=open(os.path.join(src,'vx_ddraw.c')).read()
a=t.index('static DWORD lks_gbl[LK_SURF]');a=t.rindex('\n',0,a)+1
b=t.index('/* .863 (REVIEW_862A 68e): a read-only Lock of a video-memory texture',a)
tokl=t[t.index('#define TOK_SAME'):];tokl=tokl[:tokl.index('\n')+1]
body=tokl+t[a:t.index('/* .518 (audit)',a)]+t[t.index('/* 1: this Lock is the surface\'s first',a):b]
body=body.replace('static int pid_dead_t(DWORD pid,LONG tok);\n','')
pa=t[t.index('#define PA_N'):t.index('/* Keep a late surface loss')]
d=tempfile.mkdtemp()
def run(bd,pb=None):
 inc=os.path.join(d,'b.inc');open(inc,'w').write(bd+'\n');inc2=os.path.join(d,'p.inc');open(inc2,'w').write((pb or pa)+'\n');exe=os.path.join(d,'lks')
 r=subprocess.run(['gcc','-std=c99','-O1','-w','-DLKS_BODY="%s"'%inc,'-DPA_BODY="%s"'%inc2,os.path.join(here,'lks869.c'),'-o',exe],capture_output=True,text=True)
 if r.returncode:return None,r.stderr[:600]
 o=subprocess.run([exe],capture_output=True,text=True,timeout=60);return o.returncode,o.stdout
rc,out=run(body);print(out.rstrip())
check(rc==0,'the slots under their table lock')
for name,old,new in [('a Lock that does not wait for a converting slot','if(i>=0&&LKS_BUSY(lks_n[i])&&lks_wait_l(i))','if(0)'),
                     ('lks_ready / lks_done without the claim number','if(lks_seq[i]==((DWORD)h>>7)&&lks_n[i]==from)','if(lks_n[i]==from)'),
                     ('the last Unlock freeing the slot at once','lks_n[i]=LKS_UNL;lks_t[i]=GetTickCount();','lks_free_l(i);'),
                     ('no takeover of a dead holder\'s table lock before 10 s','(el>2000UL&&op&&op!=mp&&pid_dead_t(op,1))','0'),
                     ('a leave that frees a lock taken over','static void lks_leave(void) {(void)vx_cas(&lks_lk,0,(LONG)GetCurrentThreadId());}','static void lks_leave(void) {lks_lk=0;}'),
                     ('a takeover without the hold\'s published number','(pb==gn&&g2==gn&&ot==(DWORD)o&&(','(ot==(DWORD)o&&('),
                     ('an exact token test in the same-ID sweep','&&lks_pid[i]==pid&&!TOK_SAME(lks_tok[i],tok))lks_free_l(i);}','&&lks_pid[i]==pid&&lks_tok[i]!=tok)lks_free_l(i);}'),
                     ('an ended-process test under the table lock','for(k=0;k<no;k++)if(pid_dead_t(op[k],ot[k])){lks_enter();for(','for(k=0;k<no;k++){lks_enter();if(pid_dead_t(op[k],ot[k]))for('),
                     ('no immediate takeover at exit','||(detach&&op==mp)',''),
                     ('the 10 s takeover only for a published hold','if(el>10000UL||(pb==gn','if((el>10000UL&&pb==gn)||(pb==gn'),
                     ('ended processes\' slots freed by owner alone','if(lks_n[i]&&lks_pid[i]==op[k]&&lks_tok[i]==ot[k])lks_free_l(i)','if(lks_n[i]&&lks_pid[i]==op[k])lks_free_l(i)'),
                     ('the wait not timed per owner','if(!t0||o!=seen||gn!=seen_gen){','if(!t0){'),
                     ('the wait timed per thread, not per hold','if(!t0||o!=seen||gn!=seen_gen){','if(!t0||o!=seen){'),]:
 bad=body.replace(old,new,1);rc2,o2=run(bad)
 if rc2 is None:print(o2)
 check(bad!=body and rc2 not in (0,None),'the harness fails the old form: '+name)
for name,old,new in [('a found record counted twice (U2-1)','if(i<PA_N)pa_n[i]++;','if(i<PA_N){pa_n[i]++;if(pa_n[i]==2&&i==0)pa_n[i]++;}'),
                     ('an exact token test in pa_at_l','&&pa_pid[i]==pid&&TOK_SAME(pa_tok[i],tok))return i;','&&pa_pid[i]==pid&&pa_tok[i]==tok)return i;'),
                     ('pa_reap by process ID alone','&&pa_pid[k]==other[i]&&pa_tok[k]==otok[i])','&&pa_pid[k]==other[i])')]:
 bad=pa.replace(old,new,1);rc2,_=run(body,bad)
 check(bad!=pa and rc2 not in (0,None),'the harness fails the old form: '+name)
# the second review of .869: the owner's thread read before its process; a claim's state written last; the detach mark on process exit only
en=t[t.index('static void lks_enter(void)'):];en=en[:en.index('\n}')] if '\n}' in en else en[:2000]
check('ot=lks_lk_tid,op=lks_lk_pid' in t,'lks_enter reads the owner\'s thread before its process')
cl=t[t.index('lks_seq[i]=(lks_seq[i]+1UL)'):];cl=cl[:cl.index('\n')]
check(cl.index('lks_n[i]=LKS_INIT')>cl.index('lks_pid[i]=pid'),'a claim writes its state after its owner')
check('lks_drop(GetCurrentProcessId(),reserved!=0)' in t and 'lks_enter_x(reserved!=0)' in t,'the takeover at detach on process exit only (reserved)')
# the wiring: VXLock's first Lock readies its slot after the conversion, VXUnlock_o frees it after VXUnlock_impl on every return
lk=t[t.index('int lh,first=lks_lock(p->lpDDSurface'):];lk=lk[:lk.index('return DDHAL_DRIVER_NOTHANDLED')]
check(('if(first)dxt_pack(p->lpDDSurface);' in lk or 'if(first){dxt_pack(p->lpDDSurface);}' in lk or ('if(first){if((p->dwFlags&0x2000UL)' in lk and 'dxt_pack_discard(p->lpDDSurface);else dxt_pack(p->lpDDSurface);}' in lk)) and 'splane_merge' in lk and lk.index('lks_ready(lh);')>lk.index('splane_merge'),'VXLock readies its slot after dxt_pack and splane_merge')
uo=t[t.index('static DWORD WINAPI VXUnlock_o('):];uo=uo[:uo.index('\n')]
check('rc=VXUnlock_impl(p,&lh);lks_done(lh);' in uo,'VXUnlock_o frees its slot after VXUnlock_impl, on every return')
core=open(os.path.join(src,'vx_d3d_core.c')).read();dl=[l for l in core.split('\n') if l.startswith('#define DIV3S')][0]
cs=os.path.join(d,'m.c');open(cs,'w').write('''#include <stdio.h>
#include <stdint.h>
#include "vx_spd868.h"
'''+dl+'''
int main(void){uint32_t n,a,b,bad=0,k;unsigned long long x=869;
 for(n=0;n<98304;n++)if(DIV3S(n)!=n/3)bad++;
 for(n=0;n<200000;n++)if(DIV3_869(n)!=n/3)bad++;for(n=0xFFFF0000UL;n;n++)if(DIV3_869(n)!=n/3)bad++;
 for(k=0;k<3000000;k++){x=x*6364136223846793005ULL+1442695040888963407ULL;a=(uint32_t)(x>>32);b=(uint32_t)x;
  if(k&1)a&=0xFFFF;if(k&2)b&=0xFFFF;if(k&4)b&=0xF;if(!b)b=1;
  {int f=DX8_MFIT(a,b);if(f!=(a<=0xFFFFFFFFUL/b))bad++;}}
 printf("%u\\n",bad);return bad!=0;}
''')
r3=subprocess.run(['gcc','-std=c99','-O1','-I'+src,cs,'-o',os.path.join(d,'m')],capture_output=True,text=True)
check(r3.returncode==0 and subprocess.run([os.path.join(d,'m')],capture_output=True).returncode==0,'DIV3S, DIV3_869 and DX8_MFIT from the source: on equals off')
print('test_869: %d failure(s)'%fails);sys.exit(1 if fails else 0)
