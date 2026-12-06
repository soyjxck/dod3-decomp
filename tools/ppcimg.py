"""ppcimg.py: the executable's image, its function list, and one linear pass over each function's code.

Shared by the inventory tools. The pass follows constants through registers (lis/addi/ori/lwz off the TOC), so a
function's address constants, its direct calls and its branches out are known without a disassembler.
"""
import bisect
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import config  # noqa: E402

DB = config.DB

TEXT_LO, TEXT_HI = 0x10200, 0x157fc00
OPD_LO, OPD_HI = 0x192d240, 0x1979078
RO_LO, RO_HI = 0x157fc00, 0x1920000
RW_LO, RW_HI = 0x1920000, 0x19ad400      # initialised data
BSS_HI = 0x1b50598


class Image:
    def __init__(self, path=None):
        d = open(path or config.elf(), "rb").read()
        phoff, = struct.unpack(">Q", d[0x20:0x28])
        n, = struct.unpack(">H", d[0x38:0x3a])
        self.segs = []
        for i in range(n):
            t, f, off, va, pa, fs, ms, al = struct.unpack(">IIQQQQQQ", d[phoff + i * 56:phoff + i * 56 + 56])
            if t == 1 and fs:
                self.segs.append((va, va + fs, off))
        self.d = d

    def off(self, a):
        for lo, hi, o in self.segs:
            if lo <= a < hi:
                return o + a - lo
        return None

    def u32(self, a):
        o = self.off(a)
        return None if o is None or o + 4 > len(self.d) else struct.unpack_from(">I", self.d, o)[0]

    def bytes(self, a, n):
        o = self.off(a)
        return b"" if o is None else self.d[o:o + n]

    def cstr(self, a, limit=200):
        """The ASCII or big-endian UTF-16 string at a, or None."""
        b = self.bytes(a, limit * 2)
        if not b:
            return None
        m = re.match(rb"(?:\x00[\x20-\x7e]){3,}(?=\x00\x00)", b)
        if m:
            return m.group().decode("utf-16-be")
        m = re.match(rb"[\x20-\x7e\t\n]{3,}(?=\x00)", b)
        return m.group().decode("ascii").strip() if m else None


def opd_table(img):
    """{opd address: (code, toc)} and {code: [opd...]}."""
    opd, rev = {}, {}
    for a in range(OPD_LO, OPD_HI - 7, 8):
        c, t = img.u32(a), img.u32(a + 4)
        if c and TEXT_LO <= c < TEXT_HI and not c & 3:
            opd[a] = (c, t)
            rev.setdefault(c, []).append(a)
    return opd, rev


def lift_functions(lift=None):
    lift = lift or config.lift()
    """{address: unit number} of every function the lift defines, in address order, the hooked ones included."""
    out = {}
    rx = re.compile(r"^void func_([0-9A-F]{8})(?:_lifted)?\(ppu_context\* ctx\) \{")
    for u in range(14):
        with open(os.path.join(lift, "ppu_recomp_%03d.cpp" % u), encoding="latin-1") as f:
            for line in f:
                if line.startswith("void func_"):
                    m = rx.match(line)
                    if m:
                        a = int(m.group(1), 16)
                        if TEXT_LO <= a < TEXT_HI:      # (the lift also holds a few dozen false entries below the code)
                            out[a] = u
    return out


def scan(img, lo, hi, toc, watch=()):
    """One linear pass over lo..hi. Yields (pc, kind, value): call (bl), tail (b out of the range), bc (conditional
    branch out), icall (bctrl), ijmp (bctr), const (an address constant in the image), vstore (stw of a constant to
    0(reg): value = (constant, offset)), syscall."""
    img_d, o = img.d, img.off(lo)
    regs = {}
    if toc:
        regs[2] = toc
    for pc in range(lo, hi, 4):
        w = int.from_bytes(img_d[o:o + 4], "big")
        o += 4
        op = w >> 26
        if op == 18:
            li = w & 0x3fffffc
            if li & 0x2000000:
                li -= 0x4000000
            t = li if w & 2 else pc + li
            if w & 1:
                yield pc, "call", t
                if t in watch:
                    yield pc, "args", (t, dict(regs))
                for r in (0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12):
                    regs.pop(r, None)
            elif not lo <= t < hi:
                yield pc, "tail", t
        elif op == 16:
            bd = w & 0xfffc
            if bd & 0x8000:
                bd -= 0x10000
            t = bd if w & 2 else pc + bd
            if not lo <= t < hi:
                yield pc, "call" if w & 1 else "bc", t
        elif op == 19:
            x = (w >> 1) & 0x3ff
            if x == 528:
                yield pc, "icall" if w & 1 else "ijmp", 0
                if w & 1:
                    for r in (0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12):
                        regs.pop(r, None)
        elif op == 17:
            yield pc, "syscall", regs.get(11, 0)
        elif op == 15:          # addis
            rd, ra, si = (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
            if si & 0x8000:
                si -= 0x10000
            if ra == 0:
                regs[rd] = (si << 16) & 0xffffffff
            elif ra in regs:
                regs[rd] = (regs[ra] + (si << 16)) & 0xffffffff
            else:
                regs.pop(rd, None)
        elif op in (14, 12, 13):   # addi, addic
            rd, ra, si = (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
            if si & 0x8000:
                si -= 0x10000
            if op == 14 and ra == 0:
                regs[rd] = si & 0xffffffff
            elif ra in regs:
                v = (regs[ra] + si) & 0xffffffff
                regs[rd] = v
                if ra != rd or True:
                    if 0x10000 <= v < BSS_HI:
                        yield pc, "const", v
            else:
                regs.pop(rd, None)
        elif op == 24:          # ori
            rs, ra, ui = (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
            if rs in regs:
                v = regs[rs] | ui
                regs[ra] = v
                if ui and 0x10000 <= v < BSS_HI:
                    yield pc, "const", v
            else:
                regs.pop(ra, None)
        elif op == 32:          # lwz
            rd, ra, si = (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
            if si & 0x8000:
                si -= 0x10000
            v = None
            if ra in regs and ra:
                ea = (regs[ra] + si) & 0xffffffff
                if 0x10000 <= ea < BSS_HI:
                    if 0x1979078 <= ea < 0x197fc64:     # the TOC / GOT: a constant
                        v = img.u32(ea)
                        if v and 0x10000 <= v < BSS_HI:
                            yield pc, "const", v
                    else:
                        yield pc, "load", ea
            if v is not None:
                regs[rd] = v
            else:
                regs.pop(rd, None)
        elif op == 36:          # stw
            rs, ra, si = (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
            if si & 0x8000:
                si -= 0x10000
            if rs in regs and RO_LO <= regs[rs] < RW_HI:
                yield pc, "vstore", (regs[rs], si)
            if ra in regs and ra and ra != 1:
                ea = (regs[ra] + si) & 0xffffffff
                if 0x10000 <= ea < BSS_HI:
                    yield pc, "store", ea
        elif op in (48, 50, 34, 40, 42):   # lfs lfd lbz lhz lha
            ra, si = (w >> 16) & 31, w & 0xffff
            if si & 0x8000:
                si -= 0x10000
            if ra in regs and ra:
                ea = (regs[ra] + si) & 0xffffffff
                if 0x10000 <= ea < BSS_HI:
                    yield pc, "load", ea
            if op in (34, 40, 42):
                regs.pop((w >> 21) & 31, None)
        elif op == 31:
            x = (w >> 1) & 0x3ff
            if x == 444 and ((w >> 21) & 31) == ((w >> 11) & 31):   # mr
                s, a = (w >> 21) & 31, (w >> 16) & 31
                if s in regs:
                    regs[a] = regs[s]
                else:
                    regs.pop(a, None)
            elif x in (28, 60, 124, 284, 316, 412, 444, 476, 24, 536, 792, 824, 26, 58, 922, 954, 986):
                regs.pop((w >> 16) & 31, None)
            else:
                regs.pop((w >> 21) & 31, None)
        elif op in (20, 21, 23, 28, 29, 30, 25, 26, 27):
            regs.pop((w >> 16) & 31, None)
        elif op in (33, 35, 41, 43, 58, 7, 8):
            regs.pop((w >> 21) & 31, None)


def load_functions_json(folder=None):
    """ps3recomp's ppu_loader.py output for the executable (D3_ANALYSIS)."""
    return json.load(open(os.path.join(folder or config.analysis(), "EBOOT_101.functions.json")))
