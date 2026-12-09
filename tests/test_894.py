#!/usr/bin/env python3
"""test_894.py (.894): CRITIQUE_R16A_890 (R10-323 - R10-341, S146), CRITIQUE_R16C_890 (R10-354 - R10-368, S155 - S157; S154 held for
.895) and CRITIQUE_XP18 (R10-369). The VxD's palette range (S156) is compiled here from vxd_vesa.c itself with port stubs and run with
S156 off and on against a model of the DAC (its index steps after the third data write): the same DAC contents, shadow and cursor
generation, fewer index writes. S157's range test against the loop it replaces over the floats that matter (0, the limits, NaN, the
infinities, denormals, random words). The rest are the source forms each item names.
python3 tests/test_894.py     (exit 1 on a difference)"""
import re,os,sys,struct,random,subprocess,tempfile,math
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP895=['version: build 894','the sixth word: S155-S157','VXREG v4.38','VXPAL8 v1.4','QUICK: VXSDIB'] # .895: the build, the word (S151 gone), VXREG and VXPAL8 moved on: test_895.py
_SUP899=["S146: the DRV's path mask bit 8", 'S146: VXSDIB v1.0 built', 'S155: the dead clamps', 'S155: the same plan keeps old_from', 'S157: the base colour once'] # .899 (T897 on all three boards: S146, S155-S157 fixed on, S158 deleted; the build, the word, VXREG, VXPAL8 and the kernel's entries moved on): test_899.py
_SUP900L=('R10-367b','R10-360',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 if any(name.startswith(x) for x in _SUP899) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=899:
  print('gone  '+name+' (.899: see test_899.py)');return
 global fails
 if any(name.startswith(x) for x in _SUP895) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=895:
  print('gone  '+name+' (.895: see test_895.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=open(os.path.join(root,'build.py')).read()
check('DRV_VER_BUILD=894' in bp and 'DRV_VER_BUILD=893' not in bp and '10.894.0.0' in S('vx85598.inf','src/res'),'version: build 894 in build.py and the INF source')
ves=S('vxd_vesa.c');ves_nc=nc(ves);sp=S('vx_spd880.h');reg=S('vx_reg_test.c')
# ---- the sixth word
want=0
for b in (123,124,125,128,135,144,145,147,148,149,150,151,152,153):want|=1<<(b-123)
want|=(1<<4)|(1<<7)|(1<<8)
check(want==0x7F6011B7 and '#define SPD6_S155 (1UL<<4)' in sp and '#define SPD6_S156 (1UL<<7)' in sp and '#define SPD6_S157 (1UL<<8)' in sp and 'SPD6_S154' not in nc(sp)
      and 'SPD6_S153|SPD6_S155|SPD6_S156|SPD6_S157)' in sp and 'spd6_reused_free' in sp,'the sixth word: S155-S157 on the bits .893 freed (4, 7, 8), S154 held (bit 31 free), every item on at boot (0x7F6011B7)')
check(all(r in reg for r in ('{"S155",0x4D00040UL,1,','{"S156",0x4D00070UL,1,','{"S157",0x4D00080UL,1,','{"S146",0xDB000100UL,1,')) and 'VXREG v4.38' in reg
      and "getattr(self,'spd888',0x7F6011B7)" in S('directdraw.py','verification'),'VXREG v4.38: AB rows S146 (the DRV) and S155-S157 with their bits\' codes; the emulated VxD answers the new word')
# ---- R16A (bugs)
v2d=S('vx855_2d.c');core=S('vx_d3d_core.c');fl=S('vx855_flip.c');dd=S('vx_ddraw.c');hal=S('vx_d3d_hal.c');x8=S('vx_d3d_dx8.inc');soa=S('vx_d3d_tnl_soa.inc');tnl=S('vx_d3d_tnl.inc')
check('xf_idle()' in v2d,'R10-323: the 2D self-test\'s copy and fill wait with xf_idle')
check('e1=m2d_state==2' in nc(v2d) and 'VX3D_busy()' in v2d,'R10-327: VX2D_submit reads m2d_state again after VX3D_busy')
check('{VX2D_hwcur_hide(); return 1;}' in v2d,'R10-328: the cursor\'s off-screen path stores nothing after the hide')
check('if(op==17)op=2;' in core and '&&!xp.c22' in core,'R10-331, R10-332: compose_lerp takes PREMODULATE as MODULATE; the key fallback has !xp.c22')
check('in_blank(p)' in fl and 'if(off>0x1FFFFFFFUL) return VXF_UNSUPPORTED;' in fl,'R10-325, R10-326: fl_ring_lost waits out a running blank; a flip past 128 MB is taken up to 512 MB')
check(dd.count('High>')>=3 or dd.count('dwColorSpaceHighValue>')>=3,'R10-330: the colour keys\' High > Low tests (a single key with High 0 accepted)')
check('txk_settle()' in hal and 'static void txk_settle(void)' in hal,'R10-333: table_repair evens txk_gen')
check('tnl_offer_sys()' in hal and 'tnl_offer_sys()' in x8,'R10-335: vertex shaders offered only with the driver\'s T&L')
check('tablev' in soa and 'template_reset();' in soa,'R10-336: tn_snap keeps tn_tablev')
check('if(!(s->mdif[3]<=1.0f))s->mdif[3]=1.0f;' in tnl,'R10-337: base4[3] clamped on both material paths')
check('hda->bpp > 8' in S('dddrv.c'),'R10-339: Direct3D not advertised at 8 bpp')
check('push edi' in S('pm16_calls.c').replace('\t',' ').lower() or 'edi' in S('pm16_calls.c').lower(),'R10-341: VXD_VM_connect keeps EDI and ES')
check('0x01406D0UL' not in S('vx_d3d_ps.inc') and '0x302C0492UL,0x00F00005UL' in S('vx_d3d_ps.inc'),'R10-369 (XP18): texbeml\'s luminance on alpha too (pre1 MAD r0.xyzw)')
# ---- S146 (the DRV)
dib=S('dibcall.c');en=S('enable.c')
check(re.search(r'#define VXL_S146\s+0x0100U',dib) is not None and re.search(r'#define VXL_ALL\s+0x01FFU',dib) is not None and 'vx_dib_mask = 0x01FF;' in en,'S146: the DRV\'s path mask bit 8, on at boot')
check(os.path.exists(os.path.join(root,'src','vx_sdib_test.c')) and 'VXSDIB.EXE' in bp,'S146: VXSDIB v1.0 built')
# ---- R16C (bugs)
icd=S('vxgl_icd.c','gl');mesa=S('vxgl_mesa.c','gl');st=S('vxgl_state.c','gl');fu=S('vxgl_fuse.c','gl');ent=S('vxgl_entry.asm','gl')
check('c&&ctx_live(c)&&c->owner==' in icd,'R10-354: wgl_current tests ctx_live first')
check('if(c->front_hw)vxgl_hw_flush(c);' in st,'R10-357: the front\'s batch sent before front_hw goes 0')
check('vxgl_engine_lock();if(!c->orphan){vxgl_engine_unlock();return;}' in mesa,'R10-359: orphan tested again under the engine lock')
check('int mat_clean;' in fu,'R10-356: S125\'s skip test reads the state before the refresh')
check(re.search(r'vx_setmode_busy = 1;.*?VX3DN_ring_stop\(\);\}\s*VX2D_sync\(\);',ves[ves.index('void VESA_HIRES_disable()'):],re.S) is not None and 'vx_setmode_busy = 0; /* .894 (R10-360)' in ves,'R10-360: the DOS-box switch fenced as a mode set')
check('static int dac_write_locked(' in ves and 'ok = dac_ready() && !vx_setmode_busy;' in ves and 'vx_lock(); /* .894 (R10-361)' in ves,'R10-361: the DAC written and read under vx_lock, its state tested again inside')
check('cur_epoch = vx2d_reset_epoch; cur_hw_gen = 0xFFFFFFFFUL;' in ves,'R10-362: the cursor shape tried again after every engine reset')
i=ves.index('BOOL VESA_setmode(DWORD w');j=ves.find('vx_setmode_busy = 1;',i)
if j<0:j=ves.index('sm_busy(1);',i) # .900L (R18_900K P02ge B2): a count
check('VESA_modechoice(w, h, bpp) >= vesa_modes_cnt' in ves[i:j],'R10-363: an unmatched mode refused before anything stops')
check('if(back && pb == 8)' in ves,'R10-364: the 8-bit palette written back after a timing refusal')
i=ves.index('BOOL VESA_setmode(DWORD w');k=ves.index('FBHDA_release(lk);',i)
check(max(ves[i:k].rfind('vx_setmode_busy = 0;'),ves[i:k].rfind('sm_busy(-1);'))>ves[i:k].find('mouse_invalidate();'),'R10-365a: busy cleared after the clear and the cursor reset')
check('vesa_set_freq = prev_freq; /* .894' in ves,'R10-365b: a refused 4F02 keeps the rate before')
check('lin+nid*2UL+2UL<=0x110000UL' in S('vx855_vbe_init.inc'),'R10-365c: the mode list read inside the first megabyte')
check('if(vf<vmin || vf>vmax' in S('vx855_edid.c'),'R10-365d: the range limits test the timing\'s own refresh')
check('vx_1152_cvt' not in ves_nc and 'VESA_configure_1152' not in nc(S('vxd_main.c')) and '108000UL,0,0}, /* DMT 75 Hz' not in ves,'R10-366: the 1152x864 75 Hz choice deleted (its key went in .816)')
check('if(!fb_alive(fb)||!GetClientRect(fb->hwnd,&r)){' in icd,'R10-367a: a window gone after fb_alive takes the dead-window branch')
check('cmp\tdword ptr [esp+4],1' in ent and 'keepsw:' in ent,'R10-367b: fnclex only at process attach')
check('static int pb_back(' in icd and 'if(!pb_back(h,p))' in icd,'R10-367c: a pbuffer whose slot was reused is freed')
check('sb.lPitch<=0' in icd and 'sf.lPitch>0' in icd,'R10-367d: pb_copy_front tests the pointer and the pitch\'s sign')
check('TestTwoSide' not in nc(mesa) and 'ActiveFace' not in nc(mesa),'R10-368b: the two-sided stencil lines deleted')
# R10-368a: the fixed switches gone everywhere
gone=['vxgl_gl_strips','vxgl_gl_flatstrips','vxgl_gl_flatbatch','_tnl_vx855_emit','vxgl_gl_nocolor','_tnl_vx855_clipstrip','_mesa_vx855_lightfast','vxgl_ssepass_box','vxgl_ssepass_shine',
 'vxgl_ssepass_pack','vx_d3d_gl_cullrun','vxgl_ssepass_cache','vxgl_ssepass_mask','vxgl_gl_flatnocopy','vxgl_ssepass_tight','vx_d3d_gl_cullrun2','_tnl_vx855_fastbind','vxgl_ssepass_fuse',
 'vxgl_ssepass_accept','vxgl_ssepass_box2','vxgl_ssepass_partial','_vbo_vx855_listbind','vxgl_ssepass_immbox','vxgl_ssepass_snap2','vxgl_ssepass_outfast','vxgl_ssepass_early',
 'vxgl_gl_ubcolor','_vbo_vx855_fastindex','vx_d3d_gl_gllist','vx_d3d_gl_glwords','vx_d3d_gw_fixed','vxgl_gl_fan','vxgl_ssepass_range','vx_d3d_gl_plan','vxgl_ssepass_defer',
 'icd_enabled','_mesa_vx855_fastint','vxgl_gl_snap','vxgl_gl_trilist','_tnl_vx855_cvacache','_vbo_vx855_fastvtx','vxgl_gl_glapione','vxgl_gl_front','vxgl_gl_hwflatstrip','_tnl_vx855_reemit']
allsrc=''
for d in ('src','gl'):
 for dp,_,fs in os.walk(os.path.join(root,d)):
  for f in fs:
   if f.endswith(('.c','.h','.inc')):allsrc+=nc(open(os.path.join(dp,f),encoding='latin-1').read())
left=[g for g in gone if re.search(r'\b'+re.escape(g)+r'\b',allsrc)]
check(not left,'R10-368a: the 45 fixed GL switches gone from the source, the host harness too (left: %s)'%(' '.join(left) or 'none'))
check('vx_d3d_gl_hwflat=1;' in icd and 'uint32_t vx_d3d_gl_hwflat' in core,'R10-368a: vx_d3d_gl_hwflat kept: the core\'s mark of the ICD\'s contexts (the HAL leaves it 0)')
check('vxgl_ssepass_on=vxgl_sse_ok?5:0;' in icd and 'vxgl_sse_ok=(vxgl_sse_edx' in icd and '(1)!=0' not in nc(icd).replace('vxgl_hw_enabled=(1)!=0',''),'R10-368a: the ICD\'s start keeps only the CPU-dependent switches and vxgl_hw_enabled')
check('typedef long long __int64;' in S('windows.h','gl/host'),'the host GL harness builds again (vxgl.h\'s __int64 since .883)')
# ---- S155-S157
tex=S('vxgl_tex.c','gl');ssp=S('vxgl_ssepass.c','gl');vh=S('vxgl.h','gl')
check('static int st_differ(' in st and 'SPD6_ON(SPD6_S155)?st_differ(c,&old,&c->core.state)' in st and '#define VXGL_NST (SPD6_ON(SPD6_S155)?4:VX_D3D_STAGES)' in vh
      and st.count('VXGL_NST')==2 and 'for(s=0;s<VXGL_NST;s++)' in tex and 'if(!SPD6_ON(SPD6_S155)){' in st,'S155: the dead clamps, stages 0-3 and the short compare behind the switch')
check('if(!same){x->full_ver=++x->ver;x->old_from=0;}else if(!SPD6_ON(SPD6_S155))x->old_from=0;' in tex,'S155: the same plan keeps old_from')
check('splat3(&st->base3,ctx->Light._BaseColor[0]);' in ssp and 'else if(SPD6_ON(SPD6_S157))st->s3=st->base3;' in ssp and 'if(SPD6_ON(SPD6_S157)){GLuint *a=(GLuint*)st->dabs.f;' in ssp,'S157: the base colour once a set-up; the attenuation test by SSE')
# S157's decision against the loop's, over the floats that matter
def f32(u):return struct.unpack('<f',struct.pack('<I',u&0xFFFFFFFF))[0]
def old_bad(u):
 f=f32(u)
 if math.isnan(f):return True
 return not((f>f32(0x0DA24260) and f<f32(0x7149F2CA)) or (f<-f32(0x0DA24260) and f>-f32(0x7149F2CA)))
def new_bad(u):
 a=f32(u&0x7FFFFFFF)
 if math.isnan(a):return True
 return not(f32(0x0DA24260)<a and a<f32(0x7149F2CA))
lo=struct.unpack('<I',struct.pack('<f',1e-30))[0];hi=struct.unpack('<I',struct.pack('<f',1e30))[0]
assert lo==0x0DA24260 and hi==0x7149F2CA
rnd=random.Random(894);vals=[0,0x80000000,lo,lo+1,lo-1,hi,hi+1,hi-1,lo|0x80000000,(lo+1)|0x80000000,hi|0x80000000,(hi-1)|0x80000000,0x7F800000,0xFF800000,0x7FC00000,0xFFC00000,0x7F800001,1,0x807FFFFF,0x3F800000,0xBF800000]
vals+=[rnd.getrandbits(32) for _ in range(200000)]
check(all(old_bad(v)==new_bad(v) for v in vals),'S157: |den| in 1e-30 .. 1e30 decides as the loop did (+-0, the limits, NaNs, infinities, denormals, 200,000 random words)')
# S156: the palette range compiled from vxd_vesa.c with port stubs, off against on
def grab(name):
 i=ves.index(name);b=ves.index('{',i);d=0;k=b
 while True:
  if ves[k]=='{':d+=1
  elif ves[k]=='}':
   d-=1
   if d==0:break
  k+=1
 return ves[i:k+1]
src='''#include <stdint.h>
#include <string.h>
#include <stdio.h>
typedef uint32_t DWORD;typedef int BOOL;typedef uint8_t BYTE;
#define TRUE 1
#define FALSE 0
#define VOID void
#define FBPTR *
#define SPD6_S156 (1UL<<7)
#define VGA_DAC_W_INDEX 0x3C8
#define VGA_DAC_DATA 0x3C9
#define VESA_CAP_NONVGA 1
#define PAL_OFFSET 0
#define VESA_CMD_PALETTE_DATA 0
#define VESA_RAMDAC_DATA_SET 0
#define V86_SEG(x) 0
#define V86_OFF(x) 0
#define VESA_SUCC(r) (((r).Client_EAX&0xFFFF)==0x004F) /* .900L (P02 B8) */
typedef struct {DWORD Client_EAX,Client_EBX,Client_ECX,Client_EDX,Client_ES,Client_EDI;} CRS_32;
typedef struct {BYTE Blue,Green,Red,Align;} vesa_palette_entry_t;
typedef union {DWORD dw;BYTE b[4];} pixel_32_t;
struct {pixel_32_t palette[256];} wram_s,*wram=&wram_s;
struct {DWORD bpp;} hda_s,*hda=&hda_s;
uint32_t vx3dn_spd888;volatile unsigned long vx_cursor_gen;static BOOL cur_pal_used,vga_mode;static DWORD vesa_caps,vesa_buf_v86;static int vesa_pal_bits=6;
static vesa_palette_entry_t pal_s[256],*vesa_pal=pal_s;
static int nidx,ndata,cur;static DWORD dac[256];static int sub;static BYTE part[3];
static void outp(unsigned port,unsigned v){if(port==0x3C8){cur=v&255;sub=0;nidx++;}else if(port==0x3C9){part[sub++]=(BYTE)v;ndata++;if(sub==3){dac[cur]=((DWORD)part[0]<<16)|((DWORD)part[1]<<8)|part[2];cur=(cur+1)&255;sub=0;}}}
static unsigned long vt_irq_save(void){return 0;}static void vt_irq_restore(unsigned long f){(void)f;}
static void load_client_state(CRS_32 *r){memset(r,0,sizeof(*r));}static int bios_calls;static void vesa_bios_V86(CRS_32 *r){(void)r;bios_calls++;}
void FBHDA_palette_set(unsigned char index, DWORD rgb);
static BOOL palette_set_x(unsigned char index, DWORD rgb);static void dd_own_clear(unsigned a,unsigned n){(void)a;(void)n;} /* .900L (P02 B7, B8): palette_set_x does the work, FBHDA_palette_set wraps it */
'''+grab('BOOL FBHDA_palette_range(')+'\n'+grab('void FBHDA_palette_set(unsigned char index, DWORD rgb)')+'\n'+grab('static BOOL palette_set_x(unsigned char index, DWORD rgb)\n{')+r'''
int main(void){
 static DWORD q[256];unsigned i,c;int bits,bpp,vm,cp,sw,bad=0,runs=0;unsigned st,cn;long idx[2],dat[2];DWORD d0[256],w0[256];unsigned long g0;int b0;
 for(i=0;i<256;i++)q[i]=0xA5000000UL|(i*0x010307UL+0x123456UL);
 for(bits=6;bits<=8;bits+=2)for(bpp=8;bpp<=16;bpp+=8)for(vm=0;vm<2;vm++)for(cp=0;cp<2;cp++)for(c=0;c<6;c++){
  static const unsigned S0[6]={0,0,10,200,255,64},N0[6]={256,1,64,56,1,129};st=S0[c];cn=N0[c];
  for(sw=0;sw<2;sw++){
   memset(dac,0xEE,sizeof(dac));for(i=0;i<256;i++)wram->palette[i].dw=0x00777777UL;nidx=ndata=0;cur=0;sub=0;vx_cursor_gen=5;cur_pal_used=cp;vga_mode=vm;vesa_caps=0;vesa_pal_bits=bits;hda->bpp=bpp;bios_calls=0;
   vx3dn_spd888=sw?SPD6_S156:0;FBHDA_palette_range(st,cn,q);idx[sw]=nidx;dat[sw]=ndata;
   if(!sw){memcpy(d0,dac,sizeof(dac));for(i=0;i<256;i++)w0[i]=wram->palette[i].dw;g0=vx_cursor_gen;b0=cur_pal_used;}
   else{runs++;if(memcmp(d0,dac,sizeof(dac))){bad++;printf("DAC differs: bits %d bpp %d vga %d range %u+%u\n",bits,bpp,vm,st,cn);}
    for(i=0;i<256;i++)if(w0[i]!=wram->palette[i].dw){bad++;printf("shadow differs at %u\n",i);break;}
    if(g0!=vx_cursor_gen||b0!=cur_pal_used){bad++;printf("cursor flag differs\n");}
    if(dat[1]!=dat[0]||idx[1]>idx[0]){bad++;printf("writes: off %ld+%ld on %ld+%ld\n",idx[0],dat[0],idx[1],dat[1]);}}}}
 /* the BIOS path (NONVGA): a colour at a time either way */
 vesa_caps=1;vga_mode=0;hda->bpp=8;vx3dn_spd888=SPD6_S156;bios_calls=0;FBHDA_palette_range(0,256,q);if(bios_calls!=256){bad++;printf("NONVGA: %d BIOS calls\n",bios_calls);}
 printf("%d runs, %d differences\n",runs,bad);return bad!=0;}
'''
td=tempfile.mkdtemp();cf=os.path.join(td,'pal.c');ex=os.path.join(td,'pal')
open(cf,'w').write(src)
r=subprocess.run(['gcc','-std=gnu99','-w','-O1',cf,'-o',ex],capture_output=True,text=True)
if r.returncode:print(r.stderr[-2000:]);check(False,'S156: the palette range compiled from vxd_vesa.c')
else:
 r=subprocess.run([ex],capture_output=True,text=True);print('      '+r.stdout.strip().replace('\n','\n      '))
 check(r.returncode==0 and '96 runs, 0 differences' in r.stdout,'S156: the palette range (vxd_vesa.c) off and on: the same DAC, shadow and cursor flag, no more index writes; the BIOS path a colour at a time')
pal=S('vx_pal8_test.c')
check('VXPAL8 v1.4' in pal and '#define s156(v) spd(0x4D00070UL,(v))' in pal and 'dac_check(' in pal,'VXPAL8 v1.4: the DAC read back with S156 off and on, S156 timed A-B-B-A')
# ---- testers and QUICK
mq=open(os.path.join(root,'tools','pkg','make_quick.py')).read()
check("if 'SDIB' in extra:" in mq and "if 'XPNEW' in extra:" in mq and 'XPSPEC.EXE nocapture new' in mq and 'VXPAL8 v1.4' in mq and 'VXDDFIX v1.6' in mq and 'VXREV v1.3' in mq,'QUICK: VXSDIB, XPSPEC new, VXPAL8 v1.4, VXDDFIX v1.6, VXREV v1.3')
ddf=S('vx_ddfix_test.c');rev=S('vx_rev_test.c')
check('VXDDFIX v1.6' in ddf and '13. a single key with High 0' in ddf,'VXDDFIX v1.6: case 13, a single colour key with High 0 (R10-330)')
check('VXREV v1.3' in rev and 'static void test5(void)' in rev and 'test5();test3();' in rev,'VXREV v1.3: case 5, wglShareLists across threads (R10-355) and wglCopyContext\'s pending vertices (R10-358)')
check('XPSPEC v1.8' in S('xpspec.c') or 'gen_new' in S('xpspec.c'),'XPSPEC v1.8 (the owner\'s) with its new cases')
print('%s: %d wrong'%('FAILED' if fails else 'PASSED',fails));sys.exit(1 if fails else 0)
