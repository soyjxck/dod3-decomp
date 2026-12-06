// D3FN 0128EE28 OctreeMapSet ret=none unused=r3 depth=2
// The map "where in the scene's octree is this primitive component": TMap::Set(result, map, {key, &value}, &was there).
#include "d3/scene_octree.h"

template <class M> void d3_OctreeMapSet(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], map = (uint32_t)ctx->gpr[4], pair = (uint32_t)ctx->gpr[5], there = (uint32_t)ctx->gpr[6];
    const uint64_t r1 = ctx->gpr[1];
    const uint32_t value = M::r32(pair + 4), key = M::r32(pair);
    if (there) M::w32(there, ptr_map::find<M, 24>(map, key, ptr_map::hash(key)) != 0xFFFFFFFFu);
    const uint32_t index = octree::map_set<M>(ctx, (uint32_t)r1 - 0xB0, map, key, M::r32(value), M::r32(value + 4), M::r32(value + 8));
    M::w32(out, index);
    ctx->gpr[1] = r1;
}
template void d3_OctreeMapSet<MemDirect>(ppu_context*);
template void d3_OctreeMapSet<MemOverlay>(ppu_context*);
