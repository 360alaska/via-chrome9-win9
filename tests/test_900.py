#!/usr/bin/env python3
"""test_900.py (.900): CRITIQUE_R17A_897 (R17 partial 1: A01-A03 display, B01 2D / flip; an outside review and an outside review), checked against .897.
Bugs: R10-376 (a depth change into 8 bpp gets the default palette; no colour table at 16 / 32 bpp), R10-377 (an 8-bit memory -> screen
copy left to DIBENG under background palette translation), R10-378 (a refused mode that left the old one up whole keeps the desktop:
no teardown, no second set), R10-379 (DirectDraw's PRIMARYGAMMA above 8 bpp), R10-380 (a lost ring flip another thread turned into a
CPU flip is waited for), R10-381 (the cursor unit switched with hc_ready cleared first and the hide always run), R10-382 (DPI held to
48 - 480), R10-383 (stretch_body's unreachable divide a row gone). Speed, live: S160 - S162 (the DRV's path mask 0x100 - 0x400, VXREG's
DRV switch back), S163 - S165 (the sixth word's bits 11 - 13). S163 and S165 are compiled here from the source, both forms, and run on
random inputs: the same words. VXGDIAB v1.0 checks all six on the board (pictures off against on, then A-B-B-A), VXDEPTH v1.1 the DAC
after a change into 8 bits, VXFLIPF v1.5 the gamma cap.
python3 tests/test_900.py     (exit 1 on a difference)"""
import re,os,sys,subprocess,tempfile,random
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900A=['R10-378: a refusal that touched nothing','the sixth word: S159, S163 - S165',"the emulated VxD's word 0x3C00"] # .900A (R17B: R10-384 reworked R10-378's ReEnable lines; S166 deleted the call capture): test_900a.py
_SUP900H=['S160 - S162: the path mask bits', 'VXREG v4.44: AB S160 - S165', 'S160: the pattern brush in one pass', 'S161: kinds 9 - 11 picked by the switch', 'S162: a 1- or 4-bit table cleared', 'S163: the staged 1-bit loops', 'S165: the pattern rows mirrored', 'S164: 1:1 bounds by subtraction'] # .900H (CRITIQUE_R18A: the DRV mask a DWORD with S225 - S231; R10-441: the second set's kept mode is success): test_900h.py
def _ver900h():b=open(os.path.join(root,'build.py'),encoding='latin-1').read();return int(re.search(r"DRV_VER_LETTER=(\d+)",b).group(1))
def check(ok,name):
 if any(name.startswith(x) for x in ['VXGDIAB v1.0: S160 - S165']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=9:
  print('gone  '+name+' (.900I: see test_900i.py)');return
 if any(name.startswith(x) for x in _SUP900H) and _ver900h()>=8:
  print('gone  '+name+' (.900H: see test_900h.py)');return
 if any(name.startswith(x) for x in _SUP900A) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
def cc(src,name):
 td=tempfile.mkdtemp();cf=os.path.join(td,'t.c');ex=os.path.join(td,'t');open(cf,'w').write(src)
 r=subprocess.run(['gcc','-w','-O1',cf,'-o',ex],capture_output=True,text=True)
 if r.returncode:return False,r.stderr[-300:]
 r2=subprocess.run([ex],capture_output=True,text=True);return r2.returncode==0,r2.stdout.strip()[-120:]
bp=R('build.py')
check('DRV_VER_BUILD=900' in bp and 'DRV_VER_BUILD=899' not in bp and '10.900.0.0' in R('src','res','vx85598.inf'),'version: build 900 in build.py and the INF source')
sp=nc(R('src','vx_spd880.h'))
check('#define SPD6_S163 (1UL<<11)' in sp and '#define SPD6_S164 (1UL<<12)' in sp and '#define SPD6_S165 (1UL<<13)' in sp and '#define SPD6_ALL (SPD6_S159|SPD6_S163|SPD6_S164|SPD6_S165)' in sp,
      'the sixth word: S159, S163 - S165 (0x3C00 at boot)')
check("getattr(self,'spd888',0x3C00)" in R('verification','directdraw.py') and 'assert w0==0x3C00' in R('verification','d3d_callbacks.py'),'the emulated VxD\'s word 0x3C00')
reg=R('src','vx_reg_test.c')
rows=re.findall(r'\{"(S\d+|SPD888|SPDEND)",0x([0-9A-F]+)UL',reg)
check('VXREG v4.44' in reg and ('S160','DB000100') in rows and ('S161','DB000200') in rows and ('S162','DB000400') in rows and ('S163','4D000B0') in rows and ('S164','4D000C0') in rows and ('S165','4D000D0') in rows
      and 'if((ab[k].code&0xFF000000UL)==0xDB000000UL){' in reg and '#include "vx_hatch_diag.h"' in reg,'VXREG v4.44: AB S160 - S165 (the DRV switch through VXH_DIBCTL again)')
en=R('src','enable.c');md=R('src','modes.c');mh=R('src','minidrv.h')
check('const int init_pal = !bReEnabling || !lpColorTable;' in en and '            if( init_pal ) {' in en and 'else lpColorTable = NULL;' in en,'R10-376: the default palette whenever no table is current; none at 16 / 32 bpp')
dib=R('src','dibcall.c')
check('if(wBpp == 8 && ((lpDriverPDevice->deFlags | e->deFlags) & PALETTE_XLAT)) return vx_mb_skip(12);' in dib,'R10-377: background palette translation leaves an 8-bit memory -> screen copy to DIBENG')
check('wPhysUntouched = 1; /* .900 (R10-378) */' in md and 'wPhysUntouched = (hda->flags & FB_VX_MODE_KEPT) != 0;' in md and 'if( !rc && bReEnabling && wPhysUntouched ) {' in en
      and 'if(!wPhysUntouched && Enable( lpDevice, 0, NULL, NULL, NULL )) {' in en and 'extern int wPhysUntouched;' in mh,'R10-378: a refusal that touched nothing keeps the desktop and sets no mode again')
dd=R('src','dddrv.c')
check('if(hda->bpp > 8) hal->ddHALInfo.ddCaps.dwCaps2 |= 0x00020000UL;' in dd and dd.index('dwCaps2 |= 0x00020000UL') > dd.index('dwCaps2 |= DDCAPS2_WIDESURFACES;'),'R10-379: DDCAPS2_PRIMARYGAMMA above 8 bpp')
fl=R('src','vx855_flip.c')
check('if(fl_seq!=s||!fl_pend) {vx_unlock(); return;}\n  if(!vx_flip_ring_pend) {vx_unlock(); t0=Get_System_Time();}' in fl and 'else if(VX3DN_ring_flip_lost()) {fl_ring_lost(); vx_unlock(); t0=Get_System_Time();}' in fl,
      'R10-380: a ring flip already made a CPU flip is waited for')
d2=R('src','vx855_2d.c')
check('{hc_ready=0; hc_pos_ok=0; VX2D_hwcur_hide(); vx2d_hwcur=value&3UL; if(vx2d_hwcur>2) vx2d_hwcur=0;}' in d2 and '{hc_ready=0; hc_pos_ok=0; VX2D_hwcur_hide(); vx2d_hwcur=vx2d_hwcur_cfg;}' in d2
      and 'if(hc_on) VX2D_hwcur_hide(); vx2d_hwcur=' not in d2,'R10-381: the cursor unit switched not ready and hidden first (a pending off written)')
it=R('src','init.c')
check(it.count('if( wDpi < 48 || wDpi > 480 ) wDpi = 96;')==2,'R10-382: DPI from SYSTEM.INI and from the VDD held to 48 - 480')
check('int inc=0;' not in d2 and 'rowsrc=inc?' not in d2 and 'rq=tlo-r.sy; rr=(uint32_t)((int32_t)r.top-sdy)-rq*r.ky;' in d2 and 'rowsrc=rq;' in d2,'R10-383: stretch_body\'s unreachable divide a row gone; the first row from tlo')
# the small ones
check('  k_release(); /* .900 (CRITIQUE_R17A_897): the complete_pending() that stood here went' in d2 and 'if(!kmode) memcpy(pend.saved,saved,sizeof(saved));' in d2,'R17A: the second complete_pending gone; pend.saved copied only out of keep mode')
check('extrn	SwitchToBgnd_ : near' in R('src','sswhook.asm') and 'extrn	SwitchToFgnd_ : near' in R('src','sswhook.asm'),'R17A (not a fault): sswhook\'s externs say near, as the code is')
# S160 - S162 (DRV)
check(re.search(r'#define VXL_S160\s+0x0100U',dib) and re.search(r'#define VXL_S161\s+0x0200U',dib) and re.search(r'#define VXL_S162\s+0x0400U',dib) and re.search(r'#define VXL_ALL\s+0x07FFU',dib)
      and 'vx_dib_mask = 0x07FF;' in en,'S160 - S162: the path mask bits 0x100 - 0x400, on at load and at each Enable')
check('if(vx_dib_mask & VXL_S160)' in dib and 'vq.fg = fg; vq.bg = havebg ? bg : fg;' in dib,'S160: the pattern brush in one pass')
# S160's two forms as written, on random 64-pixel patterns (the rule, in Python, both ways)
def old160(p):
 fg=p[0];bg=fg
 for v in p:
  if v!=fg:bg=v;break
 more=any(v!=fg and v!=bg for v in p);return fg,bg,more
def new160(p):
 fg=p[0];bg=0;hb=0;more=0
 for v in p:
  if v!=fg:
   if not hb:bg=v;hb=1
   elif v!=bg:more=1
 return fg,(bg if hb else fg),bool(more)
rr=random.Random(160);bad=0
for n in range(20000):
 k=rr.choice([1,2,3,5]);cols=[rr.getrandbits(32) for _ in range(k)];p=[rr.choice(cols) for _ in range(64)]
 a=old160(p);b=new160(p)
 if a[2]!=b[2] or (not a[2] and a[:2]!=b[:2]):bad+=1
check(bad==0,'S160: the one pass gives the old foreground, background and colour choice (20,000 random patterns)')
check('if(vx_dib_mask & VXL_S161) vk_kind = k0 == VK_24_32 ? 9 : k0 == VK_T16_32 ? 10 : k0 == VK_24_16 ? 11 : k0;' in dib and ' K1N:' in dib and ' K2N:' in dib and ' K6PN:' in dib and 'vk_kind = k0;' in dib,
      'S161: kinds 9 - 11 picked by the switch and put back after')
# S161's kernels in Python: the loads they make against the old ones' result, on random rows
def k1_old(b,i):return b[i]|b[i+1]<<8|b[i+2]<<16
def k1_new(b,i,last):return (b[i]|b[i+1]<<8|b[i+2]<<16) if last else ((b[i]|b[i+1]<<8|b[i+2]<<16|b[i+3]<<24)&0xFFFFFF)
def to565(e):return ((e>>8)&0xF800)|((e>>5)&0x7E0)|((e>>3)&0x1F)
bad=0
for n in range(3000):
 w=rr.randint(1,40);b=bytes(rr.getrandbits(8) for _ in range(w*3))
 for i in range(w):
  if k1_new(b,i*3,i==w-1)!=k1_old(b,i*3):bad+=1
 for i in range(0,w-1,2):
  p0o=to565(k1_old(b,i*3));p1o=to565(k1_old(b,i*3+3))
  d0=b[i*3]|b[i*3+1]<<8|b[i*3+2]<<16|b[i*3+3]<<24;p0n=to565(d0)&0xFFFF
  d1=(b[i*3+2]|b[i*3+3]<<8|b[i*3+4]<<16|b[i*3+5]<<24)>>8;p1n=to565(d1)
  if p0o!=p0n or p1o!=p1n:bad+=1
check(bad==0,'S161: a dword load masked (K1N) and the pair\'s loads at 0 and 2 (K6PN) give the old pixels, no byte past the row read')
check("{const WORD lim = (vx_dib_mask & VXL_S162) ? (WORD)(1U << bt) : 256; for(; k < lim; k++) vk_pal[k] = 0;}" in dib,'S162: a 1- or 4-bit table cleared to its own size')
# S163 and S165 (VxD), compiled from the source: both forms on random input
m=re.search(r'#define XF_PIX\(X\).*?\n(      if\(vx3dn_spd888&SPD6_S163\) \{.*?\n      \}\n)#undef XF_PIX',d2,re.S)
check(m is not None,'S163: the staged 1-bit loops behind bit 11')
if m:
 body=m.group(1)
 src=r'''#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#define SPD6_S163 (1UL<<11)
static uint32_t vx3dn_spd888;static const uint8_t *s;static uint32_t c1,cz;
struct {uint32_t w;} rr_,*r=&rr_;
#define XF_PIX(X) ((((s[(X)>>3]>>(7-((X)&7)))&1)?c1:cz))
static void run(uint8_t *d,uint32_t bytes,uint32_t x){uint32_t i;
'''+body+r'''}
int main(void){uint8_t src[64],a[1024],b[1024];int n,bad=0;srand(163);
 for(n=0;n<20000;n++){uint32_t bytes=(rand()&1)?2:1,x=rand()%64;int k;for(k=0;k<64;k++)src[k]=rand();s=src;c1=rand()*65537u;cz=rand()*31u;r->w=1+rand()%(bytes==2?200:200);
  if(x+r->w>512)r->w=512-x;memset(a,0xA5,1024);memset(b,0xA5,1024);
  vx3dn_spd888=0;run(a,bytes,x);vx3dn_spd888=SPD6_S163;run(b,bytes,x);
  if(memcmp(a,b,1024))bad++;}
 printf("%d cases differ\n",bad);return bad!=0;}
'''
 ok,out=cc(src,'s163');check(ok,'S163: the loops with constant shifts write the old dwords (20,000 random rows at 16 and 8 bpp; %s)'%out)
m=re.search(r'(  \{uint8_t rev\[8\];const int s165=.*?\n  if\(s165\)\{.*?\}\n)',d2,re.S);m2=re.search(r'(   if\(t\.op==VX2D_MONO\) \{.*?\n    if\(s165\).*?\n    else\n    for\(k=0;k<8;k\+\+\).*?\n)',d2,re.S)
check(m is not None and m2 is not None,'S165: the pattern rows mirrored once a batch behind bit 13')
if m and m2:
 src=r'''#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#define SPD6_S165 (1UL<<13)
#define VX2D_MONO 2
static uint32_t vx3dn_spd888;
static uint32_t vx_rev8(uint32_t b) {b=((b&0xF0UL)>>4)|((b&0x0FUL)<<4);b=((b&0xCCUL)>>2)|((b&0x33UL)<<2);return ((b&0xAAUL)>>1)|((b&0x55UL)<<1);}
struct {int op;uint32_t mono[2];} t;
static void run(uint32_t y,uint32_t *o0,uint32_t *o1){
'''+m.group(1)+r'''
'''+m2.group(1)+r'''    *o0=m0;*o1=m1;}
}}
int main(void){int n,bad=0;srand(165);t.op=VX2D_MONO;
 for(n=0;n<50000;n++){uint32_t y=rand(),a0,a1,b0,b1;t.mono[0]=rand()*65537u;t.mono[1]=rand()*31337u;
  vx3dn_spd888=0;run(y,&a0,&a1);vx3dn_spd888=SPD6_S165;run(y,&b0,&b1);if(a0!=b0||a1!=b1)bad++;}
 printf("%d cases differ\n",bad);return bad!=0;}
'''
 ok,out=cc(src,'s165');check(ok,'S165: the rows mirrored once give the old m0 / m1 for every first line (50,000 cases; %s)'%out)
check('if(one&&(vx3dn_spd888&SPD6_S164)) {' in d2 and 'c0=(uint32_t)((int32_t)r.left-sdx); c1=(uint32_t)((int32_t)r.right-1-sdx);' in d2,'S164: 1:1 bounds by subtraction behind bit 12 (a divide by 1 is the number itself)')
# the testers
g=R('src','vx_gdiab_test.c')
check('VXGDIAB v1.0' in g and all(('"S%d"'%k) in g for k in range(160,166)) and 'VXGDIAB.EXE' in bp and "if 'GDIAB' in extra:" in R('tools','pkg','make_quick.py'),'VXGDIAB v1.0: S160 - S165 pictures and A-B-B-A at 32, 16 and 8 bits; built; a QUICK step')
dp=R('src','vx_depth_test.c')
check('VXDEPTH v1.1' in dp and 'else if(b==8&&dac_static())fails++;' in dp,'VXDEPTH v1.1: the DAC\'s static colours after a change into 8 bits (R10-376)')
ff=R('src','vx_flipf_test.c')
check('VXFLIPF v1.5' in ff and 'v1.5 R10-379: PRIMARYGAMMA' in ff,'VXFLIPF v1.5: the gamma cap on the desktop\'s depth (R10-379)')
print('%s: %d wrong'%('FAILED' if fails else 'PASSED',fails));sys.exit(1 if fails else 0)
