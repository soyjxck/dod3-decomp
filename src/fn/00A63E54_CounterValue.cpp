// D3FN 00A63E54 CounterValue ret=f1 state=wip
// USqex03UtilCounter (counter, index): the float `index` of its array at 0x3C.
#include "cpu/decomp.h"

template <class M> void d3_CounterValue(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->fpr[1] = (double)d3_rf<M>((uint32_t)(M::r32(s + 0x3C) + (ctx->gpr[4] << 2)));
}
template void d3_CounterValue<MemDirect>(ppu_context*);
template void d3_CounterValue<MemOverlay>(ppu_context*);
