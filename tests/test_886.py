#!/usr/bin/env python3
"""test_886.py (.886): the speed items built into the fifth word for T886's overnight A/B (CRITIQUE_884 S91, S92, S94, S96, S106-S108;
CRITIQUE_R14C_884 S110-S112; PASSDOWN_884 P6 as S117), the 6c profile's own compare made cheap, cap_block's dead counter. Behaviour where the
host runs it (S117's index check and S92's box test against the old forms on random inputs), the rest by source; the kernels' bit-exactness
is tests/run.py's (test_tnl_asm_a / _ha, test_hal_asm2, test_s108).
  python3 tests/test_886.py     (exit 1 on a difference)"""
import ctypes as C,os,re,subprocess,sys,tempfile,random
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here)
fails=0
_FOLDED=('version:','switches: the fifth word on at boot','VXREG v4.30') # .887: the number moved on; S118-S122 joined the word (test_887.py)
_T887=re.compile(r'(switches|S(9[1-9]|1[01][0-9]|12[0-2])\b|S120-S122|S108|SPD885|VXREG v4\.(29|30|31))') # .888: T887's verdicts hard-coded (the fifth word gone; test_888.py)
def check(ok,name):
 global fails
 if not ok and _T887.match(name):print('gone  '+name+' (.888: T887\'s verdicts hard-coded; see test_888.py)');return
 if not ok and name.startswith(_FOLDED):print('gone  '+name+' (.887: see test_887.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
def NC(t):return re.sub(r'/\*.*?\*/','',re.sub(r'//[^\n]*','',t),flags=re.S)
bp=open(os.path.join(root,'build.py')).read();sp=S('vx_spd880.h');core=S('vx_d3d_core.c');dd=S('vx_ddraw.c');fl=S('vx855_flip.c');flh=S('vx855_flip.h')
hw=S('vx_native3d_hw.c');vxd=S('vx_native3d_vxd.c');soa=S('vx_d3d_tnl_soa.inc');tnl=S('vx_d3d_tnl.inc');span=S('vx_d3d_span.inc');reg=S('vx_reg_test.c')
ssep=S('vxgl_ssepass.c','gl');tris=S('vxgl_tris.c','gl');fk=S('vxgl_fuse_k.inc','gl');fu=S('vxgl_fuse.c','gl');asm=S('vx_tnl_sse.asm');hasm=S('vx_hal_sse.asm');ta=open(os.path.join(root,'tools','tnl_asm.py')).read()

check("DRV_VER_BUILD=886" in bp and "DRV_VER_BUILD=885" not in bp and all('10.886.0.0' in open(os.path.join(root,'driver',f),encoding='latin-1').read() for f in os.listdir(os.path.join(root,'driver')) if f.upper().endswith('.INF')),'version: build 886 in build.py and every INF')
NEW=(91,92,94,96,106,107,108,110,111,112,117);OLD=(93,95,97,98,99,100,101,104,105,109,114,115,116)
bits=0
for k in NEW+OLD:bits|=1<<(k-91)
check(all(re.search(r'#define SPD5_S%d\s+SPD5_BIT\(%d\)'%(k,k),sp) for k in NEW+OLD) and all('SPD5_S%d|'%k in sp or 'SPD5_S%d)'%k in sp for k in NEW+OLD),'switches: the fifth word names .885\'s 13 items and .886\'s 11, every one in SPD5_ALL')
lib=C.CDLL(os.path.join(here,'core.so'))
def _u32(n):
 try:return C.c_uint32.in_dll(lib,n).value
 except ValueError:return None # .888: the fifth word gone
check(_u32('vx_d3d_spd885')==bits and _u32('vx3dn_spd885')==bits,'switches: the fifth word on at boot in the core and the VxD (%X)'%bits)
check(all('{"S%d",0x%XUL,1,'%(k,0x4C00000+((k-91)<<4)) in reg for k in NEW+OLD) and 'VXREG v4.30 AB' in reg,'VXREG v4.30: AB rows SPD885 and the 24 items, each its BC code')

# ---- the profile's own compare (T884 6c: template_build +30 / +70 were the profiler's REPE CMPSB)
tb=core[core.index('static uint32_t template_build(vx_d3d_context *c,const vx_d3d_services *sv,int validate) {'):];tb=tb[:tb.index('\n}\n')]
check('memcmp' not in NC(tb) and 'if(!rsd&&!tsd)vx_d3d_tprof[7]++;else if(!rsd&&!tso)vx_d3d_tprof[6]++;' in tb,'profile: template_build\'s state compare one pass by words (no memcmp), the same counts')

# ---- S110, S111, S112
check('static volatile LONG lks_live;' in dd and 'if(lks_n[i])lks_live--;lks_n[i]=0;' in dd and 'lks_live++;lks_n[i]=LKS_INIT;' in dd and 'if(SPD5_ON(SPD5_S110)&&!lks_live)return 1;' in dd,'S110: Unlock skips the layout table when no slot is in use (the count kept under the table lock)')
check('#define VXF_FL_BUSYTEST 0x40000000UL' in flh and '#define VXF_BUSY 5' in flh and '#define VXF_R_ACC 14' in flh,'S111: the flags, the answer and the reply word')
check('qc.flags&=~VXF_FL_BUSYTEST;' in fl and 'if(fl_pend&&(!(fg&8UL)||((fg>>24)&15UL)>1UL||fl_blank2||fl_iga2))' in fl and 'r[VXF_R_ACC]=VX2D_access(3);' in fl,'S111 (VxD): FRONT\'s test and the DONOTWAIT rule under the flip lock; the marker not passed to flip_to; the engine state in FRONT\'s reply')
check('p->dwFlags|(s111?VXF_FL_BUSYTEST:0UL)' in dd and 'if(s111&&r[VXF_R_RESULT]==VXF_BUSY){vx_flip_seen[6]++;p->ddRVal=DDERR_WASSTILLDRAWING;' in dd and 's111?VXF_FL_ACC:0UL' in dd and 'if(r[VXF_R_ACC]==VX2D_LOST)p->ddRVal=DDERR_SURFACELOST;' in dd,'S111 (HAL): one call per DONOTWAIT flip and per GetFlipStatus poll')
check('if(SPD5_ON(SPD5_S112)){m.np=0;m.no=0;m.ovf=0;}else memset(&m,0,sizeof(m));' in core,'S112: compose_multi clears its counters only')
# ---- S106, S107, S108 (the kernels; bit for bit: tests/run.py)
check('_vxs_conv2 proc near' in hasm and 'vxs_conv2(f)' in span and 'SPD5_ON(SPD5_S106)' in span,'S106: _vxs_conv2 built (tools/hal_asm.py CONV2) and chosen by the switch')
check(all(('_tnq_%s proc near'%n) in asm for n in ('cull3','ixmap3','packs3','packv3')) and 'tnq_cull3(tnkp);else tnq_cull2(tnkp);' in tnl and 'tnq_packv3(' in tnl and 'tnq_packs3(' in tnl and 'tnq_ixmap3(' in tnl,'S108: the four clang kernels built and chosen by the switch')
# (.888: the S107 and S117 kernels and their host runs gone (T887 losses); S92's old box_test gone (S92 kept: box_test_k alone))
# ---- S91, S94, S96 (GL)
check('uint32_t mxheld;' in fk and 'const uint32_t h=f->mxheld;' in fk and 'f->mxheld=SPD5_ON(SPD5_S91)&&vxgl_mx_held;' in fu,'S91: the fused kernel reads and writes MXCSR not at all when the pipeline holds 1F80 (one body)')
check('const GLuint vn=SPD5_ON(SPD5_S94)?n:4U;' in ssep and 'if(SPD5_ON(SPD5_S94))em&=(1U<<n)-1U;' in ssep,'S94: no spot or shine work for lanes past n')
check('VXGL_SURF_NE(&c->core.target,&c->fb->sfront)' in tris and 'const int h1=in->size>1,h3=in->size>3;' in tris and 'const GLfloat sa=c->tex_xf[s].sa' in tris and 'a0n=SPD5_ON(SPD5_S96)' in tris,'S96: the front compare by words, the coordinate stages\' tests out of the loops, the smooth-line alpha from a used vertex')
# ---- dead code
cb=vxd[vxd.index('static void cap_block('):]
cb=cb[:cb.index('\n}\n')]
check(not re.search(r'[^a-z_0-9]n\s*(=|\+\+)',NC(cb)),'S113 #3: cap_block\'s n (counted, never read) deleted')
print('test_886: %d failure(s)'%fails);sys.exit(1 if fails else 0)
