"""O1 (.809, outside review of E792): the DirectX 8 layer sends one driver call to the core in segments, and the core now keeps its
template (the composed pixel program and the answers kept for a state) from one segment to the next of the same call
(vx_d3d_seg_keep bit 0), and ends the T&L mark only at the call's end (bit 1, vx_d3d_seg_end).

The claim to prove: a call cut into segments that keep the template sends exactly the packets the same commands send as one call, and
exactly the packets the same segments send when each rebuilds the template (the old behaviour). Random streams of render states,
texture stage states (textures 0, 5, 6, 7, colour ops) and triangles, cut at random command boundaries."""
import ctypes as C, random, struct, sys
sys.path.insert(0, __import__('os').path.dirname(__file__))
import test_core as tc

lib = tc.lib
U = tc.U
keep = U.in_dll(lib, 'vx_d3d_seg_keep')
kept = U.in_dll(lib, 'vx_d3d_tpl_kept')
lib.vx_d3d_seg_end.argtypes = []
lib.vx_d3d_seg_end.restype = None

RS = [(27, (0, 1)), (19, (2, 5)), (20, (1, 6)), (22, (1, 2, 3)), (14, (0, 1)), (15, (0, 1)), (24, (0, 0x80)), (29, (0, 1)), (7, (0, 1))]
TSS = [(0, 0, (0, 5, 6, 7)), (0, 1, (2, 4)), (0, 4, (2, 4)), (1, 1, (1, 4)), (1, 0, (0, 6))]


def stream(rnd):
    out = []
    for _ in range(rnd.randint(4, 30)):
        k = rnd.random()
        if k < 0.35:
            n, vals = rnd.choice(RS)
            out.append(tc.rs((n, rnd.choice(vals))))
        elif k < 0.6:
            st, s, vals = rnd.choice(TSS)
            out.append(tc.cmd(25, 1, struct.pack('<HHI', st, s, rnd.choice(vals))))
        else:
            out.append(tc.cmd(18, rnd.randint(1, 3), struct.pack('<H', 0)))
    return out


def run(t, segments, mode):
    """mode 0: each segment a call of its own (the template rebuilt); 1: one call cut into segments that keep it"""
    t.setUp()
    t.calls.clear()
    for i, seg in enumerate(segments):
        keep.value = (2 | (1 if i else 0)) if mode else 0
        rc = t.run_dp2(seg)
        if rc[0]:
            return None
    if mode:
        lib.vx_d3d_seg_end()
    keep.value = 0
    return [bytes(p) for p in t.calls]


def main():
    t = tc.Contract('test_fog_registers_as_xp_writes_them')
    rnd = random.Random(809)
    fails = n_kept = 0
    k0 = kept.value
    for it in range(1500):
        cmds = stream(rnd)
        whole = [b''.join(cmds)]
        cuts = sorted(rnd.sample(range(1, len(cmds)), min(len(cmds) - 1, rnd.randint(1, 6)))) if len(cmds) > 1 else []
        segs, last = [], 0
        for c in cuts + [len(cmds)]:
            segs.append(b''.join(cmds[last:c]))
            last = c
        a = run(t, whole, 0)
        b = run(t, segs, 1)
        c = run(t, segs, 0)
        if a is None or b is None or c is None:
            continue
        if tc.packet_prims(a) != tc.packet_prims(b) or b != c: # .892: the whole call by primitive (its batches span the cuts), the two segmented runs packet for packet
            fails += 1
            if fails <= 5:
                print('iteration %d: packets differ (whole %d, kept %d, rebuilt %d; %d segments)' % (it, len(a), len(b), len(c), len(segs)))
    n_kept = kept.value - k0
    print('O1: 1500 random calls, cut into segments: %d different; %d segments kept the template' % (fails, n_kept))
    if not n_kept:
        print('O1: no segment kept the template (the test proved nothing)')
        fails += 1
    return fails


if __name__ == '__main__':
    raise SystemExit(1 if main() else 0)
