// D3FN 001C2088 UpdateLightEnvironmentOwner ret=r3 unused=f1,v2 depth=4
// FDynamicLightEnvironmentState: the bounds, channels and package of what is lit. Returns whether any of it is in the scene.
// f1 stays unused=, not proven: the bounds origin's z unless a component virtual changed it, which only d3/light_env.h update_owner knows. Its callers are virtual; none is known to read it.
#include "d3/light_env.h"

D3_LIFTED_DECL(001C2088);
template <class M> void d3_UpdateLightEnvironmentOwner(ppu_context* ctx)
{
    uint32_t shown;
    if (!d3le::known_rare() && d3le::update_owner<M>(ctx, (uint32_t)ctx->gpr[3], 0, &shown)) ctx->gpr[3] = shown;
    else D3_LIFTED(M, ctx, 001C2088);
}
template void d3_UpdateLightEnvironmentOwner<MemDirect>(ppu_context*);
template void d3_UpdateLightEnvironmentOwner<MemOverlay>(ppu_context*);
