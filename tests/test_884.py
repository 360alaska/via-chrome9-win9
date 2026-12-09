#!/usr/bin/env python3
"""test_884.py (.884): T883's results. S88 and S90 hard-coded (wins on both boards), S85 / S87 / S89 still live (ABEACH timed 21 of the
group's 27 rows: GRID AB now times every scene); VXDX8's four-stage cases in every run; COMBO.BAT made from QUICK's own list; R10-195's
remainder (the ICD's switches no tester sets folded); VXTLP GRID 6C and the 6c profile step.
  python3 tests/test_884.py     (exit 1 on a difference)"""
import ctypes as C,os,re,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here)
fails=0
_FOLDED=('version:','switches:','S88 hard-coded: the screen','VXREG v4.28','review: QueryPhases 1086') # .885: 1086 is VX_F_STAGES; the fourth word gone (S85 / S87 hard-coded, S89 dumped; test_885.py)
def check(ok,name):
 global fails
 if not ok and name.startswith(_FOLDED):print('gone  '+name+' (.885: see test_885.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
def NC(t):return re.sub(r'/\*.*?\*/','',re.sub(r'//[^\n]*','',t),flags=re.S)
hal=S('vx_d3d_hal.c');vxd=S('vx_native3d_vxd.c');ves=S('vxd_vesa.c');vm=S('vxd_main.c');hw=S('vx_native3d_hw.c');sp=S('vx_spd880.h');reg=S('vx_reg_test.c')
tlp=S('vx_tlp_test.c');x8=S('vx_dx8_test.c');mq=open(os.path.join(root,'tools','pkg','make_quick.py')).read();bp=open(os.path.join(root,'build.py')).read()

check("DRV_VER_BUILD=884" in bp and all('10.884.0.0' in open(os.path.join(root,'driver',f),encoding='latin-1').read() for f in os.listdir(os.path.join(root,'driver')) if f.upper().endswith('.INF')),'version: build 884 in build.py and every INF')

# ---- S88, S90 hard-coded; S85, S87, S89 live
lib=C.CDLL(os.path.join(here,'core.so'))
check(hasattr(lib,'vx3dn_spd883') and C.c_uint32.in_dll(lib,'vx3dn_spd883').value==0x15 and 'uint32_t vx3dn_spd883=0x15UL;' in hw,'switches: the VxD\'s word at boot 0x15 (S85, S87, S89)')
check('#define SPD3_ALL 0x15UL' in sp and 'SPD3_S88' not in NC(sp+vxd+ves+hal) and 'SPD3_S90' not in NC(sp+vxd+ves+hal),'switches: S88 and S90 gone from the word')
check('if(!excluded&&!(geo_k&&ex_hdr_ok))' in vxd,'S88 hard-coded: the exclusion test skipped for the last checked target')
check('off < hda->surface + hda->stride && hda->surface < off + bytes;' in ves and 'vx3dn_spd883' not in ves,'S88 hard-coded: the screen\'s bytes as hda->stride')
check('dp2_s90' not in hal and 's90' not in NC(hal) and 'const DWORD now=GetTickCount();' in hal and 'in.vertices=0;in.vertex_bytes=0;in.vertex_count=0;' in hal and 'if(!vx_d3d_held())hold_mark_ids(dp2_me,dp2_tid);' in hal,'S90 hard-coded: one tick reading, the deferred fields alone, the IDs read once')
check('vx3dn_spd883=(i&1UL)?0x15UL:0UL' in vm and '!(((i>>16)&15UL)&1UL)' in vm,'switches: BC 47A000x sets 0x15; 4B000x answers bits 0, 2, 4 only')
check('"S88"' not in reg and '"S90"' not in reg and '"S86"' not in reg and all('"S%d"'%k in reg for k in (85,87,89)) and 'VXREG v4.28 AB' in reg,'VXREG v4.28: rows SPD883, S85, S87, S89')

# ---- VXTLP v1.66: GRID AB every scene; GRID 6C
m=re.search(r'for\(g_mode=(.*?)\{',tlp)
check('g_ab?g_mode+1:g_mode==1?4:g_mode==4?7:g_mode+1' in tlp,'VXTLP v1.66: GRID AB steps through every scene (6c, 6d, 6f, 6g too)')
check('strstr(args(),"6C")?2:' in tlp and 'g_mode=strstr(args(),"6M")?13:strstr(args(),"6C")||' in tlp,'VXTLP v1.66: GRID 6C runs 6c alone')
def steps(mode):
 sc=[];g=0
 while g<13:
  sc.append(g);g=g+1 if mode=='ab' else (4 if g==1 else 7 if g==4 else g+1)
 return sc
check(steps('ab')==list(range(13)) and len(steps('grid'))==9,'the GRID AB order is every scene 0-12 (13 a device: 26 rows, plus HarborBench\'s three = 29), plain GRID 9 as before')

# ---- VXDX8 v2.49
gen=x8[x8.index('at("plain draws");t_plain();'):];gen=gen[:gen.index('\n }\n')]
check('t_ff4();t_ff4m();' in gen and 't_ff4m(); /* v2.48' not in x8[x8.index('static void t_ps(void) {'):x8.index('static void t_ps(void) {')+40000],'VXDX8 v2.49: the four-stage cases in the general run, not in t_ps')

# ---- COMBO from QUICK's list; make_quick's :FULL; the 6c profile step
check(" sh=SH and not x.endswith(':FULL')" in mq and "'start /w VXTLP.EXE GRID AB' if sh else" in mq and "'HB_AB.INI' if sh else" in mq,'make_quick: AB:<name>:FULL keeps the long rounds in a short run')
check("if '6CPROF' in extra:" in mq and 'VXTLP.EXE GRID 6C HW' in mq and 'PROF6C.TXT' in mq,'make_quick: 6CPROF, VXD3DMON on VXTLP 6c (hardware T&L)')
d=tempfile.mkdtemp();MQ=os.path.join(root,'tools','pkg','make_quick.py')
QI=['PROFV','AB:SPD883','GL','DX8','DDFIX','FLIPF','ALTTAB','GDI','VSYNC','GLMEM','6CPROF'];ABI=['AB:S85','AB:S87','AB:S89']
r1=subprocess.run([sys.executable,MQ,'884',os.path.join(d,'Q.BAT')]+QI,capture_output=True)
r2=subprocess.run([sys.executable,MQ,'884',os.path.join(d,'C.BAT')]+[x+':FULL' if x.startswith('AB:') else x for x in QI]+['ABSHORT']+ABI,capture_output=True)
if r1.returncode or r2.returncode:check(False,'make_quick ran (%r %r)'%(r1.stderr[-300:],r2.stderr[-300:]))
else:
 q=open(os.path.join(d,'Q.BAT'),encoding='latin-1').read();c=open(os.path.join(d,'C.BAT'),encoding='latin-1').read()
 qs=re.findall(r'^echo (.+?)>> T884\\STEPS\.TXT',q,re.M);cs=re.findall(r'^echo (.+?)>> T884\\STEPS\.TXT',c,re.M)
 miss=[x for x in qs if x not in cs]
 check(not miss,'COMBO has every QUICK step %s'%(miss or ''))
 check('VXGLMEM.EXE' in c and 'GRID 6C HW' in c,'COMBO runs VXGLMEM (T883: left out) and the 6c profile')
 check(c.count('start /w VXTLP.EXE GRID AB')==12 and 'AB_SPD883' in c and c.count('goto abdone')==4,'COMBO: the group A/B at full rounds, S85 / S87 / S89 in short rounds (4 rounds each), each skipped when done')

# ---- R10-195: the ICD's switches no tester sets, folded
gone=['vxgl_gl_lines','vxgl_gl_points','vxgl_gl_blendenv','vxgl_gl_qvertex','vxgl_gl_longmip','vxgl_gl_unitmip','vxgl_gl_border','vxgl_gl_lerp','vxgl_gl_blendop','vxgl_gl_npot','vxgl_gl_fxt1','vxgl_gl_depthtex','vxgl_gl_ctable','vxgl_gl_dot3rgb','vxgl_gl_cubemip','vxgl_ssepass_outside','vxgl_gl_combine','vxgl_gl_cube','vxgl_gl_projected','vxgl_gl_logicop','vxgl_gl_colormask','vxgl_gl_wide']
allgl=''
for f in os.listdir(os.path.join(root,'gl')):
 if f.endswith(('.c','.h')):allgl+=open(os.path.join(root,'gl',f),encoding='latin-1').read()
left=[v for v in gone if re.search(r'\b%s\b'%v,NC(allgl))]
check(not left,'R10-195: 22 switches folded (no tester sets them) %s'%(left or ''))
tx=S('vxgl_tex.c','gl');st=S('vxgl_state.c','gl')
check('c->gl.Extensions.TDFX_texture_compression_FXT1=GL_TRUE;' in S('vxgl_mesa.c','gl') and ' c->wide_point=ps;}' in st and 'if(op<16){' in st,'R10-195: FXT1 offered, wide points and logic ops on the engine without their switches')
# ---- the reviews of .884
check('if(caps[37]>=4&&caps[38]>=4){' in x8 and 'skip("14 four stages (t_ff4, t_ff4m)"' in x8,'review: VXDX8\'s four-stage cases only where four stages are offered (else not run, counted)')
check('{extern uint32_t vx_d3d_ps_on;out[1086]=vx_d3d_ps_on?1:0;}' in hal,'review: QueryPhases 1086 the real offer (four stages only with pixel shaders on)')
check('for(i=0;i<VB->PrimitiveCount;i++){GLenum m=VB->Primitive[i].mode;\n  }' not in tx and 'fb_why_draws[12]' in S('vxgl.h','gl') and 'for(k=0;k<12;k++)if(c->fall_why' in S('vxgl_tris.c','gl'),'review: the empty loop gone; fall_why bit 11 named and counted')
check('VXGL_FB_COLORMASK' not in NC(st),'review: VXGL_FB_COLORMASK no longer cleared or counted (retired)')
check('VXREG v4.28 (driver .884)' in reg,'review: VXREG\'s log header names .884')
print('test_884: %d failure(s)'%fails)
sys.exit(1 if fails else 0)
