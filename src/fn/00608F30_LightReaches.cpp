// D3FN 00608F30 LightReaches ret=r3 unused=f1,v2 depth=2 state=wip
// Does a light (r3, its short description) reach an object (r4, its compact info)? The text is in shadow_gather.h, where the
// walk 00775260 uses it. state=wip: no recordings of its own, only made calls.
#include "d3/shadow_gather.h"

template <class M> void d3_LightReaches(ppu_context* ctx)
{
    const uint32_t lc = (uint32_t)ctx->gpr[3], comp = (uint32_t)ctx->gpr[4];
    ctx->gpr[3] = shadows::lit_by<M>(ctx, ctx->gpr[1], lc, comp, M::r32(comp + 0x44)) ? 1 : 0;
}
template void d3_LightReaches<MemDirect>(ppu_context*);
template void d3_LightReaches<MemOverlay>(ppu_context*);
