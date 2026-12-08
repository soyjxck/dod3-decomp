// D3FN 008B2678 RhiSetRasterizerState ret=none state=wip
// RHISetRasterizerState (state) (27 callers, render thread): the cull word (0xC) and the fill halfword (0x10) kept at
// 01A2A7D8/DC, then the words of six GCM setters written in place (d3/gcm.h; room for all of them tested first, else
// the lifted body, callbacks and all): 0x183C (cull word), 0x1834 (0x10), 0x1828 and 0x182C (0x8), then with a depth
// bias (|0x18| above the constant at 008B266C, or |0x14| not at most it) the polygon offset 0x1A78 (0x18, (0x14 + the
// float at 01A12AF8) times the constant at 008B2670) and 0x0A68 = 1, else 0x0A68 = 0. Float steps as the lifted code's.
#include "d3/gcm.h"
#include "d3/ppu_double.h"
D3_LIFTED_DECL(008B2678);

template <class M> void d3_RhiSetRasterizerState(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t c = M::r32(gcm::kContext), cur = M::r32(c + gcm::kCurrent);
    const double lim = (double)d3_rf<M>(0x008B266C);
    const double f18 = (double)d3_rf<M>(s + 0x18), f14 = (double)d3_rf<M>(s + 0x14);
    const bool bias = fabs(f18) > lim || !(fabs(f14) < lim || fabs(f14) == lim);
    if (!gcm::room<M>(c, cur, bias ? 52 : 40)) return D3_LIFTED(M, ctx, 008B2678);
    const uint32_t cull = M::r32(s + 0xC), fill = M::r16(s + 0x10), mode = M::r16(s + 8);
    M::w32(0x01A2A7D8, cull);
    M::w16(0x01A2A7DC, (uint16_t)fill);
    M::w32(cur, 0x0004183Cu);
    M::w32(cur + 4, cull);
    M::w32(cur + 8, 0x00041834u);
    M::w32(cur + 12, fill);
    M::w32(cur + 16, 0x00041828u);
    M::w32(cur + 20, mode);
    M::w32(cur + 24, 0x0004182Cu);
    M::w32(cur + 28, mode);
    uint32_t at = cur + 32;
    if (bias) {
        const double units = muls(adds(f14, (double)d3_rf<M>(0x01A12AF8)), (double)d3_rf<M>(0x008B2670));
        M::w32(at, 0x00080A78u);
        d3_wf<M>(at + 4, (float)f18);
        d3_wf<M>(at + 8, (float)units);
        at += 12;
    }
    M::w32(at, 0x00040A68u);
    M::w32(at + 4, bias ? 1 : 0);
    M::w32(c + gcm::kCurrent, at + 8);
}
template void d3_RhiSetRasterizerState<MemDirect>(ppu_context*);
template void d3_RhiSetRasterizerState<MemOverlay>(ppu_context*);
