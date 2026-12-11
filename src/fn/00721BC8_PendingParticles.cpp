// D3FN 00721BC8 PendingParticles ret=r3 depth=2
// The particle systems that are waiting for their data to be sent to the render thread (the set at r3, by value order of its
// bits): each is told (UpdateTransform, UpdateDynamicData), then the set is emptied (particle_dyndata.h).
// r3 is left as the original leaves it: 00F32F20's, or when that is 0 and there are buckets, the last bucket set to -1.
#include "d3/particle_dyndata.h"

template <class M> void d3_PendingParticles(ppu_context* ctx)
{
    const uint32_t set = (uint32_t)ctx->gpr[3];
    w3ad::pending<M>(ctx, (uint32_t)ctx->gpr[3]);
    if (!(uint32_t)ctx->gpr[3]) {
        const int32_t buckets = (int32_t)M::r32(set + 0x3C);
        const uint32_t h = M::r32(set + 0x38);
        if (buckets > 0) ctx->gpr[3] = (h ? h : set + 0x34) + (uint32_t)(buckets - 1) * 4;
    }
}
template void d3_PendingParticles<MemDirect>(ppu_context*);
template void d3_PendingParticles<MemOverlay>(ppu_context*);
