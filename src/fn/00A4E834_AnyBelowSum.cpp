// D3FN 00A4E834 AnyBelowSum ret=r3 state=wip
// USqex03GameCalcMaterialValue slot 0x124: 1 when any of its 68-byte entries (0x48, count 0x4C) has its value at 0x18
// below the sum of its values at 0x14 and 0x20 (a NaN counts as below); else 0.
#include "cpu/decomp.h"

template <class M> void d3_AnyBelowSum(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const int32_t n = (int32_t)M::r32(s + 0x4C);
    uint32_t e = M::r32(s + 0x48);
    for (int32_t i = 0; i < n; i++, e += 68)
        if (!(d3_rf<M>(e + 0x18) >= d3_rf<M>(e + 0x14) + d3_rf<M>(e + 0x20))) {
            ctx->gpr[3] = 1;
            return;
        }
    ctx->gpr[3] = 0;
}
template void d3_AnyBelowSum<MemDirect>(ppu_context*);
template void d3_AnyBelowSum<MemOverlay>(ppu_context*);
