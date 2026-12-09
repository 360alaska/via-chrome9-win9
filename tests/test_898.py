#!/usr/bin/env python3
"""test_898.py (.898): R16 partial 5 (an outside review, S02 / V02-V05 on .890), checked against .897.
S02 #1: plan_bytes counts a copy as it is laid out (rows of 32 bytes at least, each level at a 256-byte boundary, a 3D texture's slices at
level 0), so the eviction makes the room the allocation needs; compared here with vxgl_texmem_layout over many shapes. S02 #2: a depth
texture and an ATI shader's textures are planned with the magnification filter (swrast samples them with it throughout), so a linear
minification filter no longer sends a bordered depth texture to software. S159 (live A/B, bit 10): the fused GL kernel's window position
by one packed multiply and add, and a byte colour by one load and a byte swap: two more entries (S159, S158 + S159);
tests/gl_fuse_emu.py (the suite) runs all four entries' bytes against their C and each C build against the kernel as it was.
Checked, not taken: S02 #3 (the stage's address is 3 for a mirrored copy: tss 13 / 14 take pl.padS / padT first), S02 #4 (a fragment
program has at most 3 stages: the compiler's search stops at 3), the ceil and colour-table speed-ups (a state change's work, no hot path),
norm3 by rsqrtss, the fog and spot interpolation in single precision and 1 / w by rcpss (not Mesa's arithmetic: not bit-exact).
python3 tests/test_898.py     (exit 1 on a difference)"""
import re,os,sys,subprocess,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP899=['version: build 898', 'the sixth word: S159 on bit 10', "the emulated VxD's word 0x790", 'VXREG v4.42', 'S159: the generator builds four', 'S159: gl/vxgl_fuse_k.asm holds the four', 'S159: the ICD (and the host) pick the entry by bits 9 and 10', 'S159: the emulator runs all four', 'S158 / S159 in the bytes'] # .899 (T897 on all three boards: S146, S155-S157 fixed on, S158 deleted; the build, the word, VXREG, VXPAL8 and the kernel's entries moved on): test_899.py
_SUP900A=["S159: the kernel C's packed viewport"] # .900A (T899: S159 deleted): test_900a.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900A) and "'-DDRV_VER_LETTER=" in open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read():
  print('gone  '+name+' (.900A: see test_900a.py)');return
 if any(name.startswith(x) for x in _SUP899) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=899:
  print('gone  '+name+' (.899: see test_899.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=R('build.py')
check('DRV_VER_BUILD=898' in bp and 'DRV_VER_BUILD=897' not in bp and '10.898.0.0' in R('src','res','vx85598.inf'),'version: build 898 in build.py and the INF source')
sp=nc(R('src','vx_spd880.h'))
check('#define SPD6_S159 (1UL<<10)' in sp and '#define SPD6_ALL (SPD6_S155|SPD6_S156|SPD6_S157|SPD6_S158|SPD6_S159)' in sp,'the sixth word: S159 on bit 10, every live item on at boot (0x790)')
check("getattr(self,'spd888',0x790)" in R('verification','directdraw.py') and 'assert w0==0x790' in R('verification','d3d_callbacks.py'),'the emulated VxD\'s word 0x790')
reg=R('src','vx_reg_test.c')
check('VXREG v4.42' in reg and '{"S159",0x4D000A0UL,1,' in reg and '{"S158",0x4D00090UL,1,' in reg,'VXREG v4.42: AB S159 (BC 4D00A0x)')
# S02 #1: plan_bytes against the layout, compiled from today's source
tx=R('gl','vxgl_tex.c')
pb=re.search(r'static uint32_t plan_bytes\(const vxgl_plan \*pl\) \{.*?\n\}',tx,re.S);ly=re.search(r'uint32_t vxgl_texmem_layout\(vxgl_texmem \*m\) \{.*?\n\}',tx,re.S)
check(pb is not None and ly is not None and '(sz+255U)&~255U' in pb.group(0),'S02 #1: plan_bytes rounds each level to 256 bytes and its rows to 32')
if pb and ly:
 src=r'''#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef unsigned GLuint;
enum {VX3DN_TEX_XRGB8888=1,VX3DN_TEX_ARGB8888=2,VX3DN_TEX_RGB565=3,VX3DN_TEX_DXT1=10,VX3DN_TEX_DXT3=11,VX3DN_TEX_DXT5=12};
#define VXGL_TEXLEVELS 12
typedef struct {GLuint w,h,levels,fmt,vol,sd;} vxgl_plan;
typedef struct {GLuint w,h,levels,format,depth;uint32_t rel[VXGL_TEXLEVELS],pitch[VXGL_TEXLEVELS],slice;} vxgl_texmem;
'''+pb.group(0)+'\n'+ly.group(0)+r'''
int main(void){int bad=0,n=0;GLuint w,h,l,f,v;const GLuint fm[3]={VX3DN_TEX_XRGB8888,VX3DN_TEX_ARGB8888,VX3DN_TEX_RGB565};
 for(w=1;w<=1024;w*=2)for(h=1;h<=1024;h*=2)for(f=0;f<3;f++)for(v=0;v<2;v++){GLuint full=1,d=w>h?w:h;while(d>1){d>>=1;full++;}
  for(l=1;l<=full&&l<=VXGL_TEXLEVELS;l++){vxgl_plan p;vxgl_texmem m;memset(&p,0,sizeof p);memset(&m,0,sizeof m);
   p.w=w;p.h=h;p.levels=l;p.fmt=fm[f];p.vol=v;p.sd=v?4:1;m.w=w;m.h=h;m.levels=l;m.format=fm[f];m.depth=p.sd;
   n++;if(plan_bytes(&p)<vxgl_texmem_layout(&m)){if(bad++<5)printf("short: %ux%u %u levels fmt %u vol %u: %u < %u\n",w,h,l,fm[f],v,plan_bytes(&p),vxgl_texmem_layout(&m));}}}
 /* .898: a DXT1 1x1 level and an 8x8 DXT1 chain: 256 a level (the allocation's boundary) */
 {vxgl_plan p;memset(&p,0,sizeof p);p.w=p.h=1;p.levels=1;p.fmt=VX3DN_TEX_DXT1;p.sd=1;if(plan_bytes(&p)!=256){bad++;printf("1x1 DXT1: %u\n",plan_bytes(&p));}
  p.w=p.h=8;p.levels=4;if(plan_bytes(&p)!=1024){bad++;printf("8x8 DXT1 chain: %u\n",plan_bytes(&p));}}
 /* 1x1 ARGB, one level: 256 bytes (it was counted 4) */
 {vxgl_plan p;memset(&p,0,sizeof p);p.w=p.h=1;p.levels=1;p.fmt=VX3DN_TEX_ARGB8888;p.sd=1;if(plan_bytes(&p)!=256){bad++;printf("1x1: %u\n",plan_bytes(&p));}}
 printf("%d shapes, %d short\n",n,bad);return bad!=0;}
'''
 td=tempfile.mkdtemp();cf=os.path.join(td,'p.c');ex=os.path.join(td,'p');open(cf,'w').write(src)
 r=subprocess.run(['gcc','-w',cf,'-o',ex],capture_output=True,text=True)
 r2=subprocess.run([ex],capture_output=True,text=True) if r.returncode==0 else None
 check(r2 is not None and r2.returncode==0,'S02 #1: no shape counted short of its layout, a 1x1 level 256 bytes (%s)'%((r2.stdout.strip()[-80:]) if r2 else r.stderr[-200:]))
# S02 #2
check(' if(depth)pl->mm=2;' in tx and 'if(c->fp_ati){first=0;lastl=0;pl->mm=2;}' in tx,'S02 #2: a depth texture and an ATI shader\'s textures planned with the magnification filter')
check('if(pl.dmode||c->fp_ati){tss[stage][17]=tss[stage][16];tss[stage][18]=1;}' in tx and 'tss[stage][13]=pl.padS?3:address(t->WrapS)' in tx,
      'S02 #2 / #3 (checked): the stage samples them with MAG; a mirrored copy\'s address is the clamp (3)')
fp=R('gl','vxgl_fp.c')
check('for(s=ntx;s<=3;s++) {' in fp and 'uint32_t fp_ops[3][10]' in R('gl','vxgl.h'),'S02 #4 (checked): a fragment program is matched in at most 3 stages, the size of fp_ops')
# S159
k=R('gl','vxgl_fuse_k.inc');fu=R('gl','vxgl_fuse.c');ga=R('tools','gl_fuse_asm.py');asm=R('gl','vxgl_fuse_k.asm')
check('#define K_VP4(P,OUT) {_mm_storeu_ps(OUT,_mm_add_ps(_mm_mul_ps(_mm_loadu_ps(P),s4v_),t4v_));K_COPY1((OUT)+3,(P)+3);}' in k and 'x_=__builtin_bswap32(x_);cw=(x_>>8)|(x_<<24);' in k
      and k.count('K_VP4(p_,of_);')==2,'S159: the kernel C\'s packed viewport (unlit and lit plain loops) and one-load colour, under VXK_S159 (SSE builds only)')
check("(['-DVXK_S159'], ENTRY + '_s159', 'vxk_k159')" in ga and "(['-DVXK_S158', '-DVXK_S159'], ENTRY + '_s158_159', 'vxk_k158159')" in ga,'S159: the generator builds four entries')
procs={}
for m in re.finditer(r'\n(_\w+) proc near\n(.*?)\n\1 endp',asm,re.S):procs[m.group(1)]=m.group(2)
names=['_vxgl_fuse_kernel','_vxgl_fuse_kernel_s158','_vxgl_fuse_kernel_s159','_vxgl_fuse_kernel_s158_159']
check(all(n in procs for n in names),'S159: gl/vxgl_fuse_k.asm holds the four entries')
if all(n in procs for n in names):
 dv=[len(re.findall(r'; divss\b',procs[n])) for n in names];bs=[procs[n].count('; bswap') for n in names]
 check(dv[1]<dv[0] and dv[3]<dv[2] and bs[0]==0 and bs[1]==0 and bs[2]>0 and bs[3]>0,'S158 / S159 in the bytes: fewer divss with S158 (%s), bswap only with S159 (%s)'%(dv,bs))
check('static const fuse_kfn fuse_k[4]={vxgl_fuse_kernel,vxgl_fuse_kernel_s158,vxgl_fuse_kernel_s159,vxgl_fuse_kernel_s158_159};' in fu
      and '#define FUSE_FAST(f) fuse_k[(SPD6_ON(SPD6_S158)?1:0)|(SPD6_ON(SPD6_S159)?2:0)](f)' in fu and 'r=k==0?vxkf_run(f):k==1?vxks_run(f):k==2?vxkt_run(f):vxku_run(f);' in fu,
      'S159: the ICD (and the host) pick the entry by bits 9 and 10')
emu=R('tests','gl_fuse_emu.py')
check("('_vxgl_fuse_kernel_s158_159', '158_159')" in emu and "(3, 'S158 + S159')" in emu,'S159: the emulator runs all four entries and compares each C build with the kernel as it was')
r=subprocess.run([sys.executable,os.path.join(root,'tools','gl_fuse_asm.py'),'--check'],capture_output=True,text=True)
check(r.returncode==0,'gl/vxgl_fuse_k.asm is what clang makes of the C now (%s)'%r.stdout.strip()[-80:])
print('%s: %d wrong'%('FAILED' if fails else 'PASSED',fails));sys.exit(1 if fails else 0)
