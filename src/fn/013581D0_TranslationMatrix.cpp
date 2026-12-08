// D3FN 013581D0 TranslationMatrix ret=none state=wip
// FTranslationMatrix (out, vector) (2 callers): the identity with the vector in the fourth row.
#include "cpu/decomp.h"

template <class M> void d3_TranslationMatrix(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    const uint32_t x = M::r32(v), y = M::r32(v + 4), z = M::r32(v + 8);
    for (uint32_t k = 0; k < 0x30; k += 4) M::w32(o + k, k % 20 == 0 ? 0x3F800000u : 0);
    M::w32(o + 0x30, x);
    M::w32(o + 0x34, y);
    M::w32(o + 0x38, z);
    M::w32(o + 0x3C, 0x3F800000u);
}
template void d3_TranslationMatrix<MemDirect>(ppu_context*);
template void d3_TranslationMatrix<MemOverlay>(ppu_context*);
