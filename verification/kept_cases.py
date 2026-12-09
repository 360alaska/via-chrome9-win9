#!/usr/bin/env python3
""".816 (review): a kept binding after a DP2 SETRENDERTARGET, run against the built DLL (verification/d3d_callbacks.py's harness)."""
import struct
from d3d_callbacks import D3D,dx7,scene_ok
from engine import ARENA,FB,pack
from validate import u32

def setup():
 h=D3D();u=h.u;dx7(h)
 u.mem_write(h.context+28,pack([32,0x40,0,32,0xff0000,0xff00,255,0]))
 h.surface(h.dst,h.dg,0,h.gpu.pitch,64,48);u.mem_write(h.dst+32,pack([h.word(h.dst+32)|0x2000]))
 create=ARENA+0xa000;dp=ARENA+0xa100;command=ARENA+0xa200;local=ARENA+0xb000;ex=ARENA+0xe100
 u.mem_write(h.src,bytes(128));u.mem_write(h.src+4,pack([h.sg]));u.mem_write(h.src+32,pack([0x800000]))
 u.mem_write(h.sg,bytes(72));u.mem_write(h.sg+20,pack([command,256]))
 gi=ARENA+0xd000;out=gi+0x100
 guid=struct.pack('<IHH8B',0x406b2f00,0x3e5a,0x11d1,0xb6,0x40,0,0xaa,0,0xa1,0xf9,0x6a)
 u.mem_write(gi,pack([44,0])+guid+pack([24,out,0,0,0]));h.call('_VX_D3D_GetDriverInfo@4',(gi,))
 h.sym['csx']=h.word(out+12)
 abi=h.sym['VXDD3DABI'];ho=h.word(abi+11*4)
 def resource(i,handle,offset,z=False):
  l=ARENA+0x20000+i*0x300;g=l+0x80;m=l+0x100
  h.surface(l,g,offset,256,64,48);u.mem_write(m,bytes(256));u.mem_write(l,pack([m]));u.mem_write(m+ho,pack([handle]))
  if z:u.mem_write(l+28,pack([0x2000]));u.mem_write(l+32,pack([0x24000]));u.mem_write(g+40,pack([32,0x400,0,32,0,0xffffffff,0,0]))
  else:u.mem_write(l+32,pack([0x4000|0x2000]))
  return l
 def register(l):u.mem_write(ex,pack([0,local,l,0]));h.call(h.sym['csx'] and 'csx',(ex,));return h.word(ex+12)
 u.mem_write(create,pack([local,h.dst,0,h.pid,0,0]));h.call('_VX_D3D_Create@4',(create,));ctx=h.word(create+16)
 def dp2(stream):
  u.mem_write(command,stream);u.mem_write(dp,pack([ctx,0,0x44,h.src,0,len(stream),0,0,0,0,0,0,0,0]))
  assert h.call('_VX_D3D_DP2@4',(dp,))==1;return h.word(dp+48)
 def destroy(l):u.mem_write(ex,pack([0,l,0,0]));h.call('_VXDestroySurface@4',(ex,))
 return h,u,ctx,resource,register,dp2,destroy

def stale_kept_depth():
 h,u,ctx,resource,register,dp2,destroy=setup()
 why=lambda:h.word(h.sym['vx_d3d_revive_why'])&0xFF
 u.mem_write(h.sym['vx_d3d_infocache'],pack([0])) # .851: revive on for every program
 t1=resource(1,2001,0xc0000);z1=resource(2,2002,0xd0000,True);t2=resource(3,2003,0xe0000)
 assert register(t1)==0 and register(z1)==0 and register(t2)==0
 # DirectDraw's surface list (DDRAWI_DIRECTDRAW_LCL.lpGbl at 4, GBL.dsList at 0x174, SURFACE_INT lpLcl at 4, lpLink at 8): t2 listed
 ddg=ARENA+0xc800;si=ARENA+0xc700;u.mem_write(ARENA+0xb000+4,pack([ddg]));u.mem_write(ddg+0x174,pack([si]));u.mem_write(si,pack([0,t2,0]))
 tgt=lambda a,b:struct.pack('<BBHII',41,0,1,a,b)
 assert dp2(tgt(2001,2002))==0
 destroy(z1);destroy(t1)          # the program destroys its target and depth surfaces (mode unchanged): unbound, both kept aside
 u.mem_write(z1,bytes(128))       # DirectDraw frees the depth object (its heap block given to something else)
 assert dp2(tgt(2003,0))==0       # the next scene binds a new target with no depth surface (a DP2 SETRENDERTARGET, not the callback)
 h.generation=2;destroy(t2)       # Alt+Tab: DirectDraw frees the new target's memory (DestroySurface), Restore gives it back
 r=dp2(struct.pack('<BBHII',8,0,1,22,1))
 return r,why()

def depth_gone():
 '''.851 (REVIEW_850B, revive finished): a depth surface destroyed for good (DirectDraw no longer lists it) while the colour target is
 only restored: the target revives without depth (counted, QueryPhases 942) instead of the whole revive failing (reason 11)'''
 h,u,ctx,resource,register,dp2,destroy=setup()
 why=lambda:h.word(h.sym['vx_d3d_revive_why'])&0xFF;noz=lambda:h.word(h.sym['vx_d3d_revive_noz'])
 u.mem_write(h.sym['vx_d3d_infocache'],pack([0]))
 t=resource(1,2101,0xc0000);z=resource(2,2102,0xd0000,True)
 assert register(t)==0 and register(z)==0
 ddg=ARENA+0xc800;si=ARENA+0xc700;u.mem_write(ARENA+0xb000+4,pack([ddg]));u.mem_write(ddg+0x174,pack([si]));u.mem_write(si,pack([0,t,0])) # t listed, z not
 assert dp2(struct.pack('<BBHII',41,0,1,2101,2102))==0
 n0=noz();h.generation=2;destroy(z);destroy(t)
 r=dp2(struct.pack('<BBHII',8,0,1,22,1))
 return r,why(),noz()-n0

def alt_tab_depth():
 '''.853 (REVIEW_851A 41d): Alt+Tab, a DirectX 7 context bound by handle: DirectDraw takes the depth buffer's memory away (its fpVidMem no
 longer the bound offset) before DestroySurface: the depth binding is unbound and kept all the same (.851's offset guard is a DirectX 8
 context's only), and after the restore both are bound again'''
 h,u,ctx,resource,register,dp2,destroy=setup()
 why=lambda:h.word(h.sym['vx_d3d_revive_why'])&0xFF;guard=lambda:h.word(h.sym['vx_d3d_unbind_guard'])
 u.mem_write(h.sym['vx_d3d_infocache'],pack([0]))
 t=resource(1,2201,0xc0000);z=resource(2,2202,0xd0000,True)
 assert register(t)==0 and register(z)==0
 ddg=ARENA+0xc800;si=ARENA+0xc700;si2=ARENA+0xc740;u.mem_write(ARENA+0xb000+4,pack([ddg]));u.mem_write(ddg+0x174,pack([si]));u.mem_write(si,pack([0,t,si2]));u.mem_write(si2,pack([0,z,0])) # both listed
 assert dp2(struct.pack('<BBHII',41,0,1,2201,2202))==0
 g0=guard();zg=h.word(z+4);u.mem_write(zg+20,pack([FB+0xe0000])) # the depth buffer's memory elsewhere when DirectDraw destroys it (Alt+Tab)
 h.generation=2;destroy(z);destroy(t)
 u.mem_write(zg+20,pack([FB+0xd0000])) # Restore gives it back where it was
 r=dp2(struct.pack('<BBHII',8,0,1,22,1))
 return r,why(),guard()-g0

def alt_tab_rebind():
 '''.859 (REVIEW_858A 57c: after Alt+Tab every DrawPrimitives2 failed at the runtime's SETRENDERTARGET): DestroySurface cleared the
 handles' records; revive took both bindings back by their objects; the runtime's next SETRENDERTARGET names the same two handles: they
 are described from the bound objects (counted, QueryPhases 1046) and the call goes on, the keys kept'''
 h,u,ctx,resource,register,dp2,destroy=setup()
 u.mem_write(h.sym['vx_d3d_infocache'],pack([0]))
 t=resource(1,2301,0xc0000);z=resource(2,2302,0xd0000,True)
 assert register(t)==0 and register(z)==0
 ddg=ARENA+0xc800;si=ARENA+0xc700;si2=ARENA+0xc740;u.mem_write(ARENA+0xb000+4,pack([ddg]));u.mem_write(ddg+0x174,pack([si]));u.mem_write(si,pack([0,t,si2]));u.mem_write(si2,pack([0,z,0]))
 tgt=struct.pack('<BBHII',41,0,1,2301,2302)
 assert dp2(tgt)==0
 h.generation=2;destroy(z);destroy(t)
 r0=dp2(struct.pack('<BBHII',8,0,1,22,1))
 fb=lambda:h.word(h.sym['vx_d3d_bound_fb']);f0=fb();srt=lambda:h.word(h.sym['vx_d3d_srt']+15*4);s0=srt()
 r1=dp2(tgt);r2=dp2(struct.pack('<BBHII',8,0,1,22,1))
 return r0,r1,r2,fb()-f0,srt()-s0

def flip_alt_tab():
 '''.861 (REVIEW_859B 60a, T859: the refusal named the TARGET's handle): a flip moves the chain's handles with its memory, so the
 object the binding was keyed by no longer holds the target's handle. Alt+Tab destroys the surface that holds it now: the binding is set
 aside by its handle (QueryPhases 1096), revive takes it back, and the runtime's SETRENDERTARGET naming the two handles whose records went
 finds them through the bound chain (the fallback's trace ends at 9 with the object that holds the target's handle)'''
 h,u,ctx,resource,register,dp2,destroy=setup()
 u.mem_write(h.sym['vx_d3d_infocache'],pack([0]))
 f=resource(1,2400,0xc0000);b=resource(2,2401,0xc4000);z=resource(3,2402,0xd0000,True)
 assert register(f)==0 and register(b)==0 and register(z)==0
 al=ARENA+0xc900 # attachments (LCL +12): front -> back, back -> front and the depth (ATTACHLIST: flags, link, attached, int)
 u.mem_write(al,pack([0,0,b,0]));u.mem_write(al+16,pack([0,al+32,f,0]));u.mem_write(al+32,pack([0,0,z,0]))
 u.mem_write(f+12,pack([al]));u.mem_write(b+12,pack([al+16]))
 ddg=ARENA+0xc800;si=ARENA+0xc700;u.mem_write(ARENA+0xb000+4,pack([ddg]));u.mem_write(ddg+0x174,pack([si]))
 u.mem_write(si,pack([0,f,si+16]));u.mem_write(si+16,pack([0,b,si+32]));u.mem_write(si+32,pack([0,z,0])) # all three listed
 tgt=struct.pack('<BBHII',41,0,1,2401,2402)
 assert dp2(tgt)==0
 abi=h.sym['VXDD3DABI'];ho=h.word(abi+11*4)
 # a flip: the front and back objects exchange their memory (lpGbl) and their handles
 gf=h.word(f+4);gb=h.word(b+4);u.mem_write(f+4,pack([gb]));u.mem_write(b+4,pack([gf]))
 mf=h.word(f);mb=h.word(b);u.mem_write(mf+ho,pack([2401]));u.mem_write(mb+ho,pack([2400]))
 byh=lambda:h.word(h.sym['vx_d3d_unbind_byh']);n0=byh()
 h.generation=2;destroy(z);destroy(f) # Alt+Tab: the depth and the surface holding the back buffer's handle (and memory) freed
 r0=dp2(struct.pack('<BBHII',8,0,1,22,1))
 r1=dp2(tgt);r2=dp2(struct.pack('<BBHII',8,0,1,22,1))
 tr=[h.word(h.sym['vx_d3d_fbtr']+4*k) for k in range(9)]
 return r0,r1,r2,byh()-n0,tr,f

if __name__=='__main__':
 r,w=stale_kept_depth();print('a depth binding kept before a DP2 SETRENDERTARGET with no depth: DP2 after Alt+Tab ->',hex(r),'revive why',w)
 assert r==0,'.816: the DP2 binding must drop the kept depth surface (taken back: the new target alone)'
 r,w,n=depth_gone();print('a depth surface destroyed for good at Alt+Tab: DP2 ->',hex(r),'revive why',w,'revived without depth',n)
 assert r==0 and n==1,'.851: the colour target revives without its destroyed depth surface'
 r,w,g=alt_tab_depth();print('Alt+Tab with the depth buffer\'s memory taken first: DP2 ->',hex(r),'revive why',w,'unbinds refused by the guard',g)
 assert r==0 and g==0,'.853: a DirectX 7 context\'s depth binding unbound and revived after Alt+Tab'
 r0,r1,r2,nf,ns=alt_tab_rebind();print('Alt+Tab, then the runtime\'s SETRENDERTARGET naming the handles whose records went: revive',hex(r0),'SETRENDERTARGET',hex(r1),'next',hex(r2),'described from the bound object',nf,'refused',ns)
 assert r0==0 and r1==0 and r2==0 and nf>=1 and ns==0,'.859: the bound objects stand in for their cleared handles'
 r0,r1,r2,nb,tr,f=flip_alt_tab();print('a flip, then Alt+Tab destroys the surface holding the target\'s handle: revive',hex(r0),'SETRENDERTARGET',hex(r1),'next',hex(r2),'set aside by handle',nb,'fallback trace',[hex(x) for x in tr])
 assert r0==0 and r1==0 and r2==0 and nb==1 and tr[7]==9,'.861: the target set aside by its handle and found again through the bound chain'
 print('5 kept-binding cases passed.')
