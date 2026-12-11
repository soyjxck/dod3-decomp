// D3FN 0026D1D8 ConditionalUpdateComponents ret=none unused=r3 depth=3
// AActor::ConditionalUpdateComponents(this, collision only): UpdateComponentsInternal, unless the actor is going away.
// AActor's own one is written in directly.
// r3 stays unused=, not proven: past the pending-kill exit it is 002E3748's leftover, which d3/actor_components.h does not track. Its callers are virtual; none is known to read it.
#include "d3/actor_components.h"

template <class M> void d3_ConditionalUpdateComponents(ppu_context* ctx)
{
    const uint32_t actor = (uint32_t)ctx->gpr[3];
    if (!d3ac::actor_is_live<M>(actor)) return;
    const uint32_t code = M::r32(M::r32(M::r32(actor) + kSlotUpdateComponents));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    if (code == 0x002E3748u) d3ac::update_components<M>(ctx, actor, (uint32_t)ctx->gpr[4]);
    else d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_ConditionalUpdateComponents<MemDirect>(ppu_context*);
template void d3_ConditionalUpdateComponents<MemOverlay>(ppu_context*);
