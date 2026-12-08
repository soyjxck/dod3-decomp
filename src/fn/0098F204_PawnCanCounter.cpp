// D3FN 0098F204 PawnCanCounter ret=r3 state=wip
// ASqex03GamePawn slot 0xC68: 0 unless it has a target (0x2CC0) with a word at 0x218, an action (0x5EC), class data
// (0x460) with 0x414 set, and the class's current mission (0x438: index 0x40 into 0x148 -> 0x218, 256-byte entries)
// has its byte at 0xF5 clear; then 1 when bit 20 of the action's 0x14C or bit 24 of the target's 0x88 is set.
#include "cpu/decomp.h"

template <class M> void d3_PawnCanCounter(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = 0;
    const uint32_t x = M::r32(p + 0x2CC0);
    if (!x) return;
    const uint32_t a = M::r32(p + 0x5EC);
    if (!a || !M::r32(x + 0x218)) return;
    const uint32_t c = M::r32(p + 0x460);
    if (!c || !M::r32(c + 0x414)) return;
    const uint32_t m = M::r32(c + 0x438);
    if (M::r8(M::r32(M::r32(m + 0x148) + 0x218) + (M::r32(m + 0x40) << 8) + 0xF5)) return;
    ctx->gpr[3] = (M::r32(a + 0x14C) >> 20 & 1) || (M::r32(x + 0x88) >> 24 & 1) ? 1 : 0;
}
template void d3_PawnCanCounter<MemDirect>(ppu_context*);
template void d3_PawnCanCounter<MemOverlay>(ppu_context*);
