// D3FN 006B08A8 DepthDrawMesh ret=r3 depth=6 state=wip
// A mesh drawn into the depth buffer at once, not from a list: (view, what is wanted, mesh, back faces?, -, scene info).
// Answers whether it was drawn (depth_pass.h).
#include "d3/depth_pass.h"

D3_LIFTED_DECL(006B08A8);

template <class M> void d3_DepthDrawMesh(ppu_context* ctx)
{
    const uint64_t r3 = ctx->gpr[3], want = ctx->gpr[4], mesh = ctx->gpr[5], back = ctx->gpr[6], info = ctx->gpr[8];
    const int drawn = depth_pass::draw<M>(ctx, (uint32_t)r3, (int32_t)(want >> 32), (uint32_t)want, (uint32_t)mesh, back, info);
    if (drawn >= 0) {
        ctx->gpr[3] = (uint64_t)drawn;
        return;
    }
    ctx->gpr[3] = r3;
    ctx->gpr[4] = want;
    ctx->gpr[5] = mesh;
    ctx->gpr[6] = back;
    ctx->gpr[8] = info;
    D3_LIFTED(M, ctx, 006B08A8);
}
template void d3_DepthDrawMesh<MemDirect>(ppu_context*);
template void d3_DepthDrawMesh<MemOverlay>(ppu_context*);
