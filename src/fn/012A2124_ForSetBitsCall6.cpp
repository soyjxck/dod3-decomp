// D3FN 012A2124 ForSetBitsCall6 ret=r3 depth=2 state=wip
// (a, b, mask) (3 callers): d3/for_set_bits.h with 100-byte groups and 144-byte entries, calling 012A1F08.
// D3ALSO 012A1F08
#include "d3/for_set_bits.h"

template <class M> void d3_ForSetBitsCall6(ppu_context* ctx)
{
    ctx->gpr[3] = for_set_bits::run<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], 100, 144, 0xD0,
                                       [](ppu_context* c) { D3_CALL(M, c, 012A1F08); });
}
template void d3_ForSetBitsCall6<MemDirect>(ppu_context*);
template void d3_ForSetBitsCall6<MemOverlay>(ppu_context*);
