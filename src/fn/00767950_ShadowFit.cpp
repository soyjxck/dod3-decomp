// D3FN 00767950 ShadowFit ret=r3,f1 unused=v2 depth=1
// The smallest rectangle around a hull as a light sees it: for each edge of the hull (points at r4, pairs of point numbers at
// r5), the rectangle along that edge. Writes its matrix (r7) and the ratio of its sides (r6); 0 when none is big enough.
// f1 as the original leaves it: the first constant (k.big) when it gives 0, the direction's z when it gives 1.
// v2 stays unused=: when no edge gives a rectangle the original's is scratch of its edge loop (measure/choose in shadow_fit.h).
#include "d3/shadow_fit.h"

D3_LIFTED_DECL(00767950);

template <class M> void d3_ShadowFit(ppu_context* ctx)
{
    using namespace shadow_fit;
    const uint32_t dir = (uint32_t)ctx->gpr[3], hull = (uint32_t)ctx->gpr[4], pairs = (uint32_t)ctx->gpr[5];
    const uint32_t out = (uint32_t)ctx->gpr[7];
    uint32_t points = M::r32(hull + 0x60), edges = M::r32(pairs + 0x30);
    if (!points) points = hull;
    if (!edges) edges = pairs;
    const int32_t np = (int32_t)M::r32(hull + 0x64), ne = (int32_t)M::r32(pairs + 0x34);
    if (ne <= 0) {
        ctx->gpr[3] = 0;
        ctx->fpr[1] = d3_rf<M>(0x007678C0);
        return;
    }
    if (np > 64) {
        D3_LIFTED(M, ctx, 00767950);
        return;
    }
    const Constants k = constants<M>();
    const float d[3] = { d3_rf<M>(dir), d3_rf<M>(dir + 4), d3_rf<M>(dir + 8) };
    float px[64], py[64], pz[64];
    for (int32_t i = 0; i < np; i++)
        px[i] = d3_rf<M>(points + i * 12), py[i] = d3_rf<M>(points + i * 12 + 4), pz[i] = d3_rf<M>(points + i * 12 + 8);
    const bool middle = M::r32(0x01A13140) == 0;
    Best t = { k.big, 0, 0, {}, {}, 0, 0, false };
    for (int32_t first = 0; first < ne; first += 8) {
        const int n = ne - first < 8 ? ne - first : 8;
        alignas(32) float x0[8], y0[8], z0[8], x1[8], y1[8], z1[8];
        for (int i = 0; i < n; i++) {
            const uint32_t e = edges + (first + i) * 4, p = points + M::r16(e) * 12, q = points + M::r16(e + 2) * 12;
            x0[i] = d3_rf<M>(p), y0[i] = d3_rf<M>(p + 4), z0[i] = d3_rf<M>(p + 8);
            x1[i] = d3_rf<M>(q), y1[i] = d3_rf<M>(q + 4), z1[i] = d3_rf<M>(q + 8);
        }
        for (int i = n; i < 8; i++) x0[i] = x0[0], y0[i] = y0[0], z0[i] = z0[0], x1[i] = x1[0], y1[i] = y1[0], z1[i] = z1[0];
        Edges e;
        memcpy(&e.x0, x0, 32), memcpy(&e.y0, y0, 32), memcpy(&e.z0, z0, 32);
        memcpy(&e.x1, x1, 32), memcpy(&e.y1, y1, 32), memcpy(&e.z1, z1, 32);
        Group g;
        measure(k, d, e, px, py, pz, np, middle, g);
        choose(k, g, n, middle, t);
    }
    if (!t.any) {
        ctx->gpr[3] = 0;
        ctx->fpr[1] = k.big;
        return;
    }
    V4 m[4];
    d3_wf<M>((uint32_t)ctx->gpr[6] & ~3u, finish<M>(k, d, t, m));
    if (!(t.area > k.least)) {
        ctx->gpr[3] = 0;
        ctx->fpr[1] = k.big;
        return;
    }
    for (int i = 0; i < 4; i++) {
        const V4b b = v4_swap((V4b)v4_fix(m[i]));
        M::wr((out & ~3u) + i * 16, &b, 16);
    }
    ctx->gpr[3] = 1;
    ctx->fpr[1] = d[2];
}
template void d3_ShadowFit<MemDirect>(ppu_context*);
template void d3_ShadowFit<MemOverlay>(ppu_context*);
