// D3FN 009E1FFC OwnerFlags20or10M ret=r3 state=wip
// (slot 0x170 of vtable 0173C518): 1 when its 0x4C -> 0x47C has bit 0x20 or 0x10000000, else 0.
#include "cpu/decomp.h"

template <class M> void d3_OwnerFlags20or10M(ppu_context* ctx)
{
    const uint32_t w = M::r32(M::r32((uint32_t)ctx->gpr[3] + 0x4C) + 0x47C);
    ctx->gpr[3] = (w & 0x10000020u) ? 1 : 0;
}
template void d3_OwnerFlags20or10M<MemDirect>(ppu_context*);
template void d3_OwnerFlags20or10M<MemOverlay>(ppu_context*);
