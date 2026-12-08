// D3FN 008B3080 SetScissorArea ret=none depth=2 state=wip
// (on, left, top, right, bottom) (17 callers): the area given, or the full one (01A2A5B4..) when off or while
// 01A1C7C0 is set, kept at 01A2A5C8.. and sent through 00E1D4D0 (cellGcmSetScissor) on the context at 01AC3E38.
// D3ALSO 00E1D4D0
#include "cpu/decomp.h"

template <class M> void d3_SetScissorArea(ppu_context* ctx)
{
    uint32_t x, y, w, h;
    if ((uint32_t)ctx->gpr[3] == 0 || M::r32(0x01A1C7C0) != 0) {
        x = M::r32(0x01A2A5B4);
        y = M::r32(0x01A2A5B8);
        w = M::r32(0x01A2A5BC);
        h = M::r32(0x01A2A5C0);
    } else {
        x = (uint32_t)ctx->gpr[4];
        y = (uint32_t)ctx->gpr[5];
        w = (uint32_t)ctx->gpr[6] - x;
        h = (uint32_t)ctx->gpr[7] - y;
    }
    M::w32(0x01A2A5C8, x);
    M::w32(0x01A2A5CC, y);
    M::w32(0x01A2A5D0, w);
    M::w32(0x01A2A5D4, h);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = M::r32(0x01AC3E38);
    ctx->gpr[4] = x & 0xFFFF;
    ctx->gpr[5] = y & 0xFFFF;
    ctx->gpr[6] = w & 0xFFFF;
    ctx->gpr[7] = h & 0xFFFF;
    D3_CALL(M, ctx, 00E1D4D0);
    ctx->gpr[1] = sp;
}
template void d3_SetScissorArea<MemDirect>(ppu_context*);
template void d3_SetScissorArea<MemOverlay>(ppu_context*);
