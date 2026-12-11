// D3FN 00724A50 EmitterTick ret=r3,f1 depth=2
// FParticleEmitterInstance::Tick(DeltaTime, bSuppressSpawning): the emitter's clock, its particles killed, spawned, reset
// and updated by its modules. The steps that belong to the base class are in emitter_tick.h.
// As the original leaves them: r3 = 1 (the word put at 0x120), f1 = the clock it has just written at 0xE4 (fadds).
#include "d3/emitter_tick.h"

template <class M> void d3_EmitterTick(ppu_context* ctx)
{
    const uint32_t inst = (uint32_t)ctx->gpr[3];
    d3em::emitter_tick<M>(ctx, (uint32_t)ctx->gpr[3], ctx->fpr[1], ctx->gpr[5]);
    ctx->gpr[3] = 1;
    ctx->fpr[1] = (double)d3_rf<M>(inst + 0xE4);
}
template void d3_EmitterTick<MemDirect>(ppu_context*);
template void d3_EmitterTick<MemOverlay>(ppu_context*);
