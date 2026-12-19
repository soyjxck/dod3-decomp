"""lift.py: the lifted bodies, found by address, and the two kinds of copy made of them (shared by gen.py and try.py).

  Lift().body(addr)     the lifted text of a function
  Lift().closure(...)   the functions it calls, to a depth
  overlay_copy(...)     the body over the check's overlay, as chk_<addr>
  plain_copy(...)       the body as it is, under its own name (func_<addr>, or _lifted for a hooked one)
An index of where each body starts is kept in <D3_DB>/lift_index.json (made once for each lift, in 10 s).
"""
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import config  # noqa: E402

ROOT = config.ROOT
PRISTINE = config.lift()
RX_DEF = re.compile(rb"^void func_([0-9A-F]{8})(?:_lifted)?\(ppu_context\* ctx\) \{", re.M)


class Lift:
    def __init__(self):
        p = os.path.join(config.DB, "lift_index.json")
        import hashlib
        digest = hashlib.sha256()
        for u in range(14):
            with open(self.path(u), "rb") as f:
                digest.update(os.fstat(f.fileno()).st_size.to_bytes(8, "little"))
                for block in iter(lambda: f.read(1 << 20), b""):
                    digest.update(block)
        try:
            with open(p) as f:
                d = json.load(f)
        except (FileNotFoundError, json.JSONDecodeError):
            d = {}
        if d.get("lift") == os.path.abspath(PRISTINE) and d.get("sha256") == digest.hexdigest():
            self.where = {k: tuple(v) for k, v in d["where"].items()}
            self.pre_len = d["pre_len"]
        else:
            self.where, self.pre_len = {}, None
            for u in range(14):
                t = open(self.path(u), "rb").read()
                ms = list(RX_DEF.finditer(t))
                if self.pre_len is None:
                    self.pre_len = ms[0].start()
                for m in ms:
                    e = t.index(b"\n}", m.start()) + 2
                    self.where.setdefault(m.group(1).decode(), (u, m.start(), e - m.start()))
            os.makedirs(os.path.dirname(p), exist_ok=True)
            json.dump({"lift": os.path.abspath(PRISTINE), "sha256": digest.hexdigest(),
                       "where": self.where, "pre_len": self.pre_len}, open(p, "w"))
        self.cache = {}

    @staticmethod
    def path(u):
        return os.path.join(PRISTINE, "ppu_recomp_%03d.cpp" % u)

    def preamble(self):
        return open(self.path(0), "rb").read(self.pre_len).decode("latin-1")

    def body(self, addr):
        if addr not in self.cache:
            u, at, n = self.where[addr]
            with open(self.path(u), "rb") as f:
                f.seek(at)
                self.cache[addr] = f.read(n).decode("latin-1")
        return self.cache[addr]

    def callees(self, addr):
        t = self.body(addr)
        return sorted({c for c in re.findall(r"\bfunc_([0-9A-F]{8})(?=\(ctx\)|;)", t[60:]) if c != addr})

    def closure(self, addrs, depth, limit=10 ** 9, skip=()):
        """The functions reached by direct calls from addrs, breadth first, to a depth, at most limit of them."""
        got = {a: 0 for a in addrs if a in self.where}
        edge = list(got)
        for d in range(depth):
            nxt = []
            for a in edge:
                for c in self.callees(a):
                    if c in self.where and c not in got and c not in skip and len(got) < limit:
                        got[c] = d + 1
                        nxt.append(c)
            edge = nxt
        return sorted(got)


# imports a body may call in the check and in the replay as if they did nothing and answered 0: sys_lwmutex_lock,
# sys_lwmutex_unlock, sys_lwmutex_trylock
HARMLESS = {0x1573DC3F: 0, 0x1BC200F4: 0, 0xAEB78725: 0}

OVERLAY_PRE = r'''
/* ---- the copies' memory: the check's overlay ---- */
#undef vm_read8
#undef vm_read16
#undef vm_read32
#undef vm_read64
#undef vm_write8
#undef vm_write16
#undef vm_write32
#undef vm_write64
#define vm_read8(a)  MemOverlay::r8((uint32_t)(a))
#define vm_read16(a) MemOverlay::r16((uint32_t)(a))
#define vm_read32(a) MemOverlay::r32((uint32_t)(a))
#define vm_read64(a) MemOverlay::r64((uint32_t)(a))
#define vm_write8(a, v)  MemOverlay::w8((uint32_t)(a), (uint8_t)(v))
#define vm_write16(a, v) MemOverlay::w16((uint32_t)(a), (uint16_t)(v))
#define vm_write32(a, v) MemOverlay::w32((uint32_t)(a), (uint32_t)(v))
#define vm_write64(a, v) MemOverlay::w64((uint32_t)(a), (uint64_t)(v))
#undef PPU_FRAME_INIT
#undef PPU_RUN_VARS
#undef PPU_RUN
#define PPU_FRAME_INIT(sp, lo, hi)
#define PPU_RUN_VARS(k)
#define PPU_RUN(k, reg, lo, span, bits) ((void)0)
#undef PPU_FR8
#undef PPU_FR16
#undef PPU_FR32
#undef PPU_FR64
#undef PPU_FW8
#undef PPU_FW16
#undef PPU_FW32
#undef PPU_FW64
#undef PPU_RR8
#undef PPU_RR16
#undef PPU_RR32
#undef PPU_RR64
#undef PPU_RW8
#undef PPU_RW16
#undef PPU_RW32
#undef PPU_RW64
#define PPU_FR8(e, a)      vm_read8(a)
#define PPU_FR16(e, a)     vm_read16(a)
#define PPU_FR32(e, a)     vm_read32(a)
#define PPU_FR64(e, a)     vm_read64(a)
#define PPU_FW8(e, a, v)   vm_write8(a, v)
#define PPU_FW16(e, a, v)  vm_write16(a, v)
#define PPU_FW32(e, a, v)  vm_write32(a, v)
#define PPU_FW64(e, a, v)  vm_write64(a, v)
#define PPU_RR8(k, e, a)   vm_read8(a)
#define PPU_RR16(k, e, a)  vm_read16(a)
#define PPU_RR32(k, e, a)  vm_read32(a)
#define PPU_RR64(k, e, a)  vm_read64(a)
#define PPU_RW8(k, e, a, v)   vm_write8(a, v)
#define PPU_RW16(k, e, a, v)  vm_write16(a, v)
#define PPU_RW32(k, e, a, v)  vm_write32(a, v)
#define PPU_RW64(k, e, a, v)  vm_write64(a, v)
#undef VM_RAW_LD
#undef VM_RAW_ST
#define VM_RAW_LD(T, ea) ({ T _v; MemOverlay::rd((uint32_t)(ea), &_v, sizeof _v); _v; })
#define VM_RAW_ST(T, ea, val) do { T _v = (val); MemOverlay::wr((uint32_t)(ea), &_v, sizeof _v); } while (0)
static inline const uint8_t* chk_line(uint8_t* tmp, uint32_t ea) { MemOverlay::rd(ea, tmp, 16); return tmp; }
static inline int chk_stwcx32(uint64_t ea, uint32_t expected, uint32_t val)
{
    if (MemOverlay::r32((uint32_t)ea) != expected) return 0;
    MemOverlay::w32((uint32_t)ea, val);
    return 1;
}
static inline int chk_stdcx64(uint64_t ea, uint64_t expected, uint64_t val)
{
    if (MemOverlay::r64((uint32_t)ea) != expected) return 0;
    MemOverlay::w64((uint32_t)ea, val);
    return 1;
}
extern thread_local void (*t_chk_tramp)(void*);
#undef DRAIN_TRAMPOLINE
#define DRAIN_TRAMPOLINE(ctx) do { while (t_chk_tramp) { void (*_f)(void*) = t_chk_tramp; t_chk_tramp = 0; _f((void*)(ctx)); } } while (0)
static inline void chk_icall(ppu_context* ctx) { dod3_ovl_call(ctx, (uint32_t)ctx->ctr & ~3u); DRAIN_TRAMPOLINE(ctx); }
void dod3_ovl_register(uint32_t addr, void (*fn)(ppu_context*));
#define ppu_timebase_now() 0x123456789ull
'''


def overlay_copy(lift, addr, have):
    """The body over the overlay, as chk_<addr>; calls go to the copies in `have`, or give the check up."""
    t = lift.body(addr)
    t = re.sub(r"^void func_([0-9A-F]{8})(_lifted)?\(ppu_context\* ctx\) \{", r"void chk_\1(ppu_context* ctx) {", t)
    t = re.sub(r"\bfunc_([0-9A-F]{8})\(ctx\)", lambda m: "chk_%s(ctx)" % m.group(1) if m.group(1) in have else
               'dod3_ovl_give_up(0x%su, "a call to")' % m.group(1), t)
    t = re.sub(r"g_trampoline_fn = \(void\(\*\)\(void\*\)\)func_([0-9A-F]{8});",
               lambda m: "t_chk_tramp = (void(*)(void*))chk_%s;" % m.group(1) if m.group(1) in have else
               'dod3_ovl_give_up(0x%su, "a jump to");' % m.group(1), t)
    t = re.sub(r"\bps3_indirect_call\(ctx\)", "chk_icall(ctx)", t)
    t = re.sub(r"\bps3_indirect_call_to\(ctx,[^;]*;", 'dod3_ovl_give_up((uint32_t)ctx->lr, "a computed call");', t)

    def hle(m):
        nid = int(m.group(1), 16)
        return "ctx->gpr[3] = 0;" if nid in HARMLESS else "dod3_ovl_import(0x%Xu, ctx);" % nid
    t = re.sub(r"\bps3_hle_call\((0x[0-9A-Fa-f]+)[uU]?, *ctx\);", hle, t)
    t = re.sub(r"\blv2_syscall\(ctx\)", "dod3_ovl_syscall(ctx)", t)
    t = t.replace("ppu_stwcx32(", "chk_stwcx32(").replace("ppu_stdcx64(", "chk_stdcx64(")
    t = re.sub(r"memcpy\(&(\w+), vm_base \+ \(uint32_t\)ea, (\d+)\)", r"MemOverlay::rd((uint32_t)ea, &\1, \2)", t)
    t = re.sub(r"memcpy\(vm_base \+ \(uint32_t\)ea, &(\w+), (\d+)\)", r"MemOverlay::wr((uint32_t)ea, &\1, \2)", t)
    t = re.sub(r"(ppu_lv[lr]x)\(&(\w+), vm_base \+ \(uint32_t\)\(ea & ~0xFULL\),",
               r"uint8_t _l[16]; \1(&\2, chk_line(_l, (uint32_t)(ea & ~0xFULL)),", t)
    t = re.sub(r"memset\(vm_base \+ \(uint32_t\)ea, 0, 128\);", r"{ uint8_t _z[128] = {0}; MemOverlay::wr((uint32_t)ea, _z, 128); }", t)
    t = re.sub(r"uint8_t\* m = vm_base \+ \(uint32_t\)\(ea & ~0xFULL\);([^\n]*)\}\n",
               r"uint8_t m[16]; MemOverlay::rd((uint32_t)(ea & ~0xFULL), m, 16);\1 MemOverlay::wr((uint32_t)(ea & ~0xFULL), m, 16); }\n", t)
    t = t.replace("uint8_t* const vm_base = ppu_vm_base_now();", "dod3_ovl_path(0x%su);" % addr)
    t = re.sub(r"^(loc_([0-9A-F]{8}):)", r"\1 dod3_ovl_path(0x\2u);", t, flags=re.M)
    left = re.search(r"\bvm_base\b", t)
    if left:
        raise SystemExit("func_%s: a use of vm_base this tool does not know: %s" % (addr, t[max(0, left.start() - 80):left.start() + 80]))
    return t


def plain_copy(lift, addr, as_lifted):
    t = lift.body(addr)
    name = "func_%s_lifted" % addr if as_lifted else "func_%s" % addr
    return re.sub(r"^void func_[0-9A-F]{8}(_lifted)?\(", "void %s(" % name, t)


def fn_sources():
    """The decompiled functions: every src/fn/*.cpp with a line `// D3FN <address> <name> ret=<...> [depth=n]`."""
    out = []
    d = os.path.join(ROOT, "src", "fn")
    for f in sorted(os.listdir(d)) if os.path.isdir(d) else []:
        if not f.endswith(".cpp"):
            continue
        for line in open(os.path.join(d, f), encoding="utf-8", errors="replace"):
            m = re.match(r"//\s*D3FN\s+([0-9A-Fa-f]{6,8})\s+(\w+)\s+ret=([\w,]+)(.*)", line)
            if m:
                o = dict(x.split("=", 1) for x in m.group(4).split() if "=" in x)
                out.append({"addr": m.group(1).upper().zfill(8), "name": m.group(2), "ret": m.group(3),
                            "depth": int(o.get("depth", "3")), "file": f, "state": o.get("state", "done"), "unused": o.get("unused", "")})
    return out


RET = {"r3": "DECOMP_RET_R3", "r3_64": "DECOMP_RET_R3_64", "r4": "DECOMP_RET_R4", "f1": "DECOMP_RET_F1", "v2": "DECOMP_RET_V2",
       "none": "DECOMP_RET_NONE"}


def write_if_changed(path, text):
    b = text.encode("latin-1")
    if os.path.exists(path) and open(path, "rb").read() == b:
        return False
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b)
    return True
