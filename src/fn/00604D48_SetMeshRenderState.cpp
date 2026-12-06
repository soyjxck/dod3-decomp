// D3FN 00604D48 SetMeshRenderState ret=none unused=r3 depth=2
// The rasterizer state for one mesh: (drawing policy, view, -, mesh, element, is it the back face). Wireframe, which side
// is culled (a mirrored mesh or view turns it round, a two-sided material has none), the depth bias. Where the mesh has a
// decal, its scissor rectangle too: the lifted body does that (no recorded call has one).
#include "d3/rasterizer.h"

D3_LIFTED_DECL(00604D48);

template <class M> void d3_SetMeshRenderState(ppu_context* ctx)
{
    const uint32_t policy = (uint32_t)ctx->gpr[3], mesh = (uint32_t)ctx->gpr[6];
    const uint32_t flags = M::r32(mesh + 0xD8), mode = M::r32(policy + 0x10);
    if (flags >> 16 & 1)
        if (const uint32_t decal = M::r32(mesh + 0xDC))
            if (!(M::r32(decal + 0x1A0) >> 22 & 1) && !(flags >> 27 & 1)) return D3_LIFTED(M, ctx, 00604D48);
    const uint32_t fill = ((flags >> 27 | mode >> 30) & 1) ? 1 : 2;
    uint32_t cull = 0;
    if (!((mode >> 31) && !(mode >> 29 & 1)) && !(flags >> 29 & 1)) {
        const uint32_t view = (uint32_t)ctx->gpr[4];
        const uint32_t turned = (M::r32(view + 0x4C4) != 0) ^ ((uint32_t)ctx->gpr[8] != 0) ^ (flags >> 30 & 1);
        cull = turned ? 2 : 1;
    }
    if (!rasterizer::set<M>(fill, cull, d3_rf<M>(policy + 0x14) + d3_rf<M>(mesh + 0xD0), M::r32(mesh + 0xD4)))
        D3_LIFTED(M, ctx, 00604D48);
}
template void d3_SetMeshRenderState<MemDirect>(ppu_context*);
template void d3_SetMeshRenderState<MemOverlay>(ppu_context*);
