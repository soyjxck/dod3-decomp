// D3FN 001B6448 CreateEnvironmentLights ret=r3 unused=f1,v2 depth=3
// FDynamicLightEnvironmentState::CreateEnvironmentLightList: hands the light on to the lights made for it. Here the calls
// in which nothing changed enough, save the shadow's strength; the others go to the original.
// f1 stays unused=, not proven: the original leaves |l1 - l2| of the shadow-light check, only known inside d3/light_env.h hand_over. Its callers are virtual; none is known to read it.
#include "d3/light_env.h"

D3_LIFTED_DECL(001B6448);
template <class M> void d3_CreateEnvironmentLights(ppu_context* ctx)
{
    if (d3le::known_rare() || !d3le::hand_over<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (float)ctx->fpr[1], (uint32_t)ctx->gpr[6], 0))
        D3_LIFTED(M, ctx, 001B6448);
    else ctx->gpr[3] = 0;   // r3 as the original leaves it on this path: the shadow light (+0x5C0), none here
}
template void d3_CreateEnvironmentLights<MemDirect>(ppu_context*);
template void d3_CreateEnvironmentLights<MemOverlay>(ppu_context*);
