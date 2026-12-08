// D3FN 0135E448 StaticObjectWord2 ret=r3 depth=2 state=wip
// (1 caller): as 0135E358 for the static object at 01AEA070 (flag 01AEA088, vtable 016E4380): its word at 0x14.
// D3ALSO 002684C4
#include "cpu/decomp.h"

template <class M> void d3_StaticObjectWord2(ppu_context* ctx)
{
    if (!M::r8(0x01AEA088)) {
        const uint32_t o = 0x01AEA070;
        const uint32_t w = M::r32(o + 0x10) & 0x7FFFFFFFu;
        M::w32(o + 8, 0);
        M::w32(o + 0xC, 0);
        M::w32(o + 0x14, 0);
        M::w32(o + 0x10, w);
        M::w32(o, 0x016E4380u);
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x70;
        ctx->gpr[3] = o;
        ctx->gpr[4] = 0x01AF0000;
        ctx->gpr[5] = 0;
        ctx->gpr[6] = 0x016E4380;
        ctx->gpr[7] = w;
        D3_CALL(M, ctx, 002684C4);
        ctx->gpr[1] = sp;
        M::w8(0x01AEA088, 1);
    }
    ctx->gpr[3] = M::r32(0x01AEA084);
}
template void d3_StaticObjectWord2<MemDirect>(ppu_context*);
template void d3_StaticObjectWord2<MemOverlay>(ppu_context*);
