// D3FN 0091C988 FormIs11To15 ret=r3 state=wip
// (x) (3 callers): 1 when the byte at 0x5E0 is 11..15, else 0.
#include "cpu/decomp.h"

template <class M> void d3_FormIs11To15(ppu_context* ctx)
{
    const uint32_t b = M::r8((uint32_t)ctx->gpr[3] + 0x5E0);
    ctx->gpr[3] = b >= 11 && b <= 15 ? 1 : 0;
}
template void d3_FormIs11To15<MemDirect>(ppu_context*);
template void d3_FormIs11To15<MemOverlay>(ppu_context*);
