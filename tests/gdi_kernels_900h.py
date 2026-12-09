#!/usr/bin/env python3
""".900H (CRITIQUE_R18A S225, S226, S230): the display driver's new assembly run in the delivered VX85598.DRV under Unicorn (16-bit
protected mode, the frame buffer behind a big-limit selector, as gdi_cpu_lines.py), each against the path it replaces with the switch off:
S230's kernels (kinds 12-17: 24, 16, 8 and 1 -> 32, 24 and 32 -> 16) on random rows of every width 1-41, several rows a call with odd
steps and both destination alignments (.900I: S230 hard-coded and the old kernels gone: against a model of each kind instead, every byte
outside the rows left alone); S226's 2x enlargement at 16 and 32 bits for every first count and total; S225's 8-bit horizontal
fills of every length 1-70 at every alignment against the line model. Exit 1 on a difference."""
import random,struct,sys,re,pathlib
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent.parent/'verification'))
from gdi_cpu_lines import Rig,FB,W,H
from validate import ROOT
STAT={}
for line in (ROOT/'verification'/'VX85598_DRV.map').read_text().splitlines():
 m=re.match(r'(\d{4}):([0-9a-fA-F]{4})[ *+s]*\s+(\S+)',line)
 if m:STAT[m[3]]=(int(m[1]),int(m[2],16))
r=Rig();u=r.u;fe=r.fe
def put(name,val,fmt):u.mem_write(0x20000+STAT[name][1],struct.pack(fmt,val))
def putb(name,data,off=0):u.mem_write(0x20000+STAT[name][1]+off,data)
def getb(name,n,off=0):return bytes(u.mem_read(0x20000+STAT[name][1]+off,n))
STUBS={}
def near(name):
 # DS loaded by an instruction (a stub: mov ax,DGROUP / mov ds,ax / jmp near the function): a register write of DS does not load the
 # descriptor's base in protected mode. One stub a function, written once (Unicorn keeps the code it translated)
 if name not in STUBS:
  seg,off=STAT[name];assert seg==1;at=0xF200+0x20*len(STUBS);sel=fe.sel['data']
  stub=bytes([0xB8,sel&255,sel>>8,0x8E,0xD8,0xE9])+struct.pack('<H',(off-(at+8))&0xFFFF)
  u.mem_write(0x10000+at,stub);fe.sym['__stub_'+name]=(1,at);STUBS[name]=at
 return fe.call('__stub_'+name,b'',far=False)
def mask(m):put('_vx_dib_mask',m,'<I')
ALL=0x000FF; # .900L: S225, S226 hard-coded (no switch bits)
rng=random.Random(900);fails=0;cases=0
TAB={}
for t in ('_vk_pal','_vk_tl','_vk_th'):TAB[t]=bytes(rng.getrandbits(8) for _ in range(1024));putb(t,TAB[t])
def tab(t,i):return struct.unpack_from('<I',TAB[t],i*4)[0]
def model(kind,n,rows,src,sstep,doff,dstep,phase,x1,before):
 # .900I: what each kind writes (the 900H run proved the W kernels equal to the old K kernels; this is that behaviour written down)
 out=bytearray(before);base=DST-16
 for r in range(rows):
  so=r*sstep;do=doff-base+r*dstep
  for i in range(n):
   if kind==1:b,g,rr=src[so+3*i:so+3*i+3];px=b|g<<8|rr<<16;fmt='<I'
   elif kind==2:w=struct.unpack_from('<H',src,so+2*i)[0];px=tab('_vk_tl',w&255)|tab('_vk_th',w>>8);fmt='<I'
   elif kind==3:px=tab('_vk_pal',src[so+i]);fmt='<I'
   elif kind==5:
    k=phase+i;bit=(src[so+k//8]>>(7-k%8))&1;p0=tab('_vk_pal',0);px=(p0^x1) if bit else p0;fmt='<I'
   else:
    if kind==6:b,g,rr=src[so+3*i:so+3*i+3]
    else:b,g,rr=src[so+4*i:so+4*i+3]
    px=((rr>>3)<<11)|((g>>2)<<5)|(b>>3);fmt='<H'
   struct.pack_into(fmt,out,do+i*struct.calcsize(fmt),px)
 return bytes(out)
SRC,DST=0x1000,0x80000
def run(kind,n,rows,soff,sstep,doff,dstep,phase,x1,m):
 mask(m);u.mem_write(FB+DST-16,bytes([0xEE])*(16+dstep*rows+n*4+64))
 for name,v in (('_vk_n',n),('_vk_rows',rows),('_vk_soff',soff),('_vk_sstep',sstep),('_vk_doff',doff),('_vk_dstep',dstep),('_vk_phase',phase),('_vk_x1',x1)):put(name,v,'<I')
 for name,v in (('_vk_kind',kind),('_vk_ssel',0x48),('_vk_dsel',0x48)):put(name,v,'<H')
 near('vk_run_')
 return bytes(u.mem_read(FB+DST-16,16+dstep*rows+n*4+64))
for kind,bpp,dbytes in ((1,24,4),(2,16,4),(3,8,4),(5,1,4),(6,24,2),(7,32,2)):
 for n in range(1,42):
  for trial in range(3):
   rows=1+trial;sstep=((n*bpp+7)//8)+rng.randrange(0,9);dstep=n*dbytes+4*rng.randrange(0,4)+(2 if dbytes==2 and trial==1 else 0)
   u.mem_write(FB+SRC,bytes(rng.getrandbits(8) for _ in range(sstep*rows+16)))
   doff=DST+(2 if dbytes==2 and trial==2 else 0);phase=rng.randrange(8) if kind==5 else 0;x1=rng.getrandbits(32)
   src=bytes(u.mem_read(FB+SRC,sstep*rows+16))
   b=run(kind,n,rows,SRC,sstep,doff,dstep,phase,x1,ALL)
   a=model(kind,n,rows,src,sstep,doff,dstep,phase,x1,bytes([0xEE])*len(b))
   cases+=1
   if b.count(0xEE)>len(b)-n*dbytes*rows//2:fails+=1;print('FAIL S230: nothing drawn (the test is not reaching the kernels)',kind,n)
   if a!=b:fails+=1;print('FAIL S230 kind',kind,'n',n,'rows',rows,'first diff',next(i for i in range(len(a)) if a[i]!=b[i]))
print('S230: %d kernel cases'%cases)
# S226: vk_expand at 2x
bufA=STAT['_vk_bufA'][1];bufB=STAT['_vk_bufB'][1];c2=0
for bpb in (2,4):
 for total in range(1,60):
  for first in (1,2):
   if first>total:continue
   putb('_vk_bufA',bytes(rng.getrandbits(8) for _ in range(256)))
   src=getb('_vk_bufA',256)
   putb('_vk_bufB',bytes([0x55])*(total*bpb+32))
   for name,v in (('_ve_src',bufA),('_ve_dst',bufB),('_ve_total',total),('_ve_first',first),('_ve_kx',2)):put(name,v,'<I')
   put('_ve_bpb',bpb,'<H');mask(ALL);near('vk_expand_');got=getb('_vk_bufB',total*bpb+32)
   # .900L (S226 hard-coded, its old path gone): against the model: the first source pixel `first` times, then each next one twice, cut at total
   want=bytearray([0x55])*(total*bpb+32)
   for j in range(total):si=0 if j<first else 1+(j-first)//2;want[j*bpb:(j+1)*bpb]=src[si*bpb:(si+1)*bpb]
   c2+=1
   if got!=bytes(want):fails+=1;print('FAIL S226 bpb',bpb,'total',total,'first',first)
print('S226: %d enlargement cases'%c2)
# S225: 8-bit horizontal lines (the line path's PHFILL) against the model
c3=0
for m in (ALL,): # .900L: S225 hard-coded (the switch gone)
 for x0 in range(0,8):
  for ln in range(1,71):
   r.setup(8);mask(m);pts=[(x0+3,50+(ln%40)),(x0+3+ln,50+(ln%40))];rv=r.output(pts,13,0x5A);c3+=1
   if rv!=1 or r.fb()!=r.model(pts,13,0x5A):fails+=1;print('FAIL S225 mask %X x0 %d len %d'%(m,x0,ln))
print('S225: %d line cases'%c3)
mask(ALL)
print('PASSED' if not fails else 'FAILED: %d'%fails);sys.exit(1 if fails else 0)
