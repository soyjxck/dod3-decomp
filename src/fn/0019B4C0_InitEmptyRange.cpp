// D3FN 0019B4C0 InitEmptyRange ret=none state=wip
// (record) (16 callers): six words zero, the seventh (0x18) 0x80000000.
#include "cpu/decomp.h"

template <class M> void d3_InitEmptyRange(ppu_context* ctx)
{
    const uint32_t r = (uint32_t)ctx->gpr[3];
    for (uint32_t k = 0; k < 0x18; k += 4) M::w32(r + k, 0);
    M::w32(r + 0x18, 0x80000000u);
}
template void d3_InitEmptyRange<MemDirect>(ppu_context*);
template void d3_InitEmptyRange<MemOverlay>(ppu_context*);
