// D3FN 0070A478 DeleteMeshData ret=r3 depth=2
// A mesh emitter's data: destroyed and freed, with 0070A1F4 written into it (particle_free.h).
// r3 is left as the original leaves it: the last free's (00010230's, or the unlock of its locked free), or 0 for none.
#include "d3/particle_free.h"

template <class M> void d3_DeleteMeshData(ppu_context* ctx)
{
    w3af::delete_mesh<M>(ctx, (uint32_t)ctx->gpr[3]);
}
template void d3_DeleteMeshData<MemDirect>(ppu_context*);
template void d3_DeleteMeshData<MemOverlay>(ppu_context*);
