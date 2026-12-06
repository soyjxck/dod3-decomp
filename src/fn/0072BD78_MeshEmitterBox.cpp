// D3FN 0072BD78 MeshEmitterBox ret=none unused=r3,f1 depth=2
// A mesh emitter's UpdateBoundingBox(DeltaTime) (mesh_emitter.h).
#include "d3/mesh_emitter.h"

template <class M> void d3_MeshEmitterBox(ppu_context* ctx)
{
    w3am::update_box<M>((uint32_t)ctx->gpr[3], (float)ctx->fpr[1]);
}
template void d3_MeshEmitterBox<MemDirect>(ppu_context*);
template void d3_MeshEmitterBox<MemOverlay>(ppu_context*);
