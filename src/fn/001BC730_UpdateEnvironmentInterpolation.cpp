// D3FN 001BC730 UpdateEnvironmentInterpolation ret=none unused=r3,f1,v2 depth=4
// FDynamicLightEnvironmentState: the light of a moving thing, moved towards what it is to be.
#include "d3/light_env.h"

template <class M> void d3_UpdateEnvironmentInterpolation(ppu_context* ctx)
{
    d3le::interpolate<M>((uint32_t)ctx->gpr[3], (float)ctx->fpr[1], (float)ctx->fpr[2]);
}
template void d3_UpdateEnvironmentInterpolation<MemDirect>(ppu_context*);
template void d3_UpdateEnvironmentInterpolation<MemOverlay>(ppu_context*);
