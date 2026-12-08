// D3FN 00A21F74 RandomInRange ret=r3 state=wip
// (-, low, high) (1 caller): low when high is not above 0; else the game's LCG (019BD6A0 = seed * 0x0BB38435 +
// 0x3619636B) gives a float in [1, 2) whose fraction (less its fctidz truncation) scales high - low, truncated (fctiwz)
// after adding low. Returned in r3 and as a float in f1. Steps as the lifted code computes them.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <string.h>

template <class M> void d3_RandomInRange(ppu_context* ctx)
{
    using namespace ppud;
    const int32_t lo = (int32_t)ctx->gpr[4], hi = (int32_t)ctx->gpr[5];
    int32_t r = lo;
    if (hi > 0) {
        const uint32_t seed = M::r32(0x019BD6A0) * 0x0BB38435u + 0x3619636Bu;
        const uint32_t bits = (seed & 0x007FFFFFu) | 0x3F800000u;
        float u;
        memcpy(&u, &bits, 4);
        const double flo = single((double)(int64_t)lo), fhi = single((double)(int64_t)hi);
        M::w32(0x019BD6A0, seed);
        const double t = single((double)f2i64((double)u));
        r = f2i32(madds(subs(fhi, flo), subs((double)u, t), flo));
    }
    ctx->gpr[3] = (uint64_t)(int64_t)r;
    ctx->fpr[1] = single((double)(int64_t)r);
}
template void d3_RandomInRange<MemDirect>(ppu_context*);
template void d3_RandomInRange<MemOverlay>(ppu_context*);
