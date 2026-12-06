// D3FN 00FC62D0 SkinVertexElement ret=none unused=r3,f1,v2 depth=2
// A skinned mesh's matrices for one element, to the vertex shader (skin_vertex.h): (parameters, shader, mesh, element, view).
#include "d3/skin_vertex.h"

template <class M> void d3_SkinVertexElement(ppu_context* ctx)
{
    skin_vertex::element<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7]);
}
template void d3_SkinVertexElement<MemDirect>(ppu_context*);
template void d3_SkinVertexElement<MemOverlay>(ppu_context*);
