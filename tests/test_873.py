#!/usr/bin/env python3
import re,os
"""test_873.py (.873): CRITIQUE_R10_869_U2's fixes (R10-20 to R10-35, U21) on the host.
  python3 tests/test_873.py     (exit 1 on a difference)"""
import ctypes,os,struct,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src')
fails=0
_F888=('.880 (R10-95, 21 too); R10-27', '.880 (R10-95); R10-27: MOVE') # .888: changed on purpose (R10-252: reason 20 joins 10 and 21; test_888.py)
_SUP900L=('R10-32: a pbuffer swap',) # .900L (R18_900K): checks of text the fixes changed, held by test_900l.py
def check(ok,name):
 if any(name.startswith(x) for x in _SUP900L) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=12:
  print('gone  '+name+' (.900L: see test_900l.py)');return
 global fails
 if not ok and name.startswith(_F888):print('gone  '+name+' (.888: see test_888.py)');return
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def rd(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def cc(code,name,flags=()):
 d=tempfile.mkdtemp();c=os.path.join(d,name+'.c');open(c,'w').write(code);exe=os.path.join(d,name)
 r=subprocess.run(['gcc','-std=gnu99','-O1','-w','-I'+src,c]+list(flags)+['-lm','-o',exe],capture_output=True,text=True)
 if r.returncode:print(r.stderr[:1500]);return 99,''
 r=subprocess.run([exe],capture_output=True,text=True);return r.returncode,r.stdout
dx8=rd('src','vx_d3d_dx8.inc');hal=rd('src','vx_d3d_hal.c');vxd=rd('src','vx_native3d_vxd.c');dd=rd('src','vx_ddraw.c')
fl=rd('src','vx855_flip.c');d2=rd('src','vx855_2d.c');vs=rd('src','vx_d3d_vs.inc');soa=rd('src','vx_d3d_tnl_soa.inc')
icd=rd('gl','vxgl_icd.c');tris=rd('gl','vxgl_tris.c');glh=rd('gl','vxgl.h')

# R10-20 / R10-21 / R10-22 / U21: the DX8 layer
check('if(r->seg_off>0xFFFFFFFFUL-(uint32_t)r->p->dwVertexOffset){*err_src=r->nmap?dx8_map[0][1]:r->src_cmd;r->used=0;r->nmap=0;return VX_D3D_INVALID;}' in dx8,
      'R10-20: a user-memory offset plus the segment start that wraps fails the segment (as a bad buffer)')
check(dx8.count('r->p->dwVertexLength*vs:0xFFFFFFFFUL')==0 and dx8.count('r->p->dwVertexLength*vs:0;')==2 and 'r->p->dwVertexLength*vs:0, /* .873' in dx8,
      'R10-21: a vertex count whose bytes overflow is no vertices (0), in dx8_flush, dx8_s0_avail and dx8_streams; 0xFFFFFFFF only for no length')
# R10-21 by the numbers: DX8_MFIT from the source, the three forms
mf=[l for l in rd('src','vx_spd868.h').splitlines() if l.startswith('#define DX8_MFIT')][0]
rc,out=cc('#include <stdint.h>\n#include <stdio.h>\n'+mf+r'''
static uint32_t avail(uint32_t len,uint32_t vs){if(!len)return 0xFFFFFFFFu;return DX8_MFIT(len,vs)?len*vs:0;}
int main(void){int bad=0;if(avail(0,32)!=0xFFFFFFFFu)bad|=1;if(avail(100,32)!=3200)bad|=2;if(avail(0x08000001u,32)!=0)bad|=4;if(avail(0xFFFFFFFFu,0xFFFFFFFFu)!=0)bad|=8;printf("%x\n",bad);return bad!=0;}''','mfit')
check(rc==0,'R10-21: no length -> unbounded, 100 x 32 -> 3200, 0x08000001 x 32 (overflow) -> 0 (%s)'%out.strip())
check('if(vp->ctx!=r->c->handle||vp->handle!=r->x->vs){vx_d3d_dx8_stat[DX8S_VSDROP]++;return 0;}' in dx8,
      'R10-22: a draw whose shader slot is no longer this context\'s and handle\'s dropped and counted (.874, review B: not INVALID)')
check('memcpy(&b->g,s->lpGbl,offsetof(DDRAWI_DDRAWSURFACE_GBL,ddpfSurface));' in dx8 and 'b->g=*s->lpGbl;' not in dx8,
      'U21: a buffer\'s global part copied up to the pixel format, the rest zero')

# R10-23: the FPU verdict tables, extracted and run with 17 emulated processes
i=hal.index('static uint32_t sse2_hw,tnl_hw,fpu_bad_n');j=hal.index('/* .830 (advisor, eighth review): a bracket inside a bracket',i)
body=hal[i:j]
body=body.replace('static int fpu_bad_me(void);static int tnl_offer(void) {return sse_known?(tnl_hw&&!fpu_bad_all&&!fpu_bad_me()):vx_d3d_tnl!=0;}','')
body=body.replace('static int tnl_offer_sys(void) {return sse_known?tnl_hw:vx_d3d_tnl!=0;}','') # .875 (R10-41)
rc,out=cc(r'''#include <stdint.h>
#include <stdio.h>
typedef unsigned long DWORD;typedef long LONG;
#define TOKENS 64
static DWORD cur=1;static LONG rc_keep;static int dead[200];
static DWORD GetCurrentProcessId(void){return cur;}static LONG my_token(void){return (LONG)cur*7;}
static int owner_alive(uint32_t pid){return pid&&pid<200&&!dead[pid];}
'''+body+r'''
int main(void){int bad=0,k;
 for(k=1;k<=17;k++){cur=k;fpu_bad_set(2);}
'''+(r''' cur=17;if(fpu_bad_all||!fpu_bad_me())bad|=1; /* .892 (R10-346): nine waiting, each refusing only its own process */
''' if 'fpu_wait_n++' in hal else r''' if(!fpu_bad_all)bad|=1; /* nine waiting */
''')+r''' for(k=1;k<=17;k++)if(k!=3){dead[k]=1;fpu_bad_forget(k);}
 fpu_bad_count();
 if(fpu_bad_all)bad|=2; /* the waiters died: every other process back on SSE (.872: fpu_wait_over kept it off until reboot) */
 cur=3;if(!fpu_bad_me())bad|=4; /* the live verdict kept */
 cur=50;if(fpu_bad_me())bad|=8;
 for(k=0;k<200;k++)dead[k]=0;for(k=100;k<170;k++){cur=k;fpu_bad_set(2);} /* 70 more live verdicts: room for every one */
 {int n=0;for(k=0;k<TOKENS;k++)if(fpu_wait_pid[k])n++;if(n!=63)bad|=16;} /* 3 and 7 new in the table, the other 63 waiting (.872's eight waiting dropped 55 of them) */
 printf("%x\n",bad);return bad!=0;}''','fpu873')
check(rc==0,'R10-23: 17 emulated processes, then 16 of them gone: SSE back for everyone else (no sticky overflow); the live verdict kept (%s)'%out.strip())
check('fpu_wait_over=' not in hal and 'fpu_wait_over;' not in hal and 'fpu_wait_over,' not in hal,'R10-23: fpu_wait_over removed')

# R10-24: a stage 1-2 loss sent once more on the single-submit path
check(('again=p->op==VX3DN_DRAW&&(vx3dn_stage==1||vx3dn_stage==2);' in vxd or 'again=p->op==VX3DN_DRAW&&vx3dn_stage<3;' in vxd) and 'if(again){vx3dn_reg_draws++;rc=fx_retire_stop(0)?vx3dn_execute(p,&io,&last_status):VX3DN_LOST;' in vxd,
      'R10-24: after a good reset, a register-path packet lost at stage 1 or 2 is sent once more (never at stage 3 on)')
check('if(cons)*cons=vx3dn_stage>=3;} /* lost again' in vxd,'R10-24: lost again: counted used only if a primitive word went out')
# R10-25 / R10-26 / R10-27 / R10-28
check('if(code!=0x85500028UL&&lock_wanted_l(pid))lock_on(h);' in dd and 'static int lock_wanted_l(DWORD pid) {int r;if(lks_lk==(LONG)GetCurrentThreadId())return lock_wanted(pid);lks_enter();r=lock_wanted(pid);lks_leave();return r;}' in dd,
      'R10-25: the reopen path reads the memory-lock table under its lock (not across the call)')
check('if(fl_vb==1&&!vb_begin(st1_port(),60)) {fl_timeouts++;' in fl[fl.index('case VXF_RESET:'):fl.index('case VXF_INFO:')], # .880 (R10-96): and the answer is VXF_TIMEOUT
      'R10-26: VXF_RESET waits for the next blank after writing start 0')
up=d2[d2.index('  case VXO_UPDATE:'):d2.index('  case VXO_FLIP:')];mv=d2[d2.index('  case VXO_MOVE:'):d2.index('  default: ov_reason=98;')] # .880 (R10-130): REGW / REGR gone
check('if(rc==1&&(ov_reason==10||ov_reason==21)) {ov_odd=odd0; rc=3; break;}' in up and up.index('ov_reason==10')<up.index('ov_hw_hide()'),'.880 (R10-95, 21 too); R10-27: UPDATE with the V1 unit busy answers busy (3), nothing hidden')
check('if(rc==1&&(ov_reason==10||ov_reason==21)) {rc=3; break;}' in mv and mv.index('ov_reason==21)) {rc=3')<mv.rindex('ov_hw_hide()'),'.880 (R10-95); R10-27: MOVE the same')
check('if(r[VXO_R_RESULT]==3) {p->ddRVal=DDERR_WASSTILLDRAWING; return DDHAL_DRIVER_HANDLED;}' in dd and 'r[VXO_R_RESULT]==3?DDERR_WASSTILLDRAWING:DD_OK;' in dd,
      'R10-27: the HAL maps 3 to DDERR_WASSTILLDRAWING in UpdateOverlay and SetOverlayPosition')
check('(p->dwFlags&DDLOCK_DONOTWAIT)!=0,&lh);' in dd and 'first==-2?DDERR_WASSTILLDRAWING:DDERR_SURFACEBUSY' in dd and 'lks_leave();if(nowait)return -2;Sleep(1);continue;' in dd,
      'R10-28: a DONOTWAIT Lock on a converting slot answers busy (tests/lks869.c runs it: test_869)')

# R10-29: the VS clipper (vx_d3d_vs.inc on the host)
rc,out=cc(r'''#include <stdint.h>
#include <stdio.h>
#include "vx_d3d_vs.inc"
int main(void){int bad=0,k,n;static vx_vs_cv poly[16],tmp[16];const float b[4]={-1,1,-1,1};
 /* 15 vertices on a circle inside x <= w except vertex 7, past it: one out, two cuts: 16 (.869's m > 14 refused it) */
 memset(poly,0,sizeof(poly));
 for(k=0;k<15;k++){double a=6.283185307179586*k/15;poly[k].p[0]=(float)(0.9*cos(a));poly[k].p[1]=(float)(0.9*sin(a));poly[k].p[2]=0.5f;poly[k].p[3]=1.0f;}
 poly[0].p[0]=1.5f;
 n=vx_vs_clip_poly(poly,15,b,tmp);if(n!=16)bad|=1;
 for(k=0;k<n;k++)if(poly[k].p[0]>poly[k].p[3]*1.0001f)bad|=2;
 /* 15 vertices with two out on different planes: 17 needed: refused, nothing written past 16 */
 for(k=0;k<15;k++){double a=6.283185307179586*k/15;poly[k].p[0]=(float)(0.9*cos(a));poly[k].p[1]=(float)(0.9*sin(a));poly[k].p[2]=0.5f;poly[k].p[3]=1.0f;}
 poly[0].p[0]=1.5f;poly[4].p[1]=1.5f;
 n=vx_vs_clip_poly(poly,15,b,tmp);if(n!=0)bad|=4;
 /* w: 1.5 x 2^-127 (1/w finite: was refused), 2^-149 (1/w infinite: refused), 0 and -1 refused */
 if(!vx_vs_wok(1.5f*5.877471754111438e-39f))bad|=8;
 if(vx_vs_wok(1.401298464324817e-45f))bad|=16;if(vx_vs_wok(0.0f)||vx_vs_wok(-1.0f))bad|=32;if(!vx_vs_wok(1.0f))bad|=64;
 {vx_vs_cv l[2];memset(l,0,sizeof(l));l[0].p[2]=0;l[0].p[3]=1.5f*5.877471754111438e-39f;l[1]=l[0];if(!vx_vs_clip_line(l,b))bad|=128;}
 printf("%x\n",bad);return bad!=0;}''','clip873')
check(rc==0,'R10-29: 15 vertices growing to 16 clipped (was refused), 17 refused; w in [2^-127, 2^-126) usable, 2^-149, 0, -1 not (%s)'%out.strip())
check('||!(poly[0].p[3]>=VX_VS_WMIN)||' not in dx8 and 'if(pv==1){if(vx_vs_code(poly[0].p,vw.b)||!vx_vs_wok(poly[0].p[3])' in dx8,'R10-29: a point takes the 1/w test')

# R10-30: frc(-0) the same in the SSE kernel as in the interpreter
_s=soa;open(os.path.join(here,'vsq_kernel.inc'),'w').write(''.join(_s[_s.index('/* TNK KERNELS BEGIN %d'%n):_s.index('/* TNK KERNELS END %d */'%n)] for n in (1,2,3)))
so=os.path.join(tempfile.mkdtemp(),'vs_host.so')
r=subprocess.run(['gcc','-std=c99','-O1','-msse2','-shared','-fPIC',os.path.join(here,'vs_host.c'),'-o',so,'-lm'],capture_output=True,text=True)
if r.returncode:print(r.stderr[:1500]);check(False,'R10-30: vs_host built')
else:
 L=ctypes.CDLL(so);L.vs_compile.argtypes=[ctypes.POINTER(ctypes.c_uint32),ctypes.c_uint32]
 def dst(ty,n,mask=0xF):return 0x80000000|(ty<<28)|(mask<<16)|n
 def srcr(ty,n,sw=0xE4):return 0x80000000|(ty<<28)|(sw<<16)|n
 tok=[0xFFFE0101,19,dst(0,0),srcr(1,0),1,dst(6,0),srcr(0,0),1,dst(4,0),srcr(1,1),0xffff]
 T=(ctypes.c_uint32*len(tok))(*tok);crc=L.vs_compile(T,len(tok))
 vals=[-0.0,0.0,-0.25,-3.0,2.75]
 v=[[0.0]*4 for _ in range(16)];v[0]=[vals[0],vals[2],vals[3],vals[4]];v[1]=[0,0,0.5,1]
 V=(ctypes.c_float*64)(*[x for row in v for x in row]);C=(ctypes.c_float*384)();O=(ctypes.c_float*46)()
 L.vs_run(V,C,O);one=[struct.pack('<f',O[12+k]) for k in range(4)]
 V4=(ctypes.c_float*256)(*([x for row in v for x in row]*4));O4=(ctypes.c_float*184)();q=L.vs_run4(V4,4,C,O4)
 four=[struct.pack('<f',O4[12+k]) for k in range(4)]
 check(crc==0 and q and one==four and one[0]==struct.pack('<f',0.0),'R10-30: frc(-0) is +0 in the SSE kernel as in the interpreter; -0.25, -3, 2.75 bit for bit the same (kernel ran: %s)'%bool(q))
check('t=_mm_or_ps(t,_mm_and_ps(x,QA(f->k[1])));' in soa,'R10-30: vsq_floor keeps x\'s sign')
asm=rd('src','vx_tnl_sse.asm');check('_vsq_run proc near' in asm,'R10-30: vx_tnl_sse.asm regenerated (tools/tnl_asm.py)')

# GL: R10-31 to R10-35
check('if(c->fb&&c->fb_made!=c->fb->made){vxgl_engine_lock();if(c->fb_made!=c->fb->made)core_targets(c);vxgl_engine_unlock();}' in rd('gl','vxgl_mesa.c') and 'if(fb->back||fb->depth||fb->front){vxgl_surf_freed++;fb->made++;}' in icd,'review B #1, #2 (.874): glClear refreshes the targets too; freed surfaces count as changed')
check('if(c->fb&&c->fb_made!=c->fb->made)vxgl_core_targets(c);' in tris and tris.index('vxgl_core_targets(c);')>tris.index('vxgl_engine_lock(); /* render start'),
      'R10-31: a pipeline run refreshes the core\'s targets (under the engine lock) when the window\'s surfaces were made again')
check('if(pb_copy_front(fb)){fb->pb_keep=1;fb->fstate=(fb->fstate|1)&~2;return 1;}\n  return 0;}' in icd and 'static int pb_copy_front(vxgl_fb *fb)' in icd and 'if(!ok&&!fb->front&&(dst=soft_front(fb))!=0' in icd,
      'R10-32: a pbuffer swap copies the back by the CPU when the front blit cannot; never the hidden window')
check('if(primary&&IDirectDrawSurface7_IsLost(primary)!=DD_OK){vxgl_mode_gen++;' in icd and icd.count('fb->sf_lost=1;')==2 and 'int sf_lost;' in glh and 'f->sf_lost=1;*v=1;' in icd,
      'R10-33: every primary loss counted; a pbuffer\'s own back / depth loss reported (sticky)')
check('while((!ok||(zb&&!fb->depth))&&(w>16||h>16)){if(w>=h)w=(w+1)/2;else h=(h+1)/2;ok=fb_make_surfaces(fb,w,h);}' in icd and 'SetWindowLongA(p->w,GWL_USERDATA,VX_PB_LARGEST);' in icd and 'if(f&&f->pb_fit_w)*v=' in icd,
      'R10-34: a largest pbuffer is fitted again when its surfaces are made; WIDTH / HEIGHT report the size made')
check('if(layer&&(a[k]<WGLA_NUMBER_PIXEL_FORMATS||a[k]>WGLA_NUMBER_UNDERLAYS))' in icd,'R10-35: attributes 2000-2009 answered whatever the layer')
# .873 (REVIEW_872A 85a): texm3x3spec compiled as VIA's T03 program, through the core (tests/core.so, as test_861)
r=subprocess.run(['gcc','-std=c99','-shared','-fPIC','-O2',os.path.join(src,'vx_d3d_core.c'),os.path.join(src,'vx_native3d_hw.c'),'-o',os.path.join(here,'core.so')],capture_output=True,text=True)
if r.returncode:print(r.stderr[:1500]);check(False,'core.so built')
else:
 sys.path.insert(0,here);import ctypes as C;import test_core as T
 lib=T.lib;U=T.U;PSV=0xFFFF0101;PSE=0xFFFF
 def PD(ty,n,m=0xF,mod=0):return 0x80000000|(ty<<28)|(m<<16)|mod|n
 def PS_(ty,n,sw=0xE4,md=0):return 0x80000000|(ty<<28)|(sw<<16)|(md<<24)|n
 class B(T.Contract):
  def runTest(self):pass
 t=B();t.setUp();info=t.info
 def drawm3(kind,md=4,cn=0,tail=()):
  t.setUp();t.cubes[5]=[0x30000+k*0x100 for k in range(6)]
  tk=[PSV,66,PD(3,0),73,PD(3,1),PS_(3,0,md=md),73,PD(3,2),PS_(3,0,md=md),kind,PD(3,3),PS_(3,0,md=md)]+([PS_(2,cn)] if kind==76 else [])+list(tail)+[1,PD(0,0),PS_(3,3),PSE]
  a=(C.c_uint32*len(tk))(*tk);rr=lib.vx_d3d_ps_compile(a,len(tk),C.byref(t.context.ps))
  if rr!=1:return None,rr
  t.context.ps[0]=1
  for k in range(8):
   s=t.context.state.tss[k];s[0]=0;s[1]=1;s[11]=k
  t.context.state.tss[0][0]=7;t.context.state.tss[0][1]=4;t.context.state.tss[3][0]=5
  vb=b''
  for x,y in ((8,8),(56,8),(8,56)):
   vb+=struct.pack('<4fI2f',x,y,.5,1.,0xFFFFFFFF,0.25,0.5)
   for rw in ((0,0,1),(0,1,0),(1,0,0)):vb+=struct.pack('<3f',*rw)
  fvf=0x44|(4<<8)|(1<<18)|(1<<20)|(1<<22)
  t.calls.clear();rc=t.run_dp2(t.tri(),vb,stride=16+4+8+36,fvf=fvf)
  return list(t.calls),rc
 VIA=[0x01C00530,0x301C0053,0x00F00005,0x000D0C20, 0x00962490,0x30140924,0x00F00C05,0x00002C60, 0x00962490,0x30140924,0x00F00C05,0x00002CA0,
      0x01C00530,0x4000D054,0x0012C105,0x00020C60, 0x01C00530,0x4020E054,0x0022C205,0x00020C60, 0x00962490,0x30140924,0x00F00C05,0x00002C20,
      0x01C00530,0x3000C053,0x0042C305,0x00020C60, 0x01C00530,0x3000D053,0x00100D05,0x00020C20, 0x01C00530,0x300A0053,0x00200D05,0x00020C20,
      0x01C00530,0x001C0053,0x00100C00,0x04060C20, 0x0140B6D0,0x0000C249,0x00100C00,0x00002C20, 0x00A00538,0x3020C000,0x00F20D05,0x00000420,
      0x01C00530,0x301C0053,0x00F20005,0x000D0820] # REVIEW_871C 84b's T03 with c0 at slot 20h (VXPSQ U's words, right on the C7)
 calls,rc=drawm3(76)
 ok=calls is not None and len(calls)==1
 if ok:
  p=calls[0];w=list(p.shader.words[:p.shader.count*4])
  diff=[i for i in range(min(len(w),len(VIA))) if w[i]!=VIA[i] and not (i==51 and w[i]^VIA[i]==0x1000)] # (word 12's w3: our closing MOV oC0 saturates, bit 12; VIA's not: oC0 is clamped either way)
  check(p.shader.count==13 and not diff,'85a: spec (tex t0; texm3x3pad x2 _bx2; texm3x3spec t3, t0_bx2, c0; mov r0, t3) compiles to VIA\'s 13 T03 words, last-read bits included (%d words, differ at %s)'%(p.shader.count,['%d: %08X want %08X'%(i,w[i],VIA[i]) for i in diff[:4]]))
  check((p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.ntau,p.stages.tau[0],p.stages.tau[1],p.stages.c22)==(0x1800E,1,3,0x800,2,0x201001B0,0x311001B1,1),
        '85a: VIA\'s set-up: 01/90 01800E, 91 1, 93 3, 95 800, TAU 201001B0 311001B1, c22 loaded (%X %X %X %X %d %08X %08X %d)'%(p.stages.h90,p.stages.h91,p.stages.h93,p.stages.h95,p.stages.ntau,p.stages.tau[0],p.stages.tau[1],p.stages.c22))
  check(lib.vx3dn_validate(C.byref(p),C.byref(info))==0,'85a: the VxD takes the spec packet (R9-25: slot 0 written by the ALU before stage 3 reads it)')
  ks=[(p.stages.kc_reg[k]) for k in range(p.stages.nkc)];check(0x20 in ks,'85a: c0 loaded at slot 20h (%s)'%ks)
 else:check(False,'85a: spec drawn (%r)'%(rc,))
 calls,rc=drawm3(76,cn=5)
 check(calls is not None and len(calls)==1 and calls[0].shader.words[33]==0x300A5053 and calls[0].shader.words[44]==0x00A50538 and 0x25 in [calls[0].stages.kc_reg[k] for k in range(calls[0].stages.nkc)],'85a: spec with c5: E read from slot 25h in words 8 and 11')
 calls,rc=drawm3(76,md=0)
 ok=calls is not None and len(calls)==1
 check(ok and all(calls[0].shader.words[4*n+3]&0x1F0000==0x0D0000 for n in (1,2,5)) and calls[0].stages.h95==0x800,'85a: spec on a plain t0 (no _bx2): words 1, 2, 5 MOVs of r12, 01/95 still 800')
 calls,rc=drawm3(76,tail=[1,PD(3,0),PS_(1,0)])
 check(calls is None,'review A2: spec with t0 written after it: refused (t0 and t3 are both r0)')
 calls,rc=drawm3(76,tail=[1,PD(0,1),PS_(3,0)])
 check(calls is not None and len(calls)==1 and calls[0].shader.count==15 and calls[0].stages.h95==0x1000 and calls[0].shader.words[7]==0x000D0CE0,'85a / .875 (86a): spec with t0 read after it: drawn, the texel kept in r15 (MOV r15, r0 as word 1; 01/95 1000)')
 # .873 (SPD873, REVIEW_872A 85d S43): an indexed packet checked straight into its video-memory slot, as the VxD's fused copy runs it
 pre=U.in_dll(lib,'vx_d3d_prepack');ixp=U.in_dll(lib,'vx_d3d_ixpass');ixd=U.in_dll(lib,'vx_d3d_indexed')
 old=(pre.value,ixp.value,ixd.value);pre.value=1;ixp.value=1;ixd.value=1
 t.setUp();U.in_dll(lib,'vx_d3d_tnl').value=1;pre.value=1;ixp.value=1;ixd.value=1
 m4=lambda *m:struct.pack('<16f',*m);I=m4(1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1);zn,zf=1.0,200.0
 Pm=m4(1.5,0,0,0,0,2,0,0,0,0,zf/(zf-zn),1,0,0,-zn*zf/(zf-zn),0);N=8;vbs=b'';tris=[]
 for j2 in range(N+1):
  for i2 in range(N+1):vbs+=struct.pack('<6fI2f',(i2-N/2)*0.5,(j2-N/2)*0.5,6,0,0,-1,0xff806040,i2/N,j2/N)
 for j2 in range(N):
  for i2 in range(N):a2=j2*(N+1)+i2;tris+=[(a2,a2+N+1,a2+1),(a2+1,a2+N+1,a2+N+2)]
 cmds=T.cmd(28,1,struct.pack('<4I',0,0,64,64))+T.cmd(36,2,struct.pack('<I',2)+I+struct.pack('<I',3)+Pm)+T.cmd(36,1,struct.pack('<I',1)+I)+t._itl(tris)
 t._stages([(7,4,2,0,2,2,0,0)],spec=1)
 t.calls.clear();rcd=t.run_dp2(cmds,vbs,stride=36,fvf=0x152)
 U.in_dll(lib,'vx_d3d_tnl').value=0
 pre.value,ixp.value,ixd.value=old
 ps=[p for p in t.calls if p.pre_on==2 and p.bursts.n==1 and ((p.bursts.b[0]>>16)&0xFF)==2]
 check(len(ps)>0,'S43: the core made a one-burst indexed packet (%d packets; %s; %s)'%(len(t.calls),sorted(set((x.pre_on,x.bursts.n,x.bursts.b[0]>>16,x.vertex_count) for x in t.calls))[:6],rcd))
 if ps:
  p=ps[0];n=p.vertex_count;src=(C.c_uint32*(n*10))(*p.pre_w[:n*10]);want=list(src)
  vram=(C.c_uint32*(1<<18))();VBASE=0x100000
  VP=C.CFUNCTYPE(C.c_void_p,C.c_uint32,C.c_uint32)
  def vptr(off,by):return C.addressof(vram)+(off-VBASE) if VBASE<=off and off-VBASE+by<=4*(1<<18) else None
  cb=VP(vptr);C.c_void_p.in_dll(lib,'vx3dn_vptr').value=C.cast(cb,C.c_void_p).value
  U.in_dll(lib,'vx3dn_va_base').value=VBASE;U.in_dll(lib,'vx3dn_va_bytes').value=4*(1<<18)
  VPA=C.cast(cb,C.c_void_p).value # .875: SPD873 hard-coded: 'off' is no slot pointer (the path not taken), as .872
  def run873(on):
   q=T.Packet();C.memmove(C.byref(q),C.byref(p),C.sizeof(p))
   for k in range(n*10):q.pre_w[k]=0xDEADBEEF
   C.c_void_p.in_dll(lib,'vx3dn_vptr').value=VPA if on else None;C.c_void_p.in_dll(lib,'vx3dn_vsrc').value=C.addressof(src);C.c_void_p.in_dll(lib,'vx3dn_vsrc_pkt').value=C.addressof(q)
   rc=lib.vx3dn_validate(C.byref(q),C.byref(t.info))
   voff=U.in_dll(lib,'vx3dn_ix_voff').value
   tr=[];fbw=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:tr.append((r,v))),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:fbw.append((r,v))),T.TIME(lambda _:0))
   io=T.IO(None,*refs);last=U();rc2=lib.vx3dn_execute(C.byref(q),C.byref(io),C.byref(last)) if not rc else -1
   return rc,voff,q,[v for r,v in tr if r in (0x43C,0x440)],fbw,rc2
  rc,voff,q,tr1,fbw1,rce=run873(1)
  slot=list(vram[(voff-VBASE)//4:(voff-VBASE)//4+n*10]) if voff!=0xFFFFFFFF else []
  check(rc==0 and voff!=0xFFFFFFFF and slot==want and list(q.pre_w[:10])==want[:10] and q.pre_w[10]==0xDEADBEEF,
        'S43 on: validated straight into the slot (%d vertices: the slot holds the caller\'s words, pre.w only vertex 0; off %X)'%(n,voff))
  check(rce==0 and not fbw1 and U.in_dll(lib,'vx3dn_ix_voff').value==0xFFFFFFFF,'S43 on: the emitter draws from that slot with no second copy (%d frame-buffer writes), the slot handed over once'%len(fbw1))
  # review A1: a packet run a second time without a new validation (a declined capture's retry) still draws from its slot, not pre.w
  C.c_void_p.in_dll(lib,'vx3dn_vptr').value=VPA;C.c_void_p.in_dll(lib,'vx3dn_vsrc').value=C.addressof(src);C.c_void_p.in_dll(lib,'vx3dn_vsrc_pkt').value=C.addressof(q)
  qq=T.Packet();C.memmove(C.byref(qq),C.byref(p),C.sizeof(p));C.c_void_p.in_dll(lib,'vx3dn_vsrc_pkt').value=C.addressof(qq)
  rcv=lib.vx3dn_validate(C.byref(qq),C.byref(t.info));vo=U.in_dll(lib,'vx3dn_ix_voff').value
  fbx=[];refs=(T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:None),T.READ(lambda _,r:0),T.WRITE(lambda _,r,v:fbx.append(v)),T.TIME(lambda _:0))
  io=T.IO(None,*refs);last=U()
  U.in_dll(lib,'vx3dn_ix_voff').value=vo # (as if the capture declined before the draw finished: the mark still set)
  rcr=lib.vx3dn_execute(C.byref(qq),C.byref(io),C.byref(last))
  check(rcv==0 and vo!=0xFFFFFFFF and rcr==0 and not fbx,'review A1: a retry of the same packet with its mark still set draws from the slot (no copy of pre.w, %d frame-buffer writes)'%len(fbx))
  rc,voff0,q0,tr0,fbw0,rce0=run873(0)
  check(rc==0 and voff0==0xFFFFFFFF and list(q0.pre_w[:n*10])==want and rce0==0 and [v for r,v in fbw0]==want,'S43 off: as .872 (pre.w filled, the emitter copies it into a slot: %d words)'%len(fbw0))
  strip=lambda tr:[v for v in tr if not (0x21000000<=v<0x23000000 or 0x2C000000<=v<0x2D000000)]
  check(len(tr1)==len(tr0) and strip(tr1)==strip(tr0),'S43: the same engine words on and off, apart from the slot\'s place (%d words)'%len(tr1))
  bad=(C.c_uint32*(n*10))(*want);bad[5*10+3]=0xBF800000 # vertex 5: rhw -1
  src=bad;rcb,voffb,_,_,_,_=run873(1)
  check(rcb!=0 and U.in_dll(lib,'vx3dn_ix_voff').value==0xFFFFFFFF,'S43: a bad vertex refuses the packet as before; no slot handed to the emitter')
  t.setUp();lib.vx3dn_validate(C.byref(t.calls[0] if t.calls else T.Packet()),C.byref(t.info));check(U.in_dll(lib,'vx3dn_ix_voff').value==0xFFFFFFFF,'S43: any later validation clears an unused slot mark')
  C.c_void_p.in_dll(lib,'vx3dn_vptr').value=None;U.in_dll(lib,'vx3dn_va_bytes').value=0
print('test_873: %d failure(s)'%fails);sys.exit(1 if fails else 0)
