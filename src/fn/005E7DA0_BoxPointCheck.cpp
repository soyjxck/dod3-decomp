// D3FN 005E7DA0 BoxPointCheck ret=r3 unused=f1 depth=2
// FKBoxElem::PointCheck: a standing box (r8 its middle, r9 its half sizes) against a turned one (r3 its sizes, r6 its
// matrix, f1 its scale): 0 when they overlap, with the shortest way out (r4+14 direction, r5 how far). 0120D2E0 inside.
#include "d3/box_check.h"

D3_LIFTED_DECL(005E7DA0);

using namespace d3box;

template <class M> void d3_BoxPointCheck(ppu_context* ctx)
{
    const uint32_t elem = (uint32_t)ctx->gpr[3], res = (uint32_t)ctx->gpr[4], time = (uint32_t)ctx->gpr[5], mat = (uint32_t)ctx->gpr[6],
                   loc = (uint32_t)ctx->gpr[8], ext = (uint32_t)ctx->gpr[9];
    const float f = (float)(ctx->fpr[1] * (double)d3_rf<M>(0x0025ACA0));
    const auto three = [](uint32_t ea) {
        const V3 v = d3v::rd3<M>(ea);
        return (V4){ v.x, v.y, v.z, 0.0f };
    };
    const V4 a[3] = { three(mat), three(mat + 16), three(mat + 32) }, c = three(mat + 48), h = three(elem + 0x40) * v4_splat(f);
    const Place p = { three(loc), three(ext) };
    Numbers num = Numbers::get<M>();
    bool usual = num.least == 0.0001 && finite3(a[0]) && finite3(a[1]) && finite3(a[2]) && finite3(c) && finite3(h) && finite3(p.at) && finite3(p.size);
    if (usual && apart(a, c, h, p, vabs(c))) {
        ctx->gpr[3] = 1;
        return;
    }
    if (usual) {
        num.rest<M>();
        usual = num.usual();
    }
    if (!usual) {
        D3_LIFTED(M, ctx, 005E7DA0);
        return;
    }
    Out o;
    if (!overlap(a, c, h, p, o)) {
        ctx->gpr[3] = 1;
        return;
    }
    d3_wf<M>(res + 0x14, o.n.x);
    d3_wf<M>(res + 0x18, o.n.y);
    d3_wf<M>(res + 0x1C, o.n.z);
    d3_wf<M>(time, o.time);
    ctx->gpr[3] = 0;
}
template void d3_BoxPointCheck<MemDirect>(ppu_context*);
template void d3_BoxPointCheck<MemOverlay>(ppu_context*);
