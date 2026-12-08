// D3FN 00763550 LodSlot ret=r3 state=wip
// (object, level) (5 callers): the address of the 16-byte slot for level 2 (+312) or 3 (+328); +296 for any other.
#include "cpu/decomp.h"

template <class M> void d3_LodSlot(ppu_context* ctx)
{
    const int32_t l = (int32_t)ctx->gpr[4];
    ctx->gpr[3] += l <= 1 ? 296 : l <= 2 ? 312 : l <= 3 ? 328 : 296;
}
template void d3_LodSlot<MemDirect>(ppu_context*);
template void d3_LodSlot<MemOverlay>(ppu_context*);
