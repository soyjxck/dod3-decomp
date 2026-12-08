// D3FN 004B9014 ClassFlagsMatch ret=r3 state=wip
// (object) (6 callers): 1 when the flags at 0x18 of the object's 0 (with bit 0 set) share a bit with the mask at
// 01A1E310, else 0.
#include "cpu/decomp.h"

template <class M> void d3_ClassFlagsMatch(ppu_context* ctx)
{
    ctx->gpr[3] = ((M::r32(M::r32((uint32_t)ctx->gpr[3]) + 0x18) | 1) & M::r32(0x01A1E310)) ? 1 : 0;
}
template void d3_ClassFlagsMatch<MemDirect>(ppu_context*);
template void d3_ClassFlagsMatch<MemOverlay>(ppu_context*);
