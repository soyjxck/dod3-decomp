// D3FN 012A5B54 ForSetBitsCall5 ret=r3 depth=2 state=wip
// (a, b, mask) (2 callers): d3/for_set_bits.h with 96-byte groups and 192-byte entries, calling 012A53F0.
// D3ALSO 012A53F0
#include "d3/for_set_bits.h"

template <class M> void d3_ForSetBitsCall5(ppu_context* ctx)
{
    ctx->gpr[3] = for_set_bits::run<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], 96, 192, 0xD0,
                                       [](ppu_context* c) { D3_CALL(M, c, 012A53F0); });
}
template void d3_ForSetBitsCall5<MemDirect>(ppu_context*);
template void d3_ForSetBitsCall5<MemOverlay>(ppu_context*);
