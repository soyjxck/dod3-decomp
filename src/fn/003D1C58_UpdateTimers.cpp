// D3FN 003D1C58 UpdateTimers ret=none unused=r3,f1 depth=1
// AActor::UpdateTimers: where no timer fires or goes away they only count on; every other call goes to the lifted body.
#include "d3/actor_tick.h"
#include "d3/gcm.h"
D3_LIFTED_DECL(003D1C58);

template <class M> void d3_UpdateTimers(ppu_context* ctx)
{
    if (d3act::timers_quiet<M>((uint32_t)ctx->gpr[3], ctx->fpr[1])) return;
    D3_LIFTED(M, ctx, 003D1C58);
}
template void d3_UpdateTimers<MemDirect>(ppu_context*);
template void d3_UpdateTimers<MemOverlay>(ppu_context*);
