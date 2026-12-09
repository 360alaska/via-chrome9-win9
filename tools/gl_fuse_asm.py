#!/usr/bin/env python3
"""gl_fuse_asm.py (.802): the OpenGL ICD's fused vertex kernel for the board (gl/vxgl_fuse_k.asm, Open Watcom wasm).

VXGL.DLL is built by Open Watcom, which makes x87 code and refuses SSE mnemonics, so the kernel is compiled here from its C
(gl/vxgl_fuse_k.inc, the VXK_STANDALONE build: the same source the host tests compile) by clang for i686 with SSE2 and written as
`db` bytes, the way tools/tnl_asm.py writes the Direct3D T&L kernels: no call out of the bytes, the stack realigned in the prologue,
cdecl with one argument (the vxk_frame). Where the compiler takes a constant of its own from memory (a 1.0 it chose for a select, say:
clang does that whatever the C gives it), the constant's bytes are written after the code and each reference to it as
`dd offset vxk_k+n`, which the linker fixes like any address; nothing else may need a relocation. -mtune=atom: the in-order x86
the compiler knows, whose order of independent operations suits the C7; no auto-vectorizing (it takes constants from memory); no
padding in front of loops.

It also writes gl/vxgl_fuse_k_off.h: the frame's size and a few offsets as clang lays it out, which gl/vxgl_fuse.c checks against
Open Watcom's layout at compile time (a build with a frame the bytes do not expect stops there).

  python3 tools/gl_fuse_asm.py            write both files (needs clang, llvm-objdump, llvm-objcopy on PATH)
  python3 tools/gl_fuse_asm.py --check    compile again and compare with the files as they are (1 when they differ)

Without clang the files in the tree are the kernel: build.py only assembles them."""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import kernel_hash  # .882 (R10-162): the source's hash in the header

HERE = Path(__file__).resolve().parent
GL = HERE.parent / 'gl'
ENTRY = 'vxgl_fuse_kernel'
# .897 (CRITIQUE_R16D_896 S158) and .898 (S159), live A/Bs: builds of the same C, each its own entry and its own constants: the kernel as
# it was, with VXK_S158, with VXK_S159 and with both (the ICD picks by the sixth word's two bits)
VARIANTS = [([], ENTRY, 'vxk_k')]  # .899: S158 deleted (T897 a loss on all three boards); .900A: S159 deleted (T899 slower on all three)
FLAGS = ['--target=i686-linux-gnu', '-O2', '-msse2', '-mfpmath=sse', '-mstackrealign', '-fno-pic', '-ffreestanding', '-fno-builtin',
         '-fno-stack-protector', '-fno-asynchronous-unwind-tables', '-fno-unwind-tables', '-fno-jump-tables', '-ffp-contract=off',
         '-fno-strict-aliasing', '-mtune=atom', '-fno-vectorize', '-fno-slp-vectorize', '-falign-loops=1', '-falign-functions=1', '-w']
OFFSETS = [('VXK_SIZEOF_FRAME', 'sizeof(vxk_frame)'), ('VXK_SIZEOF_LIGHT', 'sizeof(vxk_light)'), ('VXK_OFF_LIGHT', 'offsetof(vxk_frame,light)'),
           ('VXK_OFF_ONE', 'offsetof(vxk_frame,one)'), ('VXK_OFF_DFOG', 'offsetof(vxk_frame,d_fog_scale)'), ('VXK_OFF_SIGN', 'offsetof(vxk_frame,sign)')]


def tool(name):
    for cand in (name, name + '-18', name + '-17', name + '-16', name + '-15'):
        if shutil.which(cand):
            return cand
    return None


def compile_variant(clang, objdump, objcopy, d, defs, entry_name):
    (d / 'k.c').write_text('#define VXK_STANDALONE 1\n#include "vxgl_fuse_k.inc"\n')
    subprocess.run([clang] + FLAGS + defs + ['-I' + str(GL), '-c', str(d / 'k.c'), '-o', str(d / 'k.o')], check=True)
    rel = subprocess.check_output([objdump, '-r', str(d / 'k.o')], text=True)
    relocs = {}  # offset in .text -> the constant section it names
    cur = None
    for ln in rel.splitlines():
        m = re.match(r'RELOCATION RECORDS FOR \[(.+)\]', ln)
        if m:
            cur = m.group(1); continue
        m = re.match(r'^([0-9a-f]+)\s+(R_\S+)\s+(\S+)', ln)
        if not m:
            continue
        if cur != '.text' or m.group(2) != 'R_386_32' or not m.group(3).startswith('.rodata'):
            sys.exit('a relocation in the compiled kernel that is not one of its own constants (a call out, or data):\n' + rel)
        relocs[int(m.group(1), 16)] = m.group(3)
    sec = subprocess.check_output([objdump, '-h', str(d / 'k.o')], text=True)
    for name in ('.data', '.bss'):
        m = re.search(r'^\s*\d+\s+' + re.escape(name) + r'\S*\s+([0-9a-f]+)', sec, re.M)
        if m and int(m.group(1), 16):
            sys.exit('the compiled kernel has data of its own in ' + name + ':\n' + sec)
    consts = b''; base = {}  # each constant section's bytes, 16-byte aligned, after one another
    for name in sorted(set(relocs.values())):
        subprocess.run([objcopy, '-O', 'binary', '-j', name, str(d / 'k.o'), str(d / 'c.bin')], check=True)
        consts += b'\0' * (-len(consts) % 16); base[name] = len(consts); consts += (d / 'c.bin').read_bytes()
    syms = subprocess.check_output([objdump, '-t', str(d / 'k.o')], text=True)
    m = re.search(r'^([0-9a-f]+)\s+g\s+F\s+\.text\s+([0-9a-f]+)\s+' + entry_name + r'$', syms, re.M)
    if not m:
        sys.exit('no entry ' + entry_name + ' in .text:\n' + syms)
    entry = int(m.group(1), 16)
    listing = subprocess.check_output([objdump, '-d', '-M', 'intel', str(d / 'k.o')], text=True)
    rows = []
    for ln in listing.splitlines():
        mm = re.match(r'^\s*([0-9a-f]+):\s*((?:[0-9a-f]{2}\s)+)\s*(.*)', ln)
        if mm:
            rows.append((int(mm.group(1), 16), bytes.fromhex(mm.group(2)), mm.group(3).split('#')[0].strip()))
    subprocess.run([objcopy, '-O', 'binary', '-j', '.text', str(d / 'k.o'), str(d / 'k.bin')], check=True)
    code = (d / 'k.bin').read_bytes()
    if b''.join(r[1] for r in rows) != code:
        sys.exit('the listing did not cover .text')
    bad = [r for r in rows if re.match(r'(call|jmp)\s+(?!0x)', r[2]) and 'ptr' in r[2]]
    if bad:
        sys.exit('an indirect call or jump in the compiled kernel:\n' + '\n'.join(r[2] for r in bad))
    if any(re.match(r'f(ld|st|add|mul|sub|div|com|xch|ild|ist)', r[2]) for r in rows):
        sys.exit('x87 instructions in the compiled kernel')
    return rows, relocs, base, consts, entry, code


def emit(rows, relocs, base, consts, entry, entry_name, klabel):
    out = []; started = False; fixed = 0
    db = lambda bb: ' db ' + ','.join('0%02Xh' % x for x in bb)
    for off, b, mn in rows:
        if off == entry and not started:
            out += ['public _' + entry_name, '_' + entry_name + ' proc near']
            started = True
        here = [r for r in relocs if off <= r < off + len(b)]
        if not here:
            out.append(db(b) + ' ; ' + mn); continue
        if len(here) != 1 or here[0] + 4 > off + len(b):
            sys.exit('a constant reference that does not lie within one instruction: ' + mn)
        k = here[0] - off; addend = int.from_bytes(b[k:k + 4], 'little'); name = relocs[here[0]]
        if base[name] + addend >= len(consts):
            sys.exit('a constant reference past its section: ' + mn)
        if k:
            out.append(db(b[:k]) + ' ; ' + mn)
        out.append(' dd offset %s+%d ; (the constant at %s+%d)' % (klabel, base[name] + addend, name, addend)); fixed += 1
        if k + 4 < len(b):
            out.append(db(b[k + 4:]))
    if fixed != len(relocs):
        sys.exit('constant references not all found in the listing')
    out += ['_' + entry_name + ' endp']
    if consts:
        out += [' align 16', klabel + ' label byte ; the compiler\'s own constants (%d bytes)' % len(consts)]
        out += [db(consts[i:i + 16]) for i in range(0, len(consts), 16)]
    return out


def build():
    clang, objdump, objcopy = tool('clang'), tool('llvm-objdump'), tool('llvm-objcopy')
    if not (clang and objdump and objcopy):
        return None
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        parts = [(compile_variant(clang, objdump, objcopy, d, defs, name), name, klabel) for defs, name, klabel in VARIANTS]
        # the frame as clang lays it out
        (d / 'o.c').write_text('#include <stddef.h>\n#include "vxgl_fuse_k.inc"\nconst unsigned vxk_off[]={' + ','.join(e for _, e in OFFSETS) + '};\n')
        subprocess.run([clang, '--target=i686-linux-gnu', '-O1', '-ffreestanding', '-w', '-DVXK_TYPES_ONLY', '-I' + str(GL), '-c', str(d / 'o.c'), '-o', str(d / 'o.o')], check=True)
        subprocess.run([objcopy, '-O', 'binary', '-j', '.rodata', str(d / 'o.o'), str(d / 'o.bin')], check=True)
        ob = (d / 'o.bin').read_bytes()
        vals = [int.from_bytes(ob[4 * i:4 * i + 4], 'little') for i in range(len(OFFSETS))]
    out = ['; vxgl_fuse_k.asm (.802): the OpenGL ICD\'s fused vertex kernel (gl/vxgl_fuse_k.inc) as bytes for wasm.',
           '; Written by tools/gl_fuse_asm.py from clang\'s i686 SSE2 code: do not edit; change the C and run the tool.']
    for (rows, relocs, base, consts, entry, code), name, _ in parts:
        out.append('; %s: %d bytes, entry at %d; cdecl uint32_t %s(vxk_frame *).' % (name, len(code), entry, name))
    out += [kernel_hash.TAG + kernel_hash.fuse_hash() + '  (gl/vxgl_fuse_k.inc and this tool: build.py stops when they no longer match, .882)',
            '.386', "_TEXT segment page public use32 'CODE'", 'assume cs:_TEXT']
    for (rows, relocs, base, consts, entry, code), name, klabel in parts:
        out += emit(rows, relocs, base, consts, entry, name, klabel)
    out += ['_TEXT ends', 'end']
    hdr = ['/* vxgl_fuse_k_off.h (.802): the kernel frame as the bytes of gl/vxgl_fuse_k.asm expect it (tools/gl_fuse_asm.py: clang, i686). */']
    hdr += ['#define %s %d' % (n, v) for (n, _), v in zip(OFFSETS, vals)]
    stats = [(name, len(p[0]), len(p[5]), p[4], len(p[1]), len(p[3])) for p, name, _ in parts]
    return '\n'.join(out) + '\n', '\n'.join(hdr) + '\n', stats


def main():
    r = build()
    asm, off = GL / 'vxgl_fuse_k.asm', GL / 'vxgl_fuse_k_off.h'
    if r is None:
        if asm.exists() and off.exists():
            print('no clang here: gl/vxgl_fuse_k.asm kept as it is')
            return 0
        sys.exit('no clang, llvm-objdump and llvm-objcopy on PATH, and no kernel bytes in the tree to keep')
    if '--check' in sys.argv:
        same = asm.exists() and off.exists() and asm.read_text() == r[0] and off.read_text() == r[1]
        print('gl/vxgl_fuse_k.asm and gl/vxgl_fuse_k_off.h are %s' % ('what this compiler makes of the C' if same else 'NOT what this compiler makes of the C'))
        return 0 if same else 1
    asm.write_text(r[0]); off.write_text(r[1])
    for st in r[2]:
        print('%s: %d instructions, %d bytes, entry at %d; %d references to %d bytes of the compiler\'s constants' % st)
    return 0


if __name__ == '__main__':
    sys.exit(main())
