// D3FN 01368D6C DeleteSpriteData ret=none unused=r3 depth=2
// A sprite emitter's data: destroyed and freed (particle_free.h).
#include "d3/particle_free.h"

template <class M> void d3_DeleteSpriteData(ppu_context* ctx)
{
    w3af::delete_sprites<M>(ctx, (uint32_t)ctx->gpr[3], 0x120);
}
template void d3_DeleteSpriteData<MemDirect>(ppu_context*);
template void d3_DeleteSpriteData<MemOverlay>(ppu_context*);
