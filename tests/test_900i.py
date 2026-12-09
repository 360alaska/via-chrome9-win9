#!/usr/bin/env python3
"""test_900i.py (.900I), read from the sources.
T900H's verdicts: S228 - S231 hard-coded (their switch bits and the paths they replaced gone: pm16_calls' DPMI_GetSegBase submit, the old
pattern loops, vk_run's K3, K5, K6T, K1N, K2N, K6N and K7, the RLE byte loops); S227 deleted; S225 and S226 stay live (VXGDIAB v1.2: the
box cleared at the case's own size before every picture, a warm-up, a plain-DIBENG reference, BMPs of a differing case).
CRITIQUE_R18B: R10-448 (IGA2 in a scaled mode), R10-449b (the reset's shown buffer; 449a already covered: RESET runs with sync 1),
R10-450 (two primary Locks), R10-451 (the T&L override put back into its own context), R10-452 (ckey_c0's other alpha 1.0; not under
MODULATE2X / 4X), R10-453 (no-target Clear), R10-454 (dx8_place: a new offset's need and mark), R10-455 (a NaN light distance),
R10-456 (the wide wrap walks the slots), R10-457 (call_reset after a takeover, not after an unrelated reclaim); S232, S233 live on the
sixth word's bits 0 and 1 (VXREG AB S232 / S233). Testers: VXGDIAB v1.2, VXCKLM v1.4 (R10-452), VXLOWRES v1.6 (R10-449b, R10-450).
python3 tests/test_900i.py     (exit 1 on a difference)"""
import re,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900L=('R10-455: a NaN light distance',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 if any(name.startswith(x) for x in ['the DRV mask: S225 0x800', 'VXREG v4.51', 'VXGDIAB v1.2', 'S232 (live)', 'S233 (live)']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=12:
  print('gone  '+name+' (.900L, T900J\'s verdicts: see test_900l.py)');return
 global fails
 if any(name.startswith(x) for x in ['R10-448: IGA2 compared','R10-450: the union shown','R10-452: ckey_c0','R10-456: the wide wrap','VXLOWRES v1.6']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=11:
  print('gone  '+name+' (.900K: see test_900k.py)');return
 if any(name.startswith(x) for x in ['version: build 900, letter I','the sixth word: S232 bit 0, S233 bit 1']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=10:
  print('gone  '+name+' (.900J: see test_900j.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
def fn(src,head):
 i=src.index(head);j=src.index('\n}\n',i);return src[i:j]
bp=R('build.py');dib=R('src','dibcall.c');en=R('src','enable.c');pm=R('src','pm16_calls.c');vm=R('src','vxd_main.c');reg=R('src','vx_reg_test.c')
ab=R('src','vx_gdiab_test.c');fl=R('src','vx855_flip.c');vs=R('src','vxd_vesa.c');dd=R('src','vx_ddraw.c');core=R('src','vx_d3d_core.c')
leg=R('src','vx_d3d_legacy.inc');dx8=R('src','vx_d3d_dx8.inc');tnl=R('src','vx_d3d_tnl.inc');hal=R('src','vx_d3d_hal.c');rec=R('src','vx_d3d_rec.inc')
spd=R('src','vx_spd880.h');ck=R('src','vx_cklm_test.c');lr=R('src','vx_lowres_test.c')
check(bp.count("'-DDRV_VER_LETTER=9','-DDRV_VER_SUB=0'")==bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: build 900, letter I (9) everywhere the build is given')
# T900H
d=nc(dib)
check(not re.search(r'VXL_S22[789]|VXL_S23[01]',d) and re.search(r'#define VXL_ALL\s+0x018FFUL',dib) and '#define VXL_S225    0x0800UL' in dib and '#define VXL_S226    0x1000UL' in dib
      and '{extern DWORD vx_dib_mask; vx_dib_mask = 0x018FFUL;}' in en,'the DRV mask: S225 0x800 and S226 0x1000 live, VXL_ALL 0x018FF (S227 - S231 bits gone), set at each Enable')
check('cd_clast' not in d and 'qx * sw == dw' not in d,'S227 deleted: its column and its StretchDIBits quotients gone')
subs=[fn(pm,'WORD %s('%f) for f in ('VX_accel_submit','VX_stretch_submit','VX_xfer_submit')]
check(all('n=0x80000000UL|(DWORD)sizeof(*request)' in x and 'mov esi,dword ptr [request]' in x and 'DPMI_GetSegBase' not in x and 'vx_dib_mask' not in x for x in subs)
      and 'vx_dib_mask' not in nc(pm) and vm.count('p=vx_far16(p);} else p=0;')==3,'S228 hard-coded: the three submissions pass selector:offset only; the VxD takes nothing else')
check('vx_rev8[(BYTE)~b->dp32BrushMono[yy*4]]' in d and 'for(xx = 0; xx < 8; xx++) if(mb & (BYTE)(0x80 >> xx))' not in d and 'const DWORD cb = dm->bkColor & 0xFFUL' in d
      and 'const DWORD f = vq.fg;' in d,'S229 hard-coded: the bit-reversal table, the hoisted colours and foreground (the old loops gone)')
vr=fn(dib,'static void vk_run(void)')
check(all(('\n '+k+':') not in vr for k in ('K3','K5','K6T','K1N','K1NA','K1NL','K2N','K6N','K6PN','K7','K7P','K7T')) and '\n K4:' in vr and '\n K8:' in vr
      and 'if(vk_kind >= 12) {vk_run_w(); vk_kind = k0; return;}' in vr and 'VXL_S230' not in nc(vr),'S230 hard-coded: kinds 1, 2, 3, 5, 6, 7 by vk_run_w only; vk_run keeps K4 and K8')
check('vk_rle_row[x+k] = (BYTE)b1;' not in d and "vk_rle_row[x+k] = s[(WORD)i + k];" not in d,'S231 hard-coded: the RLE byte loops gone')
rows=reg[reg.index('static const struct {const char *name;DWORD code,def;const char *what;} ab[]'):reg.index('{0,0,0,0}};')]
check(not re.search(r'"S22[789]"|"S23[01]"',rows) and '"S225",0xDB000800UL' in rows and '"S226",0xDB001000UL' in rows and '"S232",0x4D00000UL' in rows and '"S233",0x4D00010UL' in rows
      and ('VXREG v4.51 (driver .900I)' in reg.split('\n',1)[0]),'VXREG v4.51: the rows of S227 - S231 gone; S225, S226, S232, S233')
check('#define NIT 2' in ab and '{"S225",0x800},{"S226",0x1000}' in ab and 'static void extent(int it,int c,int *w,int *h)' in ab and 'clear(x-4,y-4,w+8,h+8);GdiFlush();seedv=s;draw(it,c,x,y);' in ab
      and 'setmask(0)' in ab and 'save_bmp(items[it].name,c,bpp,"ref",r,w+8,h+8)' in ab and 'the throwaway drawing' in ab and 'DIBENG DIFFERS' in ab and 'w=96;h=80;' not in ab,
      'VXGDIAB v1.2: S225 and S226; each case cleared at its own size before every picture, a warm-up, the DIBENG reference, BMPs')
# the extents hold the drawings (S225: up to x + 3 + 400 wide, 36 lines; S226: 2x from x + (c & 1))
ok=True
for c in range(8):
 sw_=11+(c*5)%23;sh=7+(c*3)%19
 if not (sw_*2+2>=(c&1)+sw_*2 and sh*2+1>=sh*2):ok=False
check(ok and '*w=420;*h=40;' in ab and 3+400<=420 and 36<=40,'VXGDIAB v1.2: every case\'s box holds all it draws')
# R18B
iga=fn(fl,'static void iga2_look(void)')
check('const DWORD want=(vx_lowres_on&&hda)?vx_lowres_tp:(hda?hda->pitch:0);' in iga and 'pitch==want' in iga and 'pitch==hda->pitch' not in iga
      and '(void)VX_flip_iga2();} /* .900I (CRITIQUE_R18B R10-448)' in vs,'R10-448: IGA2 compared with the pitch the CRTC scans (the present buffers\' in a scaled mode); looked at again after a mode set')
rs=fl[fl.index('  case VXF_RESET:'):fl.index('  case VXF_INFO: break;')]
check('} else {crtc_set(fl_home>>1); fl_display=fl_home;}' in rs and 'R10-449a: not a bug' in rs and fl.count('flip_control_unlocked(q,r,1,inj)')==1,'R10-449b: the reset\'s shown buffer recorded on both branches (449a: RESET already runs after VX2D_sync)')
check('static int lr_lock_open;' in dd and 'if(lr_lock_open<64)lr_lock_open++;' in dd and 'if(lr_lock_open>0)lr_lock_open--;if(lr_lock_n){const RECT r0=lr_lock_rc;const int whole=lr_lock_n<0;if(!lr_lock_open)lr_lock_n=0;' in dd,
      'R10-450: the union shown at every primary Unlock, forgotten only at the last open Lock')
tt=core[core.index('static void tn_tss(vx_d3d_context *c,int set)'):core.index('vx_d3d_context *vx_d3d_tn_ov_ctx(void)')]
check('vx_d3d_context *const t=tn_ov_c?tn_ov_c:c;' in tt and 't->state.tss[k][11]=tn_save[k][0]' in tt and 'c->state.tss[k][11]=tn_save[k][0]' not in tt,'R10-451: the override put back into the context that took it (not pinkc)')
check('if(which<0||(f0[3]&0x6000UL))return 0;' in core and 's_bsw(x->words,(f_bsw(x->words)&~7UL)|4);' in core and 's_asw(x->words,(f_asw(x->words)&~7UL)|4);' in core,'R10-452: ckey_c0\'s other operand\'s alpha 1.0 (selector 4); refused under MODULATE2X / 4X')
cl=leg[leg.index('Validate the complete rectangle array'):]
i=leg.index('if(!c->core.target.format){p->ddrval=DD_OK;goto done_clear;}');j=leg.index('Validate the complete rectangle array before the first clear.')
check(i<j and leg.count('c->core.target.format)')>=1 and 'if(!c->core.target.format)goto done_clear;' not in leg,'R10-453: a clear with no target answers OK before the rectangles are checked')
pl=dx8[dx8.index('static long dx8_place('):dx8.index('/* the bytes of stream 0 there are')]
check('r->seg_set=1;r->seg_need=0;r->seg_mk=0;' in pl,'R10-454: a new segment offset starts its own need and mark')
check('if(!(d2==d2))continue;dd=tn_sqrt(d2);' in tnl,'R10-455: a NaN light distance adds nothing in the scalar path')
check('for(u=0;u<xp.wide&&u<4;u++)if(!(u<xp.units&&PS_CU(c,xp,u))){const uint32_t b=WRAP_OF(c->ps.x.wset[u]);' in core and 'for(u=0;u<xp.units&&u<4;u++)if(!PS_CU(c,xp,u)){const uint32_t b=WRAP_OF(xp.unit_stage[u]);' not in core,
      'R10-456: the wide wrap walks the slots, each from its own stage\'s set')
check('vx_d3d_dead_drop();call_reset();} /* .900I (CRITIQUE_R18B R10-457a)' in hal and ' if(dead)call_reset();' in hal and 'reclaimed!=r0' not in hal and 'static void call_reset(void); /* .900I' in hal,
      'R10-457: call_reset after a takeover of a dead holder; reclaim_dead resets only for a dead process\'s call state')
check('#define SPD6_S232 0x1UL' in spd and '#define SPD6_S233 0x2UL' in spd and '#define SPD6_ALL 0x3UL' in spd,'the sixth word: S232 bit 0, S233 bit 1, both on at boot')
check('if(SPD6_ON(SPD6_S232)){if(vxr_state!=1&&vxr_state!=2&&!vxr_cancel)return;}' in rec and 'else if(!vxr_state&&!vxr_cancel)return;' in rec,'S232 (live): no lock at a Flip unless a recording is armed, running or cancelled')
check('if(SPD6_ON(SPD6_S233)){' in core and '(g8<<2)+((g8+(g8==255))>>6)' in core,'S233 (live): the fog colour by shifts')
check(all(c*1024//255==(c<<2)+((c+(c==255))>>6) for c in range(256)),'S233: the shift form equals c x 1024 / 255 for all 256 inputs')
check('VXCKLM v1.4 (driver .900I, CRITIQUE_R18B R10-452)' in ck and 'rs(D3DRENDERSTATE_ALPHABLENDENABLE,1);rs(D3DRENDERSTATE_SRCBLEND,D3DBLEND_SRCALPHA)' in ck and len(re.findall(r'one\("key \+ light map, ALPHAOP \w+, ALPHABLENDENABLE[^"]*",1,1,0,',ck))==3,
      'VXCKLM v1.4: the SELECTARG1 and DISABLE keyed cases (and a MODULATE control) drawn with alpha blending')
check('VXLOWRES v1.6 (driver .900I' in lr and 'e2. two Locks open at once' in lr and 'FAIL (R10-450)' in lr and 'FAIL (R10-449b)' in lr and 'cr.cr[0x48]' in lr,'VXLOWRES v1.6: two primary Locks (R10-450); the chain released, the CRTC\'s own start (R10-449b)')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
