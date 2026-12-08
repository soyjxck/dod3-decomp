// D3FN 009DD654 WidgetAcceptsInput ret=r3 depth=2 state=wip
// vt_0173BE18 slot 0x158 (self, x): what slot 0x178 (x) of 01450F78 (self's 0xB4 -> 0x1C) says when set; else, with
// the owner's (0x4C -> 0x438) 0x40 at 56, whether 01451230 (x) is set; else 0.
// D3ALSO 01450F78 01451230
#include "cpu/decomp.h"

template <class M> void d3_WidgetAcceptsInput(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], x = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = M::r32(M::r32(s + 0xB4) + 0x1C);
    D3_CALL(M, ctx, 01450F78);
    const uint32_t r = (uint32_t)ctx->gpr[3];
    const uint32_t code = M::r32(M::r32(M::r32(r) + 0x178));
    ctx->gpr[4] = x;
    ctx->gpr[5] = code;
    d3_icall<M>(ctx, code);
    if (!(uint32_t)ctx->gpr[3] && M::r32(M::r32(M::r32(s + 0x4C) + 0x438) + 0x40) == 56) {
        ctx->gpr[3] = x;
        D3_CALL(M, ctx, 01451230);
        ctx->gpr[3] = (uint32_t)ctx->gpr[3] ? 1 : 0;
    }
    ctx->gpr[1] = sp;
}
template void d3_WidgetAcceptsInput<MemDirect>(ppu_context*);
template void d3_WidgetAcceptsInput<MemOverlay>(ppu_context*);
