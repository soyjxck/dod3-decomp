// D3FN 009609A0 PawnGuardSettle ret=none unused=f1
// (pawn, out) (1 caller): with flag 0x400000 of 0x844: when the byte at 0x840 is set, out's 0x88..0x90 take the pawn's
// 0x870..0x878, 0x8A4 its attack entry's (as 0095E080) 0x38, out's 0x98 the pawn's 0x8A0, and the timer (0x8B8) is
// cleared, the constant at 00960990 standing in for it; then the flag is cleared once the timer is below the constant
// at 00960994, |entry 0x38 - 0x8A4| below the one at 00960998 and |out 0x98 - 0x8A0| below 00960994. Steps as the
// lifted code computes them.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <math.h>

template <class M> void d3_PawnGuardSettle(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    uint32_t w = M::r32(s + 0x844);
    if (!(w >> 22 & 1)) return;
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const auto entry = [&]() {
        const uint32_t c = M::r32(s + 0x460), b = M::r8(s + 0x842);
        const uint32_t i = b ? b : M::r32(M::r32(M::r32(c + 0x398) + 0xC8) + (uint32_t)M::r8(s + 0x455) * 196u + 0xA4);
        return M::r32(M::r32(c + 0x3E8) + 0x50) + i * 212u;
    };
    double timer = f(s + 0x8B8);
    if (M::r8(s + 0x840)) {
        for (uint32_t k = 0; k < 12; k += 4) d3_wf<M>(o + 0x88 + k, d3_rf<M>(s + 0x870 + k));
        const float a0 = d3_rf<M>(s + 0x8A0);
        d3_wf<M>(s + 0x8A4, d3_rf<M>(entry() + 0x38));
        d3_wf<M>(o + 0x98, a0);
        timer = f(0x00960990);
        M::w32(s + 0x8B8, 0);
        w = M::r32(s + 0x844);
    }
    const double c1 = f(0x00960994), c2 = f(0x00960998);
    const double d2 = subs(f(o + 0x98), f(s + 0x8A0));
    const double d3 = subs(f(entry() + 0x38), f(s + 0x8A4));
    const auto at_least = [](double x, double k) { return x > k || x == k; };
    if (at_least(timer, c1) || at_least(fabs(d3), c2) || at_least(fabs(d2), c1)) return;
    M::w32(s + 0x844, w & ~0x00400000u);
}
template void d3_PawnGuardSettle<MemDirect>(ppu_context*);
template void d3_PawnGuardSettle<MemOverlay>(ppu_context*);
