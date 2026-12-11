// D3FN 009E58A8 FadeStatesTick ret=r3,f1 depth=2
// vt_0173DCC8 slot 0x154 (self, f1 = time): with a pawn (0x4C -> 0x414): its count at 0x10E0, when set, kept at 0xBC
// and above 1 raising flag 0x80000000 of 0x11C; with that flag, slot 0x130 (self, time), then each 24-byte entry of the
// array at 0x124 (count 0x128) waits out its delay (0x14), else steps by its state byte: 1 raises 0x4 by time * c0 * c1
// and past c2 counts 0x10 up, past 1 to state 2; 2 raises 0x8 by time * c3 up to c4 (entry 0 only; the others copy
// entry 0's) and at c4, or at once without a pawn count, sets it to 1 and goes to 3; 3 raises 0xC by time * c5 * c1 and
// past c6 sets it to 2 and goes back to 0. With every entry at state 0 (or none), the flag is cleared. The constants
// c0..c6 at 009E588C..009E58A4; the steps (fmuls, fmadds, fsel on a double difference) as the lifted code's.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_FadeStatesTick(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const double dt = ctx->fpr[1];
    const uint32_t vt = M::r32(s);
    const uint32_t pawn = M::r32(M::r32(s + 0x4C) + 0x414);
    if (!pawn) return;
    uint32_t n = M::r32(pawn + 0x10E0);
    if (n) {
        M::w32(s + 0xBC, n);
        n = M::r32(pawn + 0x10E0);
    }
    if ((int32_t)n > 1) M::w32(s + 0x11C, M::r32(s + 0x11C) | 0x80000000u);
    // r3 and f1 as the original leaves them: with no pawn self and the time; without the flag 0 and the time; else r3 =
    // the last entry's state byte when any entry is not at state 0, or the flags word with the flag cleared, and f1 =
    // the last value an entry's step stored (slot 0x130's f1 when there is none)
    if (!(M::r32(s + 0x11C) >> 31)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t code = M::r32(M::r32(vt + 0x130));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    ctx->gpr[4] = code;
    ctx->fpr[1] = dt;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    const auto c = [](uint32_t k) { return (double)d3_rf<M>(0x009E588Cu + 4u * k); };
    const double a1 = muls(dt, c(0)), a3 = muls(dt, c(5));
    uint32_t count = 0;
    for (uint32_t i = 0; (int32_t)i < (int32_t)(count = M::r32(s + 0x128)); i++) {
        const uint32_t base = M::r32(s + 0x124), e = base + i * 24u;
        const int32_t wait = (int32_t)M::r32(e + 0x14);
        if (wait > 0) {
            M::w32(e + 0x14, (uint32_t)(wait - 1));
            continue;
        }
        const uint32_t st = M::r8(e);
        if (st == 1) {
            const double v = madds(a1, c(1), (double)d3_rf<M>(e + 4));
            d3_wf<M>(e + 4, (float)v);
            ctx->fpr[1] = v;
            if (v < c(2)) continue;
            const uint32_t k = M::r32(e + 0x10) + 1;
            M::w32(e + 0x10, k);
            if ((int32_t)k <= 1) continue;
            M::w32(e + 0x10, 0);
            M::w8(e, 2);
        } else if (st == 2) {
            double v;
            if (i == 0) {
                v = madds(dt, c(3), (double)d3_rf<M>(e + 8));
                v = (double)(float)v - c(4) >= 0.0 ? c(4) : (double)(float)v;
                d3_wf<M>(e + 8, (float)v);
            } else {
                uint32_t f = M::r32(base + 8);   // through the FPU: a signalling NaN comes out quiet
                if ((f & 0x7F800000u) == 0x7F800000u && (f & 0x007FFFFFu)) f |= 0x00400000u;
                M::w32(e + 8, f);
                v = (double)d3_rf<M>(e + 8);
            }
            ctx->fpr[1] = v;
            if (M::r32(pawn + 0x10E0) && v < c(4)) continue;
            M::w32(e + 8, 0x3F800000u);
            M::w8(e, 3);
        } else if (st == 3) {
            const double v = madds(a3, c(1), (double)d3_rf<M>(e + 0xC));
            d3_wf<M>(e + 0xC, (float)v);
            ctx->fpr[1] = v;
            if (v < c(6)) continue;
            M::w32(e + 0xC, 0x40000000u);
            M::w8(e, 0);
        }
    }
    for (uint32_t j = 0; (int32_t)j < (int32_t)count; j++)
        if (M::r8(M::r32(s + 0x124) + j * 24u)) {
            ctx->gpr[3] = M::r8(M::r32(s + 0x124) + (count - 1) * 24u);   // the original reads them all
            return;
        }
    const uint32_t w = M::r32(s + 0x11C) & 0x7FFFFFFFu;
    M::w32(s + 0x11C, w);
    ctx->gpr[3] = w;
}
template void d3_FadeStatesTick<MemDirect>(ppu_context*);
template void d3_FadeStatesTick<MemOverlay>(ppu_context*);
