#!/usr/bin/env python3
"""test_888.py (.888): CRITIQUE_R14D_886 (R10-243 - R10-269; S123-S125 in a sixth speed word) and CRITIQUE_887 (the word's room check,
S119's look after a wait, VXRTT's profile) and CRITIQUE_R15A_887 (R10-270 - R10-287; S126 - S128). Behaviour where the host runs it (the sixth word at boot, vs_q against the plain division), the
rest by source.  python3 tests/test_888.py     (exit 1 on a difference)"""
import re,ctypes as C,os,re,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
def _check0(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
_SUP893=['CRITIQUE_887 1: the sixth word', 'VXREG v4.32 or later: AB rows', 'S127: the fast paths', 'S130: Unlock takes no lock', "S131: the draw's cursor-exclusion", 'S132, S135 as live switches'] # .893: decided after T890 (VX855) or the word / VXREG / build moved on: checked by test_893.py from .893 on
_SUP896=['S124: the stall timers', 'S125: kalpha once a draw', 'S128: a palette range', 'VXPAL8 v1.3', 'S129: gone with S114', 'T887 wins and noise hard-coded on'] # .896 (T893 on both VX855 units and the VX900: S123-S153 fixed on or deleted; the build, the word, VXREG and VXPAL8 moved on): test_896.py
_SUP900A=['R10-284: the capture copies','R10-270: a ring-lost flip'] # (R10-270: R10-395 adds the timed-out blank end) # .900A (R17B: R10-384 reworked R10-378's ReEnable lines; S166 deleted the call capture): test_900a.py
_SUP900L=('R10-304:','R10-267: busy first','R10-244: timeBeginPeriod',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 if any(name.startswith(x) for x in _SUP900A) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 if any(name.startswith(x) for x in _SUP896) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=896:
  print('gone  '+name+' (.896: see test_896.py)');return
 if any(name.startswith(x) for x in _SUP893) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=893:
  print('gone  '+name+' (.893: see test_893.py)');return
 _check0(ok,name)
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
bp=open(os.path.join(root,'build.py')).read();sp=S('vx_spd880.h');vdd=S('vxd_vdd.c');d2=S('vx855_2d.c');ves=S('vxd_vesa.c');n3=S('vx_native3d_vxd.c');fl=S('vx855_flip.c')
core=S('vx_d3d_core.c');tnl=S('vx_d3d_tnl.inc');ps=S('vx_d3d_ps.inc');hal=S('vx_d3d_hal.c');hdr=S('vx_d3d_core.h');reg=S('vx_reg_test.c');rtt=S('vx_rtt_test.c');vm=S('vxd_main.c')
icd=S('vxgl_icd.c','gl');mesa=S('vxgl_mesa.c','gl');tex=S('vxgl_tex.c','gl');ssep=S('vxgl_ssepass.c','gl');fu=S('vxgl_fuse.c','gl')
_B=re.search(r'DRV_VER_BUILD=(\d+)',bp).group(1) # .889: the build's own number (test_889 checks it is .889)
check(int(_B)>=888 and "DRV_VER_BUILD=887" not in bp and all('10.%s.0.0'%_B in open(os.path.join(root,'driver',f),encoding='latin-1').read() for f in os.listdir(os.path.join(root,'driver')) if f.upper().endswith('.INF')) and '10.%s.0.0'%_B in S('vx85598.inf','src/res'),'version: build 888 or later in build.py, the INF source and every INF')
# ---- the sixth word
lib=C.CDLL(os.path.join(here,'core.so'))
check('#define SPD6_BIT(s) (1UL<<((s)-123))' in sp and 'SPD_FITS(123,123,s123) SPD_FITS(' in sp and 'SPD5_' not in sp.replace('SPD5_*','') and C.c_uint32.in_dll(lib,'vx_d3d_spd888').value&0x13B7==0x13B7 and C.c_uint32.in_dll(lib,'vx3dn_spd888').value&0x13B7==0x13B7 and C.c_uint32.in_dll(lib,'vx3dn_spd888').value==C.c_uint32.in_dll(lib,'vx_d3d_spd888').value,'CRITIQUE_887 1: the sixth word (S123-S125, S127, S128, S130, S131 on at boot; .888 T887: S126, S129 gone with S114, the fifth word gone in the core and the VxD), every item\'s bit checked to fit its word')
check('(i&0xFFFFF00CUL)==0x4D00000UL' in vm and 'i>=0x4DF0000UL&&i<=0x4DF0003UL' in vm and 'in5[1]=0x4DF0003UL' in hal and 'i5[1]=0x4DF0003UL' in icd,'CRITIQUE_887 1: BC 4D0nn0x / 4DF000x in the VxD; the HAL and the ICD read the word at each context made')
check(all('{"S%d",0x%XUL,1,'%(k,0x4D00000+((k-123)<<4)) in reg for k in (123,124,125,127,128,130,131,132,135)) and '"S126"' not in reg and '"S129"' not in reg and '"SPD885"' not in reg and '{"SPD888",0x4DF0000UL,1,' in reg and re.search(r'VXREG v4\.3[2-9] AB',reg),'VXREG v4.32 or later: AB rows SPD888 and S123-S131')
check('iga2_seen' not in fl and 'iga2_fresh' not in fl,'CRITIQUE_887 2 / S119: gone with S119 (T887 a loss on both chips)')
check('hal_phases(ph,32UL|0x80000000UL)' in rtt and 'hal_phases(ph,32UL|0x40000000UL)' in rtt,'CRITIQUE_887 3: VXRTT v1.6 turns the profile on for its run (S118) and off at the end')
# ---- R10-243 .. R10-255 (the VxD)
check('if(!hda || !hda->vram_size_virt) { VDD_NC; return; } /* .888' in vdd,'R10-243: GET_TOTAL_VRAM_SIZE with no hda answers not handled')
check('if(outp*lines>HQV_BUF) {ov_reason=14; return 1;}' in d2 and 'const uint32_t shv0=(bob&&!inter)?sh2*2UL:sh2' in d2,'R10-249: the HQV\'s output frame (a field doubled) checked against its buffer')
pre=d2[d2.index('if(hqv) { /* .888 (CRITIQUE_R14D_886 R10-249'):d2.index(' if(!ov_wait()) {ov_reason=10; return 1;}',d2.index('if(hqv) { /* .888 (CRITIQUE_R14D_886 R10-249'))]
check('(shv0*0x2000UL)/((dh2<<1)+1)>0x1FFFFUL' in pre and 'if(d==5) {ov_reason=8; return 1;}' in pre and 'if(d==5) {ov_reason=8; return 1;} /* shrinking by more than 32 */' not in d2,'R10-250: vertical past 32 refused; both ratio refusals before ov_wait and any register')
check('if(ov_hqv_on&&hc_map_off())' in d2 and 'ov_off_fired&&hc_map_off()' in d2 and ' if(!hc_map_off()) {ov_off_pending=1; ov_off_fired=0; return;}' in d2 and "case VXO_HIDE: if((q->flags&VXO_FORCE)&&hc_map_off())" in d2,'R10-251: the three hide paths past the native-loss fence (hc_map_off)')
check('static int ov_hqv_taken(void)' in d2 and 'if(ov_hqv_on&&!ov_hqv_taken()) {ov_reason=20; return 1;}' in d2 and 'if(!ov_hqv_taken()) {ov_reason=20; rc=3; break;}' in d2 and 'n<50000UL' not in d2 and d2.count('ov_reason==20')==3,'R10-252: the HQV flip test by time before UPDATE / MOVE\'s and FLIP\'s registers; busy (3) on a timeout')
check(" else if(vx2d_hwcur) hc_off_pending=1;" in d2 and ' const int m=vx2d_hwcur&&hc_map_off(); /* .888' in d2 and '  hc_lx=x0; hc_ly=y0;' in d2,'R10-253: invalidate keeps the off pending; hide maps first; move\'s gen test, writes and place in one interrupt-off section')
check('if((-x)&1) {xo=(uint32_t)(-x)+1UL; x=1;}' in d2 and 'if((-y)&1) {yo=(uint32_t)(-y)+1UL; y=1;}' in d2,'R10-254: an odd negative offset exact through the position 1')
check(' sizeb=q->pitch*(uint32_t)q->sh; /* .888' in d2,'R10-255: a packed source checked to its height')
# ---- R10-267, R10-268
sm=ves[ves.index('BOOL VESA_setmode(DWORD w'):]
check((sm.index('vx_setmode_busy = 1;') if 'vx_setmode_busy = 1;' in sm else sm.index('sm_busy(1);'))<sm.index('VX3DN_busy()') and 'cursor_hw_off(); /* .888 (R10-267a)' in sm and n3.count('if(VX_setmode_busy()){cs_leave();return VX3DN_BUSY;}')==2 and d2.count('VX_setmode_busy()')>=3,'R10-267: busy first, the cursor hidden before the BIOS call; the 3D submits and the 2D entries refuse while it is set')
hd=ves[ves.index('void VESA_HIRES_disable()'):]
hd=hd[:hd.index('\n}\n')]
check(hd.index('FBHDA_lock()')<hd.index('cursor_hide()')<hd.index('vga_mode = TRUE')<hd.index('FBHDA_release(TRUE)'),'R10-268: the lock held from the hide to vga_mode')
# ---- R10-244 .. R10-248, R10-269 (OpenGL)
check('vs_tbp=wm?(UINT (WINAPI*)(UINT))GetProcAddress(wm,"timeBeginPeriod"):0;' in icd and 'LoadLibraryA("WINMM.DLL");UINT' not in icd and 'if(vs_tbp)vs_tbp(1);' in icd,'R10-244: timeBeginPeriod resolved in dd_modules_once, called through the pointer')
check('fb->vs_tb+=vs_q(d+vs_margin,per)*per;' in icd,'R10-245: a late frame moves the grid past the blank it missed')
check(icd.count('if(vxgl_batch_ctx&&(vxgl_batch_ctx==c||vxgl_batch_ctx->fb==fb)){vx_d3d_gl_drop();vxgl_batch_ctx=0;}')==2,'R10-246: any context\'s open batch on the window dropped before its surfaces go')
check('vxgl_engine_lock();own(c,0);vxgl_engine_unlock(); /* .888' in mesa and 'c->magic=0;vxgl_engine_lock();own(c,0);vxgl_engine_unlock();' in mesa,'R10-247: own(c, 0) under the engine lock on both paths')
to=tex[tex.index('static vxgl_tex *tex_of('):tex.index('static void tex_free(')]
check(to.count('vxgl_engine_lock();')==1 and to.count('vxgl_engine_unlock();')==3 and 'if(t->DriverData){vxgl_engine_unlock();_mesa_free(x);return (vxgl_tex*)t->DriverData;}' in to,'R10-248: tex_of\'s handle table under the engine lock, every way out unlocked')
check('if(st->snapmode){const double tol=' in ssep,'R10-269: deferred lighting keeps a triangle the snap could turn round')
# ---- R10-256 .. R10-265 (the core)
ds=core[core.index('uint32_t vx_d3d_draw_status('):core.index('uint32_t vx_d3d_texture_status(')]
check('if(!sv||!sv->resolve)return VX_D3D_CONFLICTINGSTATE;' in ds and 'vx_d3d_compose' not in ds,'R10-256: draw_status\'s unreachable fallback deleted')
cl=core[core.index('static int compose_lerp('):];cl=cl[:cl.index('\n}\n')]
check('if(c->state.rs[29]){uint32_t *w=x->words;' in cl and 'c->state.rs[29]||cs>2' not in cl,'R10-257: a LERP stage under specular: the colour into the temporary, then + specular')
check('tn_tablev' in tnl and 'else if(tc_tn&&tn_tablev){fog_registers(&p.fog,c->state.rs);p.fog.r[0]=0x30;}' in core,'R10-259: table fog the registers cannot carry made per vertex by the T&L (the engine\'s vertex fog)')
check('if(count>8||n>=count)return 0;' in core,'R10-260: texcoord_offset refuses an FVF count above 8')
check('legacy_rs(c,&c->state,id,value,sv);' in core and 'const vx_d3d_services *sv); /* v10.428; .888' in hdr and 'rs_resync(c,p,&sv);' in hal,'R10-261: an adopted render state through the legacy translations')
check('for(k=b0+1;k<nl&&!place&&mf&&vx_d3d_mips;k++)' in core,'R10-262: with no mip filter the lower levels\' placement is not looked at')
check('set1=set;hset[1]=1;bt=1;vx_d3d_proj_copy++;' in core,'R10-263: unit 1 projected on unit 0\'s set gets its own slot (a copy)')
check('vx_d3d_wrap_proj++;' in core and 'if(tex&&(xp.layout||p.stages.s3)&&!xp.wide&&c->state.rs[8]==3)' in core,'R10-264: WRAPn under a projected set given its slot\'s wrap; cube, volume, 3D sets left out and counted')
check('treg[k]=14U+hi;hi++;vx_d3d_ps_hitmp++;' in ps,'R10-265 (temporaries): a t-register temporary past three units in r14 / r15')
# ---- S123 - S125
check('static __int64 vs_q(__int64 a,__int64 per)' in icd and 'vs_gen==vxgl_mode_gen)return vs_per;' in icd,'S123: the period kept with the mode generation; the 0 and 1 quotients first')
prog=r'''#include <stdio.h>
#include <stdlib.h>
typedef long long __int64;static unsigned vx_d3d_spd888=7;
#define SPD6_ON(b) ((vx_d3d_spd888&(b))!=0)
#define SPD6_S123 1UL
'''+icd[icd.index('static __int64 vs_q('):icd.index('\n',icd.index('static __int64 vs_q('))]+r'''
int main(void){long k,bad=0;srand(123);for(k=0;k<2000000;k++){__int64 per=1+rand()%200000,a=(__int64)(rand()%1000)*(rand()%5000)-(rand()%3?0:rand()%5000);if(vs_q(a,per)!=a/per)bad++;}
 {__int64 per=16667;for(k=-100000;k<100000;k++)if(vs_q(k,per)!=k/per)bad++;}printf("%ld\n",bad);return 0;}'''
with tempfile.TemporaryDirectory() as d:
 open(os.path.join(d,'t.c'),'w').write(prog);r=subprocess.run(['gcc','-O2','-o',os.path.join(d,'t'),os.path.join(d,'t.c')],capture_output=True,text=True)
 out=subprocess.run([os.path.join(d,'t')],capture_output=True,text=True).stdout.strip() if r.returncode==0 else 'build: '+r.stderr[:200]
check(out=='0','S123: vs_q gives the division\'s quotient on 2,200,000 cases, negatives included (got %s)'%out)
check('if(SPD6_ON(SPD6_S124)&&!st_want&&!log_on)r=DeviceIoControl(' in icd and 'st_want=1;' in icd,'S124: the stall timers only once a monitor asked or the log is on')
check('{GLuint *k=(GLuint*)st->kalpha.f;k[0]=k[1]=k[2]=k[3]=st->const_col[3];} /* .888 (S125a)' in ssep and 'if(!(keep==1&&SPD6_ON(SPD6_S125)))' in ssep and 'st->lfr_seen==cx->lfr_gen+1U&&st->lfr_mode==f->mode' in fu and 'f->shine=ctx->_ShineTable[0]->tab' in fu,'S125: kalpha once a draw; the cache hit\'s splats kept; the fused light copy kept while nothing changed (the shine table looked up every draw)')
# ---- CRITIQUE_R15A_887: R10-270 - R10-287
dc=S('dibcall.c');dt=S('dibthunk.asm');dd=S('vx_ddraw.c');md=S('modes.c');en=S('enable.c');ct=S('control.c');it=S('init.c');dp=S('dbgprint.c')
check('fl_timed=(fl_vb!=1); /* .888 (CRITIQUE_R15A_887 R10-270)' in fl,'R10-270: a ring-lost flip on a display with no usable blank is released by time')
check('if(VX3DN_ring_flip_lost()) {fl_ring_lost(); vx_unlock(); t0=Get_System_Time();}' in fl,'R10-271: the lost ring flip\'s 60 ms counted from the fall-back, not from the ring wait')
check('return fl_pend&&!vx_flip_ring_pend&&!fl_blank2&&!fl_timed;}' in fl,'R10-272: VX_flip_word_ok refuses a flip released by time')
check('if(res==VXF_TIMEOUT&&old!=off) {fl_apply_ms=Get_System_Time(); fl_line_ok=0; fl_timed=1; vx_flip_old_front=old;' in fl,'R10-273: a synced flip whose blank never came protects the old front by time')
check('(vx3dn_xr_cr_pause?idle_started():(sw==2?idle_from_start():idle_n(4)))' in d2,'R10-274: the span wait with the regulator paused waits for the start, not the idle signature')
check('static void note_lost(void) {m2d_state=3; lost_gen=vx_status.set_successes; fence();}' in d2,'R10-275: every lost path fences GDI')
check(d2.index('/* .888 (CRITIQUE_R15A_887 R10-276)')<d2.index('xf_mask_p16=0; /* .885 (CRITIQUE_884 R10-215b)')<d2.index('if(r->op==VX2D_XF_SPANS) request->done=0;')<d2.index('if(m2d_state==3&&!lost_recover(0)) {rc=VX2D_LOST; goto done;}',d2.index('/* .888 (CRITIQUE_R15A_887 R10-276)')),'R10-276: a request\'s per-request resets before its lost answer')
check('vx_lost(); vx_access_end(); vxgt_cnt[0]++; return 1;' in dc and '/* .888 (R10-277): lost gone' in dc,'R10-277: a polyline whose engine is lost mid-way ends (no CPU writes into video memory the engine may still use)')
check('hc_ready=0; hc_pos_ok=0; VX2D_hwcur_hide(); /* .888 (CRITIQUE_R15A_887 R10-278)' in d2,'R10-278: the cursor not ready before its hide')
check('if(ov_off_pending) {ov_odd=odd0; rc=3; break;}' in d2,'R10-279: FLIP\'s clipped busy answer restores the field parity')
check('if(rc){bq_on=0;bqp=&bq_store;cq_clear();} /* .888 (CRITIQUE_R15A_887 R10-280b)' in core and 'tnl_undo_to(*error);bq_on=0;bqp=&bq_store;cq_clear();return rc;}' in core,'R10-280: a failed quad / dp2 end drops its packet')
check('if( dwRegRet == VDD_DRIVER_REGISTER ) wVDDRegFails++;' in md,'R10-281: wVDDRegFails compared, not assigned')
check(all(x in en for x in ('dpELoWin.xcoord = 819;','dpELoWin.ycoord = 614;','dpEHiWin.xcoord = 8189;','dpEHiWin.ycoord = 6142;','dpTwpWin.xcoord = 11792;','dpTwpWin.ycoord = 8844;','dpTwpVpt.ycoord = -wScrY;','wScrX = wLastValidX;')) and 'DISPLAY_SIZE_EN' not in en,'R10-282 / 283a: the device sizes and ReEnable\'s restore on a failed Enable (.891: 283a\'s depth refusal gone, R10-322)')
check('LONG rc = 0; /* .888 (CRITIQUE_R15A_887 R10-283b)' in ct and 'rc = hda_linear ? 1 : 0; /* .888 (R10-283d)' in ct and ('if( !wDpi ) wDpi = 96;' in it or 'if( wDpi < 48 || wDpi > 480 ) wDpi = 96;' in it) and 'R10-283e' in dp and 'movzx eax,ax /* .888 (CRITIQUE_R15A_887 R10-283f)' in dc,'R10-283: control\'s answers, a dpi of 0, the log\'s NULL string, ln_col\'s upper half')
caps=re.findall(r'^DIBCAPN?\s+(\w+), (\d+)(?:, \w+)?, (\d+)$',dt,re.M)
check(dict((n,int(w)) for n,t,w in caps)=={'Pixel':8,'Strblt':15,'ScanLR':7,'FastBorder':14,'DibToDevice':16,'StretchDIBits':20} and 'mov\tcx, nw' in dt and dt.index('rep\tmovsw')<dt.index('inc\tword ptr _vx_rawcap_n'),'R10-284: the capture copies each call\'s own argument words (no read past SS) and publishes the count after the slot is filled')
check('sh_clear_me();return TRUE;}' in dd and 'if(why==DLL_PROCESS_DETACH) sh_proc_gone();' in dd and 'ioctl_short_tid' not in dd and 'sh_clear_me(); /* .888 (R10-285)' in dd and dd.count('sh_mark();')==2,'R10-285: the short-reply marks per thread, each cleared by its thread\'s next ioctl')
check('rc==VX2D_BUSY?DDERR_WASSTILLDRAWING:DD_OK; /* .888 (CRITIQUE_R15A_887 R10-286)' in dd,'R10-286: GetBltStatus answers busy for CANBLT too')
check('else {(void)access(2);p->ddRVal=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}}} /* .888 (CRITIQUE_R15A_887 R10-287)' in dd,'R10-287: a primary Lock whose bracket cannot be recorded is ended and refused')
# ---- S126 - S128
check('xk_park' not in core and 'xk_take' not in core and 'SPD6_S126' not in sp,'S126: gone with S114 (T887: S114 a loss on both chips)')
check(core.count('VF(')>=47 and 'if(SPD6_ON(SPD6_S127)){x[j]=VF(v[j]);y[j]=VF(v[j]+4);}else{x[j]=flt(wx);y[j]=flt(wy);}' in core and 'flt(u32(pa))' not in core and '(pc==p&&SPD6_ON(SPD6_S127))?u32(p+soff):cs_spec(p,pc,soff)' in core and 'if(SPD6_ON(SPD6_S127))gix_add16(ix,(const uint8_t*)gix_keep,3*nk,d);' in core and '{VXS_ADD16(d,s,n,g);}' in core,'S127: the fast paths\' floats as floats, the specular word direct, gl_ix_fan\'s add in SSE2')
pa=S('palette.c');pm=S('pm16_calls.c');ac=S('3d_accel.h')
check('fbhda_pal_range && FBHDA_palette_range( bStart, bCount, &lpPal[bStart] )' in pa and 'case OP_FBHDA_PALETTE_RANGE:' in vm and '(vx3dn_spd888 & SPD6_S128) ? 1 : 0;' in vm and 'mov [fbhda_pal_range], cl' in pm and '0x1118' in ac and '*q++ & 0x00FFFFFFUL' in ves,'S128: a palette range in one VxD call, switched live by the VxD\'s answer to a single colour')
import struct
ok=all(struct.unpack('<I',bytes((b,g,r,x)))[0]&0xFFFFFF==(r<<16|g<<8|b) for r,g,b,x in ((1,2,3,4),(255,0,128,255),(0,255,7,9)))
check(ok,'S128: an RGBQUAD read as a word & 0x00FFFFFF is the DRV\'s red << 16 | green << 8 | blue')
pl=S('vx_pal8_test.c')
check('VXPAL8 v1.3' in pl and ('in[1]=0x4D00050UL|' in pl or '#define s128(v) spd(0x4D00050UL,(v))' in pl) and '{0,1,1,0}' in pl and 's128(was);' in pl,'VXPAL8 v1.3: S128 checked pixel by pixel off and on, and timed A-B-B-A')
# ---- CRITIQUE_R15B_888: R10-288 - R10-293, S129 - S131
ini=S('init.c');hal=S('vx_d3d_hal.c');d8=S('vx_d3d_dx8.inc');psi=S('vx_d3d_ps.inc')
check('"xor    di,di"          \\\n    "mov    es,di"          \\\n    "int    2Fh"            \\\n    parm [ax] [bx] value [es di] modify [es di];' in ini,'R10-288: INT 2Fh 1684h with ES:DI cleared first (no VxD answering reads as 0)')
ids=[int(x) for x in re.search(r'rs_sync_ids\[\]=\{([^}]*)\}',hal).group(1).split(',')]
m=[0]*6
for i in ids:m[i//32]|=1<<(i%32)
mk=re.search(r'rs_sync_mask\[6\]=\{([^}]*)\}',core).group(1)
check([int(x.strip().rstrip('UL'),16) for x in mk.split(',')]==m and max(ids)<192,'R10-289: the core\'s watched-state mask is rs_sync_ids exactly')
check('if(lrd!=vx_d3d_rs_dp2){lrd=vx_d3d_rs_dp2;lim=rs_ck_lim;' in hal and 'vx_d3d_rs_set_n' not in hal+core and 'uint32_t vx_d3d_rs_set[6];' in core,'R10-289: the watched states the calls set are looked at in S115\'s skip (no full pass for them)')
check('if(vx_d3d_vs_on&&!no_tnl){k->VertexShaderVersion=0xFFFE0101UL;' in d8 or 'if(vx_d3d_vs_on&&!no_tnl&&tnl_offer_sys()){k->VertexShaderVersion=0xFFFE0101UL;' in d8,'R10-290: no vs.1.1 on a device without the driver\'s T&L')
check(hal.count('{fb_srt=0;return 0;}')==0 and 'dx8_live=0;fb_srt=0; /* .888 (CRITIQUE_R15B_888 R10-291, CRITIQUE_888B R10-297)' in hal and hal.count('fb_srt=0')==3,'R10-291: every failed SETRENDERTARGET exit clears the resolve fallback (and the DrawPrimitives2\'s end, as before)')
sys.path.insert(0,here);import test_core as T
class _B(T.Contract):
 def runTest(self):pass
_t=_B();_t.setUp()
PSV=0xFFFF0101;PSE=0xFFFF
def PD(ty,n,m=0xF):return 0x80000000|(ty<<28)|(m<<16)|n
def PS_(ty,n,sw=0xE4,md=0):return 0x80000000|(ty<<28)|(sw<<16)|(md<<24)|n
def comp(tk):
 _t.setUp();ps=_t.context.ps;a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(ps))
 return rr,C.string_at(C.addressof(ps),C.sizeof(ps))
for smd,amd,nm in ((4,5,'sub r0, v0, c0_bx2 = add r0, v0, -c0_bx2 (1 - 2c read plain)'),(5,4,'sub r0, v0, -c0_bx2 = add r0, v0, c0_bx2 (2c - 1 read plain)')):
 r1,b1=comp([PSV,3,PD(0,0),PS_(1,0),PS_(2,0,md=smd),PSE]);r2,b2=comp([PSV,2,PD(0,0),PS_(1,0),PS_(2,0,md=amd),PSE])
 check(r1==1 and r2==1 and b1==b2,'R10-292: %s, the same words and constant slots (no negated negative constant)'%nm)
r1,b1=comp([PSV,3,PD(0,0),PS_(1,0),PS_(2,0),PSE]);r2,b2=comp([PSV,2,PD(0,0),PS_(1,0),PS_(2,0,md=1),PSE])
check(r1==1 and r2==1 and b1==b2,'R10-292: sub with a plain constant unchanged (as add r0, v0, -c0)')
r1,_=comp([PSV,1,PD(0,0,8),PS_(1,0),0x40000000|80,PD(0,0,7),PS_(0,0),PS_(1,0),PS_(1,1),PSE])
r2,_=comp([PSV,1,PD(0,1,8),PS_(1,0),0x40000000|80,PD(0,0,7),PS_(0,0),PS_(1,0),PS_(1,1),PSE])
check(r1!=1 and r2==1,'R10-293: +cnd co-issued after a write of r0.a is refused (cnd reads r0.a whatever its swizzle); after a write of r1.a it compiles (%d %d)'%(r1,r2))
dd=S('vx_ddraw.c');ves=S('vxd_vesa.c')
check(dd.count('TPL_BUMP();')>=4 and 'SPD6_S129' not in dd+sp,'S129: gone with S114 (the epoch bumps as before S129: S115 reads it)')
check('if(SPD6_ON(SPD6_S130)&&!pa_live)return 0;' in dd and dd.count('pa_live++')==1 and dd.count('pa_live--')==2,'S130: Unlock takes no lock while no access record is open (the count kept under the lock)')
check("if((vx3dn_spd888 & SPD6_S131) && !cur_drawn && (cur_hw || !wram->regs.s.cursor_visible)) return 0;" in ves,'S131: the draw\'s cursor-exclusion look without the lock when no software cursor can be drawn')
check(' if(i<=2)ops|=0x8;' in d8 and "('VXRTFMT.EXE','vx_rtfmt_test.c')" in open(os.path.join(root,'build.py')).read(),'R10-294: A8R8G8B8, X8R8G8B8 and R5G6B5 offer OFFSCREEN_RENDERTARGET (VXRTFMT v1.0 checks them under both desktop depths)')
ft=S('vx_flipf_test.c');dp=S('vx_ddpal_test.c')
check('VXFLIPF v1.4' in ft and 'n1=o[3]; /* v1.4' in ft and 'VXDDPAL v1.1' in dp and 'd8=c[0]==0x12&&c[1]==0x34&&c[2]==0x56' in dp,'T887 tester faults: VXFLIPF reads the time-protected count as it is; VXDDPAL takes the 8-bit DAC')
gi=open(os.path.join(root,'gl','vxgl_icd.c'),encoding='latin-1').read();bp=open(os.path.join(root,'build.py')).read()
check(' if(vx_vsyncoff) p->dwFlags=(p->dwFlags&~0x0F000000UL)|DDFLIP_NOVSYNC;' in dd and dd.index(' if(vx_vsyncoff) p->dwFlags=')<dd.index('if((p->dwFlags&0x20UL)&&hal_flip_pend){DWORD q[VXF_REPLY_DWORDS];') and dd.index('DWORD vx_pres_seen[4];')>dd.index('static DWORD vx_vsyncoff;')
      and 'in[1]=0x4E10000UL;' in dd and '!vx_vsyncoff&&(fx&DDBLTFX_NOTEARING)' in dd,'R10-295: VSYNCOFF makes every display flip a one-frame NOVSYNC one before the busy test, and a presentation copy does not wait for the blank')
check('n=vxgl_vsyncoff?0:fb->swap_interval_set?' in gi and 'i5[1]=0x4E10000UL;' in gi and 'RegReadConf(HKEY_LOCAL_MACHINE, reg_path, "VSYNCOFF", &v);' in vm and 'cb_n.WaitForVerticalBlank=VXWaitVB;' in dd,'R10-295: OpenGL swaps never wait with VSYNCOFF; the VxD reads the registry at each ask (override 4E10002-4E10004); WaitForVerticalBlank untouched')
check('"GLCOMPAT","VSYNCOFF",0}' in reg and "('VXVSOFF.EXE','vx_vsoff_test.c')" in bp and "'VXALT.EXE','VXVSOFF.EXE'" in bp,'R10-295: VXREG keeps GLCOMPAT and VSYNCOFF (CLEAN deleted GLCOMPAT); VXVSOFF v1.0 built with OpenGL')
# ---- CRITIQUE_888B: R10-296 - R10-298
check('if(c->core.state.rs[id]==vx_d3d_rs_norm(id,v)){if(v!=c->rt_prev[id])c->rt_keep[id>>5]|=1UL<<(id&31);}\n else if((c->rt_keep[id>>5]>>(id&31)&1)||v!=c->rt_prev[id]){' in hal and '||c->core.recording){rs_set_clear();return;}' in hal and 'if(IsBadReadPtr(r,64*4)){rs_set_clear();return;}' in hal and 'if(c->rt_ok&&(vx_d3d_rs_set[id>>5]>>(id&31)&1)){rs_take(c,id,v,sv);continue;}' in hal
      and 'if(id<lim&&(vx_d3d_rs_set[id>>5]>>(id&31)&1))rs_take(c,id,r[id],sv);}rs_set_clear();}' in hal and ' rs_set_clear();c->rt_ok=1;' in hal
      and '&1)&&!c->recording){vx_d3d_rs_dp2++;vx_d3d_rs_set[u32(p+j*8)>>5]|=1UL<<(u32(p+j*8)&31);}' in core,'R10-296: a watched state the calls set is adopted whenever the runtime\'s array differs, once the runtime has been seen keeping that state (no rt_prev test), in the S115 branch and the full pass; none counted while a block is recorded or for a call not looked at (verification/d3d_callbacks.py runs both runtimes)')
# R10-298 on the host: the short-reply table from the source, filled by a process that is then killed, marked from a new one
src=open(os.path.join(root,'src','vx_ddraw.c'),encoding='latin-1').read()
a=src.index('static volatile LONG sh_tid[16]');b=src.index('\n',src.index('static void sh_proc_gone(void)'))
c2=src.index('int VX_DD_short(void)');d=src.index('\n',c2)
prog=r"""#include <stdio.h>
typedef long LONG;typedef unsigned long DWORD;
static DWORD cur_pid=100,cur_tid=1,dead_pid=0;
static DWORD GetCurrentThreadId(void){return cur_tid;}static DWORD GetCurrentProcessId(void){return cur_pid;}
static LONG VX_D3D_proc_token(void){return (LONG)cur_pid*7;}
static long vx_cas(volatile LONG *p,long nv,long old){long o=*p;if(o==old)*p=nv;return o;}
static LONG InterlockedIncrement(LONG *p){return ++*p;}static LONG InterlockedDecrement(LONG *p){return --*p;}
static LONG InterlockedExchange(LONG *p,LONG v){LONG o=*p;*p=v;return o;} /* .900A (R10-389): the slot published whole */
static int pid_dead_t(DWORD pid,LONG tok){(void)tok;return pid==dead_pid;}
"""+src[a:b]+"\n"+src[c2:d]+r"""
int main(void){int k,ok=1;
 for(k=0;k<16;k++){cur_tid=1+k;sh_mark();}
 if(sh_n!=16)ok=0;
 cur_pid=200;cur_tid=50;sh_mark();if(VX_DD_short()||sh_n!=16)ok=0;   /* 100 alive: its entries kept, no room */
 dead_pid=100;sh_mark();if(sh_n!=1||!VX_DD_short()||sh_n!=0)ok=0;      /* 100 killed (no detach): its entries given back, 200 marked */
 printf("%d\n",ok);return 0;}
"""
import tempfile
with tempfile.TemporaryDirectory() as d2:
 open(os.path.join(d2,'t.c'),'w').write(prog);r=subprocess.run(['gcc','-O1','-o',os.path.join(d2,'t'),os.path.join(d2,'t.c')],capture_output=True,text=True)
 out=subprocess.run([os.path.join(d2,'t')],capture_output=True,text=True).stdout.strip() if not r.returncode else 'build: '+r.stderr[:300]
check(out=='1','R10-298: a full short-reply table of a process killed without its detach gives its entries back to the next mark (host, the source\'s code; got %s)'%out)
# ---- HANDOFF_888C: T887's verdicts (part 1), CRITIQUE_886 (part 2), CRITIQUE_R15C_888 (part 3)
gl=lambda n:open(os.path.join(root,'gl',n),encoding='latin-1').read()
sse=gl('vxgl_ssepass.c');tris=gl('vxgl_tris.c');fu=gl('vxgl_fuse.c');ssec=gl('vxgl_sse.c');fp=gl('vxgl_fp.c');tx=gl('vxgl_tex.c');dxt=gl('vxgl_dxtn.h');glh=gl('vxgl.h');msa=gl('vxgl_mesa.c')
srcs=''.join(open(os.path.join(root,'src',n),encoding='latin-1').read() for n in os.listdir(os.path.join(root,'src')) if n.endswith(('.c','.h','.inc')))
check('SPD5_ON' not in srcs+sse+tris+fu and 'vx3dn_spd885' not in srcs.replace('(vx3dn_spd885) gone','') and 'vx_d3d_spd885' not in srcs+gl('vxgl_icd.c'),'T887: the fifth word gone everywhere (its items hard-coded)')
check('memset(&m,0,sizeof(m)); /* (.886\'s S112' in core and '#define TC_ZB_NZ() (tc.zb!=0)' in core and 'bad=vx_ix_bad(w,we,K);' in S('vx_native3d_hw.c') and 'vxs_conv2' not in S('vx_d3d_span.inc') and 'TNK_S107' not in S('vx_d3d_tnl_soa.inc')
      and 'tnq_ixmap(ix,q,3*m,tn_need,slo);}' in tnl and 'VXF_FL_BUSYTEST' not in S('vx855_flip.h') and 'rop_uses_s(uint32_t rop) {int i; for(i=0;' in S('vx855_2d.c'),'T887 losses dumped: S100, S101, S106, S107, S109, S111, S112, S114 (with S126, S129), S117, S119, S120')
check('tnq_cull3(tnkp); /* .886 (S108; T887 a win' in tnl and '#define TN_PACKV(d_,r_,rs_,nd_,nv_,fo_,sl_,b0_,li_) tnq_packv3(' in tnl and 'else cntv=tnq_packs3(' in tnl and 'if(c->rt_ok&&lc==c' in hal and 'SPD5' not in S('vx_d3d_dx8.inc'),'T887 wins and noise hard-coded on: S108, S115, S116, S121, S122 (and the rest of the noise items)')
check('sp_box boxk;' in sse and 'static int box_test_k(sp_box *bx_,' in sse and 'static struct {GLuint key[16]' not in sse,'R10-240: S92\'s box terms with the context\'s pass, no file static')
check('volatile DWORD vxgl_mx_owner;' in tris and 'if(!held&&vxgl_mx_owner==me)vxgl_mx_owner=0;' in tris and 'vxgl_mx_held_me()' in sse and 'vxgl_mx_held_me()' in ssec and 'f->mxheld=vxgl_mx_held_me();' in fu,'R10-241: MXCSR held per thread (the owner\'s thread ID, given back only by itself)')
check('got=call(VX_IOCTL_3DN_TEXDBG,in,8,o,32); /* .851 (37f)' in hal,'R10-299: the DirectX 8 DDI and pixel shaders read with the driver\'s T&L off too')
check('if(ctx->RenderMode!=GL_RENDER)return SP_FALLBACK;\n if(c->new_state)vxgl_translate_state(c);' in sse and 'if(c->tex_units>2&&c->tex_xf[2].on)why|=SP_TEXSTATE;' in sse,'R10-300 / R10-301: the SSE pass outside GL_RENDER refused, the state translated first; the third unit\'s texture transform checked')
check(' v4 kb[13];v4 *k=' in sse and 'static v4 kb[13]' not in sse and 'GLuint *vxgl_ssepass_snapstore(vxgl_ctx *c,' in sse and 'GLuint *snapst_buf;GLuint snapst_cap;' in glh and 'if(c->snapst_buf){_mesa_align_free(c->snapst_buf);' in msa,'R10-302: snapstore\'s scratch on the stack, its buffer the context\'s')
check('if(rb==255U){volatile float pv=a*1.0F+b;if(pv<0.0F){c->fp_kil=2;c->fp_kilref=0;goto kil_done;}}' in fp,'R10-303: KIL killing byte 255 too is the NEVER form')
import math
def k_old(x):return 0 if x<=0.5 else int(x+0.5)
def k_new(x):return 0 if x<=0.5 else math.ceil(x-0.5)
check(tx.count('(GLint)ceil((double)')==2 and k_new(1.5)==1 and k_new(2.5)==2 and k_new(1.51)==2 and k_new(1.0)==1 and k_old(1.5)==2,'R10-304: a half MIN_LOD / MAX_LOD rounds down (k - 0.5 < lambda <= k + 0.5)')
check(tnl.count('if(!(s->base4[3]<=1.0f))s->base4[3]=1.0f;')==2 and 'if(!(a4[3]<=1.0f))a4[3]=1.0f;' not in S('vx_d3d_tnl_soa.inc'),'R10-305: the material alpha held at its set-up, for every kernel')
rec=S('vx_d3d_rec.inc')
check('#define VXR_VERSION 2' in rec and 'tnl_park_out(t,(tnl_park_rec*)' in tnl and 'for(k=0;k<np;k++)tnl_park_put(t,pr[k].idx,&pr[k].l);' in tnl and 'u32(file+4)!=1&&u32(file+4)!=2' in open(os.path.join(here,'vx_replay.c')).read(),'R10-306b: a recording carries the context\'s parked lights (VXR version 2)')
x8s=S('vx_d3d_dx8.inc')
check('if(k&&r->x->s0um){static const uint8_t zero_el[DX8_STRIDE_MAX+64];' in x8s,'R10-307: with user memory bound only stream 0 is resolved; the others read as zeros')
check('else if(SPD6_ON(SPD6_S132)&&(op==35||op==44)){}' in tnl and sse.count('(s135&&LANE_U(st->sh[0],v)==0x437F0000UL)')==2 and 'const int s135=SPD6_ON(SPD6_S135);' in sse,'S132, S135 as live switches')
check(all(((x*15+128)*257)>>16==(x*15+127)//255 for x in range(256)) and '((px[k*2][3]*15+128)*257)>>16' in dxt,'S137: the DXT3 alpha nibble without a divide, the same for all 256 values')
check('{"SPDEND",0x4DF0000UL,1,' in reg and '0x4CF' not in reg,'SPDEND is the sixth word again at the end (the fifth word is gone)')
check('VXTNLOFF v1.0' in S('vx_tnloff_test.c') and '((vx_d3d_tnl&1&~vx_tnl_test_off)<<21)' in S('vx855_2d.c') and 'i==0x4E20000UL||i==0x4E20002UL||i==0x4E20004UL' in vm,'VXTNLOFF v1.0: the VxD\'s T&L override (BC 4E20002 / 4E20004) for R10-299\'s tester')
check('VXGLFB v1.0' in S('vx_glfb_test.c') and "('VXGLFB.EXE','vx_glfb_test.c')" in open(os.path.join(root,'build.py')).read(),'VXGLFB v1.0: a lit display list in GL_FEEDBACK (R10-300)')
print('test_888: %d failure(s)'%fails);sys.exit(1 if fails else 0)
