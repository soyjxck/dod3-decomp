// D3FN 00D37ECC SubtractCounts ret=none state=wip
// (record) (1 caller): the record's three counts (8, 0, 4) taken off its owner's (0xC) totals at 4144, 4128 and 4160,
// the owner read again before each.
#include "cpu/decomp.h"

template <class M> void d3_SubtractCounts(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    uint32_t o = M::r32(s + 0xC);
    M::w32(o + 4144, M::r32(o + 4144) - M::r32(s + 8));
    o = M::r32(s + 0xC);
    M::w32(o + 4128, M::r32(o + 4128) - M::r32(s));
    o = M::r32(s + 0xC);
    M::w32(o + 4160, M::r32(o + 4160) - M::r32(s + 4));
}
template void d3_SubtractCounts<MemDirect>(ppu_context*);
template void d3_SubtractCounts<MemOverlay>(ppu_context*);
