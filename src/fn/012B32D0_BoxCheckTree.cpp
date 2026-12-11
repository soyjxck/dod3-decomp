// D3FN 012B32D0 BoxCheckTree ret=r3 unused=f1,v2 depth=2
// f1, v2: scratch of the lifted walk's triangle and box tests (d3/kdop_walk.h never computes them); not reachable natively (Mac's liveness pass to prove unused)
// A moving box against a static mesh's collision tree: r3 the node (6 bytes), r4 the node in flight, r5 the query
// (d3/kdop.h). The walk is in d3/kdop_walk.h, the triangle test (what can be said without func_00272E58) in
// d3/sat_box_triangle.h. Without the vector instructions, and before the program's tables are ready, the lifted code.
#include "d3/simd.h"
#include "d3/kdop_walk.h"

void func_012B32D0_lifted(ppu_context* ctx);

template <class M> void d3_BoxCheckTree(ppu_context* ctx)
{
#if D3_AVX2
    using namespace kdop;
    const uint32_t check = (uint32_t)ctx->gpr[5], bounds = (uint32_t)ctx->gpr[4];
    GuestCheck<M> c(check);
    BoxWalk<M, GuestCheck<M>> w(ctx, c);
    const int hit = w.run(M::r32(check + kTree), (uint32_t)ctx->gpr[3], M::r32(bounds + kBoundsNode), M::r32(bounds + kBoundsFirst),
                          (int32_t)M::r32(bounds + kBoundsCount), [&] { return six<M>(bounds & ~15u); });
    if (hit >= 0) {
        ctx->gpr[3] = (uint32_t)hit;
        return;
    }
#endif
    if constexpr (M::overlay) dod3_ovl_call(ctx, 0x012B32D0u);
    else {
        func_012B32D0_lifted(ctx);
        dod3_drain(ctx);
    }
}
template void d3_BoxCheckTree<MemDirect>(ppu_context*);
template void d3_BoxCheckTree<MemOverlay>(ppu_context*);
