// D3FN 010BF494 DetachIfOwned ret=r3 depth=2
// (slot 0x2C of vtable 016771FC) (object, other): when other's component (0x10) has the object at 0xBC, that is
// cleared with flag 0x1000 of its 0x34, and 006AF9F4 (component) is called. The pair of 010BF4E0. A virtual slot, so
// it hands back the original's r3: the component, on both paths (006AF9F4 leaves r3 alone).
#include "cpu/decomp.h"

template <class M> void d3_DetachIfOwned(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t c = M::r32((uint32_t)ctx->gpr[4] + 0x10);
    ctx->gpr[3] = c;
    if (M::r32(c + 0xBC) != s) return;
    const uint32_t w = M::r32(c + 0x34) & ~0x1000u;
    M::w32(c + 0xBC, 0);
    M::w32(c + 0x34, w | 0x2000);   // with 006AF9F4 inlined (0x34 |= 0x2000)
    ctx->gpr[4] = w | 0x2000;
    ctx->gpr[5] = 0;
    ctx->gpr[6] = w;
}
template void d3_DetachIfOwned<MemDirect>(ppu_context*);
template void d3_DetachIfOwned<MemOverlay>(ppu_context*);
