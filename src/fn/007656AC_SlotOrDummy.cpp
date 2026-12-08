// D3FN 007656AC SlotOrDummy ret=r3 state=wip
// (object, index) (9 callers): the address of the object's 16-byte slot `index` (from 296) for 0..54; any other index
// gets the dummy slot at 01A25F08 (its first word cleared and its flag at 01A25F00 set on first use).
#include "cpu/decomp.h"

template <class M> void d3_SlotOrDummy(ppu_context* ctx)
{
    const int32_t i = (int32_t)ctx->gpr[4];
    if (i >= 0 && i < 55) {
        ctx->gpr[3] = (uint32_t)((uint32_t)ctx->gpr[3] + ((uint32_t)i << 4) + 296);
        return;
    }
    if (!M::r8(0x01A25F00)) {
        M::w32(0x01A25F08, 0);
        M::w8(0x01A25F00, 1);
    }
    ctx->gpr[3] = 0x01A25F08;
}
template void d3_SlotOrDummy<MemDirect>(ppu_context*);
template void d3_SlotOrDummy<MemOverlay>(ppu_context*);
