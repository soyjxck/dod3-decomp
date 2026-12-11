// D3FN 0036FFFC EmptyInnerArrays ret=none unused=r3 depth=2
// (object) (1 caller): each of its 36-byte entries (0xD0, count 0xD4 read once) has its array at 0 emptied: count (4)
// cleared, and when the max (8) was set, the max cleared and the data freed (appRealloc to 0) when set.
// D3ALSO 0001028C
#include "cpu/decomp.h"

template <class M> void d3_EmptyInnerArrays(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const int32_t n = (int32_t)M::r32(s + 0xD4);
    const uint64_t sp = ctx->gpr[1];
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = M::r32(s + 0xD0) + (uint32_t)i * 36u;
        const uint32_t max = M::r32(e + 8);
        M::w32(e + 4, 0);
        if (!max) continue;
        const uint32_t d = M::r32(e);
        M::w32(e + 8, 0);
        if (!d) continue;
        ctx->gpr[1] = sp - 0xA0;
        ctx->gpr[3] = d;
        ctx->gpr[4] = 0;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
        ctx->gpr[1] = sp;
        M::w32(e, (uint32_t)ctx->gpr[3]);
    }
}
template void d3_EmptyInnerArrays<MemDirect>(ppu_context*);
template void d3_EmptyInnerArrays<MemOverlay>(ppu_context*);
