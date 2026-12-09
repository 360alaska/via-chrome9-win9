#!/usr/bin/env python3
"""test_900cc.py (.900CC): the low-resolution modes scaled onto the BIOS's own modes, read from the sources (started again from .900C).
The owner (2026-12-07): "stretch and scale", no timing changes. 320x200, 320x240 and 640x400 are shown on the BIOS's 640x480, 400x300 on
its 800x600, 512x384 on its 1024x768, each set exactly as a desktop of that size (VX_640_sync for 640x480); the game's screen is a surface
of its own size at offset 0; its picture is enlarged (nearest pixel) into one of two scan-out buffers (a 6 MB present block at the top of
video memory) that the display shows: at each Flip (the HAL: the 3D engine's stretch at 16 / 32 bits, else the VxD's CPU copy, into the
buffer not shown, then a flip to it), after an Unlock of the primary or a Blt onto it (the changed rectangle into the buffer shown), and
after GDI's drawing (the access bracket's end). The timing code of .900B - .900CB (SR01 bit 3, double scan, hand-made timings, the
methods) is gone. VXLOWRES v1.3; verification/lowres_scale.py runs the copy and the flip module in the built VxD.
python3 tests/test_900cc.py     (exit 1 on a difference)"""
import re,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900G=['version: build 900, letters CC', 'vxd_main: the present block', 'VX_probe 8: no low-resolution mode listed', 'VXLOWRES v1.3', 'QUICK: VXLOWRES'] # .900G (R10-431, letter G): test_900g.py
def _ver():b=open(os.path.join(root,'build.py'),encoding='latin-1').read();l=int(re.search(r"DRV_VER_LETTER=(\d+)",b).group(1));m=re.search(r"DRV_VER_SUB=(\d+)",b);return l*100+(int(m.group(1)) if m else 0)
_SUP900L=('flip: the reset goes home','VX_probe 9 (the scaled',"GDI: the DRV's accesses",'GDI: shown when the last',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 if any(name.startswith(x) for x in _SUP900G) and _ver()>=700:
  print('gone  '+name+' (.900G: see test_900g.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=R('build.py');vh=R('src','version.h');vm=R('src','vxd_main.c');rg=R('src','vx_reg_test.c')
check(bp.count("'-DDRV_VER_LETTER=3','-DDRV_VER_SUB=3'")==bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: build 900, letters CC (3, 3) everywhere the build is given')
check('#define DRV_VER_SUB 0' in vh and 'outBuf[3]=DRV_VER_SUB;' in vm and 'vx_sub_letter[' in rg,'version: the second letter reported (TEXDBG 74 [3]) and printed by VXREG')
vs=R('src','vxd_vesa.c');fl=R('src','vx855_flip.c');n3=R('src','vx_native3d_vxd.c');dd=R('src','vx_ddraw.c');ncv=nc(vs);ncf=nc(fl)
check(all(x in vs for x in ('{320,200,640,480}','{320,240,640,480}','{400,300,800,600}','{512,384,1024,768}','{640,400,640,480}')),'the five sizes and the BIOS mode each is shown on')
check("fw == 640 ? (b == 8 ? 0x101 : b == 16 ? 0x111 : 0x112) : fw == 800 ? (b == 8 ? 0x103 : b == 16 ? 0x114 : 0x115) : (b == 8 ? 0x105 : b == 16 ? 0x117 : 0x118)" in vs and 'pitch = ((DWORD)vx_lowres_set[k].w * by + 15UL) & ~15UL' in vs and 'vesa_modes[vesa_modes_cnt].lowres = (fw << 16) | fh;' in vs,
      'each entry takes the BIOS mode of its shown size at its depth (standard numbers); its own pitch rounded to 16 bytes')
check(not any(x in ncv for x in ('VX_lowres_timing','vx_vga400','vx_lowres_meth','vx_lowres_regs','vx_scan_div')) and 'vx_scan_div' not in ncf and not any(x in nc(R('src','vx85598.c'))+nc(R('src','modes.c')) for x in ('VX_lowres_timing',)),
      'the timing code gone: no VX_lowres_timing, double scan, methods or register snapshot')
check("if((vesa_modes[mode].lowres >> 16) == 640 && (vesa_modes[mode].lowres & 0xFFFFUL) == 480) VX_640_sync();" in vs and 'if(!VX_lowres_scale(w, h, mode)) vx_timing_fixed = 2;' in vs,
      'the mode set: the BIOS mode as for a desktop (640x480\'s syncs), then the two scan-out buffers; refused (the mode before put back) without them')
check('memset((BYTE *)hda->vram_pm32 + vx_lowres_p0, 0, 2 * one);' in vs and 'vx_scan_mul = gh; vx_scan_den = th;' in vs and 'vx_timing_fixed = 0; vx_timing_hz = 0; /* the BIOS\'s own timing and rate */' in vs,
      'VX_lowres_scale: the buffers cleared, the line scale set, the BIOS\'s timing and rate kept')
check('if(vesa_modes[mode].lowres && vx_lowres_on) VX_flip_home(vx_lowres_p0);' in vs and vs.index('VX_flip_home(vx_lowres_p0)')>vs.index('  VX_flip_modeset(); /* v10.63'),'the display moved to the first buffer after VX_flip_modeset')
check('const unsigned long bytes = 2UL * 1024UL * 768UL * 4UL;' in vm and 'vx_lowres_pres_off = at; vx_lowres_pres_size = bytes;' in vm and vm.index('Low-resolution present block')>vm.index('HAL slot area at'),
      'vxd_main: the present block (two 1024x768x32 buffers) reserved last, below the HAL slot area, with 8 MB left')
check('if(vx_lowres_pres_off&&i->fb_bytes==vx_lowres_pres_off&&vx_lowres_pres_size<=limit-vx_lowres_pres_off)i->fb_bytes+=vx_lowres_pres_size;' in n3,'the 3D engine may draw into the present block (the stretch\'s target)')
check('static DWORD lr_map(DWORD n, DWORD g, DWORD t) {return ((2UL * n + 1UL) * g) / (2UL * t);}' in vs and 'static DWORD lr_map(DWORD n,DWORD g,DWORD t) {return ((2UL*n+1UL)*g)/(2UL*t);}' in dd,
      'the CPU copy (VxD) and the HAL\'s rectangles take the 3D stretch\'s pixel')
check('if(vx_lowres_pres_off) for(i = 0; i < vesa_modes_cnt && k < 18; i++)' in vs,'VX_probe 8: no low-resolution mode listed without the present block')
check('else if(sub == 9) /* .900CC' in vs and 'o[2] = vx_lowres_on; o[3] = vx_lowres_tw | (vx_lowres_th << 16);' in vs and 'else if(sub == 10) /* .900CC' in vs and 'vx_lock(); VX2D_sync(); /* the engines\' work on the source done first */' in vs,
      'VX_probe 9 (the scaled state) and 10 (the CPU copy for the HAL, after the engines)')
check('a[8],na=params->cbInBuffer/4' in vm,'the probe request takes up to 8 words')
check("lr_mark((LONG)left, (LONG)top, (LONG)right, (LONG)bottom); /* .900CC */" in vs and "if(!(state->Client_ECX & FBHDA_ACCESS_MOUSE_MOVE)) VX_lowres_mark_all();" in vm and 'if(!vx_lowres_on || !hda) return; lk = FBHDA_lock();' in vs,
      'GDI: the DRV\'s accesses (whole screen or its rectangle) and 2D requests mark what they may draw; nothing outside a scaled mode')
check("if(fb_lock_cnt == 0 && lr_dirty && !(flags & FBHDA_ACCESS_MOUSE_MOVE))" in vs and vs.index('if(pres) {extern DWORD VX_flip_display(void); if(VX_lowres_present_shown(pl, pt, pr, pb))')>vs.index("\tFBHDA_release(lk);\n\tif(pres)"),
      'GDI: shown when the last access closes, after the lock (never from a mouse move\'s end)')
check("hda->rem4=0x43550000UL|(vx_lowres_on?0UL:1UL)" in vs,'GDI: no direct VRAM in a scaled mode (the DRV keeps the bracket)')
check('#define LR_CX(x) lr_cur((x), (LONG)wram->regs.s.cursor_spotx, hda->width, vx_lowres_tw)' in vs and vs.count('LR_CX(')>=3,'the hardware cursor placed on the enlarged picture (its hot spot)')
check('void VX_flip_home(DWORD off) {fl_home=off; crtc_set(off>>1); fl_display=off;}' in fl and ' fl_home=0; /* .900CC' in fl and 'if(v0!=home) {fl_reason=5; return;}' in fl,'flip: the home address; calibration there')
check('if(off!=vx_lowres_p0&&off!=vx_lowres_p1) return VXF_UNSUPPORTED;' in fl and 'need=vx_lowres_tp*vx_lowres_th;' in fl,'flip: a scaled mode flips between its two buffers only')
check('if(fl_home&&vx_lowres_on&&hda) VX_lowres_present_cpu(hda->surface,fl_home,0,0,(LONG)hda->width,(LONG)hda->height);' in fl and 'if(apply(fl_home)) fl_display=fl_home;' in fl,'flip: the reset goes home with the primary\'s picture')
check('#define FL_ROW(raw) ((((raw)>>16)*vx_scan_mul)/vx_scan_den)' in fl,'flip: the line counter scaled to the game\'s rows (GetScanLine)')
check('static int lr_get(lr_state *L)' in dd and "if(!hal||!hal->pFBHDA32||!lr_size(hal->pFBHDA32->width,hal->pFBHDA32->height)) return 0;" in dd,'HAL: the scaled state asked only in a low-resolution size')
check('back=q2[VXF_R_DISPLAY]==L.p0?L.p1:L.p0;' in dd and 'if(!flip_call(VXF_FRONT,back,0,q2))' in dd and 'pr=lr_present(&L,s.offset,back,0,0,(LONG)s.width,(LONG)s.height);' in dd and 's.offset=back;vx_lr_stat[3]++;' in dd,
      'HAL Flip: the frame into the buffer not shown (the flip before taken first), then the flip to it')
check('rc=VX_D3D_stretch_n(&td,&dr,&ts,&sr,full?0:&c,full?0:1);' in dd and 'in[0]=10;in[1]=src;in[2]=dst;' in dd,'HAL: the 3D stretch (a rectangle as the whole quad clipped), else the VxD\'s CPU copy')
check('lr_after(p->lpDDDestSurface,&p->rDest,5);' in dd and 'lr_after(p->lpDDSurface,whole?0:&r0,4);' in dd and 'if(!p->bHasRect)lr_lock_n=-1;' in dd,'HAL: a Blt onto the primary and the primary\'s Unlock (its Lock rectangles) shown')
lt=R('src','vx_lowres_test.c');mq=R('tools','pkg','make_quick.py')
check('VXLOWRES v1.4 (driver .900CC)' in lt and 'RDW_UPDATENOW' in lt and 'static int t_same(const vx_crt *a,const vx_crt *b,int log)' in lt and 'static DWORD shown_bad(' in lt and 'shown at %lux%lu' in lt,'VXLOWRES v1.3: the timing against the BIOS mode\'s, the shown picture, Unlock and Blt, the name for the photo')
check('4l. VXLOWRES v1.4' in mq,'QUICK: VXLOWRES v1.3\'s step text')
check("('lowres_scale',lowres_scale_checks)" in R('verification','verify.py') and 'def checks():' in R('verification','lowres_scale.py'),'verification: lowres_scale.py counted')
check('assert n==9+15,n' in R('verification','directdraw.py'),'verification: the mode table from the shown sizes\' donors')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
