// D3FN 01210190 StaticObjectValue ret=r3 depth=2 state=wip
// (2 callers): a function-static object at 01AD8818, built on first use (its flag at 01AD8830): words 8, 0xC and 0x14
// zero, the top bit of 0x10 cleared, vtable 0165BD34, then its constructor's tail (002684C4); returns its word at 0x14.
// D3ALSO 002684C4
#include "cpu/decomp.h"

template <class M> void d3_StaticObjectValue(ppu_context* ctx)
{
    const uint32_t o = 0x01AD8818;
    if (!M::r8(0x01AD8830)) {
        const uint32_t w = M::r32(o + 0x10) & 0x7FFFFFFFu;
        M::w32(o + 8, 0);
        M::w32(o + 0xC, 0);
        M::w32(o + 0x14, 0);
        M::w32(o + 0x10, w);
        M::w32(o, 0x0165BD34u);
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x70;
        ctx->gpr[3] = o;
        ctx->gpr[4] = 0x01AE0000;
        ctx->gpr[5] = 0;
        ctx->gpr[6] = 0x0165BD34;
        ctx->gpr[7] = w;
        D3_CALL(M, ctx, 002684C4);
        ctx->gpr[1] = sp;
        M::w8(0x01AD8830, 1);
    }
    ctx->gpr[3] = M::r32(o + 0x14);
}
template void d3_StaticObjectValue<MemDirect>(ppu_context*);
template void d3_StaticObjectValue<MemOverlay>(ppu_context*);
