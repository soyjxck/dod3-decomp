// D3FN 00FD6474 MaterialOfMaterial ret=r3 depth=2
// A material proxy's FMaterial: (proxy). The resource in use; where it cannot be drawn with, the lifted body.
#include "d3/gcm.h"
#include "d3/material_lookup.h"

D3_LIFTED_DECL(00FD6474);

template <class M> void d3_MaterialOfMaterial(ppu_context* ctx)
{
    const uint32_t res = material_lookup::usable_resource<M>((uint32_t)ctx->gpr[3]);
    if (__builtin_expect(res != 0, 1)) ctx->gpr[3] = res;
    else D3_LIFTED(M, ctx, 00FD6474);
}
template void d3_MaterialOfMaterial<MemDirect>(ppu_context*);
template void d3_MaterialOfMaterial<MemOverlay>(ppu_context*);
