// D3FN 0020237C MaterialResource ret=r3 depth=2
// A material's resource: (material, 0 or 1; 2: the one in use).
#include "d3/material_lookup.h"

template <class M> void d3_MaterialResource(ppu_context* ctx)
{
    using namespace material_lookup;
    const uint32_t mat = (uint32_t)ctx->gpr[3];
    uint32_t i = (uint32_t)ctx->gpr[4];
    if (i == 2) {
        const uint32_t vt = M::r32(mat);
        if (__builtin_expect(vt == kMaterial || vt == kDecalMaterial, 1)) i = (uint32_t)resource_index<M>(mat);
        else {
            const uint32_t code = M::r32(M::r32(vt + 0x1B0));
            ctx->gpr[1] -= 0x80;
            d3_icall<M>(ctx, code);
            ctx->gpr[1] += 0x80;
            i = (uint32_t)ctx->gpr[3];
        }
    }
    ctx->gpr[3] = M::r32(mat + (i << 2) + 0x630);
}
template void d3_MaterialResource<MemDirect>(ppu_context*);
template void d3_MaterialResource<MemOverlay>(ppu_context*);
