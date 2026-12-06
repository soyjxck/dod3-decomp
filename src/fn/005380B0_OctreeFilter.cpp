// D3FN 005380B0 OctreeFilter ret=none depth=3
// FOctreeNode::SingleNodeFilter: down the octree of primitives to the smallest node that holds the whole box, and 00537BD0
// there. The original calls itself for each level, with the box worked out again.
#include "d3/v4.h"
#include "d3/vec3_exact.h"

template <class M> void d3_OctreeFilter(ppu_context* ctx)
{
    uint32_t node = (uint32_t)ctx->gpr[3];
    const uint32_t prim = (uint32_t)ctx->gpr[4], octree = (uint32_t)ctx->gpr[5];
    uint32_t bounds = (uint32_t)ctx->gpr[6];        // x, y, z, the half size
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xF0;
    const float ox = d3_rf<M>(prim + 0x5C), oy = d3_rf<M>(prim + 0x60), oz = d3_rf<M>(prim + 0x64);
    const float ex = d3_rf<M>(prim + 0x68), ey = d3_rf<M>(prim + 0x6C), ez = d3_rf<M>(prim + 0x70);
    const float x0 = ox - ex, x1 = ox + ex, y0 = oy - ey, y1 = oy + ey, z0 = oz - ez, z1 = oz + ez;
    float cx = d3_rf<M>(bounds), cy = 0, cz = 0, size = 0;
    bool top = true;
    for (;;) {
        int32_t child = 0;
        if (!(x0 <= cx)) child = 4;
        else if (!(x1 <= cx)) child = -1;
        if (child >= 0) {
            if (top) cy = d3_rf<M>(bounds + 4);
            if (!(y0 <= cy)) child |= 2;
            else if (y1 > cy) child = -1;
        }
        if (child >= 0) {
            if (top) cz = d3_rf<M>(bounds + 8);
            if (!(z0 <= cz)) child |= 1;
            else if (z1 > cz) child = -1;
        }
        const uint32_t children = M::r32(node + 0xC);
        if (!children || child < 0) break;
        if (top) size = d3_rf<M>(bounds + 12);
        size = size * d3_rf<M>(0x0025ACA0);
        cx = d3v::fma1(child & 4 ? 1.0f : -1.0f, size, cx);
        cy = d3v::fma1(child & 2 ? 1.0f : -1.0f, size, cy);
        cz = d3v::fma1(child & 1 ? 1.0f : -1.0f, size, cz);
        node = children + (uint32_t)child * 16;
        top = false;
    }
    if (!top) {
        bounds = (uint32_t)ctx->gpr[1] + 112;
        d3_wf<M>(bounds, cx);
        d3_wf<M>(bounds + 4, cy);
        d3_wf<M>(bounds + 8, cz);
        d3_wf<M>(bounds + 12, size);
    }
    ctx->gpr[3] = node;
    ctx->gpr[4] = prim;
    ctx->gpr[5] = octree;
    ctx->gpr[6] = bounds;
    D3_CALL(M, ctx, 00537BD0);
    ctx->gpr[1] = sp;
}
template void d3_OctreeFilter<MemDirect>(ppu_context*);
template void d3_OctreeFilter<MemOverlay>(ppu_context*);
