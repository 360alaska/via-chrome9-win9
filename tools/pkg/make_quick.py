#!/usr/bin/env python3
"""make_quick.py (.704): QUICK.BAT, the targeted test run of one build: the sanity steps every build gets (VXREG's build check, VXTLP's
picture checks, VXNOSYNC, CLXP3D) and then the steps named for what the build changed. ALL.BAT stays in the package for the full run.
usage: make_quick.py BUILD OUT.BAT STEP...   (steps: PROFV, FPU, VALOR, REV, GRIDVP, GRIDAB, PURAB, HB, REUSE, IPAB, TWAB, GLAB, SMP, FEAT, PROJ, RHW, PROF, TEAR, FILL, TRIAB, GDI, GL, FXAB, TFAB, TRAB, PSP, KB, POSAB, PST, CULLAB, VBAB, VBQ, VBOX1, NOMON, SETAB, GLCG, DX8, FUSE)"""
import sys,re
B,out,extra=sys.argv[1],sys.argv[2],sys.argv[3:]
AO='ABONLY' in extra;SH='ABSHORT' in extra
if not AO and 'EDID' not in extra:extra.append('EDID') # .900M (the owner, 2026-12-08: T900L's lost EDID may be that setup; VX2EDID in every QUICK and COMBO until his runs on the other boards settle it) # .882B (the owner, 2026-12-03: every item in about 6 hours): ABSHORT, each round VXTLP GRID AB (3 s a timed scene a device) and HarborBench's speed marks at 60 frames (HB_AB.INI); an item AB:<name>:GL is OpenGL alone (pitlane). ABONLY: a finished item (its VXAB.LOG) is skipped when the run is started again
# .880: ABEACH.BAT, the live A/Bs alone (each speed item by itself): the build check, then the A/Bs; results in T<build>AB
T='T'+B+('AB' if AO else '');L=[]
a=L.append
def step(name):a('echo %s>> %s\\STEPS.TXT'%(name,T))
def clean(globs):
 for g in globs:a('if exist %s del %s'%(g,g))
def keep(globs):
 for g in globs:a('if exist %s copy %s %s >nul'%(g,g,T));a('if exist %s del %s'%(g,g))
BMPS=['VXT?_?.BMP','VXT??_?.BMP','VXTL7*.BMP','VXTL1?A.BMP','VXTL1?B.BMP','VXTLC_?.BMP','VXTLF??.BMP','6M*.BMP','6P*.BMP','6N*.BMP','6Q*.BMP','6W*.BMP'] # .717: 6M's pictures
a('@echo off')
a('set VXQ=');a('if exist tools\\VXREG.EXE set VXQ=1');a('if "%VXQ%"=="1" cd tools') # .842 (the owner, 2026-11-29): QUICK.BAT sits next to CHROME9.INF and goes into tools itself
a(('rem Driver .%s: ABEACH.BAT, a live A/B of each speed item by itself, about %d minutes. If it is stopped, run it again: the items already finished are skipped.' if AO else 'rem Driver .%s: the targeted run (QUICK.BAT), about %d minutes. ALL.BAT in the tools folder is the full run.')%(B,(1 if AO else 10)+sum({'MANAGED':2,'TEXCHURN':2,'DXTRACE':1,'RTSAME':1,'6MPROF':2,'PSK':1,'GUARD':5,'KILL':3,'PSQ':1,'XPSPEC':1,'PB':1,'FPUT':2,'RINGW':5,'HWCAB':16,'WRAP':1,'CULLHW':1,'GRIDVP':5,'GRIDAB':10,'PURAB':8,'HB':25,'REUSE':1,'IPAB':22,'TWAB':22,'GLAB':40,'SMP':35,'FEAT':12,'PROJ':4,'RHW':6,'PROF':3,'PROFV':5,'CRACK3':8,'VS21':5,'N19':3,'GLPROF':1,'TEAR':1,'FILL':1,'TRIAB':12,'GDI':3,'DIBE':5,'FLIPF':1,'DDFIX':2,'HBALL':25,'DX7TEX':4,'ALTTAB':2,'BLKF':1,'TUNNEL':1,'SWAB':8,'GLMEM':4,'FPU':0,'VALOR':6,'REV':1,'PS':2,'TEX':3,'VS':3,'GL':5,'FXAB':22,'TFAB':22,'TRAB':22,'KB':1,'DX8':3,'VBAB':30,'VBQ':15,'NOMON':5,'SETAB':7,'GLCG':6,'FUSE':4,'VBOX1':1,'PSP':1,'POSAB':8,'PST':1,'CULLAB':16,'OVL':3,'OBJPROF':2,'CKLM':1,'LOWRES':4,'GDIAB':3,'CKFR':1,'EDID':1,'RALLY':1,'FLIPCHK':1}.get(x,3 if x.endswith(':OBJ') else 4 if x.endswith(':TLP') else ((3 if SH else 6) if x.startswith('AB:GL') or x.endswith(':GL') else (7 if x.endswith(':D3D') else 9) if SH and not x.endswith(':FULL') else 11) if x.startswith('AB:') else 0) for x in extra))) # .850: a live A-B-B-A about 36 minutes
a(('rem VXREG (the build), then: %s.'%', '.join(e.replace(':GL',' (OpenGL)') for e in extra if e not in('ABONLY','ABSHORT'))) if AO else 'rem Every build: VXREG (the build), VXTLP (the pictures), VXNOSYNC, CLXP3D. This build also: %s.'%(', '.join(extra) or 'nothing more'))
a('rem Install .%s (CHROME9.INF) and restart first. Send the folder tools\\%s.'%(B,T))
for f in ['VXREG.EXE','VXTLP.EXE','CLXP3D.EXE','VXNOSYNC.EXE','ALLON.REG']+(['VXREUSE.EXE'] if 'REUSE' in extra else [])+(['VXRHW.EXE','VXDX7.EXE','VXD3DMON.EXE'] if 'RHW' in extra else [])+(['VXD3DMON.EXE','HB\\HarborBench.exe','HB\\HB_HW.INI'] if 'VBAB' in extra or 'VBQ' in extra or 'NOMON' in extra or 'SETAB' in extra else [])+(['VXGL4.DLL','VXGL6.DLL','HB\\HB_GL.INI','HB\\HarborBench.exe'] if 'GLCG' in extra else [])+(['IP0.REG'] if 'IPAB' in extra else [])+(['FX0.REG','HB\\HarborBench.exe','HB\\HB_HW.INI'] if 'FXAB' in extra else [])+(['TF0.REG','HB\\HarborBench.exe','HB\\HB_HW.INI'] if 'TFAB' in extra else [])+(['TR0.REG','HB\\HarborBench.exe','HB\\HB_HW.INI'] if 'TRAB' in extra else [])+(['TW0.REG'] if 'TWAB' in extra else [])+(['GL0.REG','HB\\HarborBench.exe','HB\\HarborBench.ini'] if 'GLAB' in extra else [])+(['HB\\HarborBench.exe','HB\\HB_HW.INI'] if {'IPAB','TWAB'}&set(extra) else [])+(['VXD3DMON.EXE','HB\\HarborBench.exe','HB\\HB_HW.INI'] if 'PURAB' in extra or 'HB' in extra else [])+(['VXD3DMON.EXE','HB\\HarborBench.exe','HB\\HarborBench.ini'] if {'SMP','PROF','PROFV'}&set(extra) else [])+(['VXCLIP.EXE'] if 'FEAT' in extra else [])+(['VX2GDI.EXE'] if 'GDI' in extra else [])+(['VX2DIBE.EXE'] if 'DIBE' in extra else [])+(['VXFLIPF.EXE'] if 'FLIPF' in extra else [])+(['VXDDFIX.EXE'] if 'DDFIX' in extra else [])+(['VXDX7.EXE'] if 'DX7TEX' in extra else [])+(['VXALTTAB.EXE'] if 'ALTTAB' in extra else [])+(['TUNNEL.EXE','VXD3DMON.EXE'] if 'TUNNEL' in extra else [])+(['VXD3DMON.EXE','HB\\HarborBench.exe','HB\\HB_SW.INI'] if 'SWAB' in extra else [])+(['VXGLMEM.EXE'] if 'GLMEM' in extra else [])+(['HB\\HarborBench.exe','HB\\HarborBench.ini'] if 'HBALL' in extra else [])+(['VXGL.EXE'] if 'GL' in extra else [])+(['VXPSP.EXE'] if 'PSP' in extra else [])+(['TRI0.REG','HB\\HarborBench.exe','HB\\HB_HW.INI'] if 'TRIAB' in extra else [])+(['VXD3DMON.EXE'] if 'PROJ' in extra else [])+(['VXTEX.EXE'] if 'TEX' in extra else []):
 a('if not exist %s goto nofiles'%f)
for f in (['VXCKLM.EXE'] if 'CKLM' in extra else [])+(['VXLOWRES.EXE'] if 'LOWRES' in extra else [])+(['VXCKFR.EXE'] if 'CKFR' in extra else [])+(['VX2EDID.EXE'] if 'EDID' in extra else [])+(['VXRALLY.EXE'] if 'RALLY' in extra else [])+(['VXFLIPCHK.EXE'] if 'FLIPCHK' in extra else [])+(['VXOBJ.EXE'] if 'OBJPROF' in extra or any(e.endswith(':OBJ') for e in extra) else [])+(['VXD3DMON.EXE'] if '6MPROF' in extra or '6CPROF' in extra or 'OBJPROF' in extra else [])+(['VXGLCMP.EXE'] if 'GLCMP' in extra else [])+(['VXDX8.EXE'] if 'DX8' in extra or 'PS' in extra or 'PSGEN' in extra or 'VS' in extra or 'WRAP' in extra or 'DXTRACE' in extra or 'PSK' in extra or 'RTSAME' in extra or 'MANAGED' in extra or 'TEXCHURN' in extra or 'CULLHW' in extra or 'HWCAB' in extra else [])+(['VXKBENCH.EXE'] if 'KB' in extra else [])+(['HB\\HarborBench.exe','HB\\HB_TNC.INI'] if 'TNCULLAB' in extra else [])+(['VXDX8.EXE'] if 'GUARD' in extra else [])+(['VXPB.EXE'] if 'PB' in extra else [])+(['VXDDFIX.EXE'] if 'DDFIX' in extra else [])+(['VXVSYNC.EXE'] if 'VSYNC' in extra else [])+(['XPSPEC.EXE','VXPSQ.EXE'] if 'XPSPEC' in extra else [])+(['VXFPUT.EXE'] if 'FPUT' in extra else []):a('if not exist %s goto nofiles'%f) # .768; .873: VXPB, VXDDFIX, XPSPEC; .875: VXFPUT
for f in (['HB\\HarborBench.exe','HB\\HB_VAL.INI','HB\\HB_PIT.INI']+(['HB\\HB_AB.INI'] if SH else []) if any(e.startswith('AB:') for e in extra) else []):a('if not exist %s goto nofiles'%f) # .850: the live A/B's benchmark
a('if not exist %windir%\\SYSTEM\\D3D8.DLL goto nodx') # .715: a fresh Windows 98 (DirectX 6.1) skips every Direct3D 7/8 test and HarborBench scene
a('start /w VXREG.EXE');a('find "build: .%s" VXREG.LOG >nul'%re.sub(r'[^0-9]','',B));a('if errorlevel 1 goto wrongbuild') # .768: the jump is a statement again (since .737B it stood inside this comment: QUICK.BAT and ALL.BAT ran on whatever driver was installed) # .737B: a letter for a changed build (the owner, 2026-11-22); VXREG's number is plain
a('if not exist %s\\nul md %s'%(T,T));a(('echo run started>> %s\\STEPS.TXT'%T) if AO or SH else 'if exist %s\\STEPS.TXT del %s\\STEPS.TXT'%(T,T));a('regedit /s ALLON.REG')
a('copy VXREG.LOG %s\\REG.LOG >nul'%T)
clean(BMPS)
if 'FPU' in extra: # .818 (findings after VXCRACK on .816): VXFPU first, right after the restart: a new program's floating point, the processor's own or the emulator
 step('0f VXFPU');a('echo 0f. VXFPU: a new program\'s floating point (the processor\'s own or Windows\' emulator), a second.')
 a('if exist VXFPU.LOG del VXFPU.LOG');a('if exist VXFPU.EXE VXFPU.EXE BOOT');a('if exist VXFPU.LOG copy VXFPU.LOG %s\\VXFPU.LOG >nul'%T)
# E777: VXVBL every build (a locked vertex buffer must leave the 16-bit lock free: E775's board run found the HAL's own buffers held it)
if not AO:
 step('0 VXVBL');a('echo 0. VXVBL: a locked vertex buffer and the 16-bit lock, a few seconds.');a('if exist VXVBL.LOG del VXVBL.LOG');a('if exist VXVBL.EXE start /w VXVBL.EXE');a('if exist VXVBL.LOG copy VXVBL.LOG %s\\VXVBL.LOG >nul'%T);a('if exist VXVBL.LOG del VXVBL.LOG')
if not AO:
 step('1 VXTLP');a('echo 1. VXTLP: the picture checks, 2-3 minutes.');a('start /w VXTLP.EXE')
 a('copy VXTLP.LOG %s\\VXTLP.LOG >nul'%T);a('del VXTLP.LOG');keep(BMPS)
if 'OVL' in extra: # .880 (CRITIQUE_R12_878 R10-94 to R10-99, R10-127, R10-130): the video overlay, its mask now fixed on (961), through DirectDraw: VX2OVL v1.7 asks by eye; early, while the owner is at the machine
 step('1o VX2OVL');a('echo 1o. VX2OVL: the video overlay through DirectDraw: a colour bar picture over the desktop; answer each question by what you see (Esc stops), about 3 minutes.')
 a('if exist VX2OVL.TXT del VX2OVL.TXT');a('if exist VX2OVL.RES del VX2OVL.RES');a('if exist VX2OVL.EXE start /w VX2OVL.EXE')
 a('if exist VX2OVL.TXT copy VX2OVL.TXT %s\\VX2OVL.TXT >nul'%T);a('if exist VX2OVL.RES copy VX2OVL.RES %s\\VX2OVL.RES >nul'%T)
if 'GRIDVP' in extra:
 step('2 GRID VP');a('echo 2. VXTLP GRID VP: every GRID scene through a viewport at (40, 40) on both devices (the guard band across a clip edge that is not 0), about 5 minutes.')
 a('start /w VXTLP.EXE GRID VP');a('copy VXTLP.LOG %s\\GRIDVP.LOG >nul'%T);a('del VXTLP.LOG');clean(['VX?_??.CSV']);keep(['VXT?_?.BMP','VXT??_?.BMP','VXTLC_?.BMP'])
if 'GRIDAB' in extra:
 for k,reg in enumerate(['','']): # .739: two runs (the guard band is no longer a switch)
  step('3 GRID HW %d%s'%(k+1,' '+reg if reg else ''))
  if reg:a('regedit /s %s'%reg)
  a('start /w VXTLP.EXE GRID HW');a('copy VXTLP.LOG %s\\GRIDAB_%d.LOG >nul'%(T,k+1));a('del VXTLP.LOG')
  if reg:a('regedit /s ALLON.REG')
  clean(['VX?_??.CSV']+BMPS)
if 'REV' in extra: # .820: VXREV, the outside review of 818B (B1/B2 the VxD's replies under GDI load, B5 a windowed Direct3D 8 Present, B4 OpenGL from two threads)
 step('4r VXREV');a('echo 4r. VXREV v1.4: five windows in turn (5: wglShareLists and wglCopyContext, both forms), about two minutes; a stuck or faulting test ends VXREV with its threads and locks in VXREV.LOG.')
 a('if exist VXREV.LOG del VXREV.LOG');a('if exist VXREV.EXE start /w VXREV.EXE');a('if exist VXREV.LOG copy VXREV.LOG %s\\VXREV.LOG >nul'%T)
if 'VALOR' in extra and not any(e.startswith('AB:') for e in extra): # .850: a live A/B's rounds hold the speed marks already (its default rounds are the build's own); .819: HarborBench 2.0's heaviest scenes as the build's speed marks: harbor-dawn and city-bloom (Direct3D, hardware T&L,
 # up to 180,000 prelit triangles a frame from application memory) and pitlane (OpenGL client arrays), one launch
 step('4h HarborBench 2.0 harbor-dawn, city-bloom, pitlane');a('echo 4h. HarborBench 2.0: harbor-dawn, city-bloom (Direct3D) and pitlane (OpenGL), full screen, about 6 minutes.')
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_VAL.INI HB\\HarborBench.ini >nul')
 a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w HarborBench.exe /fullscreen /ram');a('cd ..')
 a('if exist HB\\results.txt copy HB\\results.txt %s\\HB_VAL.TXT >nul'%T);a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
# .850 (REVIEW_849A 29a): the GLSPD step (OpenGL's speed items off / on through VXPKT) deleted: the items are hard-coded on
# .850 (the owner, 2026-11-30: "I want ABs live", every build, A-B-B-A): AB:<name> runs one live switch (VXREG AB <name> 0 | 1, no
# restart) in the order 0, 1, 1, 0, each segment VXTLP (its timed cases, VX?_??.CSV) and HarborBench's speed marks (HB_VAL.INI);
# results in T<build>\AB_<name>\<k><value>\. The switch is put back to its default (VXREG AB <name> D) at the end.
for abn,x in enumerate([e for e in extra if e.startswith('AB:')]):
 nm=x[3:].split(':')[0];gl=nm.startswith('GL') or x.endswith(':GL');d3=x.endswith(':D3D');ob=x.endswith(':OBJ');tl=x.endswith(':TLP') # .900B: an item AB:<name>:TLP, each round VXTLP GRID AB alone (both devices: the software T&L cases where SPD888 gave +19% on T900A; HarborBench showed nothing there) # .900A: an item AB:<name>:OBJ, each round VXOBJ alone (SPEED_MW_899's load) # .887 (T884 on the VX855: the full group A/B took 10 minutes, not 44) .886 (T884's ABEACH on the VX855: a short item took 8-9 minutes, not the 17 written here before): a Direct3D-only item's short rounds leave pitlane (OpenGL) out (HB_ABD.INI) # .854: an OpenGL switch (the ICD's): HarborBench pitlane alone (HB_PIT.INI), no VXTLP (Direct3D only)
 sh=SH and not x.endswith(':FULL') # .883B (COMBO.BAT): an item AB:<name>:FULL keeps the long rounds beside short ones
 if AO or SH:a('if exist %s\\AB_%s\\VXAB.LOG goto abdone%d'%(T,nm,abn)) # .882B: a finished item is not run again (labels: 8 letters count)
 if tl:step('4a live A/B %s, A-B-B-A'%nm);a('echo 4a. Live A/B of %s: four rounds (0, 1, 1, 0), each VXTLP GRID AB (3 s a timed scene on each device, software and hardware T&L), about 4 minutes; VXREG ABREPORT gives the verdict.'%nm)
 elif ob:step('4a live A/B %s, A-B-B-A'%nm);a('echo 4a. Live A/B of %s: four rounds (0, 1, 1, 0), each VXOBJ (300 objects, 300 frames, full screen), about 3 minutes; VXREG ABREPORT gives the verdict, VXOBJ the pixels.'%nm)
 elif gl:step('4a live A/B %s, A-B-B-A'%nm);a('echo 4a. Live A/B of %s: four rounds (0, 1, 1, 0), each HarborBench pitlane (OpenGL), about %d minutes.'%(nm,3 if sh else 6))
 elif sh and d3:step('4a live A/B %s, A-B-B-A'%nm);a('echo 4a. Live A/B of %s: four rounds (0, 1, 1, 0), each VXTLP GRID AB (3 s a timed scene on each device) and HarborBench harbor-dawn, city-bloom at 60 frames, about 7 minutes; VXREG ABREPORT gives the verdict.'%nm)
 elif sh:step('4a live A/B %s, A-B-B-A'%nm);a('echo 4a. Live A/B of %s: four rounds (0, 1, 1, 0), each VXTLP GRID AB (3 s a timed scene on each device) and HarborBench harbor-dawn, city-bloom, pitlane at 60 frames, about 9 minutes; VXREG ABREPORT gives the verdict.'%nm)
 else:step('4a live A/B %s, A-B-B-A'%nm);a('echo 4a. Live A/B of %s: four rounds (0, 1, 1, 0), each VXTLP (60 frames a scene) and HarborBench harbor-dawn, city-bloom, pitlane, about 11 minutes; VXREG ABREPORT gives the verdict.'%nm)
 a('if not exist %s\\AB_%s\\nul md %s\\AB_%s'%(T,nm,T,nm));a('if exist VXAB.LOG del VXAB.LOG')
 if ob:a('if exist VXOBJ.REF del VXOBJ.REF') # .900A: round 1 (off) writes the probe pixels; rounds 2-4 are compared with them
 for k,v in enumerate([0,1,1,0]):
  d='%s\\AB_%s\\%d%d'%(T,nm,k+1,v)
  a('if not exist %s\\nul md %s'%(d,d));a('VXREG.EXE AB %s %d'%(nm,v));a('if errorlevel 1 echo VXREG AB %s %d failed>> %s\\STEPS.TXT'%(nm,v,T))
  if ob:
   clean(['VXO_??.CSV']);a('if exist VXOBJ.LOG del VXOBJ.LOG');a('start /w VXOBJ.EXE 300');a('if exist VXOBJ.LOG copy VXOBJ.LOG %s\\VXOBJ.LOG >nul'%d);a('copy VXO_??.CSV %s >nul'%d);clean(['VXO_??.CSV']);continue
  if tl:clean(['VX?_??.CSV']);a('start /w VXTLP.EXE GRID AB');a('if exist VXTLP.LOG copy VXTLP.LOG %s\\VXTLP.LOG >nul'%d);a('if exist VXTLP.LOG del VXTLP.LOG');a('copy VX?_??.CSV %s >nul'%d);clean(['VX?_??.CSV']);continue
  if not gl:clean(['VX?_??.CSV']);a('start /w VXTLP.EXE GRID AB' if sh else 'start /w VXTLP.EXE');a('if exist VXTLP.LOG copy VXTLP.LOG %s\\VXTLP.LOG >nul'%d);a('if exist VXTLP.LOG del VXTLP.LOG');a('copy VX?_??.CSV %s >nul'%d);clean(['VX?_??.CSV']) # .856: LOCKFAST's rounds lock a back-buffer pixel every 160 draws of 6e (VXTLP LOCK)
  a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\%s HB\\HarborBench.ini >nul'%('HB_PIT.INI' if gl else 'HB_ABD.INI' if sh and d3 else 'HB_AB.INI' if sh else 'HB_VAL.INI'))
  a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w HarborBench.exe /fullscreen /ram');a('cd ..')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\HB_VAL.TXT >nul'%d);a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
  a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
 a('VXREG.EXE AB %s D'%nm);a('VXREG.EXE ABREPORT %s\\AB_%s'%(T,nm));a('if exist VXAB.LOG copy VXAB.LOG %s\\AB_%s\\VXAB.LOG >nul'%(T,nm))
 if AO or SH:a(':abdone%d'%abn) # .871 (80d): the verdict by test: medians, spread, noise
if 'PURAB' in extra:
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_HW.INI HB\\HarborBench.ini >nul')
 for tag,reg in [('PUR','')]: # .739: no band-off run
  step('4 profile HarborBench pursuit %s'%(reg or ''))
  if reg:a('regedit /s %s'%reg)
  a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w ..\\VXD3DMON.EXE 120 RUN HarborBench.exe /fullscreen /ram /scene=pursuit');a('cd ..')
  if reg:a('regedit /s ALLON.REG')
  a('if exist HB\\VXD3DMON.TXT copy HB\\VXD3DMON.TXT %s\\PROF_%s.TXT >nul'%(T,tag));a('if exist HB\\VXD3DMON.TXT del HB\\VXD3DMON.TXT')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\HBP_%s.TXT >nul'%(T,tag));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
if 'FEAT' in extra: # .716: the two VX855-only features tried on this chip: the engine's own clipping (VXCLIP), the tear flip judged by
 # eye (VXNOSYNC TEAR ASK), the guard band switched on live for VXTLP's pictures and GRID through the viewport, then off again
 step('4f VXCLIP');a('echo 4f. VXCLIP: the engine clipping probe, about 15 seconds; the screen is not touched.')
 a('if exist VXCLIP.LOG del VXCLIP.LOG');a('start /w VXCLIP.EXE');a('if exist VXCLIP.LOG copy VXCLIP.LOG %s\\VXCLIP.LOG >nul'%T);a('if exist VXCLIP.LOG del VXCLIP.LOG')
 step('4g VXNOSYNC TEAR ASK');a('echo 4g. VXNOSYNC TEAR ASK: the tear flip, full screen: answer each question by what you saw (thin tear lines are fine;')
 a('echo     black flashes or a jumping or doubled red bar are not). About a minute.');a('pause')
 a('if exist VXNOSYNC.LOG del VXNOSYNC.LOG');a('start /w VXNOSYNC.EXE TEAR ASK');a('if exist VXNOSYNC.LOG copy VXNOSYNC.LOG %s\\TEAR.LOG >nul'%T);a('if exist VXNOSYNC.LOG del VXNOSYNC.LOG')
 step('4h guard band on: VXTLP, GRID VP');a('echo 4h. The guard band switched on for this chip: VXTLP pictures and GRID VP, about 8 minutes.')
 a('if exist VXGB.LOG del VXGB.LOG');a('start /w VXREG.EXE GBAND ON')
 a('start /w VXTLP.EXE');a('copy VXTLP.LOG %s\\GBVXTLP.LOG >nul'%T);a('del VXTLP.LOG')
 a('start /w VXTLP.EXE GRID VP');a('copy VXTLP.LOG %s\\GBGRIDVP.LOG >nul'%T);a('del VXTLP.LOG')
 a('start /w VXREG.EXE GBAND OFF');a('if exist VXGB.LOG copy VXGB.LOG %s\\VXGB.LOG >nul'%T);clean(['VX?_??.CSV'])
if 'PROJ' in extra: # .717: VXTLP PROJ; .718: 6M, 6P (deep floors, a floor across the near plane) and 6N (a Dragothic-like water scene), then
 # Dragothic recorded from 4 s into its own drawing (VXD3DMON RECAT=G4: counted from its first heavy second), the water's bad moment
 step('4p VXTLP PROJ');a('echo 4p. VXTLP PROJ: projected textures, deep floors and a water scene against their references (6W: its own), about two minutes.')
 a('start /w VXTLP.EXE PROJ');a('copy VXTLP.LOG %s\\PROJ.LOG >nul'%T);a('del VXTLP.LOG');keep(['6M*.BMP','6P*.BMP','6N*.BMP','6Q*.BMP','6W*.BMP'])
 step('4q Dragothic recorded');a('if exist C:\\VXD3D.REC del C:\\VXD3D.REC')
 a('echo 4q. VXD3DMON starts 3DMark 2001 SE. Run Game 2 Dragothic only (Low Detail is fine) and let it finish; do not touch this')
 a('echo     Watch the water: are the flashing blue and orange triangles gone?')
 a('echo     window. It records 40 frames from 4 seconds into Dragothic (the low water). Then close 3DMark.');a('pause')
 a('start /w VXD3DMON.EXE 150 REC=40 RECAT=G4 RUN C:\\Program Files\\MadOnion.com\\3DMark2001 SE\\3DMark2001SE.exe')
 a('if exist VXD3DMON.TXT copy VXD3DMON.TXT %s\\DRAG.TXT >nul'%T);a('if exist C:\\VXD3D.REC copy C:\\VXD3D.REC %s\\DRAG.REC >nul'%T)
if 'RHW' in extra: # .722: rhw NaN / infinity drawn as rhw 0 is, and FOGFLAT: VXDX7 --enum (the caps, with Hellbender's device test),
 # VXRHW (NaN and +infinity against rhw 1, table fog and mixed still left out), then Hellbender under VXD3DMON
 step('4r VXDX7 --enum');a('echo 4r. VXDX7 --enum: the devices and their caps, a few seconds.')
 a('if exist VXDX7.TXT del VXDX7.TXT');a('start /w VXDX7.EXE --enum');a('if exist VXDX7.TXT copy VXDX7.TXT %s\\ENUM.TXT >nul'%T)
 step('4t VXRHW');a('echo 4t. VXRHW: rhw 0, NaN and infinite primitives against rhw 1, under a minute (a small window).')
 a('if exist VXRHW.LOG del VXRHW.LOG');a('start /w VXRHW.EXE');a('if exist VXRHW.LOG copy VXRHW.LOG %s\\RHW.LOG >nul'%T);keep(['VXRHW_?.BMP'])
 step('4u Hellbender');a('echo 4u. VXD3DMON starts Hellbender (C:\\HELLBEND). Play about a minute in hardware mode: is there a fog box, is the fog')
 a('echo     there, is anything missing? Then quit the game.');a('pause')
 a('if exist C:\\HELLBEND\\HELLBEND.EXE start /w VXD3DMON.EXE 300 RUN C:\\HELLBEND\\HELLBEND.EXE')
 a('if exist VXD3DMON.TXT copy VXD3DMON.TXT %s\\HELL.TXT >nul'%T)
if 'PROFV' in extra: # .821: VXD3DMON's sampler over HarborBench 2.0's speed marks (harbor-dawn, city-bloom, pitlane: HB_VAL.INI), for ranking the
 # next speed work (.820 on the VX855: city-bloom 619 ms a frame, the submission 618 of them)
 step('4w profile: VXD3DMON 400 SAMPLE, HarborBench 2.0 speed marks');a('echo 4w. VXD3DMON profiles HarborBench 2.0 harbor-dawn, city-bloom and pitlane, about 5 minutes. Do not touch the machine.')
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_VAL.INI HB\\HarborBench.ini >nul')
 a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w ..\\VXD3DMON.EXE 400 SAMPLE RUN HarborBench.exe /fullscreen /ram');a('cd ..')
 a('if exist HB\\VXD3DMON.TXT copy HB\\VXD3DMON.TXT %s\\PROFV.TXT >nul'%T);a('if exist HB\\VXD3DMON.TXT del HB\\VXD3DMON.TXT')
 a('if exist HB\\results.txt copy HB\\results.txt %s\\PROFVHB.TXT >nul'%T);a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
if 'RINGW' in extra: # .838: VXD3DMON without SAMPLE (its VxD lines, the ring-room waits' share among them) over HarborBench's speed marks
 step('4m VXD3DMON over HarborBench (ring-room waits)');a('echo 4m. VXD3DMON watches HarborBench 2.0 harbor-dawn, city-bloom and pitlane (no sampler: the ring-room line), about 5 minutes. Do not touch the machine.')
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_VAL.INI HB\\HarborBench.ini >nul')
 a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w ..\\VXD3DMON.EXE 400 RUN HarborBench.exe /fullscreen /ram');a('cd ..')
 a('if exist HB\\VXD3DMON.TXT copy HB\\VXD3DMON.TXT %s\\RINGW.TXT >nul'%T);a('if exist HB\\VXD3DMON.TXT del HB\\VXD3DMON.TXT')
 a('if exist HB\\results.txt copy HB\\results.txt %s\\RINGWHB.TXT >nul'%T);a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
if 'HWCAB' in extra: # .838: the engine's back-face cull on a real load: HarborBench's speed marks with the switch off, on, off, on (VXDX8 CULLHW OFF / ON;
 # each HarborBench run is a new process, so it reads the switch when its device is made); on at the end (the default)
 a('echo 4c. The engine back-face cull on HarborBench 2.0: four runs of the speed marks, the cull off, on, off, on, about 16 minutes. Do not touch the machine.')
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_VAL.INI HB\\HarborBench.ini >nul')
 for k,v in enumerate(('OFF','ON','OFF','ON')):
  step('4c HarborBench, engine cull %s (%d)'%(v,k+1));a('start /w VXDX8.EXE CULLHW %s'%v)
  a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w HarborBench.exe /fullscreen /ram');a('cd ..')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\HWC_%s%d.TXT >nul'%(T,v,k+1));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('start /w VXDX8.EXE CULLHW ON');a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
if 'PROF' in extra: # .724: one profile of the current build for ranking the next speed work: VXD3DMON's sampler over HarborBench's
 # whole run (its Direct3D and OpenGL scenes, the driver's T&L and the runtime's), about 12 minutes
 step('4v profile: VXD3DMON 600 SAMPLE, HarborBench speed marks');a('echo 4v. VXD3DMON profiles HarborBench\'s speed marks (harbor-dawn, city-bloom, pitlane), about 3 minutes. Do not touch the machine.')
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_VAL.INI HB\\HarborBench.ini >nul') # .842: the speed marks QUICK measures, not every scene
 a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w ..\\VXD3DMON.EXE 600 SAMPLE RUN HarborBench.exe /fullscreen /ram');a('cd ..');a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
 a('if exist HB\\VXD3DMON.TXT copy HB\\VXD3DMON.TXT %s\\PROF.TXT >nul'%T);a('if exist HB\\VXD3DMON.TXT del HB\\VXD3DMON.TXT')
 a('if exist HB\\results.txt copy HB\\results.txt %s\\PROFHB.TXT >nul'%T);a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
if 'SMP' in extra: # .714: the sampler under load, three times (the VX800 freeze: VXD3DMON SAMPLE with HarborBench's full run); STEPS.TXT
 # names the run that was going when a machine stops
 for k in (1,2,3):
  step('4s sampler run %d: VXD3DMON 600 SAMPLE, HarborBench (all scenes)'%k)
  a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w ..\\VXD3DMON.EXE 600 SAMPLE RUN HarborBench.exe /fullscreen /ram');a('cd ..')
  a('if exist HB\\VXD3DMON.TXT copy HB\\VXD3DMON.TXT %s\\SMP_%d.TXT >nul'%(T,k));a('if exist HB\\VXD3DMON.TXT del HB\\VXD3DMON.TXT')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\HBS_%d.TXT >nul'%(T,k));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
if 'TEAR' in extra: # .727: the tear flip judged by eye on this chip (on every chip from .725)
 step('4g VXNOSYNC TEAR ASK');a('echo 4g. VXNOSYNC TEAR ASK: the tear flip, full screen: answer each question by what you saw (thin tear lines are fine;')
 a('echo     black flashes or a jumping or doubled red bar are not). About a minute.');a('pause')
 a('if exist VXNOSYNC.LOG del VXNOSYNC.LOG');a('start /w VXNOSYNC.EXE TEAR ASK');a('if exist VXNOSYNC.LOG copy VXNOSYNC.LOG %s\\TEAR.LOG >nul'%T);a('if exist VXNOSYNC.LOG del VXNOSYNC.LOG')
if 'FILL' in extra: # .727: VXTLP FILL, the texture fill rate with one and two units (the VX800's multitexture question)
 step('4i VXTLP FILL');a('echo 4i. VXTLP FILL: the texture fill rate with one and two units, about a minute (a small window).')
 a('start /w VXTLP.EXE FILL');a('copy VXTLP.LOG %s\\FILL.LOG >nul'%T);a('del VXTLP.LOG')
if 'TRIAB' in extra: # .727: the triangle-loop kernel (ACCEL_D3D_TNTRI) on, off, on, off in this one session: GRID 6E and 6K (the driver's
 # T&L, 20 s each) and HarborBench pursuit
 for k,reg in enumerate(['','TRI0.REG','','TRI0.REG']):
  for sc in ('6E','6K'):
   step('4c GRID %s HW TRIAB %d%s'%(sc,k+1,' '+reg if reg else ''))
   if reg:a('regedit /s %s'%reg)
   a('start /w VXTLP.EXE GRID %s HW'%sc);a('copy VXTLP.LOG %s\\TRI%s_%d.LOG >nul'%(T,sc,k+1));a('del VXTLP.LOG')
   if reg:a('regedit /s ALLON.REG')
   clean(['VX?_??.CSV']+BMPS)
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_HW.INI HB\\HarborBench.ini >nul')
 for k,reg in enumerate(['','TRI0.REG','','TRI0.REG']):
  step('4d HarborBench pursuit TRIAB %d%s'%(k+1,' '+reg if reg else ''))
  if reg:a('regedit /s %s'%reg)
  a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w HarborBench.exe /fullscreen /ram /scene=pursuit');a('cd ..')
  if reg:a('regedit /s ALLON.REG')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\TRIPUR_%d.TXT >nul'%(T,k+1));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
if 'GDI' in extra: # .728: the GDI paths the review touched (BitBlt / StretchBlt entry, the host blit's range check, the palette):
 # VX2GDI draws every case with the new paths off and on at 640x480x16 and x32 and compares the screens
 step('4j VX2GDI');a('echo 4j. VX2GDI: GDI drawing from system memory, both ways, compared pixel for pixel; the desktop changes mode a few times. About 3 minutes.')
 a('if exist VX2GDI.TXT del VX2GDI.TXT');a('start /w VX2GDI.EXE');a('if exist VX2GDI.TXT copy VX2GDI.TXT %s\\VX2GDI.TXT >nul'%T);a('if exist VX2GDI.RES copy VX2GDI.RES %s\\VX2GDI.RES >nul'%T)
if 'GLMEM' in extra: # .815 (hand-over, OpenGL texture management): VXGLMEM, textures adding up to 2.5 times the free video memory: none drawn in
 # software, every cell its colour, the least recently used copies evicted (C:\\VXGL.LOG's counters)
 step('4g VXGLMEM');a('echo 4g. VXGLMEM v1.3: how far into video memory OpenGL textures draw right (all of it, now up to 512 MB), then more textures than video memory (RGBA, then DXT1 with mip levels); a small window, a few minutes. Do not touch the machine.')
 a('if exist VXGLMEM.LOG del VXGLMEM.LOG');a('start /w VXGLMEM.EXE');a('if exist VXGLMEM.LOG copy VXGLMEM.LOG %s\\VXGLMEM.LOG >nul'%T);a('if exist C:\\VXGL.LOG copy C:\\VXGL.LOG %s\\VXGLMEM_ICD.LOG >nul'%T)
if 'SWAB' in extra: # .813: HarborBench pursuit with software vertex processing, the DirectX 8 interface OFF, ON, OFF, ON in this one session under
 # VXD3DMON (.812's ALL: software vertex processing 4-10% slower than .793 while hardware T&L was 5-8% faster): is the loss the interface's?
 a('echo 4w. HarborBench pursuit with software vertex processing, the DirectX 8 interface off, on, off, on (VXREG DX8; the screen changes')
 a('echo     mode and back each time), about 8 minutes. Do not touch the machine.')
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_SW.INI HB\\HarborBench.ini >nul')
 for k,v in enumerate(['OFF','ON','OFF','ON']):
  step('4w HarborBench pursuit software VP, DX8 %s (%d)'%(v,k+1));a('start /w VXREG.EXE DX8 %s'%v)
  a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w ..\\VXD3DMON.EXE 120 RUN HarborBench.exe /fullscreen /ram /scene=pursuit');a('cd ..')
  a('if exist HB\\VXD3DMON.TXT copy HB\\VXD3DMON.TXT %s\\SWAB_%d.TXT >nul'%(T,k+1));a('if exist HB\\VXD3DMON.TXT del HB\\VXD3DMON.TXT')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\SWHB_%d.TXT >nul'%(T,k+1));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul');a('start /w VXREG.EXE DX8 ON') # left ON, its setting at boot
if 'TUNNEL' in extra: # .813: the DirectX 5 SDK's Tunnel (DirectX 3 execute buffers) under VXD3DMON, 45 s, closed by the monitor: the hardware device
 # must still be offered and draw with RenderState, RenderPrimitive and GetState gone (.812: 75% of its triangles as INDEXEDTRIANGLELIST 3)
 step('4u Tunnel');a('echo 4u. Tunnel (the DirectX 5 SDK sample) under VXD3DMON, 45 seconds; it closes by itself.')
 a('if exist VXD3DMON.TXT del VXD3DMON.TXT');a('start /w VXD3DMON.EXE 45 RUN TUNNEL.EXE');a('if exist VXD3DMON.TXT copy VXD3DMON.TXT %s\\TUNNEL.TXT >nul'%T)
if 'ALTTAB' in extra: # .811 (hand-over T1): a Direct3D 7 program through a mode change and Alt+Tab, drawing again with the same device
 step('4a VXALTTAB');a('echo 4a. VXALTTAB: full screen, the screen changes mode and the program presses Alt+Tab itself (out to this window and')
 a('echo     back), in the desktop\'s own mode and at 640x480 in the other depth: leave the keyboard alone for about two minutes.')
 a('if exist VXALTTAB.LOG del VXALTTAB.LOG');a('start /w VXALTTAB.EXE');a('if exist VXALTTAB.LOG copy VXALTTAB.LOG %s\\ALTTAB.LOG >nul'%T)
if 'BLKF' in extra: # .853 (REVIEW_852A 42b): state blocks' filters in a Direct3D 7 context first taken for a DirectX 8 one
 step('4o VXBLKF');a('echo 4o. VXBLKF: full screen for a few seconds, 12 state blocks applied and read back.')
 a('if exist VXBLKF.LOG del VXBLKF.LOG');a('start /w VXBLKF.EXE');a('if exist VXBLKF.LOG copy VXBLKF.LOG %s\\BLKF.LOG >nul'%T)
if 'DX7TEX' in extra: # .810: VXDX7's texture tests (colour key with CURRENT in each argument place, bump, projected, ...), without the hang test
 step('4t VXDX7 --nohang');a('echo 4t. VXDX7: the Direct3D 7 texture tests, full screen, a few minutes.')
 a('if exist VXDX7.TXT del VXDX7.TXT');a('start /w VXDX7.EXE --nohang');a('if exist VXDX7.TXT copy VXDX7.TXT %s\\DX7TEX.TXT >nul'%T);a('if exist VXDX7.TXT del VXDX7.TXT')
if 'HBALL' in extra: # .809: HarborBench, every scene, one launch each (Direct3D 8 with software and hardware vertex processing, OpenGL), as ALL.BAT's step 4
 a('echo 4h. HarborBench, every scene, one launch a scene (about 25 minutes). Do not touch the machine.')
 for sc in ['downtown','drive','pedestrians','rain','pursuit','industrial','arena','draw100','draw500','draw1000','draw2000','lights1','lights2','lights4','lights8','specular','spotlights','particles500','particles2000','particles8000','stages3']:
  step('4h HarborBench %s'%sc);a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
  a('cd HB');a('start /w HarborBench.exe /fullscreen /ram /scene=%s'%sc);a('cd ..')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\HB_%s.TXT >nul'%(T,sc));a('if exist HB\\results.txt del HB\\results.txt')
if 'FLIPF' in extra: # .809: DirectDraw's flip flags on the driver (a NOVSYNC flip met while the flip before is pending is no longer refused)
 step('4p VXFLIPF');a('echo 4p. VXFLIPF v1.3: DirectDraw flips with WAIT, DONOTWAIT, NOVSYNC and INTERVAL2, a flip with no usable blank, a reset with the 2D engine lost; full screen, about fifteen seconds.')
 a('if exist VXFLIPF.LOG del VXFLIPF.LOG');a('start /w VXFLIPF.EXE');a('if exist VXFLIPF.LOG copy VXFLIPF.LOG %s\\VXFLIPF.LOG >nul'%T)
if 'VSYNC' in extra: # .883 (CRITIQUE_882_RESULTS A1-A5): the ICD's swap interval and adaptive vsync
 step('4v VXVSYNC');a('echo 4v. VXVSYNC v1.0: OpenGL swap intervals 0, 1 and -1 (adaptive) at 40, 55 and 75 frames a second of work, a small window, about 3 minutes. Keep it uncovered.')
 a('if exist VXVSYNC.TXT del VXVSYNC.TXT');a('start /w VXVSYNC.EXE');a('if exist VXVSYNC.TXT copy VXVSYNC.TXT %s\\VXVSYNC.TXT >nul'%T)
if 'REG885' in extra: # .885 (CRITIQUE_884 R10-198, R10-208, R10-214, R10-215, R10-206): VXREG's one-shots, each a few seconds
 step('4r VXREG GDITEST IDLE / COPY, 2DREGS, 2DREQ');a('echo 4r. VXREG: the 2D proof\'s first wait and its copy made to time out once each (the engine reset, GDI drawing right after), the saved 2D registers, two refused 2D requests; a few seconds.')
 a('if exist VXGDI.LOG del VXGDI.LOG');a('start /w VXREG.EXE GDITEST IDLE');a('start /w VXREG.EXE GDITEST COPY');a('start /w VXREG.EXE GDITEST')
 a('if exist VXGDI.LOG copy VXGDI.LOG %s\\GDITEST.LOG >nul'%T)
 a('if exist VX2DREGS.LOG del VX2DREGS.LOG');a('start /w VXREG.EXE 2DREGS');a('if exist VX2DREGS.LOG copy VX2DREGS.LOG %s\\VX2DREGS.LOG >nul'%T)
 a('if exist VX2DREQ.LOG del VX2DREQ.LOG');a('start /w VXREG.EXE 2DREQ');a('if exist VX2DREQ.LOG copy VX2DREQ.LOG %s\\VX2DREQ.LOG >nul'%T)
if 'DDPAL' in extra: # .885 (CRITIQUE_884 U103): palette slots after crashed 8-bit games
 step('4z VXDDPAL');a('echo 4z. VXDDPAL v1.1: ten 8-bit full-screen programs, nine of them ending without releasing their palette; the screen changes mode ten times, about a minute.')
 a('if exist VXDDPAL.LOG del VXDDPAL.LOG');a('start /w VXDDPAL.EXE');a('if exist VXDDPAL.LOG copy VXDDPAL.LOG %s\\VXDDPAL.LOG >nul'%T)
if 'RTFMT' in extra: # .888 (R10-294): DirectX 8 render-target textures in each colour format under 16- and 32-bit desktops
 step('4zb VXRTFMT');a('echo 4zb. VXRTFMT v1.0: render-target textures in A8R8G8B8, X8R8G8B8 and R5G6B5; the desktop goes to 640x480 at 16 then 32 bits and back, under a minute.')
 a('if exist VXRTFMT.LOG del VXRTFMT.LOG');a('start /w VXRTFMT.EXE');a('if exist VXRTFMT.LOG copy VXRTFMT.LOG %s\\VXRTFMT.LOG >nul'%T)
if 'VSOFF' in extra: # .888 (R10-295): the VSYNCOFF setting through the VxD's override (the registry not changed)
 step('4zc VXVSOFF');a('echo 4zc. VXVSOFF v1.0: VSYNCOFF off then on: full-screen flips at 640x480x16 and an OpenGL window, under a minute.')
 a('if exist VXVSOFF.LOG del VXVSOFF.LOG');a('start /w VXVSOFF.EXE');a('if exist VXVSOFF.LOG copy VXVSOFF.LOG %s\\VXVSOFF.LOG >nul'%T)
if 'TNLOFF' in extra: # .888 (R10-299): DirectX 8 with the driver's T&L forced off through the VxD (BC 4E20002), then as the board has it
 step('4zd VXTNLOFF');a('echo 4zd. VXTNLOFF v1.0: the DirectX 8 interface and pixel shaders with the T&L off, then on; the desktop goes to 640x480 at 32 then 16 bits twice and back, about a minute.')
 a('if exist VXTNLOFF.LOG del VXTNLOFF.LOG');a('start /w VXTNLOFF.EXE');a('if exist VXTNLOFF.LOG copy VXTNLOFF.LOG %s\\VXTNLOFF.LOG >nul'%T)
if 'GLFB' in extra: # .888 (R10-300): a lit display list in GL_FEEDBACK gives the lit colours
 step('4ze VXGLFB');a('echo 4ze. VXGLFB v1.0: a lit display list drawn, then read back in OpenGL feedback mode three times, a few seconds.')
 a('if exist VXGLFB.LOG del VXGLFB.LOG');a('start /w VXGLFB.EXE');a('if exist VXGLFB.LOG copy VXGLFB.LOG %s\\VXGLFB.LOG >nul'%T)
if 'FPST' in extra: # .889 (S142); .893: S142 deleted, VXFPST v1.1 runs once: the program's x87 state across calls into the driver
 step('4zg VXFPST');a('echo 4zg. VXFPST v1.1: a small Direct3D 8 window, 48 x87 states across EndScene and Present, under a minute.')
 a('if exist VXFPST.LOG del VXFPST.LOG');a('start /w VXFPST.EXE');a('if exist VXFPST.LOG copy VXFPST.LOG %s\\VXFPST.LOG >nul'%T)
if 'DEPTH' in extra: # .891 (CRITIQUE_890B R10-322): colour-depth changes on the fly, a loud line if any is refused
 step('4zi VXDEPTH');a('echo 4zi. VXDEPTH v1.4 (R10-441 a refused second set; R10-442 gamma only above 8 bits): the desktop at 32, 16, 8 and 24 bits, then 640x480 at each, by ChangeDisplaySettings; the screen changes for about 20 seconds.')
 a('if exist VXDEPTH.LOG del VXDEPTH.LOG');a('if exist VXDEPTH.BAD del VXDEPTH.BAD');a('start /w VXDEPTH.EXE')
 a('if exist VXDEPTH.BAD echo ****** VXDEPTH: A COLOUR-DEPTH CHANGE WAS REFUSED - THIS BUILD IS BROKEN ******')
 a('if exist VXDEPTH.BAD copy VXDEPTH.BAD %s\\VXDEPTH.BAD >nul'%T)
 a('if exist VXDEPTH.LOG copy VXDEPTH.LOG %s\\VXDEPTH.LOG >nul'%T)
if 'INJ' in extra: # .890 (R10-313): the VxD's one-shot test injections fire only for the process that armed them
 step('4zh VXINJ');a('echo 4zh. VXINJ v1.0: two test one-shots armed here, a second program must not trip them, this one must; a few seconds, no screen change.')
 a('if exist VXINJ.LOG del VXINJ.LOG');a('start /w VXINJ.EXE');a('if exist VXINJ.LOG copy VXINJ.LOG %s\\VXINJ.LOG >nul'%T)
if 'PAL8' in extra: # .899: v1.7, S156 fixed on (its off runs and H gone). .896: v1.6, S128 fixed on (its F0, F1 and G gone). .888 (S128): VXPAL8 v1.3, the 8-bit palette pictures with S128 off and on, then its own A-B-B-A timing (the HarborBench rounds do not change palettes); .894 (S156): v1.4, the DAC read back with S156 off and on, and S156's own A-B-B-A
 step('4zf VXPAL8');a('echo 4zf. VXPAL8 v1.7: 8-bit full-screen palette pictures (a pixel right when its entry holds the colour), then the DAC checked against the system palette, about a minute.')
 a('if exist VXPAL8.TXT del VXPAL8.TXT');a('if exist VXPAL8.RES del VXPAL8.RES');a('start /w VXPAL8.EXE');a('if exist VXPAL8.TXT copy VXPAL8.TXT %s\\VXPAL8.TXT >nul'%T);a('if exist VXPAL8.RES copy VXPAL8.RES %s\\VXPAL8.RES >nul'%T)
# .899: SDIB gone (S146 fixed on: VXSDIB deleted)
if 'GDIAB' in extra: # .900 (CRITIQUE_R17A_897): VXGDIAB v1.0, the GDI speed items S160 - S165 off and on at 32, 16 and 8 bits: pictures, then A-B-B-A
 step('4zj VXGDIAB');a('echo 4zj. VXGDIAB v1.3: the hard-coded GDI paths (S225, S226) at 32, 16 and 8 bits (the screen changes depth): each picture compared with plain DIBENG (BMPs of any that differ), about two minutes.') # .900L: no timing (the switches are gone)
 a('if exist VXGDIAB.LOG del VXGDIAB.LOG');a('start /w VXGDIAB.EXE');a('if exist VXGDIAB.LOG copy VXGDIAB.LOG %s\\VXGDIAB.LOG >nul'%T)
if 'XPNEW' in extra: # .894 (XPSPEC v1.8, the owner's): the new cases alone (XPSPEC nocapture new), under VXHANG
 step('12y XPSPEC new');a('echo 12y. XPSPEC v1.8 nocapture new: the new pixel-shader cases on our driver, a minute or two. VXHANG watches beside it.')
 a('if exist XPSPEC.TXT del XPSPEC.TXT');a('if exist VXHANG.TXT del VXHANG.TXT');a('start /min VXHANG.EXE 120');a('if exist XPSPEC.EXE start /w XPSPEC.EXE nocapture new');a('if exist XPSPEC.TXT copy XPSPEC.TXT %s\\XPNEW.TXT >nul'%T)
 a('if exist VXHANG.TXT copy VXHANG.TXT %s\\VXHANG_XPNEW.TXT >nul'%T)
if 'DDFIX' in extra: # .851 (REVIEW_850B 38a-38j): DirectDraw's fixes in a window at the desktop's mode
 step('4x VXDDFIX');a('echo 4x. VXDDFIX v1.6: a single colour key with High 0 (new), DONOTWAIT fills, primary Locks from two threads, staged blits, DXT and mip-level Locks, three copies at once, the FOURCC list, exclusive mode refused once, a lock under a temporary handle, DONOTWAIT and NOTEARING Blts; windows, about a minute.')
 a('echo     Afterwards check that the mouse pointer still moves and shows.')
 a('if exist VXDDFIX.LOG del VXDDFIX.LOG');a('start /w VXDDFIX.EXE');a('if exist VXDDFIX.LOG copy VXDDFIX.LOG %s\\VXDDFIX.LOG >nul'%T)
if 'DIBE' in extra: # .806B: the rewritten GDI layer (dibcall.c) against Microsoft's DIB engine at 8, 16 and 32 bpp (VX2DIBE switches the desktop itself)
 step('4n VX2DIBE');a('echo 4n. VX2DIBE: GDI drawing with the driver\'s paths on and off, compared pixel for pixel at 8, 16 and 32 bits; the desktop changes mode. A few minutes.')
 a('if exist VX2DIBE.TXT del VX2DIBE.TXT');a('if exist VX2DIBE.RES del VX2DIBE.RES');a('start /w VX2DIBE.EXE');a('if exist VX2DIBE.TXT copy VX2DIBE.TXT %s\\VX2DIBE.TXT >nul'%T);a('if exist VX2DIBE.RES copy VX2DIBE.RES %s\\VX2DIBE.RES >nul'%T)
if 'GL' in extra: # .728: the OpenGL ICD's scenes (the depth renderbuffer now 16 bits a pixel, the clear's ATI shader enable, w = 0)
 step('4k VXGL 1');a('echo 4k. VXGL: the OpenGL scenes against the ICD without the engine, a few minutes (a small window).')
 a('if exist VXGL.TXT del VXGL.TXT');a('start /w VXGL.EXE 1');a('if exist VXGL.TXT copy VXGL.TXT %s\\VXGL.TXT >nul'%T);keep(['VXGL_??_*.BMP'])
# .816: VXFUSE gone with ACCEL_OPENGL_FUSE (the fused stage always on: nothing to compare it with on the board; gl/host/vxgl_fusetool.c checks it on the host)
if 'REUSE' in extra: # .707
 step('4b VXREUSE');a('echo 4b. VXREUSE: 24 copies of a small Direct3D program one after another, each keeping a file of its own open, under a minute.')
 a('if exist VXREUSE.LOG del VXREUSE.LOG');a('start /w VXREUSE.EXE');a('if exist VXREUSE.LOG copy VXREUSE.LOG %s\\REUSE.LOG >nul'%T);a('if exist VXREUSE.LOG del VXREUSE.LOG')
def ab(tag,reg0,what): # .709 IPAB, .710 TWAB: GRID's driver T&L and pursuit four times each, the switch on, off, on, off, in this one session
 for k,reg in enumerate(['',reg0,'',reg0]):
  step('4c GRID HW %s %d%s'%(tag,k+1,' '+reg if reg else ''))
  if reg:a('regedit /s %s'%reg)
  a('start /w VXTLP.EXE GRID HW');a('copy VXTLP.LOG %s\\%s_%d.LOG >nul'%(T,tag,k+1));a('del VXTLP.LOG')
  if reg:a('regedit /s ALLON.REG')
  clean(['VX?_??.CSV']+BMPS)
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_HW.INI HB\\HarborBench.ini >nul')
 for k,reg in enumerate(['',reg0,'',reg0]):
  step('4d HarborBench pursuit %s %d%s'%(tag,k+1,' '+reg if reg else ''))
  if reg:a('regedit /s %s'%reg)
  a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w HarborBench.exe /fullscreen /ram /scene=pursuit');a('cd ..')
  if reg:a('regedit /s ALLON.REG')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\%sPUR_%d.TXT >nul'%(T,tag,k+1));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
def glab(): # .712: OpenGL's same-state marks (ACCEL_OPENGL_SAMETAG) on, off, on, off in this one session; HarborBench's own INI runs each
 # scene in OpenGL and in Direct3D (software and hardware T&L): the Direct3D runs, untouched by the switch, show the session's drift
 for sc in ('arena','industrial','rain','pursuit'):
  for k,reg in enumerate(['','GL0.REG','','GL0.REG']):
   step('4e HarborBench %s GLAB %d%s'%(sc,k+1,' '+reg if reg else ''))
   if reg:a('regedit /s %s'%reg)
   a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w HarborBench.exe /fullscreen /ram /scene=%s'%sc);a('cd ..')
   if reg:a('regedit /s ALLON.REG')
   a('if exist HB\\results.txt copy HB\\results.txt %s\\GLAB_%s_%d.TXT >nul'%(T,sc,k+1));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
if 'GLAB' in extra:glab()
if 'IPAB' in extra:ab('IPAB','IP0.REG','the batch in its queue slot')
if 'TWAB' in extra:ab('TWAB','TW0.REG','the T&L code passes four places a word')
if 'FXAB' in extra:ab('FXAB','FX0.REG','an indexed packet copied and checked in one pass') # .732: ACCEL_D3D_IXFUSE
if 'TFAB' in extra:ab('TFAB','TF0.REG','depth vertex fog on the engine\'s fog unit') # .733: ACCEL_D3D_TFOG
if 'TRAB' in extra:ab('TRAB','TR0.REG','the set-up without the words the program set-up writes again') # .733: ACCEL_D3D_TRIM
if not AO:
 step('5 VXNOSYNC');a('echo 5. VXNOSYNC: full screen, about a minute; the screen must stay white in passes 1-5.')
 a('if exist VXNOSYNC.LOG del VXNOSYNC.LOG');a('start /w VXNOSYNC.EXE');a('if exist VXNOSYNC.LOG copy VXNOSYNC.LOG %s\\VXNOSY.LOG >nul'%T);a('if exist VXNOSYNC.LOG del VXNOSYNC.LOG')
 step('5 CLXP3D');a('echo    CLXP3D: the cases from T153, under a minute.')
 a('if exist CLXP3D1??.BIN del CLXP3D1??.BIN');a('start /w CLXP3D.EXE from 153 nocapture');a('copy CLXP3D.TXT %s\\CLXP.TXT >nul'%T);a('del CLXP3D.TXT')
 keep(['CLXP3D1??.BIN'])
if 'KB' in extra: # .744: the T&L kernels timed on this processor (VXKBENCH), a few seconds; the screen is not touched
 step('5k VXKBENCH');a('echo 5k. VXKBENCH: the T&L kernels timed on this processor, a few seconds.')
 a('if exist VXKBENCH.LOG del VXKBENCH.LOG');a('start /w VXKBENCH.EXE');a('if exist VXKBENCH.LOG copy VXKBENCH.LOG %s\\VXKBENCH.LOG >nul'%T);a('if exist VXKBENCH.LOG del VXKBENCH.LOG')
if 'PSP' in extra: # .734: the pixel program reading a coordinate set (bank 3), raw on the lab target: last, as a probe may hang the engine (the VX900 skips it)
 step('6 VXPSP');a('echo 6. VXPSP: the pixel program probe, about 10 seconds; the screen is not touched. Last: a probe may need a restart.')
 a('if exist VXPSP.LOG del VXPSP.LOG');a('start /w VXPSP.EXE');a('if exist VXPSP.LOG copy VXPSP.LOG %s\\VXPSP.LOG >nul'%T);a('if exist VXPSP.LOG del VXPSP.LOG')
if 'PST' in extra: # .746: VXPSP T, the per-pixel cost of an ALU instruction (the VX900 skips it)
 step('6t VXPSP T');a('echo 6t. VXPSP T: the cost of a pixel program instruction, about 10 seconds; the screen is not touched.')
 a('if exist VXPSP.LOG del VXPSP.LOG');a('start /w VXPSP.EXE T');a('if exist VXPSP.LOG copy VXPSP.LOG %s\\VXPSPT.LOG >nul'%T);a('if exist VXPSP.LOG del VXPSP.LOG')
if 'SETAB' in extra: # .762: VXREG SETUP; .763: SETUP 1 / 0 (the raster tier), pursuit with no monitor: 1, 0, 1, 0; then once under the monitor at 1 (the counts)
 a('echo 8. The T&L second kept set-up on and off (VXREG SETUP 1 / 0), HarborBench pursuit five times, about 7 minutes.')
 a('if exist VXVB.LOG del VXVB.LOG');a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_HW.INI HB\\HarborBench.ini >nul')
 for k,v in enumerate((1,0,1,0)):
  step('8 pursuit, no monitor, SETUP %d (%d)'%(v,k+1));a('start /w VXREG.EXE SETUP %d'%v);a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w HarborBench.exe /fullscreen /ram /scene=pursuit');a('cd ..')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\SET%d_%d.TXT >nul'%(T,v,k//2+1));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 step('8 pursuit under VXD3DMON, SETUP 1');a('start /w VXREG.EXE SETUP 1')
 a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w ..\\VXD3DMON.EXE 120 RUN HarborBench.exe /fullscreen /ram /scene=pursuit');a('cd ..')
 a('if exist HB\\VXD3DMON.TXT copy HB\\VXD3DMON.TXT %s\\SET_MON.TXT >nul'%T);a('if exist HB\\VXD3DMON.TXT del HB\\VXD3DMON.TXT')
 a('if exist HB\\results.txt copy HB\\results.txt %s\\SET_MONH.TXT >nul'%T);a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('start /w VXREG.EXE SETUP');a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul');a('if exist VXVB.LOG copy VXVB.LOG %s\\VXVB.LOG >nul'%T)
if 'GLCG' in extra: # .762: the OpenGL ICD built for the Pentium Pro (VXGL.DLL, as installed) and for the standard target (VXGL4.DLL), the file in SYSTEM swapped between runs
 a('echo 9. The OpenGL DLL two ways, HarborBench pursuit in OpenGL four times, about 6 minutes.')
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_GL.INI HB\\HarborBench.ini >nul')
 for k,v in enumerate((4,6,4,6)):
  step('9 OpenGL pursuit, VXGL%d.DLL (%d)'%(v,k+1));a('copy /y VXGL%d.DLL %%windir%%\\SYSTEM\\VXGL.DLL >nul'%v);a('fc /b VXGL%d.DLL %%windir%%\\SYSTEM\\VXGL.DLL > %s\\GLCG%d_%d.FC'%(v,T,v,k//2+1))
  a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w HarborBench.exe /fullscreen /ram /scene=pursuit');a('cd ..')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\GLCG%d_%d.TXT >nul'%(T,v,k//2+1));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('copy /y VXGL4.DLL %windir%\\SYSTEM\\VXGL.DLL >nul');a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
if 'NOMON' in extra: # .757 / .758: HarborBench pursuit with no monitor, twice (the frame a game sees; the baseline between builds and code generations)
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_HW.INI HB\\HarborBench.ini >nul')
 for k in range(2):
  step('8 pursuit, no monitor %d'%(k+1));a('if exist HB\\results.txt del HB\\results.txt');a('cd HB');a('start /w HarborBench.exe /fullscreen /ram /scene=pursuit');a('cd ..')
  a('if exist HB\\results.txt copy HB\\results.txt %s\\NOMON_%d.TXT >nul'%(T,k+1));a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv')
 a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
if 'XPSPEC' in extra: # .877: before DX8 / PS / PSGEN (the first board run of four units, T07 / T18, alone under VXHANG); .873 (REVIEW_871C 84e): XPSPEC nocapture, the 24 XP cases on our driver (CreatePixelShader, five pixels, a verdict each)
 step('12x XPSPEC nocapture');a('echo 12x. XPSPEC nocapture: 34 pixel-shader cases VIA draws on XP (T28: the water with three textures, VIA\'s words from T878; T34 / T35: r0 read again after the bump words; T29-T33: 3DMark 2001\'s ocean, T04, the water, four textures and T28 from untransformed vertices through the driver\'s T&L), on this driver, about a minute.')
 a('if exist XPSPEC.TXT del XPSPEC.TXT');a('if exist VXHANG.TXT del VXHANG.TXT');a('start /min VXHANG.EXE 120');a('if exist XPSPEC.EXE start /w XPSPEC.EXE nocapture');a('if exist XPSPEC.TXT copy XPSPEC.TXT %s\\XPSPEC.TXT >nul'%T);a('if exist VXHANG.TXT copy VXHANG.TXT %s\\XPSHANG.TXT >nul'%T) # .876 (review): VXHANG watches the first board run of texreg2 / texm3x2's packets
if 'DX8' in extra: # .768: the DirectX 8 DDI (off at boot): VXDX8 with it off and on, then off again. Last: a driver interface no build before had;
 # VXREG DX8 ON changes the display mode and back so that the HAL is built again with it
 a('echo 10. The DirectX 8 driver interface: VXDX8 with it off and on (VXREG DX8 OFF / ON), about 3 minutes; a small window, and the screen')
 a('echo     changes mode when it is switched. If a step stops for over a minute: restart (it is on again after a restart, from .804) and send the folder as it is.')
 a('if exist VXVB.LOG del VXVB.LOG')
 for tag in ('OFF','ON'):
  step('10 VXDX8, DX8 %s'%tag);a('start /w VXREG.EXE DX8 %s'%tag);a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE')
  a('if exist VXDX8.LOG copy VXDX8.LOG %s\\DX8_%s.LOG >nul'%(T,tag));a('if exist VXDX8.LOG del VXDX8.LOG')
 a('start /w VXREG.EXE DX8 ON');a('if exist VXVB.LOG copy VXVB.LOG %s\\VXVB_DX8.LOG >nul'%T) # .804: left ON, its setting at boot now
if 'WRAP' in extra: # .837 (B2/G7): the ring's wraps under a fill-heavy load, with the ring-room waits counted
 step('10w VXDX8 WRAP');a('echo 10w. The command ring wrapping under load: VXDX8 WRAP, about 40 seconds; a small window.')
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE WRAP')
 a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8WR.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG')
if 'MANAGED' in extra: # .843 (REVIEW_841K part 1): managed textures evicted and restored, every quad checked, the HAL's left-out count
 step('10g VXDX8 MANAGED');a('echo 10g. More managed textures than video memory, drawn in turn: VXDX8 MANAGED, about 70 seconds; a small window.')
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE MANAGED')
 a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8MG.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG')
if 'TEXCHURN' in extra: # .850 (REVIEW_849F 33d): GTA3's missing textures without GTA3: managed textures made and released by the hundred, the kept ones checked, the tombstones read
 step('10t VXDX8 TEXCHURN');a('echo 10t. Texture churn (GTA3\'s missing textures): VXDX8 TEXCHURN, about 70 seconds; a small window.')
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE TEXCHURN')
 a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8TC.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG')
if '6MPROF' in extra: # .845 (REVIEW_844F 6m): VXTLP 6m under VXD3DMON in its normal mode (the T&L by part, the HAL by function): where the driver's T&L loses 20% to the runtime's
 step('4p VXD3DMON on 6m');a('echo 4p. VXTLP 6m (hardware T&L) watched by VXD3DMON, about 2 minutes; full screen.')
 a('if exist VXD3DMON.TXT del VXD3DMON.TXT');a('start /w VXD3DMON.EXE 120 RUN VXTLP.EXE GRID 6M HW');a('if exist VXD3DMON.TXT copy VXD3DMON.TXT %s\\PROF6M.TXT >nul'%T);a('if exist VXD3DMON.TXT del VXD3DMON.TXT');a('if exist VXTLP.LOG del VXTLP.LOG')
if '6CPROF' in extra: # .884 (T883: the .883 group's best row was VXS_HW, 720 draws of 48 triangles; 2,160 DrawPrimitives2 calls a frame): where the HAL's per-call time goes
 step('4q VXD3DMON on 6c');a('echo 4q. VXTLP 6c (720 small draws, hardware T&L) watched by VXD3DMON, about 2 minutes; full screen.')
 a('if exist VXD3DMON.TXT del VXD3DMON.TXT');a('start /w VXD3DMON.EXE 120 RUN VXTLP.EXE GRID 6C HW');a('if exist VXD3DMON.TXT copy VXD3DMON.TXT %s\\PROF6C.TXT >nul'%T);a('if exist VXD3DMON.TXT del VXD3DMON.TXT');a('if exist VXTLP.LOG del VXTLP.LOG')
if 'LOWRES' in extra: # .900B (R10-418): the DirectDraw-only low-resolution modes (Colin McRae Rally's menus, DirectX 3-6 games)
 step('4l VXLOWRES');a('echo 4l. VXLOWRES v2.1: 320x200, 320x240, 400x300, 512x384 and 640x400 at 8, 16 and 32 bits, each shown enlarged on the BIOS\'s')
 a('echo     own 640x480, 800x600 or 1024x768, about 2 minutes, full screen. WATCH: no resync between a size\'s two sets; each picture')
 a('echo     fills the screen with an even grid, four coloured corners, a white border and its name in the middle.') # .900CC
 a('if exist VXLOWRES.TXT del VXLOWRES.TXT');a('start /w VXLOWRES.EXE');a('if exist VXLOWRES.TXT copy VXLOWRES.TXT %s\\VXLOWRES.TXT >nul'%T);a('if exist VXLOWRES.TXT del VXLOWRES.TXT')
if 'EDID' in extra: # .900M (T900L: the F8 VX855 read no EDID on .900L): VX2EDID v1.1, the monitor as the driver read it at start, a DDC read now on every bus, the BIOS's modes
 step('4ed VX2EDID');a('echo 4ed. VX2EDID v1.1: what the driver read from the monitor at start, a DDC read on every bus now, and the BIOS modes it took, a few seconds.')
 a('if exist VX2EDID.TXT del VX2EDID.TXT');a('if exist VX2EDID.EXE VX2EDID.EXE >nul');a('if exist VX2EDID.TXT copy VX2EDID.TXT %s\\VX2EDID.TXT >nul'%T);a('if exist VX2EDID.TXT del VX2EDID.TXT')
if 'RALLY' in extra: # .900N (the owner's start-after-mode-set patch): VXRALLY v1.0, a CPU-drawn 640x480x8 menu shown by flips, alone and after 3D races
 step('4ra VXRALLY');a('echo 4ra. VXRALLY v1.0: a full-screen menu shown by flips, alone, after a 640x480 Direct3D race and after a 320x240 one, about 30 seconds. After each round it asks what the menu looked like: Yes = blue with a white bar moving smoothly, No = black or another picture, Cancel = flickering or tearing.')
 a('if exist VXRALLY.TXT del VXRALLY.TXT');a('if exist VXRALLY.EXE start /w VXRALLY.EXE');a('if exist VXRALLY.TXT copy VXRALLY.TXT %s\\VXRALLY.TXT >nul'%T);a('if exist VXRALLY.TXT del VXRALLY.TXT')
if 'CKFR' in extra: # .900L (S234): VXCKFR, the colour key's rim; v1.2 (.900M): S234 always on, one pass
 step('4kf VXCKFR');a('echo 4kf. VXCKFR v1.2: a colour-keyed texture magnified with filtering in three formats, read back (no key-colour rim) and timed, under a minute; a small window.')
 a('if exist VXCKFR.TXT del VXCKFR.TXT');a('if exist VXCKFR.EXE start /w VXCKFR.EXE');a('if exist VXCKFR.TXT copy VXCKFR.TXT %s\\VXCKFR.TXT >nul'%T);a('if exist VXCKFR.TXT del VXCKFR.TXT')
if 'FLIPCHK' in extra: # .900B: the owner's VXFLIPCHK v1.1 (normal page-flip behaviour; R10-385 removed)
 step('4f VXFLIPCHK');a('echo 4f. VXFLIPCHK: a flip chain drawn by Locks, 8 and 16 bits, one and two back buffers, about 1 minute, full screen.')
 a('if exist VXFLIPCHK.TXT del VXFLIPCHK.TXT');a('start /w VXFLIPCHK.EXE');a('if exist VXFLIPCHK.TXT copy VXFLIPCHK.TXT %s\\VXFLIPCHK.TXT >nul'%T);a('if exist VXFLIPCHK.TXT del VXFLIPCHK.TXT')
if 'CKLM' in extra: # .900A (R10-410): a colour-keyed texture under a light map (Expendable's gun and walls), with and without specular
 step('4c VXCKLM');a('echo 4c. VXCKLM v1.4: thirteen colour-key cases (three alpha-blended) drawn off screen and read back, under a minute; nothing shows. Then VXREG CKEY.')
 a('if exist VXCKLM.TXT del VXCKLM.TXT');a('start /w VXCKLM.EXE');a('if exist VXCKLM.TXT copy VXCKLM.TXT %s\\VXCKLM.TXT >nul'%T);a('if exist VXCKLM.TXT del VXCKLM.TXT')
 a('if exist CKEY.LOG del CKEY.LOG');a('VXREG.EXE CKEY VXCKLM');a('if exist CKEY.LOG copy CKEY.LOG %s\\CKEY.LOG >nul'%T);a('if exist CKEY.LOG del CKEY.LOG')
if 'OBJPROF' in extra: # .900A (SPEED_MW_899 MON-1 to MON-6): VXOBJ watched by VXD3DMON: the new counters on the board without the game
 step('4o VXD3DMON on VXOBJ');a('echo 4o. VXOBJ (300 objects, 8 point lights, render-to-texture) watched by VXD3DMON, about 2 minutes; full screen.')
 a('if exist VXD3DMON.TXT del VXD3DMON.TXT');a('if exist VXOBJ.LOG del VXOBJ.LOG');a('start /w VXD3DMON.EXE 120 RUN VXOBJ.EXE 600')
 a('if exist VXD3DMON.TXT copy VXD3DMON.TXT %s\\PROFOBJ.TXT >nul'%T);a('if exist VXD3DMON.TXT del VXD3DMON.TXT');a('if exist VXOBJ.LOG copy VXOBJ.LOG %s\\VXOBJP.LOG >nul'%T);a('if exist VXOBJ.LOG del VXOBJ.LOG');clean(['VXO_??.CSV','VXOBJ.REF'])
if 'PSK' in extra: # .845: VXDX8 PS in QUICK (the pixel shader cases and texkill's form M check on the VX800 and VX855; a hang here points at texkill)
 step('10p VXDX8 PS');a('echo 10p. Direct3D 8 pixel shaders and texkill: VXDX8 PS, about a minute; a small window.')
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE PS');a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8PS.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG')
if 'RTSAME' in extra: # .844 (REVIEW_841L4 S3): SETRENDERTARGET to the bound target skips the flushes: the same pictures, fewer packets
 step('10s VXDX8 RTSAME');a('echo 10s. The bound render target set again between draws: VXDX8 RTSAME, under a minute; a small window.')
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE RTSAME')
 a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8RT.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG')
if 'DXTRACE' in extra: # .843 (REVIEW_841K 9a B1): DXT chain uploads while a second thread makes and frees textures (the unlocked chain lookup)
 step('10h VXDX8 DXTRACE');a('echo 10h. DXT uploads while another thread makes and frees textures: VXDX8 DXTRACE, about 40 seconds; two small windows.')
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE DXTRACE')
 a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8DR.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG')
if 'CULLHW' in extra: # .837: the engine's back-face cull, switch 0 / 1 / 2 (the switch back to 0 after)
 step('10x VXDX8 CULLHW');a('echo 10x. The engine back-face cull A/B: VXDX8 CULLHW, about 30 seconds; a small window, three times.')
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE CULLHW')
 a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8CU.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG')
 a('start /w VXDX8.EXE CULLHW ON') # .838: the switch back to its default (on) whatever the run did
if 'TEX' in extra: # .836: VXTEX (OpenGL textures with the answers known; B12's TexSubImage on a mip level among them)
 step('4t VXTEX');a('echo 4t. VXTEX: OpenGL textures (TexSubImage on a mipmap level: .836 B12), about 3 minutes. Do not touch the machine.')
 a('if exist VXTEX.TXT del VXTEX.TXT');a('start /w VXTEX.EXE');a('if exist VXTEX.TXT copy VXTEX.TXT %s\\VXTEX.TXT >nul'%T)
if 'PS' in extra: # .823: pixel shaders are offered at boot: VXDX8 PS as the driver boots (no VXREG PS ON / OFF around it), then VXREG's pixel shader line
 if 'PSQ' in extra: # .875 (the advisor on 87a.1): VIA's T04 raw (VXPSQ X) alone before VXDX8 PS, which compiles it: a hang there names the program and VXDX8's other cases still run
  step('10a VXPSQ X alone');a('echo 10a. VXPSQ X: VIA\'s texm3x3vspec with _bx2 (XP T04) raw, alone, seconds.');a('if exist VXPSQ.LOG del VXPSQ.LOG');a('start /min VXHANG.EXE 60');a('start /w VXPSQ.EXE X /a');a('if exist VXPSQ.LOG copy VXPSQ.LOG %s\\VXPSQ_X.LOG >nul'%T);a('if exist VXPSQ.LOG del VXPSQ.LOG')
 step('10b VXDX8 PS');a('echo 10b. Pixel shaders (on at boot): VXDX8 PS (18 shaders on both devices), about a minute.')
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE PS')
 a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8PS.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXREG.EXE');a('copy VXREG.LOG %s\\REG_PS.LOG >nul'%T)
if 'GLCMP' in extra: # .867 (NOTE_GLCOMPAT): the GLCOMPAT year setting, each value in a child program (the machine's registry untouched)
 step('4c VXGLCMP');a('echo 4c. VXGLCMP: the OpenGL extension list at GLCOMPAT 0, 1995, 1999, 2000, 2001 and 2010 (six small windows, a few seconds).')
 a('if exist VXGLCMP.LOG del VXGLCMP.LOG');a('start /w VXGLCMP.EXE');a('if exist VXGLCMP.LOG copy VXGLCMP.LOG %s\\VXGLCMP.LOG >nul'%T)
if 'PSGEN' in extra: # .864 (REVIEW_860E 66d): the pixel shader generator's drawable forms (tests/ps_gen.py), one line each
 step('10g VXDX8 PSGEN');a('echo 10g. Pixel shader generator: VXDX8 PSGEN, about 1,800 shaders on both devices, a few minutes; a small window.')
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE PSGEN')
 a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8GEN.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG')
if 'VS' in extra: # .829: vertex shaders (vs.1.1, stage 1; off at boot): VXREG VS ON, VXDX8 VS (each case run by the driver on the hardware device and by
 # Direct3D 8 on the software device), VXREG's vertex shader line, then VXREG VS OFF (its setting at boot)
 step('10c VXDX8 VS');a('echo 10c. Vertex shaders: VXREG VS ON, VXDX8 VS (16 cases on both devices), about 2 minutes (.836: off at boot, back off after); the screen changes mode twice.')
 a('if exist VXVB.LOG del VXVB.LOG');a('start /w VXREG.EXE VS ON');a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE VS')
 a('if exist VXDX8.LOG copy VXDX8.LOG %s\\VXDX8VS.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXREG.EXE');a('copy VXREG.LOG %s\\REG_VS.LOG >nul'%T)
 a('if exist VXVB.LOG copy VXVB.LOG %s\\VXVB_VS.LOG >nul'%T);a('start /w VXREG.EXE VS OFF') # .836: off at boot again (T835: 0.07x Direct3D's own), set back off
if 'N19' in extra: # .831 (T830 / N19MON: the waits took a long draw for a hang on the VX855 and VX800, and 3D stayed off): VXCRACK v3.5 N19 alone under VXD3DMON, then VXREG
 step('11a VXCRACK3 N19 under VXD3DMON');a('echo 11a. VXCRACK v3.5 N19 (waits: 300 layers, buffers rewritten between draws) watched by VXD3DMON, then VXREG, about 3 minutes. Do not touch the machine.')
 a('if exist VXCRACK21.TXT del VXCRACK21.TXT');a('if exist VXD3DMON.TXT del VXD3DMON.TXT')
 a('if exist VXCRACK3.EXE start /w VXD3DMON.EXE 300 RUN VXCRACK3.EXE 8 C ONLY=N19');a('if exist VXCRACK21.TXT copy VXCRACK21.TXT %s\\N19.TXT >nul'%T);a('if exist VXD3DMON.TXT copy VXD3DMON.TXT %s\\N19MON.TXT >nul'%T)
 a('start /w VXREG.EXE');a('copy VXREG.LOG %s\\REG_N19.LOG >nul'%T);keep(['VXC_*.BMP'])
if 'VS21' in extra: # .830 (the advisor's HANDOFF_827, VXCRACK v3.5): N21 alone, the vertex shaders, VSON turning the driver's on for the run and back off
 step('11b VXCRACK3 N21 (VS21.BAT)');a('echo 11b. VXCRACK v3.5 N21: vertex shaders, the driver against Direct3D 8\'s own, 16 and 32 bits, about 5 minutes. Do not touch the machine.')
 a('if exist VXCRACK21.TXT del VXCRACK21.TXT');a('if exist VXCRACK3.EXE start /w VXCRACK3.EXE 8 C VSON ONLY=N21');a('if exist VXCRACK21.TXT copy VXCRACK21.TXT %s\\VS21.TXT >nul'%T);keep(['VXC_*.BMP'])
# .817 (the owner: VXCRACK is anything but quick): VXCRACK runs from CRACK.BAT on its own, not in QUICK.BAT
if 'GLPROF' in extra: # .829 (T827: pitlane's frames 79% in VXGL.DLL, by VXD3DMON's sampler): VXGL.LOG with VXGL_LOG = 1 over pitlane alone (the ICD's own
 # profile phases and its path counters: which draws took the SSE pass, the fused stage or Mesa's pipeline, and why), then the value removed
 step('4g VXGL.LOG over pitlane');a('echo 4g. HarborBench 2.0 pitlane alone with the OpenGL log on (VXGL_LOG), about a minute.')
 a('echo REGEDIT4> GLLOG1.REG');a('echo.>> GLLOG1.REG');a('echo [HKEY_LOCAL_MACHINE\\Software\\VX85598]>> GLLOG1.REG');a('echo "VXGL_LOG"=dword:00000001>> GLLOG1.REG')
 a('echo REGEDIT4> GLLOG0.REG');a('echo.>> GLLOG0.REG');a('echo [HKEY_LOCAL_MACHINE\\Software\\VX85598]>> GLLOG0.REG');a('echo "VXGL_LOG"=->> GLLOG0.REG')
 a('regedit /s GLLOG1.REG');a('if exist C:\\VXGL.LOG del C:\\VXGL.LOG')
 a('copy HB\\HarborBench.ini HB\\HB_MAIN.INI >nul');a('copy HB\\HB_PIT.INI HB\\HarborBench.ini >nul');a('if exist HB\\results.txt del HB\\results.txt')
 a('cd HB');a('start /w HarborBench.exe /fullscreen /ram');a('cd ..')
 a('regedit /s GLLOG0.REG');a('if exist C:\\VXGL.LOG copy C:\\VXGL.LOG %s\\VXGL_PIT.LOG >nul'%T);a('if exist HB\\results.txt copy HB\\results.txt %s\\HB_PIT.TXT >nul'%T)
 a('if exist HB\\results.txt del HB\\results.txt');a('if exist HB\\frames.csv del HB\\frames.csv');a('copy HB\\HB_MAIN.INI HB\\HarborBench.ini >nul')
if 'CRACK3' in extra: # .828 (the owner: "roll the crack.bat into the quick, and we'll run it in all of them"): VXCRACK v3.3, N1-N17 in Direct3D 7, 8 and OpenGL at 16 and 32 bits
 step('11 VXCRACK3 (CRACK3.BAT)');a('echo 11. VXCRACK v3.5: the crack checks N1-N21 (the driver sections of N21 need vertex shaders on: VS21.BAT), every API, 16 and 32 bits, about 10 minutes. Do not touch the machine.')
 a('if exist VXC_*.BMP del VXC_*.BMP');a('if exist VXCRACK21.TXT del VXCRACK21.TXT')
 a('if exist VXCRACK3.EXE start /w VXCRACK3.EXE C');a('if exist VXCRACK21.TXT copy VXCRACK21.TXT %s\\CRACK3.TXT >nul'%T);keep(['VXC_*.BMP'])
if 'GUARD' in extra: # .842: GUARD.BAT's run at the end of QUICK (VXCRASH g: nothing crashed or drawn, the driver's fake give-up; then VXDX8 GIVEUP)
 step('12 GUARD (VXCRASH g, VXDX8 GIVEUP)');a('echo 12. The 3D give-up guard (VXCRASH g) and a Direct3D 8 program living through a give-up (VXDX8 GIVEUP), about 5 minutes.')
 a('if exist VXCRASH.LOG del VXCRASH.LOG');a('if exist VXCRASH.EXE start /w VXCRASH.EXE g');a('if exist VXCRASH.LOG copy VXCRASH.LOG %s\\GUARD.LOG >nul'%T)
 a('if exist VXDX8.LOG del VXDX8.LOG');a('start /w VXDX8.EXE GIVEUP');a('if exist VXDX8.LOG copy VXDX8.LOG %s\\DX8GU.LOG >nul'%T);a('if exist VXDX8.LOG del VXDX8.LOG')
if 'PB' in extra: # .873 (CRITIQUE_R10_869_U2 R10-32 to R10-35): VXPB, the OpenGL ICD's pbuffers (largest, double-buffered swap, lost) and layer attributes
 step('12y VXPB');a('echo 12y. VXPB: OpenGL pbuffers (an 8192 x 8192 LARGEST one, a double-buffered swap) and pixel-format attributes on layer 1, a small window, seconds.')
 a('if exist VXPB.LOG del VXPB.LOG');a('start /w VXPB.EXE');a('if exist VXPB.LOG copy VXPB.LOG %s\\VXPB.LOG >nul'%T)
if 'FPUT' in extra: # .875 (REVIEW_874B 87c): VXFPUT, a registry write and flush, then the FPU check and the DX8 caps, 100 times; then a hardware-processing device
 step('12w VXFPUT');a('echo 12w. VXFPUT: a registry write and flush, then the FPU check and the DirectX 8 caps, 100 times; then a T&L device. About two minutes.')
 a('if exist VXFPUT.LOG del VXFPUT.LOG');a('start /w VXFPUT.EXE');a('if exist VXFPUT.LOG copy VXFPUT.LOG %s\\VXFPUT.LOG >nul'%T)
if 'PSQ' in extra: # .861 (REVIEW_859B 60b): A-E, G, H (texm3x3spec's two halves), then F last (four-float sets; on the VX900 under its permission, which VXPSQ sets and clears itself: a hang there loses nothing else). .859 (REVIEW_858A 57b): VXPSQ A-E, the pixel-program probes, last but one (E, the wide form, proven on the VX900; a form may hang)
 a('echo done (all but PSQ)>> %s\\STEPS.TXT'%T)
 step('13 VXPSQ ABCDEGHIJKLN, then R S T F M Q U P W each alone');a('echo 13. VXPSQ A-E, G-L, N together, then R, S, T, F, M, Q, U, P and W each in a process of its own (a hang ends only that letter; U: VIA own spec words, -X green; P must come back refused by the VxD; W, last: VIA 3DMark vspec words, may hang): the pixel-program probes straight to the VxD, a few minutes; the last step. If it stops for a minute, restart and send the folder anyway.')
 a('if exist VXPSQ.LOG del VXPSQ.LOG');a('if exist VXHANG.TXT del VXHANG.TXT');a('start /min VXHANG.EXE 300');a('start /w VXPSQ.EXE ABCDEGHIJKLN')
 for ch in 'RSTFMQUPW': a('echo 13%s VXPSQ %s alone>> %s\\STEPS.TXT'%(ch,ch,T));a('start /w VXPSQ.EXE %s /a'%ch) # (not L: that is the file's line list) # .871 (R9-25): P refused by the VxD; .873 (REVIEW_872A 85a): W, VIA's 3DMark vspec words, last (it may hang, as M)
 a('if exist VXPSQ.LOG copy VXPSQ.LOG %s\\VXPSQ.LOG >nul'%T);a('if exist VXHANG.TXT copy VXHANG.TXT %s\\PSQHANG.TXT >nul'%T)
if 'KILL' in extra: # .842: KILL.BAT's forms last of all (a form may hang the engine: everything before is already in the folder); the VX900 is told "not run" by VXPSP
 a('echo done (all but KILL)>> %s\\STEPS.TXT'%T)
 a('echo 13. Texkill forms K, L, M, N (VXPSP), the last step: a form may hang the machine. If it stops for a minute, restart and send the folder anyway.')
 for f,arg in (('K','BK'),('L','L'),('M','M'),('N','N')):
  step('13 KILL form %s'%f);a('if exist VXPSP.LOG del VXPSP.LOG');a('if exist VXPSP.EXE start /w VXPSP.EXE %s'%arg);a('if exist VXPSP.LOG copy VXPSP.LOG %s\\KILL_%s.LOG >nul'%(T,f))
a('if exist %%windir%%\\SYSTEM\\MSVCRT.DLL copy %%windir%%\\SYSTEM\\MSVCRT.DLL %s\\MSVCRT.DLL >nul'%T) # .878 (RESPONSE_878 94h): HarborBench's two hottest lines are in it: its functions named from the board's own copy
a('echo done>> %s\\STEPS.TXT'%T);a('echo Done. Send the folder tools\\%s.'%T);a('goto end')
a(':wrongbuild');a('echo The driver that is running is not .%s (see VXREG.LOG). Install CHROME9.INF from this package, restart, and run this again.'%B);a('goto end')
a(':nofiles');a('echo The test programs and .REG files of this package must be in the current folder.');a('goto end') # .768: (it ran on into the next message)
a(':nodx');a('echo DirectX 8.1 or later is not installed (no D3D8.DLL in the SYSTEM folder): the Direct3D tests and HarborBench would be skipped.');a('echo Install DirectX 9.0c, restart, and run this again.');a('goto end')
a(':end');a('pause');a('if "%VXQ%"=="1" cd ..');a('set VXQ=')
# .877 (the owner, 2026-12-03): "echo 5% done, 10% done ..." in 5% steps. Each step's share is its own estimate ("about N minutes" in
# its description line; a step without one counts a minute), spread over its programs (each start /w): a percent line follows a program
# when the run has passed the next 5% mark. Only the percent is shown.
def progress(L):
 W={'a':1,'one':1,'two':2,'three':3,'four':4,'five':5,'six':6,'few':3,'ten':10}
 mk=re.compile(r'^echo (.+)>> %s\\STEPS\.TXT$'%re.escape(T))
 def mins(d):
  m=re.search(r'about (\d+)(?:-(\d+))? minutes?',d) or re.search(r'(\d+)(?:-(\d+))? minutes',d)
  if m:return (int(m.group(1))+int(m.group(2) or m.group(1)))/2.0
  m=re.search(r'about (a|one|two|three|four|five|six|ten|a few) minutes?',d)
  if m:return W[m.group(1).split()[-1]]
  if 'second' in d:return 0.3
  return 1.0
 end=max(i for i,x in enumerate(L) if x=='echo done>> %s\\STEPS.TXT'%T)
 marks=[i for i in range(end) if mk.match(L[i]) and not L[i].startswith('echo done')]
 if not marks:return L
 pts=[] # (line index after which the share is done, share)
 for n,i in enumerate(marks):
  j=marks[n+1] if n+1<len(marks) else end
  d=L[i+1] if i+1<j and L[i+1].startswith('echo ') and not mk.match(L[i+1]) else ''
  w=mins(d) if d else 0.5
  ps=[k for k in range(i,j) if 'start /w' in L[k]]
  if ps:pts+=[(k,w/len(ps)) for k in ps]
  else:pts.append((j-1,w))
 tot=sum(w for _,w in pts);acc=0.0;last=0;ins={}
 for k,w in pts:
  acc+=w;p=int(acc*100/tot)//5*5
  if p>last and p<100:ins[k]=p;last=p
 o=[]
 for i,x in enumerate(L):
  o.append(x)
  if i in ins:o.append('echo %d%%%% done'%ins[i])
  if i==end:o.append('echo 100%% done')
 return o
L=progress(L)
open(out,'wb').write(('\r\n'.join(L)+'\r\n').encode('latin-1'))
