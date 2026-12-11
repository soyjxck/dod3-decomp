// D3FN 00534408 OctreeLineCheck2 ret=none unused=r3,f1,v2 depth=4
// f1 stays unused=, not proven: the original leaves what its recursive walk last computed (a node bound or a primitive's
// leftover), which d3/octree_walk.h does not track; its callers are virtual and none is known to read it.
// D3ALSO 0069C870 006A1A74 0013D9C0 000C4800 00049D20
// The engine's line (or moving box) check through the world's octree (d3/octree_walk.h).
#include "d3/simd.h"
#include "d3/octree_walk.h"

void func_00534408_lifted(ppu_context* ctx);

template <class M> void d3_OctreeLineCheck2(ppu_context* ctx)
{
#if D3_AVX2
    octree::check<M, 0x0199A950, 0x150, 3>(ctx);
#else
    if constexpr (M::overlay) dod3_ovl_call(ctx, 0x00534408u);
    else {
        func_00534408_lifted(ctx);
        dod3_drain(ctx);
    }
#endif
}
template void d3_OctreeLineCheck2<MemDirect>(ppu_context*);
template void d3_OctreeLineCheck2<MemOverlay>(ppu_context*);
