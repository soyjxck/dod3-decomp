// D3FN 00783ABC UpdateDynamicData ret=none unused=r3 depth=2
// UParticleSystemComponent::UpdateDynamicData(Proxy): the particles as the render thread needs them, copied (particle_dyndata.h).
#include "d3/particle_dyndata.h"

template <class M> void d3_UpdateDynamicData(ppu_context* ctx)
{
    w3ad::update_data<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4]);
}
template void d3_UpdateDynamicData<MemDirect>(ppu_context*);
template void d3_UpdateDynamicData<MemOverlay>(ppu_context*);
