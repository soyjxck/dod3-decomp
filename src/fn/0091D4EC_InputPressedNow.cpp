// D3FN 0091D4EC InputPressedNow ret=r3 state=wip
// (input, button): 1 when the button (its low byte, 0..23) is down now (byte 0x260 + button is 1) and was not before
// (byte 0x278 + button is 0); 0 otherwise, and for any other button number. (USqex03GameInput::execIsToggle and six
// more callers.)
#include "cpu/decomp.h"

template <class M> void d3_InputPressedNow(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], b = (uint32_t)ctx->gpr[4] & 0xFF;
    ctx->gpr[3] = b <= 23 && M::r8(self + 0x260 + b) == 1 && M::r8(self + 0x278 + b) == 0 ? 1 : 0;
}
template void d3_InputPressedNow<MemDirect>(ppu_context*);
template void d3_InputPressedNow<MemOverlay>(ppu_context*);
