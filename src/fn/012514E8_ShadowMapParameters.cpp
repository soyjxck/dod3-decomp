// D3FN 012514E8 ShadowMapParameters ret=f1 unused=r3 depth=3
// A mesh's light map and shadow map into the shaders: (policy, view, scene info, vertex parameters, pixel parameters,
// vertex shader, pixel shader, -; on the stack the second: the mesh).
#include "d3/mesh_light.h"

template <class M> void d3_ShadowMapParameters(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t vparams = (uint32_t)ctx->gpr[6], pparams = (uint32_t)ctx->gpr[7], mesh = M::r32((uint32_t)r1 + 0x7C);
    mesh_light::shadow_map<M>(ctx, (uint32_t)r1 - 0x120, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5],
                               (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[8], (uint32_t)ctx->gpr[9],
                               M::r32((uint32_t)r1 + 0x7C));
    ctx->gpr[1] = r1;
    // A pointer target, so it hands back what the original leaves in f1. With pixel parameters: mesh +2C (which it loads),
    // or with the parameter at +48 the last float 008AF3D4 moves of +2C +30 +34. Without: the vertex parameter's mesh +14
    // (loaded whenever there are vertex parameters), else 012394D8's: its lit's (mesh +40) +30.
    if (pparams) {
        uint32_t n = M::r16(pparams + 8 + 0x42);
        if (n > 12) n = 12;
        ctx->fpr[1] = (double)d3_rf<M>(mesh + 0x2C + (n ? ((n + 3) & ~3u) - 4 : 0));
    } else ctx->fpr[1] = (double)d3_rf<M>(mesh + (vparams ? 0x14 : 0x70));
}
template void d3_ShadowMapParameters<MemDirect>(ppu_context*);
template void d3_ShadowMapParameters<MemOverlay>(ppu_context*);
