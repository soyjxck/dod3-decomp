// D3FN 00EDCDA8 Cos ret=f1 unused=r3 depth=2
// The engine's cosine, a float.
#include "d3/light_volume.h"
// r3: the original leaves the octant ((n + 2) & 7, n = (int)(|x| * k)), which only d3_cos in light_volume.h computes (Mac's
// liveness pass to prove unused)
D3_LIFTED_DECL(00EDCDA8);

template <class M> void d3_Cos(ppu_context* ctx)
{
    const float x = (float)ctx->fpr[1];
    if (!(__builtin_fabsf(x) < 1e9f)) {       // past the int's range, and NaN
        D3_LIFTED(M, ctx, 00EDCDA8);
        return;
    }
    ctx->fpr[1] = d3_cos<M>(x);
}
template void d3_Cos<MemDirect>(ppu_context*);
template void d3_Cos<MemOverlay>(ppu_context*);
