#!/usr/bin/env python3
"""test_889.py (.889): more of the sixth speed word, every item a live A/B (VXREG AB S138 .. S143), each the same result on and off:
S138 the index kernels by 8-byte halves, S139 vxs_eqw by halves, S140 the pass-through check and copy by halves (tests/test_hal_asm.c
built with SFX "h" compares the twins against the C), S141 the packet's state spans by 8-byte moves (vxs_spanz / vxs_spanc, the same
test), S142 the callbacks' short x87 save (tests/test_fpenv.c: against FNSAVE on the host's processor), S143 dx8_of's slot number by
a multiply (every slot of the board's size checked here).  python3 tests/test_889.py     (exit 1 on a difference)"""
import re,ctypes as C,os,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
def _check0(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
_SUP893=['the sixth word: S138-S143 added', 'VXREG v4.33: AB rows S138-S143', 'S138-S141: the twins'] # .893: decided after T890 (VX855) or the word / VXREG / build moved on: checked by test_893.py from .893 on
def check(ok,name):
 if any(name.startswith(x) for x in _SUP893) and int(re.search(r'DRV_VER_BUILD=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=893:
  print('gone  '+name+' (.893: see test_893.py)');return
 _check0(ok,name)
def S(f,d='src'):return open(os.path.join(root,d,f),encoding='latin-1').read()
bp=open(os.path.join(root,'build.py')).read();sp=S('vx_spd880.h');core=S('vx_d3d_core.c');hal=S('vx_d3d_hal.c');reg=S('vx_reg_test.c');span=S('vx_d3d_span.inc');x8=S('vx_d3d_dx8.inc')
ha=open(os.path.join(root,'tools','hal_asm.py')).read();asm=S('vx_hal_sse.asm');rp=open(os.path.join(here,'run.py')).read()
_B=re.search(r'DRV_VER_BUILD=(\d+)',bp).group(1) # .890: the build's own number (test_890 checks it is .890)
check(int(_B)>=889 and "DRV_VER_BUILD=888" not in bp and '10.%s.0.0'%_B in S('vx85598.inf','src/res'),'version: build 889 or later in build.py and the INF source')
# ---- the word
lib=C.CDLL(os.path.join(here,'core.so'))
want=0
for k in (123,124,125,127,128,130,131,132,135,138,139,140,141,142,143):want|=1<<(k-123)
check(want==0x1F93B7 and C.c_uint32.in_dll(lib,'vx_d3d_spd888').value&want==want and C.c_uint32.in_dll(lib,'vx3dn_spd888').value&want==want and re.search(r'SPD_FITS\(1(4[3-9]|5[0-4]),123,s1\d\d\)',sp)
      and all('#define SPD6_S%d SPD6_BIT(%d)'%(k,k) in sp for k in range(138,144)),'the sixth word: S138-S143 added, every item on at boot (0x1F93B7), the last fits its word')
check(all('{"S%d",0x%XUL,1,'%(k,0x4D00000+((k-123)<<4)) in reg for k in range(138,144)) and re.search(r'VXREG v4\.3[3-9] AB',reg) and re.search(r"getattr\(self,'spd888',0x[0-9A-F]*93B7\)",open(os.path.join(root,'verification','directdraw.py')).read()),
      'VXREG v4.33: AB rows S138-S143 (BC 4D000F0 .. 4D00140); the emulated VxD answers the new word')
if int(_B)<893: # .893: S138-S143 decided after T890 (S138 / S140 / S141 / S143 hard-coded, S139 / S142 deleted): test_893.py checks them
 # ---- S138-S141: the kernels
 names=['_vxs_checkh','_vxs_convh','_vxs_max16h','_vxs_cmm16h','_vxs_mm16h','_vxs_add16h','_vxs_eqwh','_vxs_spanz','_vxs_spanc']
 check(all(n+' proc' in asm or n+':' in asm for n in names) and all(n+':' in S('hal_kernels.s','tests') for n in names) and 'def halves(name,src):' in ha,'S138-S141: the twins and the span kernels in vx_hal_sse.asm and tests/hal_kernels.s (one generator)')
 tw=open(os.path.join(here,'hal_kernels.s')).read()
 def body(n):
  a=tw.index(n+':');b=tw.find('\n_vxs_',a+len(n)+1);return tw[a:b if b>0 else len(tw)]
 check(all('movdqu' not in re.sub(r'movdqu xmm\d+,\[ebp[^\]]*\]','',body(n)) and 'movhps' in body(n) for n in ['_vxs_max16h','_vxs_cmm16h','_vxs_mm16h','_vxs_add16h','_vxs_eqwh','_vxs_convh'])
       and 'movhps' in body('_vxs_checkh'),'S138-S140: no 16-byte unaligned load or store through esi / edi / edx left in a twin')
 check(all(body(a).count('\n')+body(a+'h').count('movhps')==body(a+'h').count('\n') and body(a+'h').count('movhps')>0 and re.sub(r'\s*movhps[^\n]*','',body(a+'h')).replace('movq','movdqu').replace('qword ptr ','').replace(a+'h:',a+':')==body(a) for a in ['_vxs_max16','_vxs_cmm16','_vxs_mm16','_vxs_add16','_vxs_eqw','_vxs_conv']),'S138-S140: each twin is its kernel with each such move split in two (nothing else changed)')
 check('if(!vx_d3d_sse2)vxs_cmm16_c(p,d,n,m);else if(SPD6_ON(SPD6_S138))vxs_cmm16h(p,d,n,m);else vxs_cmm16(p,d,n,m);' in span and 'SPD6_ON(SPD6_S138)?vxs_max16h(p,n):vxs_max16(p,n)' in span
       and 'else if(SPD6_ON(SPD6_S138))vxs_mm16h(p,n,m);' in span and 'else if(SPD6_ON(SPD6_S138))vxs_add16h(d,s,n,g);' in span
       and 'SPD6_ON(SPD6_S140)?vxs_checkh(f):vxs_check(f)' in span and 'else if(SPD6_ON(SPD6_S140))vxs_convh(f);' in span,'S138, S140: the dispatch macros pick the twin by the live switch (the C without SSE2 as before)')
 check('return SPD6_ON(SPD6_S139)?vxs_eqwh(a,b,n):vxs_eqw(a,b,n);' in core,'S139: dl_eq picks vxs_eqwh by the live switch')
 check('#define PK_FAST() (vx_d3d_sse2&&SPD6_ON(SPD6_S141))' in core and 'else if(fast)vxs_spanz((char*)p+(a),(b)-(a));else memset(' in core and 'else if(fast)vxs_spanc((char*)d+(a),(const char*)s+(a),(b)-(a));else memcpy(' in core
       and 'if(fast)vxs_spanc(d->bursts.b,s->bursts.b,n*4);else memcpy(d->bursts.b,s->bursts.b,n*4);' in core,'S141: pk_clear and pk_copy (the spans and the bursts) by the 8-byte kernels under the live switch')
 check("'-DSFX=\"h\"'" in rp and "tests/test_hal_asmh" in rp and 'tests/test_fpenv.c' in rp,'S138-S142: the suite runs the twins against the C and the short x87 save against FNSAVE')
 # ---- S142
 check('if(SPD6_ON(SPD6_S142)){fnstenv_(p);if((p[2]&0xFFFFUL)==0xFFFFUL){fninit_();save_mx(p);p[28]|=0x10UL;fpe_n[0]++;return;}fldenv_(p);}' in hal and 'fnsave_(p);save_mx(p);fpe_n[1]++;}' in hal and 'if(n>1152)out[1152]=fpe_n[0];if(n>1153)out[1153]=fpe_n[1];' in hal and 'if(p[28]&0x10UL)fldenv_(p);else frstor_(p);' in hal
       and 'const uint32_t f=p[28]&3UL;if(f==1)ldmx_(p+27);else if(f==2)' in hal,'S142: save_fp / restore_fp: FNSTENV, FNINIT and FLDENV for an empty caller stack, FNSAVE / FRSTOR otherwise; MXCSR as before')
 # ---- S143
 def inv(m):
  x=m
  for _ in range(5):x=(x*(2-m*x))&0xFFFFFFFF
  return x
 ok=True
 for sz in (4180,4176,4184,1234*4,3*16+4,  4097,8190):
  tz=0 if sz&1 else 1 if sz&2 else 2 if sz&4 else 3 if sz&8 else 4;m=sz>>tz
  if not m&1:continue
  iv=inv(m);ok&=(m*iv)&0xFFFFFFFF==1 and all((((k*sz)&0xFFFFFFFF)>>tz)*iv&0xFFFFFFFF==k for k in range(64))
 check(ok and 'typedef char dx8_sz_odd[(DX8_M&1U)&&(uint32_t)(DX8_M*DX8_INV)==1U?1:-1];' in x8 and 'SPD6_ON(SPD6_S143)?(uint32_t)(((uint32_t)((const char*)c-(const char*)contexts)>>DX8_TZ)*DX8_INV):(uint32_t)(c-contexts)' in x8,
       'S143: dx8_of\'s slot number by the odd part\'s inverse (checked at compile time; every slot of 64 for the board\'s 4180 and other sizes here)')
else:print('gone  S138-S143 (.893: decided; see test_893.py)')
if int(_B)<893:
 check('VXFPST v1.0' in S('vx_fpst_test.c') and "('VXFPST.EXE','vx_fpst_test.c')" in bp and '0x4D00130UL' in S('vx_fpst_test.c') and '0x40|0x02' in S('vx_fpst_test.c'),'VXFPST v1.0: the program\'s x87 words across EndScene and Present with S142 off and on (FPU_PRESERVE), the driver\'s save counts (QueryPhases 1152-1153)')
else:print('gone  VXFPST v1.0 (.893: v1.1, one run, S142 deleted)')
check('S143: dx8_of by the multiply and by the divide' in S('dx8_host.c','tests'),'S143: the DirectX 8 host harness compares the slot state by both forms for every slot')
print('test_889: %d failure(s)'%fails);sys.exit(1 if fails else 0)
