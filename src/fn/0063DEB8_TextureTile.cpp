// D3FN 0063DEB8 texture_tile ret=none unused=r3,f1 depth=5
// A tile of a texture (FCanvas' DrawTile with a colour): cut at the clip rectangle, four vertices and two triangles.
// r3 stays unused=: when it draws, the original's is the last triangle's (005F987C), added inside canvas.h.
#include "d3/canvas.h"

template <class M> void d3_texture_tile(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t s = (uint32_t)r1;
    canvas::texture_tile<M>(ctx, s, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (float)ctx->fpr[1], (float)ctx->fpr[2], (float)ctx->fpr[3],
                            (float)ctx->fpr[4], (float)ctx->fpr[5], (float)ctx->fpr[6], (float)ctx->fpr[7], (float)ctx->fpr[8], (float)ctx->fpr[9],
                            nullptr, M::r32(s + 0x8C), M::r32(s + 0x94));
    ctx->gpr[1] = r1;
}
template void d3_texture_tile<MemDirect>(ppu_context*);
template void d3_texture_tile<MemOverlay>(ppu_context*);
