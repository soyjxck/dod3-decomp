// D3FN 009417D0 OctreeLineCheck ret=none unused=r3,f1,v2 depth=4
// D3ALSO 0069C870 006A1A74 0013D9C0 000C4800 00049D20
// The pawns' line (or moving box) check through the world's octree (d3/octree_walk.h).
#include "d3/octree_walk.h"

void func_009417D0_lifted(ppu_context* ctx);

template <class M> void d3_OctreeLineCheck(ppu_context* ctx)
{
#if defined(__AVX2__) && defined(__FMA__)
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
