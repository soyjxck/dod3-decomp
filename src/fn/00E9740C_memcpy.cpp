// D3FN 00E9740C memcpy ret=r3 depth=1
// The C library's memcpy: 3,100 places call it. The guest's copies forward or backward by the two addresses' offsets
// in their pages; the ranges do not overlap in a correct call, so the direction does not show.
#include "cpu/decomp.h"

template <class M> void d3_memcpy(ppu_context* ctx)
{
    const uint32_t dst = (uint32_t)ctx->gpr[3], src = (uint32_t)ctx->gpr[4];
    const uint64_t n = ctx->gpr[5];
    M::move(dst, src, (uint32_t)n);
    ctx->gpr[3] = dst;
}
template void d3_memcpy<MemDirect>(ppu_context*);
template void d3_memcpy<MemOverlay>(ppu_context*);
