// D3FN 011405AC IsInChain9C ret=r3 state=wip
// (a, b) (2 callers): 1 when b is a or one of the objects linked from it through 0x9C, else 0.
#include "cpu/decomp.h"

template <class M> void d3_IsInChain9C(ppu_context* ctx)
{
    const uint32_t b = (uint32_t)ctx->gpr[4];
    for (uint32_t a = (uint32_t)ctx->gpr[3]; a; a = M::r32(a + 0x9C))
        if (a == b) {
            ctx->gpr[3] = 1;
            return;
        }
    ctx->gpr[3] = 0;
}
template void d3_IsInChain9C<MemDirect>(ppu_context*);
template void d3_IsInChain9C<MemOverlay>(ppu_context*);
