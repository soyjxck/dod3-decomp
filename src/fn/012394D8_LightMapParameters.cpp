// D3FN 012394D8 LightMapParameters ret=none unused=r3,f1 depth=2
// A mesh's light map into the shaders: (-, -, -, vertex parameters, pixel parameters or 0, vertex shader, pixel shader, -;
// on the stack the second: the mesh's light map numbers).
#include "d3/mesh_light.h"

template <class M> void d3_LightMapParameters(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    mesh_light::light_map<M>(ctx, (uint32_t)r1 - 0x110, (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[8],
                              (uint32_t)ctx->gpr[9], M::r32((uint32_t)r1 + 0x7C));
    ctx->gpr[1] = r1;
}
template void d3_LightMapParameters<MemDirect>(ppu_context*);
template void d3_LightMapParameters<MemOverlay>(ppu_context*);
