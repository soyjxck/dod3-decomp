// D3FN 0018E848 CountPositive ret=r3 state=wip
// (object, other): 1 when the object's count at 0x58 is above 0, else 0. (The original also tests bit 0 of
// other->0x18 after setting it, a test that always passes; the load has no other effect.)
#include "cpu/decomp.h"

template <class M> void d3_CountPositive(ppu_context* ctx)
{
    ctx->gpr[3] = (int32_t)M::r32((uint32_t)ctx->gpr[3] + 0x58) > 0 ? 1 : 0;
}
template void d3_CountPositive<MemDirect>(ppu_context*);
template void d3_CountPositive<MemOverlay>(ppu_context*);
