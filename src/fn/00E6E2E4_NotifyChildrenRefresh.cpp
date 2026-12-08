// D3FN 00E6E2E4 NotifyChildrenRefresh ret=none depth=2 state=wip
// (node, f1) (4 callers): 00E62684 (node + 0x74) inlined (f1 kept at 0x90, byte 0x94 = 1); with 0x1C and a first child
// (0) set: for it and then each further child (4, 8 ... up to 5 more, ending at the first empty one) 00E6E21C (node)
// and the child's virtual slot 0x54.
// D3ALSO 00E6E21C
#include "cpu/decomp.h"

template <class M> void d3_NotifyChildrenRefresh(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    d3_wf<M>(s + 0x90, (float)ctx->fpr[1]);
    M::w8(s + 0x94, 1);
    ctx->gpr[4] = 1;
    const uint32_t first = M::r32(s);
    if (M::r32(s + 0x1C) && first) {
        const auto visit = [&](uint32_t ch) {
            ctx->gpr[3] = s;
            D3_CALL(M, ctx, 00E6E21C);
            const uint32_t code = M::r32(M::r32(M::r32(ch) + 0x54));
            ctx->gpr[3] = ch;
            ctx->gpr[4] = code;
            d3_icall<M>(ctx, code);
        };
        visit(first);
        for (uint32_t i = 0;; i++) {
            const uint32_t ch = M::r32(s + 4 + i * 4u);
            if (!ch || i >= 5) break;
            visit(ch);
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_NotifyChildrenRefresh<MemDirect>(ppu_context*);
template void d3_NotifyChildrenRefresh<MemOverlay>(ppu_context*);
