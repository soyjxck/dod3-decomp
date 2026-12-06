// D3FN 01138A70 PlaneOfPoints ret=none unused=f1 depth=1
// The plane through three points (r4 to r9, two registers each): its normal, and its distance from the origin. The original
// makes the normal's length one twice, from the same numbers.
#include "d3/v4.h"
#include "d3/vec3_exact.h"

D3_LIFTED_DECL(01138A70);

template <class M> void d3_PlaneOfPoints(ppu_context* ctx)
{
    using namespace d3v;
    const uint32_t out = (uint32_t)ctx->gpr[3], sp = (uint32_t)ctx->gpr[1], k = 0x0008B5C0;
    // The registers are put where the caller left room for them.
    M::w64(sp + 0x38, ctx->gpr[4]);
    M::w32(sp + 0x40, (uint32_t)(ctx->gpr[5] >> 32));
    M::w64(sp + 0x48, ctx->gpr[6]);
    M::w32(sp + 0x50, (uint32_t)(ctx->gpr[7] >> 32));
    M::w64(sp + 0x58, ctx->gpr[8]);
    M::w32(sp + 0x60, (uint32_t)(ctx->gpr[9] >> 32));
    const auto f = [](uint32_t v) { float x; memcpy(&x, &v, 4); return x; };
    const V3 a = { f((uint32_t)(ctx->gpr[4] >> 32)), f((uint32_t)ctx->gpr[4]), f((uint32_t)(ctx->gpr[5] >> 32)) };
    const V3 b = { f((uint32_t)(ctx->gpr[6] >> 32)) - a.x, f((uint32_t)ctx->gpr[6]) - a.y, f((uint32_t)(ctx->gpr[7] >> 32)) - a.z };
    const V3 c = { f((uint32_t)(ctx->gpr[8] >> 32)) - a.x, f((uint32_t)ctx->gpr[8]) - a.y, f((uint32_t)(ctx->gpr[9] >> 32)) - a.z };
    V3 n = { fma1(b.y, c.z, -(b.z * c.y)), fma1(b.z, c.x, -(b.x * c.z)), fma1(b.x, c.y, -(b.y * c.x)) };
    safe_normal(d3_rf<M>(k), d3_rf<M>(k + 4), d3_rf<M>(k + 8), d3_rf<M>(k + 12), n);
    const float w = fma1(a.z, n.z, fma1(a.x, n.x, a.y * n.y));
    if (__builtin_expect(w != w, 0)) {          // infinite points: the lifted code's sign of what is not a number
        D3_LIFTED(M, ctx, 01138A70);
        return;
    }
    d3_wf<M>(out, n.x);
    d3_wf<M>(out + 4, n.y);
    d3_wf<M>(out + 8, n.z);
    d3_wf<M>(out + 12, w);
}
template void d3_PlaneOfPoints<MemDirect>(ppu_context*);
template void d3_PlaneOfPoints<MemOverlay>(ppu_context*);
