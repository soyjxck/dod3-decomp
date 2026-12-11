// D3FN 005367D0 OctreeRadiusCollide ret=none unused=r3,f1 depth=3
// The octree's components that collide, within a distance of a point (r6: x y z and the distance's square), not the asking
// actor's; r7: an actor may come more than once. r3 the node, r4 the query, r5 the node's middle and half size.
// r3 and f1 stay unused=: the original's are those of the last node its recursion visits, walked inside octree_radius.h.
#include "d3/octree_radius.h"

namespace {
struct Collides {
    bool every;
    template <class M> inline bool wanted(uint32_t query, uint32_t c, uint32_t owner, uint32_t tag) const
    {
        if (owner == M::r32(query + 0x3C)) return false;
        if (!(M::r32(c + 0x12C) & 0x10000000u)) return false;
        if (!(M::r32(owner + 0xB0) & 8)) return false;
        return every || M::r32(owner + 0x18C) != tag;
    }
};
}  // namespace

template <class M> void d3_OctreeRadiusCollide(ppu_context* ctx)
{
    d3oct::Radius<M, Collides> q;
    q.ctx = ctx;
    q.query = (uint32_t)ctx->gpr[4];
    q.filter.every = (uint32_t)ctx->gpr[7] != 0;
    q.run((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6]);
}
template void d3_OctreeRadiusCollide<MemDirect>(ppu_context*);
template void d3_OctreeRadiusCollide<MemOverlay>(ppu_context*);
