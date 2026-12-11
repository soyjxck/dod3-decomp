// D3FN 0033A388 SkyLightParameters ret=r3 unused=f1 depth=3
// The sky light's colour and the shadow flags into the pixel shader: (policy, view, scene info, -, pixel parameters or 0,
// -, pixel shader, -; on the stack the second: flags and shadow).
// f1 stays unused=, not proven: computed inside d3/mesh_light.h sky_light, which does not hand it back. Its callers are virtual; none is known to read it.
#include "d3/mesh_light.h"

template <class M> void d3_SkyLightParameters(ppu_context* ctx)
{
    const uint64_t r1 = ctx->gpr[1];
    const uint64_t r7 = ctx->gpr[7];
    mesh_light::sky_light<M>(ctx, (uint32_t)r1 - 0xB0, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5],
                              (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[9], M::r32((uint32_t)r1 + 0x7C));
    ctx->gpr[1] = r1;
    // r3 as the original leaves it: 006B2DD0 with neither shadow nor flag (not called here) hands back parameters + 0x24
    const uint32_t data = M::r32((uint32_t)r1 + 0x7C);
    if ((uint32_t)r7 && !M::r32(data + 4) && !(M::r32(data) >> 30 & 1)) ctx->gpr[3] = r7 + 0x24;
}
template void d3_SkyLightParameters<MemDirect>(ppu_context*);
template void d3_SkyLightParameters<MemOverlay>(ppu_context*);
