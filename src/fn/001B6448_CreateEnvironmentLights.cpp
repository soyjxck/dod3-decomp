// D3FN 001B6448 CreateEnvironmentLights ret=none unused=r3,f1,v2 depth=3
// FDynamicLightEnvironmentState::CreateEnvironmentLightList: hands the light on to the lights made for it. Here the calls
// in which nothing changed enough, save the shadow's strength; the others go to the original.
#include "d3/light_env.h"

D3_LIFTED_DECL(001B6448);
template <class M> void d3_CreateEnvironmentLights(ppu_context* ctx)
{
    if (d3le::known_rare() || !d3le::hand_over<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (float)ctx->fpr[1], (uint32_t)ctx->gpr[6], 0))
        D3_LIFTED(M, ctx, 001B6448);
}
template void d3_CreateEnvironmentLights<MemDirect>(ppu_context*);
template void d3_CreateEnvironmentLights<MemOverlay>(ppu_context*);
