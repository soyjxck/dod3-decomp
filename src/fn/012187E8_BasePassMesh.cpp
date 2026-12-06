// D3FN 012187E8 BasePassMesh ret=none unused=r3,f1 depth=4
// The base pass's draw of one mesh without light maps (base_pass_mesh.h).
// D3ALSO 007041A0 00251938 00FC62D0 00FC5F20 00703868
#include "d3/base_pass_mesh.h"

template <class M> void d3_BasePassMesh(ppu_context* ctx)
{
    base_pass::draw_mesh<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4]);
}
template void d3_BasePassMesh<MemDirect>(ppu_context*);
template void d3_BasePassMesh<MemOverlay>(ppu_context*);
