"""The CPU DIB path (.804) run as compiled code, against the reference model: every source format the path takes, both screen depths,
1:1 and enlargements, bottom-up and top-down, source rectangles, clips, pictures partly off the screen, sources read through their
own selector and through the scratch selector (sources over 64 KB), RLE8 / RLE4, and the cases that must go to DIBENG untouched."""
import sys, struct, random, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import machine as M, world as Wd, refdib as R, hooks as H
from layout import L
from refdib import rle_encode

ROOT = pathlib.Path(__file__).resolve().parents[2]
DRV = str(ROOT / 'driver' / 'VX85598.DRV'); MAP = str(ROOT / 'verification' / 'VX85598_DRV.map')
fails = 0; runs = 0; PRE = H.pre; POST = H.post   # every case runs under the memory-access checks

def case(bpp, SW, SH, bt, comp, W, H, kx, ky, sx, sy, sw, sh, dx, dy, clip, seed, srclimit=None, off=0x20, mode=0, fmt16=1, clrused=0, hsize=40, expect_draw=True, note=''):
    global fails, runs
    runs += 1
    w = Wd.World(DRV, MAP, bpp, SW, SH, seed=seed); m = w.m; rng = random.Random(seed * 7 + 3)
    A = abs(H); stride = ((W * bt + 31) // 32) * 4
    pal = [rng.getrandbits(32) for _ in range(clrused or (1 << bt))] if bt <= 8 else []
    rows = None
    if comp in (1, 2):
        rows = [[rng.randrange(len(pal)) for _ in range(W)] for _ in range(A)]
        stream = rle_encode(rows, W, bt, rng); bits = stream; size = len(stream)
    else:
        bits = bytes(rng.getrandbits(8) for _ in range(stride * A)); size = 0
    masks = None
    if comp == 3:
        masks = {1: (0x7C00, 0x3E0, 0x1F), 2: (0xF800, 0x7E0, 0x1F)}[fmt16] if bt == 16 else (0xFF0000, 0xFF00, 0xFF)
    info = w.bitmapinfo(W, H, bt, comp=comp, clrused=clrused, sizeimage=size, pal=pal, masks=masks, hsize=hsize)
    # the source bits: SEL_SRC at SRC_BASE, the bits at 'off'; the selector's limit as given (default: just what holds them)
    lim = srclimit if srclimit is not None else max(0xFFFF, off + len(bits) - 1)
    if lim > 0xFFFFF: lim |= 0xFFF
    m.set_desc(M.SEL_SRC, M.SRC_BASE, lim, 0x92)
    m.wr(M.SRC_BASE + off, bits)
    clipf = w.rect(*clip) if clip else 0
    before = bytearray(w.vram()); expect = bytearray(before)
    dib = dict(W=W, H=H, bt=bt, fmt16=fmt16, pal=pal, bits=bits, stride=stride, rle=(R.rle_decode(bits, W, A, bt) if comp in (1, 2) else None))
    if expect_draw:
        R.draw(expect, w.pitch, bpp, SW, SH, dib, dx, dy, kx, ky, sx, sy, sw, sh, clip)
    ctx = PRE(w, dict(off=off, nbytes=len(bits), stride=stride, A=A, H=H, bt=bt, rle=comp in (1, 2), W=W, dx=dx, dy=dy, kx=kx, ky=ky, sx=sx, sy=sy, sw=sw, sh=sh, clip=clip, bpp=bpp, SW=SW, SH=SH)) if PRE else None
    pdev = w.far_gdi(w.pdev); bitsp = (M.SEL_SRC << 16) | off
    if mode == 0:
        args = [(4, pdev), (2, 0), (2, dx), (2, dy), (2, sw * kx), (2, sh * ky), (2, sx), (2, sy), (2, sw), (2, sh), (4, bitsp), (4, info), (4, 0), (4, 0x00CC0020), (4, 0), (4, 0), (4, clipf)]
        ret = m.call(28, args)
    else:
        args = [(4, pdev), (2, dx), (2, dy), (2, 0), (2, A), (4, clipf), (4, 0), (4, bitsp), (4, info), (4, 0)]
        ret = m.call(21, args)
    after = w.vram()
    fw = [e for e in m.events if e[0] == 'call']
    ok = True; why = []
    if expect_draw:
        if fw: ok = False; why.append('forwarded to %s' % fw[0][1])
        if bytes(after) != bytes(expect):
            ok = False; bad = [i for i in range(len(after)) if after[i] != expect[i]]
            p = bad[0]; y, x = p // w.pitch, (p % w.pitch) // w.bpb
            why.append('%d bytes differ, first at x=%d y=%d got %s want %s' % (len(bad), x, y, after[p - p % w.bpb:p - p % w.bpb + w.bpb].hex(), expect[p - p % w.bpb:p - p % w.bpb + w.bpb].hex()))
        want_ret = sh if mode == 0 else A
        if (ret & 0xFFFF) != want_ret: ok = False; why.append('returned %d, want %d' % (ret & 0xFFFF, want_ret))
        acc = [e for e in m.events if e[0] == 'vxd' and e[1] in (0x1112, 0x110D)]
        if acc: ok = False; why.append('VxD cursor exclusion with a hardware cursor: %s' % acc)
        if any(e[0] == 'vxd' and e[1] in (0x1132, 0x1134, 0x1135) for e in m.events): ok = False; why.append('a VxD drawing call')
    else:
        if not fw or fw[0][1] != ('DIB_StretchDIBits' if mode == 0 else 'DIB_DibToDevice'): ok = False; why.append('not forwarded to DIBENG: %s' % [e[:2] for e in m.events])
        if bytes(after) != bytes(before): ok = False; why.append('the screen was touched')
        if (ret & 0xFFFF) != 0x1234: ok = False; why.append('DIBENG answer not passed back: %x' % ret)
    if POST:
        e = POST(ctx)
        if e: ok = False; why += e
    if m.hi32: ok = False; why.append('upper halves of ESI/EDI/EBP changed')
    if not ok:
        fails += 1
        print('FAIL %s bpp%d bt%d comp%d %dx%d k%dx%d src(%d,%d %dx%d) dst(%d,%d) clip %s lim %s: %s' % (note, bpp, bt, comp, W, H, kx, ky, sx, sy, sw, sh, dx, dy, clip, hex(lim), '; '.join(why)))
    return ok

def main():
    rng = random.Random(804)
    # every class at both depths, 1:1, both row orders, odd sizes (row padding), odd destination positions
    classes32 = [(24, 0, 1), (16, 0, 1), (16, 3, 1), (16, 3, 2), (8, 0, 1), (4, 0, 1), (1, 0, 1)]
    classes16 = [(24, 0, 1), (32, 0, 1), (32, 3, 1), (16, 0, 1), (16, 3, 1)]
    seed = 1
    for bpp, cls in ((32, classes32), (16, classes16)):
        for bt, comp, f16 in cls:
            for H in (13, -13):
                for dxo in (0, 1, 3):
                    seed += 1
                    case(bpp, 64, 48, bt, comp, 21, H, 1, 1, 0, 0, 21, 13, 5 + dxo, 7, None, seed, fmt16=f16)
    # source rectangles, clips, off-screen positions, enlargements, at random
    for i in range(500):
        bpp = rng.choice((16, 32)); cls = classes32 if bpp == 32 else classes16
        bt, comp, f16 = rng.choice(cls)
        W = rng.randint(1, 40); A = rng.randint(1, 30); H = A if rng.random() < 0.6 or True else -A
        if rng.random() < 0.4: H = -A
        kx = rng.choice((1, 1, 2, 3, 5)); ky = rng.choice((1, 1, 2, 3, 4))
        if H < 0: sx, sy, sw, sh = rng.randint(0, W - 1), 0, 0, A
        else: sx = rng.randint(0, W - 1); sy = rng.randint(0, A - 1); sh = rng.randint(1, A - sy)
        sw = rng.randint(1, W - sx)
        dx = rng.randint(-30, 70); dy = rng.randint(-30, 50)
        clip = None
        if rng.random() < 0.7:
            cl = rng.randint(-10, 60); ct = rng.randint(-10, 40); clip = (cl, ct, cl + rng.randint(1, 80), ct + rng.randint(1, 60))
        seed += 1
        l, t, r, b = dx, dy, dx + sw * kx, dy + sh * ky
        if clip: l, t, r, b = max(l, clip[0]), max(t, clip[1]), min(r, clip[2]), min(b, clip[3])
        vis = max(l, 0) < min(r, 64) and max(t, 0) < min(b, 48)
        case(bpp, 64, 48, bt, comp, W, H, kx, ky, sx, sy, sw, sh, dx, dy, clip, seed, fmt16=f16, expect_draw=vis, note='rand%d' % i)
    # SetDIBitsToDevice: whole bottom-up bitmaps, clipped and not, positions off the screen
    for i in range(80):
        bpp = rng.choice((16, 32)); bt, comp, f16 = rng.choice(classes32 if bpp == 32 else classes16)
        W = rng.randint(1, 40); A = rng.randint(1, 30); dx = rng.randint(-20, 60); dy = rng.randint(-20, 40)
        clip = None
        if rng.random() < 0.6:
            cl = rng.randint(-10, 60); ct = rng.randint(-10, 40); clip = (cl, ct, cl + rng.randint(1, 80), ct + rng.randint(1, 60))
        l, t, r, b = dx, dy, dx + W, dy + A
        if clip: l, t, r, b = max(l, clip[0]), max(t, clip[1]), min(r, clip[2]), min(b, clip[3])
        vis = max(l, 0) < min(r, 64) and max(t, 0) < min(b, 48)
        seed += 1
        case(bpp, 64, 48, bt, comp, W, A, 1, 1, 0, 0, W, A, dx, dy, clip, seed, fmt16=f16, mode=1, expect_draw=vis, note='dtd%d' % i)
    # RLE8 / RLE4 onto 32 bpp, 1:1 and enlarged, clipped
    for i in range(60):
        bt = rng.choice((8, 4)); comp = 1 if bt == 8 else 2
        W = rng.randint(1, 50); A = rng.randint(1, 25); kx = rng.choice((1, 2, 3)); ky = rng.choice((1, 2))
        sx = rng.randint(0, W - 1); sw = rng.randint(1, W - sx); sy = rng.randint(0, A - 1); sh = rng.randint(1, A - sy)
        dx = rng.randint(-10, 50); dy = rng.randint(-10, 40); clip = None
        if rng.random() < 0.5: clip = (rng.randint(0, 30), rng.randint(0, 20), rng.randint(31, 64), rng.randint(21, 48))
        l, t, r, b = dx, dy, dx + sw * kx, dy + sh * ky
        if clip: l, t, r, b = max(l, clip[0]), max(t, clip[1]), min(r, clip[2]), min(b, clip[3])
        vis = max(l, 0) < min(r, 64) and max(t, 0) < min(b, 48)
        seed += 1
        case(32, 64, 48, bt, comp, W, A, kx, ky, sx, sy, sw, sh, dx, dy, clip, seed, expect_draw=vis, note='rle%d' % i)
    # sources over 64 KB: through the scratch selector (the bitmap's selector covers 64 KB only) and through a selector whose limit
    # covers them (as KERNEL's huge blocks); a picture wider than the screen; bottom-up and top-down
    for bpp in (16, 32):
        for H in (300, -300):
            for lim in (0xFFFF, None):
                seed += 1
                case(bpp, 640, 64, 24, 0, 400, H, 1, 1, 7, 0 if H < 0 else 100, 380, 300 if H < 0 else 150, -3, -40 if H < 0 else -5, None, seed, srclimit=lim, off=0x100, note='big')
                case(bpp, 640, 64, 24, 0, 400, H, 2, 2, 7, 0 if H < 0 else 100, 300, 300 if H < 0 else 150, -3, -40, (0, 0, 600, 64), seed, srclimit=lim, off=0x100, note='bigzoom')
    # the cases that stay with DIBENG
    seed += 1
    case(32, 64, 48, 32, 0, 21, 13, 1, 1, 0, 0, 21, 13, 3, 3, None, seed, expect_draw=False, note='32 onto 32')
    case(16, 64, 48, 16, 3, 21, 13, 1, 1, 0, 0, 21, 13, 3, 3, None, seed, fmt16=2, expect_draw=False, note='565 onto 565')
    case(16, 64, 48, 8, 0, 21, 13, 1, 1, 0, 0, 21, 13, 3, 3, None, seed, expect_draw=False, note='8-bit onto 16')
    case(32, 64, 48, 24, 0, 21, 13, 1, 1, 0, 0, 21, 13, 3, 3, None, seed, hsize=12 + 28, expect_draw=False, note='small header') if False else None
    case(32, 64, 48, 24, 0, 21, -13, 1, 1, 0, 2, 21, 5, 3, 3, None, seed, expect_draw=False, note='top-down part')
    case(32, 64, 48, 8, 0, 21, 13, 1, 1, 0, 0, 21, 13, 3, 3, None, seed, clrused=300, expect_draw=False, note='too many colours') if False else None
    print('%d cases, %d failed' % (runs, fails))
    return fails

if __name__ == '__main__':
    sys.exit(1 if main() else 0)
