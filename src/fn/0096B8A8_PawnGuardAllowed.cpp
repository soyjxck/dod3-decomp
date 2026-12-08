// D3FN 0096B8A8 PawnGuardAllowed ret=r3 state=wip
// ASqex03GamePawn slot 0x9B4: 1 when (flag 0x1000000 of 0x460 -> 0x4B4 -> 0x40 set, no 0xA70, and the class data's
// (0x5EC) 0x140 top bit or 0x13C bit 0 set) or (0x5EC -> 0x140 bit 0x40000000 and 0x844 bit 0x1000 set), else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnGuardAllowed(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    if ((M::r32(M::r32(M::r32(p + 0x460) + 0x4B4) + 0x40) >> 24 & 1) && !M::r32(p + 0xA70)) {
        const uint32_t k = M::r32(p + 0x5EC);
        if ((M::r32(k + 0x140) >> 31) || (M::r32(k + 0x13C) & 1)) {
            ctx->gpr[3] = 1;
            return;
        }
    }
    ctx->gpr[3] = (M::r32(M::r32(p + 0x5EC) + 0x140) >> 30 & 1) && (M::r32(p + 0x844) >> 12 & 1) ? 1 : 0;
}
template void d3_PawnGuardAllowed<MemDirect>(ppu_context*);
template void d3_PawnGuardAllowed<MemOverlay>(ppu_context*);
