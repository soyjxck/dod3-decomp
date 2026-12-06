// D3FN 00721BC8 PendingParticles ret=none unused=r3 depth=2
// The particle systems that are waiting for their data to be sent to the render thread (the set at r3, by value order of its
// bits): each is told (UpdateTransform, UpdateDynamicData), then the set is emptied (particle_dyndata.h).
#include "d3/particle_dyndata.h"

template <class M> void d3_PendingParticles(ppu_context* ctx)
{
    w3ad::pending<M>(ctx, (uint32_t)ctx->gpr[3]);
}
template void d3_PendingParticles<MemDirect>(ppu_context*);
template void d3_PendingParticles<MemOverlay>(ppu_context*);
