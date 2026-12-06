// D3FN 01217FC0 BasePassShared ret=none unused=r3,f1 depth=6
// What the base pass's drawing policy sets once for a run of meshes (base_pass.h): (policy, view, bound shader state).
#include "d3/base_pass.h"

template <class M> void d3_BasePassShared(ppu_context* ctx)
{
    base_pass::set_shared<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], ctx->gpr[5]);
}
template void d3_BasePassShared<MemDirect>(ppu_context*);
template void d3_BasePassShared<MemOverlay>(ppu_context*);
