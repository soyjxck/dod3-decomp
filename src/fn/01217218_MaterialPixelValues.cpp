// D3FN 01217218 MaterialPixelValues ret=none unused=r3,f1 depth=8
// A material's pixel shader values for a draw (material_pixel.h): (parameters, shader, the material's expressions,
// context, cache).
// f1: scratch of 008B4EF8 / 008B5308 / 00182F74, which material_pixel.h replaces; not matched (Mac's liveness pass)
#include "d3/gcm.h"
#include "d3/material_pixel.h"

D3_LIFTED_DECL(01217218);

template <class M> void d3_MaterialPixelValues(ppu_context* ctx)
{
    if (!material_pixel::set<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6],
                                (uint32_t)ctx->gpr[7]))
        D3_LIFTED(M, ctx, 01217218);
}
template void d3_MaterialPixelValues<MemDirect>(ppu_context*);
template void d3_MaterialPixelValues<MemOverlay>(ppu_context*);
