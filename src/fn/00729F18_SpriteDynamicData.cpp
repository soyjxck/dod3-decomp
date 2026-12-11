// D3FN 00729F18 SpriteDynamicData ret=r3 unused=f1 depth=2
// A sprite emitter's GetDynamicData(bSelected): its data for the render thread, a new block (particle_dyndata.h).
// f1 stays unused=: the original's is what its last virtual call leaves (FillReplayData, the material's resource and
// proxy), several of them read inside particle_dyndata.h and material_lookup.h instead.
#include "d3/particle_dyndata.h"

template <class M> void d3_SpriteDynamicData(ppu_context* ctx)
{
    ctx->gpr[3] = w3ad::sprite_data<M>(ctx, (uint32_t)ctx->gpr[3], ctx->gpr[4], false);
}
template void d3_SpriteDynamicData<MemDirect>(ppu_context*);
template void d3_SpriteDynamicData<MemOverlay>(ppu_context*);
