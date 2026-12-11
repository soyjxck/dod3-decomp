// D3FN 00EDCC80 Sin ret=f1 unused=r3 depth=2
// The engine's sine, a float.
#include "d3/light_volume.h"
// r3: the original leaves the octant (n & 7, n = (int)(|x| * k)), which only d3_sin in light_volume.h computes (Mac's
// liveness pass to prove unused)
D3_LIFTED_DECL(00EDCC80);

template <class M> void d3_Sin(ppu_context* ctx)
{
    const float x = (float)ctx->fpr[1];
    if (!(__builtin_fabsf(x) < 1e9f)) {       // past the int's range, and NaN
        D3_LIFTED(M, ctx, 00EDCC80);
        return;
    }
    ctx->fpr[1] = d3_sin<M>(x);
}
template void d3_Sin<MemDirect>(ppu_context*);
template void d3_Sin<MemOverlay>(ppu_context*);
