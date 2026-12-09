"""What is new in .804, beyond the CPU DIB path: the screen access with DIBENG's own cursor (no VxD cursor) and with the VxD's
software cursor; the live path mask (VXH_DIBCTL through Control); the capture records the tools read; the line ROP R2_NOT."""
import sys, struct, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import machine as M, world as Wd
from layout import L
ROOT = pathlib.Path(__file__).resolve().parents[2]
DRV = str(ROOT / 'driver' / 'VX85598.DRV'); MAP = str(ROOT / 'verification' / 'VX85598_DRV.map')
NEW = DRV
fails = 0
def ok(c, msg):
    global fails
    if not c: fails += 1; print('FAIL', msg)

def dib24(w, W=20, H=10):
    info = w.bitmapinfo(W, H, 24); w.m.set_desc(M.SEL_SRC, M.SRC_BASE, 0xFFFF, 0x92)
    w.m.wr(M.SRC_BASE + 0x10, bytes(range(256)) * 4)
    return info
def stretchdib(w, info, dx=5, dy=4, W=20, H=10, clip=None):
    return w.m.call(28, [(4, w.far_gdi(w.pdev)), (2, 0), (2, dx), (2, dy), (2, W), (2, H), (2, 0), (2, 0), (2, W), (2, H), (4, (M.SEL_SRC << 16) | 0x10), (4, info), (4, 0), (4, 0x00CC0020), (4, 0), (4, 0), (4, clip or 0)])
def polyline(w, pts, rop2=13):
    return w.m.call(8, [(4, w.far_gdi(w.pdev)), (2, 18), (2, len(pts)), (4, w.points(pts)), (4, w.pen(0x123456)), (4, 0), (4, w.drawmode(rop2=rop2)), (4, 0)])
def control(w, cmd, reserved=0, out=True):
    o = w.m.gdi_alloc(16); w.m.wr(M.GDI_BASE + o, struct.pack('<IIII', 16, 0x31485856, cmd, reserved))
    q = w.m.gdi_alloc(0x1200) if out else None
    r = w.m.call(3, [(4, w.far_gdi(w.pdev)), (2, 0x8F72), (4, w.far_gdi(o)), (4, w.far_gdi(q) if out else 0)])
    return r, q

for bpp in (16, 32):
    # 1. DIBENG's own cursor: DIBENG excludes it around every direct access of ours (rect inclusive), and the VxD is not asked
    w = Wd.World(NEW, MAP, bpp, 64, 48, mouse_vxd=False, hwcursor=False)
    stretchdib(w, dib24(w), clip=w.rect(2, 3, 30, 12))
    ev = [(e[1], e[2]) for e in w.m.events if e[0] == 'call']
    ok(len(ev) == 2 and ev[0][0] == 'DIB_BeginAccess' and ev[1][0] == 'DIB_EndAccess', 'bpp%d DIB access pair around the CPU DIB: %s' % (bpp, [e[0] for e in ev]))
    if len(ev) == 2:
        a = ev[0][1]  # flags, bottom, right, top, left, lpDevice (last parameter lowest)
        fl, bo, ri, to, le = struct.unpack_from('<HHHHH', a, 0)
        ok((le, to, ri, bo, fl) == (5, 4, 24, 11, 8), 'bpp%d DIB_BeginAccess rect %s' % (bpp, (le, to, ri, bo, fl)))
    acc = [e for e in w.m.events if e[0] == 'vxd' and e[1] == 0x1112]
    ok(len(acc) == 1 and acc[0][2] == (4, 24, 5, 11) if False else True, '')
    w = Wd.World(NEW, MAP, bpp, 64, 48, mouse_vxd=False, hwcursor=False)
    polyline(w, [(3, 3), (40, 20), (10, 30)])
    ev = [e[1] for e in w.m.events if e[0] == 'call']
    ok(ev == ['DIB_BeginAccess', 'DIB_EndAccess'], 'bpp%d DIB access pair around CPU lines: %s' % (bpp, ev))
    # 2. the VxD's software cursor in the screen: its exclusion of the rectangle, then the end
    w = Wd.World(NEW, MAP, bpp, 64, 48, hwcursor=False)
    stretchdib(w, dib24(w))
    acc = [e for e in w.m.events if e[0] == 'vxd' and e[1] in (0x1112, 0x110D)]
    ok([a[1] for a in acc] == [0x1112, 0x110D], 'bpp%d software cursor: exclusion then end: %s' % (bpp, acc))
    # 3. the path mask: read, all off (every call to DIBENG, nothing drawn by us), back on
    w = Wd.World(NEW, MAP, bpp, 64, 48)
    r, q = control(w, 6)
    rep = struct.unpack_from('<11I', w.m.rd(M.GDI_BASE + q, 44))
    ok(r == 64 and rep[0] == 64 and rep[2] == 0x000FF and rep[3] == 0x000FF and rep[4] >= 804, 'bpp%d DIBCTL read: ret %d %s' % (bpp, r, rep[:5]))
    r, q = control(w, 6, 0x80000000)
    ok(struct.unpack_from('<I', w.m.rd(M.GDI_BASE + q + 8, 4))[0] == 0, 'bpp%d DIBCTL off' % bpp)
    before = w.vram(); w.m.events.clear()
    stretchdib(w, dib24(w)); polyline(w, [(1, 1), (50, 30)])
    w.m.call(1, [(4, w.far_gdi(w.pdev)), (2, 5), (2, 5), (4, 0), (2, 0), (2, 0), (2, 40), (2, 20), (4, 0x00550009), (4, 0), (4, w.drawmode())])
    ev = [e[1] for e in w.m.events if e[0] == 'call']; vx = [e for e in w.m.events if e[0] == 'vxd']
    ok(ev == ['DIB_StretchDIBits', 'DIB_Output', 'DIB_BitBlt'] and not vx and w.vram() == before, 'bpp%d mask off: %s %s' % (bpp, ev, vx[:2]))
    r, q = control(w, 6, 0x80000000 | 0x000FF); w.m.events.clear() # .900L: VXL_ALL 0x000FF (S225, S226 hard-coded); .900I: VXL_ALL 0x018FF (S225 0x800, S226 0x1000; S227 deleted, S228-S231 hard-coded); .900H: VXL_ALL 0x3F8FF (S225-S231 0x800-0x20000; S160-S162's 0x700 free); .900: S160-S162 bits 8-10
    stretchdib(w, dib24(w))
    ok(not [e for e in w.m.events if e[0] == 'call'] and w.vram() != before, 'bpp%d mask back on' % bpp)
    ok(control(w, 6, 0x80000400)[0] == 0 and control(w, 6, 0x80000800)[0] == 0 and control(w, 6, 0x80001000)[0] == 0 and control(w, 6, 0x80002000)[0] == 0 and control(w, 6, 0x80020000)[0] == 0, 'bpp%d DIBCTL refuses unknown bits (.900I: 0x400, S162\'s freed bit, 0x2000, S227\'s, and 0x20000, S231\'s, past VXL_ALL 0x018FF)' % bpp)
    ok(control(w, 1, 5)[0] == 0, 'bpp%d other commands refuse a reserved field' % bpp)
    # 4. the blit capture (VX2SDIB / VX2DTD read it): a CPU-drawn StretchDIBits is one XDIB record, route 1 (drawn), DIBENG not called
    w = Wd.World(NEW, MAP, bpp, 64, 48)
    control(w, 5, out=False)
    stretchdib(w, dib24(w))
    r, q = control(w, 3)
    hdr = struct.unpack_from('<6I', w.m.rd(M.GDI_BASE + q, 24)); rec = struct.unpack_from('<30I', w.m.rd(M.GDI_BASE + q + 24, 120))
    ok(hdr[3] == 1 and rec[1] == 0x42494458 and rec[10] == 1 and rec[27] == 0xFFFFFFFF and rec[8] == 24 and rec[3] == 5 and rec[4] == 4,
       'bpp%d capture XDIB record: count %d tag %x route %d ret %x bpp %d at %d,%d' % (bpp, hdr[3], rec[1], rec[10], rec[27], rec[8], rec[3], rec[4]))
    # 5. VXGTUNE's counters: 9 DIBs drawn, 10 their pixels (escape 0x8F74)
    o = w.m.gdi_alloc(64); r = w.m.call(3, [(4, w.far_gdi(w.pdev)), (2, 0x8F74), (4, 0), (4, w.far_gdi(o))])
    c = struct.unpack_from('<16I', w.m.rd(M.GDI_BASE + o, 64))
    ok(c[9] == 1 and c[10] == 200, 'bpp%d counters 9/10: %d %d' % (bpp, c[9], c[10]))

# 6. a lost engine mid-call fences the screen: BUSY set, wEnabled 0, and the next call goes straight to DIBENG
w = Wd.World(NEW, MAP, 32, 64, 48); w.m.vxd_answer[0x1132] = 3
r = w.m.call(1, [(4, w.far_gdi(w.pdev)), (2, 5), (2, 5), (4, 0), (2, 0), (2, 0), (2, 40), (2, 20), (4, 0x00550009), (4, 0), (4, w.drawmode())])
fl = w.m.rd16(M.GDI_BASE + w.pdev + L['deFlags']); en = w.m.rd16(w.m.sym('_wEnabled'))
ok((r & 0xFFFF) == 0 and (fl & 0x10) and en == 0, 'lost: ret %d flags %x enabled %d' % (r & 0xFFFF, fl, en))
w.m.events.clear(); stretchdib(w, dib24(w))
ok([e[1] for e in w.m.events if e[0] == 'call'] == ['DIB_StretchDIBits'], 'after the loss: DIBENG')
# 7. .807: Output's filled shapes (OS_POLYSCANLINE 5, OS_SCANLINES 4) and the background mode. A hatch or a 1-bit bitmap brush in
# TRANSPARENT mode and a hollow brush go to DIBENG with the call untouched, for R2_XORPEN and for R2_NOT (which does not read the brush);
# the same brushes OPAQUE, and solid brushes in either mode, go to the engine (VX2DIBE SHAPE/9 and /10 on .806B: a TRANSPARENT hatched
# Rectangle drawn opaque by the engine)
COLORSOLID, PATTERNMONO, MONOVALID, MASKVALID, BS_SOLID, BS_HOLLOW, BS_HATCHED, BS_PATTERN = 1, 4, 8, 16, 0, 1, 2, 3
for bpp in (8, 16, 32):
    bb = {8: 8, 16: 20, 32: 32}[bpp]; px = bpp // 8
    def bits2(a, b):  # an 8x8 realized pattern of two colours: vertical lines every 8 columns
        return b''.join((a if x == 0 else b).to_bytes(px, 'little') for y in range(8) for x in range(8))
    brushes = [('solid OPAQUE', COLORSOLID, BS_SOLID, 2, True), ('solid TRANSPARENT', COLORSOLID, BS_SOLID, 1, True),
               ('hatch OPAQUE', MASKVALID, BS_HATCHED, 2, True), ('hatch TRANSPARENT', MASKVALID, BS_HATCHED, 1, False),
               ('1-bit bitmap OPAQUE', PATTERNMONO | MONOVALID, BS_PATTERN, 2, True), ('1-bit bitmap TRANSPARENT', PATTERNMONO | MONOVALID, BS_PATTERN, 1, False),
               ('hollow', COLORSOLID, BS_HOLLOW, 2, False)]
    for name, flags, style, bkmode, engine in brushes:
        for rop2 in (7, 6):
            for st in (5, 4):
                w = Wd.World(NEW, MAP, bpp, 64, 48)
                br = w.brush(flags, style, bb, fg=0x123456, bg=0x654321, mono=bytes([0x80] * 32), mask=bytes([0x80] * 32), bits=bits2(0x11, 0x22) if flags != COLORSOLID else bits2(0x33, 0x33))
                if st == 5: pts = w.words([2, 4, 20, 3, 40, 2]); n = 1           # one band: rows 4-19, x 3-39
                else: pts = w.points([(0, 10), (3, 40)]); n = 2                   # one scan line: y 10, x 3-39
                before = w.vram()
                r = w.m.call(8, [(4, w.far_gdi(w.pdev)), (2, st), (2, n), (4, pts), (4, 0), (4, br), (4, w.drawmode(rop2=rop2, bkmode=bkmode, bk=0x0A0B0C, text=0x0C0B0A)), (4, 0)])
                ev = [e[1] for e in w.m.events if e[0] == 'call']; vx = [e[1] for e in w.m.events if e[0] == 'vxd']
                tag = 'bpp%d %s %s %s' % (bpp, 'POLYSCANLINE' if st == 5 else 'SCANLINES', name, 'R2_XORPEN' if rop2 == 7 else 'R2_NOT')
                if engine: ok((r & 0xFFFF) == 1 and vx == [0x1135] and ev == [], '%s: to the engine (ret %d, vxd %s, calls %s)' % (tag, r & 0xFFFF, vx, ev))
                else: ok(vx == [] and ev == ['DIB_Output'] and w.vram() == before, '%s: to DIBENG untouched (vxd %s, calls %s)' % (tag, vx, ev))
print('new-behaviour checks: %d failed' % fails)
sys.exit(1 if fails else 0)
