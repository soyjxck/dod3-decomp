// D3FN 008AF3D4 SetPixelConstants ret=none unused=r3,f1 depth=1
// Set pixel shader constants: (shader, -, byte offset, byte count, data). Into the block the next draw takes, and marked.
#include "cpu/decomp.h"

template <class M> void d3_SetPixelConstants(ppu_context* ctx)
{
    uint32_t to = 0x01A53C00 + ((uint32_t)ctx->gpr[5] & ~15u), from = (uint32_t)ctx->gpr[7];
    int32_t n = (int32_t)ctx->gpr[6];
    if (n == 16) M::move(to, from, 16);
    else {
        for (; n > 12; n -= 16, to += 16, from += 16) M::move(to, from, 16);
        for (; n > 0; n -= 4, to += 4, from += 4) M::w32(to, M::r32(from));
    }
    M::w64(0x01A2A7E0, M::r64(0x01A2A7E0) | 8);
}
template void d3_SetPixelConstants<MemDirect>(ppu_context*);
template void d3_SetPixelConstants<MemOverlay>(ppu_context*);
