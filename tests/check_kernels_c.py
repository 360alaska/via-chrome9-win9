#!/usr/bin/env python3
"""check_kernels_c.py (.819): tests/tnl_kernels_c.inc (the C test_tnl_asm.c compares the board's kernel bytes against) must be the marked
parts of src/vx_d3d_tnl_soa.inc as they are now: .819 found it left at .818's text, so the bytes were checked against old C.
usage: check_kernels_c.py [--write]"""
import sys,os
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src=open(os.path.join(ROOT,'src','vx_d3d_tnl_soa.inc')).read()
part=lambda n:src[src.index('/* TNK KERNELS BEGIN %d'%n):src.index('/* TNK KERNELS END %d */'%n)+len('/* TNK KERNELS END %d */'%n)]
want='\n'.join(part(n) for n in (1,2,3))+'\n'
p=os.path.join(ROOT,'tests','tnl_kernels_c.inc')
if '--write' in sys.argv:open(p,'w').write(want)
have=open(p).read()
if have!=want:print('tests/tnl_kernels_c.inc is not the kernels\' C in src/vx_d3d_tnl_soa.inc: run tests/check_kernels_c.py --write');sys.exit(1)
print('tests/tnl_kernels_c.inc is the C of src/vx_d3d_tnl_soa.inc: PASS')
