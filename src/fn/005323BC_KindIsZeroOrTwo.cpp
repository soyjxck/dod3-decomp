// D3FN 005323BC KindIsZeroOrTwo ret=r3 state=wip
// (-, kind) (9 callers): 1 when the kind's low byte is 0 or 2, else 0.
#include "cpu/decomp.h"

template <class M> void d3_KindIsZeroOrTwo(ppu_context* ctx)
{
    const uint32_t k = (uint32_t)ctx->gpr[4] & 0xFF;
    ctx->gpr[3] = k == 0 || k == 2 ? 1 : 0;
}
template void d3_KindIsZeroOrTwo<MemDirect>(ppu_context*);
template void d3_KindIsZeroOrTwo<MemOverlay>(ppu_context*);
