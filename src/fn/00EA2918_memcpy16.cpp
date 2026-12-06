// D3FN 00EA2918 memcpy16 ret=none unused=r3,v2 depth=1
// Copies whole 16-byte lots (to, from, bytes), the addresses cut to 16 bytes. The guest copies up to seven, then lots of
// 128. Its one caller copies the pixel shader constants of a draw.
#include "cpu/decomp.h"

template <class M> void d3_memcpy16(ppu_context* ctx)
{
    uint32_t to = (uint32_t)ctx->gpr[3] & ~15u, from = (uint32_t)ctx->gpr[4] & ~15u;
    uint64_t lots = ctx->gpr[5] >> 4;
    for (; lots & 7; lots--, to += 16, from += 16) M::move(to, from, 16);
    for (lots >>= 3; lots; lots--, to += 128, from += 128) M::move(to, from, 128);
}
template void d3_memcpy16<MemDirect>(ppu_context*);
template void d3_memcpy16<MemOverlay>(ppu_context*);
