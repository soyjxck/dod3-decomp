// D3FN 006205A4 NotifySceneListeners ret=none depth=2 state=wip
// (context) (2 callers): the float at 0199AE1C set to -1.0 for the duration; for each allocated entry of the sparse
// array at the context's object (0) + 0x3F38 (d3/tset.h's set-bit walk), the object its entry points at gets its slot
// 0x8 called with the context; then the float restored.
#include "d3/tset.h"

template <class M> void d3_NotifySceneListeners(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], o = M::r32(s);
    const float saved = d3_rf<M>(0x0199AE1C);
    M::w32(0x0199AE1C, 0xBF800000u);
    const uint64_t sp = ctx->gpr[1];
    tset::for_each_allocated<M>(o + 0x3F38, [&](int32_t i) {
        const uint32_t p = M::r32(M::r32(M::r32(o + 0x3F38) + (uint32_t)i * 4u));
        if (!p) return;
        const uint32_t code = M::r32(M::r32(M::r32(p) + 8));
        ctx->gpr[1] = sp - 0xD0;
        ctx->gpr[3] = p;
        ctx->gpr[4] = s;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
    });
    d3_wf<M>(0x0199AE1C, saved);
}
template void d3_NotifySceneListeners<MemDirect>(ppu_context*);
template void d3_NotifySceneListeners<MemOverlay>(ppu_context*);
