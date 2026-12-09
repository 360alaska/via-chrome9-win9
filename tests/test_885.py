#!/usr/bin/env python3
"""test_885.py (.885): CRITIQUE_884 (R10-198 - R10-224, U101 - U105, S91 - S109), T884's results (S85 and S87 hard-coded, S89 dumped,
R10-196's wide-form wrap finished), the owner's four DirectX 7 stages, and the 6c profile's items (S114 the template kept across calls,
S115 / S116 from PASSDOWN_884 P2 / P4).
  python3 tests/test_885.py     (exit 1 on a difference)"""
import ctypes as C,os,re,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here)
fails=0
_FOLDED=('version:','switches: the fifth word on at boot','VXREG v4.29: AB rows') # .886: the build number moved on; the fifth word holds .886's items too (test_886.py)
_F888=('R10-227: a forced hide',) # .888: changed on purpose (R10-251: the forced hide through hc_map_off; test_888.py)
_T887=re.compile(r'(switches|S(9[1-9]|1[01][0-9]|12[0-2])\b|S120-S122|S108|SPD885|VXREG v4\.(29|30|31))') # .888: T887's verdicts hard-coded (the fifth word gone; test_888.py)
_SUP896=['R10-196: the VxD writes'] # .896 (T893 on both VX855 units and the VX900: S123-S153 fixed on or deleted; the build, the word, VXREG and VXPAL8 moved on): test_896.py
_SUP900A_R17C=['R10-217: pending stored after the old front', 'R10-221: SURFACELOST, WASSTILLDRAWING, NOTEARING'] # .900A (CRITIQUE_R17C: R10-395 timed flips; R10-387 the NOTEARING wait (NTW_WAIT)): test_900a.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900A_R17C) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 if any(name.startswith(x) for x in _SUP896) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=896:
  print('gone  '+name+' (.896: see test_896.py)');return
 global fails
 if not ok and _T887.match(name):print('gone  '+name+' (.888: T887\'s verdicts hard-coded; see test_888.py)');return
 if not ok and name.startswith(_F888):print('gone  '+name+' (.888: see test_888.py)');return
 if not ok and name.startswith(_FOLDED):print('gone  '+name+' (.886: see test_886.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
def NC(t):return re.sub(r'/\*.*?\*/','',re.sub(r'//[^\n]*','',t),flags=re.S)
hal=S('vx_d3d_hal.c');core=S('vx_d3d_core.c');vxd=S('vx_native3d_vxd.c');hw=S('vx_native3d_hw.c');vm=S('vxd_main.c');sp=S('vx_spd880.h');reg=S('vx_reg_test.c')
d2=S('vx855_2d.c');d2h=S('vx855_2d.h');fl=S('vx855_flip.c');flh=S('vx855_flip.h');dd=S('vx_ddraw.c');x8=S('vx_d3d_dx8.inc');ctl=S('control.c');dib=S('dibcall.c')
icd=S('vxgl_icd.c','gl');bp=open(os.path.join(root,'build.py')).read()

check('DRV_VER_BUILD=885' in bp and all('10.885.0.0' in open(os.path.join(root,'driver',f),encoding='latin-1').read() for f in os.listdir(os.path.join(root,'driver')) if f.upper().endswith('.INF')),'version: build 885 in build.py and every INF')

# ---- T884: the fourth word gone (S85, S87 hard-coded; S89 dumped); the fifth word
check('spd883' not in NC(hal+core+vxd+hw+vm+icd+sp) and 'SPD3_' not in NC(hal+core+vxd+hw+vm+sp),'switches: .883\'s fourth word gone everywhere')
check('n=tok_hi;if(n>TOKENS)n=TOKENS;' in hal and 'LONG t=my_token_ids(pid,tid),' in hal,'S85 hard-coded: the token walk to the high-water mark, the IDs read once')
check(NC(vxd).count('if(vx_prof)vx3dn_bat_prof')>=1 and 'SPD3_S87' not in vxd,'S87 hard-coded: the per-packet sums only while profiling')
check('w[0]=0xFE000000UL;w[1]=13;' not in vxd and 'vx_stosd((void*)(ring_cpu+ring_wordp),0xCCC00004UL' not in vxd,'S89 dumped: the plain ring_put form only')
lib=C.CDLL(os.path.join(here,'core.so'))
def _u32(n):
 try:return C.c_uint32.in_dll(lib,n).value
 except ValueError:return None # .888: the fifth word gone
items=(93,95,97,98,99,100,101,104,105,109,114,115,116);want=0
for k in items:want|=1<<(k-91)
check(_u32('vx3dn_spd885')==want and _u32('vx_d3d_spd885')==want,'switches: the fifth word on at boot in the VxD and the core (%06X)'%want)
check(all('#define SPD5_S%d '%k in sp for k in items) and '0x4CF0003UL' in hal and '0x4CF0003UL' in icd and '(i&0xFFFFF00CUL)==0x4C00000UL' in vm and 'i>=0x4CF0000UL&&i<=0x4CF0003UL' in vm,'switches: BC 4C0nn0x one item, 4CF000x all; the HAL and the ICD read the word whole')
check(all('"S%d"'%k in reg for k in items) and '"SPD885"' in reg and '"SPD883"' not in reg and '"S85"' not in reg and 'VXREG v4.29 AB' in reg,'VXREG v4.29: AB rows SPD885 and S93-S116')

# ---- R10-196 finished: the wide form's wrap, slot D
nh=S('vx_native3d.h')
check('#define VX3DN_EXT_WRAPD 0x300000UL' in nh and 'VX3DN_EXT_WRAPD_SHIFT 20' in nh,'R10-196: slot D\'s wrap pair in ext.dither bits 20-21')
check('vx_d3d_wide_wrapd++' in core and 'b<<VX3DN_EXT_WRAPD_SHIFT' in core and 'xp.wdim[u]>2' in core,'R10-196: the core carries slots A-D\'s wrap (left out only for a slot wider than two)')
check(('for(k=0;k<4;k++){ /* .885 (R10-196): slot D at bits 14-15 */' in hw or 'for(k=0;k<4&&(w||!(vx3dn_spd888&SPD6_S150));k++){ /* .885 (R10-196): slot D at bits 14-15' in hw) and '(VX3DN_EXT_WRAPD>>VX3DN_EXT_WRAPD_SHIFT)' not in hw and 'if((p->ext.dither&VX3DN_EXT_WRAPD)&&p->pre.on!=VX3DN_PRE_WIDE) return VX3DN_BAD_HERE;' in hw,'R10-196: the VxD writes FE/0B for four slots; slot D only on a wide packet')
# the emitter's FE/0B for wrap bits: python model of the loop
def fe0b(w):
 v=0
 for k in range(4):ws=(w>>(2*k))&3;v|=(((ws&1)<<1)|((ws>>1)&1))<<(2+4*k)
 return v
check(fe0b(0b01)==0x8 and fe0b(0b10<<6)==0x4000 and fe0b(0xFF)==0xCCCC,'R10-196: FE/0B slot pairs at 2 + 4i (slot D at bits 14-15)')

# ---- DirectX 7: four stages
check('e.wMaxTextureBlendStages=4;e.wMaxSimultaneousTextures=4;e.dwFVFCaps=4;' in hal and 'k->MaxSimultaneousTextures=4' not in x8,'DirectX 7: four stages, textures, coordinate sets; the DirectX 8 override gone (one set of caps)')
check(('out[1086]=(vx_d3d_feat&VX_F_STAGES)?1:0;' in hal or 'out[1086]=1;' in hal) and 't_ff4w();' in S('vx_dx8_test.c') and 'CLXP3D v2.14' in S('clxp3d.c'),'DirectX 7: QueryPhases 1086 says four for both; VXDX8 t_ff4w; CLXP3D v2.14 prints the stages')

# ---- R10-206 .. R10-213
check('case VIDEOPARAMETERS' not in NC(ctl) and 'tvsetup' not in ctl and 'tvout.h' not in NC(ctl),'R10-206: VIDEOPARAMETERS gone (record, handler, QUERYESCSUPPORT)')
check(d2.count('vx3dn_rt_why=2;VX3DN_retire_inflight();')>=3,'R10-207: the stretch and transfer skips retire the 3D draw in flight')
check("(value&0xFFFFFFE0UL)==0xFFFFFD00UL" in d2 and '0xFFFFFD00UL+(DWORD)k' in S('vx2keep.c') and '0xFFFFFD00UL+k' in reg,'R10-208: the saved registers on 0xFFFFFD00 + k')
check('if(ioctl(VX_IOCTL_2D_CTRL,&v,4,o,16)){excl_pid=0;excl_tok=0;vx_dd_excl[2]++;}else vx_dd_excl_ref++;' in dd,'R10-209: the exclusive owner kept on a refused disable')
check('if(!rc){if(off<cq_n){off++;if(off<cq_n)cq[off].clear_depth=0;}again=0;continue;}' in core,'R10-210: the soft drop clears the next packet\'s delta')
check('{vx_d3d_dx8_tb[9]++;return 0xFFFFFFFFUL;}' in hal,'R10-211: a stale cube record answers "not samplable", no read through the kept pointer')
check('vx_cas(&tok_pid[k],TOK_CLAIM,0)==0' in hal and 'InterlockedExchange(&tok_pid[k],me);return 0;' in hal and 'o!=TOK_CLAIM' in hal,'R10-212: token slots claimed with a sentinel, the ID published last')
# the sentinel protocol, modelled: a reader looking for its pid never takes the claim; a claim in progress is not reclaimed
claim=-1;slots=[0]*4
def take(me):
 for k in range(4):
  if slots[k]==0:slots[k]=claim;tok=1000+k;slots[k]=me;return k
check(take(77)==0 and slots[0]==77 and claim not in slots,'R10-212: the model publishes the ID after the token')
check('vx_scan_enable' not in NC(fl+vm) and 'VXF_S_GATE' not in NC(flh+fl+dd+S('vx2auto.c')) and 'off%hda->pitch' not in NC(fl),'R10-213: the SCANLINE gate and the dead pitch test gone')
check('VX2D_XF_TEXT' not in NC(d2h) and 'VX2D_XF_MONO' not in NC(d2h+d2+dib) and 'xf_mono_run' not in d2 and 'vx2d_mono_min' not in NC(d2+vm),'R10-213c / U104: XF_TEXT and XF_MONO deleted on both sides')

# ---- R10-214 .. R10-224
check('static void p9_hung(uint32_t s)' in d2 and d2.count('p9_hung(')>=3,'R10-214: the probes reset a busy engine before putting registers back')
check('VF(0x45)' in d2 and 'VF(0x46)' in d2 and 'xf_mask_p16=0; /* .885' in d2 and 'request->done=0;' in d2,'R10-215: RT / ASYNC refused without DDRAW; the mask binding cleared; spans done 0')
check('fl_timed=1;' in fl and '(!fl_timed&&in_blank(p))' in fl and 'vx_flip_noblank_once' in fl,'R10-216: a flip without a usable blank protected by time')
check('{vx_flip_old_front=old; vx_flip_epoch++; fl_timed=0; fl_seq++; fl_pend=1;}' in fl and 'static volatile DWORD fl_seq;' in fl,'R10-217: pending stored after the old front; fl_seq volatile')
check(('if(VX2D_lost()||vx_flip_lost_once) {vx_flip_lost_once=0; if(res==VXF_OK) res=VXF_LOST;}' in fl or 'if(VX2D_lost()||(vx_flip_lost_once&&(inj&2)))' in fl),'R10-218: RESET answers LOST while the 2D engine is lost')
check('if(temp){CloseHandle(h);vx_dd_lock_later++;return;}' in dd and 'if(lock_wanted_l(pid)) lock_on(h);' in dd,'R10-219: the intent recorded under a temporary handle, applied to the own handle')
check('if(h==INVALID_HANDLE_VALUE){const DWORD r=access(0);' in dd,'R10-220: no handle is the temporary case')
check('DDERR_SURFACELOST;vx_dd_blt_ans[0]++' in dd and 'DDERR_WASSTILLDRAWING;vx_dd_blt_ans[1]++' in dd and 'flip_call(VXF_WAITVB,1,0,r)' in dd,'R10-221: SURFACELOST, WASSTILLDRAWING, NOTEARING')
check('modify [bx cx si di es]' in S('init.c') and 'parm [ax] modify [cx dx si di es]' in S('minidrv.h'),'R10-222: the VDD calls\' clobber lists')
sc=S('scrsw.c')
check('static BOOL SetSwPass( BYTE v )' in sc and 'if( !SetSwPass( 0 ) ) return( FALSE );' in sc,'R10-223: SetSwPass answers; the hook acts on it')
check('mouse_buf_lin' not in NC(S('init.c')+dib+S('minidrv.h')+S('pm16_calls.c')) and 'wVDDRegFails++' in S('modes.c') and 'prt_hex32( dword, 8, hexa )' in S('dbgprint.c'),'R10-224 a-c')
check('count-5' not in NC(hw) and 'int kw' not in NC(hw) and 'ev_take(&ev_n)' in vxd,'R10-224 d, f')

# ---- U101 - U105
check('pal_slot_pid[i]=GetCurrentProcessId()' in dd and 'vx_dd_pal_reclaimed++' in dd and "('VXDDPAL.EXE','vx_ddpal_test.c')" in bp,'U103: palette slots of ended owners taken back; VXDDPAL')
check('MINIDRIVER | VRAM;' in S('modes.c') and 'MINIDRIVER | VRAM | OFFSCREEN' not in S('modes.c'),'U105: OFFSCREEN dropped')

# ---- speed items: exactness on the host
def div3(x):return (x*0xAAAB)>>17 if x<65536 else x//3
check(all(div3(x)==x//3 for x in range(0,65536)),'S97 / S98: DIV3_869 exact below 65,536')
check(all((x>>1)==x//2 and (x>>2)==x//4 and div3(x>>1)==x//6 for x in range(0,200000)),'S98: per 2, 4, 6 by shifts and DIV3 (exact)')
def us(r):return any(((r>>i)&1)!=((r>>(i^2))&1) for i in range(8))
def up(r):return any(((r>>i)&1)!=((r>>(i^4))&1) for i in range(8))
check(all(us(r)==(((r^(r>>2))&0x33)!=0) and up(r)==(((r^(r>>4))&0x0F)!=0) for r in range(256)),'S101: the bit tests answer as the loops for every ROP3')
check('xk_take(c,xk_fvf_now)' in core and 'xk.id!=tc.id' in core and 'xk.epoch!=vx_d3d_rs_epoch' in core and 'TPL_BUMP()' in dd and 'vx_d3d_rs_epoch++' in x8,'S114: the template parked and taken back only with nothing changed (epoch from every surface callback and shader change)')
check('if(SPD5_ON(SPD5_S115)&&c->rt_ok' in hal and 'vx_d3d_sb_seen++' in core and 'vx_dd_flips_n++' in dd,'S115: rs_resync on a state block, a scene, a flip or a new context')
check('if(!SPD5_ON(SPD5_S116)||vx_d3d_ftprof) dx8_call_note' in x8,'S116: the DirectX 8 call counters only while a monitor reads')

# (.888: the S114 host run gone with S114: T887 a loss on both chips)

# ---- CRITIQUE_R14C_884
v2=S('vx855_2d.c');vm2=S('vxd_main.c')
check('(p->dwFlags&DDLOCK_DONOTWAIT)&&p->lpDDSurface&&(p->lpDDSurface->ddsCaps.dwCaps&DDSCAPS_VIDEOMEMORY)&&access(3)==VX2D_BUSY' in dd,'R10-225: a DONOTWAIT Lock asks without waiting first')
check('VX_D3D_format_bytes(f)*8UL==hal->pFBHDA32->bpp' in dd and dd.count('VX_GBL_ISCLIENTMEM) ')>=1,'R10-226: the scanout pitch only for a showable chain member; client memory keeps its pitch')
check('q.flags=VXO_FORCE' in dd and '(q->flags&VXO_FORCE)&&hc_map()' in v2,'R10-227: a forced hide before an overlay\'s memory is freed')
check('R10-228a' in dd and 'R10-228b' in dd and 'R10-228c' in dd and 'rc==DDHAL_DRIVER_HANDLED&&p->ddRVal==DD_OK' in dd,'R10-228 a-d')
check('if(pal_pid==me&&TOK_MINE(pal_tok)) pal_desktop();' in dd,'R10-229: the detach\'s palette put-back by token')
check('(r[VXF_S_STATUS]==1||r[VXF_S_STATUS]==2)' in dd,'R10-230: GetScanLine only with a line or a blank to read')
check('modes_n[i].lPitch=s.video_pitch;' in dd,'R10-231: the current mode\'s real pitch')
check('(t0[5]&0x1F)<=1' in core and 'if(!da&&(op==16||aop==16||aop==1))' in core,'R10-232: the two-stage bump composer\'s alpha checks')
check('pmo=op==17&&!last;' in core and 'if(pmo)premod=1;' in core,'R10-233: two PREMODULATE stages in a row')
check("if((ttf&256UL)||(ttf&7UL)>2UL){*err=VX_D3D_TOOMANYOPS;return -2;}" in core,'R10-234: the four-unit schedule refuses projected and wide sets')
check('out[96],no,rc,ra' in core and 'if(m->no>=24)' in core,'R10-235: the composer up to 24 instructions')
check('cs_enter();\n if(VESA_draw_needs_exclusion(r->src.offset' in vxd,'R10-236: the ring copy\'s cursor test under the engine lock')
check('if(!was)smp_gate=1;else smp_close_pending=smp_owner;' in vxd,'R10-237: a stop during the sampler\'s calibration carried out')
check(vm2.count('R10-238')>=2,'R10-238: gamma set and get serialised')
# the composer's PREMODULATE pair on the host: two premodulate stages give two extra multiplies
sys.exit(1 if fails else 0)
