// D3FN 000C4888 GlobalCountPositive ret=r3 state=wip
// (7 callers): 1 when the count at 01A0C2A4 is above 0, else 0.
#include "cpu/decomp.h"

template <class M> void d3_GlobalCountPositive(ppu_context* ctx)
{
    ctx->gpr[3] = (int32_t)M::r32(0x01A0C2A4) > 0 ? 1 : 0;
}
template void d3_GlobalCountPositive<MemDirect>(ppu_context*);
template void d3_GlobalCountPositive<MemOverlay>(ppu_context*);
