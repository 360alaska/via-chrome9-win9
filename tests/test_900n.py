"""test_900n.py: .900N, the owner's start-after-mode-set patch (PATCH_MODESET_START) on .900M."""
import os,subprocess,sys
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);fails=0
def check(c,m):
 global fails
 print(('ok    ' if c else 'FAIL  ')+m)
 if not c:fails+=1
def R(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
bp=R('build.py');mq=R('tools','pkg','make_quick.py')
check(bp.count("'-DDRV_VER_LETTER=14','-DDRV_VER_SUB=0'")==bp.count("'-DDRV_VER_BUILD=900'")>=8,'version: build 900, letter N (14) everywhere the build is given')
r=subprocess.run([sys.executable,os.path.join(here,'test_modeset_start.py')],capture_output=True,text=True)
print('\n'.join('      '+l for l in r.stdout.strip().split('\n')))
check(r.returncode==0 and r.stdout.strip().endswith('0 wrong'),'the patch\'s own checks (test_modeset_start.py): the prime after every mode set, the fill, CR32 bit 0, VXRALLY')
check("if 'RALLY' in extra:" in mq and "(['VXRALLY.EXE'] if 'RALLY' in extra else [])" in mq,'QUICK can run VXRALLY (step 4ra)')
print('PASSED: 0 wrong' if not fails else 'FAILED: %d wrong'%fails)
sys.exit(1 if fails else 0)
