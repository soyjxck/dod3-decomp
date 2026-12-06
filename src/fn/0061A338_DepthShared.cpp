// D3FN 0061A338 DepthShared ret=none unused=r3 depth=2
// What the depth pass sets once for a policy with the material's own shaders (depth_pass.h): (policy, view, bound state).
#include "d3/depth_pass.h"

template <class M> void d3_DepthShared(ppu_context* ctx)
{
    depth_pass::shared<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], ctx->gpr[5]);
}
template void d3_DepthShared<MemDirect>(ppu_context*);
template void d3_DepthShared<MemOverlay>(ppu_context*);
