// D3FN 005ECC78 ShapesBox ret=none unused=r3,f1 depth=2
// FKAggregateGeom's box: the box around a physics body's spheres, boxes, capsules and convex shapes, at a matrix. With
// scales that differ by axis only the convex shapes count.
// f1 stays unused=: the original's is the last shape's box scratch (or its callee's), worked out inside body_boxes.h.
#include "d3/body_boxes.h"

template <class M> void d3_ShapesBox(ppu_context* ctx)
{
    using namespace d3b;
    const uint32_t out = (uint32_t)ctx->gpr[3], geom = (uint32_t)ctx->gpr[4], matrix = (uint32_t)ctx->gpr[5], scale = (uint32_t)ctx->gpr[6];
    const float s[3] = {d3_rf<M>(scale), d3_rf<M>(scale + 4), d3_rf<M>(scale + 8)};
    M44 m;
    for (uint32_t r = 0; r < 4; r++) m.r[r] = v4_ld<M>(matrix + r * 16);
    store_box<M>(out, shapes_box<M>(geom, m, s), (uint32_t)ctx->gpr[1] - 0x220 + 0x88);
}
template void d3_ShapesBox<MemDirect>(ppu_context*);
template void d3_ShapesBox<MemOverlay>(ppu_context*);
