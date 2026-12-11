// D3FN 0016B3B8 FrustumPlanes ret=f1 unused=r3 depth=3
// GetViewFrustumBounds and FConvexVolume::Init (0016AE18) in one: (convex volume, matrix, with the near plane?).
#include "d3/gcm.h"
#include "d3/frustum_planes.h"
#include "d3/ppu_double.h"

D3_LIFTED_DECL(0016B3B8);

template <class M> void d3_FrustumPlanes(ppu_context* ctx)
{
    if (!frustum::planes<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5] != 0)) D3_LIFTED(M, ctx, 0016B3B8);
    else {
        // f1 as the original leaves it: Init's last load, the w of the third plane of the last whole four; with fewer
        // than four planes, Init loads none and it is the far plane's y before scaling (matrix +0x1C less +0x18).
        const uint32_t vol = (uint32_t)ctx->gpr[3], mat = (uint32_t)ctx->gpr[4], n = M::r32(vol + 0x70);
        ctx->fpr[1] = n >= 4 ? (double)d3_rf<M>(vol + ((n >> 2) - 1) * 64 + 0x2C)
                             : ppud::subs(d3_rf<M>(mat + 0x1C), d3_rf<M>(mat + 0x18));
    }
}
template void d3_FrustumPlanes<MemDirect>(ppu_context*);
template void d3_FrustumPlanes<MemOverlay>(ppu_context*);
