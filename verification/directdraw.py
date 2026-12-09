#!/usr/bin/env python3
"""Execute the built PE HAL callbacks, bridging IOCTL packets to the built VxD.
The DirectDraw runtime, Win98 loader, allocation and monitor are synthetic.
"""
import struct,re,json,random
from engine import GPU,FB,ARENA,pack
from flip import geometry,REQ,REP
from validate import ROOT,u16,u32
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
from unicorn.x86_const import *
class HAL:
 def __init__(self,bpp=32,geo=None,ovl=0,pre=None,**gpu_attrs):
  self.gpu=GPU(bpp);self.u=Uc(UC_ARCH_X86,UC_MODE_32);u=self.u
  if geo:geometry(self.gpu,geo[0],geo[1],bpp)
  if pre:pre(self.gpu) # .900B (R10-418): the VxD's state set before DriverInit (its mode table)
  # .880 (R10-130): the overlay mask is fixed in the VxD (961); ovl no longer sets it (the 0xF8000000 control is gone)
  for k,v in gpu_attrs.items():setattr(self.gpu,k,v)
  b=(ROOT/'driver'/'VXDDRAW.DLL').read_bytes();h=u32(b,60);opt=h+24;self.base=u32(b,opt+28)
  self.sections=[];u.mem_map(self.base,(u32(b,opt+56)+4095)&~4095);u.mem_write(self.base,b[:u32(b,opt+60)])
  for i in range(u16(b,h+6)):
   a=opt+u16(b,h+20)+i*40;v=u32(b,a+12);n=u32(b,a+16);off=u32(b,a+20)
   self.sections.append((v,max(n,u32(b,a+8)),off));u.mem_write(self.base+v,b[off:off+n])
  u.mem_map(0x10000000,0x10000);u.mem_map(0,0x200000);u.mem_map(ARENA,0x100000);u.mem_map(FB,0x800000) # the CPU fallback writes video memory directly (.900A: 8 MB, R10-385 copies a 1024x768 screen)
  self.sym={}
  for line in (ROOT/'verification'/'VXDDRAW.map').read_text().splitlines():
   m=re.match(r'([0-9a-fA-F]{8})[ +*]+(\S+)',line)
   if m:self.sym[m[2]]=int(m[1],16)
   else: # .813: a static (Watcom's map marks it with s) under its own key, so a test can read the HAL's tables
    m=re.match(r'([0-9a-fA-F]{8})s[ +*]+(\S+)',line)
    if m:self.sym.setdefault('static:'+m[2],int(m[1],16))
  self.imports={};p=self.base+u32(b,opt+104);slot=0
  while self.word(p+12):
   dll=self.string(self.base+self.word(p+12));thunk=self.word(p) or self.word(p+16);iat=self.word(p+16);j=0
   while self.word(self.base+thunk+4*j):
    rva=self.word(self.base+thunk+4*j);name=self.string(self.base+rva+2);stub=0x10000000+16*slot;slot+=1
    self.imports[name]=stub;u.mem_write(self.base+iat+4*j,pack([stub]));u.mem_write(stub,b'\xc3')
    u.hook_add(UC_HOOK_CODE,self.import_call,(name,dll),stub,stub);j+=1
   p+=20
  # Shared Win16 context and HDA, at the ABI offsets verified separately.
  self.context=ARENA;self.hda=ARENA+0x7000 # the context is 27492 bytes (0x6B64)
  u.mem_write(self.context,bytes(27492));u.mem_write(self.context,pack([27492,FB,0x1000000]));u.mem_write(self.context+704,pack([self.hda]))
  u.mem_write(self.hda,bytes(self.gpu.u.mem_read(self.gpu.hda,320)))
  self.gpu.u.mem_write(self.gpu.addr('vx_status'),pack([0x38395856,124,0x10002]))
  self.call('_DllMain@12',(self.base,1,0));assert self.call('_DriverInit@4',(self.context,))==1
  self.dst=ARENA+0x8000;self.src=ARENA+0x8200;self.dg=ARENA+0x8400;self.sg=ARENA+0x8600;self.bd=ARENA+0x8800
  self.surface(self.dst,self.dg,0x10000,256,50,32);self.surface(self.src,self.sg,0x20000,384,45,40)
 SYNC=0x40000 # the HAL and the engine model are separate emulators: keep their copies of video memory coherent around each hand-over
 def to_gpu(self):self.gpu.u.mem_write(FB,bytes(self.u.mem_read(FB,self.SYNC)))
 def to_hal(self):self.u.mem_write(FB,bytes(self.gpu.u.mem_read(FB,self.SYNC)))
 def word(self,p):return u32(self.u.mem_read(p,4),0)
 def string(self,p):return bytes(self.u.mem_read(p,160)).split(b'\0')[0].decode('ascii')
 def arg(self,i):return self.word(self.u.reg_read(UC_X86_REG_ESP)+4+4*i)
 def import_call(self,u,a,z,data):
  name,dll=data;args=0;ret=1
  if name=='CreateFileA':
   args=7;path=self.string(self.arg(0))
   if path in ('C:\\VXDDRAW.LOG','C:\\VXD3D.LOG'):ret=0x77 # diagnostic logs, discarded (v10.191: the HAL event log)
   else:assert path=='\\\\.\\VX85598';ret=0x66
  elif name in ('WriteFile',):args=5
  elif name=='SetFilePointer':args=4;ret=0
  elif name=='GetTickCount':args=0;ret=1234
  elif name=='GetLastError':args=0;ret=31 # v10.479: after a failed VxD call (ERROR_GEN_FAILURE)
  elif name=='Sleep':args=1;ret=0 # v10.218: the HAL waits between busy retries
  elif name=='GetCurrentThreadId':args=0;ret=getattr(self,'tid',0x2000) # .819: a thread per process can be set (the handle slot's thread check)
  elif name=='GetFileSize':args=2;ret=0
  elif name=='SetEndOfFile':args=1;ret=1
  elif name=='GetFileAttributesA':args=1;ret=0xFFFFFFFF # no diagnostic marker file
  elif name=='GetCurrentProcessId':args=0;ret=0x1000
  elif name=='InterlockedExchange':
   args=2;p=self.arg(0);ret=self.word(p);u.mem_write(p,pack([self.arg(1)]))
  elif name in ('InterlockedIncrement','InterlockedDecrement'): # .737: the Blt signature slot claim
   args=1;p=self.arg(0);ret=(self.word(p)+(1 if name=='InterlockedIncrement' else -1))&0xFFFFFFFF;u.mem_write(p,pack([ret]))
  elif name=='GetModuleFileNameA':
   args=3;text=b'C:\\TEST\\BENCH.EXE\0';u.mem_write(self.arg(1),text);ret=len(text)-1
  elif name=='DeviceIoControl':
   args=8;code=self.arg(1);ip,n,op,z=self.arg(2),self.arg(3),self.arg(4),self.arg(5)
   if code in getattr(self,'fail_ioctl',()):ret=0;blob=None # v10.479: a VxD call made to fail
   elif code==0x85500001:blob=bytes(self.gpu.u.mem_read(self.gpu.addr('vx_status'),124))
   elif code==0x85500016:
    self.gpu.call('VX2D_stats',(ARENA+0x5000,));blob=bytes(self.gpu.u.mem_read(ARENA+0x5000,80))
   elif code==0x85500017:self.acc_log=getattr(self,'acc_log',[])+[self.word(ip)];blob=pack([self.gpu.call('VX2D_access',(self.word(ip),))]) # .863: the actions recorded
   elif code==0x85500012:
    v=self.word(ip);self.ctrl_log=getattr(self,'ctrl_log',[])+[v];self.gpu.call('VX2D_control',(v,ARENA+0x5100));blob=bytes(self.gpu.u.mem_read(ARENA+0x5100,16))
   elif code==0x85500015:
    assert n==372
    q=list(struct.unpack('<93I',u.mem_read(ip,n)));self.last=q;self.subs=getattr(self,'subs',[])+[q];self.to_gpu();blob=pack([self.gpu.submit(q)]);self.to_hal() # .900A: every request kept (R10-385's copies)
   elif code==0x8550001B:
    assert n==1040 and z==4;self.gpu.u.mem_write(ARENA+0x7000,bytes(u.mem_read(ip,n)));blob=pack([self.gpu.call('VX_dac_h',tuple(struct.unpack('<4I',bytes(self.gpu.u.mem_read(ARENA+0x7000,16))))+(ARENA+0x7010,))])
   elif code==0x85500018:
    assert n==16 and z==64;self.gpu.u.mem_write(REQ,bytes(u.mem_read(ip,16)));self.gpu.call('VX_flip_control',(REQ,REP));blob=bytes(self.gpu.u.mem_read(REP,64))
    if getattr(self,'flip_result',None) is not None:blob=pack([self.flip_result])+blob[4:] # .705: the VxD's answer replaced (a timed-out blank wait)
   elif code==0x8550001C:
    assert n==80 and z==64;self.gpu.u.mem_write(REQ,bytes(u.mem_read(ip,n)));self.gpu.call('VX2D_ovl',(REQ,REP));blob=bytes(self.gpu.u.mem_read(REP,64))
   elif code==0x85500022: # v10.389: TEXDBG 0xBD 0x81 at a flip (the thread's run time): answered as the VxD does
    if n==8 and self.word(ip)==0xBC and self.word(ip+4)==0x4DF0006:blob=pack([0xBC,0x4DF0006,getattr(self,'pink_force',0),0,0,0,0,0]) # .900C: the pink draws' tester switch (off)
    elif n==8 and self.word(ip)==0xBC and self.word(ip+4)==0x4DF0003:blob=pack([0xBC,0x4DF0003,1,getattr(self,'spd888',0),0,0,0,0]) # .888: the sixth speed word (S123-S125, S127, S128, S130-S132, S135 on; the fifth word gone)
    else:
     assert n==8 and z==32 and (self.word(ip)==0xBD or (self.word(ip)==0xBC and self.word(ip+4) in (0x44B,0x46D0003,0x4E10000)));blob=pack([self.word(ip),self.word(ip+4),0,(1|(getattr(self,'spd880',0x3FFF)<<8)) if self.word(ip)==0xBC and self.word(ip+4)==0x44B else 0,1 if self.word(ip)==0xBC and self.word(ip+4)==0x44B else 0,1 if self.word(ip)==0xBC and self.word(ip+4)==0x44B else 0,0,getattr(self,'vbuf',0) if self.word(ip)==0xBC and self.word(ip+4)==0x44B else 0]) # .752: o[2] the T&L's cached boxes (1), o[7] the HAL's vertex buffers (0 at boot; a test sets vbuf) # .681: o[7] bit 1 ACCEL_D3D_TNPF; .680: o[7] ACCEL_D3D_TNFASTIX 1; .677: ACCEL_D3D_PCLGATE, ACCEL_D3D_SPECSE 1, 1; .680: o[6] ACCEL_D3D_HWCULL 0 in the emulator (its draws cull on the CPU) # .675: BC 44B at the DLL's start (.676: ACCEL_D3D_PRECULL, ACCEL_D3D_IXSKIP: 1, 1) # .628: BC 446 = ACCEL_STRETCH3D (0: the CPU's stretch, as these checks expect)
   elif code==0x85500028: # v10.432: VX_IOCTL_LOCKMEM (the VxD's own rules are checked in native3d.py): recorded, answered as locked
    assert n==12 and z==16;q=list(struct.unpack('<3I',u.mem_read(ip,12)));self.locks=getattr(self,'locks',[])+[q]
    pages=((q[1]+q[2]-1)>>12)-(q[1]>>12)+1;blob=pack([pages,q[1]&~4095,1,1])
   elif code==0x85500026: # .900B (R10-418): VX_IOCTL_PROBE, DriverInit's sub 8 (the low-resolution modes): answered by the VxD's own VX_probe
    assert n==8 and z==256;self.probes=getattr(self,'probes',[])+[self.word(ip)];self.gpu.u.mem_write(REQ,bytes(u.mem_read(ip,8)));self.gpu.call('VX_probe',(REQ,2,ARENA+0x7800));blob=bytes(self.gpu.u.mem_read(ARENA+0x7800,256))
   else:raise AssertionError(('unexpected IOCTL',hex(code)))
   if blob is not None:assert len(blob)==z;u.mem_write(op,blob);u.mem_write(self.arg(6),pack([z]))
  elif name=='EnumDisplaySettingsA':args=3;ret=0
  elif name in ('SetEnvironmentVariableA','GetEnvironmentVariableA'): # .818 (F9): the HAL's handle cookie (VXDDRAW_DEV), one environment a process
   env=self.__dict__.setdefault('envs',{}).setdefault(getattr(self,'pid',0x1000),{});key=self.string(self.arg(0))
   if name=='SetEnvironmentVariableA':
    args=2;ret=1
    if self.arg(1):env[key]=self.string(self.arg(1))
    else:env.pop(key,None)
   else:
    args=3;v=env.get(key);self.env_reads=getattr(self,'env_reads',0)+1
    if v is None:ret=0
    elif len(v)+1>self.arg(2):ret=len(v)+1
    else:u.mem_write(self.arg(1),v.encode('latin-1')+b'\0');ret=len(v)
  elif name=='VirtualQuery': # .818: the recorder's buffer checked (vxr_mine): the region VirtualAlloc gave it
   args=3;q=self.arg(0);rm=getattr(self,'rec_mem',None)
   if rm and rm[0]<=q<rm[0]+rm[1]:u.mem_write(self.arg(1),pack([rm[0],rm[0],4,rm[1],0x1000,4,0x20000]));ret=28
   else:u.mem_write(self.arg(1),pack([q&~4095,0,0,4096,0x10000,1,0]));ret=28
  elif name in ('IsBadReadPtr','IsBadWritePtr'): # v10.474: 0 only when the range is mapped (the Blt signatures scan the stack for return addresses)
   args=2;ret=0
   try:
    if self.arg(1):u.mem_read(self.arg(0),self.arg(1))
   except Exception:ret=1
  elif name=='GlobalAlloc':args=2;ret=ARENA+0x80000;self.allocs=getattr(self,'allocs',0)+1
  elif name=='GlobalFree':args=1;ret=0
  elif name in ('CloseHandle','DisableThreadLibraryCalls','FlushFileBuffers'):args=1
  elif name=='CreateMutexA': # .863 (68c): a process's first device claim under a mutex named for its ID
   args=3;nm=self.string(self.arg(2));assert nm.startswith('VXDDEV_') and len(nm)==15,nm;self.mutexes=getattr(self,'mutexes',[])+[nm];ret=0x4D0
  elif name=='WaitForSingleObject':args=2;assert self.arg(0)==0x4D0;ret=0
  elif name=='ReleaseMutex':args=1;assert self.arg(0)==0x4D0;ret=1
  elif name=='wsprintfA':args=0;u.mem_write(self.arg(0),b'\0');ret=0 # cdecl: the caller pops; the event line is discarded
  else:raise AssertionError(('unexpected import executed',name,dll))
  sp=u.reg_read(UC_X86_REG_ESP);dest=self.word(sp);u.reg_write(UC_X86_REG_EAX,ret);u.reg_write(UC_X86_REG_ESP,sp+4+4*args);u.reg_write(UC_X86_REG_EIP,dest)
 def call(self,n,args=()):
  sp=0x1f0000;self.u.mem_write(sp,pack([0xf0000,*args]));self.u.reg_write(UC_X86_REG_ESP,sp)
  self.u.emu_start(self.sym[n],0xf0000,count=2000000)
  assert self.u.reg_read(UC_X86_REG_EIP)==0xf0000 and self.u.reg_read(UC_X86_REG_ESP)==sp+4+4*len(args),n
  return self.u.reg_read(UC_X86_REG_EAX)
 def surface(self,l,g,offset,pitch,w,h):
  self.u.mem_write(l,bytes(128));self.u.mem_write(l+4,pack([g]));self.u.mem_write(l+32,pack([0x4000])) # DDSCAPS_VIDEOMEMORY
  self.u.mem_write(g,bytes(72));self.u.mem_write(g+20,pack([FB+offset,pitch]));self.u.mem_write(g+28,struct.pack('<HH',h,w))
  self.u.mem_write(l+52,pack([0x1234,0x1234,0x1234,0x1234]))
 def blt(self,flags=0x1000000,key=0,clip=None,fill=False,rop=0x00cc0020):
  b=bytearray(204);struct.pack_into('<II4iI4iII',b,0,0,self.dst,7,6,26,19,0 if fill else self.src,2,3,21,16,flags,0)
  struct.pack_into('<I',b,52,100);struct.pack_into('<I',b,60,rop);struct.pack_into('<I',b,132,0x1234)
  struct.pack_into('<4I',b,136,key,key,key,key)
  if clip:
   at=ARENA+0x9000;self.u.mem_write(at,b''.join(struct.pack('<4i',*r) for r in clip));struct.pack_into('<I',b,160,1);struct.pack_into('<II',b,196,len(clip),at)
  self.u.mem_write(self.bd,bytes(b));n=len(self.gpu.commands);self.to_hal();rc=self.call('_VXBlit@4',(self.bd,));hr=self.word(self.bd+152);self.to_gpu()
  return rc,hr,len(self.gpu.commands)-n

def checks():
 cases=[]
 for bpp in (16,32):
  h=HAL(bpp);g=h.gpu
  assert h.word(h.context+616+8*4)==h.sym['_VXBlit@4'];cases.append(f'{bpp}bpp HAL initialization and callback pointer')
  lock=ARENA+0xa000
  h.u.mem_write(lock,pack([0,h.dst])+bytes(40));assert h.call('_VXLock@4',(lock,))==0 and g.excluded==0
  h.surface(h.dst,h.dg,0,g.pitch,64,48)
  assert h.call('_VXLock@4',(lock,))==0 and g.excluded==1
  assert h.call('_VXUnlock@4',(lock,))==0 and g.excluded==0
  cases.append(f'{bpp}bpp DirectDraw primary Lock/Unlock excludes and restores cursor')
  # .657: the bracket a Lock opened is ended by its Unlock even when the surface no longer describes as the primary (was: described again);
  # a Lock while the engine is busy opens none, and its Unlock closes none (another bracket stays open)
  assert h.call('_VXLock@4',(lock,))==0 and g.excluded==1
  h.surface(h.dst,h.dg,0x10000,256,50,32);assert h.call('_VXUnlock@4',(lock,))==0 and g.excluded==0,'the Unlock left the bracket open'
  h.surface(h.dst,h.dg,0,g.pitch,64,48);g.lab=True;assert h.call('_VXLock@4',(lock,))==0 and g.excluded==0;g.lab=False
  g.begin();assert h.call('_VXUnlock@4',(lock,))==0 and g.excluded==1,'the Unlock closed a bracket its Lock never opened';g.end()
  cases.append(f'{bpp}bpp primary Lock/Unlock bracket kept by surface (.657)')
  # .863 (REVIEW_862_QUICK 68e): a video-memory texture's writing Lock and its Unlock: the Unlock is one VxD call, action 6 (the strobe
  # flag with the status query), never action 4 (gone) beside an action 3
  tl,tg,tk=ARENA+0xb000,ARENA+0xb200,ARENA+0xb400;h.surface(tl,tg,0x20000,256,50,32);h.u.mem_write(tl+32,pack([0x5000]))
  h.u.mem_write(tk,pack([0,tl])+bytes(40));h.acc_log=[]
  assert h.call('_VXLock@4',(tk,))==0;n0=len(h.acc_log);assert h.call('_VXUnlock@4',(tk,))==0
  assert h.acc_log[n0:]==[6],('the texture Unlock\'s VxD calls',h.acc_log)
  assert 4 not in h.acc_log
  # .863 (REVIEW_862A 68e): its read-only Lock: the Unlock sends the status query only (3), no strobe
  h.u.mem_write(tk+40,pack([0x10]));n0=len(h.acc_log)
  assert h.call('_VXLock@4',(tk,))==0;n1=len(h.acc_log);assert h.call('_VXUnlock@4',(tk,))==0
  assert h.acc_log[n1:]==[3],('the read-only texture Unlock\'s VxD calls',h.acc_log[n0:])
  h.u.mem_write(tk+40,pack([0]))
  cases.append(f'{bpp}bpp .863: a read-only texture Lock\'s Unlock does not strobe (68e)')
  cases.append(f'{bpp}bpp .863: a texture Unlock is one VxD call (action 6)')
  # .706 (a review of .703): a primary destroyed while locked closes its Lock's bracket (it stayed open until the process ended)
  assert h.call('_VXLock@4',(lock,))==0 and g.excluded==1
  ds=ARENA+0xa100;h.u.mem_write(ds,pack([0,h.dst,0,0]));h.call('_VXDestroySurface@4',(ds,))
  assert g.excluded==0,'the destroyed primary left its Lock\'s bracket open'
  cases.append(f'{bpp}bpp .706: a primary destroyed while locked closes its cursor bracket')
  h.surface(h.dst,h.dg,0x10000,256,50,32)
  desc=ARENA+0xa100;can=ARENA+0xa200
  h.u.mem_write(desc,bytes(108));h.u.mem_write(desc,pack([108]));h.u.mem_write(desc+104,pack([0x4040]));h.u.mem_write(can,pack([0,desc,0,0,0]))
  assert h.call('_VXCanCreate@4',(can,))==1 and h.word(can+12)==0
  for cap in (0x1000,0x80,0x20000):
   h.u.mem_write(desc+104,pack([cap]));assert h.call('_VXCanCreate@4',(can,))==1 and h.word(can+12)!=0
  h.u.mem_write(desc+104,pack([0x800]));assert h.call('_VXCanCreate@4',(can,))==0 and h.word(can+12)==0
  cases.append(f'{bpp}bpp CanCreate rejects texture/overlay/z-buffer requests and leaves system-memory surfaces to the runtime')
  for cap in (0x10,8,0x18|0x200|0x4000,0x20|0x4000):
   h.u.mem_write(desc+104,pack([cap]));assert h.call('_VXCanCreate@4',(can,))==1 and h.word(can+12)==0,cap
  cases.append(f'{bpp}bpp CanCreate accepts flip chains when the VxD verified flipping')
  for name,flags,fill,key in [('fill',0x1000400,True,0),('copy',0x1000000,False,0),('source key',0x1008000,False,0x1234),('destination key',0x1002000,False,0x1234),('source override',0x1010000,False,0),('destination override',0x1004000,False,0)]:
   g.prefill(0x10000,256,50,32);g.prefill(0x20000,384,45,40);before=g.snapshot();rc,hr,n=h.blt(flags,key,fill=fill)
   assert (rc,hr,n)==(1,0,1),(name,rc,hex(hr),n)
   assert g.snapshot()==g.reference(h.last,before),name;cases.append(f'{bpp}bpp DirectDraw {name} -> VxD -> native engine')
  if bpp==32:
   # HCM Core/2D p79: alpha always passes key comparison.
   h.u.mem_write(h.sg+20,pack([FB+0x20000]));key=0x1234
   for y in range(40):
    g.u.mem_write(FB+0x20000+y*384,pack([(0xA5000000 if x&1 else 0xFF000000)|key for x in range(45)]))
   before=g.snapshot();assert h.blt(0x1008000,key)==(1,0,1);assert g.snapshot()==before
   cases.append('32bpp XRGB source key ignores differing unused alpha bytes')
  assert h.blt(clip=[(8,7,15,13),(16,14,24,18)])==(1,0,2);cases.append(f'{bpp}bpp DirectDraw clip list')
  # v10.84: DDBLT_ROP with a ROP other than SRCCOPY (VX2ROP: exact on the engine). Source ROPs between video surfaces are one engine copy, BLACKNESS/WHITENESS/DSTINVERT are engine fills,
  # anything that needs a pattern, a key, a clip list, or the CPU goes back to the runtime before a command is sent.
  for rop in (0x008800C6,0x00EE0086,0x00660046,0x00330008,0x00440328,0x001100A6,0x00BB0226):
   g.prefill(0x10000,256,50,32);g.prefill(0x20000,384,45,40);before=g.snapshot();rc,hr,n=h.blt(0x1020000,rop=rop)
   assert (rc,hr,n)==(1,0,1),(hex(rop),rc,hr,n);assert h.last[25]==(rop>>16)&255 and g.snapshot()==g.reference(h.last,before),hex(rop);cases.append(f'{bpp}bpp DirectDraw ROP {(rop>>16)&255:02x} source copy -> engine')
  for rop in (0x00000042,0x00FF0062,0x00550009):
   g.prefill(0x10000,256,50,32);before=g.snapshot();rc,hr,n=h.blt(0x1020000,fill=True,rop=rop)
   assert (rc,hr,n)==(1,0,1),(hex(rop),rc,hr,n);assert h.last[2]==1 and h.last[25]==(rop>>16)&255 and g.snapshot()==g.reference(h.last,before),hex(rop);cases.append(f'{bpp}bpp DirectDraw ROP {(rop>>16)&255:02x} without a source -> engine fill')
  assert h.blt(0x1020000,fill=True,rop=0x00AA0029)==(1,0,0);cases.append(f'{bpp}bpp DirectDraw ROP AA (destination unchanged) is handled with no command')
  for name,kw in (('pattern ROP',dict(rop=0x00FB0A09)),('pattern fill ROP',dict(rop=0x00F00021,fill=True)),('ROP with a source key',dict(flags=0x1028000,key=0x1234,rop=0x008800C6)),('ROP with extra high bits',dict(rop=0x018800C6))):
   rc,hr,n=h.blt(kw.pop('flags',0x1020000),kw.pop('key',0),**kw);assert (rc,hr,n)==(0,0,0),(name,rc,hr,n);cases.append(f'{bpp}bpp DirectDraw {name} goes back to the runtime before any command')
  for flags in (0x1000000|0x2000000,0x1000000|0x100,0x1000000|0xa000):
   assert h.blt(flags)[0::2]==(0,0);cases.append(f'{bpp}bpp reject unsupported flags {flags:x} before command')
  # v10.58zb: when the engine declines a blit the HAL finishes it on the CPU (DirectDraw's own code cannot blit video surfaces).
  g.call('VX2D_control',(2,ARENA+0x5000))
  def cpu(name,flags,key=0,fill=False,clip=None):
   g.prefill(0x10000,256,50,32);g.prefill(0x20000,384,45,40);before=g.snapshot();rc,hr,n=h.blt(flags,key,clip=clip,fill=fill)
   assert (rc,hr,n)==(1,0,0),(name,rc,hex(hr),n)
   if clip:
    want=before
    for r in clip:
     q=list(h.last);q[3]|=1;q[19:23]=list(r);want=g.reference(q,want)
   else:want=g.reference(h.last,before)
   assert g.snapshot()==want,name;cases.append(f'{bpp}bpp CPU fallback {name} matches the engine model')
  for name,flags,fill,key in [('fill',0x1000400,True,0),('copy',0x1000000,False,0),('source key',0x1008000,False,0x1234),('destination key',0x1002000,False,0x1234),('source override',0x1010000,False,0),('destination override',0x1004000,False,0)]:
   cpu(name,flags,key,fill)
  cpu('clip list copy',0x1000000,clip=[(8,7,15,13),(16,14,24,18)])
  # review: a ROP the engine declines (here: off), and one through a clip list, are done on the CPU (they were NOTHANDLED: DDERR_UNSUPPORTED
  # for a video surface, with every pattern-free ROP advertised in dwRops)
  for rop,fill in ((0x008800C6,False),(0x00330008,False),(0x00000042,True),(0x00550009,True)):
   g.prefill(0x10000,256,50,32);g.prefill(0x20000,384,45,40);before=g.snapshot();rc,hr,n=h.blt(0x1020000,fill=fill,rop=rop)
   assert (rc,hr,n)==(1,0,0) and g.snapshot()==g.reference(h.last,before),hex(rop)
  clip=[(8,7,15,13),(16,14,24,18)];h.blt(0x1020000,rop=0x008800C6);g.prefill(0x10000,256,50,32);g.prefill(0x20000,384,45,40);before=g.snapshot()
  rc,hr,n=h.blt(0x1020000,rop=0x008800C6,clip=clip);want=before
  for r in clip:q=list(h.last);q[3]|=1;q[19:23]=list(r);want=g.reference(q,want)
  assert (rc,hr,n)==(1,0,0) and h.last[25]==0x88 and g.snapshot()==want,(rc,hr,n)
  cases.append(f'{bpp}bpp review: a ROP declined by the engine, or through a clip list, is done on the CPU as the engine would')
  cpu('clip list fill',0x1000400,fill=True,clip=[(8,7,15,13),(16,14,24,18)])
  h.surface(h.src,h.sg,0x10000,256,50,32) # source and destination are one surface: the CPU copy must walk backwards
  cpu('overlapping self copy',0x1000000)
  h.surface(h.src,h.sg,0x20000,384,45,40)
  g.call('VX2D_control',(0,ARENA+0x5000));g.u.mem_write(g.addr('vx2d_fill_min'),pack([131072]));g.u.mem_write(g.addr('vx2d_copy_min'),pack([1024]))
  g.prefill(0x10000,256,50,32);g.prefill(0x20000,384,45,40);before=g.snapshot();rc,hr,n=h.blt(0x1000400,fill=True)
  assert (rc,hr,n)==(1,0,0) and g.snapshot()==g.reference(h.last,before);cases.append(f'{bpp}bpp small DirectDraw fill under the size threshold is finished on the CPU')
  g.u.mem_write(g.addr('vx2d_fill_min'),pack([0]));g.u.mem_write(g.addr('vx2d_copy_min'),pack([0]))
  g.call('VX2D_control',(1,ARENA+0x5000));g.timeout=True;rc,hr,n=h.blt();assert rc==1 and hr==0x887601c2 and n==1;cases.append(f'{bpp}bpp fired timeout returns SURFACELOST without replay')
 return cases+cpu_checks()+flip_checks()+palette_checks()+blt_class_checks()+review_checks()
class Surf:
 """A surface in the HAL emulator's memory: video (inside the mapped frame buffer) or system memory."""
 def __init__(self,h,l,g,kind,addr,pitch,w,hgt,px):
  self.h,self.kind,self.addr,self.pitch,self.w,self.hgt,self.px,self.l=h,kind,addr,pitch,w,hgt,px,l
  h.u.mem_write(l,bytes(128));h.u.mem_write(l+4,pack([g]));h.u.mem_write(l+32,pack([0x4000 if kind=='v' else 0x800]))
  h.u.mem_write(g,bytes(72));h.u.mem_write(g+20,pack([addr,pitch]));h.u.mem_write(g+28,struct.pack('<HH',hgt,w))
  h.u.mem_write(l+52,pack([0x1234,0x1234,0x1234,0x1234]))
 def fill(self,rnd,keys=(0x1234,)):
  m=(1<<8*self.px)-1;rows=bytearray()
  for y in range(self.hgt):
   row=b''.join(((rnd.choice(keys)&m) if rnd.random()<0.3 else rnd.getrandbits(8*self.px)&m).to_bytes(self.px,'little') for x in range(self.w))
   rows+=row+bytes(self.pitch-len(row))
  self.h.u.mem_write(self.addr,bytes(rows))
 def dump(self):return bytearray(self.h.u.mem_read(self.addr,self.pitch*self.hgt))
 def get(self,buf,x,y):o=y*self.pitch+x*self.px;return int.from_bytes(buf[o:o+self.px],'little')
 def put(self,buf,x,y,v):o=y*self.pitch+x*self.px;buf[o:o+self.px]=(v&((1<<8*self.px)-1)).to_bytes(self.px,'little')
def blt_class_checks():
 """v10.473: VX_DD_QueryBlts: a colour fill and a copy between two video-memory surfaces (neither front, back buffer nor texture) counted
 under their kind and destination, the copy's source counted, the destination's pixels / 256, and the counts cleared on request"""
 h=HAL(32);q=ARENA+0x9800
 h.u.mem_write(h.sym['vx_d3d_ftprof'],pack([1])) # .888 (S118 hard-coded): the kind and signature tables fill while a monitor profiles
 def query(clear=False):
  assert h.call('_VX_DD_QueryBlts@8',(q,53|(0x80000000 if clear else 0)))==53;return [h.word(q+4*k) for k in range(53)]
 query(True);assert sum(query()[1:])==0
 h.blt(flags=0x1000400,fill=True);h.blt();b=query()
 assert b[1+0*4+3]==1 and b[1+2*4+3]==1 and sum(b[1:17])==2,b[1:17] # a colour fill and a copy, to another surface
 assert b[49:53]==[0,0,0,1] and b[33+0*4+3]==(19*13+128)>>8,(b[49:53],b[33:49])
 assert h.call('_VX_DD_QueryBlts@8',(q,69))==69 and sum(h.word(q+4*k) for k in range(53,69))<=2 # v10.474: the CPU blits by class, at most the two Blts
 g=ARENA+0x9a00;assert h.call('_VX_DD_QueryBltSigs@8',(g,226))==226;w=[h.word(g+4*k) for k in range(226)] # v10.474: the Blts by signature
 assert w[0]==2 and w[1]==0,w[:2];k0,k1=w[2:30],w[30:58]
 assert k0[0]&0x400 and k0[3]==(19<<16|13) and k0[6]==1 and k1[6]==1 and k1[3]==(19<<16|13) and k1[4]==(19<<16|13) and k1[5]==0,(k0,k1)
 h.blt();assert h.call('_VX_DD_QueryBltSigs@8',(g,226|0x80000000))==226 and h.word(g+30*4+6*4)==2 # the same copy again: one kind, two calls; then cleared
 assert h.call('_VX_DD_QueryBltSigs@8',(g,226))==226 and h.word(g)==0
 query(True);assert sum(query()[1:])==0
 return ['v10.473: the Blts counted by kind (colour fill, copy) and destination, the copies by their source, the pixels; cleared on request; v10.474: the CPU blits, the Blts by signature (flags, caps, sizes, one surface or two), a repeat counted under its kind']

def blt2(h,dst,src,dr,sr,flags=0,fx=0,key=0,clip=None,fill=None):
 b=bytearray(204);struct.pack_into('<II4iI4iII',b,0,0,dst.l,*dr,src.l if src else 0,*(sr or (0,0,0,0)),flags|0x1000000,0)
 struct.pack_into('<I',b,52,100);struct.pack_into('<I',b,56,fx);struct.pack_into('<I',b,60,0x00cc0020);struct.pack_into('<I',b,132,fill or 0)
 struct.pack_into('<4I',b,136,key,key,key,key)
 if clip:
  at=ARENA+0x9000;h.u.mem_write(at,b''.join(struct.pack('<4i',*r) for r in clip));struct.pack_into('<I',b,160,1);struct.pack_into('<II',b,196,len(clip),at)
 h.u.mem_write(h.bd,bytes(b));n=len(h.gpu.commands);h.to_gpu();rc=h.call('_VXBlit@4',(h.bd,));hr=h.word(h.bd+152);h.to_gpu()
 return rc,hr,len(h.gpu.commands)-n
def ref_blt(dst,src,before,dr,sr,fx=0,key=0,mode=None,clip=None,fill=None,srcbuf=None):
 """Independent model: point sampling at pixel centres, mirrored from the far edge, clipped per rectangle."""
 exp=bytearray(before);px=dst.px;m=0xFF if px==1 else 0xFFFF if px==2 else 0xFFFFFF;key&=m
 rects=clip or [dr];dw,dh=dr[2]-dr[0],dr[3]-dr[1]
 for (x0,y0,x1,y1) in rects:
  for y in range(y0,y1):
   for x in range(x0,x1):
    if fill is not None:dst.put(exp,x,y,fill);continue
    sw,sh=sr[2]-sr[0],sr[3]-sr[1];sx=((2*(x-dr[0])+1)*sw)//(2*dw);sy=((2*(y-dr[1])+1)*sh)//(2*dh)
    if fx&2:sx=sw-1-sx
    if fx&4:sy=sh-1-sy
    v=src.get(srcbuf,sr[0]+sx,sr[1]+sy)
    if mode=='skey' and (v&m)==key:continue
    if mode=='dkey' and (dst.get(exp,x,y)&m)!=key:continue
    dst.put(exp,x,y,v)
 return exp
def cpu_checks():
 cases=[];rnd=random.Random(1998)
 for bpp in (8,16,32):
  px=bpp//8;h=HAL(bpp);g=h.gpu;SYS=ARENA+0x40000;E=1 # v10.76: the engine is used at 8bpp too (same-size copies and fills; stretch, mirror and system memory stay on the CPU)
  def mk(kind,i,w,hgt,pitch=None,off=None):
   pitch=pitch or ((w*px+7)&~7)+16
   if kind=='v':return Surf(h,ARENA+0xc000+0x100*i,ARENA+0xc080+0x100*i,'v',FB+(off if off is not None else 0x10000+0x8000*i),pitch,w,hgt,px)
   return Surf(h,ARENA+0xc000+0x100*i,ARENA+0xc080+0x100*i,'s',SYS+off,pitch,w,hgt,px)
  def run(name,dst,src,dr,sr,expect,**kw):
   dst.fill(rnd);
   if src and src is not dst:src.fill(rnd)
   before=dst.dump();sb=src.dump() if src else None
   mode=kw.pop('mode',None);flags=kw.pop('flags',0);fx=kw.pop('fx',0);key=kw.pop('key',0x1234);clip=kw.pop('clip',None);fill=kw.pop('fill',None)
   fl=flags|(0x800 if fx else 0)|(0x8000 if mode=='skey' else 0)|(0x2000 if mode=='dkey' else 0)|(0x400 if fill is not None else 0)
   keyarg=key if mode else 0
   rc,hr,n=blt2(h,dst,src,dr,sr,fl&~0x8000&~0x2000|(0x10000 if mode=='skey' else 0)|(0x4000 if mode=='dkey' else 0),fx,keyarg,clip,fill)
   assert (rc,hr)==(1,0),(name,rc,hex(hr));assert n==expect,(name,n)
   want=ref_blt(dst,src,before,dr,sr,fx,key,mode,clip,fill,sb);got=dst.dump()
   assert got==want,name
   cases.append(f'{bpp}bpp {name}')
  v1=mk('v',0,48,40);v2=mk('v',1,64,48);s1=mk('s',2,64,48,off=0);s2=mk('s',3,64,48,off=0x8000);v3=mk('v',4,64,48,off=0x40000)
  run('stretch 2x video to video on the CPU',v1,v2,(4,3,44,27),(2,2,22,14),0)
  run('shrink video to video on the CPU',v1,v2,(1,1,18,12),(0,0,40,30),0)
  run('odd-ratio stretch',v1,v2,(2,2,31,21),(5,4,18,11),0)
  run('stretch width only',v1,v2,(2,2,42,12),(5,4,25,14),0)
  run('stretch height only',v1,v2,(2,2,22,30),(5,4,25,14),0)
  run('mirror left-right',v1,v2,(3,3,22,16),(4,5,23,18),0,fx=2)
  run('mirror up-down',v1,v2,(3,3,22,16),(4,5,23,18),0,fx=4)
  run('mirror both',v1,v2,(3,3,22,16),(4,5,23,18),0,fx=6)
  run('stretch with mirror',v1,v2,(3,3,40,25),(4,5,20,15),0,fx=2)
  run('stretch with source colour key',v1,v2,(3,3,40,25),(4,5,20,15),0,mode='skey')
  run('stretch with destination colour key',v1,v2,(3,3,40,25),(4,5,20,15),0,mode='dkey')
  run('stretch with clip list',v1,v2,(3,3,40,25),(4,5,20,15),0,clip=[(5,4,12,9),(20,10,30,24),(3,3,6,6)])
  run('same-size copy with DDFX and no mirror stays on the engine' if E else 'same-size copy with DDFX and no mirror',v1,v2,(3,3,22,16),(4,5,23,18),E,fx=8)
  run('video to video same size copy uses the engine' if E else 'video to video same size copy',v1,v2,(3,3,22,16),(4,5,23,18),E)
  run('stretch inside one surface (no overlap)',v1,v1,(0,0,10,10),(20,20,25,25),0)
  run('system to video copy',v1,s1,(3,3,30,20),(2,4,29,21),0)
  run('system to video copy with source key',v1,s1,(3,3,30,20),(2,4,29,21),0,mode='skey')
  run('system to video stretch',v1,s1,(0,0,48,40),(0,0,24,20),0)
  run('system to video mirror',v1,s1,(3,3,30,20),(2,4,29,21),0,fx=6)
  run('video to system copy',s1,v2,(3,3,30,20),(2,4,29,21),0)
  run('video to system stretch',s1,v2,(0,0,50,30),(0,0,30,20),0)
  run('system fill',s1,None,(4,4,30,22),None,0,fill=0x5a5a5a5a&((1<<bpp)-1))
  run('video fill with the engine' if E else 'video fill',v1,None,(4,4,30,22),None,E,fill=0x123456&((1<<bpp)-1))
  s2.fill(rnd);s1.fill(rnd);before=s1.dump();rc,hr,n=blt2(h,s1,s2,(0,0,10,10),(0,0,10,10));assert (rc,n)==(0,0) and s1.dump()==before;cases.append(f'{bpp}bpp system to system is left to the runtime')
  for name,kw in (('rotation',dict(fx=0x100)),('z buffer',dict(fx=0x1000))):
   v1.fill(rnd);v2.fill(rnd);before=v1.dump();rc,hr,n=blt2(h,v1,v2,(0,0,10,10),(0,0,10,10),0x800,kw['fx']);assert (rc,n)==(0,0) and v1.dump()==before,name
  cases.append(f'{bpp}bpp unsupported effects are refused before anything is drawn')
  v1.fill(rnd);before=v1.dump();rc,hr,n=blt2(h,v1,v2,(40,30,60,50),(0,0,20,20));assert (rc,n)==(0,0) and v1.dump()==before;cases.append(f'{bpp}bpp destination outside the surface is refused')
  # v10.368 (audit N6): an overlapping stretch, mirror or clipped copy in one surface is done from a copy of the source taken first (it was
  # NOTHANDLED: E_NOTIMPL for a video surface); a clipped copy whose rectangles are apart stays on the engine
  run('overlapping stretch in one surface from a staged source',v1,v1,(0,0,20,20),(10,10,20,20),0)
  run('overlapping mirror in one surface from a staged source',v1,v1,(2,2,22,22),(6,6,26,26),0,fx=2)
  run('clipped overlapping copy in one surface from a staged source',v1,v1,(4,4,24,24),(0,0,20,20),0,clip=[(4,4,14,14),(14,14,24,24),(4,14,14,24)])
  run('clipped copy in one surface, rectangles apart, on the engine',v1,v1,(24,20,44,36),(0,0,20,16),3*E,clip=[(24,20,30,26),(34,28,44,36),(24,30,28,36)])
  # .659 (board, .654-.658: a new process given an ended one's ID was handed that process's staging block; its stretched Present wrote
  # there): the kept block is the process's by ID and token; a new token (a new process under the ID) gets a block of its own, no token none kept
  if 'tok_pid' in h.sym:
   tp,tv=h.sym['tok_pid'],h.sym['tok_val']
   def stg():n0=getattr(h,'allocs',0);run('staged stretch (token)',v1,v1,(0,0,20,20),(10,10,20,20),0);return getattr(h,'allocs',0)-n0
   h.u.mem_write(tp,pack([0x1000]));h.u.mem_write(tv,pack([5]))
   a1=stg();a2=stg();h.u.mem_write(tv,pack([6]));a3=stg();a4=stg();h.u.mem_write(tp,pack([0]));h.u.mem_write(tv,pack([0]));a5=stg();a6=stg()
   assert (a1,a2,a3,a4,a5,a6)==(1,0,1,0,1,1),(a1,a2,a3,a4,a5,a6)
   cases.append(f'{bpp}bpp the staging block kept per process ID and token: a new token under the same ID gets its own, no token keeps none (.659)')
 # v10.285 (review): a tall clipped stretch: (2n+1)*src overflowed 32 bits (a source of 65535 rows, destination rows near 40000)
 h=HAL(32);SYS=ARENA+0x40000
 src=Surf(h,ARENA+0xc000,ARENA+0xc080,'s',SYS,4,1,65535,4);dst=Surf(h,ARENA+0xc100,ARENA+0xc180,'v',FB+0x10000,16,1,40000,4)
 h.u.mem_write(SYS,b''.join(struct.pack('<I',0xFF000000|y) for y in range(65535)));h.u.mem_write(FB+0x10000,bytes(16*40000))
 rc,hr,n=blt2(h,dst,src,(0,0,1,40000),(0,0,1,65535),clip=[(0,39990,1,40000)])
 assert rc==1 and hr==0,(rc,hex(hr))
 got=[struct.unpack('<I',bytes(h.u.mem_read(FB+0x10000+16*y,4)))[0]&0xFFFFFF for y in range(39990,40000)]
 want=[((2*y+1)*65535)//80000 for y in range(39990,40000)]
 assert got==want,(got,want)
 cases.append('a tall clipped stretch (65535 source rows to 40000, the last ten) reads the rows a 64-bit reference gives (it wrapped at 32 bits)')
 return cases

def flip_checks():
 cases=[]
 for bpp in (16,32):
  px=bpp//8;stride=1024*px*768;pitch=1024*px
  h=HAL(bpp,geo=(1024,768));g=h.gpu
  cb=lambda i:h.word(h.context+616+4*i)
  assert cb(4)==h.sym['_VXFlip@4'] and cb(12)==h.sym['_VXGetFlipStatus@4'] and cb(16)==h.sym['_VXWaitVB@4'] and cb(18)==h.sym['_VXSetExclusive@4']
  cases.append(f'{bpp}bpp DriverInit registers the flip callbacks after the VxD verified display-start flipping')
  front,back=ARENA+0xb000,ARENA+0xb100;fg,bg=ARENA+0xb200,ARENA+0xb300;h.surface(front,fg,0,pitch,1024,768);h.surface(back,bg,stride,pitch,1024,768)
  data=ARENA+0xb400
  def flip(flags=0,target=back):
   h.u.mem_write(data,pack([0,front,target,flags,0x1234,0,0,0]));rc=h.call('_VXFlip@4',(data,));return rc,h.word(data+16)
  v=g.vbn;assert flip()==(1,0) and g.crt_start()==stride>>1 and g.vbn>v;cases.append(f'{bpp}bpp Flip callback moves the display start to the target surface')
  v=g.vbn;assert flip(8,front)==(1,0) and g.crt_start()==0 and g.vbn==v and g.crt.get(0x32,0)&1;cases.append(f'{bpp}bpp .696: DDFLIP_NOVSYNC reaches the VxD and flips at once from the next scan line (CR32 bit 0, no blank wait)')
  assert flip()==(1,0)
  # a surface that is not a whole screen at the scanout pitch cannot be flipped to
  odd=ARENA+0xb500;og=ARENA+0xb600;h.surface(odd,og,stride,pitch//2,512,768);before=g.crt_start()
  rc,hr=flip(0,odd);assert rc==1 and hr==0x88760246 and g.crt_start()==before;cases.append(f'{bpp}bpp Flip refuses a target that is not a full scanout surface')
  gf=ARENA+0xb700;h.u.mem_write(gf,pack([0,front,0,0]));assert h.call('_VXGetFlipStatus@4',(gf,))==1 and h.word(gf+12)==0;cases.append(f'{bpp}bpp GetFlipStatus reports a finished flip')
  # .576 (peer review of .572, finding 9): a flip that must not wait (DDFLIP_DONOTWAIT, 0x20) with the flip before still pending answers
  # WASSTILLDRAWING and moves nothing; once the display has taken it the flip goes
  assert flip(0,front)==(1,0);before=g.crt_start();rc,hr=flip(0x20,back);assert (rc,hr)==(1,0x8876021C) and g.crt_start()==before,(rc,hex(hr),hex(g.crt_start()),hex(before))
  for _ in range(2000):
   h.u.mem_write(gf,pack([0,front,2,0]));assert h.call('_VXGetFlipStatus@4',(gf,))==1
   if h.word(gf+12)==0:break
  assert h.word(gf+12)==0;rc,hr=flip(0x20,back);assert (rc,hr)==(1,0) and g.crt_start()!=before,(rc,hex(hr),hex(g.crt_start()))
  assert flip(0,front)==(1,0)
  cases.append(f'{bpp}bpp .576: a DONOTWAIT flip with the flip before pending answers still drawing and moves nothing')
  # v10.479 (review): a flip possibly pending and the VxD's flip call failing: GetFlipStatus and a write Lock of the old front answer
  # SURFACELOST (were DD_OK, the Lock going on without the wait); once the VxD answers again they go on as before
  assert flip()==(1,0);h.fail_ioctl={0x85500018}
  h.u.mem_write(gf,pack([0,front,2,0]));assert h.call('_VXGetFlipStatus@4',(gf,))==1 and h.word(gf+12)==0x887601C2,hex(h.word(gf+12))
  lk=ARENA+0xbc00;h.u.mem_write(lk,pack([0,front,0,0,0,0,0,0,0,0,0]))
  assert h.call('_VXLock@4',(lk,))==1 and h.word(lk+32)==0x887601C2,hex(h.word(lk+32))
  h.fail_ioctl=();h.u.mem_write(gf,pack([0,front,2,0]));assert h.call('_VXGetFlipStatus@4',(gf,))==1 and h.word(gf+12) in (0,0x8876021C),hex(h.word(gf+12))
  cases.append(f'{bpp}bpp v10.479: with a flip pending and the VxD not answering, GetFlipStatus and a write Lock answer SURFACELOST instead of going on')
  wb=ARENA+0xb800
  for flags,name in ((1,'begin'),(4,'end')):
   h.u.mem_write(wb,pack([0,flags,0,0,0x1234,0]));assert h.call('_VXWaitVB@4',(wb,))==1 and h.word(wb+16)==0,name
  h.u.mem_write(wb,pack([0,0x80000006,7,0,0x1234,0]));assert h.call('_VXWaitVB@4',(wb,))==1 and h.word(wb+8) in (0,1);cases.append(f'{bpp}bpp WaitForVerticalBlank begin, end and test requests')
  h.u.mem_write(wb,pack([0,0x10,0,0,0x1234,0]));assert h.call('_VXWaitVB@4',(wb,))==0;cases.append(f'{bpp}bpp unknown vertical-blank request is left to the runtime')
  for res,want in ((3,0x80004005),(2,0x80004005),(0,0)): # .705 (a review of .703): the VxD's timeout (3) or failure (2) is not a blank reached
   h.flip_result=res;h.u.mem_write(wb,pack([0,1,0,0,0x1234,0]));assert h.call('_VXWaitVB@4',(wb,))==1 and h.word(wb+16)==want,(res,hex(h.word(wb+16)))
  h.flip_result=None;cases.append(f'{bpp}bpp .705: a vertical-blank wait the VxD timed out or failed answers DDERR_GENERIC (was DD_OK)')
  se=ARENA+0xb900;h.u.mem_write(se,pack([0,1,0,0x1234,0]));assert h.call('_VXSetExclusive@4',(se,))==0 and g.crt_start()==stride>>1
  h.u.mem_write(se,pack([0,0,0,0x1234,0]));assert h.call('_VXSetExclusive@4',(se,))==0 and g.crt_start()==0;cases.append(f'{bpp}bpp leaving exclusive mode puts the desktop back')
  cl=[v for v in getattr(h,'ctrl_log',[]) if v>>8==0xFD0000];assert cl[-2:]==[0xFD000001,0xFD000000],cl;cases.append(f'{bpp}bpp entering and leaving exclusive mode sends the async gate codes to the VxD (on, then off)')
  assert flip()==(1,0);assert h.call('_DllMain@12',(h.base,0,0))==1 and g.crt_start()==0;cases.append(f'{bpp}bpp process exit puts the desktop back')
  # without a blank signal the vertical-blank callback is not registered but flipping still is
  h=HAL(bpp,geo=(1024,768),vb_enabled=False);cb=lambda i:h.word(h.context+616+4*i);assert cb(4)!=0 and cb(16)==0;cases.append(f'{bpp}bpp no blank signal: WaitForVerticalBlank left to the runtime')
 return cases

PAL=19224 # offsets of the palette fields at the end of the shared context: createPalette32, destroyPalette32, setEntries32, setPalette32, 8 slots (key + 256 colours), activePalette
SLOT=PAL+16;ACTIVE=SLOT+8*1028
def palette_checks():
 """v10.71: 8bpp pixel format, DirectDraw palette callbacks and the DAC. Each callback declines outside 8bpp."""
 cases=[]
 # .601: the driver's T&L is offered by default; the VxD switch (ACCEL_D3D_TNL=0) withdraws it
 for off in (0,):
  h=HAL(32);out=ARENA+0xa400;h.u.mem_write(out,bytes(96));assert h.call('_VX_D3D_QueryLegacy@8',(out,24))==17
  assert struct.unpack('<17I',h.u.mem_read(out,68))[16]==1;assert h.call('_VX_D3D_QueryLegacy@8',(out,16))==16
 cases.append('.601 hardware T&L is offered by default')
 for bpp in (8,16,32):
  h=HAL(bpp);g=h.gpu;g.u.mem_write(g.addr('wram'),pack([ARENA+0x20000]))
  for k,n in enumerate(('_VXCreatePalette@4','_VXDestroyPalette@4','_VXSetEntries@4','_VXSetPalette@4')):assert h.word(h.context+PAL+4*k)==h.sym[n],n
  cases.append(f'{bpp}bpp DriverInit registers the four palette callbacks at every depth')
  # surface formats: 8bpp accepts only palettized 8-bit surfaces, 16/32bpp reject them
  desc=ARENA+0xa100;can=ARENA+0xa200;h.u.mem_write(desc,bytes(108));h.u.mem_write(desc,pack([108]));h.u.mem_write(desc+104,pack([0x4040]))
  def fmt(flags,bits,r,gr,b):
   h.u.mem_write(desc+72,pack([32,flags,0,bits,r,gr,b,0]));h.u.mem_write(can,pack([0,desc,1,0,0]));assert h.call('_VXCanCreate@4',(can,))==1;return h.word(can+12)
  pal8=fmt(0x20|0x40,8,0,0,0)
  rgb16=fmt(0x40,16,0xF800,0x7E0,0x1F);rgb32=fmt(0x40,32,0xFF0000,0xFF00,0xFF)
  want={8:(0,1,1),16:(1,0,1),32:(1,1,0)}[bpp]
  assert tuple(int(x!=0) for x in (pal8,rgb16,rgb32))==want,(pal8,rgb16,rgb32)
  assert fmt(0x40,8,0xE0,0x1C,0x03)!=0 if bpp==8 else True # an RGB 3-3-2 surface is not the palettized format
  cases.append(f'{bpp}bpp CanCreate pixel formats: only the desktop depth is accepted')
  # palette objects
  P1,P2,P3=ARENA+0xd000,ARENA+0xd040,ARENA+0xd080;tab=ARENA+0xe000;ents=ARENA+0xf000
  def colours(seed):return [((seed+i)&255,(255-i)&255,(i*3+seed)&255) for i in range(256)]
  def put(addr,cols):h.u.mem_write(addr,b''.join(bytes([r,gc,b,0]) for r,gc,b in cols))
  def pobj(a,flags=1):h.u.mem_write(a,pack([1,flags,0,0x1000,0,0,0,0]))
  def rgbw(c):return (c[0]<<16)|(c[1]<<8)|c[2]
  def create(pal,cols,flags=1):
   pobj(pal,flags);put(tab,cols);d=ARENA+0xa300;h.u.mem_write(d,pack([0,pal,tab,0x1234,0,0]));rc=h.call('_VXCreatePalette@4',(d,));return rc,h.word(d+12)
  def dac():d=getattr(g,'dac',[]);g.dac=[];return d
  def expect_upload(log,first,cols,bits=6):
   exp=[(0x3c6,0xff),(0x3c8,first)]
   for r,gc,b in cols:exp+= [(0x3c9,r>>2),(0x3c9,gc>>2),(0x3c9,b>>2)] if bits==6 else [(0x3c9,r),(0x3c9,gc),(0x3c9,b)]
   return log==exp
  c1=colours(10);g.dac=[]
  rc,hr=create(P1,c1)
  if bpp!=8:
   assert (rc,hr)==(0,0) and h.word(h.context+SLOT)==0 and not dac();cases.append(f'{bpp}bpp CreatePalette is left to the runtime (software palette)');continue
  assert (rc,hr)==(1,0) and h.word(h.context+SLOT)==P1 and h.word(h.context+SLOT+4)==rgbw(c1[0]) and h.word(h.context+SLOT+4+4*255)==rgbw(c1[255]) and not dac()
  cases.append('8bpp CreatePalette keeps the 256 colours in the shared context and does not touch the DAC')
  assert create(P3,colours(1),flags=1|0x2000)==(0,0) and create(P3,colours(1),flags=0)==(0,0) and h.word(h.context+SLOT+1028)==0
  cases.append('8bpp CreatePalette declines alpha and non-256-colour palettes')
  # attach to the primary surface
  prim,pg,off,og=ARENA+0xb000,ARENA+0xb100,ARENA+0xb200,ARENA+0xb300;h.surface(prim,pg,0,g.pitch,64,48);h.u.mem_write(prim+32,pack([0x4200]));h.surface(off,og,0x10000,256,50,32)
  def setpal(surf,pal,attach):
   d=ARENA+0xa400;h.u.mem_write(d,pack([0,surf,pal,0x1234,0,attach]));rc=h.call('_VXSetPalette@4',(d,));return rc,h.word(d+12)
  def setent(pal,base,cnt,cols):
   put(ents,cols);d=ARENA+0xa500;h.u.mem_write(d,pack([0,pal,base,cnt,ents,0x1234,0]));rc=h.call('_VXSetEntries@4',(d,));return rc,h.word(d+20)
  assert setpal(off,P1,1)==(0,0) and not dac();cases.append('8bpp SetPalette on an offscreen surface is left to the runtime')
  assert setpal(prim,P1,1)==(1,0) and expect_upload(dac(),0,c1) and h.word(h.context+ACTIVE)==P1;cases.append('8bpp attaching a palette to the primary surface loads all 256 colours into the DAC')
  c2=colours(77)[:5];assert setent(P1,10,5,c2)==(1,0) and expect_upload(dac(),10,c2) and h.word(h.context+SLOT+4+4*12)==rgbw(c2[2]);cases.append('8bpp SetEntries on the attached palette writes only the changed DAC entries')
  rc,hr=create(P2,colours(200));assert (rc,hr)==(1,0)
  assert setent(P2,0,256,colours(5))==(1,0) and not dac() and h.word(h.context+SLOT+1028+4+4*3)==rgbw(colours(5)[3]);cases.append('8bpp SetEntries on a palette that is not attached only updates the cache')
  assert setent(P1,250,10,colours(1)[:10])[1]==0x80070057 and setent(P1,0,1,[]) [0]==1;dac();cases.append('8bpp SetEntries beyond entry 255 is refused')
  assert setent(P3,0,1,colours(1)[:1])==(0,0) and not dac();cases.append('8bpp SetEntries on an unknown palette is left to the runtime')
  # GDI palette goes back
  g.u.mem_write(ARENA+0x20000,b''.join(bytes([(i*5)&255,(i*7)&255,(i*11)&255,0]) for i in range(256))) # wram->palette in the VxD model (each entry is a 00RRGGBB DWORD)
  sh=[(g.u.mem_read(ARENA+0x20000+4*i,4)) for i in range(256)]
  assert setpal(prim,0,0)==(1,0);log=dac();assert log[:2]==[(0x3c6,0xff),(0x3c8,0)] and len(log)==2+768 and h.word(h.context+ACTIVE)==0
  exp=[]
  for i in range(256):
   v=int.from_bytes(bytes(sh[i]),'little')&0xFFFFFF;exp+=[(0x3c9,(v>>18)&63),(0x3c9,(v>>10)&63),(0x3c9,(v>>2)&63)]
  assert log[2:]==exp;cases.append('8bpp detaching the palette puts the GDI palette back from the shadow copy')
  assert setpal(prim,P1,1)==(1,0);dac();d=ARENA+0xa600;h.u.mem_write(d,pack([0,P1,0,0]));assert h.call('_VXDestroyPalette@4',(d,))==1 and h.word(h.context+SLOT)==0 and h.word(h.context+ACTIVE)==0 and len(dac())==2+768;cases.append('8bpp destroying the attached palette restores the GDI palette and frees the slot')
  assert setpal(prim,P2,1)==(1,0);dac();se=ARENA+0xb900;h.u.mem_write(se,pack([0,1,0,0x1234,0]));assert h.call('_VXSetExclusive@4',(se,))==0 and not dac()
  h.u.mem_write(se,pack([0,0,0,0x1234,0]));assert h.call('_VXSetExclusive@4',(se,))==0 and len(dac())==2+768 and h.word(h.context+ACTIVE)==0;cases.append('8bpp leaving exclusive mode puts the GDI palette back')
  assert setpal(prim,P2,1)==(1,0);dac();assert h.call('_DllMain@12',(h.base,0,0))==1 and len(dac())==2+768;cases.append('8bpp process exit puts the GDI palette back')
  # a ninth palette finds no slot and stays a software palette
  for i in range(8):h.u.mem_write(h.context+SLOT+i*1028,pack([0]))
  for i in range(8):r=create(ARENA+0xd100+0x40*i,colours(i));assert r==(1,0),(i,r,[hex(h.word(h.context+SLOT+k*1028)) for k in range(8)])
  assert create(ARENA+0xd400,colours(9))==(0,0);cases.append('8bpp a ninth palette is left to the runtime')
 return cases

def review_checks():
 """second-round review of the DirectDraw HAL against the DDK"""
 cases=[];from flip import setup,ctl
 # UpdateOverlay without DDOVER_SHOW leaves a hidden overlay hidden; SetColorKey(DDCKEY_SRCOVERLAY) is taken (DDCKEYCAPS_SRCOVERLAY advertised)
 h=HAL(32,geo=(1024,768),ovl=961);g=h.gpu;L1,G1=ARENA+0xB000,ARENA+0xB200
 h.surface(L1,G1,0x100000,640,320,240);h.u.mem_write(L1+28,pack([0x2000]));h.u.mem_write(L1+32,pack([0x4080]));h.u.mem_write(G1+40,pack([32,4,0x32595559,0,0,0,0,0]))
 h.surface(h.dst,h.dg,0,g.pitch,1024,768);uo=ARENA+0xA500
 def upd(flags):
  d=bytearray(112);struct.pack_into('<I',d,4,h.dst);struct.pack_into('<4i',d,8,100,50,420,290);struct.pack_into('<I',d,24,L1);struct.pack_into('<4i',d,28,0,0,320,240);struct.pack_into('<I',d,44,flags)
  h.u.mem_write(uo,bytes(d));return h.call('_VXUpdateOverlay@4',(uo,)),h.word(uo+104),g.reg.get(0x230,0)&1
 assert upd(0x4000)==(1,0,1) and upd(0x200)==(1,0,0) and upd(0x400)==(1,0,0) and upd(0x4400)==(1,0,1) and upd(0x400)==(1,0,1)
 cases.append('review: UpdateOverlay without DDOVER_SHOW keeps a hidden overlay hidden and a shown one shown (VXO_UPDATE showed it)')
 ck=ARENA+0xA900;h.u.mem_write(ck,pack([0,L1,0x10,0x108010,0x108010,0x1234,0]));assert h.call('_VXColorKey@4',(ck,))==1 and h.word(ck+20)==0
 cases.append('review: SetColorKey(DDCKEY_SRCOVERLAY) is accepted (was DDERR_UNSUPPORTED with DDCKEYCAPS_SRCOVERLAY advertised)')
 # every heap block a multiple of 256 bytes: a YUY2 overlay and a 2D back buffer too
 cs=ARENA+0xA300;sl=ARENA+0xA380;L2,G2=ARENA+0xB400,ARENA+0xB600
 h.surface(L2,G2,0,0,360,270);h.u.mem_write(G2+20,pack([0,0]));h.u.mem_write(L2+28,pack([0x2000]));h.u.mem_write(L2+32,pack([0x4080]));h.u.mem_write(G2+40,pack([32,4,0x32595559,0,0,0,0,0]))
 h.u.mem_write(sl,pack([L2]));h.u.mem_write(cs,pack([0,ARENA+0xA100,sl,1,0,0]));h.call('_VXCreate@4',(cs,));assert h.word(G2+20)==2 and h.word(G2+24)==736 and h.word(G2+12)==198912,(h.word(G2+20),h.word(G2+12))
 h=HAL(16,geo=(1680,1050));h.surface(L2,G2,0,0,1680,1050);h.u.mem_write(G2+20,pack([0,0]));h.u.mem_write(L2+32,pack([0x4|0x10|0x8|0x4000]))
 h.u.mem_write(sl,pack([L2]));h.u.mem_write(cs,pack([0,ARENA+0xA100,sl,1,0,0]));h.call('_VXCreate@4',(cs,));assert h.word(G2+20)==2 and h.word(G2+24)==3360 and h.word(G2+12)==3528192
 cases.append('review: a 360x270 YUY2 overlay and a 1680x1050x16 2D back buffer get 256-byte multiple blocks (they left the next blocks 64 bytes off)')
 # a refused flip (DONOTWAIT with one pending) is no frame
 h=HAL(32,geo=(1024,768));pitch=4096;front,back=ARENA+0xb000,ARENA+0xb100;h.surface(front,ARENA+0xb200,0,pitch,1024,768);h.surface(back,ARENA+0xb300,pitch*768,pitch,1024,768);data=ARENA+0xb400;q=ARENA+0x9800
 def flip(flags,target):h.u.mem_write(data,pack([0,front,target,flags,0x1234,0,0,0]));h.call('_VXFlip@4',(data,));return h.word(data+16)
 flip(0,back);flip(0,front);flip(0,back);h.call('_VX_DD_QueryFrames@8',(q,200));f0=h.word(q+4)
 assert [flip(0x20,front) for _ in range(3)]==[0x8876021C]*3;h.call('_VX_DD_QueryFrames@8',(q,200));assert h.word(q+4)==f0,(f0,h.word(q+4))
 cases.append('review: Flip answered DDERR_WASSTILLDRAWING is not counted as a frame (VX_DD_QueryFrames, the recorder)')
 # the blank and the scan line are read without retiring the 3D engine
 g=setup(32);n=[0]
 def busy():n[0]+=1;return 0
 g.hook('VX3DN_busy',busy);ctl(g,2,0);n[0]=0
 for cmd,arg in ((2,0),(2,1),(2,2),(5,0)):ctl(g,cmd,arg)
 assert n[0]==0,n;cases.append('review: WaitForVerticalBlank, GetVerticalBlankStatus and GetScanLine do not wait for the 3D engine (each retired it)')
 return cases

def lowres_checks():
 # .900B (R10-418 gate 4): DriverInit asks the VxD for its DirectDraw-only low-resolution modes (VX_probe 8) and lists each once, with the
 # VxD's pitch and the depth's masks; a VxD with no such mode adds nothing
 cases=[];MS=60 # vesa_mode_t: width, height, bpp, pitch, phy, mode_id, flags, freqs[16], lowres
 def table(g):
  t=ARENA+0xC000;ent=[]
  # .900CC: each size is shown on the BIOS's mode of its shown size (640x480: 320x200, 320x240, 640x400; 800x600: 400x300; 1024x768:
  # 512x384) at its depth, the standard VESA numbers; the VxD lists them only with the present block reserved
  for fw,fh,ids in ((640,480,(0x101,0x111,0x112)),(800,600,(0x103,0x114,0x115)),(1024,768,(0x105,0x117,0x118))):
   for b,mid in zip((8,16,32),ids):ent.append(struct.pack('<5I2H16HI',fw,fh,b,fw*b//8,FB,mid,0,*([0]*16),0))
  assert all(len(e)==MS for e in ent);g.u.mem_write(t,b''.join(ent)+bytes(MS*60))
  g.u.mem_write(g.addr('vesa_modes'),pack([t]));g.u.mem_write(g.addr('vesa_modes_cnt'),pack([len(ent)]));g.call('vx_lowres_rebuild')
  g.u.mem_write(g.addr('vx_lowres_base'),pack([0x100000])) # .900G (R10-431): the boot's reserved top; each mode's buffers fit below it in the 16 MB
  n=g.word(g.addr('vesa_modes_cnt')) if hasattr(g,'word') else struct.unpack('<I',bytes(g.u.mem_read(g.addr('vesa_modes_cnt'),4)))[0]
  assert n==9+15,n
  lw=[struct.unpack('<5I2H16HI',bytes(g.u.mem_read(t+MS*i,MS))) for i in range(9,n)]
  sh={(e[0],e[1],e[2]):(e[3],e[5],e[-1]) for e in lw}
  assert sh[(320,200,8)]==(320,0x101,(640<<16)|480) and sh[(400,300,16)]==(800,0x114,(800<<16)|600) and sh[(512,384,32)]==(2048,0x118,(1024<<16)|768) and sh[(640,400,32)]==(2560,0x112,(640<<16)|480),sh
 def modes(h):
  base=h.sym['static:modes_n'];out=[]
  for i in range(64):
   w,hh,p,b,f,r,rm,gm,bm,am=struct.unpack('<IIiIHHIIII',bytes(h.u.mem_read(base+36*i,36)))
   if not w:break
   out.append((w,hh,b,p,f,rm,gm,bm))
  return out
 h=HAL(16,pre=table);m=modes(h);got={(w,hh,b):(p,f,rm,gm,bm) for w,hh,b,p,f,rm,gm,bm in m}
 want=[(w,hh,b) for w,hh in ((320,200),(320,240),(400,300),(512,384),(640,400)) for b in (8,16,32)]
 assert all(k in got for k in want),[k for k in want if k not in got]
 assert all(sum(1 for x in m if x[:3]==k)==1 for k in want),'listed twice'
 assert got[(320,200,8)][0]==320 and got[(320,200,16)][0]==640 and got[(400,300,32)][0]==1600 and got[(400,300,16)][0]==800,(got[(320,200,8)],got[(400,300,32)])
 assert got[(320,200,8)][1]&1 and got[(512,384,16)][2:]==(0xF800,0x7E0,31) and got[(640,400,32)][2:]==(0xFF0000,0xFF00,255),(got[(512,384,16)],got[(640,400,32)])
 assert 8 in h.probes
 cases.append('R10-418 gate 4: DriverInit lists the VxD\'s 15 low-resolution modes once each, with its pitch, PALETTIZED at 8 bits and the 16 / 32-bit masks')
 # .900CC: no present block, no low-resolution mode offered (the set could not show it)
 def nopres(g):table(g);g.u.mem_write(g.addr('vx_lowres_base'),pack([0xFFFFFFFF]))
 h=HAL(16,pre=nopres);assert not any(x[:3] in want for x in modes(h))
 cases.append('.900CC: without room for the scan-out buffers (no reserved top known) DriverInit lists none of the low-resolution modes')
 # .900G (R10-431): each entry listed only when its own two buffers fit below the reserved top with 8 MB left (16 MB here: a 3 MB top
 # leaves 5 MB: 800x600x32's 3.8 MB and 1024x768x16's 3 MB fit, 1024x768x32's 6 MB does not)
 def bigtop(g):table(g);g.u.mem_write(g.addr('vx_lowres_base'),pack([0x300000]))
 h=HAL(16,pre=bigtop);got={x[:3] for x in modes(h)}
 assert (512,384,16) in got and (320,240,32) in got and (400,300,32) in got and (512,384,32) not in got,sorted(k for k in want if k in got)
 cases.append('.900G (R10-431): a low-resolution mode is listed only when its own buffers (sized for its shown mode and depth) fit with 8 MB left')
 h=HAL(16);assert not any(x[:3] in want for x in modes(h)) and 8 in getattr(h,'probes',[])
 cases.append('R10-418 gate 4: with no low-resolution mode in the VxD none of them is listed')
 return cases

if __name__=='__main__':
 c=checks()+lowres_checks();(ROOT/'verification'/'DIRECTDRAW.json').write_text(json.dumps({'passed':len(c),'cases':c,'scope':__doc__},indent=2)+'\n');print(f'{len(c)} compiled-DirectDraw checks passed')
