// D3FN 012A8F50 ClearCounters ret=none state=wip
// (object): zeroes the words at 0 to 0x70 and at 0x84 to 0x98 (not 0x74 to 0x80), as the original's unrolled loop.
#include "cpu/decomp.h"

template <class M> void d3_ClearCounters(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3];
    for (uint32_t k = 0; k <= 0x70; k += 4) M::w32(o + k, 0);
    for (uint32_t k = 0x84; k <= 0x98; k += 4) M::w32(o + k, 0);
}
template void d3_ClearCounters<MemDirect>(ppu_context*);
template void d3_ClearCounters<MemOverlay>(ppu_context*);
