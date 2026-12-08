// D3FN 0016AD80 KindNeedsPass ret=r3 state=wip
// (kind byte) (2 callers): 1 when the words at 01A13130 and 01A12AC4 are both set; or the kind is 0 and 01A1312C is
// set; or the kind is 3, 4 or 5. Else 0.
#include "cpu/decomp.h"

template <class M> void d3_KindNeedsPass(ppu_context* ctx)
{
    const uint32_t k = (uint32_t)ctx->gpr[3] & 0xFF;
    ctx->gpr[3] = (M::r32(0x01A13130) && M::r32(0x01A12AC4)) || (k == 0 && M::r32(0x01A1312C)) || k == 3 || k == 4 || k == 5
        ? 1 : 0;
}
template void d3_KindNeedsPass<MemDirect>(ppu_context*);
template void d3_KindNeedsPass<MemOverlay>(ppu_context*);
