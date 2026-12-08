// D3FN 0103E734 ForSetBitsCall4 ret=r3 depth=2 state=wip
// (a, b, mask) (1 caller): d3/for_set_bits.h with 100-byte groups and 36-byte entries, calling 0103D500.
// D3ALSO 0103D500
#include "d3/for_set_bits.h"

template <class M> void d3_ForSetBitsCall4(ppu_context* ctx)
{
    ctx->gpr[3] = for_set_bits::run<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], 100, 36, 0xD0,
                                       [](ppu_context* c) { D3_CALL(M, c, 0103D500); });
}
template void d3_ForSetBitsCall4<MemDirect>(ppu_context*);
template void d3_ForSetBitsCall4<MemOverlay>(ppu_context*);
