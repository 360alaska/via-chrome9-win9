"""Heavy checks of the .804 CPU DIB path, the compiled code under the memory-access hooks (hooks.py):
 1 the hooks see the accesses and catch a planted over-read;
 2 every 16-bit source value (65536 x 5-5-5 and 5-6-5 onto 32 bpp, 5-5-5 onto 16 bpp at 1:1 and enlarged), every 24-bit channel value;
 3 the widest rows: a 1920-wide screen, enlargements cut on both sides, 4096-wide sources and RLE rows, heights of 1, widths of 1;
 4 hostile headers and arguments at random: the call is either handed to DIBENG untouched (same arguments, the screen not written,
   the bitmap not read outside what its header names) or drawn exactly as the model draws it, inside its bounds;
 5 hostile RLE streams (garbage, truncated, deltas, runs past the row, sizes that lie);
 6 failing DPMI services (no descriptor, set-base and set-limit refused), a NULL device, a NULL PDEVICE of ours."""
import sys, struct, random, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import machine as M, world as Wd, refdib as R, test_dib as T, hooks as H
from layout import L
DRV = T.DRV; MAP = T.MAP
bad = 0
def fail(msg):
    global bad; bad += 1
    if bad < 40: print('FAIL', msg)

# ---- 1
T.PRE = H.pre; T.POST = H.post
seen = {}
def post_spy(c):
    seen['r'] = c['nread']; seen['w'] = c['nwrite']; return H.post(c)
T.POST = post_spy
T.case(32, 64, 48, 24, 0, 21, 13, 1, 1, 0, 0, 21, 13, 5, 7, None, 1)
print('1: hooks saw %d source reads, %d screen writes for a 21x13 24-bit DIB' % (seen['r'], seen['w']))
if seen['r'] < 21 * 13 or seen['w'] != 21 * 13: fail('hooks did not see the accesses')
def pre_shrunk(w, c):
    c = H.pre(w, c)
    if c['vis']: c['bytes'] = (c['bytes'][0], c['bytes'][1] - 1)   # pretend the last byte is not ours: must be reported
    return c
T.PRE = pre_shrunk; T.POST = H.post; f0 = T.fails
import io, contextlib
with contextlib.redirect_stdout(io.StringIO()): T.case(32, 64, 48, 24, 0, 21, 13, 1, 1, 0, 0, 21, 13, 5, 7, None, 1)
if T.fails != f0 + 1: fail('a planted over-read was not caught')
T.fails = f0; T.PRE = H.pre
print('   planted over-read caught')

# ---- 2 exhaustive values
def exhaustive(bpp, bt, comp, fmt16, kx):
    W, A = 256, 256 if bt == 16 else 3
    w = Wd.World(DRV, MAP, bpp, 512 if kx == 2 else 256, 520 if bt == 16 else 8); m = w.m
    stride = ((W * bt + 31) // 32) * 4
    if bt == 16: bits = b''.join(struct.pack('<H', v) for v in range(65536))
    else:
        rows = []
        for ch in range(3):
            row = bytearray()
            for v in range(256): px = [0x55, 0xAA, 0x33][:]; px[ch] = v; row += bytes(px)
            rows.append(bytes(row) + b'\0' * (stride - len(row)))
        bits = b''.join(rows)
    masks = None if comp == 0 else ((0x7C00, 0x3E0, 0x1F) if fmt16 == 1 else (0xF800, 0x7E0, 0x1F))
    info = w.bitmapinfo(W, -A, bt, comp=comp, masks=masks)
    m.set_desc(M.SEL_SRC, M.SRC_BASE, 0xFFFFF, 0x92); m.wr(M.SRC_BASE, bits)
    exp = bytearray(w.vram())
    R.draw(exp, w.pitch, bpp, w.W, w.H, dict(W=W, H=-A, bt=bt, fmt16=fmt16, pal=[], bits=bits, stride=stride), 0, 0, kx, kx, 0, 0, W, A, None)
    r = m.call(28, [(4, w.far_gdi(w.pdev)), (2, 0), (2, 0), (2, 0), (2, W * kx), (2, A * kx), (2, 0), (2, 0), (2, W), (2, A), (4, M.SEL_SRC << 16), (4, info), (4, 0), (4, 0x00CC0020), (4, 0), (4, 0), (4, 0)])
    if [e for e in m.events if e[0] == 'call'] or w.vram() != bytes(exp): fail('exhaustive bpp%d bt%d comp%d fmt%d k%d' % (bpp, bt, comp, fmt16, kx))
for a in ((32, 16, 0, 1, 1), (32, 16, 3, 1, 1), (32, 16, 3, 2, 1), (16, 16, 0, 1, 1), (16, 16, 0, 1, 2), (32, 16, 3, 2, 2), (32, 24, 0, 1, 1), (16, 24, 0, 1, 1), (16, 32, 0, 1, 1), (16, 24, 0, 1, 2)):
    exhaustive(*a)
print('2: every 16-bit value and every channel value: done')

# ---- 3 extremes
n0 = T.runs; seed = 9000
for bpp in (16, 32):
    cls = T.__dict__  # formats per depth
    fmts = [(24, 0, 1), (16, 0, 1)] + ([(16, 3, 2), (8, 0, 1), (4, 0, 1), (1, 0, 1)] if bpp == 32 else [(32, 0, 1)])
    for bt, comp, f16 in fmts:
        for (W, kx, dx, clip) in ((1920, 1, 0, None), (961, 2, -1, None), (1000, 2, -37, (3, 0, 1917, 4)), (700, 3, -101, None), (4096, 1, -2000, None), (4096, 1, 0, None),
                                  (1024, 2, -64, None), (1, 1, 1919, None), (1, 1920, 0, None), (3, 700, -91, None), (2047, 1, -60, (1, 0, 1919, 4))):
            for H_ in (1, -1, 3):
                seed += 1; A = abs(H_)
                T.case(bpp, 1920, 4, bt, comp, W, H_, kx, 1 if kx == 1 else (2 if A > 1 else 1), 0, 0, W, A, dx, 0, clip, seed, fmt16=f16, off=0x40, note='wide')
    # visible width over the enlargement buffers: must go to DIBENG untouched (a 2100-wide screen cannot exist; the path still must not overrun)
seed += 1
T.case(32, 2100, 2, 24, 0, 1050, 1, 2, 1, 0, 0, 1050, 1, 0, 0, None, seed, expect_draw=False, note='wider than the row buffers')
T.case(32, 2100, 2, 24, 0, 1024, 1, 2, 1, 0, 0, 1024, 1, 0, 0, None, seed, expect_draw=True, note='exactly the row buffers')
T.case(16, 2100, 2, 24, 0, 1024, 1, 2, 1, 0, 0, 1024, 1, 26, 0, None, seed, expect_draw=True, note='exactly the row buffers')
for bt, comp in ((8, 1), (4, 2)):
    for (W, kx, dx) in ((4096, 1, -2000), (4096, 1, 0), (1024, 2, -5), (4096, 2, -6200), (1, 1, 5), (2, 900, -3), (4095, 1, -4000)):
        for A in (1, 2, 9):
            seed += 1
            vis = dx + W * kx > 0 and dx < 1920
            T.case(32, 1920, 12, bt, comp, W, A, kx, 1, 0, 0, W, A, dx, 1, None, seed, expect_draw=vis, off=0x10, note='rle-wide')
print('3: %d extreme-size cases, %d failed so far' % (T.runs - n0, T.fails))

# ---- 4 hostile headers and arguments
rng = random.Random(8804)
Wv = [1, 2, 7, 31, 32, 33, 100, 640, 4096, 4097, 0, -1, 0x7FFFFFFF, 0x10005, -4096]
Hv = [1, -1, 2, -2, 13, -13, 100, -100, 480, -480, 4097, 0, -4097, -0x80000000, 0x7FFFFFFF]
drawn = fwd = 0
def fuzz_one(i):
    global drawn, fwd
    bpp = rng.choice((16, 32)); SW, SH = 96, 64
    w = Wd.World(DRV, MAP, bpp, SW, SH, seed=i); m = w.m
    hz = lambda: rng.random() < HOST   # each field is hostile with this chance
    bt = rng.choice((2, 0, 15, 12, 48)) if hz() else rng.choice((1, 4, 8, 16, 24, 32))
    comp = rng.choice((1, 2, 4, 0xFFFFFFFF, 3)) if hz() else (rng.choice((0, 3)) if bt in (16, 32) else 0)
    Wd_ = rng.choice(Wv) if hz() else rng.randint(1, 120)
    Hd = rng.choice(Hv) if hz() else rng.choice((1, 1, -1)) * rng.randint(1, 90)
    hsize = rng.choice((12, 39, 41, 0, 257, 0xFFFFFFFF, 64)) if hz() else rng.choice((40, 40, 40, 108, 124, 52, 56, 256))
    planes = rng.choice((0, 2)) if hz() else 1; clr = rng.choice((17, 255, 257, 0xFFFFFFFF, 0x10000, 3)) if hz() else rng.choice((0, 0, 0, 1, 2, 16, 256))
    masks = rng.choice(((0x1F, 0x7E0, 0xF800), (0, 0, 0), (0xF800, 0x7C0, 0x3F), (0xFF, 0xFF00, 0xFF0000))) if hz() else (rng.choice(((0x7C00, 0x3E0, 0x1F), (0xF800, 0x7E0, 0x1F))) if bt == 16 else (0xFF0000, 0xFF00, 0xFF))
    infoseg_end = rng.random() < 0.03
    raw = bytearray(struct.pack('<IiiHHIIiiII', hsize, Wd_, Hd, planes, bt & 0xFFFF, comp, rng.choice((0, 100, 0xFFFF, 0x10000)), 0, 0, clr, 0))
    raw += struct.pack('<III', *masks) + bytes(rng.getrandbits(8) for _ in range(0x500))
    if infoseg_end: io_ = 0x10000 - rng.choice((40, 44, 52, 60, 100)); m.wr(M.GDI_BASE + io_, raw[:0x10000 - io_])
    else: io_ = m.gdi_alloc(len(raw)); m.wr(M.GDI_BASE + io_, raw)
    info = w.far_gdi(io_)
    off = rng.choice((0, 0x10, 0x101, 0xFFF0, 0x8003))
    lim = rng.choice((0xFFFF, 0xFFFF, 0xFFFFF, 0xBFFFFF))
    m.set_desc(M.SEL_SRC, M.SRC_BASE, lim, 0x92)
    rb = random.Random(i); m.wr(M.SRC_BASE, bytes(rb.getrandbits(8) for _ in range(0x30000)))
    mode = 0 if rng.random() < 0.75 else 1
    A = abs(Hd) if abs(Hd) < 0x10000 else 1
    if mode == 0:
        vw = max(1, min(abs(Wd_), 300)); vh = max(1, min(A, 300)); sx = rng.randrange(vw); sy = rng.randrange(vh) if Hd > 0 else 0
        sw = rng.choice((0, 0xFFFF, 0x8000, vw + 1)) if hz() else rng.randint(1, vw - sx); sh = rng.choice((0, 0xFFFF, vh + 1)) if hz() else (rng.randint(1, vh - sy) if Hd > 0 else vh)
        kx = 0 if hz() else rng.choice((1, 1, 1, 2, 3)); ky = 0 if hz() else rng.choice((1, 1, 1, 2, 5))
        dw = (sw * kx if kx else sw + 1) & 0xFFFF; dh = (sh * ky if ky else sh + 3) & 0xFFFF
        if rng.random() < 0.05: dw = (-dw) & 0xFFFF
        if hz(): sx = rng.choice((0xFFFF, 4000)); 
        if hz(): sy = rng.choice((0xFFFF, 4000))
        dx = rng.choice((-200, 96, 32767, -32768)) if hz() else rng.randint(-40, 90); dy = rng.choice((-200, 64, 32767)) if hz() else rng.randint(-30, 60)
        rop = rng.choice((0x00660046, 0x00CC0021, 0x01CC0020)) if hz() else 0x00CC0020
        fget = 1 if rng.random() < 0.01 else 0
    else:
        dx = rng.choice((0, 5, -3, -200, 95, 96)); dy = rng.choice((0, 5, -3, -200, 63))
        iscan = 1 if hz() else 0; cscans = rng.choice((1, 0, (A + 1) & 0xFFFF)) if hz() else A & 0xFFFF
    clip = None
    if rng.random() < 0.6: clip = (rng.randint(-20, 60), rng.randint(-20, 40), rng.randint(-10, 120), rng.randint(-10, 90))
    clipf = w.rect(*clip) if clip else 0
    trans = w.far_gdi(m.gdi_alloc(16)) if rng.random() < 0.03 else 0
    bitsp = ((M.SEL_SRC << 16) | off) if rng.random() > 0.02 else 0
    if rng.random() < 0.02: info_arg = 0
    else: info_arg = info
    before = w.vram()
    # the reads: recorded, judged afterwards
    reads = []
    import unicorn as U
    h1 = m.u.hook_add(U.UC_HOOK_MEM_READ, lambda u, a, ad, sz, v, ud: reads.append((ad, sz)), begin=M.SRC_BASE, end=M.VRAM_BASE - 1)
    wr_bad = []
    h2 = m.u.hook_add(U.UC_HOOK_MEM_WRITE, lambda u, a, ad, sz, v, ud: wr_bad.append(ad), begin=M.SRC_BASE, end=M.VRAM_BASE - 1)
    h3 = m.u.hook_add(U.UC_HOOK_MEM_WRITE, lambda u, a, ad, sz, v, ud: wr_bad.append(ad), begin=M.GDI_BASE, end=M.GDI_BASE + 0xFFFF)
    if mode == 0:
        args = [(4, w.far_gdi(w.pdev)), (2, fget), (2, dx), (2, dy), (2, dw), (2, dh), (2, sx), (2, sy), (2, sw), (2, sh), (4, bitsp), (4, info_arg), (4, trans), (4, rop), (4, 0), (4, 0), (4, clipf)]
        name = 'DIB_StretchDIBits'; ordn = 28
    else:
        args = [(4, w.far_gdi(w.pdev)), (2, dx), (2, dy), (2, iscan), (2, cscans), (4, clipf), (4, 0), (4, bitsp), (4, info_arg), (4, trans)]
        name = 'DIB_DibToDevice'; ordn = 21
    tag = 'fuzz%d bpp%d bt%d comp%x %dx%d hs%x mode%d' % (i, bpp, bt, comp, Wd_, Hd, hsize, mode)
    try:
        ret = m.call(ordn, args)
    except Exception as e:
        fail('%s: fault / %s' % (tag, str(e)[:100])); return
    for h in (h1, h2, h3): m.u.hook_del(h)
    if wr_bad: fail('%s: wrote outside the screen at %x' % (tag, wr_bad[0]))
    if m.hi32: fail('%s: upper register halves' % tag)
    calls = [e for e in m.events if e[0] == 'call']
    if calls:
        fwd += 1
        if len(calls) != 1 or calls[0][1] != name: fail('%s: calls %s' % (tag, [c[1] for c in calls])); return
        if calls[0][2] != m.last_body: fail('%s: arguments changed on the way to DIBENG' % tag)
        if w.vram() != before: fail('%s: handed to DIBENG after writing the screen' % tag)
        if (ret & 0xFFFF) != 0x1234: fail('%s: DIBENG answer lost' % tag)
        if any(e[0] == 'vxd' and e[1] in (0x1112, 0x110D) for e in m.events): fail('%s: cursor exclusion taken and the call then handed on' % tag)
        if reads and not (comp in (1, 2)): fail('%s: bitmap read (%d reads) and then handed on' % (tag, len(reads)))
        if reads and comp in (1, 2):
            sz = struct.unpack_from('<I', raw, 20)[0]
            if any(not (M.SRC_BASE + off <= a and a + s <= M.SRC_BASE + off + sz) for a, s in reads): fail('%s: RLE read outside the stream' % tag)
        return
    # drawn (or a ROP path's VxD call)
    if any(e[0] == 'vxd' and e[1] == 0x1135 for e in m.events): return   # the staged ROP path: covered by the differential tests
    if mode == 0 and rop != 0x00CC0020 and not fget:   # the ROP path with nothing visible answers done and draws nothing
        if w.vram() != before: fail('%s: ROP path changed the screen without the VxD' % tag)
        return
    drawn += 1
    if mode == 0 and sw and sh and dw % sw == 0 and dh % sh == 0: kx, ky = dw // sw, dh // sh   # a 'not a multiple' pick that is one after all (sw 1)
    if mode == 1: sx, sy, sw, sh, kx, ky = 0, 0, Wd_, A, 1, 1
    try:
        assert 1 <= Wd_ <= 4096 and 1 <= A <= 4096 and bt in (1, 4, 8, 16, 24, 32) and kx >= 1 and ky >= 1 and mode in (0, 1) and planes == 1 and 40 <= hsize <= 256
        assert bitsp and info_arg and not (mode == 0 and (fget or rop != 0x00CC0020))
        stride = ((Wd_ * bt + 31) // 32) * 4
        n = (clr or (1 << bt)) if bt <= 8 else 0
        pal = list(struct.unpack_from('<%dI' % n, raw, hsize)) if n else []
        f16 = 0
        if bt == 16: f16 = 1 if (comp == 0 or masks == (0x7C00, 0x3E0, 0x1F)) else 2
        bits = m.rd(M.SRC_BASE + off, stride * A)
        dib = dict(W=Wd_, H=Hd, bt=bt, fmt16=f16, pal=pal, bits=bits, stride=stride, rle=None)
        if comp in (1, 2) and bt <= 8:
            sz = struct.unpack_from('<I', raw, 20)[0]; dib['rle'] = R.rle_decode(m.rd(M.SRC_BASE + off, sz), Wd_, A, bt); assert dib['rle'] is not None
        exp = bytearray(before)
        v = R.draw(exp, w.pitch, bpp, SW, SH, dib, T_s(dx), T_s(dy), kx, ky, sx, sy, sw, sh, clip)
    except Exception as e:
        fail('%s: drawn, but the model cannot (%s %s)' % (tag, type(e).__name__, str(e)[:60])); return
    if w.vram() != bytes(exp): fail('%s: drawn pixels differ from the model' % tag)
    want = sh if mode == 0 else A
    if (ret & 0xFFFF) != want: fail('%s: returned %d want %d' % (tag, ret & 0xFFFF, want))
    # reads inside the drawn pixels' bytes
    c = dict(dx=T_s(dx), dy=T_s(dy), sw=sw, sh=sh, kx=kx, ky=ky, clip=clip, SW=SW, SH=SH)
    vis = H.visible(c)
    if vis and dib['rle'] is None:
        l, t, r, b = vis; sy0 = A - sy - sh; rt0 = sy0 + (t - c['dy']) // ky; rt1 = sy0 + (b - 1 - c['dy']) // ky
        rows = (rt0, rt1) if Hd < 0 else (A - 1 - rt1, A - 1 - rt0)
        c0 = sx + (l - c['dx']) // kx; c1 = sx + (r - 1 - c['dx']) // kx; by = (c0 * bt // 8, ((c1 + 1) * bt + 7) // 8)
        lo_ = rows[0] * stride + by[0]; hi_ = rows[1] * stride + by[1]
        for a, s in reads:
            rel = a - (M.SRC_BASE + off); row, col = divmod(rel, stride)
            if s == 1 and lo_ <= rel < hi_ and ((rel - lo_) % 4096 == 0 or rel == hi_ - 1): continue   # the probe (.806B)
            if not (rows[0] <= row <= rows[1]) or col < by[0] or col + s > by[1]: fail('%s: read outside the drawn pixels (row %d byte %d)' % (tag, row, col)); break
def T_s(v): return v - 0x10000 if v > 32767 else v
N = 0
for HOST, cnt in ((0.0, 1500), (0.04, 4000), (0.15, 2500), (0.5, 1000)):
    d0, f0 = drawn, fwd
    for i in range(N, N + cnt): fuzz_one(i)
    N += cnt
    print('4: hostility %.2f: %d calls, %d drawn (checked against the model and the read bounds), %d handed to DIBENG untouched' % (HOST, cnt, drawn - d0, fwd - f0))

# ---- 5 hostile RLE streams
rng = random.Random(55); nr = nd = 0
for i in range(1500):
    bt = rng.choice((8, 4)); comp = 1 if bt == 8 else 2; W = rng.randint(1, 60); A = rng.randint(1, 12)
    w = Wd.World(DRV, MAP, 32, 96, 64, seed=i); m = w.m
    pal = [rng.getrandbits(24) for _ in range(1 << bt)]
    rows = [[rng.randrange(1 << bt) for _ in range(W)] for _ in range(A)]
    st = bytearray(T.rle_encode(rows, W, bt, rng)); kind = rng.randrange(9)
    if kind == 1: st = st[:rng.randrange(len(st))]                       # truncated
    elif kind == 2: p = rng.randrange(len(st)); st[p] = rng.getrandbits(8)  # one byte changed
    elif kind == 3: st = bytearray(rng.getrandbits(8) for _ in range(rng.randint(1, 400)))
    elif kind == 4: st = st[:-2] + b'\0\2\5\5' + b'\0\1'                    # a delta before the end
    elif kind == 5: st = st[:-2] + b'\0\0' + b'\0\1'                        # end of line, then end of bitmap
    elif kind == 6: st = st + bytes([200, 1])                               # data after the end
    elif kind == 7: st = st[:-2]                                            # no end marker
    size = len(st) if rng.random() < 0.8 else rng.choice((0, len(st) + 7, max(1, len(st) - 1), 0x10000, 0xFFFF))
    off = rng.choice((0x10, 0xFFF0 - min(len(st), 0xFF00), 0xFFFC)) & 0xFFFF
    m.set_desc(M.SEL_SRC, M.SRC_BASE, 0xFFFF, 0x92); m.wr(M.SRC_BASE, b'\x55' * 0x12000); m.wr(M.SRC_BASE + off, bytes(st))
    info = w.bitmapinfo(W, A, bt, comp=comp, sizeimage=size, pal=pal)
    kx = rng.choice((1, 2)); dx = rng.randint(-10, 50); dy = rng.randint(-5, 40)
    before = w.vram(); reads = []
    import unicorn as U
    h1 = m.u.hook_add(U.UC_HOOK_MEM_READ, lambda u, a, ad, sz, v, ud: reads.append((ad, sz)), begin=M.SRC_BASE, end=M.VRAM_BASE - 1)
    try: ret = m.call(28, [(4, w.far_gdi(w.pdev)), (2, 0), (2, dx), (2, dy), (2, W * kx), (2, A), (2, 0), (2, 0), (2, W), (2, A), (4, (M.SEL_SRC << 16) | off), (4, info), (4, 0), (4, 0x00CC0020), (4, 0), (4, 0), (4, 0)])
    except Exception as e: fail('rle%d kind%d: fault %s' % (i, kind, str(e)[:80])); continue
    m.u.hook_del(h1)
    lim_end = M.SRC_BASE + min(off + size, 0x10000)
    if any(a < M.SRC_BASE + off or a + s > lim_end for a, s in reads): fail('rle%d kind%d: read outside the stream / past the segment' % (i, kind))
    dec = R.rle_decode(m.rd(M.SRC_BASE + off, size), W, A, bt) if 0 < size <= 0xFFFF and off + size <= 0x10000 else None
    vis = dx + W * kx > 0 and dx < 96 and dy + A > 0 and dy < 64
    called = [e for e in m.events if e[0] == 'call']
    if dec is None or not vis:
        nr += 1
        if not called or w.vram() != before: fail('rle%d kind%d: a bad stream was drawn (size %d of %d)' % (i, kind, size, len(st)))
    else:
        nd += 1; exp = bytearray(before)
        R.draw(exp, w.pitch, 32, 96, 64, dict(W=W, H=A, bt=bt, pal=pal, bits=b'', stride=0, rle=dec), dx, dy, kx, 1, 0, 0, W, A, None)
        if called or w.vram() != bytes(exp): fail('rle%d kind%d: a good stream not drawn right' % (i, kind))
print('5: 1500 RLE streams: %d refused (handed on untouched), %d drawn exactly' % (nr, nd))

# ---- 6 failing services and NULL devices
def big_call(w, lim=0xFFFF):
    m = w.m; info = w.bitmapinfo(400, 300, 24); m.set_desc(M.SEL_SRC, M.SRC_BASE, lim, 0x92)
    return m.call(28, [(4, w.far_gdi(w.pdev)), (2, 0), (2, 0), (2, 0), (2, 400), (2, 300), (2, 0), (2, 0), (2, 400), (2, 300), (4, (M.SEL_SRC << 16) | 0x100), (4, info), (4, 0), (4, 0x00CC0020), (4, 0), (4, 0), (4, 0)])
for what in ('alloc', 'base', 'limit'):
    w = Wd.World(DRV, MAP, 32, 640, 64); m = w.m; before = w.vram()
    if what == 'alloc': m.dpmi_alloc_fail = True
    else:
        orig = m.dpmi
        def dp(orig=orig, m=m, what=what):
            import unicorn.x86_const as X
            ax = m.u.reg_read(X.UC_X86_REG_AX)
            if (what == 'base' and ax == 7) or (what == 'limit' and ax == 8): m.events.append(('dpmi', ax)); m.flag_cf(1); return
            return orig()
        m.dpmi = dp
    big_call(w)
    if [e[1] for e in m.events if e[0] == 'call'] != ['DIB_StretchDIBits'] or w.vram() != before: fail('DPMI %s failure not handed to DIBENG untouched' % what)
    if what == 'alloc':
        m.dpmi_alloc_fail = False; m.events.clear(); big_call(w)   # the failure is remembered: no second allocation, still DIBENG
        if any(e[0] == 'dpmi' and e[1] == 0 for e in m.events) or [e[1] for e in m.events if e[0] == 'call'] != ['DIB_StretchDIBits']: fail('a failed descriptor allocation tried again / not handed on')
# NULL destination, and our own PDEVICE pointer NULL, through every hook, with the captures armed
for arm in (0, 1, 4, 5):
    for nullown in (0, 1):
        w = Wd.World(DRV, MAP, 32, 64, 48); m = w.m
        if arm:
            o = m.gdi_alloc(16); m.wr(M.GDI_BASE + o, struct.pack('<IIII', 16, 0x31485856, arm, 0)); m.call(3, [(4, w.far_gdi(w.pdev)), (2, 0x8F72), (4, w.far_gdi(o)), (4, 0)])
        if nullown: m.wr32(m.sym('_lpDriverPDevice'), 0)
        info = w.bitmapinfo(8, 8, 24); dm = w.drawmode(); rc = w.rect(0, 0, 10, 10); pts = w.points([(1, 1), (5, 5)])
        calls = [(1, [(4, 0), (2, 1), (2, 1), (4, 0), (2, 0), (2, 0), (2, 4), (2, 4), (4, 0x00F00021), (4, 0), (4, dm)]),
                 (27, [(4, 0), (2, 1), (2, 1), (2, 4), (2, 4), (4, 0), (2, 0), (2, 0), (2, 4), (2, 4), (4, 0x00CC0020), (4, 0), (4, dm), (4, rc)]),
                 (28, [(4, 0), (2, 0), (2, 1), (2, 1), (2, 8), (2, 8), (2, 0), (2, 0), (2, 8), (2, 8), (4, M.SEL_SRC << 16), (4, info), (4, 0), (4, 0x00CC0020), (4, 0), (4, 0), (4, 0)]),
                 (21, [(4, 0), (2, 1), (2, 1), (2, 0), (2, 8), (4, 0), (4, 0), (4, M.SEL_SRC << 16), (4, info), (4, 0)]),
                 (14, [(4, 0), (2, 1), (2, 1), (4, rc), (4, 0), (2, 0), (4, 0), (4, dm), (4, 0), (4, 0), (4, rc), (2, 2)]),
                 (8, [(4, 0), (2, 18), (2, 2), (4, pts), (4, w.pen(1)), (4, 0), (4, dm), (4, 0)]),
                 (92, [(4, rc), (2, 0)]), (92, [(4, 0), (2, 2)])]
        for ordn, a in calls:
            try: m.call(ordn, a)
            except Exception as e: fail('NULL device: ordinal %d arm %d own-null %d: %s' % (ordn, arm, nullown, str(e)[:70]))
print('6: failing DPMI services and NULL devices: done')
print('HEAVY: %d failures (test_dib cases under hooks: %d run, %d failed)' % (bad + T.fails, T.runs, T.fails))
sys.exit(1 if bad + T.fails else 0)
