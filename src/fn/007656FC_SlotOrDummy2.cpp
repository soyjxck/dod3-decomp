// D3FN 007656FC SlotOrDummy2 ret=r3 state=wip
// (object, index) (4 callers): as 007656AC with the slots from 304 and the dummy at 01A25EF8 (flag 01A25EF0).
#include "cpu/decomp.h"

template <class M> void d3_SlotOrDummy2(ppu_context* ctx)
{
    const int32_t i = (int32_t)ctx->gpr[4];
    if (i >= 0 && i < 55) {
        ctx->gpr[3] = (uint32_t)((uint32_t)ctx->gpr[3] + ((uint32_t)i << 4) + 304);
        return;
    }
    if (!M::r8(0x01A25EF0)) {
        M::w32(0x01A25EF8, 0);
        M::w8(0x01A25EF0, 1);
    }
    ctx->gpr[3] = 0x01A25EF8;
}
template void d3_SlotOrDummy2<MemDirect>(ppu_context*);
template void d3_SlotOrDummy2<MemOverlay>(ppu_context*);
