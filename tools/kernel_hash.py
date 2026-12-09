"""kernel_hash.py (.882, CRITIQUE_R12_880B R10-162): the hash of the C (and tool) a kernel's bytes are made from, written into the
generated assembly's header by tools/gl_fuse_asm.py and tools/tnl_asm.py and compared by build.py, so a kernel whose source changed
after its bytes were made stops the build (.869's NaN cone test sat in gl/vxgl_fuse_k.inc for eleven builds, never assembled)."""
import hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
TAG='; source sha256 '
def _h(parts):
 h=hashlib.sha256()
 for p in parts:h.update(p.encode('latin-1') if isinstance(p,str) else p)
 return h.hexdigest()
def fuse_hash():
 """gl/vxgl_fuse_k.inc (the kernel's only source; it includes nothing of ours) and the tool's flags"""
 return _h([(ROOT/'gl'/'vxgl_fuse_k.inc').read_bytes(),(ROOT/'tools'/'gl_fuse_asm.py').read_bytes()])
def tnl_hash():
 """the TNK KERNELS parts of src/vx_d3d_tnl_soa.inc (the C kernels' only source) and the tools that hold the hand kernels"""
 s=(ROOT/'src'/'vx_d3d_tnl_soa.inc').read_text(encoding='latin-1')
 parts=[s[s.index('/* TNK KERNELS BEGIN %d'%n):s.index('/* TNK KERNELS END %d */'%n)] for n in (1,2,3)]
 return _h(parts+[(ROOT/'tools'/'tnl_asm.py').read_bytes(),(ROOT/'tools'/'tnl_win.py').read_bytes()])
def stamped(asm_text):
 for ln in asm_text.splitlines()[:12]:
  if ln.startswith(TAG):return ln[len(TAG):].split()[0]
 return None
def check(asm_path,want,tool):
 """None when the bytes are the source's; else the message the build stops with"""
 got=stamped(Path(asm_path).read_text(encoding='latin-1'))
 return None if got==want else '%s was made from another source than the tree holds (stamp %s, source %s): run %s'%(asm_path,got,want[:16],tool)
