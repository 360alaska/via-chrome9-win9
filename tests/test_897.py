#!/usr/bin/env python3
"""test_897.py (.897): CRITIQUE_R16D_896 (the R16 an outside review batch, reviewed on .890). R10-370: Mesa's scissor box adds X + Width (and
Y + Height) in 64 bits (glScissor(1, 1, INT_MAX, INT_MAX) gave a negative edge: nothing drawn); the fixed lines are compiled here and run on
the overflowing boxes. R10-372: the exclusive-mode refusal arm answers all 16 bytes it says it wrote. R10-373: a host-bridge read of all
ones decodes as no size (not 512 MB). R10-371 (checked, not a bug): a padded copy never has a level past 0 (the plan sends a padded
mipmapped texture to software first). S158 (live A/B, bit 9): the fused GL kernel with 1 / kc made once a bind, the eye vector normalised
once a vertex (only with a local viewer and specular), the clipped store as the translation: a second entry built from the same C
(tools/gl_fuse_asm.py), picked by the bit; tests/gl_fuse_emu.py (the suite) runs both entries' bytes against their C and the two C builds
against each other. VXGL v6.7 checks R10-370 on the board; VXREG v4.41 has AB S158.
python3 tests/test_897.py     (exit 1 on a difference)"""
import re,os,sys,subprocess,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP898=['version: build 897','the sixth word: S158 on bit 9','the emulated VxD\'s word 0x390','S158: the bind makes 1 / kc','S158: tools/gl_fuse_asm.py builds both','S158: the second entry makes fewer'] # .898: S159 (bit 10) and two more entries: test_898.py
_SUP899=['VXREG v4.41', "S158: the kernel C's three changes", 'S158: the emulator runs both entries']  # .899 (T897 on all three boards: S146, S155-S157 fixed on, S158 deleted; the build, the word, VXREG, VXPAL8 and the kernel's entries moved on): test_899.py
_SUP900L=('R10-372:',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 if any(name.startswith(x) for x in _SUP899) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=899:
  print('gone  '+name+' (.899: see test_899.py)');return
 if any(name.startswith(x) for x in _SUP898) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=898:
  print('gone  '+name+' (.898: see test_898.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=R('build.py')
check('DRV_VER_BUILD=897' in bp and 'DRV_VER_BUILD=896' not in bp and '10.897.0.0' in R('src','res','vx85598.inf'),'version: build 897 in build.py and the INF source')
sp=nc(R('src','vx_spd880.h'))
check('#define SPD6_S158 (1UL<<9)' in sp and '#define SPD6_ALL (SPD6_S155|SPD6_S156|SPD6_S157|SPD6_S158)' in sp,'the sixth word: S158 on bit 9, every live item on at boot (0x390)')
check("getattr(self,'spd888',0x390)" in R('verification','directdraw.py') and 'assert w0==0x390' in R('verification','d3d_callbacks.py'),'the emulated VxD\'s word 0x390')
reg=R('src','vx_reg_test.c')
check('VXREG v4.41' in reg and '{"S158",0x4D00090UL,1,' in reg and '{"S155",0x4D00040UL' in reg and '{"S157",0x4D00080UL' in reg,'VXREG v4.41: AB S158 (BC 4D0090x)')
# R10-370: the fixed lines of Mesa's framebuffer.c, compiled and run on overflowing boxes
fb=R('gl','mesa','src','mesa','main','framebuffer.c')
m=re.search(r'   if \(ctx->Scissor\.Enabled\) \{\n(.*?)      /\* finally, check for empty region \*/',fb,re.S)
check(m is not None and '(long long)ctx->Scissor.X + ctx->Scissor.Width < buffer->_Xmax' in fb and '(long long)ctx->Scissor.Y + ctx->Scissor.Height < buffer->_Ymax' in fb,
      'R10-370: Mesa adds the scissor\'s right and bottom edges in 64 bits')
if m:
 src=r'''#include <stdio.h>
#include <limits.h>
struct {struct {int Enabled,X,Y,Width,Height;} Scissor;} c,*ctx=&c;struct {int _Xmin,_Ymin,_Xmax,_Ymax;} b,*buffer=&b;
static void box(int x,int y,int w,int h){c.Scissor.Enabled=1;c.Scissor.X=x;c.Scissor.Y=y;c.Scissor.Width=w;c.Scissor.Height=h;b._Xmin=0;b._Ymin=0;b._Xmax=256;b._Ymax=256;
 if(1){
'''+m.group(1)+r'''
 }}
int main(void){int bad=0;
 box(1,1,INT_MAX,INT_MAX);bad|=!(b._Xmin==1&&b._Ymin==1&&b._Xmax==256&&b._Ymax==256);
 box(0,0,INT_MAX,INT_MAX);bad|=!(b._Xmin==0&&b._Xmax==256&&b._Ymax==256);
 box(30,40,100,90);bad|=!(b._Xmin==30&&b._Ymin==40&&b._Xmax==130&&b._Ymax==130);
 box(-2147483000,10,256,256);bad|=!(b._Xmax<0);
 box(200,250,INT_MAX,10);bad|=!(b._Xmin==200&&b._Xmax==256&&b._Ymax==256);
 printf("%s\n",bad?"WRONG":"ok");return bad;}
'''
 td=tempfile.mkdtemp();cf=os.path.join(td,'s.c');ex=os.path.join(td,'s');open(cf,'w').write(src)
 r=subprocess.run(['gcc','-w','-fwrapv',cf,'-o',ex],capture_output=True,text=True)
 r2=subprocess.run([ex],capture_output=True,text=True) if r.returncode==0 else None
 check(r2 is not None and r2.returncode==0,'R10-370: (1, 1, INT_MAX, INT_MAX) keeps the window\'s right and top edges; an ordinary box and a far-left one as before%s'%('' if r.returncode==0 else ' ('+r.stderr[-300:]+')'))
gt=R('src','vx_gl_test.c')
check('VXGL v6.7 (driver .897)' in gt and 'glScissor(1,1,0x7FFFFFFF,0x7FFFFFFF)' in gt and 'if(sb&&which!=1)failures++;' in gt,'R10-370: VXGL v6.7 checks the clear through the INT_MAX box on the board (the ICD with and without the engine)')
# R10-372, R10-373
vm=R('src','vxd_main.c')
check('if(cmd==0xFFFFFD20UL){refuse_once=1;vx_inj_proc[0]=params->tagProcess;outBuf[0]=1;outBuf[1]=outBuf[2]=outBuf[3]=0;*(DWORD*)params->lpcbBytesReturned=16;return 0;}' in vm,
      'R10-372: the refusal arm writes the 16 bytes it answers')
vb=R('src','vx855_vbe_init.inc')
check("chip_n=hb==0xFFFFFFFFUL?0UL:(hb>>12)&7UL;" in vb and 'const DWORD hb=VX_pci_read(0x80000300UL,0xA0);' in vb,'R10-373: a host-bridge read of all ones gives no size (VBE\'s TotalMemory stands)')
dec=lambda hb:(0 if hb==0xFFFFFFFF else (hb>>12)&7)
check(dec(0xFFFFFFFF)==0 and dec(0x00003000)==3 and dec(0x00007000)==7,'R10-373: the decode (all ones 0; 3 and 7 as before)')
# R10-371: the plan's guarantee that fill_level relies on
tx=R('gl','vxgl_tex.c')
check(re.search(r'if\(pl->padS\|\|pl->padT\|\|rect\)\{\n   if\(mip\|\|cube\|\|vol\)PREPSW;',tx) is not None and 'R10-371' in tx,'R10-371 (checked): a padded texture with a mip filter goes to software in the plan, so a padded copy has only level 0')
# S158
k=R('gl','vxgl_fuse_k.inc');fu=R('gl','vxgl_fuse.c');ga=R('tools','gl_fuse_asm.py');asm=R('gl','vxgl_fuse_k.asm')
check(' float kc_rcp;' in k and 'a=l->kc_rcp;' in k and 'K_HV' in k and '#define K_FOLD0(OUT) _mm_storeu_ps(OUT,t4_)' in k and '#define VXK_ENTRY vxgl_fuse_kernel_s158' in k,
      'S158: the kernel C\'s three changes under VXK_S158 (1 / kc from the bind, the eye vector once a vertex, the clipped store)')
check("l->kc_rcp=l->kc==1.0F?1.0F:1.0F/l->kc;" in fu and '#define FUSE_FAST(f) (SPD6_ON(SPD6_S158)?vxgl_fuse_kernel_s158(f):vxgl_fuse_kernel(f))' in fu and 'r=SPD6_ON(SPD6_S158)?vxks_run(f):vxkf_run(f);' in fu,
      'S158: the bind makes 1 / kc; the ICD (and the host) pick the entry by bit 9')
check("VARIANTS = [([], ENTRY, 'vxk_k'), (['-DVXK_S158'], ENTRY + '_s158', 'vxk_k158')]" in ga and '_vxgl_fuse_kernel proc near' in asm and '_vxgl_fuse_kernel_s158 proc near' in asm,
      'S158: tools/gl_fuse_asm.py builds both entries into gl/vxgl_fuse_k.asm')
a,b=(asm.split('_vxgl_fuse_kernel_s158 proc near')+[''])[:2] # .899: S158's entry gone (the check is handed over)
check(len(re.findall(r'; divss\b',b))<len(re.findall(r'; divss\b',a)),'S158: the second entry makes fewer divisions (%d against %d)'%(len(re.findall(r'; divss\b',b)),len(re.findall(r'; divss\b',a))))
emu=R('tests','gl_fuse_emu.py');gc=R('tests','gl_fuse_cases.c')
check("('_vxgl_fuse_kernel_s158', '158')" in emu and 'the two builds of the C give the same bytes' in emu and 'l->kc_rcp=l->kc==1.0f?1.0f:1.0f/l->kc;' in gc and '3.0, 0.7' in emu,
      'S158: the emulator runs both entries against their C and the two C builds against each other (kc 3 and 0.7 among the cases)')
r=subprocess.run([sys.executable,os.path.join(root,'tools','gl_fuse_asm.py'),'--check'],capture_output=True,text=True)
check(r.returncode==0,'S158: gl/vxgl_fuse_k.asm is what clang makes of the C now (%s)'%r.stdout.strip()[-80:])
print('%s: %d wrong'%('FAILED' if fails else 'PASSED',fails));sys.exit(1 if fails else 0)
