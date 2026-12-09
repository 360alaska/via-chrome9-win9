"""Reference model of the measured DIB rules (VX2SDIB, VX2DTD, VX2STRX, VX2STR2): what DIBENG draws for StretchDIBits (SRCCOPY,
1:1 or whole-number enlargement) and SetDIBitsToDevice into the 16 bpp (5-6-5) and 32 bpp screen. Independent of the driver's code."""
import struct

def ex5(v): return (v << 3) | (7 if v & 1 else 0)
def ex6(v): return (v << 2) | (3 if v & 1 else 0)

def src_pixel(bits, stride, H, topdown, bt, col, row_top, pal):
    """the raw value of the pixel at col, row_top (counted from the top of the picture)"""
    mem = row_top if topdown else H - 1 - row_top
    o = mem * stride
    if bt == 32: return struct.unpack_from('<I', bits, o + col * 4)[0]
    if bt == 24: b = bits[o + col*3:o + col*3 + 3]; return b[0] | (b[1] << 8) | (b[2] << 16)
    if bt == 16: return struct.unpack_from('<H', bits, o + col * 2)[0]
    if bt == 8: return bits[o + col]
    if bt == 4: v = bits[o + col // 2]; return (v >> 4) if not (col & 1) else (v & 15)
    if bt == 1: v = bits[o + col // 8]; return (v >> (7 - (col & 7))) & 1
    raise ValueError(bt)

def convert(v, bt, fmt16, sbpp, one, pal):
    if bt <= 8: return pal[v] & 0xFFFFFF if v < len(pal) else 0   # entries past the table: 0 (as the VxD's path)
    if sbpp == 32:
        if bt == 32: return v & 0xFFFFFF
        if bt == 24: return v
        if fmt16 == 1: r, g, b = (v >> 10) & 31, (v >> 5) & 31, v & 31; return (ex5(r) << 16) | (ex5(g) << 8) | ex5(b)
        r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31; return (ex5(r) << 16) | (ex6(g) << 8) | ex5(b)
    # 16 bpp, 5-6-5
    if bt in (24, 32): return ((v >> 8) & 0xF800) | ((v >> 5) & 0x07E0) | ((v >> 3) & 0x1F)
    assert fmt16 == 1
    return ((v & 0x7FE0) << 1) | (v & 0x1F) | (0 if one else (v & 0x20))

def rle_decode(stream, W, H, bt):
    """indices, bottom row first; None when the stream is not one that covers every pixel exactly once"""
    out = [[None] * W for _ in range(H)]; i = 0; x = 0; y = 0
    while i + 2 <= len(stream):
        b0, b1 = stream[i], stream[i+1]; i += 2
        if b0:
            if y >= H or x + b0 > W: return None
            for k in range(b0): out[y][x+k] = b1 if bt == 8 else ((b1 >> 4) if not (k & 1) else (b1 & 15))
            x += b0
        elif b1 == 0:
            if x != W or y >= H: return None
            y += 1; x = 0
        elif b1 == 1:
            if (y == H - 1 and x == W) or (y == H and x == 0): return out
            return None
        elif b1 == 2: return None
        else:
            nb = b1 if bt == 8 else (b1 + 1) >> 1; pad = (nb + 1) & ~1
            if i + pad > len(stream) or y >= H or x + b1 > W: return None
            for k in range(b1):
                out[y][x+k] = stream[i+k] if bt == 8 else ((stream[i + k//2] >> 4) if not (k & 1) else (stream[i + k//2] & 15))
            i += pad; x += b1
    return None

def draw(screen, pitch, sbpp, SW, SH, dib, dx, dy, kx, ky, sx, sy_bottom, sw, sh, clip):
    """screen: bytearray changed in place. dib: dict(W, H (signed), bt, fmt16, pal, bits, stride, rle (decoded rows or None))"""
    W, Hs, bt = dib['W'], dib['H'], dib['bt']; H = abs(Hs); topdown = Hs < 0
    sy0 = H - sy_bottom - sh
    one = kx == 1 and ky == 1
    l, t, r, b = dx, dy, dx + sw * kx, dy + sh * ky
    if clip: l, t, r, b = max(l, clip[0]), max(t, clip[1]), min(r, clip[2]), min(b, clip[3])
    l, t, r, b = max(l, 0), max(t, 0), min(r, SW), min(b, SH)
    bpb = sbpp // 8
    for y in range(t, b):
        row = sy0 + (y - dy) // ky
        for x in range(l, r):
            col = sx + (x - dx) // kx
            if dib.get('rle') is not None: v = dib['rle'][H - 1 - row][col]
            else: v = src_pixel(dib['bits'], dib['stride'], H, topdown, bt, col, row, dib['pal'])
            c = convert(v, bt, dib.get('fmt16', 0), sbpp, one, dib['pal'])
            if bpb == 4: struct.pack_into('<I', screen, y * pitch + x * 4, c)
            else: struct.pack_into('<H', screen, y * pitch + x * 2, c)
    return (l, t, r, b)

def rle_encode(rows, W, bt, rng):
    """an RLE8 / RLE4 stream (bottom row first) that covers every pixel once: random mixes of encoded and absolute runs"""
    out = bytearray()
    for row in rows:
        x = 0
        while x < W:
            n = min(W - x, rng.randint(1, 40))
            if n >= 3 and rng.random() < 0.5:
                out += bytes([0, n]); seg = row[x:x+n]
                if bt == 8: data = bytes(seg)
                else: data = bytes(((seg[i] << 4) | (seg[i+1] if i + 1 < n else 0)) for i in range(0, n, 2))
                out += data
                if len(data) & 1: out += b'\0'
            else:
                if bt == 8:
                    out += bytes([n, row[x]]); seg = [row[x]] * n
                    for k in range(n): row[x+k] = row[x]
                else:
                    a, b = row[x], row[x+1] if x + 1 < W else row[x]
                    out += bytes([n, (a << 4) | b])
                    for k in range(n): row[x+k] = a if not (k & 1) else b
            x += n
        out += b'\0\0'
    out[-2:] = b'\0\1'   # the last row's end-of-line becomes the end-of-bitmap
    return bytes(out)

