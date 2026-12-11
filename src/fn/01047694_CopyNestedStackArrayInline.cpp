// D3FN 01047694 CopyNestedStackArrayInline ret=none unused=r3,f1 depth=2
// As 01047ADC (dst, src) (1 caller), the source's outer array with an inline allocator: data at 0x48 or inline at the
// source itself, count at 0x4C (d3/nested_stack_array.h).
// D3ALSO 0013D9C0
#include "d3/nested_stack_array.h"

template <class M> void d3_CopyNestedStackArrayInline(ppu_context* ctx)
{
    nested_stack_array::copy<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], 0x48, 0x4C, true, 0xC0);
}
template void d3_CopyNestedStackArrayInline<MemDirect>(ppu_context*);
template void d3_CopyNestedStackArrayInline<MemOverlay>(ppu_context*);
