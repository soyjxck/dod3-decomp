// D3FN 0021328C HasWord4 ret=r3 state=wip
// (object, other) (2 callers): 1 when the object's word at 4 is set, else 0. (The original's test of bit 0 of
// other->0->0x18 after setting it always passes; the loads have no other effect.)
#include "cpu/decomp.h"

template <class M> void d3_HasWord4(ppu_context* ctx)
{
    ctx->gpr[3] = M::r32((uint32_t)ctx->gpr[3] + 4) ? 1 : 0;
}
template void d3_HasWord4<MemDirect>(ppu_context*);
template void d3_HasWord4<MemOverlay>(ppu_context*);
