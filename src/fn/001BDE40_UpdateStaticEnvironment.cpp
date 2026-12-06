// D3FN 001BDE40 UpdateStaticEnvironment ret=none unused=r3,f1,v2 depth=4
// FDynamicLightEnvironmentState: what the light of a moving thing is to become, from the light maps' volumes, the lights
// that move and the world's own light. Where no volume is, and for the debugging switches, the original does it.
#include "d3/light_env.h"

D3_LIFTED_DECL(001BDE40);
template <class M> void d3_UpdateStaticEnvironment(ppu_context* ctx)
{
    const uint64_t state = ctx->gpr[3], light = ctx->gpr[4];
    if (!d3le::known_rare() && d3le::environment<M>(ctx, (uint32_t)state, (uint32_t)light)) return;
    ctx->gpr[3] = state;          // the volumes were looked at already: they are calls
    ctx->gpr[4] = light;
    D3_LIFTED(M, ctx, 001BDE40);
}
template void d3_UpdateStaticEnvironment<MemDirect>(ppu_context*);
template void d3_UpdateStaticEnvironment<MemOverlay>(ppu_context*);
