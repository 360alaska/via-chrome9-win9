#!/usr/bin/env python3
"""test_900l.py (.900L): R18_900K's fixes (sections 1 and 2, below the T900J part); S234 (the owner's .900HB patch, PATCH_S234_900H.diff) ported onto .900K; test_900ha.py checks S234 itself.
The port: S234 on the sixth word's bit 7 (.900HA's bit 0 is S232's here; S208's freed bit); VXCKFR v1.1 and VXREG v4.53 on its codes;
ckey_c0 carries .900K's alpha-seen flag (R10-452) and S234's copy flag together; the Unlock hook keeps .900K's Lock count (R10-450).
python3 tests/test_900l.py     (exit 1 on a difference)"""
import re,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900M=('version: build 900, letter L','S234 on bit 7 and S235','VXCKFR v1.1: S234','VXREG v4.54','S210, S211, S212, S213 hard-coded in the VxD','VXREG v4.54 / v4.55','M03 B1 (S235)','P02 B10: the DDC clock','S236 - S244, S246, S247','S237:','S238:','S239:','S240:','S241: the read registers','S242:','S243:','S244:','S247:','S246: translate','S243, S244 (compiled)','VXLOWRES v2.0 step h','VXVSAB','make_quick: VXCKFR, VXVSAB',) # .900M (T900L's verdicts): checks of switches and text .900M removed
def check(ok,name):
 if any(str(name).startswith(x) for x in _SUP900M) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=13:
  print('gone  '+str(name)[:100]+' (.900M: T900L decided it; see test_900m.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
bp=R('build.py');co=R('src','vx_d3d_core.c');dd=R('src','vx_ddraw.c');sp=R('src','vx_spd880.h');fr=R('src','vx_ckfr_test.c');rg=R('src','vx_reg_test.c')
check(bp.count("'-DDRV_VER_LETTER=12','-DDRV_VER_SUB=0'")==bp.count("'-DDRV_VER_BUILD=900'")>=8 and "('VXCKFR.EXE','vx_ckfr_test.c')" in bp,'version: build 900, letter L (12); VXCKFR built')
check('#define SPD6_CKA 0x80UL' in sp and '#define SPD6_PIN 0x100UL' in sp and '#define SPD6_ALL (SPD6_CKA|SPD6_PIN|' in sp and not re.search(r'#define SPD6_S2\d\d',sp),'S234 on bit 7 and S235 on bit 8, the live items (T900J\'s items hard-coded)')
check(fr.count('0x4D00071UL')==2 and fr.count('0x4D00070UL')==1 and '0x4D00001UL' not in fr and 'VXCKFR v1.1 (driver .900L' in fr,'VXCKFR v1.1: S234\'s codes (bit 7); S232\'s bit 0 left alone')
check('{"S234",0x4D00070UL,1,' in rg and 'VXREG v4.54 (driver .900L)' in rg.split('\n',1)[0] and 'VXREG v4.53 (driver .900L)' in rg.split('\n',1)[0],'VXREG v4.54 (v4.53\'s AB S234 kept)')
check('static int ckey_c0(vx_d3d_xp *x,uint32_t fmt,uint32_t key,int aused,int cka) {' in co and 'if(which<0||(aused&&(f0[3]&0x6000UL)))return 0;' in co and 'if(cka)cka_patch(w,w+16);' in co
      and '(ckey_c0(&xp,ts.format,key,c->state.rs[27]||c->state.rs[15],ck_alpha)||ckey_nospec(c,&xp,ts.format,key,ck_alpha))' in co
      and 'ckey_c0(&nx,fmt,key,c->state.rs[27]||c->state.rs[15],cka)' in co,'ckey_c0: .900K\'s R10-452 flag and S234\'s copy flag at both callers')
check('if(p)VX_D3D_cka_touch(p->lpDDSurface); /* .900HA (S234) */' in dd and 'if(lr_lock_open>0)lr_lock_open--;' in dd and 'if(p)VX_D3D_cka_gone(p->lpDDSurface);r=VXDestroySurface_o(p);' in dd,'the HAL\'s Unlock: S234\'s touch and .900K\'s Lock count both; DestroySurface marks a copy gone')
# T900J's verdicts (the owner, 2026-12-08: "code those into the source"): wins and noise hard-coded on, S234 the only live item
dib=R('src','dibcall.c');en=R('src','enable.c');vx=R('src','vx_native3d_vxd.c');rec=R('src','vx_d3d_rec.inc');soa=R('src','vx_d3d_tnl_soa.inc');asm=R('src','vx_tnl_sse.asm')
fu=R('gl','vxgl_fuse.c');ssp=R('gl','vxgl_ssepass.c');ga=R('src','vx_gdiab_test.c');lr=R('src','vx_lowres_test.c');ta=R('tools','tnl_asm.py')
check('test word ptr [vx_dib_mask],0800h' not in dib and 'test word ptr [vx_dib_mask],1000h' not in dib and 'VXL_S225' not in dib and 'VXL_S226' not in dib
      and re.search(r'#define VXL_ALL\s+0x000FFUL',dib) and '{extern DWORD vx_dib_mask; vx_dib_mask = 0x000FFUL;}' in en,'S225, S226 hard-coded: no mask test in PHFILL or vk_expand; VXL_ALL 0x000FF')
check('static lr_state lr_c;static DWORD lr_ckey[5];static int lr_c_ok;' in dd and 'lr_s217' not in dd and 'lr_calls' not in dd and 'if(lr_c_ok&&!memcmp(key,lr_ckey,sizeof(key))){*L=lr_c;return 1;}' in dd,'S217 hard-coded: the scaled state kept a mode, no switch read')
check(set(re.findall(r'SPD6_\w+',vx))=={'SPD6_PIN','SPD6_VAK','SPD6_XRT'} and vx.count('vx3dn_spd888')==4 and 'const int lazy' not in vx and 'int q,r=0,tset=0;' in vx and '  if(!tset){if((n&15)==15)' in vx and 'else for(k=0;k<7;k++)pf_range(' not in vx
      and 'if(fx_rest3_n>=0){ /* .900J (FINDINGS_SINCE_900B S212); .900L hard-coded' in vx and vx.count('{const int w=!(unlock&1);if(w)sw(0x10,')==4,'S210, S211, S212, S213 hard-coded in the VxD (no switch read left there)')
check(' if(vxr_state!=1&&vxr_state!=2&&!vxr_cancel)return; /* .900I (CRITIQUE_R18B S232); .900L hard-coded' in rec and 'else if(!vxr_state&&!vxr_cancel)return;' not in rec
      and 'SPD6_S233' not in co and '(g8<<2)+((g8+(g8==255))>>6)' in co,'S232, S233 hard-coded in the HAL')
check('tnk_cv2_b(tnkp,tn_lbase); /* .900J (S209); .900L hard-coded' in soa and '_tnk_cv_b' not in asm and 'public _tnk_cv2_b' in asm and "('_tnk_cv_b','tnk_cv'" not in ta,'S209 hard-coded: the one-pass kernel only on the board (tnk_cv\'s C kept as test_tnl_asm\'s reference)')
check('SPD6' not in fu and 'SPD6' not in ssp and 'sp_fog_d(ctx->Fog.Start,ctx->Fog.End); /* .900L' in ssp and 'kpc!=pc' in fu,'S224 hard-coded in both GL paths, keyed on the x87 precision')
check(len(re.findall(r'   \{"S2\d\d",0x',rg))==13 and '{"S234",0x4D00070UL,1,' in rg and '{"S235",0x4D00080UL,1,' in rg,'VXREG v4.54 / v4.55: S234, S235 and the section 8 items the AB rows')
check('VXGDIAB v1.3 (driver .900L)' in ga and 'static int sw(' not in ga and 'round_ms' not in ga and '"drv",a,w+8,h+8' in ga,'VXGDIAB v1.3: the hard-coded line fills and enlargements against DIBENG (no switch, no timing)')
check('VXLOWRES v1.9 (driver .900L)' in lr and 'static int s217(' not in lr and 'h. 1,000 small primary Locks' not in lr,'VXLOWRES v1.9: step h gone with S217\'s switch')

# ---- R18_900K_VERIFIED_FINDINGS (the owner: "more potential issues to work through"): section 1 and section 2 (VALID-LOW), by source
import subprocess,tempfile
hw=R('src','vx_native3d_hw.c');dx8=R('src','vx_d3d_dx8.inc');tnl=R('src','vx_d3d_tnl.inc');hal=R('src','vx_d3d_hal.c');vm=R('src','vxd_main.c')
ves=R('src','vxd_vesa.c');gtf=R('src','vxd_gtf.c');cac=R('src','vx_cache.c');lib=R('src','vxd_lib.c');vdd=R('src','vxd_vdd.c');flp=R('src','vx855_flip.c');smh=R('src','vx_smp.h')
icd=R('gl','vxgl_icd.c');gtr=R('gl','vxgl_tris.c');gtx=R('gl','vxgl_tex.c');gfp=R('gl','vxgl_fp.c');gms=R('gl','vxgl_mesa.c');gba=R('gl','vxgl_batch.c');gex=R('gl','vxgl_extyear.h');glh=R('gl','vxgl.h')
vs=R('src','vx_d3d_vs.inc');fbh=R('src','vxd_fbhda.c')
sm=R('src','vxd_vesa.c');d2=R('src','vx855_2d.c')
check(sm.index('sm_busy(1);')<sm.index('VX3DN_busy()') and 'cursor_hw_off(); /* .888 (R10-267a)' in sm and vx.count('if(VX_setmode_busy()){cs_leave();return VX3DN_BUSY;}')>=3 and d2.count('VX_setmode_busy()')>=3,'R10-267 (test_888, .900L): busy first; the 3D submits, the query step, the probes and the ring refuse while a mode set runs')
check('vs_tbp=wm?(UINT (WINAPI*)(UINT))GetProcAddress(wm,"timeBeginPeriod"):0;' in icd and 'if(vs_tbp&&vs_tbp(1)==0)vs_tbp_on=1;' in icd,'R10-244 (test_888, .900L): timeBeginPeriod through the pointer, its success noted for the FreeLibrary\'s timeEndPeriod')
# section 1 and the first batch (before this list: q_hw busy, gb_find ages, xr_rp_st, the DX8 probes, the decl END, the buffer record's owner last, ...)
check('if(VX_setmode_busy()){cs_leave();return VX3DN_BUSY;} /* .900L (R18_900K N01ge B1)' in vx and 'if(vx3dn_chip900||fault||' in vx,'N01ge B1, N03 B1: q_hw busy under a mode set; no blank wait queued on a fault')
check('if(bytes&3)return 0;' in dx8 and 'if(bytes&3)return 0;' in vs and 'Get_Cur_VM_Handle() != Get_Sys_VM_Handle()' in vm and 'if(!hda) return FALSE;' in fbh,'G03 B3, H04 B5, O01 B1, O03 B3: declarations of whole words with an END; system-VM callers only; gamma without a frame buffer refused')
# G03 B10, H01 B1, H01 B2, H01 B3, H01 B5, H02 B7-B11, H03 B2
check('{extern uint32_t (*vx_d3d_vbase_fn)(uint32_t);vx_d3d_vbase_fn=0;}} /* .900L (R18_900K G03 B10)' in hal,'G03 B10: a call killed inside dx8_flush leaves no S168 hook set (call_reset)')
check(tnl.count('if(t->nslot>TNL_LIGHTS){tnl_fresh(t);return 0;}')==2,'H01 B1: a recording\'s slot count past TNL_LIGHTS refused, both forms')
check('static uint32_t tnl_blk_need(const vx_d3d_context *c,uint32_t h,uint32_t *nl)' in tnl and 'rc=tnl_guard_n(c,sv,need,nl,start,&completed);if(rc)goto fail;} /* .900L (R18_900K H01 B2)' in co and 'rc=stateset(c,p+j*12,sv);tnl_undo_on=0;if(rc)goto fail;}' in co,'H01 B2: a STATESET apply reserves its block\'s undo entries as one command')
check('#define TNL_PARK 4096' in tnl and 'tnl_park_hi' in tnl and 'for(k=0;k<(int)tnl_park_hi;k++)if(tnl_park[k].t==t&&tnl_park[k].idx==i)return k;' in tnl,'H01 B3: 4,096 parked lights, the walks to the highest used')
check('if(fr<need){vx_d3d_tnl_blk_over++;return 0;}}' in tnl,'H01 B5: a block\'s light command that would run the pool dry changes nothing')
check('if(!(d>=7.8886091e-31f&&d<=1.2676506e30f)&&!(d!=d)){const float sc=d<7.8886091e-31f?' in tnl and 'if(l2>7.8886091e-31f&&l2<3.4028235e38f){const float l=tn_sqrt(l2);' in tnl
      and 'dd=d2>7.8886091e-31f?tn_sqrt(d2):0.0f;' in tnl and 'hl=h2>7.8886091e-31f?tn_sqrt(h2):0.0f;' in tnl,'H02 B7, B8, B9, B11: the one-vertex lighting\'s small-length bounds the group kernels\' (2^-100)')
check('static uint16_t tn_lcol[TN_MAX+8][8];' in tnl and 'ua=tn_lmk[a]==tn_lgen&&tn_pk4(fa,tn_one,tn_255)==*(const vx_u32a*)(A+k);' in tnl and tnl.count('tn_lgen++')==5,'H03 B2: a clip-made vertex keeps its colours in 1/256 steps for the next plane (this draw\'s clip-made places only)')
# G03 B6, B8, B9, G04 B3
check('static volatile DWORD dx8_ptick[16];' in dx8 and 'GetTickCount()-dx8_ptick[i]>2000UL' in dx8,'G03 B6: a PID entry left reserved by a killed thread taken back after 2 s')
check('IsBadReadPtr((const uint8_t*)r->p->lpVertices+q.dwVertexOffset,(uint32_t)nb)' in dx8,'G03 B8: a user-memory segment with no length has its read range tried first')
check('r->used=at;r->nrb--;q=dx8_rbq[r->nrb];cut=1;vx_d3d_s168[2]++;' in dx8 and 'else if(cut){rc=VX_D3D_INVALID;*err_src=cut_src;' in dx8 and 'uint32_t vx_d3d_s168[3];' in dx8,'G03 B9: an unreadable last S168 binding fails its own part; the part before is sent')
check('v=dx8_place(r,(uint32_t)b,mn+nv-shift,1,&rc,err_src);' in dx8,'G04 B3: every indexed place held within 65,535 vertices')
# L02ge B1, L02 B8, L02 B9, L03 B2, L04 B6, L04 B7, I02 B7
check('if(!vx3dn_write_n){if(k)for(j=0;j<10;j++)w[j]=s[(int)j-10];else for(j=0;j<10;j++)w[j]=0;for(;k<count;k++)for(j=0;j<10;j++)DAT(io,w[j]);}' in hw,'L02ge B1: a refused vertex on the register path finishes the burst with degenerate copies')
check('uint32_t v0c[10];' in hw and 'for(j=0;j<10;j++)w0[j]=v0c[j];vx3dn_ix_voff=voff;' in hw and 's0<se' not in hw,'L02 B8: vertex 0 in pre.w is the words tested')
check('const int sl=p->pre.on==VX3DN_PRE_SLOT;' in hw and 'vx3dn_set_last[3]=sl?0xFFFFFFFFUL:' in hw,'L02 B9, L03 B2: a slot packet\'s coordinates read as unknown in the texture readback')
check('if(p->pre.on==VX3DN_PRE_SLOT)vx3dn_ix_res+=n;else vx3dn_ix_stat[2]+=n;' in hw and 'vx3dn_ix16_stat[0]=h0;vx3dn_ix16_stat[1]=h1;vx3dn_ix16_stat[2]=h2;vx3dn_ix_res=ir;' in vx,'L04 B6, B7: slot vertices counted apart; a declined capture rolls the index counts back too')
check('VSQ_OFF(vsq_frame,vx_vsq_frame,r)' in soa and 'VSQ_OFF(vsq_src,vx_vsq_src,sw)' in soa and 'VSQ_SAME(vsq_src,vx_vsq_src)' in soa,'I02 B7: every field of the four-vertex frame and program checked at compile time')
# M02ge B2, M03 B3, N01 B1, N02 B3 (the front wait), M02ge B3, N02 B1, N03 B3, M03 B1 (S235)
check('static uint32_t front_wait_off(const vx3dn_packet *p,int st) {' in vx and 'if(cb!=sizeof(vx3dn_packet)||gen!=vx_status.set_successes)return FW_NONE;' in vx
      and '{const uint32_t need=front_wait_off(p,0);if(need!=FW_NONE&&need!=wo){vx3dn_fw_busy[0]++;' in vx and 'if(j==nwo){vx3dn_fw_busy[1]++;' in vx and 'front_wait_needed' not in vx,
      'M02ge B2, M03 B3, N01 B1, N02 B3: the front wait decided once on the caller\'s words and checked again under the lock (BUSY when a flip came between)')
check('void VX3DN_note3d(void) {const uint32_t h=hdev_cur();if(h){cs_enter();hd_last3d=h;cs_leave();}}' in vx and vx.count('VX3DN_note3d();')==2,'M02ge B3: the last 3D program noted under the engine lock only')
check('if(rlost&&(rc==VX3DN_OK||rc==VX3DN_BUSY||rc==VX3DN_UNSUPPORTED))rc=VX3DN_RECOVERED;' in vx,'N02 B1: a query step whose retire reset the engine answers RECOVERED')
check('if(fx_rfenced&&((fx_fence_read()-seq)&0x8000UL)==0){vx3dn_fr_pend=0;cs_leave();break;}' in vx,'N03 B3: a flip whose fence came while the lock was awaited is not retired')
check('if(vx3dn_spd888&SPD6_PIN){' in vx and '_LinPageLock(first,np,0)' in vx and vx.count('untouch_user(ppg,pnp);')==4 and 'outBuf[4]=vx3dn_pin_stat[0];' in vm,'M03 B1 (S235): a program\'s packets locked for the call, let go after; the counts on the switch\'s answer')
check('{"S235",0x4D00080UL,1,"OpenGL (the VxD): a program\'s packets locked for the call, not only touched"}' in rg and 'packet locks so far: %lu ranges' in rg,'VXREG v4.54: AB S235, its lock counts on the AB line')
# O01 B9, O02 B5, O03 B11, O03 B12
check('#define VX_HK_N 128' in vm and 'static void vx_hkey_drop(const struct DIOCParams *p)' in vm and 'no owner left) */vx_hkey_drop(params); /* .900L (O02 B4) */ /* .900L (O01 B9)' in vm,'O01 B9: each open handle its own key (no hash collision), freed at its close')
check('outBuf[0]=VX_dac_h(dcb,dabi,dfirst,dcount,dq->rgb);' in vm and 'int VX_dac(const vx_dac_req *q)' not in ves,'O02 B5: the DAC request classified and run from one read of its header')
check('Install_IO_Handler' not in lib.replace('/* .900L (R18_900K O03 B11): Install_IO_Handler deleted','') and 'for(k = 0; k < 16; k++) d[k] = 0;' in lib,'O03 B11, B12: the uncalled Install_IO_Handler gone; vx_demand_info zeroes its structure')
# P01 B6, B7, B10, P01ge B4, P02 B7, B8, B9
check('return (2L * (LONG)t * P - (LONG)g + 2L * (LONG)g - 1L) / (2L * (LONG)g) - spot;' in ves,'P01 B6: the scaled cursor\'s hot spot on the first physical pixel showing its game pixel')
check('if(vx_timing_fixed == 1 && vx_timing_hz) vesa_set_freq = vx_timing_hz;' in ves and '(ht * 8UL * ci.VerticalTotal)' in ves,'P01 B7, B10: the rate reported is the one scanned out (the driver\'s timing, the BIOS\'s own as 0); the total as programmed')
check('lr_dirty = 0; lr_l = lr_t = lr_r = lr_b = 0;' in ves,'P01ge B4: the scaled mode\'s dirty rectangle cleared with it')
check('static DWORD cur_pal(unsigned i)' in ves and 'dd_own[(first + i) >> 5] |= 1UL << ((first + i) & 31);' in ves and 'dd_own_clear(0, 256); /* .900L (P02 B7): a mode set' in ves,'P02 B7: the hardware cursor\'s colours from what the DAC holds (DirectDraw\'s palette)')
check('return VESA_SUCC(regs) ? TRUE : FALSE;' in ves and 'if(ok) ok = dac_write(first, count, rgb);' in ves,'P02 B8: the BIOS palette call\'s status answered')
check('bits = (unsigned long)vesa_pal_bits;' in ves,'P02 B9: the DAC\'s depth read under the lock it was read under')
# P02 B4, P02ge B3, P03 B12, B14, B15
check('int VX_lowres_present_cpu(DWORD src' in ves and 'o[2] = (DWORD)VX_lowres_present_cpu(' in ves and 'extern int VX_lowres_present_cpu(' in flp,'P02 B4: the CPU enlargement answers whether it drew')
check('return vx_restoring ? 0 : vx_timing_test_hz;' in ves and 'vx_restoring = 0; prev_freq = pf;' in ves,'P02ge B3: no test rate while the mode before is put back')
check('update_pm16' not in vdd.replace('/* .900L (R18_900K P03 B12): update_pm16 deleted','') and '_SetDescriptor' not in R('src','vxd_lib.h'),'P03 B12: the uncalled update_pm16 (and its _SetDescriptor) gone')
check('if(!f || f < 50) f = 60;' in gtf and 'blank = (a / b + ((a % b) >= b - b / 2 ? 1UL : 0UL)) * 16;' in gtf,'P03 B14, B15: GTF below 50 Hz as 60; the blank rounded without a wrap')
# O03 B10
check('if(r->pte_count && pg[k]==r->pte_page[r->pte_count-1]) continue;' in cac,'O03 B10: a page reported once (against the last reported)')
# GL: Q01 B6, Q02 B5, B7, Q01ge B1, Q03 B2, B6, B8, B10, B11, B13, B14, B19, Q02ge B3, Q01 B9, Q04 B6, B8, B11
check('static int share_busy(const vxgl_ctx *x,const vxgl_ctx *y)' in icd and 'else if(share_busy(ctx_tab[i],ctx_tab[j])){' in icd,'Q01ge B1, Q02 B10, Q02ge B1: a share refused while a third context of either namespace is current in another thread')
check('off=0;pitch=0; /* .900L (R18_900K Q02 B5)' in icd,'Q02 B5: the log\'s offset and pitch set before each dd_surface')
check('fb->fstate&=~1; /* .900L (R18_900K Q03 B8)' in icd,'Q03 B8: a pbuffer swap with neither copy made leaves the front unloaded')
check('static int vs_noclk;' in icd and 'if(vs_noclk){vs_per=0;return 0;}' in icd,'Q03 B10: no performance counter: no period (the plain wait)')
check('if(fb->vs_ep!=vs_epoch){fb->vs_ep=vs_epoch;fb->vs_tb=0;}' in icd and 'unsigned long vs_ep;' in glh,'Q03 B11: a new period measure restarts every window\'s grid')
check('#define VXGL_DMG_N 4' in glh and 'RECT dmg[2][VXGL_DMG_N];' in glh and 'static void fb_damage(vxgl_fb *fb,int k,long l,long t,long r,long b) {' in icd and 'for(q=0;q<np;q++){int hw=0;' in icd,'Q03 B13: up to four damage rectangles a buffer, each shown by itself')
check('static uint8_t pb_hold[PB_N];static HWND pb_closing[PB_N];' in icd and 'pb_done(h,p->w);' in icd and 'SetWindowLongA(pb_closing[i],GWL_WNDPROC,(LONG)DefWindowProcA);' in icd,'Q03 B2, B14: a destroy\'s slot held until its post is known; windows sent WM_CLOSE checked at unload')
check('vxgl_engine_lock();primary_ok();p->mode0=vxgl_mode_gen;vxgl_engine_unlock();' in icd and '*v=vxgl_mode_gen!=p->mode0;vxgl_engine_unlock();' in icd,'Q03 B6: the pbuffer\'s mode count read under the engine lock')
check('if(vs_tbp_on&&vs_tep){vs_tep(1);vs_tbp_on=0;}' in icd,'Q03 B19: the 1 ms timer period given back at FreeLibrary')
check('for(f=fbs;f;f=fn){fn=f->next;fb_free_surfaces(f);fb_free_mem(f);' in icd and 'RemovePropA(f->hwnd,fb_prop);_mesa_free(f);}' in icd,'Q02ge B3: the window records freed at FreeLibrary')
check('if(fb->fold&&fb->fold!=(void*)HGDI_ERROR){fb->fbits=(GLubyte*)bits;' in icd,'Q01 B9: a DIB section not selected is not used')
check('void vxgl_batch_refused(void *ctx,uint32_t rc)' in icd and 'vxgl_batch_refused(q_ctx[off],rc);' in gba and 'GLuint refused;' in glh,'Q04 B6: a refused queued packet\'s context counts it')
check('zero=0;again=0; /* .900L (R18_900K Q04 B8)' in gba,'Q04 B8: a dropped stale run resets the retry counts')
check('{"GL_ARB_draw_buffers",2004},' in gex,'Q04 B11: ARB_draw_buffers dated 2004')
check('if(n<100&&0)' not in icd and 'if(!locked)goto out; /* .900L (R18_900K Q01 B12)' in icd and 'while((t1=qpc_us())-t0<20000&&GetTickCount()-g0<100);' in icd,'Q01 B10, B12: a bounded calibration; no log line written without the file lock')
check('IsBadReadPtr(c,sizeof(*c))||c->magic!=VXGL_MAGIC' in icd and 'r[0]=vs_stat[0];' in icd,'Q03 B16, B17: the lock report reads no freed context; the vsync counts read under the engine lock')
# R01 B4, B9, R01ge B6, B7, R02 B6, B7, R03 B7, R04 B5, B10, B13
check('const GLint cx=(GLint)floor((double)wx),cy=(GLint)floor((double)wy);' in gtr and '#include <math.h>' in gtr,'R01 B4: a point\'s centre pixel by floor')
check('static int strip_send_t(vxgl_ctx *c,const uint32_t *v,GLuint n,int quad)' in gtr and 'if(rc==VX_D3D_SURFACELOST)return 1;' in gtr,'R01 B9: a strip stops once the context is lost')
check('if(!bad&&sln){const GLvector4f *col;' in gtr,'R01ge B6: the smooth lines\' alpha test only for a draw with smooth lines')
check(gms.count('vxgl_engine_lock();vxgl_hw_flush(c);vxgl_batch_flush();')==2,'R01ge B7: the query\'s flushes under its engine-lock hold')
check('_glapi_vx855_switches[0]=_glapi_vx855_switches[1]=0;' in gtr and 'o[20+k]=v>=4294967295.0?0xFFFFFFFFUL:(uint32_t)v;' in gtr,'R02 B6, B7: the switch counts cleared; the profile held at the top')
check('c->sk_q=ctx->Query.CurrentOcclusionObject;ctx->Query.CurrentOcclusionObject=NULL;' in gms and 'ctx->Query.CurrentOcclusionObject=c->sk_q;c->sk_q=0;' in gms,'R03 B7: a draw left out counts no samples')
check('if(e2!=GL_NO_ERROR){static int k;' in gms and 'if(!c->ViewportMatrix.m)goto fail_matrix;' in gms and 'if(ok)fb->fstate=fb->pb_keep?1:0;' in gms,'R04 B5, B10, B13: a failed depth-clear quad cleared the other way; the half-made matrix freed; a failed swap keeps the front\'s state')
# S01 B1, B5, S01ge B3, B4, S02 B1, B3, B5, B7, S03 B4, B7, B8
check('static uint32_t tex_ver_up(vxgl_tex *x)' in gtx and '++x->ver' not in gtx.replace('if(++x->ver>0xFFFFFFF0UL)','') and 'x->ver++' not in gtx,'S01 B5, S02 B8: texture versions wrap past 0 into a fresh log')
check('if(pitch<(GLuint)lw*4)return 0;' in gtx,'S01 B1: the 32-bit copy paths test the pitch')
check('static int any_compressed(const struct gl_texture_object *t,GLuint base,GLuint n)' in gtx and 'static void tex_full(vxgl_tex *x)' in gtx,'S01ge B3, B4: every level checked for compression; a whole change clears the rectangle log')
check('x->fail_w==pl->w&&x->fail_h==pl->h&&x->fail_base==pl->base' in gtx and 'vxgl_texmem_lost(&x->spare[k])){vxgl_texmem_free(&x->spare[k]);' in gtx,'S02 B1, B3: a failed size remembered with its size; a lost spare given back')
check('k=lo<=0.5F?0:(GLint)(lo+0.4999F);' in gtx and 'k=hi<=0.5F?0:(GLint)(hi+0.4999F);' in gtx and '!c->fp_ati&&!lod_plan(' in gtx,'S02 B5, B7: Mesa\'s level rounding; an ATI shader\'s texture not refused by lod_plan')
check('if(fp_steps<=FP_STEPS)fp_bad=0; /* .900L (R18_900K S03 B4)' in gfp and 'vxgl_engine_lock(); /* .900L (R18_900K S03 B7)' in gfp,'S03 B4, B7: a DOT3 candidate\'s overflow ends that candidate only; the counts under the engine lock')
check('&&!vxgl_texmem_lost((vxgl_texmem*)&x->m))r=x->m.off[level]+1UL;' in gtx,'S03 B8: no offset reported for a lost copy')
# M01 B8, B9, M02 B5, B6, M02ge B1, M03 B15, N01 B6, B7, N01ge B3, N02 B9, N03 B8-B15
check('if(cs_t0)LAT(&vx3dn_lat[0],PT()-cs_t0);cs_t0=0;' in vx and '{vx_lat s;{const unsigned long f=VX_irq_save();s=vx3dn_lat[code-0x64];' in vx,'M01 B8, B9: the hold measured only from a start taken; the histograms read whole')
check('while(lap<n&&fx_trace[(fx_tn-1-lap)&63][1]<fx_trace[(fx_tn-lap)&63][1])lap++;' in vx and 'const unsigned long f=VX_irq_save();const uint32_t k=ev_take(&ev_n)&127;' in vx,'M02 B5, B6: the tape keeps to the ring\'s lap; event entries written whole')
check(',op0=p?((const volatile vx3dn_packet*)p)->op:0;' in vx and 'static void sub_stat_add(const uint32_t *st,uint32_t t)' in vx,'M02ge B1, N01 B7: the counts from the op read before the call, added whole')
check('VX3DN_ev(7,op0);' in vx and 'const uint32_t op0=p?pv->op:0xFFUL,opcf=' in vx,'M03 B15: the slow-call record\'s words read before the call')
check('wp_mk[1]!=0xFFFFFFFFUL&&wp_mk[2]!=0xFFFFFFFFUL' in vx,'N01 B6: the write profile\'s markers all set and in order')
check(vx.index('s[64+(k>>2)]|=(uint32_t)inp(0x3D5)')<vx.index('sw(0x10,unlock);outp(0x3C4,old);\n VX_irq_restore(f);\n for(k=0;k<64;k++)s[128+k]'),'N01ge B3: the CRTC snapshot read with SR10 unlocked')
check(vx.count('(uint32_t)(xr_now()-m0)>=10UL')==2 and '39062UL' not in vx,'N02 B9: the slow-call threshold 10 ms by the millisecond clock')
check('const unsigned char now=(unsigned char)inp(0x70);' in vx and 'unsigned long drop[3];' in smh and '#define VX_SMP_VERSION 0x900' in smh and 'smp_tgen!=g0' in vx and '(uint32_t)((e=Get_System_Time())-m)<8' in vx
      and 'do{s1=smp_seq;memcpy(out,&smp,sizeof(smp));}while(((s1&1)||s1!=smp_seq)&&++tries<8);' in vx and 'smp_tsh=6U-rsel;' in vx,'N03 B8, B9, B11, B12, B13, B15: the sampler\'s CMOS index, ms at its rate, drops counted, its session, its calibration, a whole report')
# O01 B10, O02 B2, B3, B4, B10, B12, O03 B8, B9
check('const int mine=VX_smp_on_render()||((c==VX_IOCTL_3DN_SUBMITN||c==VX_IOCTL_3DN_SUBMIT)&&!vx_smp_render);' in vm and 'if(mine&&vx_smp_ph==set)vx_smp_ph=o;' in vm,'O01 B10, O01ge B3: the sampler\'s phase the render thread\'s, put back only if still its own')
check('#define VX_INJ_MINE(k,tag)' in vm and 'static ULONG cache_sem;' in vm and 'const unsigned long fs=VX_irq_save();if(i&1UL)vx3dn_spd888|=b;' in vm,'O02 B2, B3, B4, B10: injections owned and aged; the cache test under its semaphore; a switch bit changed whole')
check(vm.count('/* .900L (O02 B12) */')>=4 or vm.count('O02 B12')>=4,'O02 B12: read-and-clear diagnostics as one')
check('vx_mtrr_called || vx_mtrr_status ||' in cac and 'unsigned long VX_cache_restore(void) {' in cac and 'vx_cache_key==0xFFFFFFFFUL' in vm,'O03 B8, B9: the cache test only over a working setting; a refused restore tried again')
# R05 B3-B6: Mesa's inactive template branches deleted
com=''.join(R('gl','common',f) for f in ('spantmp2.h','depthtmp.h','stenciltmp.h'))
check(not re.search(r'HAVE_HW_(STENCIL|DEPTH)|USE_MMX_ASM|USE_SSE_ASM|USE_X86_ASM|MESA_BIG_ENDIAN',com),'R05 B3-B6: the span templates\' inactive hardware-span and MMX / SSE branches gone')
# J02ge B1, B2: the generator wraps each S201 fog block at its own place
asm=R('src','vx_tnl_sse.asm')
check('for i,(a,e) in reversed(list(enumerate(m.span() for m in pat.finditer(s)))):' in ta and "_tnk_bounds: clang, from the C (.741F)." in ta and '; _tnk_bounds: clang, from the C (.741F).' in asm,'J02ge B1, B2: each fog block wrapped once at its own place; the header names the builds')
def kern(name):
 i=asm.index(name+' proc near');return asm[i:asm.index(name+' endp')]
ok=True
for nm in ('_tnk_light_h','_tnk_light','_tnk_light_k'):
 k=kern(nm);ok=ok and k.count('test\tesi, esi')==3 and k.count('pslld\txmm3, 0x18')==2 and 'F0c' in k and 'F1c' in k and 'F0d' in k and 'F1d' in k
check(ok,'J02ge B1: the three light kernels: two fog blocks, each with one fog-mode test and its constant alpha')
# Q03 B13 by compiled code: fb_damage with the window's rectangles
def grab(src,name):
 i=src.index(name);b=src.index('{',i);d=0;k=b
 while True:
  if src[k]=='{':d+=1
  elif src[k]=='}':
   d-=1
   if d==0:break
  k+=1
 return src[i:k+1]
csrc=r"""#include <stdio.h>
#include <string.h>
#define VXGL_DMG_N 4
typedef struct {long left,top,right,bottom;} RECT;
typedef struct {int dmg_on[2];RECT dmg[2][VXGL_DMG_N];unsigned w,h;} vxgl_fb;
"""+grab(icd,'static long dmg_area(')+'\n'+grab(icd,'static void fb_damage(vxgl_fb *fb,int k,')+r"""
static int covered(const vxgl_fb *f,long x,long y){int i;for(i=0;i<f->dmg_on[0];i++)if(x>=f->dmg[0][i].left&&x<f->dmg[0][i].right&&y>=f->dmg[0][i].top&&y<f->dmg[0][i].bottom)return 1;return 0;}
int main(void){vxgl_fb f;int bad=0,t,i;unsigned s=1;
 memset(&f,0,sizeof(f));f.w=640;f.h=480;
 fb_damage(&f,0,10,10,20,20);fb_damage(&f,0,300,300,310,310);
 if(f.dmg_on[0]!=2||covered(&f,150,150)){printf("two separate draws: %d rectangles, gap covered %d\n",f.dmg_on[0],covered(&f,150,150));bad++;}
 fb_damage(&f,0,20,10,40,20);if(f.dmg_on[0]!=2){printf("a touching draw merged: %d\n",f.dmg_on[0]);bad++;}
 for(t=0;t<2000;t++){vxgl_fb g;int n=1+(int)((s=s*1103515245u+12345u)>>28)%12,k;long r[12][4];memset(&g,0,sizeof(g));g.w=640;g.h=480;
  for(k=0;k<n;k++){long l=(long)((s=s*1103515245u+12345u)>>20)%640,tt=(long)((s=s*1103515245u+12345u)>>20)%480;r[k][0]=l;r[k][1]=tt;r[k][2]=l+1+(long)((s=s*1103515245u+12345u)>>25)%80;r[k][3]=tt+1+(long)((s=s*1103515245u+12345u)>>25)%80;fb_damage(&g,0,r[k][0],r[k][1],r[k][2],r[k][3]);}
  if(g.dmg_on[0]<1||g.dmg_on[0]>VXGL_DMG_N){printf("count %d\n",g.dmg_on[0]);bad++;break;}
  for(k=0;k<n;k++){long x,y;for(y=r[k][1];y<r[k][3]&&y<480;y+=3)for(x=r[k][0];x<r[k][2]&&x<640;x+=3)if(!covered(&g,x,y)){printf("pixel %ld,%ld drawn but not covered\n",x,y);bad++;goto done;}}
  for(i=0;i<g.dmg_on[0];i++){int j;for(j=0;j<g.dmg_on[0];j++)if(i!=j&&g.dmg[0][i].left<=g.dmg[0][j].right&&g.dmg[0][i].right>=g.dmg[0][j].left&&g.dmg[0][i].top<=g.dmg[0][j].bottom&&g.dmg[0][i].bottom>=g.dmg[0][j].top){printf("two kept rectangles meet\n");bad++;goto done;}}}
 done:printf("%d differences\n",bad);return bad!=0;}
"""
td=tempfile.mkdtemp();cf=os.path.join(td,'dmg.c');ex=os.path.join(td,'dmg')
open(cf,'w').write(csrc);r=subprocess.run(['gcc','-std=gnu99','-w','-O1',cf,'-o',ex],capture_output=True,text=True)
if r.returncode:print(r.stderr[-1500:])
rr=subprocess.run([ex],capture_output=True,text=True) if not r.returncode else None
if rr:print('      '+rr.stdout.strip().replace('\n','\n      '))
check(rr is not None and rr.returncode==0,'Q03 B13 (compiled from vxgl_icd.c): separate draws stay separate rectangles, every drawn pixel covered, no two kept rectangles meet (2,000 random sets)')
# P01 B6 by compiled code: the hot spot lands on the first physical pixel showing it
csrc2=r"""#include <stdio.h>
typedef unsigned long DWORD;typedef long LONG;
static DWORD vx_lowres_on=1;
"""+grab(ves,'static DWORD lr_map(DWORD n, DWORD g, DWORD t)')+'\n'+grab(ves,'static LONG lr_cur(LONG v, LONG spot, DWORD g, DWORD t)')+r"""
int main(void){static const DWORD G[][2]={{320,640},{200,480},{200,400},{240,480},{400,600},{320,800},{350,768}};int bad=0;unsigned k;LONG P,n;
 for(k=0;k<sizeof(G)/sizeof(G[0]);k++){DWORD g=G[k][0],t=G[k][1];for(P=0;P<(LONG)g;P++){n=lr_cur(P,0,g,t);
  if(n<0||(DWORD)n>=t||lr_map((DWORD)n,g,t)!=(DWORD)P||(n>0&&lr_map((DWORD)n-1,g,t)>=(DWORD)P)){if(bad++<5)printf("g %lu t %lu: P %ld at %ld\n",g,t,P,n);}}}
 printf("%d differences\n",bad);return bad!=0;}
"""
cf2=os.path.join(td,'cur.c');ex2=os.path.join(td,'cur');open(cf2,'w').write(csrc2)
r=subprocess.run(['gcc','-std=gnu99','-w','-O1',cf2,'-o',ex2],capture_output=True,text=True)
if r.returncode:print(r.stderr[-1500:])
rr=subprocess.run([ex2],capture_output=True,text=True) if not r.returncode else None
if rr:print('      '+rr.stdout.strip())
check(rr is not None and rr.returncode==0,'P01 B6 (compiled from vxd_vesa.c): every game pixel\'s hot spot on the first physical pixel lr_map shows it on (seven scalings)')
# ---- R18_900K section 3 (PLAUSIBLE): by source, and compiled where the change is arithmetic
mou=R('src','vxd_mouse.c');vbe=R('src','vx855_vbe_init.inc');v98=R('src','vx85598.c');gst=R('gl','vxgl_state.c');ent=R('gl','vxgl_entry.asm');d2=R('src','vx855_2d.c')
check('static WORD gamma_xfer[3][256];' in vm and 'gamma_take(); critical_section_enter(); ok = FBHDA_gamma_get(gamma_xfer, n); critical_section_leave();\n\t\t\t\tif(ok) memcpy((void *)at, gamma_xfer, n);' in vm and 'gamma_take(); memcpy(gamma_xfer, (const void *)at, n);\n\t\t\t\tcritical_section_enter(); ok = FBHDA_gamma_set(gamma_xfer, n);' in vm and 'n == sizeof(gamma_xfer)' in vm and 'gamma_sem=Create_Semaphore(1)' in vm,
      'O01ge B1, O02ge B3: the gamma ramp copied in and out outside the critical section, one copy at a time, the size tested first')
check('const BOOL mine = held && (owner == 0 || owner == (DWORD)Get_Cur_Thread_Handle() || owner == (DWORD)Get_Cur_VM_Handle());' in fbh and 'if(!mine && !vx_lock_owned())' in fbh,'O01ge B2, O02ge B1, O03 B5: FBHDA_lock skips its semaphore only for the critical section\'s own owner')
check('static void sm_busy(int d)' in ves and 'static volatile LONG vx_setmode_busy;' in ves and ves.count('sm_busy(1);')==2 and ves.count('sm_busy(-1);')==3 and 'vx_setmode_busy = 1' not in ves and 'vx_setmode_busy = 0' not in ves,
      'P02ge B2: the mode-set fence a count, raised and lowered with interrupts off (VESA_setmode, its busy refusal, HIRES_disable)')
i=ves.index('int VX_lowres_present_shown(');j=ves.index('return done;',i)
check(ves[i:j].count('vx_setmode_busy')==2 and 'if(VX2D_native_fault()) {vx_unlock(); return 0;}' in ves[i:j] and ves[i:j].index('return -1;')<ves[i:j].index('vx_lock();'),
      'P01ge B2, P01 B8, P02 B1: present_shown: not during a mode set (before and after the lock), not beside a hung native owner, the display tested before any wait')
i=ves.index('else if(sub == 10)');j=ves.index('else if(sub == 7)',i)
check('!vx_setmode_busy && (in[2] == vx_lowres_p0' in ves[i:j] and 'if(!vx_setmode_busy) VX2D_sync();' in ves[i:j],'P02ge B1: probe 10 fenced by the mode set too')
check('static int share_arrays_vbo(GLcontext *g)' in icd and '&&!g->Shader.CurrentProgram&&!share_arrays_vbo(g);' in icd,'Q02 B9: a share refused while an enabled array reads from a buffer object')
check('fnstsw\tword ptr [esp+2]' in ent and 'fnstenv\t[esp]' in ent and 'fldenv\t[esp]' in ent and 'and\tcx,7F00h' in ent and 'and\tdx,80FFh' in ent and '\n\tfnclex' not in ent.split('_vxgl_entry@12 proc')[1] and 'mov\tcx,word ptr [esp+4]' in ent,
      'Q04 B9 (and R10-367b): the entry puts the program\'s own x87 flags back after every call (EAX, the runtime\'s answer, kept)')
check('(p->stages.kc_reg[k]==2&&(p->shader.kflags&1))||(p->stages.kc_reg[k]==22&&p->stages.c22)' in hw,'L03 B1: a schedule constant at c2 or c22 refused when kflags or c22 writes it')
check('if(r2==VX3DN_LOST||r2==VX3DN_RECOVERED||!rc)rc=r2;' in vx,'N02 B5: a recovery in the last group\'s start wins over a packet refusal')
check('if(!(state->Client_ECX & FBHDA_ACCESS_MOUSE_MOVE) || (state->Client_ECX & FBHDA_ACCESS_SURFACE_DIRTY)) VX_lowres_mark_all();' in vm,'O01 B4: only a cursor-only access skips the scaled mode\'s mark')
i=ves.index('void VESA_configure_modes(DWORD extra)');check(ves.index('vx_lowres_strip();',i)<ves.index('if(extra == 2)',i) and 'static void vx_lowres_strip(void)' in ves,'P01ge B1, P02ge B9: the low-resolution entries out before the held modes come back')
i=ves.index('static void cursor_hide(void)');j=ves.index('static BOOL cursor_hw_show',i);k=ves.index('static void cursor_show(void)');l=ves.index('CUR_SET(TRUE);',k)
check('lr_mark(cur_sx, cur_sy, cur_ex, cur_ey);' in ves[i:j] and ves[i:j].index('lr_mark(cur_sx')<ves[i:j].index('CUR_SET(FALSE); /* .890') and 'lr_mark(cur_sx, cur_sy, cur_ex, cur_ey);' in ves[k:l+20],'P01ge B3, P02 B2, P02ge B7: the software cursor\'s draws mark the scaled mode\'s rectangle')
i=ves.index('void FBHDA_access_end(DWORD flags)');j=ves.index('DWORD FBHDA_overlay_setup',i);e=ves[i:j]
check(e.index('cursor_show();')<e.index('if(fb_lock_cnt == 0 && lr_dirty)') and 'pres = (flags & FBHDA_ACCESS_MOUSE_MOVE) ? 2 : 1;' in e and 'VX_lowres_present_try(pl, pt, pr, pb)' in e and e.index('FBHDA_release(lk);')<e.index('VX_lowres_present_shown(pl') and 'lr_mark(pl, pt, pr, pb);' in e,
      'P01ge B3, P02 B1 (and test_900cc\'s GDI checks): the rectangle taken after the cursor\'s show; the mouse\'s end presents without waiting; a refused present keeps its rectangle')
i=ves.index('int VX_lowres_present_try(');j=ves.index('return done;',i)
check('if(!vx_trylock()) return 0;' in ves[i:j] and '!VX2D_busy() && !VX2D_native_fault()' in ves[i:j] and ves[i:j].index('return -1;')<ves[i:j].index('vx_trylock()'),'P01ge B3: the mouse\'s present: the lock only when free, the 2D engine idle')
i=d2.index('int vx_trylock(void) {');check('if(!lk_owner){lk_owner=t;lk_depth=1;lk_timed=0;' in d2[i:i+400] and 'Wait_Semaphore' not in d2[i:i+400],'P01ge B3: vx_trylock never waits and never nests into its own thread\'s hold')
check('vx_rom_family' not in v98 and '(vx_chip_id==0x5122UL && (rom[pcir+6]!=0x22 || rom[pcir+7]!=0x51))' in v98,'P02 B14 not taken: the VX800 / VX900 ROMs\' own numbers unread (chip_profile keeps a CX700-lineage 3157 taken on the VX800)')
check(vbe.index('PhysBasePtr!=vx_status.fb_phys) v=11;')<vbe.index('if(j<vesa_modes_cnt) v=7;') and '&& (!vx_status.fb_phys || storage[j].phy==vx_status.fb_phys)) break;' in vbe,'P03 B1: a mode placed elsewhere left out before the duplicate test, and hides nothing')
check('static WORD ids[256];' in vbe and 'while(nid<256 &&' in vbe and 'for(k=0;k<nid;k++) {' in vbe and 'if(vx_bios_n<64) {' in vbe,'P03 B16: 256 mode IDs read; the report keeps the first 64')
i=mou.index('BOOL mouse_load(');j=mou.index('return TRUE;',i)
check(mou[i:j].count('spot_gen++')==2 and mou[i:j].index('vx_cursor_gen++')<mou[i:j].rindex('spot_gen++') and mou[i:j].rindex('spot_gen++')>mou[i:j].index('cursor_visible  ='),'P03 B4: the generation odd over the whole shape update')
check('if((g & 1) || g != spot_gen) /* .900L (R18_900K P03 B5)' in mou,'P03 B5: the hidden cursor\'s store tested again after it')
check('fb->cback=fb->cdepth=fb->cfront=0;fb->cfront_pitch=0;' in icd,'Q01 B3: the freed surfaces\' CPU aliases cleared')
check('if(vxgl_batch_lost!=l0){vxgl_engine_unlock();return -1;}' in gba and 'if(queued<0){submit_lost(c);return VX3DN_LOST;}' in icd,'Q01 B5: no packet queued after its queue\'s send found the engine lost')
check('if(vxgl_dd){if(!vxgl_vram_linear&&dd_p_vram)' in icd and 'vxgl_vram_size=vs;vxgl_vram_linear=vl;' in icd,'Q01 B11: a failed VX_DD_Vram tried again; the size before the address')
check('if(fb->locked)return fb->locked++,fb->hold_ok;' in icd and 'fb->w=0;ok=0;}' in icd,'Q02 B4, Q01ge B3: a nested lock answers the outer result; a missing stand-in fails it')
check('static int pb_fit_make(vxgl_fb *fb,GLuint *pw,GLuint *ph,int ok)' in icd and icd.count('pb_fit_make(')==3 and 'if(largest&&!vxgl_dd)dd_init();' in icd,'Q03 B4: a largest pbuffer made at its creation, at the size it reports')
check('||(f->front&&IDirectDrawSurface7_IsLost(f->front)!=DD_OK))){f->sf_lost=1;*v=1;}' in icd,'Q03 B7: the pbuffer\'s lost query tests its front surface too')
check('if(fh!=c->front_hw)vxgl_hw_flush(c);\n  c->front_hw=fh;' in gst and 'else if(!want.format&&c->core.target.format){vxgl_hw_flush(c);memset(&c->core.target,0,sizeof(c->core.target));' in gst,'Q04 B2, Q04 B3: the old target\'s batch sent before front_hw changes; no surface, no stale target')
check('vctx->pl_face=(int)facing;unfilled_tri(' in gtr and 'vctx->pl_face=(int)facing;unfilled_quad(' in gtr and gtr.count('vxgl_stencil_face(c,c->pl_face)')==2 and 'int pl_face;' in glh,'R01 B3: an unfilled polygon\'s edges and points take its face\'s stencil')
check('{if(c->stip_on)c->stip_count+=(GLuint)(GLint)l.len;return;}' in gtr,'R01 B6: the stipple steps over a line the alpha test drops')
check('FLUSH_VERTICES(g,0);FLUSH_CURRENT(g,0);' in gms,'R01ge B3, R04 B12: the orphan reap flushes the current values too')
check('pfl==c->vp_flip&&!VXGL_SURF_NE(&pt,&c->core.target)' in gtr,'R02 B1: the plan key holds the y flip and the target')
check('#define PL_CW_OK(o) (((o)&0x0C3FU)==0x003FU&&((o)&0x0300U))' in gtr and '(((o)&0x0300U)?0U:0x0200U)' in gtr,'R02 B2: 24-bit precision raised to 53 for the pipeline, 53 and 64 kept')
check('if(!c->rtt){c->core.target=c->fb?c->fb->sback:c->core.target;' in gms,'R04 B1: core_targets keeps a bound framebuffer object\'s surfaces')
check('static float f_down(double v)' in gfp and '*lo=f_down(l);*hi=f_up(h);' in gfp,'S03 B2: the range summed in double, rounded outward')
check('a=tn_lerp(c,b,a,tn_clip_fraction(pl,b,a,db,da),pl);' in tnl,'H03 B3: a line cut from its inside end, as the triangle clipper')
check('(s->ttf[k]&0x1FFUL)==0x102UL||(s->ttf[k]&0x1FFUL)==0x103UL' in tnl,'H02 B5: COUNT2 | PROJECTED divided per pixel by the HAL')
check('pcn=vw.vfog?7U:8U;' in dx8 and 'memcpy(pv_->a,pc,pcn*sizeof(pc[0]));' in dx8 and 'float z[2],pc[8];' in dx8,'G04 B7: flat shading keeps oD1.w when it is the specular alpha')
check('if(ended&&!sent){rc=DX8_FLUSH11(&r,&esrc);if(rc)goto out;sent=1;}dx8_blk_raw(' in dx8,'G05 B8: an END earlier in the token sent to the core before raw filters are read')
check('{"GL_ATI_separate_stencil",2003}' in gex and '{"GL_ATI_texture_mirror_once",2002}' in gex,'Q04 B10: the two ATI extensions dated as they shipped')
check('N03 B6: every VX3DN_ring_flip_ok test' in vx and '!vx3dn_xr||!vx3dn_fetch||!vx3dn_cmd_off)why=1;' in vx,'N03 B6: the locked queue test holds every ring-flip condition')
check('.900L (R18_900K L02 B1, L04 B1, M01 B7): the trust boundary' in hw,'L02 B1, L04 B1, M01 B7: the slot form\'s trust boundary written down')
# R04 B7 compiled: the clear quad's z against the engine's own clear, every D16 value and every 7th D24 value
csrc3=r"""#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef double GLclampd;typedef float GLfloat;
"""+grab(gms,'static float f_step(float x,int up)')+'\n'+grab(gms,'static GLfloat zclear_clip(GLclampd clear)')+r"""
static uint32_t zw(float z){double d=(double)z;if(d<=0)return 0;if(d>=1)return 0xFFFFFFFFu;return (uint32_t)(d*4294967295.0+0.5);}
int main(void){int bad=0;unsigned k;
 for(k=0;k<65536;k++){double c=k/65535.0;volatile float t,w;float z=zclear_clip(c);t=z*0.5F;w=t+0.5F;if((zw(w)>>16)!=(zw((float)c)>>16)){if(bad++<4)printf("D16 %u\n",k);}}
 for(k=0;k<16777216;k+=7){double c=k/16777215.0;volatile float t,w;float z=zclear_clip(c);t=z*0.5F;w=t+0.5F;if((zw(w)>>8)!=(zw((float)c)>>8)){if(bad++<8)printf("D24 %u\n",k);}}
 printf("%d steps apart\n",bad);return bad!=0;}
"""
cf3=os.path.join(td,'zc.c');ex3=os.path.join(td,'zc');open(cf3,'w').write(csrc3)
r=subprocess.run(['gcc','-std=gnu99','-w','-O1','-msse2','-mfpmath=sse',cf3,'-o',ex3],capture_output=True,text=True)
if r.returncode:print(r.stderr[-1500:])
rr=subprocess.run([ex3],capture_output=True,text=True) if not r.returncode else None
if rr:print('      '+rr.stdout.strip())
check(rr is not None and rr.returncode==0 and 'z=zclear_clip(ctx->Depth.Clear);' in gms,'R04 B7 (compiled from vxgl_mesa.c): the clear quad lands on the engine clear\'s depth step, every D16 value and every 7th D24 value')
# S03 B2 compiled: a bound just over 1 kept over 1
csrc4=r"""#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef struct {float k;int n;} fp_term;typedef struct {int nt;fp_term t[8];} fp_poly;
"""+grab(gfp,'static float f_down(double v)')+'\n'+grab(gfp,'static float f_up(double v)')+'\n'+grab(gfp,'static void p_range(const fp_poly *a,float *lo,float *hi)')+r"""
int main(void){fp_poly a;float lo,hi;int bad=0;
 a.nt=2;a.t[0].k=1.0f;a.t[0].n=0;a.t[1].k=2.9802322e-08f;a.t[1].n=1;p_range(&a,&lo,&hi);if(!(hi>1.0f))bad++;if(lo!=1.0f)bad++;
 a.nt=3;a.t[0].k=0.5f;a.t[0].n=1;a.t[1].k=0.25f;a.t[1].n=1;a.t[2].k=0.25f;a.t[2].n=1;p_range(&a,&lo,&hi);if(hi!=1.0f||lo!=0.0f)bad++;
 a.nt=2;a.t[0].k=-2.9802322e-08f;a.t[0].n=0;a.t[1].k=1.0f;a.t[1].n=1;p_range(&a,&lo,&hi);if(!(lo<0.0f))bad++;
 printf("%d wrong\n",bad);return bad!=0;}
"""
cf4=os.path.join(td,'pr.c');ex4=os.path.join(td,'pr');open(cf4,'w').write(csrc4)
r=subprocess.run(['gcc','-std=gnu99','-w','-O1',cf4,'-o',ex4],capture_output=True,text=True)
if r.returncode:print(r.stderr[-1500:])
rr=subprocess.run([ex4],capture_output=True,text=True) if not r.returncode else None
if rr:print('      '+rr.stdout.strip())
check(rr is not None and rr.returncode==0,'S03 B2 (compiled from vxgl_fp.c): 1 + 2^-25 bounded above 1, an exact 1 kept 1, a negative residue below 0')
# R01 B1 compiled: every pixel a smooth line covers is visited (against a scan of its whole box)
csrc5=r"""#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
typedef float GLfloat;typedef int GLint;typedef struct {float f[4];} vxglVertex;
#define MAX_WIDTH 4096
typedef struct {int _Xmax;int Height;} fbx;typedef struct {struct {fbx *DrawBuffer;} gl;} vxgl_ctx;typedef struct {int flat;} aa_rows;
"""+gtr[gtr.index('typedef struct {const vxglVertex *v0,*v1;GLfloat x0,y0,dx,dy,len'):gtr.index('\n',gtr.index('typedef struct {const vxglVertex *v0,*v1;GLfloat x0,y0,dx,dy,len'))]+'\n'+grab(gtr,'static GLfloat aa_line_cov(const aa_lineinfo *l,GLint winx,GLint winy)')+r"""
static unsigned char seen[600][800];static void aa_span_end(vxgl_ctx *c,aa_rows *r){(void)c;(void)r;}
#define AA_PIX(ix,iy,cv) do{seen[(iy)][(ix)]=1;}while(0)
"""+grab(gtr,'static void aa_segment(vxgl_ctx *c,aa_lineinfo *l,GLfloat hw,GLfloat t0,GLfloat t1,aa_rows *r)')+r"""
int main(void){fbx fb;vxgl_ctx c;aa_rows r;aa_lineinfo l;int t,bad=0,lines=0;unsigned s=12345u;fb._Xmax=800;fb.Height=600;c.gl.DrawBuffer=&fb;r.flat=0;
 for(t=0;t<3000;t++){GLfloat x0=50+(float)(((s=s*1103515245u+12345u)>>16)%70000)/100.0f,y0=50+(float)(((s=s*1103515245u+12345u)>>16)%50000)/100.0f,
   x1=50+(float)(((s=s*1103515245u+12345u)>>16)%70000)/100.0f,y1=50+(float)(((s=s*1103515245u+12345u)>>16)%50000)/100.0f,hw=0.5f*(1+(int)((s=s*1103515245u+12345u)>>28)%6);int x,y,mx,Mx,my,My;
  memset(&l,0,sizeof(l));l.x0=x0;l.y0=y0;l.dx=x1-x0;l.dy=y1-y0;l.len=(GLfloat)sqrt((double)(l.dx*l.dx+l.dy*l.dy));if(l.len<1.0f)continue;
  memset(seen,0,sizeof(seen));aa_segment(&c,&l,hw,0.0f,1.0f,&r);lines++;
  mx=(int)fminf(x0,x1)-8;Mx=(int)fmaxf(x0,x1)+8;my=(int)fminf(y0,y1)-8;My=(int)fmaxf(y0,y1)+8;
  for(y=my;y<=My;y++)for(x=mx;x<=Mx;x++)if(x>=0&&y>=0&&x<800&&y<600&&aa_line_cov(&l,x,y)!=0.0f&&!seen[y][x]){if(bad++<4)printf("line %g,%g-%g,%g w %g: pixel %d,%d covered, not visited\n",x0,y0,x1,y1,2*hw,x,y);}}
 printf("%d lines, %d covered pixels missed\n",lines,bad);return bad!=0;}
"""
cf5=os.path.join(td,'aa.c');ex5=os.path.join(td,'aa');open(cf5,'w').write(csrc5)
r=subprocess.run(['gcc','-std=gnu99','-w','-O1',cf5,'-o',ex5,'-lm'],capture_output=True,text=True)
if r.returncode:print(r.stderr[-2500:])
rr=subprocess.run([ex5],capture_output=True,text=True) if not r.returncode else None
if rr:print('      '+rr.stdout.strip().replace('\n','\n      '))
check(rr is not None and rr.returncode==0,'R01 B1 (compiled from vxgl_tris.c): every pixel a smooth line covers is visited (3,000 random lines, widths 1-6)')
# the checks of older tests the .900L fixes changed (gated there), held here
i=ves.index('void VESA_HIRES_disable()');j=ves.index('\n}',i)
check(re.search(r'sm_busy\(1\);.*?VX3DN_ring_stop\(\);\}\s*VX2D_sync\(\);',ves[i:j],re.S) is not None and ves[i:j].index('vx_status.vga_mode=1;')<ves[i:j].index('sm_busy(-1);')<ves[i:j].index('FBHDA_release(TRUE)'),'R10-360 (test_894): HIRES_disable fenced from before the ring stop to after vga_mode, inside the FBHDA lock')
check('if(vx_setmode_busy ||' in ves,'U100 (test_883): the fast cursor move held off during a mode set (the count read as a flag)')
check('if(!b || !hda->vram_pm32) {CUR_SET(FALSE); return;}' in ves,'R10-316 (test_890): the cursor published gone only after its background is back (lr_mark between them)')
check("lr_mark((LONG)left, (LONG)top, (LONG)right, (LONG)bottom); /* .900CC */" in ves and 'if(!vx_lowres_on || !hda) return; lk = FBHDA_lock();' in ves and 'o[2] = vx_lowres_on; o[3] = vx_lowres_tw | (vx_lowres_th << 16);' in ves and 'else if(sub == 9) /* .900CC' in ves,
      'test_900cc\'s GDI marks and probe 9: the DRV\'s rectangle and whole-screen marks; the scaled state\'s report')
# ---- R18_900K section 4 (UNSURE): the ones traced to a fault and fixed
ed=R('src','vx855_edid.c');fbh2=R('src','vxd_fbhda.c');ves2=R('src','vxd_vesa.c');vx2=R('src','vx_native3d_vxd.c');icd2=R('gl','vxgl_icd.c')
check('static int user_range(const void *p,uint32_t bytes) {return p&&bytes&&(uint32_t)p<0xC0000000UL&&bytes<=0xC0000000UL-(uint32_t)p;}' in vx2 and vx2.count('return VX3DN_BAD_PACKET;} /* .900L (R18_900K M03 B2)')==2 and '!user_range(ps,n*(uint32_t)sizeof(*ps))' in vx2,'M03 B2: a packet outside program memory refused before it is read (single and batch)')
check('fr_gone(); vbw_epoch=0xFFFFFFFFUL; /* .900L (R18_900K M03 B4)' in vx2 and 'static uint32_t vbw_epoch; /* .900L (M03 B4)' in vx2,'M03 B4: a ring start forgets the blank wait its words held')
check('int b3;vx_lock();vx3dn_rt_why=6;b3=VX3DN_busy();vx_unlock();if(b3){sm_busy(-1);return FALSE;}' in ves2,'M03 B11: the mode set\'s retire under the engine lock')
check('if(!vx3dn_hs_off){cs_leave();return;} /* .900L (R18_900K M03 B14)' in vx2,'M03 B14: the HAL slot report tests the slots again under the lock')
check('static void d_scl_up(int sda) {int k; d_set(1,sda); for(k=0;k<256&&!(d_get()&1);k++) ;}' in ed and ed.count('d_scl_up(')==4,'P02 B10: the DDC clock waited for while a monitor stretches it (at most 256 reads)')
check('else (void)vxgl_engine_wait();} /* .900L (R18_900K Q01 B1)' in icd2,'Q01 B1: a failed back-buffer Lock waits for the engine itself')
check('if(vxgl_batch_ctx&&vxgl_batch_ctx->owner==(DWORD)engine_owner)vxgl_hw_flush(0);if(vxgl_batch_queued())vxgl_batch_flush();' in icd2,'Q01 B4: the open core batch sent before the lock goes, while a query counts')
check('if(!sd.lpSurface||!sd.dwWidth||!sd.dwHeight||sd.lPitch<=0' in icd2,'Q01 B7: surface_where refuses a null address or an empty size')
check('ctx_tab[j]->new_state=~0U;vxgl_tex_cur_clear(ctx_tab[j]);}}' in icd2,'Q01ge B4, Q02ge B2: a share forgets the context\'s kept textures')
check('{extern void VX_lowres_mark_all(void); VX_lowres_mark_all();} /* .900L (R18_900K O03 B4' in fbh2,'O03 B4, O02ge B2: a clear in a scaled mode is shown')
# ---- R18_900K section 8 (speed, each a live switch on the sixth word): by source, and compiled where the result must not change
spd=R('src','vx_spd880.h');rg=R('src','vx_reg_test.c');soa2=R('src','vx_d3d_tnl_soa.inc');ta=R('tools','tnl_asm.py');gst2=R('gl','vxgl_state.c')
bits={'SPD6_LRP':(0x1,'S236'),'SPD6_VAK':(0x2,'S237'),'SPD6_XRT':(0x4,'S238'),'SPD6_VBQ':(0x8,'S239'),'SPD6_GVC':(0x10,'S240'),'SPD6_VSI':(0x20,'S241'),'SPD6_SPM':(0x40,'S242'),'SPD6_EXP':(0x200,'S243'),'SPD6_PAK':(0x400,'S244'),'SPD6_XLC':(0x1000,'S246'),'SPD6_IXP':(0x2000,'S247')}
ok=all(re.search(r'#define %s 0x0*%XUL'%(k,v),spd,re.I) for k,(v,_) in bits.items()) and all(k in spd.split('#define SPD6_ALL')[1].split('\n')[0] for k in bits)
ok=ok and all('{"%s",0x%07XUL,1,'%(n,0x4D00000|((v.bit_length()-1)<<4)) in rg for k,(v,n) in bits.items()) and 'VXREG v4.55 (driver .900L)' in rg
check(ok,'S236 - S244, S246, S247: one bit each in SPD6_ALL (on at boot), BC 4D0nn0x by the bit, a VXREG v4.55 AB row each')
check('SPD6_PK8' not in spd and 'SPD6_AT3' not in spd and 'S62' in spd and 'S206' in spd and '#define TNQ_PV(o8_)' not in soa2,'S245 (it is .882B\'s deleted S62) and S248 (.900C\'s S206 gave clang the same bytes) not built; S62\'s dead macro gone')
check("k=((vx3dn_spd888&SPD6_VAK)&&off==va_last_off)?va_last_k:x/VX3DN_VA_SLOT;" in vx and 'va_last_k=k;va_last_off=vx3dn_va_off+k*VX3DN_VA_SLOT;' in vx,'S237: va_filled takes the index va_alloc found for its offset')
i=vx.index('static int xr_wait_b(uint32_t *st) {');j=vx.index('static',i+40)
check('#define XRW_NOW() (xrt?xr_now():Get_System_Time())' in vx and 'Get_System_Time()' not in vx[i:j].replace('xrt?xr_now():Get_System_Time()','') and vx[i:j].count('XRW_NOW()')==4 and 'const int xrt=(vx3dn_spd888&SPD6_XRT)!=0;' in vx[i:j],'S238: the engine wait\'s clock chosen once a wait, VMM\'s time word with the switch on')
check('if(SPD6_ON(SPD6_VBQ)&&r->c_s0&&r->c_s0g==dx8_buf_g&&r->c_s0h==r->x->s0h){s=r->c_s0;s_av=r->c_s0av;' in dx8 and 'r->c_s0av=av;r->c_s0=s;}' in dx8,'S239: stream 0\'s surface and size from S60\'s cache at the same table generation')
check('if(SPD6_ON(SPD6_GVC))for(k=0;k<d->n;k++)' in dx8 and 'default:memcpy(d0,s0,e->bytes);}}' in dx8,'S240: the gathered elements of 4, 8, 12 and 16 bytes copied as words')
check('if(vsl_on){uint32_t rg;for(rg=0;rg<16;rg++)if(vp->p.vmask&(1UL<<rg))vsl_rg[vsl_n++]=rg;}' in dx8 and 'vx_vs_load_w(vp->d.type[rg]' in dx8,'S241: the read registers listed once a draw, loaded by vx_vs_load_w')
check('if(f->spskip&(1UL<<s))return;' in soa2 and 'tnk.spskip|=1UL<<tnk.nl;' in soa2 and 'tnk.spskip|=1UL<<(8+p);' in soa2 and 'if(!SPD6_ON(SPD6_SPM))tnk.spskip=0;' in soa2,'S242: lights with no specular colour skipped in the specular sums (0 skips nothing)')
check('if(f->expq){if(!_mm_movemask_ps(lo))return zero;if(_mm_movemask_ps(_mm_cmpge_ps(x0,zero))==15)return one;}' in soa2 and 'tnk.expq=SPD6_ON(SPD6_EXP)?1U:0U;' in soa2 and 'def s243(name,text):' in ta and 's201(name,s243(name,' in ta and asm.count('test\tbyte ptr [eax + 0x1f44], 0x1')>=3,'S243: e^x answered at once for groups all 0 or all 1: the C, the template\'s fog and the C7 kernels\' inlined fog')
check('def s244(name,text):' in ta and '_tnk_light_p proc near' in asm and '_tnk_light_k_p proc near' in asm and 'if(SPD6_ON(SPD6_PAK))tnk_light_k_p(f);else tnk_light_k(f);' in soa2,'S244: the C7 light kernels\' _p builds (colour and fog packed by shifts), chosen by the switch')
check('if(elts&&SPD6_ON(SPD6_IXP)){const GLuint left=(count-j+2U)/3U;m=left<TRI_CHUNK?left:TRI_CHUNK;ixp=(const uint32_t*)(elt+(j-2U));j+=3U*m;}' in gtr,'S247: an indexed run handed to the core where its elements lie')
check('c->xlate_part=SPD6_ON(SPD6_XLC);if(c->xlate_part)st_part(&old,&c->core.state,c->pstip);else old=c->core.state;' in gst2 and 'if(c->xlate_part)vxgl_state_part_put(&c->core.state,c->xlate_old);else c->core.state=*c->xlate_old;' in gms,'S246: translate\'s partial snapshot; a flush under it puts the parts back over the state of the moment')
# S243 and S244 by the kernels' own test: test_tnl_asm.c with expq frames (built here against the _p builds too)
for lab,defs in (('the C7 kernels',[]),('the _p builds',['-DLIGHT_SYM="_tnk_light_p"','-DLIGHTK_SYM="_tnk_light_k_p"'])):
 ex6=os.path.join(td,'tta'+str(len(defs)))
 r=subprocess.run(['clang','-m32','--target=i686-linux-gnu','-O2','-msse2','-nostdlib','-static','-ffreestanding','-fno-stack-protector','-fno-pic','-Wno-gnu-folding-constant','-Wa,--noexecstack',*defs,
   os.path.join(root,'tests','test_tnl_asm.c'),os.path.join(root,'tests','tnl_kernels.s'),'-o',ex6],capture_output=True,text=True)
 rr=subprocess.run([ex6],capture_output=True,text=True) if not r.returncode else None
 if rr:print('      '+rr.stdout.strip().split('\n')[-1])
 check(rr is not None and rr.returncode==0 and 'PASS' in rr.stdout and 'fa.expq=(t>>3)&1;' in R('tests','test_tnl_asm.c'),'S243, S244 (compiled): '+lab+' against the C kernels, frames with the early e^x and wholly fogged or clear groups')
# S236 compiled: the scaled present with the switch on gives the bytes it gives off, every ratio and depth
csrc7=r"""#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
typedef unsigned char BYTE;typedef unsigned short WORD;typedef unsigned long DWORD;typedef long LONG;
#define SPD6_LRP 0x1UL
static struct {DWORD width,height,pitch,bpp,vram_size;BYTE *vram_pm32;} H,*hda=&H;
static DWORD vx_lowres_on=1,vx_lowres_tw,vx_lowres_th,vx_lowres_tp;
"""+ves[ves.index('static BYTE lr_src[4096], lr_dst[4096];'):ves.index('\n',ves.index('static BYTE lr_src[4096], lr_dst[4096];'))]+'\n'+grab(ves,'static DWORD lr_map(DWORD n, DWORD g, DWORD t)')+'\n'+grab(ves,'static DWORD lr_first(DWORD v, DWORD g, DWORD t)')+'\nuint32_t vx3dn_spd888;\n'+grab(ves,'static void lr_double(DWORD by, DWORD odd, DWORD n)')+'\n'+grab(ves,'int VX_lowres_present_cpu(DWORD src, DWORD dst, LONG l, LONG t, LONG r, LONG b)')+r"""
int main(void){static const DWORD S[][4]={{320,200,640,480},{320,240,640,480},{400,300,800,600},{512,384,1024,768},{640,400,640,480}};
 static BYTE *m0,*m1;unsigned s=7u;int bad=0,k,d,t;m0=malloc(8u<<20);m1=malloc(8u<<20);
 for(k=0;k<5;k++)for(d=1;d<=4;d*=2){DWORD gw=S[k][0],gh=S[k][1],tw=S[k][2],th=S[k][3];
  H.width=gw;H.height=gh;H.bpp=d*8;H.pitch=gw*d;H.vram_size=8u<<20;vx_lowres_tw=tw;vx_lowres_th=th;vx_lowres_tp=tw*d;
  for(t=0;t<40;t++){LONG l=(LONG)((s=s*1103515245u+12345u)>>16)%gw,tp=(LONG)((s=s*1103515245u+12345u)>>16)%gh,r=l+1+(LONG)((s=s*1103515245u+12345u)>>16)%gw,b=tp+1+(LONG)((s=s*1103515245u+12345u)>>16)%gh;DWORD i;
   if(t==0){l=0;tp=0;r=gw;b=gh;}
   for(i=0;i<gw*gh*d;i++)m0[i]=(BYTE)((s=s*1103515245u+12345u)>>24);memcpy(m1,m0,gw*gh*d);memset(m0+(4u<<20),0x5A,tw*th*d);memset(m1+(4u<<20),0x5A,tw*th*d);
   H.vram_pm32=m0;vx3dn_spd888=0;VX_lowres_present_cpu(0,4u<<20,l,tp,r,b);
   H.vram_pm32=m1;vx3dn_spd888=SPD6_LRP;VX_lowres_present_cpu(0,4u<<20,l,tp,r,b);
   if(memcmp(m0+(4u<<20),m1+(4u<<20),tw*th*d)){if(bad++<4)printf("%lux%lu at %d bytes: rect %ld,%ld-%ld,%ld differs\n",gw,gh,d,l,tp,r,b);}}}
 printf("%d rectangles differ\n",bad);return bad!=0;}
"""
cf7=os.path.join(td,'lrp.c');ex7=os.path.join(td,'lrp');open(cf7,'w').write(csrc7)
r=subprocess.run(['gcc','-std=gnu99','-w','-O1',cf7,'-o',ex7],capture_output=True,text=True)
if r.returncode:print(r.stderr[-2000:])
rr=subprocess.run([ex7],capture_output=True,text=True) if not r.returncode else None
if rr:print('      '+rr.stdout.strip())
check(rr is not None and rr.returncode==0,'S236 (compiled from vxd_vesa.c): the present with the switch on writes the bytes it writes off (five scalings, 8, 16 and 32 bits, 40 rectangles each)')
# S241 compiled: vx_vs_load_w against vx_vs_load
csrc8=r"""#include <stdio.h>
#include <string.h>
#include <stdint.h>
"""+vs[vs.index('static float vx_vs_c255[256];'):vs.index('/* ---- clipping and projection')]+r"""
int main(void){unsigned s=3u,t,k,bad=0;uint8_t b[20];float o0[4],o1[4];
 for(t=0;t<200000;t++){for(k=0;k<20;k++)b[k]=(uint8_t)((s=s*1103515245u+12345u)>>24);
  vx_vs_load(t&7,b+(t>>3&3),o0);vx_vs_load_w(t&7,b+(t>>3&3),o1);if(memcmp(o0,o1,16)){if(bad++<4)printf("type %u differs\n",t&7);}}
 printf("%u differ\n",bad);return bad!=0;}
"""
cf8=os.path.join(td,'vsl.c');ex8=os.path.join(td,'vsl');open(cf8,'w').write(csrc8)
r=subprocess.run(['gcc','-std=gnu99','-w','-O1',cf8,'-o',ex8],capture_output=True,text=True)
if r.returncode:print(r.stderr[-2000:])
rr=subprocess.run([ex8],capture_output=True,text=True) if not r.returncode else None
if rr:print('      '+rr.stdout.strip())
check(rr is not None and rr.returncode==0,'S241 (compiled from vx_d3d_vs.inc): vx_vs_load_w gives vx_vs_load\'s floats for all eight types at any alignment (200,000 elements)')
# S246 compiled: the partial snapshot put back gives the whole state's parts; st_differ answers as with the whole copy
csrc9=r"""#include <stdio.h>
#include <string.h>
#include <stdint.h>
#define VXGL_NST 4
typedef struct {int32_t left,top,right,bottom;} vx3dn_rect;
typedef struct vx_d3d_state {uint32_t rs[256],tss[8][32];vx3dn_rect viewport;uint32_t stip[33];} vx_d3d_state;
typedef struct {int pstip;} vxgl_ctx;
static int vxgl_eqw(const void *a,const void *b,unsigned n){return !memcmp(a,b,n);}
"""+grab(gst2,'static int st_differ(const vxgl_ctx *c,const vx_d3d_state *o,const vx_d3d_state *n)')+'\n'+grab(gst2,'static void st_part(vx_d3d_state *o,const vx_d3d_state *n,int pstip)')+'\n'+grab(gst2,'void vxgl_state_part_put(vx_d3d_state *dst,const vx_d3d_state *part)')+r"""
static unsigned s=11u;static uint32_t rnd(void){return s=s*1103515245u+12345u;}
static void fill(vx_d3d_state *a,int st){unsigned k;for(k=0;k<sizeof(*a)/4;k++)((uint32_t*)a)[k]=rnd()&3;memset(a->tss[4],0,sizeof(a->tss[4])*4);if(!st)memset(a->stip,0,sizeof(a->stip));else a->stip[0]=1;}
int main(void){int t,bad=0;static vx_d3d_state a,b,full,part,w;vxgl_ctx c;
 for(t=0;t<20000;t++){fill(&a,t&1);b=a;if(t&2)b.rs[rnd()&255]^=1;if(t&4)b.tss[rnd()&3][rnd()&31]^=1;if(t&8)b.viewport.left^=1;if(t&16){if(b.stip[0])b.stip[1+(rnd()&31)]^=1;else{b.stip[0]=1;b.stip[5]=7;}}
  c.pstip=(t>>5)&1;full=a;memset(&part,0xCD,sizeof(part));st_part(&part,&a,c.pstip);
  if(st_differ(&c,&full,&b)!=st_differ(&c,&part,&b)){if(bad++<4)printf("case %d: st_differ\n",t);}
  w=b;vxgl_state_part_put(&w,&part);
  if(memcmp(w.rs,a.rs,sizeof(a.rs))||memcmp(w.tss,a.tss,sizeof(a.tss[0])*4)||memcmp(&w.viewport,&a.viewport,sizeof(a.viewport))||memcmp(w.stip,a.stip,sizeof(a.stip))){if(bad++<4)printf("case %d: put back\n",t);}}
 printf("%d wrong\n",bad);return bad!=0;}
"""
cf9=os.path.join(td,'xlc.c');ex9=os.path.join(td,'xlc');open(cf9,'w').write(csrc9)
r=subprocess.run(['gcc','-std=gnu99','-w','-O1',cf9,'-o',ex9],capture_output=True,text=True)
if r.returncode:print(r.stderr[-2000:])
rr=subprocess.run([ex9],capture_output=True,text=True) if not r.returncode else None
if rr:print('      '+rr.stdout.strip())
check(rr is not None and rr.returncode==0,'S246 (compiled from vxgl_state.c): the partial snapshot compares and puts back as the whole one (20,000 cases)')
# .900L package: the board's own A/Bs for the two switches HarborBench never reaches
lr=open(os.path.join(root,'src','vx_lowres_test.c'),encoding='latin-1').read()
check('VXLOWRES v2.0 (driver .900L, S236)' in lr and 'in[1]=0x4D00000UL|(DWORD)(v&3)' in lr and 'static const int v[4]={0,1,1,0}' in lr and 'was=s236(3)' in lr and 's236(was?1:0);' in lr and 'wbad[j]=shown_bad(off,tw,th,tp,&wf[j])' in lr and lr.index('/* h. (v2.0, S236)')<lr.index('/* f. the name in the middle'),'VXLOWRES v2.0 step h: S236 timed off, on, on, off on whole-primary presents in each mode, the shown picture checked after each run, the switch put back as found')
_vsabf=os.path.join(root,'src','vx_vsab_test.c')
if not os.path.exists(_vsabf):print('gone  VXVSAB (.900M: S241 fixed on, its A/B tool deleted; see test_900m.py)')
else:
 vt=open(os.path.join(root,'src','vx_vsab_test.c'),encoding='latin-1').read();bp=open(os.path.join(root,'build.py')).read();mq=open(os.path.join(root,'tools','pkg','make_quick.py'),encoding='latin-1').read()
 check("('VXVSAB.EXE','vx_vsab_test.c')" in bp and 'in[1]=0x4D00050UL|(DWORD)(v&3)' in vt and 'VT(d3d,D3D_CREATEDEV))(d3d,0,1,wnd,0x40,&pp,&dev)' in vt and 'if(pix[j][i]!=pix[0][i])' in vt and 's241(was?1:0);' in vt,'VXVSAB v1.0: S241 A-B-B-A on a vertex shader load (hardware vertex processing, a device a pass), every pass\'s picture against the first, the switch put back')
 check("if 'VSAB' in extra:" in mq and "start /w VXREG.EXE VS ON');a('if exist VXVSAB.EXE start /w VXVSAB.EXE');a('start /w VXREG.EXE VS OFF')" in mq and "if 'CKFR' in extra:" in mq and 'VXLOWRES v2.0 (step h times S236' in mq and 'VXGDIAB v1.3' in mq,'make_quick: VXCKFR, VXVSAB (between VXREG VS ON and VS OFF), VXLOWRES v2.0 and VXGDIAB v1.3 steps')
 import re as _re
 vsi=open(os.path.join(root,'src','vx_d3d_vs.inc'),encoding='latin-1').read()
 _dcl=_re.search(r'static const U32 dcl\[\]=\{(.*?)\};',vt).group(1);_fn=_re.sub(r'/\*.*?\*/','',_re.search(r'static const U32 fn\[\]=\{(.*?)VEND\};',vt,_re.S).group(1))
 _mac='\n'.join(l for l in vt.splitlines() if l.startswith('#define V') and not l.startswith('#define VT'))
 csrc10='#include <stdint.h>\n#include <stdio.h>\n#include <string.h>\ntypedef unsigned long U32;\n'+_mac+'\n'+vsi[:vsi.index('/* ---- clipping and projection')].replace('#ifndef VX_D3D_VS_INC','').replace('#define VX_D3D_VS_INC','')+r"""
 int main(void){static const uint32_t dcl[]={"""+_dcl+r"""};static const uint32_t fn[]={"""+_fn+r"""VEND};
  vx_vs_prog p;vx_vs_decl d;float v[16][4],c[96][4];vx_vs_out o;int k,bad=0;
  if(!vx_vs_compile(fn,sizeof(fn)/4,&p)){printf("compile refused %d\n",(int)p.why);return 1;}
  if(!vx_vs_decl_parse((const uint8_t*)dcl,sizeof(dcl),&d)){printf("declaration refused\n");return 1;}
  if(d.have!=((1u<<0)|(1u<<3)|(1u<<5)|(1u<<7))||d.off[0]!=0||d.off[3]!=12||d.off[5]!=24||d.off[7]!=28||d.sneed[0]!=36){printf("declaration read wrong\n");return 1;}
  memset(c,0,sizeof(c));for(k=0;k<4;k++)c[k][k]=1.0f;c[4][2]=1.0f;for(k=0;k<16;k++){v[k][0]=v[k][1]=v[k][2]=0;v[k][3]=1;}
  v[0][0]=0.25f;v[0][1]=-0.5f;v[0][2]=0.5f;v[3][0]=0.1f;v[3][1]=0.2f;v[3][2]=0.8f;v[5][0]=0.5f;v[5][1]=1.0f;v[5][2]=0.25f;v[7][0]=3.0f;v[7][1]=4.0f;
  vx_vs_run(&p,(const float(*)[4])v,(const float(*)[4])c,&o);
  if(o.pos[0]!=0.25f||o.pos[1]!=-0.5f||o.pos[2]!=0.5f||o.pos[3]!=1.0f)bad|=1;if(o.d[0][0]!=0.5f*0.8f||o.d[0][1]!=0.8f||o.d[0][2]!=0.25f*0.8f||o.d[0][3]!=0.8f)bad|=2;if(o.t[0][0]!=3.0f||o.t[0][1]!=4.0f)bad|=4;
  printf("%s\n",bad?"wrong":"compiled, declaration and one vertex right");return bad;}
 """
 cf10=os.path.join(td,'vsab.c');ex10=os.path.join(td,'vsab');open(cf10,'w').write(csrc10)
 r=subprocess.run(['gcc','-std=gnu99','-w','-O1',cf10,'-o',ex10,'-lm'],capture_output=True,text=True)
 if r.returncode:print(r.stderr[-2000:])
 rr=subprocess.run([ex10],capture_output=True,text=True) if not r.returncode else None
 if rr:print('      '+rr.stdout.strip())
 check(rr is not None and rr.returncode==0,'VXVSAB\'s vs.1.1 program and declaration (compiled with vx_d3d_vs.inc): the driver decodes both and one vertex comes out as written')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
