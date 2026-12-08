// D3FN 00010CF8 MemCrc ret=r3 state=wip
// appMemCrc (data, length, crc): the engine's CRC-32 of `length` bytes (the most significant bit first, its table of
// 256 words at 019C7CE0), started from ~crc and returned inverted. A length of 0 or below gives ~~crc.
#include "cpu/decomp.h"

namespace {
enum : uint32_t { kTable = 0x019C7CE0 };
}

template <class M> void d3_MemCrc(ppu_context* ctx)
{
    const uint32_t data = (uint32_t)ctx->gpr[3];
    const int32_t n = (int32_t)ctx->gpr[4];
    uint32_t c = ~(uint32_t)ctx->gpr[5];
    for (int32_t i = 0; i < n; i++) c = c << 8 ^ M::r32(kTable + ((c >> 24 ^ M::r8(data + (uint32_t)i)) << 2));
    ctx->gpr[3] = ~c;
}
template void d3_MemCrc<MemDirect>(ppu_context*);
template void d3_MemCrc<MemOverlay>(ppu_context*);
