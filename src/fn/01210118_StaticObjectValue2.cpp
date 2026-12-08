// D3FN 01210118 StaticObjectValue2 ret=r3 depth=2 state=wip
// (2 callers): as 01210190 for the function-static object at 01AD87F8 (flag 01AD8810, vtable 0165BD04).
// D3ALSO 002684C4
#include "cpu/decomp.h"

template <class M> void d3_StaticObjectValue2(ppu_context* ctx)
{
    const uint32_t o = 0x01AD87F8;
    if (!M::r8(0x01AD8810)) {
        const uint32_t w = M::r32(o + 0x10) & 0x7FFFFFFFu;
        M::w32(o + 8, 0);
        M::w32(o + 0xC, 0);
        M::w32(o + 0x14, 0);
        M::w32(o + 0x10, w);
        M::w32(o, 0x0165BD04u);
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x70;
        ctx->gpr[3] = o;
        ctx->gpr[4] = 0x01AE0000;
        ctx->gpr[5] = 0;
        ctx->gpr[6] = 0x0165BD04u;
        ctx->gpr[7] = w;
        D3_CALL(M, ctx, 002684C4);
        ctx->gpr[1] = sp;
        M::w8(0x01AD8810, 1);
    }
    ctx->gpr[3] = M::r32(o + 0x14);
}
template void d3_StaticObjectValue2<MemDirect>(ppu_context*);
template void d3_StaticObjectValue2<MemOverlay>(ppu_context*);
