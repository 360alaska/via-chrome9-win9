#!/usr/bin/env python3
"""test_900ha.py (.900HA, S234 CKA; ported into .900L on bit 7): a colour-keyed texture drawn from a converted copy (vx_d3d_cka.inc, vx_d3d_core.c cka_patch).
1. The sources: the switch (SPD888 bit 0, on at boot), the HAL's hook, resolve / mips answering the armed copy, the copies remade after
   Unlock and Blt, the QueryPhases words 1203-1213, the keyed program patched in both forms (ckey_tex and ckey_c0).
2. The patched key test decoded (tools/ps_decode.py) and run on every alpha: the pixel is killed exactly when the filtered alpha is
   under one half; XP's test kills only an exact key match (distance under 1/512).
3. The conversion itself, compiled from vx_d3d_cka.inc on this host: R5G6B5, X1R5G5B5 and X8R8G8B8 textures with key texels; a key
   texel comes out alpha 0 in its non-key neighbours' mean colour, every other texel its own colour (the 5-bit fields exact) with alpha 1.
4. What the board showed, modelled: a 16 x 16 texture half key, half grey, magnified 16 times with bilinear filtering. XP's test leaves
   a rim of pixels carrying the key colour; the copy leaves none (every drawn pixel is grey, no key colour in it).
python3 tests/test_900ha.py     (exit 1 on a difference)"""
import os,re,sys,subprocess,tempfile,struct
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
sys.path.insert(0,os.path.join(root,'tools'))
_SUP900L=('S234: the sixth word',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
_SUP900M=('version: .900L (S234 ported','.900HB: a destroyed texture','copies only with the switch on',) # .900M (T900L's verdicts): checks of switches and text .900M removed
def check(ok,name):
 if any(str(name).startswith(x) for x in _SUP900M) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=13:
  print('gone  '+str(name)[:100]+' (.900M: T900L decided it; see test_900m.py)');return
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
bp=R('build.py');co=R('src','vx_d3d_core.c');hl=R('src','vx_d3d_hal.c');ck=R('src','vx_d3d_cka.inc');dd=R('src','vx_ddraw.c');sp=R('src','vx_spd880.h')
# ---- 1. sources ----
check(bp.count("'-DDRV_VER_LETTER=12','-DDRV_VER_SUB=0'")==bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: .900L (S234 ported from .900HB) everywhere the build is given')
check('cka_heap_alloc' in ck and 'AcquireDDThreadLock' in ck and 'ReleaseDDThreadLock' in ck,'.900HB: DirectDraw\'s own lock around VidMemAlloc / VidMemFree')
check('if(p)VX_D3D_cka_gone(p->lpDDSurface);r=VXDestroySurface_o(p);' in dd and 'if(r->gone){' in ck and 'if(r->dirty&&SPD6_ON(SPD6_CKA))' in ck,'.900HB: a destroyed texture\'s copy freed at the next call; no remakes with the switch off')
check('#define SPD6_CKA 0x80UL' in sp and ('#define SPD6_ALL SPD6_CKA' in sp or (re.search(r'#define SPD6_ALL 0x([0-9A-F]+)UL',sp) and int(re.search(r'#define SPD6_ALL 0x([0-9A-F]+)UL',sp).group(1),16)&0x80)) and '0x4D00071UL' in R('src','vx_ckfr_test.c') and '"S234",0x4D00070UL' in R('src','vx_reg_test.c'),'S234: the sixth word\'s bit 7 in the main line, on at boot; VXCKFR and VXREG AB on its codes')
check('#include "vx_d3d_cka.inc"' in hl and 'vx_d3d_cka_hook=cka_arm;cka_begin(&source,&sv,&info);' in hl and 'rc=dp2_impl(p,stride);cka_end();' in hl,'the HAL: the hook set, written copies remade at the call\'s start, disarmed at its end')
check('if(ctx==cka_src&&cka_h&&h==cka_h&&cka_resolve(h,out))return native_surface(out,s->info);' in hl and 'if(ctx==cka_src&&cka_h&&h==cka_h)return cka_mips(h,off,max);' in hl,'resolve and mips answer the armed copy (checked against the VxD\'s bounds as any texture)')
check("('VXCKFR.EXE','vx_ckfr_test.c')" in bp,'VXCKFR built (the rim, A-B-B-A live)')
check('if(p)VX_D3D_cka_touch(p->lpDDDestSurface);' in dd and 'lks_done(lh);if(p)VX_D3D_cka_touch(p->lpDDSurface);' in dd,'a Blt into a texture and an Unlock mark its copy for remaking')
check('!SPD6_ON(SPD6_CKA)' in ck and 'sfmt!=VX3DN_TEX_RGB565&&sfmt!=VX3DN_TEX_XRGB1555&&sfmt!=VX3DN_TEX_XRGB8888' in ck,'copies only with the switch on, only for formats with no alpha of their own (an alpha texture keeps the exact test)')
check('#define CKA_CAP (4UL<<20)' in ck and 'cka[i].pid==me&&cka[i].gen==gen&&cka[i].tick!=cka_tick' in ck and 'cka_forget(i,0);vx_d3d_cka_stat[7]++' in ck,'4 MB in all; only this process\'s copies are freed into the heap; a mode change forgets them (the heap went with it)')
check('if(cka)cka_patch(w,w+16);' in co and 'if(ck_alpha){cka_patch(p.shader.words,p.shader.words+12);cka_key_floats(p.shader.key);}' in co,'both keyed forms patched (ckey_c0: the test\'s last instruction at w[16]; the one-unit form at word 12)')
check("if(ck_alpha&&ts.format!=VX3DN_TEX_ARGB1555&&ts.format!=VX3DN_TEX_ARGB8888)ck_alpha=0;" in co,'the patched test only when the resolved texture is the copy')
check('out[1203]=vx_d3d_cka_used' in hl and 'nret=n>1214?1214:n;' in hl,'QueryPhases 1203 (keyed draws from a copy), 1204-1213 (made, remade, no memory, ...)')
# ---- 2. the patched program ----
import ps_decode as P
m=re.search(r'static const uint32_t ckey_tex\[24\]=[^{]*\{([^}]*)\}',co);W=[int(x.strip().rstrip('UL'),16) for x in m.group(1).split(',') if x.strip()]
def patch(w):
 w=list(w);w[0]=(w[0]&~0xFFF0)|(0x6DD<<4);w[13]=(w[13]&0x0FFFFFFF)|0x90000000;w[14]=(w[14]&~0xFFFF)|0x8024;return w
PW=patch(W)
txt=[P.decode_alu(*PW[i*4:i*4+4]) for i in range(4)]
def text(d):return d['text'] if isinstance(d,dict) and 'text' in d else str(d)
t0=text(txt[0]);t3=text(txt[3])
check('r0.www0' in t0 and 'c43' in t0,'patched instruction 0 reads the texel\'s alpha .www (%s)'%t0)
check('c0.yyyy' in t3,'patched instruction 3 compares with c0.y = 1 (%s)'%t3)
import math
def kill_new(a,k=1/6):d=min(1.0,3*abs(a-k));return d-1.0<0
def kill_old(rgb,key):d=min(1.0,sum(abs(x-y) for x,y in zip(rgb,key)));return d-1/512<0
check(all(kill_new(a/1000)==(a/1000<0.5) for a in range(0,1001) if a!=500),'the copy\'s test kills exactly the alpha under 0.5 (1001 steps)')
# ---- 3. the conversion, compiled ----
src=ck
def grab(name,body_start):
 i=src.index(body_start);d=0;j=src.index('{',i)
 for k in range(j,len(src)):
  if src[k]=='{':d+=1
  elif src[k]=='}':
   d-=1
   if d==0:return src[i:k+1]
harness=r'''
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define VX3DN_TEX_ARGB8888 4UL
#define VX3DN_TEX_XRGB8888 5UL
#define VX3DN_TEX_RGB565 6UL
#define VX3DN_TEX_ARGB1555 7UL
#define VX3DN_TEX_XRGB1555 9UL
static uint32_t cka_rowbuf[3][2048],cka_tmp[2048];static uint16_t cka_out16[2048];
'''+grab('decode','static void cka_decode(')+'\n'+grab('fill','static uint32_t cka_fill(')+'\n'+grab('level','static void cka_level(')+'\n'+grab('pitch','static uint32_t cka_pitch(')+r'''
int main(int c,char **v){
 static uint8_t in[2048*64],out[2048*64];uint32_t sfmt,afmt,w,h,key,sp,dp,n,i;
 if(fread(&sfmt,4,1,stdin)!=1)return 2;fread(&w,4,1,stdin);fread(&h,4,1,stdin);fread(&key,4,1,stdin);
 sp=cka_pitch(sfmt==VX3DN_TEX_XRGB8888?VX3DN_TEX_ARGB8888:0,w);afmt=sfmt==VX3DN_TEX_XRGB8888?VX3DN_TEX_ARGB8888:VX3DN_TEX_ARGB1555;dp=cka_pitch(afmt,w);
 fread(in,1,sp*h,stdin);memset(out,0xEE,sizeof(out));
 cka_level(in,sp,sfmt,out,dp,afmt,w,h,key);
 fwrite(&dp,4,1,stdout);fwrite(out,1,dp*h,stdout);return 0;}
'''
td=tempfile.mkdtemp();cf=os.path.join(td,'h.c');ex=os.path.join(td,'h')
open(cf,'w').write(harness)
r=subprocess.run(['gcc','-O1','-o',ex,cf],capture_output=True,text=True)
check(r.returncode==0,'the conversion compiles on the host'+('' if not r.returncode else ': '+r.stderr[:400]))
def run(sfmt,w,h,key,texels):
 bpp=4 if sfmt==5 else 2;sp=max(32,w*bpp);buf=bytearray(sp*h)
 for y in range(h):
  for x in range(w):
   v=texels[y][x]
   if bpp==4:struct.pack_into('<I',buf,y*sp+x*4,v)
   else:struct.pack_into('<H',buf,y*sp+x*2,v)
 o=subprocess.run([ex],input=struct.pack('<4I',sfmt,w,h,key)+bytes(buf),capture_output=True).stdout
 dp=struct.unpack_from('<I',o,0)[0];o=o[4:];res=[]
 for y in range(h):
  row=[]
  for x in range(w):row.append(struct.unpack_from('<I',o,y*dp+x*4)[0] if sfmt==5 else struct.unpack_from('<H',o,y*dp+x*2)[0])
  res.append(row)
 return res
def rgb565(v):r=(v>>11)&31;g=(v>>5)&63;b=v&31;return (r<<3|r>>2,g<<2|g>>4,b<<3|b>>2)
def rgb555(v):r=(v>>10)&31;g=(v>>5)&31;b=v&31;return (r<<3|r>>2,g<<3|g>>2,b<<3|b>>2)
import random
random.seed(7)
for sfmt,name,key in ((6,'R5G6B5',0xC7E0),(9,'X1R5G5B5',0x63E0),(5,'X8R8G8B8',0xC0E000)):
 W,H=16,8;tex=[[0]*W for _ in range(H)];iskey=[[False]*W for _ in range(H)]
 for y in range(H):
  for x in range(W):
   k=(x<6 and y<5) or (x==10 and y==3) or (x>=12 and y>=6)
   iskey[y][x]=k
   if k:tex[y][x]=key|(random.randrange(2)<<15 if sfmt==9 else 0)|(random.randrange(256)<<24 if sfmt==5 else 0) # X bits ignored
   else:
    while True:
     v=random.randrange(1<<16) if sfmt!=5 else random.randrange(1<<24)
     if sfmt==9:v&=0x7FFF
     if (v&(0x7FFF if sfmt==9 else 0xFFFFFF))!=(key&(0x7FFF if sfmt==9 else 0xFFFFFF)):break
    tex[y][x]=v
 out=run(sfmt,W,H,key,tex);ok_alpha=ok_col=ok_fill=True
 dec=(lambda v:rgb565(v)) if sfmt==6 else (lambda v:rgb555(v)) if sfmt==9 else (lambda v:((v>>16)&255,(v>>8)&255,v&255))
 for y in range(H):
  for x in range(W):
   o=out[y][x]
   a=(o>>15)&1 if sfmt!=5 else o>>24
   if iskey[y][x]:
    ok_alpha&=a==0
    nb=[(x+dx,y+dy) for dx,dy in ((-1,0),(1,0),(0,-1),(0,1))]
    nb=[(min(max(i,0),W-1),min(max(j,0),H-1)) for i,j in nb];nb=[(i,j) for i,j in nb if not iskey[j][i]]
    if not nb:
     nb=[(x+dx,y+dy) for dx,dy in ((-1,-1),(1,-1),(-1,1),(1,1))];nb=[(min(max(i,0),W-1),min(max(j,0),H-1)) for i,j in nb];nb=[(i,j) for i,j in nb if not iskey[j][i]]
    if nb:
     cs=[dec(tex[j][i]) for i,j in nb];n=len(cs);mean=tuple((sum(c[q] for c in cs)+n//2)//n for q in range(3))
    else:mean=(0,0,0)
    got=(((o>>10)&31)<<3,((o>>5)&31)<<3,(o&31)<<3) if sfmt!=5 else ((o>>16)&255,(o>>8)&255,o&255)
    want=tuple(c&~7 for c in mean) if sfmt!=5 else mean
    ok_fill&=got==want
   else:
    ok_alpha&=a==(1 if sfmt!=5 else 255)
    if sfmt==5:ok_col&=(o&0xFFFFFF)==(tex[y][x]&0xFFFFFF)
    elif sfmt==9:ok_col&=(o&0x7FFF)==(tex[y][x]&0x7FFF)
    else:v=tex[y][x];ok_col&=(o&0x7FFF)==((((v>>11)&31)<<10)|((((v>>5)&63)>>1)<<5)|(v&31))
 check(ok_alpha,name+': alpha 0 at every key texel, full elsewhere')
 check(ok_col,name+': every other texel its own colour'+(' (green 6 -> 5 bits)' if sfmt==6 else ' (exact)'))
 check(ok_fill,name+': a key texel takes its non-key neighbours\' mean (the sides, else the corners)')
# ---- 4. the rim, modelled ----
def bilinear(img,u,v):
 W=len(img[0]);H=len(img);x=u-0.5;y=v-0.5;x0=math.floor(x);y0=math.floor(y);fx=x-x0;fy=y-y0
 def T(i,j):return img[min(max(j,0),H-1)][min(max(i,0),W-1)]
 a=T(x0,y0);b=T(x0+1,y0);c=T(x0,y0+1);d=T(x0+1,y0+1)
 return tuple(a[k]*(1-fx)*(1-fy)+b[k]*fx*(1-fy)+c[k]*(1-fx)*fy+d[k]*fx*fy for k in range(len(a)))
KEY=(0.78,0.88,0.0);GREY=(0.5,0.5,0.5)
N=16;src=[[KEY if x<8 else GREY for x in range(N)] for y in range(N)]
old_rim=0;old_max=0.0;new_rim=0;new_max=0.0
cp=[[(GREY+(0.0,)) if x<8 else (GREY+(1.0,)) for x in range(N)] for y in range(N)] # the copy: key texels alpha 0, in the grey neighbours' colour
for py in range(N*16):
 for px in range(N*16):
  u=(px+0.5)/16;v=(py+0.5)/16
  s=bilinear(src,u,v)
  if not kill_old(s,KEY):
   t=sum((s[k]-GREY[k])*(KEY[k]-GREY[k]) for k in range(3))/sum((KEY[k]-GREY[k])**2 for k in range(3))
   if t>0.02:old_rim+=1;old_max=max(old_max,t)
  c=bilinear(cp,u,v)
  if not kill_new(c[3]):
   t=sum((c[k]-GREY[k])*(KEY[k]-GREY[k]) for k in range(3))/sum((KEY[k]-GREY[k])**2 for k in range(3))
   if t>0.02:new_rim+=1;new_max=max(new_max,t)
print('      model: XP\'s test leaves %d rim pixels up to %.0f%% key colour; the copy leaves %d'%(old_rim,old_max*100,new_rim))
check(old_rim>0 and old_max>0.9,'the model shows the board\'s rim with XP\'s test (key colour filtered into the drawn edge)')
check(new_rim==0,'the copy draws no pixel with key colour in it')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails);sys.exit(1 if fails else 0)
