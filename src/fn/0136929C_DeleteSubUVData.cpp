// D3FN 0136929C DeleteSubUVData ret=none unused=r3 depth=2
// A SubUV emitter's data: destroyed and freed (particle_free.h).
#include "d3/particle_free.h"

template <class M> void d3_DeleteSubUVData(ppu_context* ctx)
{
    w3af::delete_sprites<M>(ctx, (uint32_t)ctx->gpr[3], 0x130);
}
template void d3_DeleteSubUVData<MemDirect>(ppu_context*);
template void d3_DeleteSubUVData<MemOverlay>(ppu_context*);
