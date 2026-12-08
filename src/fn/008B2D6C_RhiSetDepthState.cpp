// D3FN 008B2D6C RhiSetDepthState ret=none state=wip
// RHISetDepthState (state) (41 callers, render thread): the words of its three GCM setters written in place (d3/gcm.h;
// room for all tested first, else the lifted body, callbacks and all): depth test 0x0A74 (state's 8), depth func
// 0x0A6C (its halfword 0x10), depth mask 0x0A70 (its 0xC).
#include "d3/gcm.h"
D3_LIFTED_DECL(008B2D6C);

template <class M> void d3_RhiSetDepthState(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t c = M::r32(gcm::kContext), cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 24)) return D3_LIFTED(M, ctx, 008B2D6C);
    M::w32(cur, 0x00040A74u);
    M::w32(cur + 4, M::r32(s + 8));
    M::w32(cur + 8, 0x00040A6Cu);
    M::w32(cur + 12, M::r16(s + 0x10));
    M::w32(cur + 16, 0x00040A70u);
    M::w32(cur + 20, M::r32(s + 0xC));
    M::w32(c + gcm::kCurrent, cur + 24);
}
template void d3_RhiSetDepthState<MemDirect>(ppu_context*);
template void d3_RhiSetDepthState<MemOverlay>(ppu_context*);
