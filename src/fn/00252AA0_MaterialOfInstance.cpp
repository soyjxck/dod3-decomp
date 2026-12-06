// D3FN 00252AA0 MaterialOfInstance ret=r3 depth=2
// A material instance proxy's FMaterial: its own resource, or its parent's: (proxy).
#include "d3/material_lookup.h"

template <class M> void d3_MaterialOfInstance(ppu_context* ctx)
{
    ctx->gpr[3] = material_lookup::material_from<M>(ctx, (uint32_t)ctx->gpr[3], true, ctx->gpr[1]);
}
template void d3_MaterialOfInstance<MemDirect>(ppu_context*);
template void d3_MaterialOfInstance<MemOverlay>(ppu_context*);
