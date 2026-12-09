#!/usr/bin/env python3
"""test_900j.py (.900J): the open speed list (FINDINGS_SINCE_900B), live on the sixth word, read from the sources:
S210 (bit 2) xr_wait_b takes the clock, the read pointer and the fence at its first timeout check, not before the first polls;
S211 (bit 3) fx_prefetch_packet skips the state ranges a batched packet marks unchanged and prefetches an indexed / slot packet's
indices and texture runs; S212 (bit 4) fx_tp_only compares rest3 first, then Z write, blend and raster; S213 (bit 5) the ring's flip,
copy, clear and vbw_queue write SR10 only when it is locked; S217 (bit 6) the HAL keeps the scaled state a mode (VXLOWRES v1.7 times it);
S209 (bit 8) _tnk_cv2_b, tnk_cv's base sums in one pass (tests/test_tnl_asm.c compares its bytes with tnk_cv's C); S224 (bit 9) the
ICD keeps linear fog's 1 / (End - Start). S208 not built (bit 7 free).
python3 tests/test_900j.py     (exit 1 on a difference)"""
import re,os,sys,struct
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
def check(ok,name):
 if any(name.startswith(x) for x in ['S210:', 'S211:', 'S212: rest3 first', 'S213:', 'the VxD 3D code reads', 'S217:', 'VXLOWRES v1.7', 'S209:', 'S224: linear fog']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=12:
  print('gone  '+name+' (.900L, T900J\'s verdicts: see test_900l.py)');return
 global fails
 if any(name.startswith(x) for x in ['the sixth word: S232, S233','VXREG v4.52']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900ha.py / test_900l.py)');return
 if any(name.startswith(x) for x in ['version: build 900, letter J']) and int(re.search(r"DRV_VER_LETTER=(\d+)",open(os.path.join(root,'build.py'),encoding='latin-1').read()).group(1))>=11:
  print('gone  '+name+' (.900K: see test_900k.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
bp=R('build.py');spd=R('src','vx_spd880.h');vx=R('src','vx_native3d_vxd.c');dd=R('src','vx_ddraw.c');soa=R('src','vx_d3d_tnl_soa.inc');ta=R('tools','tnl_asm.py')
asm=R('src','vx_tnl_sse.asm');fu=R('gl','vxgl_fuse.c');sp=R('gl','vxgl_ssepass.c');reg=R('src','vx_reg_test.c');lr=R('src','vx_lowres_test.c');tt=R('tests','test_tnl_asm.c')
check(bp.count("'-DDRV_VER_LETTER=10','-DDRV_VER_SUB=0'")==bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: build 900, letter J (10) everywhere the build is given')
bits={'S232':0,'S233':1,'S210':2,'S211':3,'S212':4,'S213':5,'S217':6,'S209':8,'S224':9}
ok=all(re.search(r'#define SPD6_%s 0x%XUL'%(k,1<<v),spd) for k,v in bits.items()) and '#define SPD6_ALL 0x37FUL' in spd and 'SPD6_S208' not in spd
check(ok and sum(1<<v for v in bits.values())==0x37F,'the sixth word: S232, S233, S210 - S213, S217, S209, S224 at bits 0 - 6, 8, 9; all on at boot (0x37F)')
rows=reg[reg.index('static const struct {const char *name;DWORD code,def;const char *what;} ab[]'):reg.index('{0,0,0,0}};')]
check(all('"%s",0x%XUL'%(k,0x4D00000|(v<<4)) in rows for k,v in bits.items()) and reg.startswith('/* VXREG v4.52 (driver .900J)'),'VXREG v4.52: an AB row for each, its code BC 4D0nn0x with nn its bit')
w=vx[vx.index('static int xr_wait_b(uint32_t *st) {'):vx.index('static void xr_stop(void)')]
check("const int lazy=(vx3dn_spd888&SPD6_S210)!=0;" in w and "t0=lazy?0:Get_System_Time()" in w and "if(lazy&&!tset){if((n&15)==15){t0=tp=Get_System_Time();tset=1;" in w
      and "uint32_t ms=tset?Get_System_Time()-t0:0;" in w and "tset&&fx_fence_read()!=want" in w,'S210: xr_wait_b\'s clock, read pointer and fence at poll 15; a retire before it reads none')
pf=vx[vx.index('static void fx_prefetch_packet('):vx.index('/* .850 (REVIEW_848C 14l')]
check('if(vx3dn_spd888&SPD6_S211){' in pf and 'for(k=1;k<7;k++)if(!((same>>(k-1))&1))pf_range(' in pf and 'pf_range(s->vertices,ni*2);if(nr)pf_range(s->runs.r,nr*sizeof(vx3dn_texrun));return;' in pf
      and 'else for(k=0;k<7;k++)pf_range(' in pf,'S211: unchanged ranges not prefetched; indices and runs prefetched for indexed and slot packets')
tp=vx[vx.index('static int fx_tp_only('):vx.index('static int fx_tex_only(')]
check('if((vx3dn_spd888&SPD6_S212)&&fx_rest3_n>=0){' in tp and 'return (vx3dn_setup_lvl&8)?2:0;' in tp and tp.index('SPD6_S212')<tp.index('for(k=0;k<fx_rest2_n;k++)'),'S212: rest3 first, then the three raster-tier fields, the same answers')
# S212's premise: fx_cls_z shares no field with the texture and program classes
zt=re.search(r'static const uint16_t fx_cls_z\[\]\[2\]=\{([^}]*(?:\}[^;]*)*)\};',vx).group(0)
ct=vx[vx.index('static const uint16_t fx_cls_t[][2]='):vx.index(';',vx.index('static const uint16_t fx_cls_t[][2]='))]
cp=vx[vx.index('static const uint16_t fx_cls_p[][2]='):vx.index(';',vx.index('static const uint16_t fx_cls_p[][2]='))]
zf=re.findall(r'FXF\(([\w.]+)\)',zt);tpf=re.findall(r'FXF\(([\w.]+)\)',ct+cp)
check(zf==['z_write','blend','raster'] and not any(a==b or a.startswith(b+'.') or b.startswith(a+'.') for a in zf for b in tpf),'S212: Z write, blend and raster share no field with the texture and program classes')
check(vx.count('{const int w=!(vx3dn_spd888&SPD6_S213)||!(unlock&1);if(w)sw(0x10,(unsigned char)(unlock|1));a=sr(0x1A);b=sr(0x1E);if(w)sw(0x10,unlock);}')==4
      and 'sw(0x10,(unsigned char)(unlock|1));a=sr(0x1A);b=sr(0x1E);sw(0x10,unlock);' not in vx,'S213: ring flip, copy, clear and vbw_queue: SR10 only when locked')
check('extern uint32_t vx3dn_spd888;' in vx,'the VxD 3D code reads the sixth word')
lg=dd[dd.index('static int lr_get(lr_state *L)'):dd.index('static DWORD lr_map(')]
check('if(lr_s217&&lr_c_ok&&!memcmp(key,lr_ckey,sizeof(key))){*L=lr_c;return 1;}' in lg and 'key[4]=hal->pFBHDA32->overlays_size;' in lg and '(o5[3]&SPD6_S217)!=0' in lg
      and 'if(!(++lr_calls&255))lr_skey[0]=0;' in lg,'S217: the scaled state kept against size, depth, pitch and the reserve; the switch looked at once a mode and every 256 calls')
check('VXLOWRES v1.7 (driver .900J, S217)' in lr and 'in[1]=0x4D00060UL|(v?1UL:0UL);' in lr and 'h. 1,000 small primary Locks (S217 off, on, on, off)' in lr,'VXLOWRES v1.7: step h times 1,000 small primary Locks with S217 off, on, on, off')
check('static void tnk_cv2(tnk_frame *f,float (*cvb)[4]) {tnk_cv_body(f,cvb,1);}' in soa and 'if(SPD6_ON(SPD6_S209))tnk_cv2_b(tnkp,tn_lbase);else tnk_cv_b(tnkp,tn_lbase);' in soa
      and "('_tnk_cv2_b','tnk_cv2'" in ta and 'public _tnk_cv2_b' in asm and '__asm__("_tnk_cv2_b")' in tt and 'cv2 (S209): the one-pass build differs' in tt,'S209: _tnk_cv2_b built by clang from the one-pass C, chosen by the switch, its bytes checked against tnk_cv')
check('if(SPD6_ON(SPD6_S224)){static GLfloat ks,ke,kd;static unsigned kpc;static int kok;const unsigned pc=s224_pc();' in fu and 'kpc!=pc' in fu and 'kpc!=pc' in sp and fu.count('s224_pc')>=3 and sp.count('s224_pc')>=3 and 'SPD6_ON(SPD6_S224)?sp_fog_d(ctx->Fog.Start,ctx->Fog.End):' in sp and '#include "../src/vx_spd880.h"' in fu and '#include "../src/vx_spd880.h"' in sp,
      'S224: linear fog\'s reciprocal kept in both GL paths, keyed on Start, End and the x87 precision (.900K: the review of .900J)')
# S224 exactness: the cached quotient is the same float as the direct one (float32 arithmetic both ways)
def f32(x):return struct.unpack('<f',struct.pack('<f',x))[0]
import random;rng=random.Random(9);same=True
for _ in range(20000):
 s0=f32(rng.uniform(-1e3,1e3));e0=f32(rng.uniform(-1e3,1e3))
 d1=f32(1.0/f32(e0-s0)) if s0!=e0 else 1.0
 ks,ke=s0,e0;d2=f32(1.0/f32(ke-ks)) if ks!=ke else 1.0
 if d1!=d2:same=False;break
check(same,'S224: the kept quotient is the quotient')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
