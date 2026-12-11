// D3FN 00FC62D0 SkinVertexElement ret=f1,v2 unused=r3 depth=2
// A skinned mesh's matrices for one element, to the vertex shader (skin_vertex.h): (parameters, shader, mesh, element, view).
#include "d3/skin_vertex.h"

template <class M> void d3_SkinVertexElement(ppu_context* ctx)
{
    const uint32_t mesh = (uint32_t)ctx->gpr[5], list = M::r32(mesh + 0xB0);
    const uint32_t e = (list ? list : mesh) + (uint32_t)ctx->gpr[6] * 176;     // the element, as element() takes it
    skin_vertex::element<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7]);
    // A virtual slot, so it hands back what the original leaves on every path: f1 the 0 at 00FC62C8 (the last it loads;
    // 008B4D64 does not touch it) and v2 the element's quadword at +40 (the first of the matrix it loads).
    // r3: with the second parameter, 00E1EFD4's leftover (context, or the callback's 0); not known here (Mac's liveness pass)
    ctx->fpr[1] = (double)d3_rf<M>(0x00FC62C8);
    M::rd((e + 0x40) & ~15u, &ctx->vr[2], 16);
}
template void d3_SkinVertexElement<MemDirect>(ppu_context*);
template void d3_SkinVertexElement<MemOverlay>(ppu_context*);
