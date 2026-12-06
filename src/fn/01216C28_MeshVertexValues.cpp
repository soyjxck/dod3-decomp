// D3FN 01216C28 MeshVertexValues ret=none unused=r3,f1 depth=3
// A material's vertex shader values for one element of a mesh (mesh_vertex_params.h).
#include "d3/mesh_vertex_params.h"
#include "d3/gcm.h"

D3_LIFTED_DECL(01216C28);

template <class M> void d3_MeshVertexValues(ppu_context* ctx)
{
    if (!mesh_vertex::set<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6],
                             (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[8]))
        D3_LIFTED(M, ctx, 01216C28);
}
template void d3_MeshVertexValues<MemDirect>(ppu_context*);
template void d3_MeshVertexValues<MemOverlay>(ppu_context*);
