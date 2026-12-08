// D3FN 002674A0 ForwardIfSecondHalf ret=none depth=2 state=wip
// (x, pair of halfwords, y) (8 callers): with the pair's second halfword set, 008B4F50 (x, 0, its first, y).
// D3ALSO 008B4F50
#include "cpu/decomp.h"

template <class M> void d3_ForwardIfSecondHalf(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[4];
    if (!M::r16(p + 2)) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[6] = ctx->gpr[5];
    ctx->gpr[4] = 0;
    ctx->gpr[5] = M::r16(p);
    D3_CALL(M, ctx, 008B4F50);
    ctx->gpr[1] = sp;
}
template void d3_ForwardIfSecondHalf<MemDirect>(ppu_context*);
template void d3_ForwardIfSecondHalf<MemOverlay>(ppu_context*);
