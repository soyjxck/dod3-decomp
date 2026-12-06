// D3FN 007DFD10 UpdateParticleData ret=r3 depth=2
// D3ALSO 00720FDC 00720F2C 0136CEBC 01368D6C 0136929C 0070A478
// The render command that gives a particle system its new data (particle_update.h).
#include "d3/particle_update.h"

template <class M> void d3_UpdateParticleData(ppu_context* ctx)
{
    w3au::update<M>(ctx, (uint32_t)ctx->gpr[3]);
}
template void d3_UpdateParticleData<MemDirect>(ppu_context*);
template void d3_UpdateParticleData<MemOverlay>(ppu_context*);
