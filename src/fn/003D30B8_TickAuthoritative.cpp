// D3FN 003D30B8 TickAuthoritative ret=none unused=r3,f1 depth=1
// AActor::TickAuthoritative: the script's Tick event, state code, timers, life span, physics.
#include "d3/actor_tick.h"

template <class M> void d3_TickAuthoritative(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    d3act::tick_authoritative<M>(ctx, sp, (uint32_t)ctx->gpr[3], ctx->fpr[1]);
    ctx->gpr[1] = sp;
}
template void d3_TickAuthoritative<MemDirect>(ppu_context*);
template void d3_TickAuthoritative<MemOverlay>(ppu_context*);
