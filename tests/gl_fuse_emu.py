#!/usr/bin/env python3
"""gl_fuse_emu.py (.802): the fused vertex kernel as the built VXGL.DLL carries it, run by an emulator and compared bit for bit with the
host's build of the same C (gl/vxgl_fuse_k.inc).

  python3 tests/gl_fuse_emu.py VXGL.DLL VXGL.map [cases] [seed]

The DLL's own bytes are run (found by the map's _vxgl_fuse_kernel, mapped at the DLL's address with the constants the linker fixed
them to), called through tests/gl_fuse_cases.c built for i686; the same driver built for the host runs the C. Each case is a random
frame: every lighting function with and without a colour array followed, unlit colours of bytes, 3 and 4 floats, fog of each kind,
0 to 2 coordinate sets of 1 to 4 floats, strides, positions of 2 to 4 projected coordinates, and odd floats (zeros of both signs,
infinities, NaNs, denormals). Every byte of the vertex store and every stop must be the same. The emulator's rsqrtss and rcpss are
1 / sqrt(x) and 1 / x rounded, so the host's build is given the same two (VXK_TEST_EXACT); everything around them is compared.
Needs unicorn (pip install unicorn==2.1.4), gcc, clang and ld with elf_i386."""
import math, os, random, re, struct, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GL = ROOT / 'gl'
CASE_WORDS = 372  # .842: + fold, clip_stride, o_clip, o_cmask, o_res
ODD = [0x00000000, 0x80000000, 0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00000, 0x00000001, 0x80000001, 0x007FFFFF, 0x7F7FFFFF, 0xFF7FFFFF, 0x3F800000, 0xBF800000,
       0x3F7F0000, 0x3F7EFFFF, 0x3F7F0001, 0x3F7FFFFF, 0x3F800001]


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


TAME = [0x00000000, 0x80000000, 0x00000001, 0x80000001, 0x007FFFFF, 0x3F800000, 0xBF800000, 0x3F7F0000, 0x3F800001]


def rnd(r, lo, hi, odd=0.02, tame=False):
    """a float's bits: now and then an odd one. tame: none that makes an infinity or a NaN. (Where two NaNs meet in one sum or product the
    one that comes out, its sign with it, depends on which operand the compiler put first, and the general lighting function looks at the
    sign bit of what it computes: such a vertex has no one right colour byte. Its position is not finite either, and no part of it is drawn.)"""
    if r.random() < odd:
        return r.choice(TAME if tame else ODD)
    return fb(r.uniform(lo, hi))


def make_case(r):
    n = r.choice([1, 2, 3, 4, 5, 7, 8, 16, 33])
    mode = r.choice([0, 0, 1, 1, 2, 3, 3, 4])
    lit = mode != 0
    fog_on = r.random() < 0.5
    spec_on = (mode == 4) if lit else (r.random() < 0.25)
    ntex = r.choice([0, 1, 1, 2])
    specword = fog_on or spec_on
    vs = (24 if specword else 20) + 8 * ntex
    data = bytearray()

    def arr(count, words, gen, stride_extra=None):
        """count elements of words 32-bit words (gen makes each), at a stride; returns (offset, stride)"""
        extra = r.choice([0, 0, 4, 12]) if stride_extra is None else stride_extra
        stride = words * 4 + extra
        if r.random() < 0.15:
            stride = 0
        off = len(data)
        for i in range(count if stride else 1):
            for k in range(words):
                data.extend(struct.pack('<I', gen(k)))
            data.extend(os.urandom(extra) if extra else b'')
        data.extend(b'\0' * 16)
        return off, stride

    ndc_size = r.choice([4, 4, 4, 3, 2])
    o_ndc, ndc_stride = arr(n, 4, lambda k: rnd(r, -1.3, 1.3) if k < 3 else rnd(r, 0.01, 2.0))
    cm = r.choice([0, 0, 1, 2, 3, 4, 8, 15]) if lit else 0
    col_kind = r.choice([3, 4]) if (lit or r.random() < 0.6) else 0
    if col_kind == 0:
        o_col, col_stride = arr(n, 1, lambda k: r.getrandbits(32))
    else:
        o_col, col_stride = arr(n, 4, lambda k: rnd(r, -0.2, 1.3, tame=lit))
    if lit and cm and not col_stride:
        cm = 0  # a constant colour is not followed
    o_col1, col1_stride = arr(n, 3, lambda k: rnd(r, -0.2, 1.3))
    tex = [arr(n, 4, lambda k: rnd(r, -4.0, 4.0, 0.01)) for _ in range(2)]
    tex_size = [r.choice([1, 2, 2, 2, 3, 4]) for _ in range(2)]
    fog_mode = r.choice([1, 2, 3]) if fog_on else 0
    fog_plane = r.random() < 0.5
    fog_size = r.choice([2, 3, 4]) if fog_plane else 1
    o_fog, fog_stride = arr(n, 4, lambda k: rnd(r, -30.0, 30.0, tame=True))
    o_nrm, nrm_stride = arr(n, 3, lambda k: rnd(r, -1.0, 1.0, tame=True))
    pos_size = r.choice([3, 3, 2])
    o_pos, pos_stride = arr(n, 4, lambda k: rnd(r, -20.0, 20.0, tame=True))
    # the tables
    o_exp = len(data)
    data.extend(b''.join(struct.pack('<f', math.exp(-i * (10.0 / 256))) for i in range(256)))
    shininess = r.choice([0.0, 1.0, 8.0, 20.0, 64.0, 128.0])
    o_shine = len(data)
    data.extend(b''.join(struct.pack('<f', (i / 255.0) ** shininess if (i or shininess) else 1.0) for i in range(257)))
    o_spot = len(data)
    for i in range(512):
        v = (i / 511.0) ** 4
        data.extend(struct.pack('<ff', v, ((i + 1) / 511.0) ** 4 - v))
    o_out = len(data)
    data.extend(bytes([0xA5]) * (n * vs + 64))  # the store's bytes before the run (the padding at 20 keeps them)
    o_stops = len(data)
    data.extend(b'\0' * (4 * (n + 2)))
    # .842: the folded clip test (unlit draws of the plain shape take it; any other the kernel runs as before): clip coordinates with
    # vertices inside, outside each plane, w of either sign, w exactly 0 (with x y z 0: no bit), and the odd floats
    fold = int(mode == 0 and r.random() < 0.6)

    def cgen(k):
        q = r.random()
        if q < 0.04:
            return 0  # (+0: a vertex of zeros has w 0 and no bit)
        if k == 3:
            return rnd(r, -0.5, 2.0)
        return rnd(r, -2.5, 2.5)
    o_clip, clip_stride = arr(n, 4, cgen)
    o_cmask = len(data)
    data.extend(bytes([0xA5]) * (n + 16))
    o_res = len(data)
    data.extend(struct.pack('<3I', r.getrandbits(6), 0x3F, r.getrandbits(4)))
    nlights = 1 if mode == 1 else r.choice([1, 2, 3, 8]) if lit else 0
    w = []
    U = lambda x: w.append(x & 0xFFFFFFFF)
    F = lambda x: w.append(fb(x))
    for x in (n, mode, vs, int(spec_on), int(fog_on), ntex, 24 if specword else 20, 32 if specword else 28, ndc_stride, ndc_size): U(x)
    for x in (r.uniform(50, 500), -r.uniform(50, 400), r.choice([0.5, 1.0]), r.uniform(0, 500) - 0.5, r.uniform(0, 400) - 0.5, r.choice([0.5, 0.0])): F(x)
    for x in (col_stride, col_kind, col1_stride, tex[0][1], tex[1][1], tex_size[0], tex_size[1], fog_mode, int(fog_plane), fog_stride, fog_size): U(x)
    for x in (r.uniform(-1, 1), r.uniform(-1, 1), r.uniform(-1, 1), r.uniform(-5, 5)): F(x)
    F(r.uniform(5, 40)); F(r.choice([1.0, 1.0 / r.uniform(1, 30), r.uniform(0.01, 0.5)]))
    for x in (nrm_stride, pos_stride, pos_size, nlights, r.choice([0, 0, 1]), r.choice([0, 1]), r.choice([0, 0, 1]), cm): U(x)
    for _ in range(3): F(r.uniform(0, 0.4))
    w.append(rnd(r, 0.0, 1.0))  # alpha
    ez = [0.0, 0.0, 1.0]
    for x in ez: F(x)
    F(shininess)
    for _ in range(9): F(r.uniform(0, 1))
    for k in range(8):
        pos = r.random() < 0.5 and mode in (3, 4)
        U(int(pos)); U(int(pos and r.random() < 0.4))

        def unit():
            v = [r.gauss(0, 1) for _ in range(3)]; l = math.sqrt(sum(x * x for x in v)) or 1.0
            return [x / l for x in v]
        for x in unit(): F(x)
        for x in unit(): F(x)
        for _ in range(3): w.append(rnd(r, -25.0, 25.0, 0.0))
        for x in unit(): F(x)
        F(r.choice([0.0, 0.5, 0.9, -1.0])); F(r.choice([1.0, 1.0, 0.5, 0.0005]))
        kc = r.choice([1.0, 1.0, 0.5, 2.0, 3.0, 0.7]); kl = r.choice([0.0, 0.0, 0.05]); kq = r.choice([0.0, 0.0, 0.01])  # .897 (S158): kc 3 and 0.7, whose reciprocals round
        F(kc); F(kl); F(kq)
        zero_spec = r.random() < 0.3
        for i in range(9):
            F(0.0 if (zero_spec and i >= 6) else r.uniform(0, 0.8))
        for _ in range(9): F(r.uniform(0, 1))
    for x in (fold, clip_stride, o_clip, o_cmask, o_res): U(x)
    for x in (o_ndc, o_col, o_col1, tex[0][0], tex[1][0], o_fog, o_nrm, o_pos, o_exp, o_shine, o_spot, o_out, o_stops): U(x)
    assert len(w) == CASE_WORDS, len(w)
    return struct.pack('<%dI' % CASE_WORDS, *w), bytes(data)


def kernel_from_dll(dll, mapfile, name='_vxgl_fuse_kernel'):
    d = Path(dll).read_bytes(); m = Path(mapfile).read_text()
    a = re.search(r'^([0-9a-fA-F]{8})\S*\s+' + name + r'\s*$', m, re.M)
    if not a:
        sys.exit('no ' + name + ' in the map')
    va = int(a.group(1), 16)
    pe = struct.unpack_from('<I', d, 0x3C)[0]; nsec = struct.unpack_from('<H', d, pe + 6)[0]; optsz = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    for i in range(nsec):
        o = pe + 24 + optsz + 40 * i; vs, rva, rs, ro = struct.unpack_from('<IIII', d, o + 8)
        if rva <= va - base < rva + max(vs, rs):
            return va, base + rva, d[ro:ro + rs]
    sys.exit('the kernel\'s address is in no section')


def main():
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UcError
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EAX, UC_X86_REG_CR0, UC_X86_REG_CR4, UC_X86_REG_EIP
    dll, mapf = sys.argv[1], sys.argv[2]
    ncases = int(sys.argv[3]) if len(sys.argv) > 3 else 400
    seed = int(sys.argv[4]) if len(sys.argv) > 4 else 802
    r = random.Random(seed)
    cases = [make_case(r) for _ in range(ncases)]
    # .897 (CRITIQUE_R16D_896 S158): both entries, each against its own C; and the two C builds against each other (S158 is bit-exact)
    rc = 0; hosts = []
    for name, arg in (('_vxgl_fuse_kernel', ''),):  # .900A: one entry again (S158, S159 deleted)
        print('-- ' + name)
        r1, h = run_entry(dll, mapf, cases, name, arg); rc |= r1; hosts.append(h)
    for i, nm in ():  # (.897 - .899: each second build of the C against the kernel as it was; none left)
        if hosts[0] != hosts[i]:
            k = next(j for j in range(len(hosts[0])) if hosts[0][j] != hosts[i][j])
            print('%s: the builds of the C differ at output byte %d: NOT bit-exact' % (nm, k)); rc = 1
        else:
            print('%s: the two builds of the C give the same bytes over every case (%d bytes)' % (nm, len(hosts[0])))
    return rc


def run_entry(dll, mapf, cases, name, arg):
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UcError
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EAX, UC_X86_REG_CR0, UC_X86_REG_CR4, UC_X86_REG_EIP
    kva, secva, secbytes = kernel_from_dll(dll, mapf, name)
    with tempfile.TemporaryDirectory() as td:
        td = Path(td)
        with open(td / 'cases.bin', 'wb') as f:
            for c, d in cases:
                f.write(struct.pack('<II', len(c), len(d))); f.write(c); f.write(d)
        src = Path(__file__).resolve().parent / 'gl_fuse_cases.c'
        subprocess.run(['gcc', '-O2', '-msse2', '-ffp-contract=off', '-w', '-DGF_HOST', '-I' + str(GL), str(src), '-lm', '-o', str(td / 'host')], check=True)
        subprocess.run([str(td / 'host'), str(td / 'cases.bin'), str(td / 'host.bin')] + ([arg] if arg else []), check=True)
        host = (td / 'host.bin').read_bytes()
        subprocess.run(['clang', '--target=i686-linux-gnu', '-O1', '-msse2', '-mfpmath=sse', '-ffreestanding', '-fno-builtin', '-fno-pic', '-fno-stack-protector', '-w',
                        '-I' + str(GL), '-c', str(src), '-o', str(td / 'drv.o')], check=True)
        subprocess.run(['ld', '-m', 'elf_i386', '-Ttext=0x30000000', '-e', 'gf_run', str(td / 'drv.o'), '-o', str(td / 'drv.elf')], check=True)
        elf = (td / 'drv.elf').read_bytes()
        sym = subprocess.check_output(['nm', str(td / 'drv.elf')], text=True)
        entry = int(re.search(r'^([0-9a-f]+) T gf_run$', sym, re.M).group(1), 16)
    mu = Uc(UC_ARCH_X86, UC_MODE_32)
    # the driver's loadable segments
    phoff, = struct.unpack_from('<I', elf, 28); phentsize, phnum = struct.unpack_from('<HH', elf, 42)
    for i in range(phnum):
        p_type, p_offset, p_vaddr, _, p_filesz, p_memsz = struct.unpack_from('<IIIIII', elf, phoff + i * phentsize)
        if p_type != 1 or not p_memsz:
            continue
        lo = p_vaddr & ~0xFFF; hi = (p_vaddr + p_memsz + 0xFFF) & ~0xFFF
        try:
            mu.mem_map(lo, hi - lo)
        except UcError:
            pass
        mu.mem_write(p_vaddr, elf[p_offset:p_offset + p_filesz])
    # the DLL's section holding the kernel, where the DLL has it
    lo = secva & ~0xFFF; size = (len(secbytes) + (secva - lo) + 0xFFF) & ~0xFFF
    mu.mem_map(lo, size); mu.mem_write(secva, secbytes)
    STACK, DATA, CASE, FRAME, RET = 0x50000000, 0x60000000, 0x58000000, 0x5A000000, 0x5C000000
    mu.mem_map(STACK, 0x100000); mu.mem_map(DATA, 0x400000); mu.mem_map(CASE, 0x10000); mu.mem_map(FRAME, 0x10000); mu.mem_map(RET, 0x1000)
    mu.mem_write(RET, b'\xf4')
    mu.reg_write(UC_X86_REG_CR0, mu.reg_read(UC_X86_REG_CR0) & ~0x4 | 0x2)  # no emulation, monitor coprocessor
    mu.reg_write(UC_X86_REG_CR4, mu.reg_read(UC_X86_REG_CR4) | 0x600)       # OSFXSR, OSXMMEXCPT
    bad = 0; pos = 0; verts = 0; stops = 0; kinds = {}
    for idx, (c, d) in enumerate(cases):
        mu.mem_write(CASE, c); mu.mem_write(DATA, d)
        sp = STACK + 0x100000 - 0x100 - 12  # the i386 ABI's stack at a call: 16-byte aligned before the return address is pushed
        mu.mem_write(sp, struct.pack('<IIIII', RET, CASE, DATA, kva, FRAME))
        mu.reg_write(UC_X86_REG_ESP, sp)
        try:
            mu.emu_start(entry, RET, count=40000000)
        except UcError as e:
            print('case %d: the emulator stopped: %s at %08X' % (idx, e, mu.reg_read(UC_X86_REG_EIP))); bad += 1; pos += len(d); continue
        got = bytes(mu.mem_read(DATA, len(d))); want = host[pos:pos + len(d)]; pos += len(d)
        w = struct.unpack('<%dI' % CASE_WORDS, c); n, mode, vs = w[0], w[1], w[2]
        ns = struct.unpack_from('<I', want, w[CASE_WORDS - 1])[0]
        verts += n; stops += ns; kinds[mode] = kinds.get(mode, 0) + 1
        if got != want:
            bad += 1
            if bad <= 8:
                o = w[CASE_WORDS - 2]; k = next(i for i in range(len(d)) if got[i] != want[i])
                print('case %d (mode %d, %d vertices of %d bytes, cm %d): first difference at data byte %d (store byte %d: vertex %d, byte %d): the DLL %02X, the host %02X'
                      % (idx, mode, n, vs, w[40], k, k - o, (k - o) // vs if k >= o else -1, (k - o) % vs if k >= o else -1, got[k], want[k]))
    print('%d cases (%d vertices; unlit %d, one infinite light %d, several %d, the general case %d, separate specular %d), %d stops for pow: %d different'
          % (len(cases), verts, kinds.get(0, 0), kinds.get(1, 0), kinds.get(2, 0), kinds.get(3, 0), kinds.get(4, 0), stops, bad))
    return (1 if bad else 0), host


if __name__ == '__main__':
    sys.exit(main())
