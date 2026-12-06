"""Recorded calls as Python objects, so that calls for paths nobody recorded can be made from them."""
import copy
import struct

H = struct.Struct('<IIIIIIIIQ')


class Call:
    def __init__(self, h, ctx_in, ctx_out, mem):
        self.h, self.ctx, self.out, self.mem = h, bytearray(ctx_in), bytearray(ctx_out), mem

    def copy(self):
        return Call(self.h, bytes(self.ctx), bytes(self.out), {k: bytearray(v) for k, v in self.mem.items()})

    def gpr(self, i):
        return struct.unpack_from('<Q', self.ctx, 8 * i)[0]

    def set_gpr(self, i, v):
        struct.pack_into('<Q', self.ctx, 8 * i, v)

    def set_fpr(self, i, v):
        struct.pack_into('<d', self.ctx, 256 + 8 * i, v)

    def has(self, a, n=4):
        return all((x & ~15) in self.mem for x in range(a, a + n))

    def rd(self, a, n):
        out = bytearray()
        for x in range(a, a + n):
            out.append(self.mem[x & ~15][x & 15])
        return bytes(out)

    def wr(self, a, b):
        for i, x in enumerate(b):
            y = a + i
            blk = self.mem.setdefault(y & ~15, bytearray(16))
            blk[y & 15] = x

    def r32(self, a):
        return struct.unpack('>I', self.rd(a, 4))[0]

    def r16(self, a):
        return struct.unpack('>H', self.rd(a, 2))[0]

    def r8(self, a):
        return self.rd(a, 1)[0]

    def rf(self, a):
        return struct.unpack('>f', self.rd(a, 4))[0]

    def w32(self, a, v):
        self.wr(a, struct.pack('>I', v & 0xFFFFFFFF))

    def w16(self, a, v):
        self.wr(a, struct.pack('>H', v & 0xFFFF))

    def w8(self, a, v):
        self.wr(a, bytes([v & 255]))

    def wf(self, a, v):
        self.wr(a, struct.pack('>f', v))

    def fill(self, a, n):
        """make sure these bytes exist (zeros where they did not)"""
        for x in range(a & ~15, a + n, 16):
            self.mem.setdefault(x, bytearray(16))


def load(path):
    d = open(path, 'rb').read()
    calls, i = [], 0
    while i + H.size <= len(d):
        h = H.unpack_from(d, i)
        magic, size, addr, ret, csr, nr, nw, cs, sig = h
        j = i + H.size
        a, b = d[j:j + cs], d[j + cs:j + 2 * cs]
        j += 2 * cs
        mem = {}
        for k in range(nr):
            ea, = struct.unpack_from('<I', d, j)
            mem[ea] = bytearray(d[j + 4:j + 20])
            j += 20
        calls.append(Call(h, a, b, mem))
        i += size
    return calls


def save(path, calls):
    """without the recorded writes: the lifted code's own are what counts"""
    with open(path, 'wb') as f:
        for n, c in enumerate(calls):
            magic, size, addr, ret, csr, nr, nw, cs, sig = c.h
            size = H.size + 2 * cs + 20 * len(c.mem)
            f.write(H.pack(magic, size, addr, ret, csr, len(c.mem), 0, cs, n + 1))
            f.write(c.ctx)
            f.write(c.out)
            for ea in sorted(c.mem):
                f.write(struct.pack('<I', ea) + bytes(c.mem[ea]))
