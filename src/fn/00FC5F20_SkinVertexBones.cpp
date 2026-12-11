// D3FN 00FC5F20 SkinVertexBones ret=r3,f1 depth=2
// A skinned mesh's bones to the vertex shader (skin_vertex.h): (parameters, shader, vertex factory, view).
#include "d3/skin_vertex.h"

D3_LIFTED_DECL(00FC5F20);

template <class M> void d3_SkinVertexBones(ppu_context* ctx)
{
    if (!skin_vertex::bones<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5])) D3_LIFTED(M, ctx, 00FC5F20);
    // A virtual slot, so it hands back what the original leaves: r3 005CE794's answer, 0 (no bones of earlier frames
    // kept); f1 as it came (nothing on the way, 008B4D64 included, touches it).
    else ctx->gpr[3] = 0;
}
template void d3_SkinVertexBones<MemDirect>(ppu_context*);
template void d3_SkinVertexBones<MemOverlay>(ppu_context*);
