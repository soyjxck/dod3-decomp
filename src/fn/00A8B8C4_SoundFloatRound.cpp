// D3FN 00A8B8C4 SoundFloatRound ret=r3 state=wip
// (float as two halfwords, bits) (4 callers) of the sound library: rounds a 32-bit float kept as two big-endian
// halfwords toward zero to `bits` mantissa bits, in place. Returns 1 for infinity, 2 for NaN, 0 for zero or nothing
// lost, -1 when bits were lost (all of them past 23: the value becomes its sign). The masks come from the table the
// TOC points at (-0x7F5C): halfword masks by (shift & 15), halfword indices from +0x20 by (shift >> 4).
#include "cpu/decomp.h"

template <class M> void d3_SoundFloatRound(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t hi = M::r16(s), e = hi >> 7 & 0xFF;
    int64_t r;
    if (e == 255) r = (hi & 0x7F) || M::r16(s + 2) ? 2 : 1;
    else if (!(hi & 0x7FFF) && !M::r16(s + 2)) r = 0;
    else {
        const uint32_t raw = 150u - e - (uint32_t)ctx->gpr[4];
        const int32_t shift = (int16_t)raw;
        if (shift <= 0) r = 0;
        else if (shift > 23) {
            M::w16(s + 2, 0);
            M::w16(s, (uint16_t)(hi & 0x8000));
            r = -1;
        } else {
            const uint32_t q = (uint32_t)(shift >> 4), table = M::r32((uint32_t)ctx->gpr[2] - 0x7F5C);
            const uint32_t mask = M::r16(table + ((raw << 1) & 0x1E));
            const uint32_t p = s + (M::r32(table + 0x20 + q * 4) << 1);
            const uint32_t v = M::r16(p), lost = mask & v;
            M::w16(p, (uint16_t)(lost ^ v));
            uint32_t acc = lost;
            if (q) {
                acc |= M::r16(s + 2);
                M::w16(s + 2, 0);
            }
            r = acc & 0xFFFF ? -1 : 0;
        }
    }
    ctx->gpr[3] = (uint64_t)r;
}
template void d3_SoundFloatRound<MemDirect>(ppu_context*);
template void d3_SoundFloatRound<MemOverlay>(ppu_context*);
