// D3FN 010BF494 DetachIfOwned ret=none depth=2 state=wip
// (slot 0x2C of vtable 016771FC) (object, other): when other's component (0x10) has the object at 0xBC, that is
// cleared with flag 0x1000 of its 0x34, and 006AF9F4 (component) is called. The pair of 010BF4E0.
// D3ALSO 006AF9F4
#include "cpu/decomp.h"

template <class M> void d3_DetachIfOwned(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t c = M::r32((uint32_t)ctx->gpr[4] + 0x10);
    if (M::r32(c + 0xBC) != s) return;
    const uint32_t w = M::r32(c + 0x34) & ~0x1000u;
    M::w32(c + 0xBC, 0);
    M::w32(c + 0x34, w);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = c;
    ctx->gpr[4] = c;
    ctx->gpr[5] = 0;
    ctx->gpr[6] = w;
    D3_CALL(M, ctx, 006AF9F4);
    ctx->gpr[1] = sp;
}
template void d3_DetachIfOwned<MemDirect>(ppu_context*);
template void d3_DetachIfOwned<MemOverlay>(ppu_context*);
