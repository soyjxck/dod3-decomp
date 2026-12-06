// D3FN 0033A388 SkyLightParameters ret=none unused=r3,f1 depth=3
// The sky light's colour and the shadow flags into the pixel shader: (policy, view, scene info, -, pixel parameters or 0,
// -, pixel shader, -; on the stack the second: flags and shadow).
#include "d3/mesh_light.h"

template <class M> void d3_SkyLightParameters(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    mesh_light::sky_light<M>(ctx, (uint32_t)r1 - 0xB0, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5],
                              (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[9], M::r32((uint32_t)r1 + 0x7C));
    ctx->gpr[1] = r1;
}
template void d3_SkyLightParameters<MemDirect>(ppu_context*);
template void d3_SkyLightParameters<MemOverlay>(ppu_context*);
