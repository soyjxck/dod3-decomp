// D3FN 01047ADC CopyNestedStackArray ret=none unused=r3,f1 depth=2
// The copy constructor of a TArray of TArrays of 12-byte elements on the memory stack (dst, src) (2 callers,
// UAnimNodeBlendBase slot 0x1E8 among them): d3/nested_stack_array.h, the source's array at 0 (count 4).
// D3ALSO 0013D9C0
#include "d3/nested_stack_array.h"

template <class M> void d3_CopyNestedStackArray(ppu_context* ctx)
{
    nested_stack_array::copy<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], 0, 4, false, 0xC0);
}
template void d3_CopyNestedStackArray<MemDirect>(ppu_context*);
template void d3_CopyNestedStackArray<MemOverlay>(ppu_context*);
