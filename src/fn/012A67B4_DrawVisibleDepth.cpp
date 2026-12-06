// D3FN 012A67B4 DrawVisibleDepth ret=r3 unused=f1 depth=2
// Draws the meshes of the depth pass's static list that a view sees, those with holes or moving vertices, with 012A6598 in it:
// (list, view, bit map of the meshes seen). Answers whether there were any.
#include "d3/depth_pass.h"

template <class M> void d3_DrawVisibleDepth(ppu_context* ctx)
{
    const uint32_t view = (uint32_t)ctx->gpr[4];
    const uint64_t r1 = ctx->gpr[1], sp = r1 - 0xD0, frame = sp - 0xD0;
    const bool any = draw_list::visible<M, 88, 12>(
        (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[5], (uint32_t)sp + 0x70, [&](uint32_t link, uint32_t element, uint32_t set) {
            const uint32_t policy = link + 24;
            if (!M::r32(set)) {
                ctx->gpr[1] = frame;
                depth_pass::shared<M>(ctx, policy, view, link + 60);
                M::w32(set, 1);
            }
            const auto passes = [&](uint64_t index) {
                for (uint32_t pass = 0; pass < (M::r32(link + 0x28) >> 29 & 1) + 1; pass++) {
                    const uint32_t mesh = M::r32(element + 4);
                    ctx->gpr[1] = frame;
                    depth_pass::mesh<M, false>(ctx, policy, view, M::r32(mesh + 0x10C), mesh, index, pass, element);
                    depth_pass::draw_element<M>(ctx, frame, policy, M::r32(element + 4), index);
                }
            };
            if (M::r32(M::r32(element + 4) + 0xC0) == 1) passes(0);
            else draw_list::seen_elements<M>(ctx, frame, (uint32_t)frame + 0x70, element + 4, view, passes);
        });
    ctx->gpr[1] = r1;
    ctx->gpr[3] = any;
}
template void d3_DrawVisibleDepth<MemDirect>(ppu_context*);
template void d3_DrawVisibleDepth<MemOverlay>(ppu_context*);
