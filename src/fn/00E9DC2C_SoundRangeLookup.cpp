// D3FN 00E9DC2C SoundRangeLookup ret=r3 state=wip
// (key, list): in the sound bank's range table (the TOC's word at -0x1900 points at it; list `list` is { -, first,
// -, count } at 8 bytes each from the table's start, its 6-byte entries { lo, hi, value } after the table's data
// word), the value of the first entry with lo <= key <= hi; else 0.
#include "cpu/decomp.h"

template <class M> void d3_SoundRangeLookup(ppu_context* ctx)
{
    const int32_t key = (int32_t)ctx->gpr[3];
    const uint32_t table = M::r32(M::r32((uint32_t)ctx->gpr[2] - 0x1900));
    const uint32_t e = table + ((uint32_t)ctx->gpr[4] << 3), data = M::r32(table);
    const uint32_t end = data + (M::r32(e + 0xC) << 1);
    for (uint32_t p = data + (M::r32(e + 4) << 1); p < end; p += 6)
        if (!((int32_t)M::r16(p) > key) && (int32_t)M::r16(p + 2) >= key) {
            ctx->gpr[3] = M::r16(p + 4);
            return;
        }
    ctx->gpr[3] = 0;
}
template void d3_SoundRangeLookup<MemDirect>(ppu_context*);
template void d3_SoundRangeLookup<MemOverlay>(ppu_context*);
