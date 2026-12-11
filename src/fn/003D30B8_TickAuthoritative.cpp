// D3FN 003D30B8 TickAuthoritative ret=none unused=r3,f1 depth=1
// AActor::TickAuthoritative: the script's Tick event, state code, timers, life span, physics.
// r3 and f1 stay unused=, not proven: on its early returns the original leaves the vtable and the new life span, worked
// out inside d3/actor_tick.h, which does not hand them back; its callers are virtual and none is known to read them.
#include "d3/actor_tick.h"

template <class M> void d3_TickAuthoritative(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    d3act::tick_authoritative<M>(ctx, sp, (uint32_t)ctx->gpr[3], ctx->fpr[1]);
    ctx->gpr[1] = sp;
}
template void d3_TickAuthoritative<MemDirect>(ppu_context*);
template void d3_TickAuthoritative<MemOverlay>(ppu_context*);
