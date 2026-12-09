""".810: host checks for the review of .809 (the core's part).
B1  ZENABLE (and STENCILENABLE) with no depth surface: drawn, with no depth test or write (left out before).
B3  The bump matrix as the program's swizzles read it: M00 M10 M01 M11 (sent as M00 M01 M10 M11 before).
D2  ALPHAOP MODULATEALPHA_ADDCOLOR .. MODULATEINVCOLOR_ADDALPHA (18-21) refused (colour ops only).
B4  A mip chain with a level below level 0: drawn with level 0 alone and counted (vx_d3d_mip_place[0]); with MAXMIPLEVEL, a level below
    the chosen base drawn from the chosen level alone (counted, [1]) instead of refused; levels above the base only are checked."""
import ctypes as C, struct, sys
sys.path.insert(0, __import__('os').path.dirname(__file__))
import test_core as tc

fails = 0


def check(ok, what):
    global fails
    print(('ok    ' if ok else 'WRONG ') + what)
    if not ok:
        fails += 1


def fresh():
    t = tc.Contract('test_fog_registers_as_xp_writes_them')
    t.setUp()
    return t


# B1
t = fresh()
r = t.context.state.rs
check(t.context.depth.format == 0, 'B1: the test context has no depth surface')
r[7] = 1; r[14] = 1
t.calls.clear(); rc = t.run_dp2(t.tri())
check(rc == (0, 0) and len(t.calls) == 1 and t.calls[0].z_enable == 0 and t.calls[0].z_write == 0,
      'B1: ZENABLE with no depth surface drawn without depth (rc %s, packets %d)' % (rc, len(t.calls)))
r[52] = 1
t.calls.clear(); rc = t.run_dp2(t.tri())
check(rc == (0, 0) and len(t.calls) == 1, 'B1: STENCILENABLE with no stencil storage drawn (packets %d)' % len(t.calls))
r[52] = 0; r[7] = 0

# B3
t = fresh()
T, D, CUR = 2, 0, 1
t._stages([(11, 22, T, D, 2, D, T, 0), (5, 2, T, CUR, 3, T, CUR, 1)])
s0 = t.context.state.tss[0]
s0[7] = tc.bits(.5); s0[8] = tc.bits(.25); s0[9] = tc.bits(-.125); s0[10] = tc.bits(.75)
t.calls.clear(); rc = t.run_dp2(t.tri())
p = t.calls[0] if t.calls else None
kc = {p.stages.kc_reg[k]: list(p.stages.kc[k]) for k in range(p.stages.nkc)} if p else {}
check(kc.get(11) == [tc.bits(.5), tc.bits(-.125), tc.bits(.25), tc.bits(.75)],
      'B3: c11 = M00 M10 M01 M11 (got %s)' % ['%08X' % w for w in kc.get(11, [])])
t._reset_stages()

# D2
t = fresh()
for aop, want in ((4, 1), (18, 0), (19, 0), (20, 0), (21, 0)):
    t._stages([(5, 4, T, D, aop, T, D, 0)])
    t.calls.clear(); t.run_dp2(t.tri())
    check(len(t.calls) == want, 'D2: ALPHAOP %d %s (packets %d)' % (aop, 'drawn' if want else 'refused', len(t.calls)))
t._reset_stages()

# B4
t = fresh()
lib = tc.lib
place = (C.c_uint32 * 2).in_dll(lib, 'vx_d3d_mip_place')
t0 = t.context.state.tss[0]
t0[0] = 7; t0[1] = 2; t0[2] = 2; t0[4] = 2; t0[5] = 2; t0[16] = 2; t0[17] = 2; t0[18] = 2; t0[13] = 1; t0[14] = 1
pts = [(8, 8, 0., 0.), (56, 8, 1., 0.), (8, 56, 0., 1.)]
vb = b''.join(struct.pack('<4fI2f', x, y, .5, 1., 0xffffffff, u, v) for x, y, u, v in pts)
base = 0x20000
t.chain = [base, base + 0x1000, base - 0x1000, base + 0x1500]          # level 2 below level 0
p0 = place[0]; t.calls.clear(); t.run_dp2(t.tri(), vb, stride=28, fvf=0x144)
check(len(t.calls) == 1 and t.calls[0].mip.levels == 2 and t.calls[0].mip.level[0] == 0x10 and place[0] == p0 + 1,
      'B4 (.846): a level below level 0: the levels before it kept (0 and 1), counted (levels %s, count +%d)' % (t.calls[0].mip.levels if t.calls else '-', place[0] - p0))
t0[20] = 2                                                              # MAXMIPLEVEL 2: base level 2, below level 0, level 3 above it
p1 = place[1]; t.calls.clear(); rc = t.run_dp2(t.tri(), vb, stride=28, fvf=0x144)
ok = len(t.calls) == 1 and t.calls[0].tex.surface.offset == base - 0x1000 and t.calls[0].tex.surface.width == 8 and t.calls[0].mip.levels == 2
check(ok and place[1] == p1, 'B4: MAXMIPLEVEL on a level below level 0, the next above it: both drawn, not counted (offset %s, levels %s, count +%d)' %
      (hex(t.calls[0].tex.surface.offset) if t.calls else '-', t.calls[0].mip.levels if t.calls else '-', place[1] - p1))
t.chain = [base, base + 0x1000, base + 0x1400, base + 0x0F00]          # level 3 below the base (level 2)
p1 = place[1]; t.calls.clear(); rc = t.run_dp2(t.tri(), vb, stride=28, fvf=0x144)
ok = len(t.calls) == 1 and t.calls[0].tex.surface.offset == base + 0x1400 and t.calls[0].tex.surface.width == 8 and t.calls[0].mip.levels == 1
check(ok and place[1] == p1 + 1, 'B4: MAXMIPLEVEL with a level below the base: the base alone, counted, not refused (offset %s, count +%d)' %
      (hex(t.calls[0].tex.surface.offset) if t.calls else '-', place[1] - p1))
t.chain = [base, base - 0x2000, base + 0x1000, base + 0x1400]          # level 1 below level 0, MAXMIPLEVEL 2: only levels 2-3 matter
t.calls.clear(); t.run_dp2(t.tri(), vb, stride=28, fvf=0x144)
ok = len(t.calls) == 1 and t.calls[0].tex.surface.offset == base + 0x1000 and t.calls[0].mip.levels == 2 and t.calls[0].mip.level[0] == 4
check(ok, 'B4: MAXMIPLEVEL 2 with level 1 below level 0: levels 2 and 3 drawn (levels %s)' % (t.calls[0].mip.levels if t.calls else '-'))
t0[20] = 0; t.chain = []
t._reset_stages()

print('.810 core checks: %d wrong' % fails)
raise SystemExit(1 if fails else 0)
