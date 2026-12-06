// D3FN 012831C0 DrawUnlitMesh ret=none unused=r3,f1 depth=3 state=wip
// Draws a mesh in the base pass without a light (moving_mesh.h): (draw, mesh).
#include "d3/moving_mesh.h"

template <class M> void d3_DrawUnlitMesh(ppu_context* ctx)
{
    moving_mesh::draw_unlit<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4]);
}
template void d3_DrawUnlitMesh<MemDirect>(ppu_context*);
template void d3_DrawUnlitMesh<MemOverlay>(ppu_context*);
