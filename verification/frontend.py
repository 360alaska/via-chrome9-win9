#!/usr/bin/env python3
"""Execute the built Win16 hooks with separate SS/DS and mocked DIB imports.
The genuine DIBENG rasterizer and Windows dispatcher are not executed.
"""
import struct,json
from harness16 import Frontend
from engine import GPU,pack,ARENA
from validate import ROOT,u16,u32
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_READ
from unicorn.x86_const import *
class Dummy:
 def call(self,n,args=()):assert n=='VESA_init_hw';return 1
class GDI(Frontend):
 def __init__(self,bpp=32):
  self.gpu=GPU(bpp);self.fallbacks=0;self.reply=None;self.last=None;self.sreply=1;self.sreqs=[]
  super().__init__(protected=True,detailed_imports=True,backend=Dummy())
  self.u.mem_write(0x30100,bytes(self.gpu.u.mem_read(self.gpu.hda,320)))
  def data(name,blob):self.u.mem_write(0x20000+self.sym[name][1],blob)
  data('_hda',struct.pack('<HH',0x100,self.sel['argument']))
  data('_lpDriverPDevice',struct.pack('<HH',0,self.sel['argument']))
  for n,v in [('_wEnabled',1),('_wBpp',bpp),('_wScreenX',64),('_wScreenY',48)]:data(n,struct.pack('<H',v))
  self.u.mem_write(0x3001c,struct.pack('<H',0x8000)) # VRAM flag
  self.u.mem_write(0x30200,bytes(334));self.u.mem_write(0x30200,struct.pack('<BBHIHI',1,20 if bpp==16 else 32,0,0x00682070 if bpp==16 else 0x00563412,0,0));self.u.mem_write(0x3024e,b''.join(struct.pack('<H',0x68EC) for i in range(64)) if bpp==16 else bytes(0))
  for (module,ordinal),at in self.imports.items():
   if module=='DIBENG':
    self.u.hook_add(UC_HOOK_CODE,self.colorinfo if ordinal==2 else self.dib,None,at,at)
 def interrupt(self,u,num,_):
  if num==0x31:
   op=u.reg_read(UC_X86_REG_AX);sel=u.reg_read(UC_X86_REG_BX)
   if op==6:
    base={self.sel['data']:0x20000,self.sel['stack']:0x50000,self.sel['argument']:0x30000}[sel]
    u.reg_write(UC_X86_REG_CX,base>>16);u.reg_write(UC_X86_REG_DX,base&65535)
   elif op==0:
    u.mem_write(0x80000+72,struct.pack('<HHBBBB',65535,0,0,0x92,0,0));u.reg_write(UC_X86_REG_GDTR,(0,0x80000,79,0));u.reg_write(UC_X86_REG_AX,72)
   elif op==0x501:
    u.reg_write(UC_X86_REG_BX,9);u.reg_write(UC_X86_REG_CX,0)
   elif op in (7,8):
    assert sel==72
    v=(u.reg_read(UC_X86_REG_CX)<<16)|u.reg_read(UC_X86_REG_DX)
    if op==7:u.mem_write(0x80000+72,struct.pack('<HHBBBB',65535,v&65535,(v>>16)&255,0x92,0,v>>24))
    else:u.mem_write(0x80000+72,struct.pack('<H',v))
   else:raise AssertionError(('DPMI',hex(op)))
   u.reg_write(UC_X86_REG_EFLAGS,u.reg_read(UC_X86_REG_EFLAGS)&~1);return
  return super().interrupt(u,num,_)
 def api(self,u,a,z,_):
  op=u.reg_read(UC_X86_REG_EDX)&65535
  if op==0x1133:
   self.binding=(u.reg_read(UC_X86_REG_ESI),u.reg_read(UC_X86_REG_EDI));u.reg_write(UC_X86_REG_ECX,1);return
  if op==0x1134:
   p=u.reg_read(UC_X86_REG_ESI);n=u.reg_read(UC_X86_REG_ECX)
   if n&0x80000000:n&=0x7FFFFFFF;p={self.sel['data']:0x20000,self.sel['stack']:0x50000,self.sel['argument']:0x30000}[p>>16]+(p&0xFFFF) # .900H (S228)
   assert n==1136,n;self.sreqs=getattr(self,'sreqs',[])+[list(struct.unpack('<284I',u.mem_read(p,n)))]
   u.reg_write(UC_X86_REG_ECX,self.sreply);return
  if op!=0x1132:return super().api(u,a,z,_)
  p=u.reg_read(UC_X86_REG_ESI);n=u.reg_read(UC_X86_REG_ECX)
  if n&0x80000000: # .900H (S228): the request's selector:offset, the VxD maps the selector's base (as GetSegBase answers above)
   n&=0x7FFFFFFF;p={self.sel['data']:0x20000,self.sel['stack']:0x50000,self.sel['argument']:0x30000}[p>>16]+(p&0xFFFF);self.far=getattr(self,'far',0)+1
  assert n==372;self.nsub=getattr(self,'nsub',0)+1
  self.last=list(struct.unpack('<93I',u.mem_read(p,n)));self.reqs=getattr(self,'reqs',[])+[self.last]
  result=self.gpu.submit(self.last) if self.reply is None else self.reply
  u.reg_write(UC_X86_REG_ECX,result)
 def colorinfo(self,u,a,z,_):
  # DIB_ColorInfo(lpDestDev, dwColorin, lpPColor): mock stores the scaled RGB565 (floor(c*max/255)) at *lpPColor and returns the colour. Only the diagnostic trace calls it.
  sp=u.reg_read(UC_X86_REG_SP);ip,cs,po,ps,color=struct.unpack('<HHHHI',u.mem_read(0x50000+sp,12))
  r,g,b=color&255,(color>>8)&255,(color>>16)&255;ph=((r*31//255)<<11)|((g*63//255)<<5)|(b*31//255)
  u.mem_write(0x20000+po,struct.pack('<I',ph))
  u.reg_write(UC_X86_REG_AX,color&65535);u.reg_write(UC_X86_REG_DX,color>>16);u.reg_write(UC_X86_REG_SP,sp+4+12);u.reg_write(UC_X86_REG_CS,cs);u.reg_write(UC_X86_REG_IP,ip)
 def dib(self,u,a,z,_):
  self.fallbacks+=1;sp=u.reg_read(UC_X86_REG_SP);ip,cs=struct.unpack('<HH',u.mem_read(0x50000+sp,4))
  # Only BitBlt / StretchBlt are called in this test.
  argc=getattr(self,'dib_argc',None) or (36 if self.stretch else 32);self.dib_args=bytes(u.mem_read(0x50000+sp+4,argc))
  u.reg_write(UC_X86_REG_AX,1);u.reg_write(UC_X86_REG_SP,sp+4+argc);u.reg_write(UC_X86_REG_CS,cs);u.reg_write(UC_X86_REG_IP,ip)
 def exttextout(self,opts=0x100,rect=(10,8,40,30),clip=None):
  # ExtTextOut(dest, x, y, clip, string, count, font, drawmode, xform, widths, opaque, options): Pascal, last argument at the lowest address
  far=lambda off:struct.pack('<HH',off,self.sel['argument'])
  self.u.mem_write(0x30600,struct.pack('<4h',*rect))
  if clip:self.u.mem_write(0x30620,struct.pack('<4h',*clip))
  args=struct.pack('<H',opts)+far(0x600)+far(0)+far(0)+far(0x400)+far(0)+struct.pack('<h',0)+far(0)+(far(0x620) if clip else struct.pack('<HH',0,0))+struct.pack('<HH',0,0)+far(0)
  self.dib_argc=len(args)
  try:return self.call('ExtTextOut',args,incoming_ds=self.sel['stack'])
  finally:self.dib_argc=None
 def output(self,pts,style=18,pen=(0,1,0,0,0x123456),rop2=13,clip=None,bkmode=0,bkcolor=0):
  # Output(dest, style, count, points, pen, brush, drawmode, clip): Pascal, last argument at the lowest address. The draw mode sits at 0x400, the pen at 0x700, the points at 0x640.
  far=lambda off:struct.pack('<HH',off,self.sel['argument'])
  self.u.mem_write(0x30640,b''.join(struct.pack('<hh',*p) for p in pts));self.u.mem_write(0x30700,struct.pack('<HBBII',*pen))
  self.u.mem_write(0x30400,struct.pack('<hhI',rop2,bkmode,bkcolor))
  if clip:self.u.mem_write(0x30620,struct.pack('<4h',*clip))
  args=(far(0x620) if clip else struct.pack('<HH',0,0))+far(0x400)+far(0)+far(0x700)+far(0x640)+struct.pack('<HH',len(pts),style)+far(0)
  self.dib_argc=len(args);self.last=None;self.nsub=0;self.dib_args=None;self.fallbacks=0;self.reqs=[]
  try:return self.call('Output',args,incoming_ds=self.sel['stack'])
  finally:self.dib_argc=None
 def bitblt(self,rop=0x00f00021,source=True,stretch=False):
  self.stretch=stretch;far=lambda off:struct.pack('<HH',off,self.sel['argument'])
  # Pascal arguments are stacked right-to-left in memory, with far pointers
  # retaining their little-endian offset:selector representation.
  args=far(0x400)+far(0x200)+struct.pack('<I',rop)
  args+=struct.pack('<HH',13,19)
  args+=struct.pack('<HH',3,2)+far(0 if source else 0x500)
  if stretch:args+=struct.pack('<HH',13,19)
  args+=struct.pack('<HH',6,7)+far(0)
  if stretch:
   self.u.mem_write(0x30300,struct.pack('<4h',11,9,22,16));args=far(0x300)+args
  return self.call('StretchBlt' if stretch else 'BitBlt',args,incoming_ds=self.sel['stack'])
 def sdibits(self,bits=24,W=21,H=13,topdown=False,dest=(10,8,42,26),src=(0,0,21,13),clip=None,rop=0x00CC0020,fGet=0,compression=0,planes=1,usebits=True,useinfo=True,sdev=0,masks=(0xF800,0x07E0,0x001F),clrused=0,pal=None,trans=False,bitsoff=0x1100,sizeimage=0,hsize=40,tail=None):
  # StretchDIBits(dest, fGet, DestX, DestY, DestW, DestH, SrcX, SrcY, SrcW, SrcH, bits, info, translate, rop, brush, drawmode, clip): Pascal, last argument at the lowest address
  far=lambda off:struct.pack('<HH',off,self.sel['argument']);null=struct.pack('<HH',0,0)
  self.u.mem_write(0x31000,struct.pack('<IiiHHIIiiII',hsize,W,-H if topdown else H,planes,bits,compression,sizeimage,0,0,clrused,0)+struct.pack('<3I',*masks))
  if hsize>52:self.u.mem_write(0x31034,bytes(hsize-52)) # .532: a V4/V5 header's rest
  if tail is not None:self.u.mem_write(0x31000+hsize,struct.pack('<3I',*tail)) # .532: what follows the header
  if pal is not None:self.u.mem_write(0x31028,struct.pack('<%dI'%len(pal),*pal))
  if clip:self.u.mem_write(0x30300,struct.pack('<4h',*clip))
  args=(far(0x300) if clip else null)+far(0x400)+far(0x500)+struct.pack('<I',rop)+(far(0x600) if trans else null)+(far(0x1000) if useinfo else null)+(far(bitsoff) if usebits else null)
  args+=struct.pack('<4H',src[3],src[2],src[1],src[0])+struct.pack('<4H',dest[3]&65535,dest[2]&65535,dest[1]&65535,dest[0]&65535)+struct.pack('<H',fGet)+far(sdev)
  # (the arguments above are in memory order: lowest address first, so the last parameter comes first)
  self.dib_argc=len(args);self.fallbacks=0;self.sreqs=[];self.stretch=False
  try:return self.call('StretchDIBits',args,incoming_ds=self.sel['stack'])
  finally:self.dib_argc=None

 def dtd(self,bits=24,W=21,H=13,x=10,y=8,iscan=0,cscans=None,clip=(12,9,30,20),topdown=False,compression=0,masks=(0xF800,0x07E0,0x001F),usebits=True,useinfo=True):
  # DibToDevice(dest, X, Y, iScan, cScans, clip, drawmode, bits, info, translate): Pascal, last argument at the lowest address
  far=lambda off:struct.pack('<HH',off,self.sel['argument']);null=struct.pack('<HH',0,0)
  self.u.mem_write(0x31000,struct.pack('<IiiHHIIiiII',40,W,-H if topdown else H,1,bits,compression,0,0,0,0,0)+struct.pack('<3I',*masks))
  if clip:self.u.mem_write(0x30300,struct.pack('<4h',*clip))
  args=null+(far(0x1000) if useinfo else null)+(far(0x1100) if usebits else null)+far(0x400)+(far(0x300) if clip else null)+struct.pack('<4H',H if cscans is None else cscans,iscan,y&65535,x&65535)+far(0)
  self.dib_argc=len(args);self.fallbacks=0;self.sreqs=[];self.stretch=False
  try:return self.call('DibToDevice',args,incoming_ds=self.sel['stack'])
  finally:self.dib_argc=None

# .806B: the screen behind a selector, for the paths the driver draws itself (dibcall.c: CPU lines, CPU DIBs). The harness's PDEVICE
# (0x30000) gets a pitch, a bits selector and offset; the frame buffer is 1 MB at FBLIN. The VxD's cursor is the one in use (mouse_vxd),
# so DIBENG's access calls are not made; the VxD's exclusion calls (OP 1112 / 110D) are recorded in acc. feat = the GDI options word the
# VxD publishes in FBHDA rem3 (bits 31:16) with the cursor state 'CU' | 1 (direct, not drawn) in rem4: in this harness those two dwords
# lie under the test brush at 0x30200, so they are set only for calls that take no brush (Output's lines).
FBLIN=0x200000;FBSEL=80
import random,sys as _sys
_sys.path.insert(0,str(ROOT/'tests'/'gdi_dib'))
import refdib
class GDIFB(GDI):
 def __init__(self,bpp=32,feat=None):
  super().__init__(bpp);u=self.u;self.acc=[];self.order=[];self.settled=0;self.flags=0x8000|(0x40 if bpp==16 else 0);self.pitch=self.gpu.pitch
  u.mem_map(FBLIN,0x100000)
  u.mem_write(0x80000+FBSEL,struct.pack('<HHBBBB',0xffff,FBLIN&0xffff,(FBLIN>>16)&255,0x92,0x8f,FBLIN>>24));u.reg_write(UC_X86_REG_GDTR,(0,0x80000,FBSEL+7,0))
  u.mem_write(0x3000e,struct.pack('<I',self.pitch));u.mem_write(0x30016,struct.pack('<IH',0,FBSEL));u.mem_write(0x3001c,struct.pack('<H',self.flags))
  u.mem_write(0x20000+self.sym['_mouse_vxd'][1],struct.pack('<H',1))
  if feat is not None:u.mem_write(0x30200,struct.pack('<HHHH',0,feat,1,0x4355))
  self.watch=False;u.hook_add(UC_HOOK_MEM_READ,self.rd,None,0x33000,0x3ffff) # (from the start: a hook added after a page was first read does not see every read of it)
  self.paint(1)
 def rd(self,u,access,address,size,value,_):
  if self.watch:self.order.append(address)
 def interrupt(self,u,num,_):
  super().interrupt(u,num,_);u.reg_write(UC_X86_REG_GDTR,(0,0x80000,FBSEL+7,0)) # (the DPMI stub above sets the table's end for its one selector)
 def api(self,u,a,z,_):
  op=u.reg_read(UC_X86_REG_EDX)&65535
  if op==0x1136:self.settled+=1;return # OP_VX_COMPLETE (v10.425)
  if op in (0x1112,0x110D):
   self.order.append('x');self.acc.append((op,)+((u.reg_read(UC_X86_REG_EBX),u.reg_read(UC_X86_REG_ECX),u.reg_read(UC_X86_REG_ESI),u.reg_read(UC_X86_REG_EDI)) if op==0x1112 else ()));u.reg_write(UC_X86_REG_ECX,1);return
  return super().api(u,a,z,_)
 def paint(self,seed):
  r=random.Random(seed);self.bg=bytes(r.getrandbits(8) for _ in range(self.pitch*48));self.u.mem_write(FBLIN,self.bg);self.acc=[];self.nsub=0;self.sreqs=[];self.fallbacks=0
 def fb(self):return bytes(self.u.mem_read(FBLIN,self.pitch*48))
 def bits(self,data,off=0x3000):self.u.mem_write(0x30000+off,data);return off
def line_pixels(x0,y0,x1,y1):
 # VX2LINE's rule (the engine's and DIBENG's): n major steps, e0 = 2m - n - (1 when Y increases); the end point is not drawn
 ddx,ddy=x1-x0,y1-y0;adx,ady=abs(ddx),abs(ddy);ym=ady>adx;n,m=(ady,adx) if ym else (adx,ady)
 e=2*m-n-(1 if ddy>0 else 0);sx=-1 if ddx<0 else 1;sy=-1 if ddy<0 else 1;x,y=x0,y0;out=[]
 for _ in range(n):
  out.append((x,y))
  if e>=0:
   if ym:x+=sx
   else:y+=sy
   e+=2*(m-n)
  else:e+=2*m
  if ym:y+=sy
  else:x+=sx
 return out
def checks():
 cases=[]
 for bpp in (16,32):
  f=GDI(bpp);f.gpu.prefill()
  if bpp==16:
   assert f.bitblt()==1 and f.last[23]==0x68EC and not f.fallbacks;cases.append('16bpp solid brush: dp32FgColor holds the raw COLORREF 00682070, the engine gets the converted pixel 68EC from BrushBits (v10.67f)')
   f.u.mem_write(0x3024e+2,struct.pack('<H',0x1111));before=f.fallbacks
   assert f.bitblt()==1 and f.fallbacks==before+1;cases.append('16bpp solid brush whose first two realized pixels disagree is declined (v10.67g sanity check)')
   f.u.mem_write(0x3024e+2,struct.pack('<H',0x68EC));f.u.mem_write(0x3024e+40,struct.pack('<H',0x1111));assert f.bitblt()==1 and f.last[23]==0x68EC and f.fallbacks==before+1;cases.append('16bpp solid brush: only the first realized pixels are trusted, later words are not read as a pattern');f.u.mem_write(0x3024e+40,struct.pack('<H',0x68EC));f.fallbacks=0
   f.u.mem_write(0x30200,bytes([0x80]));f.u.mem_write(0x3024e,b''.join(struct.pack('<H',0x1234) for i in range(64)))
   assert f.bitblt()==1 and f.last[2]==3 and f.last[23]==0x1234 and not f.fallbacks;cases.append('16bpp dithered brush whose 8x8 pixels are one colour goes to the engine with the physical pixel colour')
  else:
   assert f.bitblt()==1 and f.last[23]==0x123456 and not f.fallbacks;cases.append('32bpp realized solid colour / SS != DS')
  f.u.mem_write(0x30201,bytes([32 if bpp==16 else 16]));before=f.fallbacks
  assert f.bitblt()==1 and f.fallbacks==before+1;cases.append(f'{bpp}bpp brush realized at another depth takes DIB fallback (v10.67e: raw brush colours must never reach the engine)')
  f.u.mem_write(0x30201,bytes([20 if bpp==16 else 32]))
  assert f.bitblt(0x00cc0020)==1 and f.last[2]==2;cases.append(f'{bpp}bpp GDI copy packet')
  # v10.84: ROP3 wiring (VX2ROP: the engine does every ROP3 exactly)
  saved_flags=bytes(f.u.mem_read(0x30200,1));f.u.mem_write(0x30200,bytes([1]));solid=0x1234 if bpp==16 else 0x123456
  for rop,code in ((0x88,0x008800C6),(0xEE,0x00EE0086),(0x66,0x00660046),(0x33,0x00330008),(0x44,0x00440328),(0x11,0x001100A6)):
   f.last=None;before=f.fallbacks
   assert f.bitblt(code)==1 and f.fallbacks==before and f.last[2]==2 and f.last[25]==rop and not f.last[3]&32,(hex(code),f.last);cases.append(f'{bpp}bpp source ROP {rop:02x} from the screen goes to the engine as a plain copy')
  for rop,code in ((0xFB,0x00FB0A09),(0xC0,0x00C000CA),(0xBB,0x00BB0226)):
   f.last=None;before=f.fallbacks
   if rop==0xBB:assert f.bitblt(code)==1 and f.fallbacks==before and f.last[25]==0xBB and not f.last[3]&32;cases.append(f'{bpp}bpp MERGEPAINT (no pattern term) is a plain copy');continue
   assert f.bitblt(code)==1 and f.fallbacks==before and f.last[2]==2 and f.last[25]==rop and f.last[3]&32 and f.last[23]==solid,(hex(code),f.last[2:4],f.last[23:26]);cases.append(f'{bpp}bpp pattern+source ROP {rop:02x} with a solid brush is a copy with the fixed colour')
  f.last=None;before=f.fallbacks;f.u.mem_write(0x30200,bytes([0x80]));px=2 if bpp==16 else 4;keep=bytes(f.u.mem_read(0x3024e+px,px));f.u.mem_write(0x3024e+px,b'\x5a'*px) # v10.122: a patterned brush (one pixel differs): a uniform one counts as solid
  assert f.bitblt(0x00FB0A09)==1 and f.fallbacks==before+1 and f.last is None;cases.append(f'{bpp}bpp pattern+source ROP with a non-solid (patterned) brush takes DIB fallback');f.u.mem_write(0x30200,bytes([1]));f.u.mem_write(0x3024e+px,keep)
  f.last=None;before=f.fallbacks
  assert f.bitblt(0x008800C6,source=False)==1 and f.fallbacks==before+1 and f.last is None;cases.append(f'{bpp}bpp source ROP with a source that is not the screen takes DIB fallback')
  for rop,code in ((0xA0,0x00A000C9),(0x0A,0x000A0329),(0x5F,0x005F00E9),(0xFA,0x00FA0089),(0x0F,0x000F0001)):
   f.last=None;before=f.fallbacks
   assert f.bitblt(code)==1 and f.fallbacks==before and f.last[2]==1 and f.last[25]==rop and f.last[23]==solid,(hex(code),f.last[2],f.last[25]);cases.append(f'{bpp}bpp pattern ROP {rop:02x} with a solid brush is an engine fill')
  f.last=None;before=f.fallbacks
  assert f.bitblt(0x00AA0029)==1 and f.fallbacks==before and f.last is None;cases.append(f'{bpp}bpp D (ROP AA) draws nothing and takes no fallback')
  f.last=None;before=f.fallbacks
  assert f.bitblt(0x018800C6)==1 and f.fallbacks==before+1 and f.last is None;cases.append(f'{bpp}bpp ROP code with extra high bits takes DIB fallback')
  f.u.mem_write(0x30200,saved_flags)
  assert f.bitblt(stretch=True)==1 and f.last[3]&1 and f.last[19:23]==[11,9,22,16];cases.append(f'{bpp}bpp StretchBlt native clip')
  bits=bytearray()
  for i in range(64):
   c=(0x1234 if (i+(i//8))&1 else 0xabcd)
   bits+=struct.pack('<H' if bpp==16 else '<I',c)
  f.u.mem_write(0x30200,bytes([0]));f.u.mem_write(0x3024e,bytes(bits))
  assert f.bitblt()==1 and f.last[2]==3;cases.append(f'{bpp}bpp two-colour realized pattern -> mono registers')
  vals=[(0x10000+i*701)&(0xFFFF if bpp==16 else 0xFFFFFFFF) for i in range(64)]
  f.u.mem_write(0x3024e,b''.join(struct.pack('<H' if bpp==16 else '<I',v) for v in vals))
  before=f.fallbacks;assert f.bitblt()==1 and f.fallbacks==before and f.last[2]==4 and f.last[29:93]==vals;cases.append(f'{bpp}bpp multicolour realized pattern -> colour pattern fill from video memory, the 64 realized pixels travel in the request (v10.77)')
  f.u.mem_write(0x30202,struct.pack('<H',2));before=f.fallbacks
  assert f.bitblt()==1 and f.fallbacks==before+1;cases.append(f'{bpp}bpp hatched brush without a valid mask takes DIB fallback')
  f.u.mem_write(0x30400,struct.pack('<hhII',13,2,0x1234,0x5678));f.u.mem_write(0x30200,bytes([0x10]));before=f.fallbacks
  r_=f.bitblt();assert r_==1 and f.fallbacks==before and f.last[2]==4 and f.last[29:93]==vals,(r_,f.fallbacks,before,f.last[2],bpp);cases.append(f'{bpp}bpp hatched brush with a valid mask (flags 90 style) goes to the engine with its realized pixels (v10.79)')
  f.u.mem_write(0x30402,struct.pack('<h',1));before=f.fallbacks
  r_=f.bitblt();assert r_==1 and f.fallbacks==before and f.last[2]==4 and f.last[29:93]==vals,(r_,f.fallbacks,before,f.last[2]);cases.append(f'{bpp}bpp hatch in TRANSPARENT mode is drawn like the opaque one (DIBENG ignores the mode for hatches; v10.82)')
  f.u.mem_write(0x30402,struct.pack('<h',0));before=f.fallbacks
  r_=f.bitblt();assert r_==1 and f.fallbacks==before and f.last[2]==4;cases.append(f'{bpp}bpp hatch with an unset draw mode is drawn like the opaque one')
  f.u.mem_write(0x30402,struct.pack('<h',2));before=f.fallbacks
  assert f.bitblt(0x00A000C9)==1 and f.fallbacks==before+1;cases.append(f'{bpp}bpp hatch with a ROP other than PATCOPY/PATINVERT stays with DIBENG (v10.84)')
  assert f.bitblt(0x005A0049)==1 and f.fallbacks==before+1 and f.last[2]==4;cases.append(f'{bpp}bpp hatch with PATINVERT still goes to the engine')
  f.u.mem_write(0x30202,struct.pack('<H',1));before=f.fallbacks
  assert f.bitblt()==1 and f.fallbacks==before+1;cases.append(f'{bpp}bpp hollow brush takes DIB fallback')
  f.u.mem_write(0x30200,bytes([0]));f.u.mem_write(0x30202,struct.pack('<H',0))
  # Brush made from a 1-bit bitmap: pattern in dp32BrushMono (row byte x4, MSB leftmost), colours from the draw mode (0 bits text, 1 bits background).
  rows=[0x80,0x42,0x24,0x18,0xA5,0x81,0x7E,0x99]
  f.u.mem_write(0x30200,bytes([0x8c,20 if bpp==16 else 32])+struct.pack('<H',3));f.u.mem_write(0x3020e,b''.join(bytes([r])*4 for r in rows))
  f.u.mem_write(0x30400,struct.pack('<hhII',13,2,0x00d3431d if bpp==32 else 0x1234,0x004d17c7 if bpp==32 else 0x5678))
  want=[0,0]
  for y,r in enumerate(rows):
   rr=0
   for x in range(8):
    if (~r)&(0x80>>x)&255:rr|=1<<x
   want[y//4]|=rr<<((3-(y&3))*8)
  assert f.bitblt()==1 and f.last[2]==3 and f.last[27:29]==want and f.last[23]==(0x5678 if bpp==16 else 0x004d17c7) and f.last[24]==(0x1234 if bpp==16 else 0x00d3431d),(f.last[2],f.last[23:25],f.last[27:29],want)
  cases.append(f'{bpp}bpp brush from a 1-bit bitmap -> mono pattern from the mono rows, colours from the draw mode')
  f.u.mem_write(0x30402,struct.pack('<h',1));before=f.fallbacks;f.last=None
  assert f.bitblt()==1 and f.fallbacks==before and f.last[2]==3 and f.last[27:29]==want and f.last[23]==(0x5678 if bpp==16 else 0x004d17c7) and f.last[24]==(0x1234 if bpp==16 else 0x00d3431d);cases.append(f'{bpp}bpp 1-bit bitmap brush with transparent background -> the same mono pattern request as opaque (v10.89)')
  f.u.mem_write(0x30402,struct.pack('<h',2))
  f.u.mem_write(0x30200,bytes([1]));f.u.mem_write(0x30202,bytes(2));f.u.mem_write(0x3024e,b''.join(struct.pack('<H',0x68EC) for i in range(64)));f.fallbacks=0
  f.reply=0;assert f.bitblt()==1 and f.fallbacks==1;cases.append(f'{bpp}bpp preflight skip forwards to DIB')
  f.reply=2;assert f.bitblt(0x005a0049)==0 and f.fallbacks==1;cases.append(f'{bpp}bpp fired XOR failure never replayed')
  f.reply=3;assert f.bitblt()==0 and f.fallbacks==1;assert u16(f.u.mem_read(0x20000+f.sym['_wEnabled'][1],2),0)==0;cases.append(f'{bpp}bpp lost engine disables GDI device')
 # v10.83: 8bpp brush from a 1-bit bitmap, opaque: a colour block of the two draw-mode indices (0 bits text colour, 1 bits background colour)
 f=GDI(8);f.gpu.prefill()
 rows8=[0x80,0x42,0x24,0x18,0xA5,0x81,0x7E,0x99]
 f.u.mem_write(0x30200,bytes(334));f.u.mem_write(0x30200,bytes([0x8c,8])+struct.pack('<H',3));f.u.mem_write(0x3020e,b''.join(bytes([r])*4 for r in rows8))
 f.u.mem_write(0x30400,struct.pack('<hhII',13,2,0x1234,0x5678))
 want8=[0x34 if rows8[y]&(0x80>>x) else 0x78 for y in range(8) for x in range(8)] # 1 bits: background colour (low byte 34), 0 bits: text colour (low byte 78)
 assert f.bitblt()==1 and f.fallbacks==0 and f.last[2]==4 and f.last[29:93]==want8;cases.append('8bpp brush from a 1-bit bitmap (opaque) -> colour pattern block of the draw-mode indices (v10.83)')
 f.u.mem_write(0x30402,struct.pack('<h',1));before=f.fallbacks;f.last=None
 assert f.bitblt()==1 and f.fallbacks==before and f.last[2]==4 and f.last[29:93]==want8;cases.append('8bpp 1-bit bitmap brush with a transparent background -> the same colour block as opaque (v10.89)')
 # v10.84 at 8bpp: a solid brush (all 64 bytes the same) and the source ROPs
 f.u.mem_write(0x30200,bytes([1,8])+struct.pack('<H',0));f.u.mem_write(0x3020e+0x40,bytes([0x5C])*64)
 f.last=None;before=f.fallbacks
 assert f.bitblt(0x00A000C9)==1 and f.fallbacks==before and f.last[2]==1 and f.last[25]==0xA0 and f.last[23]==0x5C,(f.last and f.last[2:4],f.last and f.last[23:26]);cases.append('8bpp pattern ROP with a solid brush is an engine fill')
 f.last=None
 assert f.bitblt(0x00FB0A09)==1 and f.fallbacks==before and f.last[2]==2 and f.last[3]&32 and f.last[23]==0x5C and f.last[25]==0xFB;cases.append('8bpp pattern+source ROP with a solid brush is a copy with the fixed colour')
 f.last=None
 assert f.bitblt(0x008800C6)==1 and f.fallbacks==before and f.last[2]==2 and f.last[25]==0x88 and not f.last[3]&32;cases.append('8bpp source ROP is a plain copy')
 # v10.87: DIBENG fills only the first four bytes of a solid 8bpp brush (VX2AUTO v2.5 capture: F9 F9 F9 F9 then stale bytes)
 f.u.mem_write(0x3020e+0x40,bytes([0xF9])*4+bytes([0x34,0,0x6C,0])*15);f.last=None;before=f.fallbacks
 assert f.bitblt()==1 and f.fallbacks==before and f.last[2]==1 and f.last[23]==0xF9;cases.append('8bpp solid brush: the first four brush bytes are the colour, the stale rest is ignored (v10.87)')
 f.u.mem_write(0x3020e+0x40,bytes([0xF9,0xF9,0xF8,0xF9])+bytes([0xF9])*60);f.last=None;before=f.fallbacks
 assert f.bitblt()==1 and f.fallbacks==before+1 and f.last is None;cases.append('8bpp solid brush whose first four bytes disagree takes DIB fallback')
# v10.83: ExtTextOut with an opaque rectangle: the rectangle is a fill with the background colour, the text goes to DIBENG without the opaque flag and rectangle
 for bpp in (8,16,32):
  f=GDI(bpp);f.gpu.prefill();f.u.mem_write(0x30400,struct.pack('<hhII',13,2,0x00123456,0x00654321))
  want=0x56 if bpp==8 else 0x3456 if bpp==16 else 0x123456
  before=f.fallbacks;assert f.exttextout()==1 and f.last[2]==1 and f.last[23]==want and [f.last[13],f.last[14],f.last[17],f.last[18]]==[10,8,30,22] and f.fallbacks==before+1,(bpp,f.last[2],f.last[23:25],f.last[13:19])
  assert struct.unpack('<H',f.dib_args[0:2])[0]==0x100 and struct.unpack('<H',f.dib_args[2:4])[0]==f.sym['_vx_empty_rect'][1],f.dib_args[:8];assert bytes(f.u.mem_read(0x20000+f.sym['_vx_empty_rect'][1],8))==bytes(8);cases.append(f'{bpp}bpp ExtTextOut ETO_OPAQUE: the rectangle is filled with the draw-mode background colour by the engine, DIBENG gets the text with its options unchanged and an empty rectangle (v10.85)')
  f.last=None;before=f.fallbacks
  assert f.exttextout(clip=(20,0,64,48))==1 and [f.last[13],f.last[14],f.last[17],f.last[18]]==[20,8,20,22],f.last[13:19];cases.append(f'{bpp}bpp ExtTextOut opaque rectangle is cut by the clip rectangle')
  f.last=None;before=f.fallbacks
  assert f.exttextout(opts=2)==1 and f.last[2]==1 and struct.unpack('<H',f.dib_args[2:4])[0]==f.sym['_vx_empty_rect'][1];cases.append(f'{bpp}bpp ExtTextOut with the ETO_OPAQUE bit 0002 is handled like the 0100 form GDI really sends (v10.85)')
  f.last=None;before=f.fallbacks
  assert f.exttextout(opts=0)==1 and f.last is None and f.fallbacks==before+1 and struct.unpack('<H',f.dib_args[0:2])[0]==0;cases.append(f'{bpp}bpp ExtTextOut without ETO_OPAQUE is passed through unchanged')
  f.reply=0;f.last=None;before=f.fallbacks
  assert f.exttextout()==1 and f.fallbacks==before+1 and struct.unpack('<H',f.dib_args[0:2])[0]==0x100 and f.dib_args[2:6]!=bytes(4);cases.append(f'{bpp}bpp ExtTextOut opaque rectangle declined by the engine keeps the original options for DIBENG')
 f=GDI()
 # The near Watcom binding function takes its two far pointers in registers.
 # Exercise its real instructions via a tiny 16-bit caller with separate SS/DS.
 base=0x20000+f.sym['_wEnabled'][1]
 off=f.sym['VX_accel_bind_'][1]
 caller=b'\xb8'+struct.pack('<H',0x1c)+b'\xba'+struct.pack('<H',f.sel['argument'])+b'\xbb'+struct.pack('<H',f.sym['_wEnabled'][1])+b'\xb9'+struct.pack('<H',f.sel['data'])
 # C16 register arguments are DX:AX then CX:BX, matching the compiler ABI.
 rel=(off-(0xf200+len(caller)+3))&65535
 f.u.mem_write(0x1f200,caller+b'\xe8'+struct.pack('<H',rel)+b'\x90')
 f.u.reg_write(UC_X86_REG_SP,0xd000)
 f.u.emu_start(0xf200+(f.sel['code']<<4),0x1f200+len(caller)+3,count=100000)
 assert f.binding==((f.sel['argument']<<16)|0x1c,(f.sel['data']<<16)|f.sym['_wEnabled'][1]),f.binding # v10.273: selector:offset, the VxD maps the selector's current base at each call
 cases.append('Win16 fault binding passes the device and driver words as selector:offset (the VxD maps each selector itself)')
 ptr=lambda off:struct.pack('<HH',off,f.sel['argument'])
 f.u.mem_write(0x30800,struct.pack('<H',3075))
 assert f.call('Control',ptr(0x1000)+ptr(0x800)+struct.pack('<H',8)+ptr(0),incoming_ds=f.sel['stack'])==0x100
 cases.append('QUERYESCSUPPORT advertises the DirectDraw HAL version')
 f.u.mem_write(0x30800,pack([11,0,0,0x200,0]))
 assert f.call('Control',ptr(0x1000)+ptr(0x800)+struct.pack('<H',3075)+ptr(0),incoming_ds=f.sel['stack'])==1
 block=bytes(f.u.mem_read(0x31000,328));assert block[:12]==b'VXDDRAW.DLL\0' and block[260:271]==b'DriverInit\0' and u32(block,324)==0x90000
 assert u32(f.u.mem_read(0x90000,4),0)==27492
 cases.append('DCICOMMAND allocates shared context and names the shipped callback DLL')
# v10.90 / v10.507 / .804: Output (Polyline, LineTo). A solid one-pixel pen with R2_COPYPEN, R2_NOTCOPYPEN, R2_BLACK, R2_XORPEN or R2_NOT is
# drawn by the driver: a pen-copy segment at least ACCEL_CPULINE_MAX / _MAXY long is one engine line, everything else the CPU writes
# into the screen (here: both limits 16 pixels). Anything else goes to DIBENG untouched. Without the VxD's CPU-line option the whole
# polyline is DIBENG's (.804: Output no longer sends segments to the engine by itself).
 for bpp in (8,16,32):
  f=GDIFB(bpp,feat=0x8003|(1<<2)|(1<<8));mask=(1<<bpp)-1;col={8:0xA7,16:0xF81F,32:0x123456}[bpp];px=bpp//8
  def drawn(pts,val,xor=False,clip=None):
   b=bytearray(f.bg);cl,ct,cr,cb=clip or (0,0,64,48)
   for k in range(len(pts)-1):
    for x,y in line_pixels(*pts[k],*pts[k+1]):
     if not (cl<=x<cr and ct<=y<cb):continue
     o=y*f.pitch+x*px;v=int.from_bytes(b[o:o+px],'little');b[o:o+px]=((v^val) if xor else val).to_bytes(px,'little')
   return bytes(b)
  f.paint(2);r=f.output([(3,4),(40,30)],pen=(0,1,bpp,0,col));assert r==1 and f.nsub==1 and f.fallbacks==0 and f.last[2]==5 and f.last[13:17]==[3,4,40,30] and f.last[17]==37 and f.last[18]==1 and f.last[23]==col and f.last[25]==0xF0 and f.last[3]==0 and f.fb()==f.bg and f.acc==[],(bpp,f.last,r)
  cases.append(f'{bpp}bpp Output: a long solid R2_COPYPEN segment is one engine line with the pen colour, the end point and the major length; no cursor call with the hardware cursor')
  r=f.output([(3,4),(40,30)],pen=(0,1,bpp,0,col),rop2=4);assert r==1 and f.last[23]==(~col)&mask and f.fallbacks==0;cases.append(f'{bpp}bpp Output: R2_NOTCOPYPEN draws the inverted pen colour')
  r=f.output([(3,4),(40,30)],pen=(0,1,bpp,0,col),rop2=1);assert r==1 and f.last[23]==0 and f.fallbacks==0;cases.append(f'{bpp}bpp Output: R2_BLACK draws colour 0')
  for r2,val in ((7,col),(6,mask)):
   f.paint(3);r=f.output([(3,4),(40,30),(10,44)],pen=(0,1,bpp,0,col),rop2=r2);assert r==1 and f.nsub==0 and f.fallbacks==0 and f.fb()==drawn([(3,4),(40,30),(10,44)],val,True),(bpp,r2)
  cases.append(f'{bpp}bpp Output: R2_XORPEN (pen XOR screen) and R2_NOT (.804: every bit inverted) are drawn by the CPU whatever the length, never by the engine')
  for r2 in (2,3,5,8,9,10,11,12,14,15,16):
   f.paint(4);r=f.output([(3,4),(40,30)],pen=(0,1,bpp,0,col),rop2=r2);assert r==1 and f.last is None and f.nsub==0 and f.fallbacks==1 and f.fb()==f.bg,(bpp,r2)
  cases.append(f'{bpp}bpp Output: every other raster operation (AND, OR, WHITE, ...) goes to DIBENG unchanged')
  r=f.output([(3,4),(40,30),(10,44)],pen=(0,1,bpp,0,col));assert r==1 and f.nsub==2 and f.fallbacks==0 and [f.last[13:17]]==[[40,30,10,44]];cases.append(f'{bpp}bpp Output: a three-point polyline of long segments is two engine lines')
  f.paint(5);f.reply=0;r=f.output([(3,4),(40,30),(10,44)],pen=(0,1,bpp,0,col));assert r==1 and f.nsub==2 and f.fallbacks==0 and f.fb()==drawn([(3,4),(40,30),(10,44)],col),(f.nsub,f.fallbacks);f.reply=None;cases.append(f'{bpp}bpp Output: segments the engine declines are drawn by the CPU (the same pixels), not handed to DIBENG')
  # short segments stay on the CPU; long ones in the same polyline go to the engine
  f.paint(6);r=f.output([(3,4),(40,30),(43,32)],pen=(0,1,bpp,0,col));assert r==1 and f.nsub==1 and f.fallbacks==0 and f.last[13:17]==[3,4,40,30] and f.fb()==drawn([(40,30),(43,32)],col),(f.nsub,f.fallbacks);cases.append(f'{bpp}bpp Output: a 3-pixel closing segment is drawn by the CPU, the long one before it by the engine')
  f.paint(7);r=f.output([(3,4),(10,6),(50,40)],pen=(0,1,bpp,0,col));assert r==1 and f.nsub==1 and f.fallbacks==0 and f.last[13:17]==[10,6,50,40] and f.fb()==drawn([(3,4),(10,6)],col),(f.nsub,f.fallbacks);cases.append(f'{bpp}bpp Output: a short leading segment is drawn by the CPU, the long one goes to the engine')
  f.paint(8);r=f.output([(3,4),(6,6),(9,9)],pen=(0,1,bpp,0,col));assert r==1 and f.nsub==0 and f.fallbacks==0 and f.fb()==drawn([(3,4),(6,6),(9,9)],col);cases.append(f'{bpp}bpp Output: a polyline of short segments (an Arc or Ellipse outline) is drawn by the CPU in one call: no VxD call, no DIBENG call')
  # .530: styled pens (PS_DASH .. PS_DASHDOTDOT) are DIBENG's
  for style in (1,2,3,4):
   f.paint(9);r=f.output([(2,5),(38,5)],pen=(style,1,bpp,0,col),bkmode=2,bkcolor=0x40ABCDEF);assert r==1 and f.nsub==0 and f.fallbacks==1 and f.fb()==f.bg,(bpp,style)
  cases.append(f'{bpp}bpp Output: styled pens go to DIBENG whole')
  for nm,pts in (('an end point off the screen',[(3,4),(70,30)]),('a zero-length segment',[(3,4),(3,4)])):
   f.paint(10);r=f.output(pts,pen=(0,1,bpp,0,col));assert r==1 and f.nsub==0 and f.fallbacks==1 and f.fb()==f.bg,nm;cases.append(f'{bpp}bpp Output: {nm} stays with DIBENG')
  r=f.output([(3,4),(40,30)],style=4,pen=(0,1,bpp,0,col));assert r==1 and f.nsub==0 and f.fallbacks==1;cases.append(f'{bpp}bpp Output: other styles (scan lines) are passed through')
  r=f.output([(3,4),(40,30)],pen=(0,1,bpp,0,col),clip=(10,9,35,28));assert r==1 and f.nsub==1 and f.last[3]==1 and f.last[19:23]==[10,9,35,28],f.last;cases.append(f'{bpp}bpp Output: the clip rectangle goes to the engine as a clip')
  f.paint(11);r=f.output([(3,4),(14,12),(3,20)],pen=(0,1,bpp,0,col),clip=(5,6,12,18));assert r==1 and f.nsub==0 and f.fallbacks==0 and f.fb()==drawn([(3,4),(14,12),(3,20)],col,clip=(5,6,12,18));cases.append(f'{bpp}bpp Output: short segments that leave the clip rectangle: the CPU draws their visible run only')
  r=f.output([(3,4),(40,30)],pen=(0,1,bpp,0,col),clip=(10,9,10,28));assert r==1 and f.nsub==0 and f.fallbacks==1;cases.append(f'{bpp}bpp Output: an empty clip rectangle stays with DIBENG')
  f.paint(12);fb0=f.fb();f.reply=3;r=f.output([(3,4),(40,30),(43,32)],pen=(0,1,bpp,0,col));assert r==1 and u16(f.u.mem_read(0x20000+f.sym['_wEnabled'][1],2),0)==0 and u16(f.u.mem_read(0x3001c,2),0)&0x10 and f.nsub==1 and f.fallbacks==0 and f.fb()==fb0;f.reply=None # .888 (R10-277): nothing written by the CPU after the lost answer
  cases.append(f'{bpp}bpp Output: an engine lost during a polyline fences the device (BUSY, disabled), is not asked again, and the call ends there: no CPU write into video memory the engine may still use (.888, R10-277)')
  # the VxD's CPU-line option off: the polyline is DIBENG's, whole (no segment goes to the engine from Output)
  g=GDIFB(bpp,feat=0x8002);r=g.output([(3,4),(40,30),(10,44)],pen=(0,1,bpp,0,col));assert r==1 and g.nsub==0 and g.fallbacks==1 and u16(g.dib_args,20)==3 and u16(g.dib_args,16)==0x640 and g.fb()==g.bg;cases.append(f'{bpp}bpp Output with ACCEL_CPULINE off: the polyline goes to DIBENG whole, from the same points')
  # the software cursor in the screen: the VxD's exclusion of the polyline's bounds, then its end
  g=GDIFB(bpp,feat=0x8003|(63<<2)|(63<<8));g.u.mem_write(0x30204,struct.pack('<HH',3,0x4355));g.paint(13);r=g.output([(3,4),(20,9),(8,30)],pen=(0,1,bpp,0,col));assert r==1 and g.acc==[(0x1112,3,4,21,31),(0x110D,)] and g.fb()!=g.bg,g.acc;cases.append(f'{bpp}bpp Output with the software cursor drawn: the VxD excludes the polyline\'s bounding rectangle (right and bottom exclusive) around the CPU drawing')
# v10.91: the forwarders (FastBorder, Strblt, DibToDevice, StretchDIBits, ScanLR, Pixel). .900A (CRITIQUE_R17B_897 S166): the call capture
 # deleted: each is a plain jump to DIBENG with its arguments intact, and the escape's command 4 (VXH_ARM_CALLS) is refused
 f=GDI(32)
 args=bytes((i*7+3)&255 for i in range(40))
 for n in ('FastBorder','StrBlt','DIBTODEVICE_FWD','STRETCHDIBITS_FWD','ScanLR','Pixel'):
  f.fallbacks=0;f.dib_argc=len(args);f.dib_args=None
  assert f.call(n,args,incoming_ds=f.sel['stack'])==1 and f.fallbacks==1 and f.dib_args==args,n
  cases.append(f'{n} is forwarded to DIBENG with its arguments intact (.900A: a plain jump, the capture gone)')
 assert '_vx_rawcap_on' not in f.sym and '_vx_rawcap_buf' not in f.sym;cases.append('the call capture\'s words are gone from the DRV (.900A, S166)')
 ptr=lambda off:struct.pack('<HH',off,f.sel['argument'])
 def esc(cmd):
  f.u.mem_write(0x30800,struct.pack('<IIII',16,0x31485856,cmd,0));f.u.mem_write(0x31000,bytes(4400))
  return f.call('Control',ptr(0x1000)+ptr(0x800)+struct.pack('<H',0x8F72)+ptr(0),incoming_ds=f.sel['stack'])
 assert esc(4)==0;cases.append('the escape refuses VXH_ARM_CALLS (4): no capture to arm (.900A)')

 # .804 / .806B: the StretchDIBits and DibToDevice hooks. SRCCOPY at 1:1 or a whole-number enlargement into the 16 and 32 bpp screen is
 # converted by the driver's CPU straight into the screen (dibcall.c vx_cpu_dib); nothing is sent to the VxD's converter (OP 1134) any
 # more. Each drawn case: the return value, no DIBENG call, no VxD drawing request, the VxD's cursor exclusion of exactly the visible
 # rectangle, and every byte of the screen against the measured rules (tests/gdi_dib/refdib.py).
 rng=random.Random(806);W,H=21,13
 def src_bits(bt,w=W,h=H):return bytes(rng.getrandbits(8) for _ in range(((w*bt+31)//32)*4*h))
 def want(f,bt,w,h,topdown,dest,src,clip,data,pal=(),fmt16=1,rle=None):
  dx,dy,dw,dh=dest;sx,sy,sw,sh=src;e=bytearray(f.bg)
  v=refdib.draw(e,f.pitch,f.gpu.bpp,64,48,dict(W=w,H=-h if topdown else h,bt=bt,fmt16=fmt16,pal=list(pal),bits=data,stride=((w*bt+31)//32)*4,rle=rle),dx,dy,dw//sw,dh//sh,sx,sy,sw,sh,clip)
  return bytes(e),v
 def sdraw(f,bt,topdown,dest,src,clip=None,w=W,h=H,fmt16=1,**kw):
  data=kw.pop('data',None) or src_bits(bt,w,h);f.paint(rng.getrandbits(16));f.bits(data)
  e,v=want(f,bt,w,h,topdown,dest,src,clip,data,kw.get('pal') or (),fmt16)
  r=f.sdibits(bt,w,h,topdown,dest,src,clip=clip,bitsoff=0x3000,**kw)
  assert r==src[3] and f.fallbacks==0 and f.sreqs==[] and f.nsub==0,(r,f.fallbacks,len(f.sreqs),f.nsub)
  assert f.fb()==e,('pixels',bt,dest,src,clip,sum(a!=b for a,b in zip(f.fb(),e)))
  assert f.acc==[(0x1112,)+v,(0x110D,)],(f.acc,v)
 def kept(f,name,**kw):
  f.paint(rng.getrandbits(16));f.bits(src_bits(24))
  r=f.sdibits(bitsoff=0x3000,**kw);assert r==1 and f.fallbacks==1 and f.sreqs==[] and f.nsub==0 and f.fb()==f.bg and f.acc==[],(name,r,f.fallbacks,len(f.sreqs),f.acc);return name
 f=GDIFB(16);rdw=lambda n:u16(f.u.mem_read(0x20000+f.sym[n][1],2),0);wrw=lambda n,v:f.u.mem_write(0x20000+f.sym[n][1],struct.pack('<H',v))
 sdraw(f,24,False,(10,8,42,26),(0,0,21,13));cases.append('StretchDIBits 2x 24-bit bottom-up into 16bpp: drawn by the CPU (5-6-5 truncation), every source pixel 2x2, the visible rectangle excluded from the cursor; the call returns the number of source scan lines; DIBENG and the VxD are not called')
 sdraw(f,32,True,(10,8,63,39),(0,0,21,13));cases.append('StretchDIBits 3x 32-bit top-down: rows from the top of the buffer, the picture clamped to the 64x48 screen')
 sdraw(f,16,False,(10,8,20,14),(3,2,10,7));cases.append('StretchDIBits 555 source rectangle 3,2 10x7 2x: the source rows are counted from the bottom (start row 13-2-7 = 4); enlarged, green keeps its low bit')
 kept(f,'top-down with a source rectangle',bits=24,W=W,H=H,topdown=True,dest=(10,8,20,14),src=(3,2,10,7));cases.append('StretchDIBits top-down DIB with a source rectangle (or a partial bitmap: StartScan/cLines reach the DDI as such a rectangle): stays with DIBENG, only whole top-down bitmaps are taken')
 sdraw(f,24,False,(10,8,20,14),(3,2,10,7),clip=(15,10,22,16));cases.append('StretchDIBits: the clip rectangle narrows what is drawn and what is read (right and bottom exclusive)')
 sdraw(f,24,False,(10,8,20,14),(3,2,10,7),clip=(0,0,500,500));cases.append('StretchDIBits: a clip rectangle larger than the destination changes nothing')
 sdraw(f,24,False,(2,2,16,10),(0,0,8,5));cases.append('StretchDIBits 2x on a small source')
 sdraw(f,24,False,(2,2,3,10),(0,0,1,5));cases.append('StretchDIBits anisotropic 3x2')
 sdraw(f,24,False,(10,8,21,13),(0,0,21,13));cases.append('StretchDIBits 1:1 (a top-down bitmap reaches the driver this way)')
 kept(f,'1:1 top-down with a source rectangle',bits=24,W=21,H=13,topdown=True,dest=(10,8,10,7),src=(3,2,10,7));cases.append('StretchDIBits 1:1 top-down with a source rectangle stays with DIBENG')
 sdraw(f,24,False,(-4,8,42,26),(0,0,21,13));cases.append('StretchDIBits with a negative destination x: drawn from the screen\'s edge, the first source pixel cut')
 sdraw(f,24,False,(10,-6,42,26),(0,0,21,13),clip=(0,0,500,500));cases.append('StretchDIBits with a negative destination y likewise')
 sdraw(f,16,False,(10,8,21,13),(0,0,21,13));cases.append('StretchDIBits 555 1:1 into 16bpp: green\'s new low bit is 0')
 sdraw(f,16,False,(10,8,21,13),(0,0,21,13),compression=3,masks=(0x7C00,0x03E0,0x001F));cases.append('.804: a 5-5-5 BI_BITFIELDS source is the 5-5-5 source')
 sdraw(f,32,False,(10,8,21,13),(0,0,21,13),compression=3,masks=(0xFF0000,0xFF00,0xFF));cases.append('.804: a 32-bit BI_BITFIELDS source with the 8-8-8 masks is the 32-bit source')
 pal40=[(i*0x010203+0x0A0B0C)&0xFFFFFF for i in range(40)];pal16=[(i*0x111111)&0xFFFFFF for i in range(16)];pal2=[0x102030,0xE0D0C0];pal256=[(i*0x010101)&0xFFFFFF for i in range(256)]
 base8=dict(bits=8,W=W,H=H,dest=(10,8,42,26),src=(0,0,21,13),clrused=40,pal=pal40)
 for nm,kw in (('8-bit',dict(bits=8,clrused=40,pal=pal40)),('4-bit',dict(bits=4,clrused=16,pal=pal16)),('1-bit',dict(bits=1,clrused=2,pal=pal2)),('RLE8',dict(bits=8,clrused=40,pal=pal40,compression=1,sizeimage=500)),('RLE4',dict(bits=4,clrused=16,pal=pal16,compression=2,sizeimage=500))):
  d=dict(base8);d.update(kw);kept(f,nm,**d);cases.append(f'StretchDIBits {nm} source at 16bpp: left to DIBENG (it draws palette sources as fast, with its own rounding)')
 kept(f,'565 onto 565',bits=16,W=W,H=H,dest=(10,8,21,13),src=(0,0,21,13),compression=3);cases.append('StretchDIBits 5-6-5 source at 16bpp (the screen\'s own format): left to DIBENG')
 base=dict(bits=24,W=W,H=H,dest=(10,8,42,26),src=(0,0,21,13))
 names=[kept(f,'fGet set (read the screen into a DIB)',**{**base,'fGet':1}),kept(f,'ROP other than SRCCOPY (a 24-bit source is not the screen\'s format)',**{**base,'rop':0x00EE0086}),
  kept(f,'destination not a multiple of the source (21 -> 40)',**{**base,'dest':(10,8,40,26)}),kept(f,'destination height not a multiple',**{**base,'dest':(10,8,42,25)}),
  kept(f,'negative destination width (mirror)',**{**base,'dest':(10,8,-42,26)}),kept(f,'negative destination height (mirror)',**{**base,'dest':(10,8,42,-26)}),
  kept(f,'24-bit BI_BITFIELDS',**{**base,'compression':3}),kept(f,'16-bit BI_BITFIELDS with masks that are neither 5-5-5 nor 5-6-5',**{**base,'bits':16,'compression':3,'masks':(0x001F,0x07E0,0xF800)}),
  kept(f,'32-bit BI_BITFIELDS with other masks',**{**base,'bits':32,'compression':3,'masks':(0xFF,0xFF00,0xFF0000)}),kept(f,'two planes',**{**base,'planes':2}),kept(f,'a header size under 40',**{**base,'hsize':12}),
  kept(f,'source rectangle past the right edge',**{**base,'src':(5,0,21,13)}),kept(f,'source rectangle past the top',**{**base,'src':(0,3,21,13)}),kept(f,'empty source width',**{**base,'src':(0,0,0,13),'dest':(10,8,0,26)}),
  kept(f,'no bits',**{**base,'usebits':False}),kept(f,'no info',**{**base,'useinfo':False}),kept(f,'clip leaves nothing',**{**base,'clip':(60,0,70,20)}),kept(f,'destination entirely off the right edge',**{**base,'dest':(64,8,42,26)}),
  kept(f,'not the screen device',**{**base,'sdev':0x10}),kept(f,'a bitmap 4097 wide',**{**base,'W':4097,'src':(0,0,21,13)})]
 cases.append('StretchDIBits stays with DIBENG, the screen and the cursor untouched, when: '+', '.join(names))
 for why,fl in (('no VRAM flag',f.flags&~0x8000),('BUSY flag',f.flags|0x10),('a 16bpp screen that is not 5-6-5',0x8000)):
  f.u.mem_write(0x3001c,struct.pack('<H',fl));kept(f,why,**base);f.u.mem_write(0x3001c,struct.pack('<H',f.flags))
 cases.append('StretchDIBits stays with DIBENG when the device is not in video memory, is flagged busy, or is a 5-5-5 screen')
 for why,at,v in (('no bits selector',0x3001a,struct.pack('<H',0)),('a pitch of 0',0x3000e,struct.pack('<I',0)),('a bottom-up screen (negative pitch)',0x3000e,struct.pack('<i',-f.pitch))):
  old=bytes(f.u.mem_read(at,len(v)));f.u.mem_write(at,v);kept(f,why,**base);f.u.mem_write(at,old)
 cases.append('.804B: StretchDIBits stays with DIBENG when the screen has no bits selector or no positive pitch')
 wrw('_wEnabled',0);kept(f,'GDI acceleration off',**base);wrw('_wEnabled',1);sdraw(f,24,False,(10,8,42,26),(0,0,21,13));cases.append('StretchDIBits stays with DIBENG when the driver is disabled (wEnabled 0), and is drawn again when it is back')
 f.settled=0;wrw('_wEnabled',0x8001);sdraw(f,24,False,(10,8,42,26),(0,0,21,13));wrw('_wEnabled',1);assert f.settled==1;cases.append('StretchDIBits with the VxD\'s asynchronous-command bit set in wEnabled (v10.425) is still drawn (the command is settled first: OP 1136)')
 # the path mask (escape 0x8F72 command 6): the CPU DIB bit off sends the call to DIBENG; Enable sets every bit again (enable.c)
 mk=f.u.mem_read(0x20000+f.sym['_vx_dib_mask'][1],4);assert u32(mk,0)==0x000FF,hex(u32(mk,0));f.u.mem_write(0x20000+f.sym['_vx_dib_mask'][1],struct.pack('<I',0x000FF&~0x40));kept(f,'CPU DIB path switched off',**base);f.u.mem_write(0x20000+f.sym['_vx_dib_mask'][1],struct.pack('<I',0x000FF)); # .900H: a DWORD, S225-S231 0x800-0x20000; # .900: S160-S162 0x700; .899: S146 fixed on (bit 8 gone); .894: S146 is bit 8 (VXL_ALL 0x1FF)
 sdraw(f,24,False,(10,8,42,26),(0,0,21,13))
 cases.append('.804: the live path mask: with bit 64 clear StretchDIBits goes to DIBENG, with it set again it is drawn')
 # DibToDevice (SetDIBitsToDevice and bottom-up 1:1 StretchDIBits)
 def ddraw(f,bt,x,y,clip,w=21,h=13,fmt16=1,pal=None,**kw):
  data=src_bits(bt,w,h);f.paint(rng.getrandbits(16));f.u.mem_write(0x31100,data)
  if pal:f.u.mem_write(0x31028,struct.pack('<%dI'%len(pal),*pal))
  sx=x-0x10000 if x>32767 else x;e,v=want(f,bt,w,h,False,(sx,y,w,h),(0,0,w,h),clip,data,pal or (),fmt16)
  if pal:kw['masks']=tuple((list(pal)+[0,0,0])[:3]) # (dtd writes three dwords after the header: the table's first entries)
  r=f.dtd(bt,w,h,x,y,0,None,clip,**kw);assert r==h and f.fallbacks==0 and f.sreqs==[] and f.fb()==e and f.acc==[(0x1112,)+v,(0x110D,)],(r,f.fallbacks,f.acc,v)
 ddraw(f,24,10,8,(12,9,30,20));cases.append('DibToDevice: the whole bottom-up bitmap at X,Y, the clip rectangle doing the cropping: drawn by the CPU; the call returns cScans')
 ddraw(f,24,0xFFFD,8,(0,9,30,20));cases.append('DibToDevice with a negative X (a source rectangle drawn at the left edge)')
 ddraw(f,24,10,8,None);cases.append('DibToDevice without a clip rectangle: the picture clamped to the screen')
 ddraw(f,16,50,40,None);cases.append('DibToDevice running off the screen: clamped to 64x48')
 def dkept(name,**kw):
  f.paint(rng.getrandbits(16));r=f.dtd(**kw);assert r==1 and f.fallbacks==1 and f.sreqs==[] and f.fb()==f.bg and f.acc==[],(name,r,f.fallbacks,len(f.sreqs));return name
 names=[dkept('iScan not 0',iscan=2),dkept('cScans not the height',cscans=5),dkept('cScans 0',cscans=0),dkept('top-down bitmap',topdown=True),dkept('BITFIELDS 24-bit',compression=3),dkept('4-bit at 16bpp',bits=4),dkept('no bits',usebits=False),dkept('no info',useinfo=False),dkept('565 BITFIELDS into a 16bpp screen',bits=16,compression=3),dkept('clip leaves nothing',clip=(40,0,50,9))]
 cases.append('DibToDevice stays with DIBENG when: '+', '.join(names))
 # the 32bpp screen: 5-5-5, 5-6-5, 24-bit, palette and RLE sources (32-bit sources are DIBENG's: as fast)
 g=GDIFB(32)
 sdraw(g,24,False,(10,8,42,26),(0,0,21,13));cases.append('StretchDIBits 24-bit into 32bpp: the three bytes, the top byte 0')
 sdraw(g,16,False,(10,8,42,26),(0,0,21,13));cases.append('StretchDIBits 5-5-5 into 32bpp: each 5-bit value v becomes (v<<3)|(7 when odd)')
 sdraw(g,16,False,(10,8,42,26),(0,0,21,13),compression=3,fmt16=2);cases.append('StretchDIBits 5-6-5 BITFIELDS into 32bpp: green (v<<2)|(3 when odd)')
 sdraw(g,16,False,(10,8,42,26),(0,0,21,13),compression=3,masks=(0x7C00,0x03E0,0x001F));cases.append('.804: StretchDIBits at 32bpp with 5-5-5 BITFIELDS masks is drawn as 5-5-5 (.803 left it to DIBENG)')
 kept(g,'odd masks',bits=16,W=21,H=13,dest=(10,8,42,26),src=(0,0,21,13),compression=3,masks=(0xF800,0x07C0,0x003F));cases.append('StretchDIBits at 32bpp with BITFIELDS masks that are neither 5-5-5 nor 5-6-5 stays with DIBENG')
 kept(g,'32 onto 32',bits=32,W=21,H=13,dest=(10,8,42,26),src=(0,0,21,13));cases.append('StretchDIBits 32-bit into 32bpp stays with DIBENG (as fast there)')
 # .532: a V4 (108) or V5 (124) header carries its masks inside it at 40: those decide, not the bytes after the header
 for hs in (108,124):
  sdraw(g,16,False,(10,8,42,26),(0,0,21,13),compression=3,hsize=hs,tail=(0x7C00,0x03E0,0x001F),fmt16=2)
  sdraw(g,16,False,(10,8,42,26),(0,0,21,13),compression=3,hsize=hs,masks=(0x7C00,0x03E0,0x001F),tail=(0xF800,0x07E0,0x001F),fmt16=1)
 kept(g,'header 44',bits=16,W=21,H=13,dest=(10,8,42,26),src=(0,0,21,13),compression=3,hsize=44);cases.append('.532: a V4 or V5 BITFIELDS header\'s masks are the ones inside the header (the bytes after it do not count); a header size between 40 and 52 stays with DIBENG')
 sdraw(g,8,False,(10,8,42,26),(0,0,21,13),clrused=40,pal=pal40);cases.append('StretchDIBits 8-bit into 32bpp: the colour table of the header (biClrUsed 40 entries); an index past the table is 0')
 sdraw(g,8,False,(10,8,42,26),(0,0,21,13),clrused=0,pal=pal256);cases.append('StretchDIBits 8-bit with biClrUsed 0: all 256 entries')
 sdraw(g,8,True,(10,8,42,26),(0,0,21,13),clrused=40,pal=pal40);cases.append('StretchDIBits 8-bit top-down whole bitmap is taken')
 sdraw(g,4,False,(10,8,42,26),(0,0,21,13),clrused=0,pal=pal16);sdraw(g,4,False,(11,8,57,26),(1,0,19,13),clrused=9,pal=pal16[:9]);cases.append('StretchDIBits 4-bit into 32bpp (16 entries, and biClrUsed 9 from an odd first column)')
 sdraw(g,1,False,(10,8,42,26),(0,0,21,13),clrused=0,pal=pal2);sdraw(g,1,True,(10,8,21,13),(0,0,21,13),clrused=2,pal=pal2);sdraw(g,1,False,(9,8,18,26),(3,0,18,13),clrused=2,pal=pal2);cases.append('StretchDIBits 1-bit into 32bpp: bottom-up, top-down whole, and from a column inside a byte')
 kept(g,'4-bit top-down rect',bits=4,W=W,H=H,topdown=True,dest=(10,8,20,14),src=(3,2,10,7),clrused=16,pal=pal16);cases.append('StretchDIBits 4-bit top-down with a source rectangle stays with DIBENG (as every top-down sub-rectangle)')
 for bt,comp,pal in ((8,1,pal40+[0]*216),(4,2,pal16)):
  for dest,src,clip in (((10,8,21,13),(0,0,21,13),None),((10,8,42,26),(0,0,21,13),(15,3,50,30)),((5,4,30,21),(2,3,10,7),None)):
   rows=[[rng.randrange(40 if bt==8 else 16) for _ in range(W)] for _ in range(H)];st=refdib.rle_encode(rows,W,bt,rng);dec=refdib.rle_decode(st,W,H,bt);assert dec
   g.paint(rng.getrandbits(16));g.bits(st);e=bytearray(g.bg);v=refdib.draw(e,g.pitch,32,64,48,dict(W=W,H=H,bt=bt,pal=pal,bits=b'',stride=0,rle=dec),dest[0],dest[1],dest[2]//src[2],dest[3]//src[3],src[0],src[1],src[2],src[3],clip)
   r=g.sdibits(bt,W,H,False,dest,src,clip=clip,bitsoff=0x3000,clrused=40 if bt==8 else 16,pal=pal[:40] if bt==8 else pal,compression=comp,sizeimage=len(st));assert r==src[3] and g.fallbacks==0 and g.sreqs==[] and g.fb()==bytes(e) and g.acc==[(0x1112,)+v,(0x110D,)],(bt,dest,r,g.fallbacks)
  cases.append(f'StretchDIBits RLE{bt} into 32bpp: a stream that covers every pixel once is decoded a row at a time and drawn (1:1, 2x clipped, a source rectangle)')
  bad=bytearray(st);bad[-1]=2;bad+=b'\x01\x01\x00\x01' # the end-of-bitmap made a delta
  for nm,stream,size in (('a delta',bytes(bad),len(bad)),('no end-of-bitmap',st[:-2],len(st)-2),('biSizeImage 0',st,0),('a stream over 64 KB',st,0x10000),('a short row',bytes([3,1,0,0])+st,len(st)+4)):
   g.paint(rng.getrandbits(16));g.bits(stream);r=g.sdibits(bt,W,H,False,(10,8,21,13),(0,0,21,13),bitsoff=0x3000,clrused=16,pal=pal16,compression=comp,sizeimage=size);assert r==1 and g.fallbacks==1 and g.fb()==g.bg and g.acc==[],(bt,nm,r,g.fallbacks)
  cases.append(f'StretchDIBits RLE{bt}: a stream with a delta, without its end, with a short row, without or over the size limit is checked whole first and left to DIBENG with nothing drawn')
 for nm,kw in (('a translation table (index colours)',dict(trans=True)),('biClrUsed over 256',dict(clrused=300)),('BITFIELDS on an 8-bit bitmap',dict(compression=3)),('RLE8 without biSizeImage',dict(compression=1)),('RLE4 compression on an 8-bit bitmap',dict(compression=2,sizeimage=100)),('RLE8 top-down',dict(compression=1,sizeimage=100,topdown=True)),
  ('4-bit with biClrUsed 17',dict(bits=4,clrused=17,pal=pal16)),('1-bit with biClrUsed 3',dict(bits=1,clrused=3,pal=pal2)),('1-bit with a translation table',dict(bits=1,clrused=2,pal=pal2,trans=True)),('4-bit RLE8 mismatch',dict(bits=4,clrused=16,pal=pal16,compression=1,sizeimage=50)),('1-bit with any compression',dict(bits=1,clrused=2,pal=pal2,compression=1,sizeimage=50))):
  d=dict(base8);d.update(kw);kept(g,nm,**d);cases.append('StretchDIBits palette source with '+nm+': stays with DIBENG')
 ddraw(g,16,10,8,(12,9,30,20),compression=3,fmt16=2);cases.append('DibToDevice at 32bpp with a 5-6-5 bitmap is drawn as 5-6-5')
 for nb in (1,4):
  ddraw(g,nb,10,8,(12,9,30,20),pal=pal2 if nb==1 else pal16);cases.append(f'DibToDevice of a {nb}-bit bitmap at 32bpp is drawn 1:1 from its colour table')
 f.paint(1);r=f.dtd(4,21,13,10,8,0,None,(12,9,30,20));assert r==1 and f.fallbacks==1 and f.sreqs==[] and f.fb()==f.bg;cases.append('DibToDevice of a 4-bit bitmap at 16bpp stays with DIBENG')
 # the source read before the screen is taken (.806, .806B): a bitmap over 64 KB behind a 64 KB selector goes through the scratch selector
 # (DPMI 0, 7, 8), and its rows are touched every 4 KB before the cursor is excluded
 data=src_bits(24,60,40);g.paint(77);g.bits(data);e,v=want(g,24,60,40,False,(2,3,60,40),(0,0,60,40),None,data);g.order=[];g.watch=True
 r=g.sdibits(24,60,40,False,(2,3,60,40),(0,0,60,40),bitsoff=0x3000);g.watch=False;assert r==40 and g.fb()==e and g.acc==[(0x1112,)+v,(0x110D,)]
 span=((60*3+3)//4*4)*40;assert g.order[:4]==[0x33000,0x34000,0x33000+span-1,'x'] and g.order[-1]=='x' and len(g.order)>60*40,[hex(a) if a!='x' else a for a in g.order[:5]]
 cases.append('.806B: the source rows are read (first byte, a byte every 4 KB, the last byte) before the cursor is excluded and the first pixel is written')
 return cases
if __name__=='__main__':
 c=checks();(ROOT/'verification'/'FRONTEND.json').write_text(json.dumps({'passed':len(c),'cases':c,'scope':__doc__},indent=2)+'\n');print(f'{len(c)} compiled-Win16 checks passed')
