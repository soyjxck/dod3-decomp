// D3FN 005B78B0 AddToWordArray ret=r3 depth=2
// USkelControlHandlebars slot 0x13C (10 classes) (-, value, -, array): TArray<4-byte>::AddItem: the count raised; past
// the capacity the new one from 00010390 (count, capacity, 4) and the data resized (APP_REALLOC) unless both are 0;
// the value stored at the old count.
// r3 is left with the old count times 4, as the original leaves it (a virtual slot: its callers are not all known).
// D3ALSO 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_AddToWordArray(ppu_context* ctx)
{
    const uint32_t v = (uint32_t)ctx->gpr[4], a = (uint32_t)ctx->gpr[6];
    const uint32_t i = M::r32(a + 4), max = M::r32(a + 8);
    uint32_t d = M::r32(a);
    M::w32(a + 4, i + 1);
    if ((int32_t)(i + 1) > (int32_t)max) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)(i + 1);
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)max;
        ctx->gpr[5] = 4;
        D3_CALL(M, ctx, 00010390);
        const uint32_t nm = (uint32_t)ctx->gpr[3];
        d = M::r32(a);
        M::w32(a + 8, nm);
        if (d | nm) {
            ctx->gpr[3] = d;
            ctx->gpr[4] = nm << 2;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            d = (uint32_t)ctx->gpr[3];
            M::w32(a, d);
        }
        ctx->gpr[1] = sp;
    }
    const uint32_t at = d + (i << 2);
    if (at) M::w32(at, v);
    ctx->gpr[3] = i << 2;
}
template void d3_AddToWordArray<MemDirect>(ppu_context*);
template void d3_AddToWordArray<MemOverlay>(ppu_context*);
