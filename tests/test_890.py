#!/usr/bin/env python3
"""test_890.py (.890): CRITIQUE_R15D_888 (R10-308 - R10-320; its S138 is S72 again, not taken). Behaviour where the host can run it (the
gamma ramp's half-ramp test compiled out of src/vxd_fbhda.c on every kind of ramp; tests/test_edid890.py for R10-317), the rest by
source.  python3 tests/test_890.py     (exit 1 on a difference)"""
import re,os,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900L=('R10-311 (not taken)','R10-312:','R10-313:','R10-316','R15D S138',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
bp=open(os.path.join(root,'build.py')).read();n3=S('vx_native3d_vxd.c');vm=S('vxd_main.c');fb=S('vxd_fbhda.c');ves=S('vxd_vesa.c');ed=S('vx855_edid.c')
icd=S('vxgl_icd.c','gl');bat=S('vxgl_batch.c','gl');reg=S('vx_reg_test.c')
_B=re.search(r'DRV_VER_BUILD=(\d+)',bp).group(1) # .891: the build's own number (test_891 checks it is .891)
check(int(_B)>=890 and "DRV_VER_BUILD=889" not in bp and '10.%s.0.0'%_B in S('vx85598.inf','src/res'),'version: build 890 or later in build.py and the INF source')
check('{int r;cs_enter();if(vx3dn_fr_pend&&fr_seq==seq)vx3dn_fr_pend=0;r=!vx3dn_fr_pend;cs_leave();return r;}' in n3,'R10-308: the flip is done only when no newer flip is marked (read under the engine lock)')
check('const int stop=(smp_close_pending&&smp_close_pending==smp_owner&&smp_on)||(smp_on&&hdev==smp_owner);smp_close_pending=0;if(!stop)smp_gate=0;VX_irq_restore(f1);if(stop){smp_stop();smp_gate=0;}}}' in n3
      and 'if(smp_on&&hdev==smp_owner)smp_stop();smp_gate=0;}' not in n3,'R10-309: the sampler\'s close ends as the start does (a non-owner holding the gate takes up the owner\'s pending close)')
check('if(q_bad&&rc!=VX3DN_LOST&&rc!=VX3DN_RECOVERED)rc=VX3DN_UNSUPPORTED;' in n3,'R10-310: a query\'s engine loss kept, not turned into UNSUPPORTED')
check('rc=submit_x(p,cons);d=(VX_tsc()-t)>>8;' in n3 and 'ms*3906' not in n3,'R10-311 (not taken): the slow-submit time is the TSC\'s (cycles >> 8, 39062 = 10 ms at 1 GHz); there is no millisecond path')
check('if(state->Client_EFlags & 0x20000UL) {state->Client_EFlags |= 0x1; return 0xFFFF;}' in vm,'R10-312: a V86 caller refused with the carry set')
check('static DWORD vx_inj_proc[3];' in vm and 'refuse_once=1;vx_inj_proc[0]=params->tagProcess;' in vm and ("(inBuf[0]&0xFF000001UL)==0xFD000000UL&&params->tagProcess==vx_inj_proc[0]" in vm or "(cmd&0xFF000001UL)==0xFD000000UL&&params->tagProcess==vx_inj_proc[0]" in vm)
      and '{vx_flip_noblank_once=1;vx_inj_proc[1]=params->tagProcess;}else{vx_flip_lost_once=1;vx_inj_proc[2]=params->tagProcess;}' in vm
      and (('if(vx_flip_noblank_once&&params->tagProcess!=vx_inj_proc[1]){nb=1;vx_flip_noblank_once=0;}' in vm and 'if(nb)vx_flip_noblank_once=1;if(lo)vx_flip_lost_once=1;' in vm)
           or '(params->tagProcess==vx_inj_proc[1]?1UL:0UL)|(params->tagProcess==vx_inj_proc[2]?2UL:0UL)' in vm), # .892 (R10-351): passed as a mask
      'R10-313: each one-shot test injection fires only for the process that armed it')
check("(inBuf[0]==0xBC&&params->cbInBuffer>=8&&inBuf[1]>=0x44CUL&&inBuf[1]<=0x44FUL&&params->cbOutBuffer>=40)?40:32" in vm and 'GDITEST (.890, R10-314): %lu bytes returned' in reg,'R10-314: the 2D proof\'s 40 bytes counted (VXREG GDITEST checks the count)')
check(fb.count('hda->gamma_update++')==3 and fb.index('memcpy(&gamma_ramp[0][0], ramp, sizeof(gamma_ramp));')<fb.rindex('hda->gamma_update++') and fb.index('gamma_ramp[2][(i*2) + 1] = new_ramp[2*256 + i];')<fb.index('hda->gamma_update++; /* .890 (CRITIQUE_R15D_888 R10-315b)'),
      'R10-315b: the software gamma paths publish gamma_update after the copy')
# R10-315a: the half-ramp test, compiled out of the source and run on ramps
a=fb.index('int c, e, sat = 1;');b=fb.index('used_quirk = sat ? 1 : 2;')+len('used_quirk = sat ? 1 : 2;')
prog=r'''#include <stdio.h>
typedef unsigned short WORD;typedef unsigned long DWORD;
static int detect(const WORD *new_ramp){DWORD used_quirk;{'''+fb[a:b]+r'''}return (int)used_quirk;}
static WORD r[768];
static void ramp(int kind){int c,i;for(c=0;c<3;c++)for(i=0;i<256;i++){unsigned v;
 if(kind==0)v=i*257;                                   /* identity */
 else if(kind==1)v=i<128?(unsigned)(i*2*257+(i*2*257)/255):0xFFFF; /* the half ramp: the curve over 0-127, FFFF from 128 */
 else if(kind==2)v=i<100?i*655:0xFFFF;                  /* real, saturating before the middle: 127 is FFFF */
 else if(kind==3)v=(c==0&&i>=128)?0xFFFF:i*200;         /* red alone at FFFF from 128 (the old test's half ramp) */
 else v=i<128?i*2*257:(i==200?0xFFFE:0xFFFF);           /* a half ramp with one entry past 128 short of FFFF */
 if(v>0xFFFF)v=0xFFFF;r[c*256+i]=(WORD)v;}}
int main(void){int f=0,k,want[5]={2,1,2,2,2};
 for(k=0;k<5;k++){int g;ramp(k);g=detect(r);printf("%s ramp %d: %s (want %s)\n",g==want[k]?"ok   ":"WRONG",k,g==1?"the half ramp":"a full ramp",want[k]==1?"the half ramp":"a full ramp");if(g!=want[k])f++;}
 return f?1:0;}
'''
d=tempfile.mkdtemp();cf=os.path.join(d,'g.c');x=os.path.join(d,'g');open(cf,'w').write(prog)
r=subprocess.run(['gcc','-std=c99','-O1',cf,'-o',x],capture_output=True,text=True)
out=subprocess.run([x],capture_output=True,text=True) if not r.returncode else None
check(out is not None and out.returncode==0,'R10-315a: the half ramp taken only with 128-255 at FFFF in every channel and 127 below FFFF in one (5 kinds of ramp)'+('' if out is None else '\n'+out.stdout.rstrip()))
check(ves.find('memcpy(base + (DWORD)(cur_sy + (LONG)y) * hda->pitch + (DWORD)cur_sx * b, cur_save + y * rowbytes, rowbytes);\n\tCUR_SET(FALSE);')>0 and 'if(!b || !hda->vram_pm32) {CUR_SET(FALSE); return;}' in ves,'R10-316: the software cursor published as gone after its background is back')
r2=subprocess.run([sys.executable,os.path.join(here,'test_edid890.py')],capture_output=True,text=True)
check(r2.returncode==0 and 'if(e[18]==1 && e[19]>=4)' in ed,'R10-317: EDID 1.4\'s range-limit offsets (tests/test_edid890.py: 7 cases)')
check('if(rtc_b0&0x70){rtc_nmi_restore();' in n3,'R10-318: the sampler refused while the RTC\'s periodic, alarm or update interrupt is on')
tr=S('vxgl_tris.c','gl')
check('xmin=(GLint)(wx-radius);xmax=(GLint)(wx+radius);ymin=(GLint)(wy-radius);ymax=(GLint)(wy+radius);' in tr,'R10-319 (not taken): the smooth point\'s box as Mesa 7\'s swrast bounds it ((GLint)(win - radius)): the same pixels as the reference')
check("t!=REG_DWORD||n!=4)v=def;" in icd and '{void *s;if(l>=m->levels)return;s=m->block?m->surf[0]:m->surf[l];' in icd and 'p->vertex_count>(VX3DN_IS_IX(p->pre.on)?VX3DN_IX_VERTICES:VX3DN_MAX_VERTICES)' in bat,
      'R10-320: a short REG_DWORD is the default; texmem_unlock tests the level first; every indexed form\'s vertex limit in the GL batch')
check('VXINJ v1.0' in S('vx_inj_test.c') and "('VXINJ.EXE','vx_inj_test.c')" in bp,'VXINJ v1.0: one-shots armed in one process, untouched by another, taken by their own (R10-313)')
check('S138  vx_native3d_vxd.c va_filled' not in n3 and 'k=x/VX3DN_VA_SLOT; /* .883: S72 dumped */' in n3,'R15D S138 (not taken): va_filled\'s multiply is S72, measured in .882B and dumped (no gain)')
print('test_890: %d failure(s)'%fails);sys.exit(1 if fails else 0)
