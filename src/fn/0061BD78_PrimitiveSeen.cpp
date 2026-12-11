// D3FN 0061BD78 PrimitiveSeen ret=r3 unused=f1 depth=3
// A primitive is seen in a view: (renderer, which view, the word of views that see it, compact info, -, "certainly not
// occluded", f1 the squared distance). Its relevance, static meshes, decals and lights go into the view's lists.
// f1 stays unused=: the original's is the last of many scratch values (fade, distances, callees') inside visibility.h.
#include "d3/visibility.h"

template <class M> void d3_PrimitiveSeen(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t R = (uint32_t)ctx->gpr[3], index = (uint32_t)ctx->gpr[4], word = (uint32_t)ctx->gpr[5];
    const vis::Seen s = vis::seen<M>(ctx, sp - 0x180, R, index, M::r32(R + 0x58) + index * vis::kViewSize, (uint32_t)ctx->gpr[6],
                                     (float)ctx->fpr[1], (uint32_t)ctx->gpr[8]);
    if (s.marked) M::w32(word, M::r32(word) | (index & 32 ? 0 : 1u << (index & 31)));
    ctx->gpr[1] = sp;
    ctx->gpr[3] = s.relevant;
}
template void d3_PrimitiveSeen<MemDirect>(ppu_context*);
template void d3_PrimitiveSeen<MemOverlay>(ppu_context*);
