// D3FN 002A9870 AccumulateStats ret=none state=wip
// (totals, sample) (3 callers): the totals' words 0x1D8..0x214 gain the sample's 0x24..0x60, except 0x1E8, which is
// set to the sum of the words at 01A15D04 and 01A15D0C.
#include "cpu/decomp.h"

template <class M> void d3_AccumulateStats(ppu_context* ctx)
{
    const uint32_t t = (uint32_t)ctx->gpr[3], s = (uint32_t)ctx->gpr[4];
    for (uint32_t k = 0; k < 0x40; k += 4) {
        if (k == 0x10) {
            M::w32(t + 0x1E8, M::r32(0x01A15D04) + M::r32(0x01A15D0C));
            continue;
        }
        M::w32(t + 0x1D8 + k, M::r32(t + 0x1D8 + k) + M::r32(s + 0x24 + k));
    }
}
template void d3_AccumulateStats<MemDirect>(ppu_context*);
template void d3_AccumulateStats<MemOverlay>(ppu_context*);
