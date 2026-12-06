// D3FN 0016B3B8 FrustumPlanes ret=none unused=r3,f1 depth=3
// GetViewFrustumBounds and FConvexVolume::Init (0016AE18) in one: (convex volume, matrix, with the near plane?).
#include "d3/gcm.h"
#include "d3/frustum_planes.h"

D3_LIFTED_DECL(0016B3B8);

template <class M> void d3_FrustumPlanes(ppu_context* ctx)
{
    if (!frustum::planes<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5] != 0)) D3_LIFTED(M, ctx, 0016B3B8);
}
template void d3_FrustumPlanes<MemDirect>(ppu_context*);
template void d3_FrustumPlanes<MemOverlay>(ppu_context*);
