// D3FN 0136CEBC DeleteParticleData ret=none unused=r3 depth=2
// A particle system's data on the render thread: destroyed and freed, with its emitters' (particle_free.h).
#include "d3/particle_free.h"

template <class M> void d3_DeleteParticleData(ppu_context* ctx)
{
    w3af::delete_data<M>(ctx, (uint32_t)ctx->gpr[3]);
}
template void d3_DeleteParticleData<MemDirect>(ppu_context*);
template void d3_DeleteParticleData<MemOverlay>(ppu_context*);
