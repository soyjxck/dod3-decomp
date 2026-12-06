/*
 * replay: one function's recorded calls, without the game.
 *
 *   <case>.exe <file.rec> [--fuzz n] [--bench n] [--only k] [-v]
 *
 * Linked with one function's case (tools/try.py makes it): the lifted body
 * and what it calls, as the game runs them; the same over the overlay; and
 * the native body over both memories.
 *
 *   1. every recorded call: the lifted copy must leave what it left in the
 *      game (the recording is good), and the native body must leave the same.
 *   2. --fuzz n: n more calls made from the recorded ones with some of the
 *      numbers they read changed a little; both bodies get the same.
 *   3. --bench n: the calls again on real memory (4 GB of address space, only
 *      the pages touched get memory), n rounds, the lifted body and the native
 *      one by turns, in processor cycles. The native body's results are
 *      compared here too.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <intrin.h>
#include <map>
#include <stdio.h>
#include <string>
#include <unordered_map>
#include <vector>

extern "C" uint8_t* vm_base;
static bool rec_backing(uint32_t block, uint8_t* out);
static void path_hook(uint32_t id);
#define D3_OVL_PATH_HOOK(id) path_hook(id)
#define D3_OVL_BACKING(block, out) rec_backing((block), (out))
#include "cpu/decomp_overlay.h"
#include "ppu_vm_fast.h"

extern const DecompFn d3_case;
extern const uint32_t d3_labels[];      /* the labels of the function itself, 0 at the end */

/* ---- what the lifted code needs of the runtime ---- */
extern "C" {
uint8_t* vm_base;
unsigned char g_ppu_vm_page[65536];
PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*);
int vm_inline_ok = 1;
uint32_t ppu_vm_size = 0, ppu_hle_inject_base = 0;
uint64_t ppu_timebase_now(void) { return 0x123456789ull; }
}
thread_local void (*t_chk_tramp)(void*);
static void missing(uint32_t a, const char* what);
extern "C" uint8_t vm_read8_slow(uint64_t a) { return vm_base[(uint32_t)a]; }
extern "C" uint16_t vm_read16_slow(uint64_t a) { return MemDirect::r16((uint32_t)a); }
extern "C" uint32_t vm_read32_slow(uint64_t a) { return MemDirect::r32((uint32_t)a); }
extern "C" uint64_t vm_read64_slow(uint64_t a) { return MemDirect::r64((uint32_t)a); }
extern "C" void vm_write8_slow(uint64_t a, uint8_t v) { MemDirect::w8((uint32_t)a, v); }
extern "C" void vm_write16_slow(uint64_t a, uint16_t v) { MemDirect::w16((uint32_t)a, v); }
extern "C" void vm_write32_slow(uint64_t a, uint32_t v) { MemDirect::w32((uint32_t)a, v); }
extern "C" void vm_write64_slow(uint64_t a, uint64_t v) { MemDirect::w64((uint32_t)a, v); }
#undef vm_read8
#undef vm_read16
#undef vm_read32
#undef vm_read64
#undef vm_write8
#undef vm_write16
#undef vm_write32
#undef vm_write64
extern "C" uint8_t vm_read8(uint64_t a) { return vm_read8_slow(a); }
extern "C" uint16_t vm_read16(uint64_t a) { return vm_read16_slow(a); }
extern "C" uint32_t vm_read32(uint64_t a) { return vm_read32_slow(a); }
extern "C" uint64_t vm_read64(uint64_t a) { return vm_read64_slow(a); }
extern "C" void vm_write8(uint64_t a, uint8_t v) { vm_write8_slow(a, v); }
extern "C" void vm_write16(uint64_t a, uint16_t v) { vm_write16_slow(a, v); }
extern "C" void vm_write32(uint64_t a, uint32_t v) { vm_write32_slow(a, v); }
extern "C" void vm_write64(uint64_t a, uint64_t v) { vm_write64_slow(a, v); }
extern "C" int ppu_stwcx32_ctx(ppu_context*, uint64_t a, uint32_t e, uint32_t v)
{
    if (MemDirect::r32((uint32_t)a) != e) return 0;
    MemDirect::w32((uint32_t)a, v);
    return 1;
}
extern "C" int ppu_stdcx64_ctx(ppu_context*, uint64_t a, uint64_t e, uint64_t v)
{
    if (MemDirect::r64((uint32_t)a) != e) return 0;
    MemDirect::w64((uint32_t)a, v);
    return 1;
}
extern "C" void lv2_syscall(ppu_context* ctx) { missing((uint32_t)ctx->gpr[11], "a system call"); }
extern "C" void ps3_hle_call(unsigned int nid, ppu_context* ctx)
{
    if (nid == 0x1573DC3Fu || nid == 0x1BC200F4u || nid == 0xAEB78725u) ctx->gpr[3] = 0;
    else missing(nid, "an import");
}
struct PlainFn { uint32_t addr; void (*fn)(ppu_context*); };
extern const PlainFn d3_plain[];
extern "C" void ps3_indirect_call(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->ctr & ~3u;
    static std::unordered_map<uint32_t, void (*)(ppu_context*)> m;
    if (m.empty())
        for (const PlainFn* p = d3_plain; p->fn; p++) m[p->addr] = p->fn;
    const auto it = m.find(a);
    if (it == m.end()) return missing(a, "a call through a pointer to");
    it->second(ctx);
    dod3_drain(ctx);
}
extern "C" void ps3_indirect_call_to(ppu_context*, uint32_t a) { missing(a, "a computed call to"); }
void d3_plain_missing(uint32_t a) { missing(a, "a call to"); }

static std::unordered_map<uint32_t, int> s_reached;
static void path_hook(uint32_t id) { s_reached[id]++; }

/* ---- the recording ---- */
struct Call {
    OvlRecord h;
    ppu_context in, out;
    std::vector<OvlRecRead> r;
    std::vector<OvlRecWrite> w;
};
static std::vector<Call> s_calls;
static std::unordered_map<uint32_t, const uint8_t*> s_mem;      /* the current call's blocks */
static bool rec_backing(uint32_t block, uint8_t* out)
{
    const auto it = s_mem.find(block);
    if (it == s_mem.end()) return false;
    memcpy(out, it->second, 16);
    return true;
}
static void take(const Call& c)
{
    s_mem.clear();
    for (const OvlRecRead& r : c.r) s_mem[r.ea] = r.b;
}

static bool load(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    Call c;
    while (fread(&c.h, sizeof c.h, 1, f) == 1) {
        if (c.h.magic != kOvlMagic || c.h.ctx_size != sizeof(ppu_context)) {
            printf("%s: not a recording this program reads\n", path);
            fclose(f);
            return false;
        }
        c.r.resize(c.h.nread);
        c.w.resize(c.h.nwrite);
        if (fread(&c.in, sizeof c.in, 1, f) != 1 || fread(&c.out, sizeof c.out, 1, f) != 1) break;
        if (c.h.nread && fread(c.r.data(), sizeof(OvlRecRead), c.h.nread, f) != c.h.nread) break;
        if (c.h.nwrite && fread(c.w.data(), sizeof(OvlRecWrite), c.h.nwrite, f) != c.h.nwrite) break;
        s_calls.push_back(c);
    }
    fclose(f);
    return true;
}

/* ---- real memory for the bench: pages come when touched ---- */
static LONG CALLBACK on_fault(EXCEPTION_POINTERS* e)
{
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && e->ExceptionRecord->NumberParameters >= 2) {
        const uint64_t a = e->ExceptionRecord->ExceptionInformation[1];
        if (vm_base && a >= (uint64_t)vm_base && a < (uint64_t)vm_base + 0x100010000ull &&
            VirtualAlloc((void*)(a & ~0xFFFull), 4096, MEM_COMMIT, PAGE_READWRITE))
            return EXCEPTION_CONTINUE_EXECUTION;
        fprintf(stderr, "access outside guest memory at %p (guest %llX)\n", (void*)a, (unsigned long long)(a - (uint64_t)vm_base));
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static LONG CALLBACK on_crash(EXCEPTION_POINTERS* e)
{
    void* st[24];
    const unsigned n = CaptureStackBackTrace(0, 24, st, NULL);
    fprintf(stderr, "crash %08lX at %p (image %p) accessing %p\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress,
            (void*)GetModuleHandleA(NULL), (void*)e->ExceptionRecord->ExceptionInformation[1]);
    for (unsigned i = 0; i < n; i++) fprintf(stderr, "  %llX\n", (unsigned long long)((char*)st[i] - (char*)GetModuleHandleA(NULL)));
    return EXCEPTION_EXECUTE_HANDLER;
}
struct Missing {};
static bool s_bench;
static uint32_t s_missing_at;
static const char* s_missing_what;
static void missing(uint32_t a, const char* what)
{
    s_missing_at = a;
    s_missing_what = what;
    if (s_bench) throw Missing();
    fprintf(stderr, "%s %08X, outside the bench\n", what, a);
    exit(3);
}
static void put(const Call& c)
{
    for (const OvlRecRead& r : c.r) memcpy(vm_base + r.ea, r.b, 16);
}
static __attribute__((noinline)) bool timed(void (*fn)(ppu_context*), ppu_context* ctx, uint64_t* cyc)
{
    g_trampoline_fn = nullptr;
    unsigned aux;
    try {
        _mm_lfence();
        const uint64_t t0 = __rdtsc();
        fn(ctx);
        dod3_drain(ctx);
        const uint64_t t1 = __rdtscp(&aux);
        *cyc = t1 - t0;
    } catch (const Missing&) {
        return false;
    }
    return true;
}
static bool scratch(uint32_t ea, uint32_t sp) { return ea < sp + 0x70 && ea >= sp - 0x10000; }

static OvlState s_st;
static OvlBlocks s_a, s_b;

static void say_difference(const Call& c, size_t i, const char* what, bool mem, uint32_t at, const ppu_context& a, const ppu_context& b)
{
    printf("  call %zu differs in %s", i, what);
    if (mem) {
        uint8_t l[4], n[4];
        const uint32_t w = at & ~3u;
        auto word = [&](OvlBlocks& o, uint8_t* out) {
            for (int j = 0; j < 4; j++) {
                const OvlBlocks::Block* k = o.find((w + j) & ~15u, false);
                uint8_t back[16] = {};
                rec_backing((w + j) & ~15u, back);
                out[j] = k && (k->mask >> ((w + j) & 15) & 1) ? k->b[(w + j) & 15] : back[(w + j) & 15];
            }
        };
        word(s_a, l);
        word(s_b, n);
        printf(" at %08X (sp%+d): lifted %02X%02X%02X%02X, native %02X%02X%02X%02X", w, (int)(w - (uint32_t)c.in.gpr[1]), l[0], l[1], l[2],
               l[3], n[0], n[1], n[2], n[3]);
    } else {
        printf(": lifted r3 %llX f1 %.17g, native r3 %llX f1 %.17g", (unsigned long long)a.gpr[3], a.fpr[1], (unsigned long long)b.gpr[3],
               b.fpr[1]);
    }
    printf("\n    entry: r3 %08X r4 %08X r5 %08X r6 %08X r7 %08X r8 %08X f1 %.9g f2 %.9g\n", (uint32_t)c.in.gpr[3], (uint32_t)c.in.gpr[4],
           (uint32_t)c.in.gpr[5], (uint32_t)c.in.gpr[6], (uint32_t)c.in.gpr[7], (uint32_t)c.in.gpr[8], c.in.fpr[1], c.in.fpr[2]);
}

int main(int argc, char** argv)
{
    int fuzz = 0, bench = 20, only = -1;
    bool verbose = false;
    if (argc < 2) return printf("usage: %s <file.rec> [--fuzz n] [--bench n] [--only k] [-v]\n", argv[0]), 2;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "--fuzz") && i + 1 < argc) fuzz = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--bench") && i + 1 < argc) bench = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--only") && i + 1 < argc) only = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-v")) verbose = true;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    SetUnhandledExceptionFilter(on_crash);
    memset(g_ppu_vm_page, PPU_VM_PAGE_RD | PPU_VM_PAGE_WR | PPU_VM_PAGE_ST, sizeof g_ppu_vm_page);
    if (!load(argv[1]) || s_calls.empty()) return printf("no calls in %s\n", argv[1]), 2;
    std::map<uint64_t, int> sigs;
    for (Call& c : s_calls) sigs[c.h.sig]++;
    printf("%s (%08X): %zu recorded calls, %zu paths\n", d3_case.name, d3_case.addr, s_calls.size(), sigs.size());
    const unsigned csr0 = _mm_getcsr();

    /* 1. the recorded calls */
    size_t ok = 0, differ = 0, gave = 0, stale = 0, shown = 0;
    std::map<std::string, int> whys;
    std::map<uint32_t, int> unfollowed;
    size_t told = 0;
    auto compare = [&](const Call& c, size_t i, bool recorded) -> int {
        ppu_context a = c.in, b = c.in;
        _mm_setcsr(c.h.mxcsr ? c.h.mxcsr : csr0);
        const bool ra = ovl_run(s_st, s_a, nullptr, d3_case.lifted_check, &a);
        if (!ra) {
            _mm_setcsr(csr0);
            if (recorded) {
                char t[120];
                snprintf(t, sizeof t, "lifted: %s %08X", s_st.why, s_st.gave_up_at);
                whys[t]++;
                if (!strncmp(s_st.why, "a call to", 9) || !strncmp(s_st.why, "a jump to", 9)) unfollowed[s_st.gave_up_at]++;
            }
            return recorded ? 2 : 0;
        }
        if (recorded) {                    /* would a body that does nothing be told from the right one? */
            static OvlBlocks none;
            none.reset(14);
            uint32_t at = 0;
            const char* what = nullptr;
            if (!ovl_same_memory(s_st, s_a, none, (uint32_t)c.in.gpr[1], &at) || !ovl_same_regs(d3_case.ret, a, c.in, &what)) told++;
        }
        const bool rb = ovl_run(s_st, s_b, nullptr, d3_case.native_check, &b);
        _mm_setcsr(csr0);
        if (!rb) {
            char t[120];
            snprintf(t, sizeof t, "native: %s %08X", s_st.why, s_st.gave_up_at);
            whys[t]++;
            return recorded ? 3 : 0;
        }
        if (recorded)
            for (const OvlRecWrite& w : c.w)
                for (int j = 0; j < 16; j++)
                    if ((w.mask >> j & 1) && !scratch(w.ea + j, (uint32_t)c.in.gpr[1])) {
                        const OvlBlocks::Block* k = s_a.find(w.ea, false);
                        if (!k || !(k->mask >> j & 1) || k->b[j] != w.b[j]) return 4;
                    }
        uint32_t at = 0;
        const char* what = "memory";
        const bool mem = ovl_same_memory(s_st, s_a, s_b, (uint32_t)c.in.gpr[1], &at);
        if (mem && ovl_same_regs(d3_case.ret, a, b, &what)) return 0;
        if (shown++ < (verbose ? 100u : 8u)) say_difference(c, i, what, !mem, at, a, b);
        return 1;
    };
    for (size_t i = 0; i < s_calls.size(); i++) {
        if (only >= 0 && (size_t)only != i) continue;
        take(s_calls[i]);
        switch (compare(s_calls[i], i, true)) {
        case 0: ok++; break;
        case 1: differ++; break;
        case 4: stale++; break;
        default: gave++;
        }
    }
    printf("same: %zu, different: %zu, could not be run: %zu, recording not reproduced: %zu\n", ok, differ, gave, stale);
    for (auto& w : whys) printf("  %d x %s\n", w.second, w.first.c_str());
    auto labels = [&](const char* when) {
        size_t total = 0, hit = 0;
        std::string never;
        for (const uint32_t* l = d3_labels; *l; l++) {
            total++;
            if (s_reached.count(*l)) hit++;
            else {
                char t[12];
                snprintf(t, sizeof t, " %06X", *l);
                if (never.size() < 400) never += t;
            }
        }
        printf("labels of the function reached by %s: %zu of %zu%s%s\n", when, hit, total, never.empty() ? "" : "; never:", never.c_str());
    };
    labels("the recorded calls");
    printf("a body that does nothing would differ in %zu of these calls\n", told);
    for (auto& u : unfollowed) printf("missing-call %08X\n", u.first);

    /* 2. made calls */
    size_t fok = 0, fdiff = 0;
    uint64_t x = 88172645463325252ull;
    auto rnd = [&]() { x ^= x << 13; x ^= x >> 7; x ^= x << 17; return x; };
    for (int k = 0; k < fuzz; k++) {
        Call c = s_calls[rnd() % s_calls.size()];
        for (int t = 0; t < 1 + (int)(rnd() % 6); t++) {
            if (rnd() % 3 == 0) {                         /* an argument that is a flag, a byte, a count */
                uint64_t& g = c.in.gpr[4 + rnd() % 7];
                if (g < 0x10000) g = rnd() % 3 ? rnd() % 4 : rnd() % 2 ? rnd() % 256 : g ? rnd() % g : 1;
            } else if (!c.r.empty() && rnd() % 4) {
                OvlRecRead& r = c.r[rnd() % c.r.size()];
                const int o = (int)(rnd() % 4) * 4;
                uint32_t v;
                memcpy(&v, r.b + o, 4);
                v = __builtin_bswap32(v);
                const uint32_t ex = v >> 23 & 0xFF;
                if (ex >= 100 && ex <= 150) v = rnd() % 8 ? v ^ (uint32_t)(rnd() & 0x80FFFFFF) : 0;   /* a float of an ordinary size */
                else if (v < 256 && rnd() % 2) v = (uint32_t)(rnd() % 4);                             /* a flag or a small count */
                else continue;
                v = __builtin_bswap32(v);
                memcpy(r.b + o, &v, 4);
            } else {
                const int f = 1 + (int)(rnd() % 8);
                c.in.fpr[f] = (double)((float)c.in.fpr[f] * (1.0f + (float)((int)(rnd() % 2001) - 1000) / 900.0f));
            }
        }
        take(c);
        const int r = compare(c, 1000000 + (size_t)k, false);
        if (r == 1) fdiff++;
        else fok++;
    }
    if (fuzz) {
        printf("made calls: %zu same or not runnable, %zu different\n", fok, fdiff);
        labels("the made calls too");
    }

    /* 3. real memory */
    if (bench > 0) {
        vm_base = (uint8_t*)VirtualAlloc(NULL, 0x100010000ull, MEM_RESERVE, PAGE_NOACCESS);
        AddVectoredExceptionHandler(1, on_fault);
        if (!vm_base) return printf("no address space\n"), 2;
        s_bench = true;
        std::vector<double> l(s_calls.size(), 1e18), n(s_calls.size(), 1e18);
        size_t bad = 0, skipped = 0;
        for (int round = 0; round < bench; round++) {
            for (size_t i = 0; i < s_calls.size(); i++) {
                const Call& c = s_calls[i];
                _mm_setcsr(c.h.mxcsr ? c.h.mxcsr : csr0);
                for (int which = 0; which < 2; which++) {
                    ppu_context ctx = c.in;
                    put(c);
                    uint64_t cyc = 0;
                    if (!timed(which ? d3_case.native : d3_case.lifted, &ctx, &cyc)) {
                        skipped++;
                        break;
                    }
                    double& best = which ? n[i] : l[i];
                    if ((double)cyc < best) best = (double)cyc;
                    if (which && !round) {
                        bool same = true;
                        for (const OvlRecWrite& w : c.w)
                            for (int j = 0; j < 16; j++)
                                if ((w.mask >> j & 1) && !scratch(w.ea + j, (uint32_t)c.in.gpr[1]) && vm_base[w.ea + j] != w.b[j]) same = false;
                        if (!same) bad++;
                    }
                }
                _mm_setcsr(csr0);
            }
        }
        double tl = 0, tn = 0;
        size_t m = 0;
        for (size_t i = 0; i < s_calls.size(); i++)
            if (l[i] < 1e17 && n[i] < 1e17) tl += l[i], tn += n[i], m++;
        printf("on real memory: %zu calls differ in memory, %zu runs not possible%s%s\n", bad, skipped, s_missing_what ? ": " : "",
               s_missing_what ? s_missing_what : "");
        if (s_missing_what && (!strncmp(s_missing_what, "a call", 6))) printf("missing-call %08X\n", s_missing_at);
        if (m) printf("speed: lifted %.0f cycles a call, native %.0f: %.2f times as fast (best of %d rounds, warm caches, %zu calls)\n", tl / m,
                      tn / m, tl / tn, bench, m);
        if (bad) differ += bad;
    }
    const bool tells = told * 20 >= ok && told > 0;
    if (!tells) printf("NOT ENOUGH: these calls cannot tell a right body from an empty one (is ret= complete?)\n");
    const bool pass = !differ && !fdiff && !gave && !stale && ok && tells;
    printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
