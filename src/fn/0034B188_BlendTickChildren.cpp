// D3FN 0034B188 BlendTickChildren ret=none depth=2 state=wip
// UAnimNodeBlendBase slot 0x14C (node): when the skeletal component's 0x390 changed from the node's 0x48, kept and
// slot 0x148 called; the node's tag (0xB0) = 01A185AC; then each child (24 bytes at 0xB4, count 0xB8) weighted above
// the constant at 0034A550 (or not a number) whose node (8) is not tagged yet gets its slot 0x14C.
#include "cpu/decomp.h"

template <class M> void d3_BlendTickChildren(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    const uint32_t v = M::r32(M::r32(s + 0x3C) + 0x390);
    if (M::r32(s + 0x48) != v) {
        M::w32(s + 0x48, v);
        const uint32_t code = M::r32(M::r32(M::r32(s) + 0x148));
        ctx->gpr[3] = s;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
    }
    M::w32(s + 0xB0, M::r32(0x01A185AC));
    const int32_t n = (int32_t)M::r32(s + 0xB8);
    const double lim = (double)d3_rf<M>(0x0034A550);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t ch = M::r32(s + 0xB4) + (uint32_t)i * 24u;
        const double w = (double)d3_rf<M>(ch + 0xC);
        if (w < lim || w == lim) continue;
        const uint32_t nd = M::r32(ch + 8);
        if (!nd || M::r32(nd + 0xB0) == M::r32(0x01A185AC)) continue;
        const uint32_t code = M::r32(M::r32(M::r32(nd) + 0x14C));
        ctx->gpr[3] = nd;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}
template void d3_BlendTickChildren<MemDirect>(ppu_context*);
template void d3_BlendTickChildren<MemOverlay>(ppu_context*);
