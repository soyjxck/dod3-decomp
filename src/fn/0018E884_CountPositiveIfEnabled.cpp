// D3FN 0018E884 CountPositiveIfEnabled ret=r3 state=wip
// (object, other) (4 callers): 1 when the global switch at 01A12DA8 is set and the object's count at 0x64 is above 0;
// else 0. (The original's test of bit 0 of other->0->0x18 after setting it always passes.)
#include "cpu/decomp.h"

template <class M> void d3_CountPositiveIfEnabled(ppu_context* ctx)
{
    ctx->gpr[3] = M::r32(0x01A12DA8) && (int32_t)M::r32((uint32_t)ctx->gpr[3] + 0x64) > 0 ? 1 : 0;
}
template void d3_CountPositiveIfEnabled<MemDirect>(ppu_context*);
template void d3_CountPositiveIfEnabled<MemOverlay>(ppu_context*);
