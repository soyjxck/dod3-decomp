// D3FN 012A0BE4 ForSetBitsCall3 ret=r3 depth=2 state=wip
// (a, b, mask) (3 callers): d3/for_set_bits.h with 100-byte groups and 24-byte entries, calling 012A0480.
// D3ALSO 012A0480
#include "d3/for_set_bits.h"

template <class M> void d3_ForSetBitsCall3(ppu_context* ctx)
{
    ctx->gpr[3] = for_set_bits::run<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], 100, 24, 0xD0,
                                       [](ppu_context* c) { D3_CALL(M, c, 012A0480); });
}
template void d3_ForSetBitsCall3<MemDirect>(ppu_context*);
template void d3_ForSetBitsCall3<MemOverlay>(ppu_context*);
