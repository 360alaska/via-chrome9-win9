"""Runs the linked VX85598.DRV's own machine code in 16-bit protected mode (unicorn): the NE file's segments loaded and relocated,
GDT descriptors for every selector, DIBENG / KERNEL imports and the VxD entry point as stubs that record what they were handed,
DPMI (INT 31h) functions 0, 1, 6, 7, 8 emulated on the GDT. Nothing of the driver is modelled: the code that runs is the binary."""
import struct, re, pathlib
import unicorn as U
import unicorn.x86_const as X
from layout import L

GDT_BASE = 0x1000
CODE_BASE = 0x00100000
DATA_BASE = 0x00120000
STACK_BASE = 0x00140000
STUB_BASE = 0x00160000
GDI_BASE = 0x00180000   # PDEVICE, brushes, draw modes, points, rects, BITMAPINFO
HDA_BASE = 0x001A0000
SRC_BASE = 0x00400000   # source bitmaps (DIBs, memory bitmaps)
VRAM_BASE = 0x01000000  # the screen
VRAM_SIZE = 0x00800000
MEM_SIZE = 0x02000000

SEL_CODE, SEL_DATA, SEL_STACK, SEL_STUB, SEL_GDI, SEL_VRAM, SEL_SRC, SEL_HDA = 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x40
POOL_FIRST = 0x48 // 8

DIBENG_ORD = {}
for line in open(pathlib.Path(__file__).resolve().parents[2] / 'src' / 'ddk' / 'dibeng.lbc'):
    m = re.match(r'\+\+(\w+)\.DIBENG\.(\d+)', line.strip())
    if m: DIBENG_ORD[int(m.group(2))] = m.group(1)
# Pascal argument bytes of the DIBENG functions the drawing paths call
ARGB = {'DIB_BitBlt': 32, 'DIB_StretchBlt': 40, 'DIB_StretchDIBits': 50, 'DIB_DibToDevice': 32, 'DIB_ExtTextOut': 40, 'DIB_Output': 28,
        'DIB_BeginAccess': 14, 'DIB_EndAccess': 6, 'DIB_Pixel': 16, 'DIB_StrBlt': 30, 'DIB_ScanLR': 14, 'DIB_FastBorder': 0, 'DIB_SetCursorExt': 8, 'DIB_MoveCursorExt': 8, 'DIB_CheckCursorExt': 4}

def desc(base, limit, access, big=False):
    g = 0
    if limit > 0xFFFFF:
        assert (limit & 0xFFF) == 0xFFF
        limit >>= 12; g = 1
    flags = (g << 3) | (4 if big else 0)
    return struct.pack('<HHBBBB', limit & 0xFFFF, base & 0xFFFF, (base >> 16) & 0xFF, access, ((limit >> 16) & 0xF) | (flags << 4), (base >> 24) & 0xFF)

class NE:
    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        ne = self.ne = struct.unpack_from('<I', d, 0x3C)[0]
        assert d[ne:ne+2] == b'NE'
        self.ent_off, = struct.unpack_from('<H', d, ne+4)
        nseg, nmod = struct.unpack_from('<HH', d, ne+0x1C)
        segtab, = struct.unpack_from('<H', d, ne+0x22)
        modtab, impnames = struct.unpack_from('<HH', d, ne+0x28)
        shift, = struct.unpack_from('<H', d, ne+0x32)
        self.segs = []
        for i in range(nseg):
            so, ln, fl, mn = struct.unpack_from('<HHHH', d, ne+segtab+i*8)
            ln = ln or 0x10000; mn = mn or 0x10000
            self.segs.append(dict(off=so << shift, len=ln, flags=fl, min=mn))
        self.mods = []
        for i in range(nmod):
            o, = struct.unpack_from('<H', d, ne+modtab+i*2)
            n = d[ne+impnames+o]; self.mods.append(d[ne+impnames+o+1:ne+impnames+o+1+n].decode())
        self.impnames = ne + impnames
        # entry table: ordinal -> (segment, offset)
        self.entries = {}; p = ne + self.ent_off; ordn = 1
        while True:
            cnt = d[p]; p += 1
            if not cnt: break
            typ = d[p]; p += 1
            for k in range(cnt):
                if typ == 0: pass
                elif typ == 0xFF:
                    seg = d[p+3]; off, = struct.unpack_from('<H', d, p+4); self.entries[ordn] = (seg, off); p += 6
                else:
                    off, = struct.unpack_from('<H', d, p+1); self.entries[ordn] = (typ, off); p += 3
                ordn += 1
    def seg_data(self, i):
        s = self.segs[i]
        if not s['off']: return b''
        return self.d[s['off']:s['off']+s['len']]
    def relocs(self, i):
        s = self.segs[i]
        if not (s['flags'] & 0x100) or not s['off']: return []
        p = s['off'] + s['len']; n, = struct.unpack_from('<H', self.d, p); p += 2; out = []
        for k in range(n):
            out.append(struct.unpack_from('<BBHHH', self.d, p)); p += 8
        return out

def load_map(path):
    syms = {}
    for line in open(path):
        m = re.match(r'^([0-9a-f]{4}):([0-9a-f]{4})[+* ]\s+(\S+)\s*$', line)
        if m: syms[m.group(3)] = (int(m.group(1), 16), int(m.group(2), 16))
    return syms

class Machine:
    def __init__(self, drv, mapfile):
        self.ne = NE(drv); self.syms = load_map(mapfile)
        u = self.u = U.Uc(U.UC_ARCH_X86, U.UC_MODE_32)  # the 16-bit code segment's descriptor sets 16-bit decoding; begin = EIP
        u.mem_map(0, MEM_SIZE)
        self.gdt = {}
        self.code = bytearray(self.ne.seg_data(0)); self.code += b'\0' * (self.ne.segs[0]['min'] - len(self.code)) if self.ne.segs[0]['min'] > len(self.code) else b''
        data = bytearray(self.ne.seg_data(1)); data += b'\0' * (0x10000 - len(data))
        self.seg_sel = {1: SEL_CODE, 2: SEL_DATA}
        self.imports = {}   # stub index -> name
        self.stub = bytearray(0x10000)
        self.nstub = 0
        self.end_stub = self.make_stub('END', None)
        self.vxd_stub = self.make_stub('VXD', 0)
        self.apply_relocs(0, self.code)
        self.apply_relocs(1, data)
        u.mem_write(CODE_BASE, bytes(self.code)); u.mem_write(DATA_BASE, bytes(data)); u.mem_write(STUB_BASE, bytes(self.stub))
        self.set_desc(SEL_CODE, CODE_BASE, len(self.code) - 1, 0x9A)
        self.set_desc(SEL_DATA, DATA_BASE, 0xFFFF, 0x92)
        self.set_desc(SEL_STACK, STACK_BASE, 0xFFFF, 0x92)
        self.set_desc(SEL_STUB, STUB_BASE, 0xFFFF, 0x9A)
        self.set_desc(SEL_GDI, GDI_BASE, 0xFFFF, 0x92)
        self.set_desc(SEL_VRAM, VRAM_BASE, VRAM_SIZE - 1, 0x92)
        self.set_desc(SEL_SRC, SRC_BASE, 0xFFFF, 0x92)
        self.set_desc(SEL_HDA, HDA_BASE, 0xFFFF, 0x92)
        u.reg_write(X.UC_X86_REG_GDTR, (0, GDT_BASE, 64*8-1, 0))
        u.reg_write(X.UC_X86_REG_CR0, u.reg_read(X.UC_X86_REG_CR0) | 1)
        u.hook_add(U.UC_HOOK_INTR, self.on_int)
        self.events = []; self.pool_next = POOL_FIRST; self.vxd_answer = {}; self.stretch_answer = 0
        # VXD_VM (static in pm16_calls.c): the dword the VxD calls go through, found from VX_accel_submit's code
        self.vxd_vm = self.find_vxd_vm()
        self.wr32(DATA_BASE + self.vxd_vm, (SEL_STUB << 16) | self.vxd_stub)
        self.gdi_next = 0x100; self.hi32 = 0

    # ---- descriptors
    def set_desc(self, sel, base, limit, access):
        self.gdt[sel] = [base, limit, access]
        self.u.mem_write(GDT_BASE + (sel & ~7), desc(base, limit, access))
    # ---- stubs: INT 0FEh; RETF n (n Pascal argument bytes, None = the end of a test)
    def make_stub(self, name, argb):
        off = self.nstub * 8; self.nstub += 1
        self.stub[off:off+2] = b'\xCD\xFE'
        if argb is None: self.stub[off+2] = 0xF4
        elif argb: self.stub[off+2:off+5] = b'\xCA' + struct.pack('<H', argb)
        else: self.stub[off+2] = 0xCB
        self.imports[off] = name
        return off
    def apply_relocs(self, segi, buf):
        for (src, flags, off, a, b) in self.ne.relocs(segi):
            typ = flags & 3; additive = flags & 4
            if typ == 0:
                if a == 0xFF: seg, o = self.ne.entries[b]
                else: seg, o = a, b
                sel = self.seg_sel[seg]; val = (sel, o)
            elif typ == 1:
                mod = self.ne.mods[a - 1]
                name = DIBENG_ORD.get(b, '%s.%d' % (mod, b)) if mod == 'DIBENG' else '%s.%d' % (mod, b)
                key = ('imp', name)
                if key not in self.__dict__.setdefault('impstub', {}):
                    self.impstub[key] = self.make_stub(name, ARGB.get(name, 0))
                val = (SEL_STUB, self.impstub[key])
            elif typ == 2:
                n = self.ne.d[self.ne.impnames + b]; name = self.ne.d[self.ne.impnames+b+1:self.ne.impnames+b+1+n].decode()
                key = ('imp', name)
                if key not in self.__dict__.setdefault('impstub', {}):
                    self.impstub[key] = self.make_stub(name, 0)
                val = (SEL_STUB, self.impstub[key])
            else:
                continue  # OS fixups (floating point): none of the code under test
            while True:
                nxt, = struct.unpack_from('<H', buf, off)
                if src == 2: struct.pack_into('<H', buf, off, val[0])
                elif src == 3: struct.pack_into('<HH', buf, off, val[1], val[0])
                elif src == 5: struct.pack_into('<H', buf, off, val[1])
                else: raise Exception('reloc type %d' % src)
                if additive or nxt == 0xFFFF: break
                off = nxt
    def find_vxd_vm(self):
        c = bytes(self.code); i = c.find(bytes.fromhex('66BA32110000'))
        assert i > 0
        j = c.find(b'\xFF\x1E', i, i + 64)
        assert j > 0
        return struct.unpack_from('<H', c, j + 2)[0]
    # ---- memory helpers
    def rd(self, a, n): return bytes(self.u.mem_read(a, n))
    def rd16(self, a): return struct.unpack('<H', self.rd(a, 2))[0]
    def rd32(self, a): return struct.unpack('<I', self.rd(a, 4))[0]
    def wr(self, a, b): self.u.mem_write(a, bytes(b))
    def wr16(self, a, v): self.wr(a, struct.pack('<H', v & 0xFFFF))
    def wr32(self, a, v): self.wr(a, struct.pack('<I', v & 0xFFFFFFFF))
    def sym(self, name):
        seg, off = self.syms[name]
        return (CODE_BASE if seg == 1 else DATA_BASE) + off
    def lin(self, sel, off): return self.gdt[sel][0] + off
    def gdi_alloc(self, n, align=4):
        self.gdi_next = (self.gdi_next + align - 1) & ~(align - 1); o = self.gdi_next; self.gdi_next += n
        assert self.gdi_next < 0x10000
        self.wr(GDI_BASE + o, b'\0' * n)
        return o
    def gdi_reset(self): self.gdi_next = 0x100
    # ---- interrupts: the stubs and DPMI
    def flag_cf(self, cf):
        f = self.u.reg_read(X.UC_X86_REG_EFLAGS)
        self.u.reg_write(X.UC_X86_REG_EFLAGS, (f | 1) if cf else (f & ~1))
    def on_int(self, u, intno, _):
        ip = u.reg_read(X.UC_X86_REG_EIP); cs = u.reg_read(X.UC_X86_REG_CS)
        if intno == 0x31: return self.dpmi()
        if intno != 0xFE or cs != SEL_STUB: raise Exception('unexpected int %x at %x:%x' % (intno, cs, ip))
        off = ip - 2; name = self.imports[off]
        if name == 'END': u.emu_stop(); return
        sp = u.reg_read(X.UC_X86_REG_SP); ss = u.reg_read(X.UC_X86_REG_SS); stk = self.lin(ss, sp)
        if name == 'VXD': return self.vxd()
        argb = ARGB.get(name)
        if argb is None: raise Exception('unexpected import %s' % name)
        args = self.rd(stk + 4, argb)
        self.events.append(('call', name, args))
        res = self.dibeng_result.get(name, 0x1234)
        u.reg_write(X.UC_X86_REG_AX, res & 0xFFFF); u.reg_write(X.UC_X86_REG_DX, (res >> 16) & 0xFFFF)
    def dpmi(self):
        u = self.u; ax = u.reg_read(X.UC_X86_REG_AX); bx = u.reg_read(X.UC_X86_REG_BX)
        cx = u.reg_read(X.UC_X86_REG_CX); dx = u.reg_read(X.UC_X86_REG_DX)
        self.events.append(('dpmi', ax, bx, cx, dx))
        if ax == 0:
            if self.__dict__.get('dpmi_alloc_fail'): self.flag_cf(1); return
            sel = self.pool_next * 8; self.pool_next += 1
            self.set_desc(sel, 0, 0, 0x92); u.reg_write(X.UC_X86_REG_AX, sel); self.flag_cf(0); return
        if bx not in self.gdt: self.flag_cf(1); return
        if ax == 1: self.flag_cf(0); return
        if ax == 6:
            b = self.gdt[bx][0]; u.reg_write(X.UC_X86_REG_CX, b >> 16); u.reg_write(X.UC_X86_REG_DX, b & 0xFFFF); self.flag_cf(0); return
        if ax == 7:
            g = self.gdt[bx]; self.set_desc(bx, (cx << 16) | dx, g[1], g[2]); self.flag_cf(0); return
        if ax == 8:
            lim = (cx << 16) | dx
            if lim > 0xFFFFF and (lim & 0xFFF) != 0xFFF: self.flag_cf(1); return
            g = self.gdt[bx]; self.set_desc(bx, g[0], lim, g[2]); self.flag_cf(0); return
        raise Exception('dpmi %x' % ax)
    def vxd(self):
        u = self.u; op = u.reg_read(X.UC_X86_REG_EDX); esi = u.reg_read(X.UC_X86_REG_ESI); ecx = u.reg_read(X.UC_X86_REG_ECX)
        if op in (0x1132, 0x1134, 0x1135):
            if ecx & 0x80000000:  # .900H (S228): the request's selector:offset (the VxD maps the selector's base)
                ecx &= 0x7FFFFFFF; esi = self.lin(esi >> 16, esi & 0xFFFF)
            pkt = self.rd(esi, ecx)
            self.events.append(('vxd', op, pkt))
            ans = self.vxd_answer.get(op, 1)
            if op == 0x1134: ans = self.stretch_answer
            u.reg_write(X.UC_X86_REG_ECX, ans)
        elif op == 0x1112:
            self.events.append(('vxd', op, (u.reg_read(X.UC_X86_REG_EBX), ecx, esi, u.reg_read(X.UC_X86_REG_EDI))))
        else:
            self.events.append(('vxd', op, ecx))
    # ---- a far Pascal call into the driver: args = [(bytes, value)] in declaration order
    def call(self, ordinal_or_name, args, maxins=200_000_000):
        if isinstance(ordinal_or_name, int): seg, off = self.ne.entries[ordinal_or_name]
        else:
            seg, off = self.syms[ordinal_or_name]
        u = self.u
        sp = 0xFFF0; stk = []
        for size, v in args:
            if size == 2: stk.append(struct.pack('<H', v & 0xFFFF))
            elif size == 4: stk.append(struct.pack('<I', v & 0xFFFFFFFF))
            else: raise Exception(size)
        body = b''.join(reversed(stk))   # the first argument is pushed first: highest address
        frame = struct.pack('<HH', self.end_stub, SEL_STUB) + body
        self.last_body = body
        sp -= len(frame); self.wr(STACK_BASE + sp, frame)
        u.reg_write(X.UC_X86_REG_SS, SEL_STACK); u.reg_write(X.UC_X86_REG_ESP, sp)
        u.reg_write(X.UC_X86_REG_DS, SEL_DATA); u.reg_write(X.UC_X86_REG_ES, SEL_DATA)
        u.reg_write(X.UC_X86_REG_FS, 0); u.reg_write(X.UC_X86_REG_GS, 0)
        u.reg_write(X.UC_X86_REG_EFLAGS, 0x202 & ~0x200)
        u.reg_write(X.UC_X86_REG_CS, SEL_CODE)
        keep = {X.UC_X86_REG_ESI: 0x5A5A1357, X.UC_X86_REG_EDI: 0xA5A52468, X.UC_X86_REG_EBP: 0x3C3C1111}
        for r_, v_ in keep.items(): u.reg_write(r_, v_)
        u.emu_start(off, STUB_BASE + self.end_stub + 2, count=maxins)
        for r_, v_ in keep.items():
            assert u.reg_read(r_) & 0xFFFF == v_ & 0xFFFF, ('register not preserved', r_, hex(u.reg_read(r_)))
            if u.reg_read(r_) != v_: self.hi32 += 1
        assert u.reg_read(X.UC_X86_REG_DS) == SEL_DATA, ('DS not preserved', hex(u.reg_read(X.UC_X86_REG_DS)))
        ip = u.reg_read(X.UC_X86_REG_EIP); cs = u.reg_read(X.UC_X86_REG_CS)
        assert cs == SEL_STUB and ip == self.end_stub + 2, ('did not return', hex(cs), hex(ip))
        assert u.reg_read(X.UC_X86_REG_SP) == 0xFFF0, ('stack', hex(u.reg_read(X.UC_X86_REG_SP)))
        return u.reg_read(X.UC_X86_REG_AX) | (u.reg_read(X.UC_X86_REG_DX) << 16)
