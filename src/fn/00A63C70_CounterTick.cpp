// D3FN 00A63C70 CounterTick ret=none unused=r3,f1 depth=3
// USqex03UtilCounter's tick: every running timer counts down, one that ends becomes -1 and its delegate is called.
// D3ALSO 00A63E20 000D06F8 00EF9200 00049D20 000C4800 00018EF0 007BE648 009DCB94 00A63E84 0014E260 0014E26C
#include "d3/util_counter.h"

template <class M> void d3_CounterTick(ppu_context* ctx)
{
    d3ctr::tick<M>(ctx, (uint32_t)ctx->gpr[3], ctx->fpr[1]);
}
template void d3_CounterTick<MemDirect>(ppu_context*);
template void d3_CounterTick<MemOverlay>(ppu_context*);
