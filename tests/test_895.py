#!/usr/bin/env python3
"""test_895.py (.895): T893 on the VX900. S151 (the fast path's x / y loaded straight as floats, one part of .888's S127) lost on both
boards (VXI_HW -0.84% on the VX855 inside S127, -1.03% alone on the VX900): deleted, its bit (28) free; random triangles give the same
packets with every speed bit on and with bit 28 set as well (it reaches nothing now). VXPAL8 v1.5: a pixel is right when its system entry
holds the program's colour (a fade's first frame makes colours equal; GDI may pick any entry holding one); its compare is run here, in C,
on that case.
python3 tests/test_895.py     (exit 1 on a difference)"""
import re,os,sys,subprocess,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP896=['version: build 895', 'S151 deleted: VF reads', 'QUICK: VXPAL8 v1.5'] # .896 (T893 on both VX855 units and the VX900: S123-S153 fixed on or deleted; the build, the word, VXREG and VXPAL8 moved on): test_896.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP896) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=896:
  print('gone  '+name+' (.896: see test_896.py)');return
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
def nc(s):return re.sub(r'/\*.*?\*/','',s,flags=re.S)
bp=open(os.path.join(root,'build.py')).read()
check('DRV_VER_BUILD=895' in bp and 'DRV_VER_BUILD=894' not in bp and '10.895.0.0' in S('vx85598.inf','src/res'),'version: build 895 in build.py and the INF source')
sp=S('vx_spd880.h');core=S('vx_d3d_core.c');reg=S('vx_reg_test.c')
want=0
for b in (123,124,125,128,135,144,145,147,148,149,150,152,153):want|=1<<(b-123)
want|=(1<<4)|(1<<7)|(1<<8)
check(want==0x6F6011B7 and 'SPD6_S151' not in nc(sp) and 'SPD6_S151' not in nc(core) and '#define VF(p) flt(u32(p))' in core
      and "getattr(self,'spd888',0x6F6011B7)" in S('directdraw.py','verification'),'S151 deleted: VF reads through the word, bit 28 free, every live item on at boot (0x6F6011B7)')
check('"S151"' not in reg and 'VXREG v4.39' in reg,'VXREG v4.39: S151\'s row gone')
check('x[j]=flt(wx);y[j]=flt(wy);}}' in core,'fast_triangle takes x / y from the words it already holds')
# the same packets with bit 28 set and clear (it reaches nothing now): the core rebuilt from today's source
sys.path.insert(0,here);os.chdir(root)
r=subprocess.run(['gcc','-std=c99','-shared','-fPIC','-O2','src/vx_d3d_core.c','src/vx_native3d_hw.c','-o','tests/core.so'],capture_output=True,text=True)
check(r.returncode==0,'the core builds')
import ctypes as C,random,struct
import test_core as T
lib=T.lib
w6=C.c_uint32.in_dll(lib,'vx_d3d_spd888')
def used(p):d=T.Packet();lib.vx_d3d_packet_copy(C.byref(d),C.byref(p));return bytes(d)
def fast_tris():
 out=[];rnd=random.Random(895)
 for it in range(200):
  t=T.Contract('test_tnl');t.setUp();n=rnd.randint(3,40)
  pts=[(rnd.choice([rnd.uniform(-40,104),rnd.uniform(-0.6,0.6),64.0,-0.5,rnd.uniform(0,64)]),rnd.choice([rnd.uniform(-40,104),-0.5,rnd.uniform(0,64)])) for _ in range(n)]
  vb=b''.join(struct.pack('<4fI',x,y,rnd.random(),rnd.uniform(0.01,2),0xA5000000|k) for k,(x,y) in enumerate(pts))
  tris=[tuple(rnd.randrange(n) for _ in range(3)) for _ in range(rnd.randint(1,30))]
  t.context.state.rs[22]=rnd.choice([1,2,3]);t.calls.clear();rc=t.run_dp2(t._itl(tris),vb)
  out.append((rc,[used(p) for p in t.calls]))
 return out
w6.value=want;a=fast_tris();w6.value=want|(1<<28);b=fast_tris();w6.value=want
check(a==b and sum(len(x[1]) for x in a)>80,'bit 28 reaches nothing: random triangles give the same packets with it set and clear (%d packets)'%sum(len(x[1]) for x in a))
# VXPAL8 v1.5's compare, lifted from vx_pal8_test.c, on a fade's first frame
pal=S('vx_pal8_test.c')
check('VXPAL8 v1.5' in pal and 'static PALETTEENTRY sysrgb[256];' in pal and 'memcpy(sysrgb,pe,sizeof(sysrgb));' in pal,'VXPAL8 v1.5: the system palette kept beside the entry map')
m=re.search(r'else if\((p\[x\]!=\(BYTE\)sysmap\[s\[x\]\]&&!\(sysrgb.*?\))\) \{\n   bad\+\+',pal,re.S)
check(m is not None,'VXPAL8 v1.5: a wrong pixel is one whose entry neither is the mapped one nor holds the colour')
if m:
 src=r'''#include <stdio.h>
typedef unsigned char BYTE;typedef struct{BYTE peRed,peGreen,peBlue,peFlags;}PALETTEENTRY;typedef struct{BYTE rgbBlue,rgbGreen,rgbRed,rgbReserved;}RGBQUAD;
static PALETTEENTRY sysrgb[256];static RGBQUAD cur[256];static int sysmap[256];
static int wrong(const BYTE *p,const BYTE *s,int x){return '''+m.group(1)+r''';}
int main(void){int i,bad=0;BYTE p[4],s[4];
 for(i=0;i<256;i++){sysrgb[i].peRed=sysrgb[i].peGreen=sysrgb[i].peBlue=(BYTE)(i<128?0:i);cur[i].rgbRed=cur[i].rgbGreen=cur[i].rgbBlue=(BYTE)(i<128?0:i);sysmap[i]=i<128?0:i;}
 s[0]=100;p[0]=101;      /* T893's case: entry 101 shown, 0 mapped, both black: right */
 s[1]=200;p[1]=200;      /* the mapped entry: right */
 s[2]=200;p[2]=201;      /* another colour: wrong */
 s[3]=100;p[3]=150;      /* black asked, 150 shown: wrong */
 bad|=wrong(p,s,0)!=0;bad|=wrong(p,s,1)!=0;bad|=wrong(p,s,2)!=1;bad|=wrong(p,s,3)!=1;
 printf("%s\n",bad?"WRONG":"ok");return bad;}
'''
 td=tempfile.mkdtemp();cf=os.path.join(td,'p.c');ex=os.path.join(td,'p');open(cf,'w').write(src)
 r=subprocess.run(['gcc','-w',cf,'-o',ex],capture_output=True,text=True)
 r2=subprocess.run([ex],capture_output=True,text=True) if r.returncode==0 else None
 check(r2 is not None and r2.returncode==0,'VXPAL8 v1.5: an equal colour at another entry is right (T893: entry 101 for 0, both black); another colour is wrong')
mq=open(os.path.join(root,'tools','pkg','make_quick.py')).read()
check('VXPAL8 v1.5' in mq and "if 'SDIB' in extra:" in mq and "if 'XPNEW' in extra:" in mq,'QUICK: VXPAL8 v1.5, VXSDIB, XPSPEC new')
print('%s: %d wrong'%('FAILED' if fails else 'PASSED',fails));sys.exit(1 if fails else 0)
