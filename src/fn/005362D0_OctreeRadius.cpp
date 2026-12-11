// D3FN 005362D0 OctreeRadius ret=none unused=r3,f1 depth=3
// The octree's components within a distance of a point (r6: x y z and the distance's square), each actor once. r3 the
// node, r4 the query, r5 the node's middle and half size.
// r3 and f1 stay unused=: the original's are those of the last node its recursion visits, walked inside octree_radius.h.
#include "d3/octree_radius.h"

namespace {
struct Any {
    template <class M> inline bool wanted(uint32_t, uint32_t, uint32_t owner, uint32_t tag) const { return M::r32(owner + 0x18C) != tag; }
};
}  // namespace

template <class M> void d3_OctreeRadius(ppu_context* ctx)
{
    d3oct::Radius<M, Any> q;
    q.ctx = ctx;
    q.query = (uint32_t)ctx->gpr[4];
    q.run((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6]);
}
template void d3_OctreeRadius<MemDirect>(ppu_context*);
template void d3_OctreeRadius<MemOverlay>(ppu_context*);
