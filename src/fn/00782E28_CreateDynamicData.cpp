// D3FN 00782E28 CreateDynamicData ret=r3 unused=f1 depth=2
// UParticleSystemComponent::CreateDynamicData (particle_dyndata.h). One that records or plays a replay goes to the lifted body.
#include "d3/particle_dyndata.h"
#include "d3/gcm.h"
D3_LIFTED_DECL(00782E28);

template <class M> void d3_CreateDynamicData(ppu_context* ctx)
{
    const uint32_t comp = (uint32_t)ctx->gpr[3];
    if (!w3ad::ordinary<M>(comp)) return D3_LIFTED(M, ctx, 00782E28);
    ctx->gpr[3] = w3ad::create_data<M>(ctx, comp);
}
template void d3_CreateDynamicData<MemDirect>(ppu_context*);
template void d3_CreateDynamicData<MemOverlay>(ppu_context*);
