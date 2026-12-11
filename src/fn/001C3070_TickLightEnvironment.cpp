// D3FN 001C3070 TickLightEnvironment ret=none unused=r3,f1,v2 depth=3
// FDynamicLightEnvironmentState::Tick: with what it calls (001C2088, 001BC730, 001BC248, 001B6448) written out where that is
// not rare.
// r3 stays unused=, not proven: it depends on the path d3/light_env.h tick took, which this body cannot tell afterwards. Its callers are virtual; none is known to read it.
#include "d3/light_env.h"

template <class M> void d3_TickLightEnvironment(ppu_context* ctx)
{
    d3le::tick<M>(ctx, (uint32_t)ctx->gpr[3], (float)ctx->fpr[1]);
}
template void d3_TickLightEnvironment<MemDirect>(ppu_context*);
template void d3_TickLightEnvironment<MemOverlay>(ppu_context*);
