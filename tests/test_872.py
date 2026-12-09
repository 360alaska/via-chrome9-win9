#!/usr/bin/env python3
"""test_872.py (.872): CRITIQUE_R10_869's fixes and SPD870 hard-coded, on the host.
  python3 tests/test_872.py     (exit 1 on a difference)"""
import os,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src')
fails=0
_F888=('R10-12: a lost window', 'review of .872 #3') # .888: changed on purpose (R10-246: any context's batch on the window; test_888.py)
_SUP900A_R17C=['R10-9: a segment with the 0xFFFF marker'] # .900A (CRITIQUE_R17C: R10-406: a past-65,535 segment with no draws is cleared): test_900a.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900A_R17C) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 global fails
 if not ok and name.startswith(_F888):print('gone  '+name+' (.888: see test_888.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def rd(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def cc(code,name,flags=()):
 d=tempfile.mkdtemp();c=os.path.join(d,name+'.c');open(c,'w').write(code);exe=os.path.join(d,name)
 r=subprocess.run(['gcc','-std=gnu99','-O1','-I'+src,c]+list(flags)+['-lm','-o',exe],capture_output=True,text=True)
 if r.returncode:print(r.stderr[:1200]);return 99,''
 r=subprocess.run([exe],capture_output=True,text=True);return r.returncode,r.stdout
core=rd('src','vx_d3d_core.c');dx8=rd('src','vx_d3d_dx8.inc');hal=rd('src','vx_d3d_hal.c');hw=rd('src','vx_native3d_hw.c');vxd=rd('src','vx_native3d_vxd.c');mn=rd('src','vxd_main.c')
# R10-4: the depth word under 24-bit precision (x87 precision control: the product rounded to float's 24 bits)
i=core.index('static uint32_t vx_zword(double zd) {');j=core.index('>>sh);}',i)+len('>>sh);}') # .875 (R10-51): in integers, several lines
rc,out=cc('#include <stdint.h>\n#include <stdio.h>\n#include <string.h>\n'+core[i:j]+r'''
static uint32_t old(float z){volatile float p=z*4294967295.0f+0.5f;return (uint32_t)(int64_t)p;} /* the old form at 24 bits, wrapping as Watcom's conversion */
int main(void){int bad=0;volatile float z24=(float)(1.0*4294967295.0+0.5);
 if(vx_zword(1.0)!=0xFFFFFFFFu)bad|=1;if(vx_zword(0.0)!=0)bad|=2;if(vx_zword(0.5)!=0x80000000u)bad|=4;if(vx_zword(-1.0)!=0)bad|=8;if(vx_zword(2.0)!=0xFFFFFFFFu)bad|=16;
 if(vx_zword(0.0/0.0)!=0)bad|=32;if(vx_zword((double)z24/4294967295.0)!=0xFFFFFFFFu)bad|=64; /* the 24-bit product, 2^32: held */
 if(vx_zword(1.0-1.0/16777216.0)<0xFFFFFE00u)bad|=128;
 printf("%x\n",bad);return bad!=0;}''','zw')
check(rc==0,'R10-4: the depth clear word: 1.0 -> FFFFFFFF, 2^32 (24-bit rounding) held, below 0 and no number -> 0 (%s)'%out.strip())
check(core.count('vx_zword((double)z)')==2,'R10-4: both clear sites')
check('per=t==1?1:pv==2?2:42;' in dx8 and 'if(np>16)np=0;' in dx8,'R10-1: 42 gather slots for a 16-vertex clipped triangle')
check('if(rc){if(DX8_REC_SLOT(r.c)>=0)r.x->dx8|=0x100UL;else r.x->dx8&=~0x100UL;}' in dx8,'R10-2: the recording mark follows the core after a failure')
check('+(tn_stage_set[3]<<11)' in core,'R10-3: stage 3\'s set in the T&L key (bits 11-12; tn_qs 8-10)')
check('static int tnl_offer_sys(void)' in hal and hal.count('if(tnl_offer_sys())')==2,'R10-5: the shared caps take the system\'s T&L answer')
check('c->core.lost=0;c->lost_tr=0; /* .872 (CRITIQUE_R10_869 R10-6)' in hal,'R10-6: a revive clears the transient mark')
check(dx8.count('(is==2&&(mn>65535UL||(mn&&nv>65535UL-mn)))')==2,'R10-8: a 16-bit draw with MinIndex past 65535 rebased / gathered')
check('&&(!r->seg_mk||v+span<=65535UL)' in dx8 and 'r->seg_mk=1;' in dx8 and 'if(r->seg_need>65535UL&&r->draws){rc=DX8_FLUSH6(r,err_src);if(rc)return rc;}' in dx8,'R10-9: a segment with the 0xFFFF marker kept within 65,535 vertices')
dd=rd('src','vx_ddraw.c')
check('p->lpDDSrcSurface!=p->lpDDDestSurface&&!overlap(&w)' in dd,'R10-10: an overlapping stretch of one memory not taken by the 3D path')
check('TOK_SAME(flip_tok,VX_D3D_proc_token())' in dd,'R10-11: the flip chain\'s token by TOK_SAME')
check('if(c&&vxgl_batch_ctx==c){vx_d3d_gl_drop();vxgl_batch_ctx=0;}' in rd('gl','vxgl_icd.c'),'R10-12: a lost window\'s open core batch dropped, not sent')
check('vx_d3d_dx8_buf_kept++;continue;}' in dx8,'R10-14: the buffer delete goes on along the chain')
check('if(hold_tid==(DWORD)g)hold_tid=0;' in hal and 'fb_srt=0;hold_tid=0;' in hal,'R10-15: a dead thread\'s hold mark cleared')
check('vx_cas((volatile LONG*)&pu_pid[i],0x7FFFFFFEL,(LONG)o)==o' in hal and 'pu_rpid[i]=pid;' in hal,'R10-16: the parser slot claimed, cleared, then freed; a dead claimer\'s reservation taken back')
check(dx8.count('0x7FFFFFFEL')==2,'R10-17: the DirectX 8 process marks reserved before they are cleared')
check('if(rg>5)vx3dn_wide_dirty=1;' in hw and '(k<=8&&vx3dn_wide_dirty)' in hw,'R10-18: a wide draw\'s 04/05-04/08 zeroed by the next set-up')
check('vx_lock();if(v!=vx3dn_hwcull){vx3dn_hwcull=v;vx3dn_forget();}' in mn,'R10-19: the cull toggle under the engine lock with a forget')
check('if(vx_d3d_indexed&&!c->lost&&join){' in core,'U12: the GL index path only for joined runs')
check('if(!vx_d3d_held())hold_mark();' in hal or 'if(!vx_d3d_held()){if(dp2_s90)hold_mark_ids(dp2_me,dp2_tid);else hold_mark();}' in hal or 'if(!vx_d3d_held())hold_mark_ids(dp2_me,dp2_tid);' in hal,'U15: the hold owner marked before packets can be held')
check('ov_off_pending=!ov_wait();' in rd('src','vx855_2d.c'),'U16: the overlay hide waits for its own update')
allsrc=core+dx8+hal+hw+vxd+mn+dd+rd('src','vx855_2d.c')+rd('src','vx855_flip.c')+rd('src','vx_alpha.h')+rd('gl','vxgl_icd.c')
check('spd870' not in allsrc and '"SPD870"' not in rd('src','vx_reg_test.c'),'SPD870 hard-coded: its switch gone everywhere')
check('const DWORD ht=hold_tid;' in hal and 'if(vx_d3d_held()&&ht==(DWORD)g){vx_d3d_hold_drop();' in hal,'review of .872 #1: a dead thread\'s held packets dropped (its thread read before call_reset)')
check('||vx3dn_wide_dirty))vx3dn_tp_only=0;' in hw,'review of .872 #2: no texture+program shortcut after a wide draw')
check(rd('gl','vxgl_icd.c').count('if(c&&vxgl_batch_ctx==c){vx_d3d_gl_drop();vxgl_batch_ctx=0;}')==2,'review of .872 #3: a live window\'s lost surfaces drop the open batch too')
check('in[1]=0x4760003UL' in rd('src','vx_psq_test.c'),'review of .872 #4: VXPSQ P reads the slot-rule refusals')
check('xp_path(p)&&(p->stages.ps||' in hw and 'vx_hal_spd872' not in hw and 'i>=0x4780000UL' not in mn and '"SPD872"' not in rd('src','vx_reg_test.c'),'SPD872 hard-coded on (.873, T872): R9-25\'s check on pixel-shader packets only, the switch gone')
print('test_872: %d failure(s)'%fails);sys.exit(1 if fails else 0)
