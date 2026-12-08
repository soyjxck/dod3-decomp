// D3FN 001924D4 SetComponentMatrix ret=none state=wip
// UArrowComponent slot 0x128 (53 classes) (component, matrix): the 64-byte matrix copied to 0x160, as four aligned
// quadwords (lvx / stvx).
#include "cpu/decomp.h"

template <class M> void d3_SetComponentMatrix(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3], m = (uint32_t)ctx->gpr[4];
    for (uint32_t q = 0; q < 64; q += 16) {
        const uint32_t from = (m + q) & ~15u, to = (c + 0x160 + q) & ~15u;
        for (uint32_t k = 0; k < 16; k += 4) M::w32(to + k, M::r32(from + k));
    }
}
template void d3_SetComponentMatrix<MemDirect>(ppu_context*);
template void d3_SetComponentMatrix<MemOverlay>(ppu_context*);
