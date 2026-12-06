// D3FN 012514E8 ShadowMapParameters ret=none unused=r3,f1 depth=3
// A mesh's light map and shadow map into the shaders: (policy, view, scene info, vertex parameters, pixel parameters,
// vertex shader, pixel shader, -; on the stack the second: the mesh).
#include "d3/mesh_light.h"

template <class M> void d3_ShadowMapParameters(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    mesh_light::shadow_map<M>(ctx, (uint32_t)r1 - 0x120, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5],
                               (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[8], (uint32_t)ctx->gpr[9],
                               M::r32((uint32_t)r1 + 0x7C));
    ctx->gpr[1] = r1;
}
template void d3_ShadowMapParameters<MemDirect>(ppu_context*);
template void d3_ShadowMapParameters<MemOverlay>(ppu_context*);
