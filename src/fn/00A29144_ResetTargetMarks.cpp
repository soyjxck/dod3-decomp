// D3FN 00A29144 ResetTargetMarks ret=none state=wip
// (slot 0x500 of vtable 01753540): the four floats at 0x520 set to -1, the words at 0x530 and 0x534 to 0, and the
// flags 0x1000 and 0x400 of the word at 0x538 cleared.
#include "cpu/decomp.h"

template <class M> void d3_ResetTargetMarks(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t w = M::r32(s + 0x538) & ~0x1400u;
    for (uint32_t k = 0; k < 16; k += 4) M::w32(s + 0x520 + k, 0xBF800000u);
    M::w32(s + 0x530, 0);
    M::w32(s + 0x534, 0);
    M::w32(s + 0x538, w);
}
template void d3_ResetTargetMarks<MemDirect>(ppu_context*);
template void d3_ResetTargetMarks<MemOverlay>(ppu_context*);
