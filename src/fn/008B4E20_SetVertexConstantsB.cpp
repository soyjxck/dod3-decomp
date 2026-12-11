// D3FN 008B4E20 SetVertexConstantsB ret=none unused=r3 depth=2
// Set vertex shader constants: the same code as 008B4D64, for another kind of shader.
// r3: scratch of 00E1EFD4 (the context, or first + 8 per 32-word block), which vertex_constants.h's put replaces; not
// reachable natively (Mac's liveness pass to prove unused)
#include "d3/vertex_constants.h"

D3_LIFTED_DECL(008B4E20);

template <class M> void d3_SetVertexConstantsB(ppu_context* ctx)
{
    if (!vertex_constants::set<M>(ctx)) D3_LIFTED(M, ctx, 008B4E20);
}
template void d3_SetVertexConstantsB<MemDirect>(ppu_context*);
template void d3_SetVertexConstantsB<MemOverlay>(ppu_context*);
