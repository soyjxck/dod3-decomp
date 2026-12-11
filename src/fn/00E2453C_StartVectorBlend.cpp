// D3FN 00E2453C StartVectorBlend ret=none unused=f1,r3 depth=2
// (blend, &target) (2 callers): the vector form of 00E24420. Unless the target equals the current vector (0xDC..0xE4):
// the target kept at 0xAF0, the half-way vector (current + target) * the TOC's float at -0x1F7C at 0xAFC, the start
// time (0xABC) at 0xB08, the current vector at 0xB10, and the end time at 0xB0C = start + ((dot * c + c) + d) * (len -
// len * k) + len * k with c, d the TOC's floats at -0x1F58 / -0x1F80, len the blend length (4) and k the one at
// -0x1F7C; then the half-way vector normalised by 00E244D8 (a tail call, in this function's frame). Steps as the lifted
// code.
// D3ALSO 00E244D8
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_StartVectorBlend(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double cx = f(s + 0xDC), cy = f(s + 0xE0), cz = f(s + 0xE4);
    if (cx == f(v) && cy == f(v + 4) && cz == f(v + 8)) return;
    const double vx = f(v);
    d3_wf<M>(s + 0xAF0, (float)vx);
    const double hx = adds(cx, vx);
    double vy = f(v + 4);
    d3_wf<M>(s + 0xAF4, (float)vy);
    const double hy = adds(cy, vy);
    double vz = f(v + 8);
    d3_wf<M>(s + 0xAF8, (float)vz);
    const double hz = adds(cz, vz);
    const double yy = muls(cy, f(v + 4));
    const double k = f(0x0197F0FC), c = f(0x0197F120), d = f(0x0197F0F8), len = f(s + 4);
    const double lk = muls(len, k);
    const double start = f(s + 0xABC);
    d3_wf<M>(s + 0xB08, (float)start);
    d3_wf<M>(s + 0xB10, (float)cx);
    d3_wf<M>(s + 0xB14, (float)cy);
    const double xy = madds(cx, f(v), yy);
    d3_wf<M>(s + 0xB18, (float)cz);
    const double span = subs(len, lk);
    d3_wf<M>(s + 0xAFC, (float)muls(hx, k));
    d3_wf<M>(s + 0xB00, (float)muls(hy, k));
    d3_wf<M>(s + 0xB04, (float)muls(hz, k));
    const double dot = madds(cz, f(v + 8), xy);
    const double t = madds(adds(madds(dot, c, c), d), span, lk);
    d3_wf<M>(s + 0xB0C, (float)adds(start, t));
    ctx->gpr[3] = s;
    ctx->gpr[4] = s + 0xAFC;
    D3_CALL(M, ctx, 00E244D8);
}
template void d3_StartVectorBlend<MemDirect>(ppu_context*);
template void d3_StartVectorBlend<MemOverlay>(ppu_context*);
