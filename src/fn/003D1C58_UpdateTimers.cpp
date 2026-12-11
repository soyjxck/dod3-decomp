// D3FN 003D1C58 UpdateTimers ret=f1 unused=r3 depth=1
// AActor::UpdateTimers: where no timer fires or goes away they only count on; every other call goes to the lifted body.
#include "d3/actor_tick.h"
#include "d3/gcm.h"
D3_LIFTED_DECL(003D1C58);

template <class M> void d3_UpdateTimers(ppu_context* ctx)
{
    if (d3act::timers_quiet<M>((uint32_t)ctx->gpr[3], ctx->fpr[1])) {
        // f1 as the original leaves it: dt, or the last timer's rate when it went through the timers (actor not deleted).
        const uint32_t a = (uint32_t)ctx->gpr[3];
        const int32_t n = (int32_t)M::r32(a + 0xA4);
        if (n > 0 && !d3act::deleted<M>(a, M::r32(a + 0xAC))) ctx->fpr[1] = (double)d3_rf<M>(M::r32(a + 0xA0) + (uint32_t)(n - 1) * 28 + 0xC);
        return;
    }
    D3_LIFTED(M, ctx, 003D1C58);
}
template void d3_UpdateTimers<MemDirect>(ppu_context*);
template void d3_UpdateTimers<MemOverlay>(ppu_context*);
