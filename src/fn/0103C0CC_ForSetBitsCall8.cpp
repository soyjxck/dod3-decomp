// D3FN 0103C0CC ForSetBitsCall8 ret=r3 depth=2 state=wip
// (a, b, mask) (1 caller): d3/for_set_bits.h with 100-byte groups and 12-byte entries, calling 0103ADD0.
// D3ALSO 0103ADD0
#include "d3/for_set_bits.h"

template <class M> void d3_ForSetBitsCall8(ppu_context* ctx)
{
    ctx->gpr[3] = for_set_bits::run<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], 100, 12, 0xD0,
                                       [](ppu_context* c) { D3_CALL(M, c, 0103ADD0); });
}
template void d3_ForSetBitsCall8<MemDirect>(ppu_context*);
template void d3_ForSetBitsCall8<MemOverlay>(ppu_context*);
