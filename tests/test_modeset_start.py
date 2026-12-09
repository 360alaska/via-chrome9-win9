#!/usr/bin/env python3
"""test_modeset_start.py: the display start after a mode set (the rally game's menu after a 3D race), read from the sources:
VX_flip_prime after every successful mode set (one 2D engine command that changes no pixel, then the start written again outside a
running blank); CR32 bit 0 cleared at every mode set; tester VXRALLY."""
import os,sys
root=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
bp=R('build.py');fl=R('src','vx855_flip.c');d2=R('src','vx855_2d.c');vs=R('src','vxd_vesa.c');ra=R('src','vx_rally_test.c')
check("('VXRALLY','vx_rally_test.c')" in bp,'VXRALLY built')
sm=vs[vs.index('BOOL VESA_setmode(DWORD w, DWORD h, DWORD bpp, DWORD rr_min, DWORD rr_max)'):];sm=sm[:sm.index('\n}')]
check(sm.index('sm_busy(-1);')<sm.index('FBHDA_release(lk);')<sm.index('if(valid) {extern void VX_flip_prime(void); VX_flip_prime();}')<sm.index('return valid;'),'the prime after a successful mode set, outside its fence and the FBHDA lock')
pr=fl[fl.index('void VX_flip_prime(void) {'):];pr=pr[:pr.index('\n}')]
check(pr.index('VX2D_prime_fill()')<pr.index('vx_lock()')<pr.index('crtc_set(fl_display>>1)')<pr.index('vx_unlock()'),'the engine command first (outside vx_lock), then the start the driver shows, under the lock')
check(pr.index('if(in_blank(p)) (void)vb_wait(p,0,40);')<pr.index('crtc_set(fl_display>>1)')<pr.index('vb_begin(p,60)'),'written outside a running blank, the next blank let begin')
check('if(!hda||vx_status.vga_mode||vx_status.failure) return;' in pr,'not in a DOS box or a failed mode')
pf=d2[d2.index('int VX2D_prime_fill(void) {'):];pf=pf[:pf.index('\n}')]
check('q.rop=0xAA' in pf and 'q.width=1; q.height=1' in pf and 'q.dst.offset=0' in pf and 'q.flags=VX2D_DDRAW' in pf and 'VX2D_submit(&q)' in pf,'the fill: 1 x 1 of the primary with ROP AA (no pixel changed), a DirectDraw request through the normal submit')
ms=fl[fl.index('void VX_flip_modeset(void) {'):];ms=ms[:ms.index('\n}')]
check(' cr32_bit0(0); fl_ring=0; fl_rt=0;' in ms and 'if(fl_ring||fl_rt)' not in ms,'CR32 bit 0 cleared at every mode set')
mb=ra[ra.index('static void menu(void) {'):ra.index('static void ask(')]
check('_Blt(' not in mb and 'DDLOCK_WAIT|DDLOCK_WRITEONLY' in mb and 'SetDisplayMode(dd,640,480,8,0,0)' in mb,'VXRALLY: the menu is Lock and Flip alone at 640x480x8 (no Blt)')
check('race(640,480);menu()' in ra and 'race(320,240);menu()' in ra,'VXRALLY: the menu alone, after a 640x480 race, after a 320x240 race')
print('%d wrong'%fails);sys.exit(1 if fails else 0)
