// D3FN 009417D0 OctreeLineCheck ret=none unused=r3,f1,v2 depth=4
// D3ALSO 0069C870 006A1A74 0013D9C0 000C4800 00049D20
// The pawns' line (or moving box) check through the world's octree (d3/octree_walk.h).
// f1: scratch of the walk (a node bound loaded from r23, or the hit callbacks'/0013D9C0's f1); only inside octree_walk.h, not reachable natively (Mac's liveness pass to prove unused)
#include "d3/simd.h"
#include "d3/octree_walk.h"

void func_009417D0_lifted(ppu_context* ctx);

template <class M> void d3_OctreeLineCheck(ppu_context* ctx)
{
#if D3_AVX2
    octree::check<M, 0x019A7190, 0x160, 4>(ctx);
#else
    if constexpr (M::overlay) dod3_ovl_call(ctx, 0x009417D0u);
    else {
        func_009417D0_lifted(ctx);
        dod3_drain(ctx);
    }
#endif
}
template void d3_OctreeLineCheck<MemDirect>(ppu_context*);
template void d3_OctreeLineCheck<MemOverlay>(ppu_context*);
