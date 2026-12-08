// D3FN 0093F8D4 InputHeld ret=r3 state=wip
// (input, button byte) (8 callers): 1 when the button (0..23) has its state byte at 0x260 + button equal to 1, else 0.
#include "cpu/decomp.h"

template <class M> void d3_InputHeld(ppu_context* ctx)
{
    const uint32_t b = (uint32_t)ctx->gpr[4] & 0xFF;
    ctx->gpr[3] = b <= 23 && M::r8((uint32_t)ctx->gpr[3] + 0x260 + b) == 1 ? 1 : 0;
}
template void d3_InputHeld<MemDirect>(ppu_context*);
template void d3_InputHeld<MemOverlay>(ppu_context*);
