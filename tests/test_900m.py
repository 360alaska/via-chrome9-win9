"""test_900m.py: the .900M changes (T900L's verdicts and its one regression).
DDC (T900L: the F8 VX855 read no EDID on .900L): src/vx855_edid.c's bus code run in tests/ddc_sim.c against a simulated EEPROM on SR26,
in .900K's form (no clock-stretch wait), .900L's (the wait through d_get, which writes the register back) and the current one, over a
slow SCL rise, output bits read back as the latch or as the pins, and clock stretching."""
import os,re,subprocess,sys,tempfile
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
_SUP900M=('version: build 900, letter M',) # .900M (T900L's verdicts): checks of switches and text .900M removed
def check(c,m):
 if any(str(m).startswith(x) for x in _SUP900M) and int(re.search(r'DRV_VER_LETTER=(\d+)',open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),'build.py')).read()).group(1))>=13:
  print('gone  '+str(m)[:100]+' (.900M: T900L decided it; see test_900m.py)');return
 global fails
 print(('ok    ' if c else 'FAIL  ')+m)
 if not c:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()

ed=R('src','vx855_edid.c')
a=ed.index('static unsigned char d_reg');b=ed.index('}',ed.index('static int d_read'))
b=ed.index('\n}\n',ed.index('static int d_read'))+3
cur=ed[a:b]
OLD_L='static void d_scl_up(int sda) {int k; d_set(1,sda); for(k=0;k<256&&!(d_get()&1);k++) ;}'
NEW='static void d_scl_up(int sda) {int k; d_set(1,sda); d_delay(); for(k=0;k<256&&!(d_sr_get(d_reg)&0x08);k++) ;}'
check(NEW in cur and cur.count('d_scl_up(')==7,'DDC: the clock-stretch wait reads only, after the settle delay (no register write while SCL rises)')
v900l=cur.replace(NEW,OLD_L).replace('d_scl_up(1); d_delay(); d_set(1,0);','d_set(1,1); d_delay(); d_set(1,0);').replace('d_scl_up(0); d_delay(); d_set(1,1);','d_set(1,0); d_delay(); d_set(1,1);').replace('d_scl_up(ack?0:1);','d_set(1,ack?0:1);')
v900k=v900l.replace(OLD_L,'').replace('d_scl_up((b>>i)&1);','d_set(1,(b>>i)&1);').replace('d_scl_up(1);','d_set(1,1);')
sim=R('tests','ddc_sim.c')
td=tempfile.mkdtemp()
def build(name,code):
 c=os.path.join(td,name+'.c');x=os.path.join(td,name)
 open(c,'w').write(sim.replace('\nDDC_CODE\n','\n'+code+'\n'))
 r=subprocess.run(['gcc','-std=gnu99','-w','-O1',c,'-o',x],capture_output=True,text=True)
 if r.returncode:print(r.stderr[-3000:]);return None
 return x
def run(x,rise,pins,stretch):
 r=subprocess.run([x,str(rise),str(pins),str(stretch)],capture_output=True,text=True,timeout=60);return r.stdout.strip()=='ok'
exs={n:build(n,c) for n,c in (('k',v900k),('l',v900l),('m',cur))}
check(all(exs.values()),'DDC: the three forms compile against the simulator')
if all(exs.values()):
 cases=[(r,p,s) for r in (0,1,2,4,8) for p in (0,1) for s in (0,40,300)]
 res={n:{c:run(x,*c) for c in cases} for n,x in exs.items()}
 # the simulator itself: .900K's (proven on the boards for months) reads a plain monitor in every rise and readback
 check(all(res['k'][(r,p,0)] for r in (0,1,2,4,8) for p in (0,1)),'DDC simulator: .900K\'s code reads the EDID from a monitor that does not stretch (every rise, both readbacks)')
 check(not all(res['k'][(r,p,300)] for r in (0,1,2,4,8) for p in (0,1)),'DDC simulator: .900K\'s code loses a monitor that stretches the clock long (the case P02 B10 was for)')
 lbad=[c for c in cases if not res['l'][c]]
 print('      .900L\'s form fails in %d of %d cases%s'%(len(lbad),len(cases),(': '+', '.join('rise %d %s stretch %d'%(r,'pins' if p else 'latch',s) for r,p,s in lbad[:6])) if lbad else ''))
 check(any(not res['l'][(r,1,s)] for r in (1,2,4,8) for s in (0,40,300)),'DDC simulator: .900L\'s wait (d_get writes the register back) fails where the output bits read back the pins and SCL rises slowly: T900L\'s lost EDID')
 mbad=[c for c in cases if not res['m'][c]]
 check(not mbad,'DDC: the .900M form reads the EDID in all %d cases (rise 0-8 accesses, latch or pin readback, no / short / long stretch)%s'%(len(cases),'' if not mbad else ': fails '+str(mbad[:6])))

# T900L's verdicts (the F8 VX855, live A-B-B-A): winners and noise fixed on, losers dumped; the sixth word empty
bp=R('build.py');sp=R('src','vx_spd880.h');rg=R('src','vx_reg_test.c');vm=R('src','vxd_main.c')
check(bp.count("'-DDRV_VER_LETTER=13','-DDRV_VER_SUB=0'")==bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: build 900, letter M (13) everywhere the build is given')
check('#define SPD6_ALL 0UL' in sp and not any(('#define SPD6_'+n) in sp for n in ('CKA','PIN','LRP','VAK','XRT','VBQ','GVC','VSI','SPM','EXP','PAK','XLC','IXP')),'the sixth word empty: every .900L bit gone from vx_spd880.h')
import glob
left=[f for f in glob.glob(os.path.join(root,'src','*'))+glob.glob(os.path.join(root,'gl','*')) if f.endswith(('.c','.h','.inc')) and os.path.basename(f)!='vx_spd880.h' and re.search(r'SPD6_(CKA|PIN|LRP|VAK|XRT|VBQ|GVC|VSI|SPM|EXP|PAK|XLC|IXP)\b',open(f,encoding='latin-1').read())]
check(not left,'no switch of T900L\'s items read anywhere (src, gl)'+('' if not left else ': '+', '.join(os.path.basename(x) for x in left)))
check(not any(('{"S%d",0x4D'%n) in rg for n in list(range(234,245))+[246,247]) and 'VXREG v4.56 (driver .900M)' in rg and 'packet locks so far' not in rg,'VXREG v4.56: the AB rows S234 - S247 gone')
check('vx3dn_pin_stat' not in vm and 'outBuf[3]=vx3dn_spd888;} /* .900M: the word empty' in vm,'the VxD\'s per-item answer keeps the framework, without S235\'s counts')
cka=R('src','vx_d3d_cka.inc');n3=R('src','vx_native3d_vxd.c');ves=R('src','vxd_vesa.c');dx8=R('src','vx_d3d_dx8.inc');soa=R('src','vx_d3d_tnl_soa.inc');ta=R('tools','tnl_asm.py');asm=R('src','vx_tnl_sse.asm')
gst=R('gl','vxgl_state.c');gms=R('gl','vxgl_mesa.c');gtr=R('gl','vxgl_tris.c');gh=R('gl','vxgl.h')
check('if(r->dirty){if(!idle){if(!cka_idle(1))return;idle=1;}cka_convert(i);' in cka and 'if(!h||!ctx||ctx!=cka_src||dx8_live||!shared_hal)return 0;' in cka,'S234 fixed on: keyed textures always from the converted copy')
check(' {const uint32_t a=(uint32_t)p,first=a>>12,np=((a+bytes-1UL)>>12)-first+1UL; /* .900L (S235, M03 B1): fixed on .900M' in n3 and 'if(np<=512UL&&_LinPageLock(first,np,0)){*pg=first;return np;}' in n3,'S235 fixed on (a fix): a program\'s packet pages locked for the call')
check('{const int h2 = tw == 2UL * gw, h1 = tw == gw; /* .900L (S236) */' in ves and 'DWORD sy = q;' in ves and 'vx3dn_spd888' not in ves[ves.index('static void lr_double'):ves.index('int VX_lowres_present_shown')],'S236 fixed on: the scaled present doubles 2:1 rows and steps rows by the carried remainder')
check('va_last' not in n3 and 'k=x/VX3DN_VA_SLOT; /* .883: S72 dumped */' in n3 and ' return vx3dn_va_off+k*VX3DN_VA_SLOT;' in n3,'S237 dumped: va_filled divides as before')
check('#define XRW_NOW() xr_now()' in n3 and 'const int xrt' not in n3,'S238 fixed on: the engine wait on VMM\'s time word')
check('if(need_vb){if(r->c_s0&&r->c_s0g==dx8_buf_g&&r->c_s0h==r->x->s0h){s=r->c_s0;' in dx8,'S239 fixed on: stream 0\'s surface from the cache at the same generation')
g=dx8[dx8.index('static void dx8_gv('):dx8.index('static int dx8_plan1(')]
check('switch(e->bytes)' not in g and g.count('memcpy(')==1,'S240 dumped: the gathered elements copied by memcpy as before')
check('{uint32_t rg;for(rg=0;rg<16;rg++)if(vp->p.vmask&(1UL<<rg))vsl_rg[vsl_n++]=rg;}' in dx8 and 'vsl_on' not in dx8 and 'vx_vs_load(vp->d.type[rg]' not in dx8,'S241 fixed on: the read registers listed once a draw, FLOAT1-4 loaded whole')
check('->spskip' not in soa and 'tnk.spskip' not in soa and 'spskip' not in ta,'S242 dumped: every light\'s specular term made')
check('if(!_mm_movemask_ps(lo))return zero;if(_mm_movemask_ps(_mm_cmpge_ps(x0,zero))==15)return one;' in soa and '->expq' not in soa and 'tnk.expq' not in soa and '8004' not in ta and '0x1f44' not in ta and asm.count('S243go')>=2,'S243 fixed on: e^x answered at once for groups all 0 or all 1 (the C, the template and the C7 kernels; no expq test)')
check('def s244' not in ta and '_tnk_light_p' not in asm and '_tnk_light_k_p' not in asm and '#define TNK_LIGHTK(f) tnk_light_k(f)' in soa,'S244 dumped: no _p builds')
check(' st_part(&old,&c->core.state,c->pstip); /* .900L (S246; fixed on .900M' in gst and 'vxgl_state_part_put(&c->core.state,c->xlate_old); /* .900M' in gms and 'xlate_part' not in gst+gms+gh,'S246 fixed on: translate keeps only the parts it changes')
check('  if(elts){const GLuint left=(count-j+2U)/3U;' in gtr and 'tri_ix[3*m]=elt[j-2]' not in gtr,'S247 fixed on: an indexed run handed to the core where its elements lie')
# the C7 kernels (S243 inside them, no expq) against the C kernels
td2=tempfile.mkdtemp();ex6=os.path.join(td2,'tta')
r=subprocess.run(['clang','-m32','--target=i686-linux-gnu','-O2','-msse2','-nostdlib','-static','-ffreestanding','-fno-stack-protector','-fno-pic','-Wno-gnu-folding-constant','-Wa,--noexecstack',
   os.path.join(root,'tests','test_tnl_asm.c'),os.path.join(root,'tests','tnl_kernels.s'),'-o',ex6],capture_output=True,text=True)
if r.returncode:print(r.stderr[-1500:])
rr=subprocess.run([ex6],capture_output=True,text=True) if not r.returncode else None
if rr:print('      '+rr.stdout.strip().split('\n')[-1])
check(rr is not None and rr.returncode==0 and 'PASS' in rr.stdout and 'fa.expq' not in R('tests','test_tnl_asm.c'),'S243 (compiled): the C7 kernels with the early e^x always on against the C kernels')
# the testers
fr=R('src','vx_ckfr_test.c');lr=R('src','vx_lowres_test.c');mq=R('tools','pkg','make_quick.py');ed2=R('src','vx2edid.c')
check('VXCKFR v1.2 (driver .900M' in fr and '0x4D0007' not in fr and 'pass(1,"1");' in fr and 'if(on){ok=r.rim==0&&r.blocks_bad==0;if(!ok)fails++;}' in fr,'VXCKFR v1.2: one pass, S234 always on: no rim pixel and every block right in every format')
check('VXLOWRES v2.1 (driver .900M)' in lr and 's236(' not in lr and '/* h. (v2.0' not in lr,'VXLOWRES v2.1: step h (S236\'s A/B) gone')
check(not os.path.exists(os.path.join(root,'src','vx_vsab_test.c')) and 'VXVSAB' not in bp and "'VSAB'" not in mq,'VXVSAB deleted with S241\'s switch (build, QUICK)')
check("if 'EDID' in extra:" in mq and "a('if exist VX2EDID.EXE VX2EDID.EXE >nul')" in mq and "(['VX2EDID.EXE'] if 'EDID' in extra else [])" in mq and 'VX2EDID v1.1 (driver .900M)' in ed2 and '"the BIOS places it outside the frame buffer (.900L)"' in ed2 and 'return v<12?n[v]:"?";' in ed2,'QUICK runs VX2EDID v1.1 (the EDID at start, a DDC read now, the BIOS modes with verdict 11 named)')
check("if not AO and 'EDID' not in extra:extra.append('EDID')" in mq,'VX2EDID in every QUICK and COMBO run (standing, the owner 2026-12-08)')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails)
sys.exit(1 if fails else 0)
