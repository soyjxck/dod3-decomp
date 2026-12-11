// D3FN 009DD5B0 WidgetsForward15C ret=r3 depth=2
// vt_0173BE18 slot 0x154 (self, x): slot 0x15C (x) of 01450CC0 (self's 0xB4 -> 0x4) and of 01450498 (0xB4 -> 0x50),
// each when set.
// D3ALSO 01450CC0 01450498
#include "cpu/decomp.h"

template <class M> void d3_WidgetsForward15C(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], x = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    ctx->gpr[3] = M::r32(M::r32(s + 0xB4) + 4);
    D3_CALL(M, ctx, 01450CC0);
    const uint32_t a = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = M::r32(M::r32(s + 0xB4) + 0x50);
    D3_CALL(M, ctx, 01450498);
    const uint32_t b = (uint32_t)ctx->gpr[3];
    const uint32_t objs[2] = {a, b};
    // r3 is left as it is: the last slot 0x15C call's, or 01450498's with neither set
    for (const uint32_t o : objs) {
        if (!o) continue;
        const uint32_t code = M::r32(M::r32(M::r32(o) + 0x15C));
        ctx->gpr[3] = o;
        ctx->gpr[4] = x;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}
template void d3_WidgetsForward15C<MemDirect>(ppu_context*);
template void d3_WidgetsForward15C<MemOverlay>(ppu_context*);
