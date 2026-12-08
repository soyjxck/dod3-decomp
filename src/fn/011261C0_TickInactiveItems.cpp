// D3FN 011261C0 TickInactiveItems ret=none depth=2 state=wip
// (-, owner, f1 = time) (1 caller): each item of the owner's list (0x54, count 0x58) whose virtual slot 0x30 says 0
// gets 002CDCD0 (item, time).
// D3ALSO 002CDCD0
#include "cpu/decomp.h"

template <class M> void d3_TickInactiveItems(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[4];
    const double t = ctx->fpr[1];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    uint32_t n;
    for (uint32_t i = 0; (int32_t)i < (int32_t)(n = M::r32(o + 0x58)); i++) {
        const uint32_t it = M::r32(M::r32(o + 0x54) + i * 4u);
        const uint32_t code = M::r32(M::r32(M::r32(it) + 0x30));
        ctx->gpr[3] = it;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        if ((int32_t)ctx->gpr[3]) continue;
        ctx->gpr[3] = M::r32(M::r32(o + 0x54) + i * 4u);
        ctx->fpr[1] = t;
        D3_CALL(M, ctx, 002CDCD0);
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = n;
}
template void d3_TickInactiveItems<MemDirect>(ppu_context*);
template void d3_TickInactiveItems<MemOverlay>(ppu_context*);
