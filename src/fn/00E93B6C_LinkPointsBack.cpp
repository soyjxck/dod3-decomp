// D3FN 00E93B6C LinkPointsBack ret=r3 state=wip
// (object, offset): 1 when the record at the object's base (0xC) + offset links back to the object (its word at 8).
#include "cpu/decomp.h"

template <class M> void d3_LinkPointsBack(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = M::r32((uint32_t)(M::r32(o + 0xC) + (uint32_t)ctx->gpr[4]) + 8) == o ? 1 : 0;
}
template void d3_LinkPointsBack<MemDirect>(ppu_context*);
template void d3_LinkPointsBack<MemOverlay>(ppu_context*);
