"""A screen for the driver under test: the PDEVICE, FBHDA (with the VxD's published GDI options and thresholds), the driver's
globals, a VRAM filled with a known pattern, and helpers that build GDI objects (BITMAPINFO, brushes, draw modes, pens, rects)."""
import struct, random
import machine as M
from layout import L

TYPE_DIBENG = 0x5250
VRAM, BUSY, FIVE6FIVE, MINIDRIVER, SELECTEDDIB = 0x8000, 0x0010, 0x0040, 0x0001, 0x0004

class World:
    def __init__(self, drv, mapf, bpp, W, H, seed=1, hwcursor=True, cpuline=True, mouse_vxd=True):
        m = self.m = M.Machine(drv, mapf); m.dibeng_result = {}
        self.bpp, self.W, self.H = bpp, W, H
        self.pitch = ((W * bpp // 8) + 15) & ~15
        self.bpb = bpp // 8
        # the screen PDEVICE
        self.pdev = m.gdi_alloc(L['sizeof_DIBENGINE'] + 16)
        a = M.GDI_BASE + self.pdev
        m.wr16(a + L['deType'], TYPE_DIBENG); m.wr16(a + L['deWidth'], W); m.wr16(a + L['deHeight'], H); m.wr16(a + L['deWidthBytes'], self.pitch)
        m.wr(a + L['dePlanes'], bytes([1, bpp])); m.wr32(a + L['deDeltaScan'], self.pitch); m.wr32(a + L['deBitsOffset'], 0)
        m.wr16(a + L['deBitsSelector'], M.SEL_VRAM); m.wr16(a + L['deFlags'], VRAM | MINIDRIVER | (FIVE6FIVE if bpp == 16 else 0)); m.wr16(a + L['deVersion'], 0x400)
        m.gdi_base_used = m.gdi_next
        # FBHDA
        h = M.HDA_BASE
        m.wr32(h + L['h_width'], W); m.wr32(h + L['h_height'], H); m.wr32(h + L['h_bpp'], bpp); m.wr32(h + L['h_pitch'], self.pitch); m.wr32(h + L['h_surface'], 0)
        feat = 0x8000 | (1 if cpuline else 0) | 2 | ((368 // 16) << 2) | ((112 // 16) << 8)
        m.wr32(h + L['h_rem3'], feat << 16)
        m.wr32(h + L['h_rem4'], (0x4355 << 16) | (1 if hwcursor else 2))
        m.wr32(h + L['h_res0'], 0x56580002); m.wr32(h + L['h_res1'], 2304); m.wr32(h + L['h_res2'], 32); m.wr32(h + L['h_res3'], 256); m.wr32(h + L['h_rem2'], 256)
        # the driver's globals
        d = m.sym
        m.wr32(d('_lpDriverPDevice'), (M.SEL_GDI << 16) | self.pdev)
        m.wr16(d('_wEnabled'), 1); m.wr16(d('_wBpp'), bpp); m.wr16(d('_wScreenX'), W); m.wr16(d('_wScreenY'), H)
        m.wr32(d('_hda'), (M.SEL_HDA << 16) | 0); m.wr16(d('_mouse_vxd'), 1 if mouse_vxd else 0)
        self.rng = random.Random(seed)
        self.fill_vram()
    def fill_vram(self):
        r = self.rng; n = self.pitch * self.H
        self.m.wr(M.VRAM_BASE, bytes(r.getrandbits(8) for _ in range(n)))
    def vram(self): return self.m.rd(M.VRAM_BASE, self.pitch * self.H)
    def far_gdi(self, off): return (M.SEL_GDI << 16) | off
    def rect(self, l, t, r, b):
        o = self.m.gdi_alloc(8); self.m.wr(M.GDI_BASE + o, struct.pack('<hhhh', l, t, r, b)); return self.far_gdi(o)
    def drawmode(self, rop2=13, bkmode=2, bk=0, text=0):
        o = self.m.gdi_alloc(L['sizeof_DRAWMODE']); a = M.GDI_BASE + o
        self.m.wr(a + L['Rop2'], struct.pack('<hh', rop2, bkmode)); self.m.wr32(a + L['bkColor'], bk); self.m.wr32(a + L['TextColor'], text)
        return self.far_gdi(o)
    def pen(self, color, style=0):
        o = self.m.gdi_alloc(12); a = M.GDI_BASE + o
        self.m.wr16(a + L['pen_style'], style); self.m.wr(a + L['pen_flags'], bytes([0, self.bpp])); self.m.wr32(a + L['pen_color'], color)
        return self.far_gdi(o)
    def brush(self, flags, style, bpp_byte, fg=0, bg=0, mono=None, mask=None, bits=None, hatch=0):
        o = self.m.gdi_alloc(L['sizeof_Brush32']); a = M.GDI_BASE + o
        self.m.wr(a + L['b_flags'], bytes([flags, bpp_byte])); self.m.wr16(a + L['b_style'], style); self.m.wr32(a + L['b_fg'], fg)
        self.m.wr16(a + L['b_hatch'], hatch); self.m.wr32(a + L['b_bg'], bg)
        if mono: self.m.wr(a + L['b_mono'], mono)
        if mask: self.m.wr(a + L['b_mask'], mask)
        if bits: self.m.wr(a + L['b_bits'], bits)
        return self.far_gdi(o)
    def points(self, pts):
        o = self.m.gdi_alloc(4 * len(pts)); self.m.wr(M.GDI_BASE + o, b''.join(struct.pack('<hh', x, y) for x, y in pts)); return self.far_gdi(o)
    def words(self, ws):
        o = self.m.gdi_alloc(2 * len(ws)); self.m.wr(M.GDI_BASE + o, b''.join(struct.pack('<H', w & 0xFFFF) for w in ws)); return self.far_gdi(o)
    def bitmapinfo(self, W, H, bt, comp=0, clrused=0, sizeimage=0, pal=None, masks=None, hsize=40):
        n = 0 if bt > 8 else (clrused or (1 << bt))
        extra = 12 if (masks and hsize == 40) else 0
        o = self.m.gdi_alloc(hsize + extra + 4 * n + 4); a = M.GDI_BASE + o
        self.m.wr(a, struct.pack('<IiiHHIIiiII', hsize, W, H, 1, bt, comp, sizeimage, 0, 0, clrused, 0))
        if masks: self.m.wr(a + 40, struct.pack('<III', *masks))
        if pal: self.m.wr(a + hsize + extra, b''.join(struct.pack('<I', p) for p in pal))
        return self.far_gdi(o)
