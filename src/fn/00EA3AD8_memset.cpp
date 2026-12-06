// D3FN 00EA3AD8 memset ret=r3 depth=1
// The C library's memset. r3 is left as it came.
#include "cpu/decomp.h"

template <class M> void d3_memset(ppu_context* ctx)
{
    M::fill((uint32_t)ctx->gpr[3], (uint8_t)ctx->gpr[4], (uint32_t)ctx->gpr[5]);
}
template void d3_memset<MemDirect>(ppu_context*);
template void d3_memset<MemOverlay>(ppu_context*);
