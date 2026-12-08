// D3FN 002CE03C ComponentConditionalUpdate ret=none depth=2 state=wip
// (component, a, b, c, quiet) (11 callers): not attached (flag 0x80000000 of 0x50 clear): 002CDA80 (component, a, b,
// c); flag 0x20000000: slot 0x134 (1), 0x48 and 0x4C cleared, then 002CDA80; flag 0x10000000: cleared, slot 0x128
// (c) and, still attached, slot 0x130. Then unless quiet, slot 0x140.
// D3ALSO 002CDA80
#include "cpu/decomp.h"

template <class M> void d3_ComponentConditionalUpdate(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t a = ctx->gpr[4], b = ctx->gpr[5], c = ctx->gpr[6], quiet = ctx->gpr[7];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    const auto vcall = [&](uint32_t slot, bool arg, uint64_t v) {
        const uint32_t code = M::r32(M::r32(M::r32(s) + slot));
        ctx->gpr[3] = s;
        if (arg) {
            ctx->gpr[4] = v;
            ctx->gpr[5] = code;
        } else ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
    };
    const auto update = [&](uint64_t e) {   // 002CDA80 takes a fifth argument: quiet, or 0 after slot 0x134
        ctx->gpr[3] = s;
        ctx->gpr[4] = a;
        ctx->gpr[5] = b;
        ctx->gpr[6] = c;
        ctx->gpr[7] = e;
        D3_CALL(M, ctx, 002CDA80);
    };
    const uint32_t f = M::r32(s + 0x50);
    if (!(f >> 31)) update(quiet);
    else if (f >> 29 & 1) {
        vcall(0x134, true, 1);
        M::w32(s + 0x48, 0);
        M::w32(s + 0x4C, 0);
        update(0);
    } else if (f >> 28 & 1) {
        M::w32(s + 0x50, f & ~0x10000000u);
        vcall(0x128, true, c);
        if (M::r32(s + 0x50) >> 31) vcall(0x130, false, 0);
    }
    if (!(uint32_t)quiet) vcall(0x140, false, 0);
    ctx->gpr[1] = sp;
}
template void d3_ComponentConditionalUpdate<MemDirect>(ppu_context*);
template void d3_ComponentConditionalUpdate<MemOverlay>(ppu_context*);
