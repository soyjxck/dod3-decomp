// D3FN 00605E5C MakeMeshPolicy ret=none unused=r3 depth=2
// Makes the part every mesh drawing policy starts with: (policy, vertex factory, material proxy, material, show the shader's
// complexity, force two-sided, f1 depth bias, -, keep). See d3/mesh_policy.h.
#include "d3/gcm.h"             // D3_LIFTED
#include "d3/mesh_policy.h"

D3_LIFTED_DECL(00605E5C);

template <class M> void d3_MakeMeshPolicy(ppu_context* ctx)
{
    if (!mesh_policy::make<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7] != 0,
                              (uint32_t)ctx->gpr[8] != 0, (float)ctx->fpr[1], (uint32_t)ctx->gpr[10] != 0))
        D3_LIFTED(M, ctx, 00605E5C);
}
template void d3_MakeMeshPolicy<MemDirect>(ppu_context*);
template void d3_MakeMeshPolicy<MemOverlay>(ppu_context*);
