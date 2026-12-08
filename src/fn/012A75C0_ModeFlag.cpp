// D3FN 012A75C0 ModeFlag ret=r3 state=wip
// (flags, mode) (2 callers): bit 25, 24, 23 or 22 of the word at flags for mode 0..3; 0 for any other mode.
#include "cpu/decomp.h"

template <class M> void d3_ModeFlag(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[4];
    ctx->gpr[3] = m <= 3 ? M::r32((uint32_t)ctx->gpr[3]) >> (25 - m) & 1 : 0;
}
template void d3_ModeFlag<MemDirect>(ppu_context*);
template void d3_ModeFlag<MemOverlay>(ppu_context*);
