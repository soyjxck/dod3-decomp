// D3FN 0072C558 MeshDynamicData ret=r3 unused=f1 depth=2
// A mesh emitter's GetDynamicData(bSelected) (particle_dyndata.h).
// f1 stays unused=: the original's is what 0070A8B0 (the mesh data filled in) or FillReplayData leave, both done inside
// particle_dyndata.h.
#include "d3/particle_dyndata.h"

template <class M> void d3_MeshDynamicData(ppu_context* ctx)
{
    ctx->gpr[3] = w3ad::mesh_data<M>(ctx, (uint32_t)ctx->gpr[3], ctx->gpr[4]);
}
template void d3_MeshDynamicData<MemDirect>(ppu_context*);
template void d3_MeshDynamicData<MemOverlay>(ppu_context*);
