#!/usr/bin/env python3
""".900CC: the scaled low-resolution modes, run in the built VxD against the CRTC model: the CPU's nearest-pixel enlargement
(VX_lowres_present_cpu) against a model of every size and depth, whole and by rectangle; the flip module's home (the first scan-out buffer),
its calibration there, flips only between the two buffers, the reset going home with the primary's picture; GDI's drawing put on the
screen when the last access closes. The picture the monitor shows is checked on hardware by VXLOWRES v1.3."""
import struct,random
from engine import GPU,FB,pack
from flip import setup,ctl,geometry
Q,F,R=0,1,3
SIZES=((320,200,640,480),(320,240,640,480),(400,300,800,600),(512,384,1024,768),(640,400,640,480))
def put(g,n,v):g.u.mem_write(g.addr(n),pack([v]))
def lmap(n,gs,ts):return ((2*n+1)*gs)//(2*ts)
def scaled(g,gw,gh,bpp,tw,th,p0=0x800000):
 px=bpp//8;gp=(gw*px+15)&~15;tp=tw*px;one=(tp*th+0xFFF)&~0xFFF
 geometry(g,gw,gh,bpp,gp)
 for n,v in (('vx_lowres_on',1),('vx_lowres_tw',tw),('vx_lowres_th',th),('vx_lowres_tp',tp),('vx_lowres_p0',p0),('vx_lowres_p1',p0+one),('vx_lowres_pres_off',p0),('vx_lowres_pres_size',0x600000),('vx_scan_mul',gh),('vx_scan_den',th)):put(g,n,v)
 return gp,tp,one
def want(src,gp,px,gw,gh,tw,th,l,t,r,b,dst_old,tp):
 out=bytearray(dst_old)
 for y in range(th):
  sy=lmap(y,gh,th)
  if not t<=sy<b:continue
  for x in range(tw):
   sx=lmap(x,gw,tw)
   if l<=sx<r:out[y*tp+x*px:y*tp+x*px+px]=src[sy*gp+sx*px:sy*gp+sx*px+px]
 return bytes(out)
def checks():
 cases=[];rnd=random.Random(900)
 for gw,gh,tw,th in SIZES:
  for bpp in (8,16,32):
   g=GPU(bpp);px=bpp//8;gp,tp,one=scaled(g,gw,gh,bpp,tw,th);dst=0x800000
   src=bytes(rnd.getrandbits(8) for _ in range(gp*gh));g.u.mem_write(FB,src);g.u.mem_write(FB+dst,b'\xEE'*(tp*th))
   g.call('VX_lowres_present_cpu',(0,dst,0,0,gw,gh))
   got=bytes(g.u.mem_read(FB+dst,tp*th));exp=want(src,gp,px,gw,gh,tw,th,0,0,gw,gh,b'\xEE'*(tp*th),tp)
   assert got==exp,(gw,gh,bpp,next(i for i in range(len(got)) if got[i]!=exp[i]))
   if bpp==16 or (gw,gh)==(320,200):
    l,t,r,b=gw//3+1,gh//5+1,gw//3+29,gh//5+17;old=got
    src2=bytearray(src)
    for y in range(t,b):src2[y*gp+l*px:y*gp+r*px]=bytes(rnd.getrandbits(8) for _ in range((r-l)*px))
    g.u.mem_write(FB,bytes(src2));g.call('VX_lowres_present_cpu',(0,dst,l,t,r,b))
    got=bytes(g.u.mem_read(FB+dst,tp*th));exp=want(bytes(src2),gp,px,gw,gh,tw,th,l,t,r,b,old,tp)
    assert got==exp,(gw,gh,bpp,'rect')
  cases.append(f'.900CC: {gw}x{gh} shown at {tw}x{th}: the CPU enlargement takes the 3D stretch\'s pixel (floor((2n + 1) g / 2t)) at 8, 16 and 32 bits; a rectangle rewrites exactly the target pixels that show it')
 # the flip module in a scaled mode
 for bpp in (16,32):
  g=setup(bpp,w=320,h=240);gp,tp,one=scaled(g,320,240,bpp,640,480);p0,p1=0x800000,0x800000+one
  g.call('VX_flip_home',(p0,));assert g.crt_start()==p0>>1
  r=ctl(g,Q);assert r[0]==0 and r[1]==1 and g.crt_start()==p0>>1,(r[:5],hex(g.crt_start()))
  case=f'{bpp}bpp .900CC: a scaled mode calibrates at its home (the first scan-out buffer), not at the primary';cases.append(case)
  r=ctl(g,F,p1);assert r[0]==0 and r[4]==p1 and g.crt_start()==p1>>1,r[:5]
  r=ctl(g,F,p0);assert r[0]==0 and g.crt_start()==p0>>1
  for bad in (0,240*gp,p0+gp,p1+one,0x700000):
   before=g.crt_start();r=ctl(g,F,bad);assert r[0]==1 and g.crt_start()==before,(hex(bad),r[:5])
  cases.append(f'{bpp}bpp .900CC: a scaled mode flips between its two scan-out buffers only (the game\'s own surfaces and any other address refused)')
  r=ctl(g,F,p1);src=bytes(rnd.getrandbits(8) for _ in range(gp*240));g.u.mem_write(FB,src);g.u.mem_write(FB+p0,b'\x11'*(tp*480))
  r=ctl(g,R);assert r[0]==0 and r[4]==p0 and g.crt_start()==p0>>1,r[:5]
  assert bytes(g.u.mem_read(FB+p0,tp*480))==want(src,gp,bpp//8,320,240,640,480,0,0,320,240,b'\x11'*(tp*480),tp)
  cases.append(f'{bpp}bpp .900CC: the reset (the chain gone) goes home with the primary\'s picture enlarged into it')
  # GDI's drawing: the access end's copy (VX_lowres_present_shown: the engines synced, the rectangle onto the buffer shown; the bracket's
  # own bookkeeping, which needs the VMM's semaphores, is checked from the source by tests/test_900cc.py)
  src2=bytearray(src);l,t,rr,b=10,20,50,44
  for y in range(t,b):src2[y*gp+l*(bpp//8):y*gp+rr*(bpp//8)]=b'\x5A'*((rr-l)*(bpp//8))
  g.u.mem_write(FB,bytes(src2));old=bytes(g.u.mem_read(FB+p0,tp*480))
  assert g.call('VX_lowres_present_shown',(l,t,rr,b))==1
  assert bytes(g.u.mem_read(FB+p0,tp*480))==want(bytes(src2),gp,bpp//8,320,240,640,480,l,t,rr,b,old,tp)
  r=ctl(g,F,p1);old1=bytes(g.u.mem_read(FB+p1,tp*480));g.u.mem_write(FB,bytes(src));assert g.call('VX_lowres_present_shown',(0,0,320,240))==1
  assert bytes(g.u.mem_read(FB+p1,tp*480))==want(bytes(src),gp,bpp//8,320,240,640,480,0,0,320,240,old1,tp)
  cases.append(f'{bpp}bpp .900CC: GDI\'s drawing goes onto the scan-out buffer shown now (the second after a flip to it)')
  g.call('VX_flip_modeset',());put(g,'vx_lowres_on',0);geometry(g,1024,768,bpp);r=ctl(g,Q);assert r[0]==0 and g.crt_start()==0
  cases.append(f'{bpp}bpp .900CC: any other mode set takes the home back to 0 (the primary)')
 return cases
if __name__=='__main__':
 c=checks();print('\n'.join(c));print(f'{len(c)} low-resolution scaling checks passed')
