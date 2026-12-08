// D3FN 012A3D78 ForSetBitsCall ret=r3 depth=2 state=wip
// (a, b, mask) (3 callers): d3/for_set_bits.h with 96-byte groups and 96-byte entries, calling 012A3B5C.
// D3ALSO 012A3B5C
#include "d3/for_set_bits.h"

template <class M> void d3_ForSetBitsCall(ppu_context* ctx)
{
    ctx->gpr[3] = for_set_bits::run<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], 96, 96, 0xD0,
                                       [](ppu_context* c) { D3_CALL(M, c, 012A3B5C); });
}
template void d3_ForSetBitsCall<MemDirect>(ppu_context*);
template void d3_ForSetBitsCall<MemOverlay>(ppu_context*);
