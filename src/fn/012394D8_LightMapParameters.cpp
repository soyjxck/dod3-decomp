// D3FN 012394D8 LightMapParameters ret=f1 unused=r3 depth=2
// A mesh's light map into the shaders: (-, -, -, vertex parameters, pixel parameters or 0, vertex shader, pixel shader, -;
// on the stack the second: the mesh's light map numbers).
#include "d3/mesh_light.h"

template <class M> void d3_LightMapParameters(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t pparams = (uint32_t)ctx->gpr[7], lit = M::r32((uint32_t)r1 + 0x7C);
    mesh_light::light_map<M>(ctx, (uint32_t)r1 - 0x110, (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[8],
                              (uint32_t)ctx->gpr[9], M::r32((uint32_t)r1 + 0x7C));
    ctx->gpr[1] = r1;
    // A pointer target, so it hands back what the original leaves in f1: the last float 008AF3D4 moves of lit's first 32
    // bytes (a word at a time) when the pixel parameter at +4 is there, else lit's +30 (which it always loads).
    uint32_t n = pparams ? M::r16(pparams + 6) : 0;
    if (n > 32) n = 32;
    ctx->fpr[1] = (double)d3_rf<M>(lit + (n ? ((n + 3) & ~3u) - 4 : 0x30));
}
template void d3_LightMapParameters<MemDirect>(ppu_context*);
template void d3_LightMapParameters<MemOverlay>(ppu_context*);
