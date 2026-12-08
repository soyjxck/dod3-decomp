// D3FN 01146F38 EmptyKeepingSlack ret=none depth=2 state=wip
// (lists) (1 caller): eight word arrays (data, count, max at 0, 0xC, ..., 0x54) emptied with a capacity of their count
// but at least 500 (the even ones) or 2000 (the odd ones): count 0, and when the max differs it is set and the data
// reallocated to it (APP_REALLOC) unless both are 0.
// D3ALSO 0001028C
#include "cpu/decomp.h"

template <class M> void d3_EmptyKeepingSlack(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    for (uint32_t i = 0; i < 8; i++) {
        const uint32_t a = s + i * 12u;
        const int32_t n = (int32_t)M::r32(a + 4), floor_ = (i & 1) ? 2000 : 500;
        const uint32_t want = (uint32_t)(n > floor_ ? n : floor_);
        M::w32(a + 4, 0);
        if (M::r32(a + 8) == want) continue;
        const uint32_t d = M::r32(a);
        M::w32(a + 8, want);
        if (!(d | want)) continue;
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = d;
        ctx->gpr[4] = want << 2;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
        ctx->gpr[1] = sp;
        M::w32(a, (uint32_t)ctx->gpr[3]);
    }
}
template void d3_EmptyKeepingSlack<MemDirect>(ppu_context*);
template void d3_EmptyKeepingSlack<MemOverlay>(ppu_context*);
