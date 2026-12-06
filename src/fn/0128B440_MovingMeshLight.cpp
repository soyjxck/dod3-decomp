// D3FN 0128B440 MovingMeshLight ret=none unused=r3,f1,v2 depth=3 state=wip
// Draws a mesh in the base pass with the light it gets (moving_mesh.h): (mesh, draw). Light maps and the rarer lights go to the
// lifted body.
#include "d3/moving_mesh.h"

D3_LIFTED_DECL(0128B440);

template <class M> void d3_MovingMeshLight(ppu_context* ctx)
{
    const uint64_t x = ctx->gpr[3], d = ctx->gpr[4];
    if (moving_mesh::lit<M>(ctx, (uint32_t)x, (uint32_t)d)) return;
    ctx->gpr[3] = x;
    ctx->gpr[4] = d;
    D3_LIFTED(M, ctx, 0128B440);
}
template void d3_MovingMeshLight<MemDirect>(ppu_context*);
template void d3_MovingMeshLight<MemOverlay>(ppu_context*);
