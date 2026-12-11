// D3FN 0072A588 SpriteReplayData ret=r3 unused=f1 depth=2
// A sprite emitter's FillReplayData(Out): the base class's with the particles copied, and the material (particle_dyndata.h).
// f1 stays unused=: the original's comes from 00729964 (the scale it works out) or the material's slot 0x188, both done
// inside particle_dyndata.h.
#include "d3/particle_dyndata.h"

template <class M> void d3_SpriteReplayData(ppu_context* ctx)
{
    ctx->gpr[3] = w3ad::sprite_replay<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4]);
}
template void d3_SpriteReplayData<MemDirect>(ppu_context*);
template void d3_SpriteReplayData<MemOverlay>(ppu_context*);
