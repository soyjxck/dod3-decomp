// D3FN 00950D14 PawnStanceEntry ret=r3 state=wip
// (pawn, own) (13 callers): the address of a 136-byte entry in the class data's (0x460) table 0x3EC -> 0x5C: with own
// set, index the byte at 0x2B40 -> 0xD0; else 0 without a target (0x13C4) or a 0x414; with flag 0x8000 of 0x844 the
// byte at 0x4A1; else the target's form entry (its 0x460 -> 0x398 -> 0xC8, 196 bytes by its 0x455) word 0xB8 when the
// 0x414's form (byte 0x5E0) is 2 or 3, else its word 0xB4.
#include "cpu/decomp.h"

template <class M> void d3_PawnStanceEntry(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint32_t c = M::r32(p + 0x460);
    const auto at = [&](uint32_t idx) { return M::r32(M::r32(c + 0x3EC) + 0x5C) + idx * 136u; };
    if ((uint32_t)ctx->gpr[4]) {
        ctx->gpr[3] = at(M::r8(M::r32(c + 0x2B40) + 0xD0));
        return;
    }
    const uint32_t t = M::r32(p + 0x13C4);
    const uint32_t x = t ? M::r32(c + 0x414) : 0;
    if (!t || !x) {
        ctx->gpr[3] = 0;
        return;
    }
    if (M::r32(p + 0x844) >> 15 & 1) {
        ctx->gpr[3] = at(M::r8(c + 0x4A1));
        return;
    }
    const uint32_t b = M::r8(x + 0x5E0);
    const uint32_t form = M::r32(M::r32(M::r32(t + 0x460) + 0x398) + 0xC8) + (uint32_t)M::r8(t + 0x455) * 196u;
    ctx->gpr[3] = at(M::r32(form + (b == 2 || b == 3 ? 0xB8 : 0xB4)));
}
template void d3_PawnStanceEntry<MemDirect>(ppu_context*);
template void d3_PawnStanceEntry<MemOverlay>(ppu_context*);
