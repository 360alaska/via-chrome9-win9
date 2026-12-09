#!/usr/bin/env python3
"""test_883.py (.883): CRITIQUE_R12_880C (R10-181..193, U94-U100, S85-S90), CRITIQUE_R13_882 (R10-194..197) and CRITIQUE_882_RESULTS
(the .878-.882 speed items folded: winners hard-coded, losers dumped; adaptive vsync A1-A5). Behaviour where the host runs it (plan_bytes,
the adaptive swap's decision, the folded switch words gone from the core), the rest by source.
  python3 tests/test_883.py     (exit 1 on a difference)"""
import ctypes as C,os,re,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src')
fails=0
_FOLDED=('version:','switches: the VxD','switches: no .880','switches: VXREG','S88:','S90:','switches: .880-.882','S86 hard-coded','switches: the BC','R10-188: four','review B2 / B4','S87:','S89:','VXDX8 v2.48') # .885: the fourth word gone (S85 / S87 hard-coded, S89 dumped; test_885.py) # .884: the build number moved on; S88 and S90 hard-coded (test_884.py)
_F888=('A1 / G1: a late frame', 'G3: -2 .. -4') # .888: changed on purpose (R10-245 / S123: vs_q, the grid past the missed blank; test_888.py)
_SUP898=('R10-194: plan_bytes counts DXT levels','R10-194: the small levels') # .898 (R16 partial 5, S02 #1): every level now rounded to 256 bytes (the allocation's own boundary): test_898.py
_SUP900A_R17C=['review B1: stage 3 under the T&L'] # .900A (CRITIQUE_R17C: R10-407: stage 3 searched only when it exists): test_900a.py
_SUP900L=('U100: the fast cursor move',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 if any(name.startswith(x) for x in _SUP900A_R17C) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 global fails
 if name.startswith(_SUP898) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=898:
  print('gone  '+name+' (.898: see test_898.py)');return
 if not ok and name.startswith(_F888):print('gone  '+name+' (.888: see test_888.py)');return
 if not ok and name.startswith(_FOLDED):print('gone  '+name+' (.884 / .885: moved on; see test_884.py, test_885.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
def X(path):return os.path.exists(os.path.join(root,path))
def NC(t):return re.sub(r'/\*.*?\*/','',re.sub(r'//[^\n]*','',t),flags=re.S) # the code without its comments
core=S('vx_d3d_core.c');hal=S('vx_d3d_hal.c');vxd=S('vx_native3d_vxd.c');hw=S('vx_native3d_hw.c');vm=S('vxd_main.c');ves=S('vxd_vesa.c')
icd=S('vxgl_icd.c','gl');st=S('vxgl_state.c','gl');tx=S('vxgl_tex.c','gl');gh=S('vxgl.h','gl');ms=S('vxgl_mesa.c','gl');bp=open(os.path.join(root,'build.py')).read()
reg=S('vx_reg_test.c');n3h=S('vx_native3d.h');d8=S('vx_d3d_dx8.inc');fbh=S('vxd_fbhda.c');dd=S('vx_ddraw.c');d2=S('vx855_2d.c')

# ---- version, ABI
check("DRV_VER_BUILD=883" in bp and all('10.883.0.0' in open(os.path.join(root,'driver',f),encoding='latin-1').read() for f in os.listdir(os.path.join(root,'driver')) if f.upper().endswith('.INF')),'version: build 883 in build.py and every INF')
check('#define VX3DN_ABI 0x00010005UL' in n3h or re.search(r'VX3DN_ABI\s+0x00010005',n3h) is not None,'R10-197: the packet ABI is 0x00010005')

# ---- the folded switch words: gone from the core and the VxD, the fourth word in place
lib=C.CDLL(os.path.join(here,'core.so'))
def has(n):
 try:C.c_uint32.in_dll(lib,n);return True
 except ValueError:return False
check(not any(has(n) for n in ('vx_d3d_spd880','vx_d3d_spd881','vx_d3d_spd882','vx3dn_spd881','vx3dn_spd882')) and has('vx_d3d_spd883') and has('vx3dn_spd883'),'switches: .880-.882 words gone from the core and the VxD set-up; the fourth word (spd883) there')
check(has('vx3dn_spd883') and C.c_uint32.in_dll(lib,'vx3dn_spd883').value==0x3D,'switches: the VxD\'s fourth word all on at boot (S85, S87-S90: 0x3D; S86 hard-coded)')
check('uint32_t vx3dn_spd883=0x3DUL;' in hw and not re.search(r'vx3dn_spd88[0-2]\b',hw+vxd+vm) and not re.search(r'vx_d3d_spd88[0-2]\b',core+hal+icd),'switches: no .880-.882 switch word left in the VxD, the HAL, the core or the ICD')
check(all(('"S%d"'%k in reg) for k in (85,87,88,89,90)) and '"S86"' not in reg and 'SPD883' in reg and not re.search(r'"S(5[3-9]|6\d|7\d|8[0-4])"',NC(reg)) and 'SPD882' not in NC(reg) and 'SPD878' not in NC(reg),'switches: VXREG has SPD883 and S85 .. S90, no .878-.882 rows')
check('0x4B' in vm and not re.search(r'case 0x4[89A]\d',vm),'switches: the BC codes 4B000x and 47A000x answered; 48N / 49N / 4AN gone')

# ---- KEEP items hard-coded (no switch left), DUMP items gone
check('#define VXGL_SURF_NE(a,b) (!vxgl_eqw((a),(b),sizeof(vx3dn_surface)))' in gh or 'VXGL_SURF_NE(a,b) !vxgl_eqw' in gh or re.search(r'#define VXGL_SURF_NE\(a,b\)\s*\(?!vxgl_eqw',gh) is not None,'S77 kept: the surface compares by words, no switch')
check('st_total64' in icd and 'st_total+=' not in icd and 'SPD1_S77' not in icd+st+ms,'S77 kept: the call total as an integer only')
check('rc_pend_hint' not in NC(hal),'S82 dumped: the callback lock\'s pending hint gone')
check('dxt_pack_discard' not in NC(dd) and 'ft_q_tick' not in NC(dd),'S53 / S61 / S66 dumped: their code gone from VXDDRAW')
check('vx_tnl_cand' not in bp and not re.search(r'\btnq_gpos\b|\btnq_lit1p\b',NC(core+S('vx_d3d_tnl.inc')+S('vx_d3d_tnl_soa.inc'))),'S73-S75 kept: only the staged kernels dispatched; the old C kernels gone')

# ---- R10 items
check('!(sc&DDSCAPS_SYSTEMMEMORY)' in hal and hal.count('DDSCAPS_SYSTEMMEMORY')>=2,'R10-181: forget_locked never matches a system-memory copy (both passes)')
check('cb_took(a);if(o!=a)cbm_drop(o);' in hal,'R10-182: the take-over notes the new owner before it drops the old one')
i=vxd.find('if(excluded){if(!fault&&fx_inflight&&!fx_retire(1)')
check(i>0 and vxd.count('if(excluded){if(!fault&&fx_inflight&&!fx_retire(1)')==2 and vxd.count('if(excluded)FBHDA_access_end(0);')>=2,'R10-183: the excluded draw retired before the access ends (submit and batch)')
check(not X('src/vxd_async.c') and not X('src/async.h') and 'vx_direct' not in ves and 'wram_changes' not in ves and 'VESA_draw(' not in ves and 'VESA_configure_wc' in ves and 'VESA_configure_direct' not in vm and 'vxd_async' not in bp,'R10-184: the shadow path deleted (vx_direct, VESA_draw, the async refresh, the blits)')
check('FBHDA_refresh' not in S('vxd_fbhda.c') and 'OP_FBHDA_REFRESH' not in S('3d_accel.h') and 'mouse_get_rect' not in S('vxd_mouse.c')+ves,'R10-184: FBHDA_refresh and the shadow\'s mouse rectangle gone')
check('Client_EFlags & 0x20000UL' in vm,'R10-185: a V86 caller is refused')
check('static int ctx_live(' in icd and icd.count('ctx_live(')>=3,'R10-186: the WGL calls read the context under the engine lock and check it is still alive')
check('dwExpectedSize' in d8,'R10-187: the DX8 buffer size from the header\'s expected size')
check('if(units==4){x->ps=1;' in core and 'VX_D3D_TOOMANYOPS' in core and 'vx_d3d_ff4' in core,'R10-188: four fixed-function stages composed in one pass; five reported')
check('FBHDA_clean' in fbh and 'R10-190' in fbh,'R10-190: FBHDA_clean reads its values inside the access')
check('c->core.target=c->fb->sback' in st,'R10-192: leaving an FBO puts the window\'s back buffer back as the target')
check('vxgl_fpu_time(&' in icd and 'R10-193' in icd,'R10-193: the FPU timing\'s clock and CR0 are the caller\'s locals')
check('vx_d3d_wide_wrap++' in core and 'tc.skip=0x1000' in core,'R10-196: a wide draw with WRAP on a unit is counted and left out')

# ---- R10-194: plan_bytes on the host (the function as it is in vxgl_tex.c, built with a stand-in plan)
fn=tx[tx.index('static uint32_t plan_bytes(const vxgl_plan *pl) {'):]
fn=fn[:fn.index('\n}\n')+3]
cs='''#include <stdint.h>
#define VX3DN_TEX_RGB565 6UL
#define VX3DN_TEX_DXT1 21UL
#define VX3DN_TEX_DXT5 23UL
typedef struct {unsigned levels,fmt,w,h,sd;int vol;} vxgl_plan;
'''+fn+'''
uint32_t pb(unsigned w,unsigned h,unsigned lv,unsigned f){vxgl_plan p={lv,f,w,h,1,0};return plan_bytes(&p);}
'''
d=tempfile.mkdtemp();cf=os.path.join(d,'pb.c');so=os.path.join(d,'pb.so');open(cf,'w').write(cs)
r=subprocess.run(['gcc','-std=c99','-shared','-fPIC','-O1',cf,'-o',so],capture_output=True,text=True)
if r.returncode:print(r.stderr[:800]);check(False,'R10-194: plan_bytes built on the host')
else:
 pb=C.CDLL(so).pb;pb.restype=C.c_uint32;pb.argtypes=[C.c_uint]*4
 def ref(w,h,lv,f):
  b=0
  for l in range(lv):
   lw=max(w>>l,1);lh=max(h>>l,1)
   if 21<=f<=23:row=max(((lw+3)//4)*(8 if f==21 else 16),32);b+=row*((lh+3)//4)
   else:b+=lw*lh*(2 if f==6 else 4)
  return b
 cases=[(1,1,1,21),(2,2,1,21),(6,6,1,21),(8,8,4,21),(256,256,9,21),(8,8,4,23),(64,16,7,22),(16,16,5,1),(32,32,6,6)]
 bad=[(c,pb(*c),ref(*c)) for c in cases if pb(*c)!=ref(*c)]
 check(not bad,'R10-194: plan_bytes counts DXT levels as whole blocks with a 32-byte row (1x1 DXT1 = 32, 6x6 = 64) %s'%(bad or ''))
 check(pb(1,1,1,21)==32 and pb(8,8,4,21)==64+32+32+32,'R10-194: the small levels: 1x1 DXT1 32 bytes, an 8x8 chain 160')

# ---- U items
check('wblit' not in ves and 'blit_t' not in S('wram.h') and 'vx_native_display_skips' not in S('vx855_3d.c')+S('vx85598.h') and 'vxd_async' not in S('makefile') and 'static void xp_take' not in core,'review: the shadow path\'s blit description, the skip counter, the makefile\'s async object and xp_take gone')
check('vx_status.mode_count=vesa_modes_cnt; /* .883 (review A2)' in S('vx855_vbe_init.inc'),'review A2: the mode count after the frame-buffer filter')
check('if(o!=a)cbm_drop(o);' in hal and 's85?pid:(LONG)GetCurrentProcessId());InterlockedExchange(&cb_tok_t,s85?tid:(LONG)GetCurrentThreadId());cb_takeovers++;' in hal,'review B2 / B4: a take-over of our own value keeps our slot; S85\'s IDs in the take-over too')
check(' if(TN_COP(st,3)!=1){uint32_t q,hit=0xFFFFFFFFUL;' in S('vx_d3d_tnl.inc') and '(tn_psm?(tn_psm&15UL):(xp.wide>=4?8UL:0UL))' in core,'review B1: stage 3 under the T&L matched to a set of its own in fixed function too, else left out')
check('vx_setmode_busy' in ves and 'if(vx_setmode_busy ||' in ves and 'vx_setmode_busy = 1;' in ves and 'vx_setmode_busy = 0;' in ves,'U100: the fast cursor move held off during a mode set')
check('VX_BIOS_MODE_FAILED' in ves[ves.index('static int dac_ready(void)'):][:600] and 'VX_MODE_REJECTED' in ves[ves.index('static int dac_ready(void)'):][:600],'U100: a failed later mode set leaves the 8bpp palette writable')

# ---- S85-S90
check('tok_hi' in hal and 'tok_raise(' in hal,'S85: the token lookup stops at the highest slot claimed')
check('vx3dn_spd883' not in S('vxd_lib.c') and 'while(num > 4 && *(const unsigned long *)p1' in S('vxd_lib.c'),'S86 hard-coded: memcmp by dwords (review: no hot path calls it, no A/B)')
check('SPD3_S87' in vxd,'S87: the per-packet sums under their bit (or the profile)')
check('SPD3_S88' in vxd and 'SPD3_S88' in ves,'S88: the exclusion test skipped for the known target; hda->stride for its size')
check('vx_stosd' in vxd and 'pad=4UL+((64UL-((ring_wordp+4UL)&63UL))&63UL)' in vxd,'S89: the kick padding by dwords')
check('dp2_s90' in hal,'S90: the DP2 entry keeps the token read once')

# ---- adaptive vsync (CRITIQUE_882_RESULTS A1-A5)
check('int vxgl_swap_default=-1;' in icd,'A2: the default interval is -1 (adaptive)')
check('if(n<-4){SetLastError(ERROR_INVALID_DATA);return FALSE;}' in icd,'A3: negative intervals down to -4 accepted, past it refused with ERROR_INVALID_DATA')
check('WGL_EXT_swap_control WGL_EXT_swap_control_tear' in icd,'A3: WGL_EXT_swap_control_tear in the WGL extension string')
sb=icd[icd.index('int vxgl_swap_blit(vxgl_fb *fb) {'):];sb=sb[:sb.index('\n return blit_to_window(fb,fb->back,&shown);}')]
check('n<0&&now>=fb->vs_tb+(__int64)m*per-vs_margin' in sb and 'fb->vs_tb+=(d/per)*per;' in sb and 'vs_stat[1]++' in sb,'A1 / G1: a late frame is shown at once; the blank grid moves on by whole periods')
check(sb.index('if(vxgl_engine_wait()){')<sb.index('vs_stat[1]++'),'G2: the frame finished before it is judged late')
check('waits=m-(int)(d/per);' in sb,'G3: -2 .. -4 wait for the m-th blank after the last shown')
check('hz==vs_hz' in icd and 'GetMonitorFrequency' in icd and 'vs_fail_t' in icd,'G4 / G5: a refresh change measured again; a failed measurement retried a second later')
check('vs_late-=vs_late>>3;' in icd,'G6: the wake-up lateness decays, capped at 3 ms')
check('vs_sleep_to(' in sb and 'timeBeginPeriod' in icd and 'Sleep(ms)' in icd,'A4: asleep (1 ms timer) until just before the blank, then the short wait')
check("('VXGL_VsyncStats',8)" in bp and 'uint32_t __stdcall VXGL_VsyncStats(' in icd,'A1: the counts exported for VXVSYNC (VXGL_VsyncStats)')
A5=['vxprobe.c','vx_gl_test.c','vx_flat_test.c','vx_pres_test.c','vx_glmem_test.c','vx_alt_test.c','vx_sten_test.c','vx_tex_test.c','vx_glcompat_test.c','vx_game_test.c','vx_fuse_test.c','vx_rev_test.c','vx_pb_test.c','vx_crack210.c']
miss=[f for f in A5 if 'wglGetProcAddress("wglSwapIntervalEXT")' not in S(f)]
check(not miss,'A5: every OpenGL timing tester asks for interval 0 %s'%(miss or ''))
# the decision itself (a model of vxgl_swap_blit: P the period, tb the grid's last blank, m = |n|, margin 1 ms): the result and the new grid
def decide(now,tb,P,m,margin,adaptive):
 d=now-tb
 if adaptive and now>=tb+m*P-margin:return 'now',tb+(d//P)*P
 return 'wait',None
P=16.667;r1=decide(tb=100,now=100+25,P=P,m=1,margin=1,adaptive=True);r2=decide(tb=100,now=100+10,P=P,m=1,margin=1,adaptive=True)
check(r1[0]=='now' and abs(r1[1]-(100+P))<1e-9 and r2[0]=='wait' and decide(tb=100,now=125,P=P,m=1,margin=1,adaptive=False)[0]=='wait','A1 / G1: 25 ms after a blank shows at once and the grid moves to the blank it crossed; early waits; interval 1 always waits')
# ---- the testers
check("('VXVSYNC.EXE','vx_vsync_test.c')" in bp and X('src/vx_vsync_test.c'),'VXVSYNC v1.0 built')
v=S('vx_vsync_test.c');check('WGL_EXT_swap_control_tear' in v and 'si(-5)' in v and 'ERROR_INVALID_DATA' in v and '{40,55,75}' in v and '{0,1,-1}' in v and 'GetScanLine' in v,'VXVSYNC: the API checks, 40 / 55 / 75 a second x intervals 0 / 1 / -1, the scan line')
x8=S('vx_dx8_test.c');check('static void t_ff4m(void)' in x8 and 't_ff4m();' in x8 and 'rs(128,1)' in x8 and 'z1[1150]>z0[1150]&&' in x8,'VXDX8 v2.48: four MODULATE stages against three and a pass (R10-188), WRAP3 (R10-196)')
gm=S('vx_glmem_test.c');check('dxt_upload(' in gm and '0x83F0' in gm and 'part(wnd,n,"D:' in gm,'VXGLMEM v1.3: part D, DXT1 with every level (R10-194)')
print('test_883: %d failure(s)'%fails)
sys.exit(1 if fails else 0)
