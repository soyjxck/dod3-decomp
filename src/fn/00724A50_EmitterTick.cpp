// D3FN 00724A50 EmitterTick ret=none unused=r3,f1 depth=2
// FParticleEmitterInstance::Tick(DeltaTime, bSuppressSpawning): the emitter's clock, its particles killed, spawned, reset
// and updated by its modules. The steps that belong to the base class are in emitter_tick.h.
#include "d3/emitter_tick.h"

template <class M> void d3_EmitterTick(ppu_context* ctx)
{
    d3em::emitter_tick<M>(ctx, (uint32_t)ctx->gpr[3], ctx->fpr[1], ctx->gpr[5]);
}
template void d3_EmitterTick<MemDirect>(ppu_context*);
template void d3_EmitterTick<MemOverlay>(ppu_context*);
