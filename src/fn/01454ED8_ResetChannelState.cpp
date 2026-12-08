// D3FN 01454ED8 ResetChannelState ret=none state=wip
// (state) (1 caller): the top two bits of the word at 0 and of 0x2C cleared, the top bit of 0x4C cleared, and the
// words 4..0x1C, 0x30..0x38 and 0x48 zero.
#include "cpu/decomp.h"

template <class M> void d3_ResetChannelState(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t w0 = M::r32(s) & 0x3FFFFFFFu, w2c = M::r32(s + 0x2C) & 0x3FFFFFFFu, w4c = M::r32(s + 0x4C) & 0x7FFFFFFFu;
    M::w32(s + 0x1C, 0);
    M::w32(s + 0x48, 0);
    M::w32(s + 0x2C, w2c);
    M::w32(s, w0);
    M::w32(s + 0x4C, w4c);
    for (uint32_t k = 4; k <= 0x18; k += 4) M::w32(s + k, 0);
    for (uint32_t k = 0x30; k <= 0x38; k += 4) M::w32(s + k, 0);
}
template void d3_ResetChannelState<MemDirect>(ppu_context*);
template void d3_ResetChannelState<MemOverlay>(ppu_context*);
