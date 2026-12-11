// D3FN 00A63C70 CounterTick ret=r3 unused=f1 depth=3
// USqex03UtilCounter's tick: every running timer counts down, one that ends becomes -1 and its delegate is called.
// D3ALSO 00A63E20 000D06F8 00EF9200 00049D20 000C4800 00018EF0 007BE648 009DCB94 00A63E84 0014E260 0014E26C
#include "d3/util_counter.h"
// f1: the original leaves the last timer step's f1 (00A63E20's zero, the timer it reloaded, or a slot call's f1); which
// step came last is known only inside util_counter.h's tick (Mac's liveness pass to prove unused)

template <class M> void d3_CounterTick(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    d3ctr::tick<M>(ctx, (uint32_t)ctx->gpr[3], ctx->fpr[1]);
    // a virtual slot: hand back the original's r3, the timer count (+0x40) its loop read last
    ctx->gpr[3] = M::r32(self + 0x40);
}
template void d3_CounterTick<MemDirect>(ppu_context*);
template void d3_CounterTick<MemOverlay>(ppu_context*);
