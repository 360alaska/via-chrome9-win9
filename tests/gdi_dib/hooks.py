"""Memory-access checks for the CPU DIB path: every byte the driver reads from the source bitmap must be a byte of a pixel it draws
(RLE: a byte of the stream; and the probe's bytes, one every 4 KB between the first and the last byte drawn); every byte it writes into the screen must lie in the visible rectangle; its row buffers must not be
written past what the row needs; nothing else (the bitmap, GDI's objects) may be written."""
import re, pathlib
import unicorn as U
import machine as M
BUF = {}
for line in open(pathlib.Path(__file__).resolve().parents[2] / 'verification' / 'VX85598_DRV.map'):   # built with 'option statics' (build.py)
    m = re.match(r'^0002:([0-9a-f]{4})s\s+_(vk_rle_row|vk_bufB|vk_bufA)\s*$', line)
    if m: BUF[m.group(2)] = int(m.group(1), 16)
SIZE = {'vk_rle_row': 4096, 'vk_bufB': 8192, 'vk_bufA': 4112}
assert len(BUF) == 3, ('the DRV map has no static symbols: build.py links the DRV with option statics', BUF)

def visible(c):
    l, t, r, b = c['dx'], c['dy'], c['dx'] + c['sw'] * c['kx'], c['dy'] + c['sh'] * c['ky']
    if c['clip']: l, t, r, b = max(l, c['clip'][0]), max(t, c['clip'][1]), min(r, c['clip'][2]), min(b, c['clip'][3])
    l, t, r, b = max(l, 0), max(t, 0), min(r, c['SW']), min(b, c['SH'])
    return (l, t, r, b) if l < r and t < b else None

def pre(w, c):
    m = w.m; c = dict(c); c['w'] = w; c['err'] = []; c['ext'] = {k: 0 for k in BUF}; c['nread'] = 0; c['nwrite'] = 0
    v = c['vis'] = visible(c); bpb = c['bpp'] // 8; pitch = w.pitch
    if v:
        l, t, r, b = v; sy0 = c['A'] - c['sy'] - c['sh']
        rt0 = sy0 + (t - c['dy']) // c['ky']; rt1 = sy0 + (b - 1 - c['dy']) // c['ky']
        topdown = c['H'] < 0
        c['rows'] = (rt0, rt1) if topdown else (c['A'] - 1 - rt1, c['A'] - 1 - rt0)
        c0 = c['sx'] + (l - c['dx']) // c['kx']; c1 = c['sx'] + (r - 1 - c['dx']) // c['kx']
        c['bytes'] = (c0 * c['bt'] // 8, ((c1 + 1) * c['bt'] + 7) // 8); c['nsrc'] = c1 - c0 + 1
    base = M.SRC_BASE + c['off']
    def rd(u, acc, addr, size, val, ud):
        c['nread'] += 1
        rel = addr - base
        if c['rle']:
            if rel < 0 or rel + size > c['nbytes']: c['err'].append('read outside the RLE stream at %d (+%d)' % (rel, size))
            return
        if not v: c['err'].append('source read with nothing visible'); return
        row, col = divmod(rel, c['stride'])
        lo = c['rows'][0] * c['stride'] + c['bytes'][0]; hi = c['rows'][1] * c['stride'] + c['bytes'][1]
        if size == 1 and lo <= rel < hi and ((rel - lo) % 4096 == 0 or rel == hi - 1): return   # the probe before the screen is taken (.806B): a byte every 4 KB and the last one
        if rel < 0 or not (c['rows'][0] <= row <= c['rows'][1]) or col < c['bytes'][0] or col + size > c['bytes'][1]:
            if len(c['err']) < 3: c['err'].append('read outside the pixels drawn: row %d byte %d (+%d), allowed rows %s bytes %s' % (row, col, size, c['rows'], c['bytes']))
    def wr_src(u, acc, addr, size, val, ud): c['err'].append('write into the source bitmap at %x' % addr)
    def wr_gdi(u, acc, addr, size, val, ud): c['err'].append('write into GDI memory at %x' % addr)
    def wr_vram(u, acc, addr, size, val, ud):
        c['nwrite'] += 1
        y, xb = divmod(addr - M.VRAM_BASE, pitch)
        if not v or not (v[1] <= y < v[3]) or xb < v[0] * bpb or xb + size > v[2] * bpb:
            if len(c['err']) < 3: c['err'].append('screen write outside the visible rectangle: y %d byte %d (+%d)' % (y, xb, size))
    def wr_data(u, acc, addr, size, val, ud):
        o = addr - M.DATA_BASE
        for k, st in BUF.items():
            if st <= o < st + SIZE[k]: c['ext'][k] = max(c['ext'][k], o + size - st)
    hs = c['hs'] = []
    hs.append(m.u.hook_add(U.UC_HOOK_MEM_READ, rd, begin=M.SRC_BASE, end=M.VRAM_BASE - 1))
    hs.append(m.u.hook_add(U.UC_HOOK_MEM_WRITE, wr_src, begin=M.SRC_BASE, end=M.VRAM_BASE - 1))
    hs.append(m.u.hook_add(U.UC_HOOK_MEM_WRITE, wr_gdi, begin=M.GDI_BASE, end=M.GDI_BASE + 0xFFFF))
    hs.append(m.u.hook_add(U.UC_HOOK_MEM_WRITE, wr_vram, begin=M.VRAM_BASE, end=M.VRAM_BASE + M.VRAM_SIZE - 1))
    hs.append(m.u.hook_add(U.UC_HOOK_MEM_WRITE, wr_data, begin=M.DATA_BASE, end=M.DATA_BASE + 0xFFFF))
    return c

def post(c):
    for h in c['hs']: c['w'].m.u.hook_del(h)
    e = list(c['err']); v = c['vis']; bpb = c['bpp'] // 8
    if v:
        zoom = not (c['kx'] == 1 and c['ky'] == 1)
        if c['ext']['vk_bufB'] > ((v[2] - v[0]) * bpb if zoom else 0): e.append('screen-row buffer written to %d bytes, the row is %d' % (c['ext']['vk_bufB'], (v[2] - v[0]) * bpb))
        if c['ext']['vk_bufA'] > (c['nsrc'] * bpb if (zoom and c['kx'] > 1) else 0): e.append('source-row buffer written to %d bytes, needs %d' % (c['ext']['vk_bufA'], c['nsrc'] * bpb))
        if c['ext']['vk_rle_row'] > (c['W'] if c['rle'] else 0): e.append('RLE row buffer written to %d, width %d' % (c['ext']['vk_rle_row'], c['W']))
    elif any(c['ext'].values()): e.append('row buffers written with nothing visible')
    return e
