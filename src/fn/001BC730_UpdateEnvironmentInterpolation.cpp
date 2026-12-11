// D3FN 001BC730 UpdateEnvironmentInterpolation ret=r3 unused=f1,v2 depth=4
// FDynamicLightEnvironmentState: the light of a moving thing, moved towards what it is to be.
// r3 is left as it came (the state), as the original leaves it.
#include "d3/light_env.h"

template <class M> void d3_UpdateEnvironmentInterpolation(ppu_context* ctx)
{
    d3le::interpolate<M>((uint32_t)ctx->gpr[3], (float)ctx->fpr[1], (float)ctx->fpr[2]);
}
template void d3_UpdateEnvironmentInterpolation<MemDirect>(ppu_context*);
template void d3_UpdateEnvironmentInterpolation<MemOverlay>(ppu_context*);
