// D3FN 003D2140 ActorTick ret=r3 unused=f1 depth=1
// AActor::Tick: as authority, as a simulated proxy or physics alone, then TickSpecial. A tick of the network's
// autonomous proxies and one of the viewports only (tick type 1) go to the lifted body.
// f1 stays unused=, not proven: the original leaves the last tick call's f1 (TickSpecial's, slot 0x200's, or
// TickAuthoritative's), which d3/actor_tick.h does not track; its callers are virtual and none is known to read it.
#include "d3/actor_tick.h"
#include "d3/gcm.h"
D3_LIFTED_DECL(003D2140);

template <class M> void d3_ActorTick(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t a = (uint32_t)ctx->gpr[3];
    if (__builtin_expect(d3act::tick_is_rare<M>(a, (uint32_t)ctx->gpr[5]), 0)) return D3_LIFTED(M, ctx, 003D2140);
    d3act::actor_tick<M>(ctx, sp, a, ctx->fpr[1]);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = 1;
}
template void d3_ActorTick<MemDirect>(ppu_context*);
template void d3_ActorTick<MemOverlay>(ppu_context*);
