// D3FN 0070A4D0 MeshEmitterMaterials ret=none unused=r3 depth=2
// The materials of a mesh emitter's mesh, part by part (particle_dyndata.h).
#include "d3/particle_dyndata.h"
#include "d3/gcm.h"
D3_LIFTED_DECL(0070A4D0);

template <class M> void d3_MeshEmitterMaterials(ppu_context* ctx)
{
    const uint64_t out = ctx->gpr[3], mesh = ctx->gpr[4], inst = ctx->gpr[5], lod = ctx->gpr[6];
    if (w3ad::mesh_materials<M>(ctx, (uint32_t)out, (uint32_t)mesh, (uint32_t)inst, (int64_t)lod)) return;
    D3_LIFTED(M, ctx, 0070A4D0);
}
template void d3_MeshEmitterMaterials<MemDirect>(ppu_context*);
template void d3_MeshEmitterMaterials<MemOverlay>(ppu_context*);
