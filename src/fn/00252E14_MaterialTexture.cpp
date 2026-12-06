// D3FN 00252E14 MaterialTexture ret=r3 depth=2
// A material instance proxy's texture parameter by name: (proxy, name, out, context). 1: found.
#include "d3/material_lookup.h"

template <class M> void d3_MaterialTexture(ppu_context* ctx)
{
    using namespace material_lookup;
    ctx->gpr[3] = find_from<M, Texture>(ctx, (uint32_t)ctx->gpr[3], true, ctx->gpr[4], ctx->gpr[5], ctx->gpr[6], ctx->gpr[1]);
}
template void d3_MaterialTexture<MemDirect>(ppu_context*);
template void d3_MaterialTexture<MemOverlay>(ppu_context*);
