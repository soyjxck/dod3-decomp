// D3FN 0093F1EC PawnResetMoveState ret=none state=wip
// ASqex03GamePawn slot 0x69C: the four words at 0x4A4 kept at 0x494; then the move state cleared: the words 0x464..0x47C,
// 0x488..0x490, 0x4A4..0x4C4 and 0x518 zero, the 72 bytes 0x4D0..0x517 zero, the top four bits of 0x480 and of 0x4C8
// cleared, and 0x4CC set to -1.
#include "cpu/decomp.h"

template <class M> void d3_PawnResetMoveState(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    for (uint32_t k = 0; k < 16; k += 4) M::w32(p + 0x494 + k, M::r32(p + 0x4A4 + k));
    const uint32_t w480 = M::r32(p + 0x480) & 0x0FFFFFFFu;
    for (uint32_t k = 0x464; k <= 0x47C; k += 4) M::w32(p + k, 0);
    M::w32(p + 0x518, 0);
    M::w32(p + 0x480, w480);
    for (uint32_t k = 0x488; k <= 0x490; k += 4) M::w32(p + k, 0);
    for (uint32_t k = 0x4A4; k <= 0x4C0; k += 4) M::w32(p + k, 0);
    M::fill(p + 0x4D0, 0, 0x48);
    M::w32(p + 0x4C4, 0);
    M::w32(p + 0x4C8, M::r32(p + 0x4C8) & 0x0FFFFFFFu);
    M::w32(p + 0x4CC, 0xBF800000u);
}
template void d3_PawnResetMoveState<MemDirect>(ppu_context*);
template void d3_PawnResetMoveState<MemOverlay>(ppu_context*);
