// D3FN 013574D8 SparseArrayEmpty96 ret=none unused=r3 depth=2
// TSparseArray::Empty (array, expected elements) (6 callers) for 96-byte elements: d3/tset.h's sparse_empty.
// D3ALSO 0001028C 00EA3AD8
#include "d3/tset.h"

template <class M> void d3_SparseArrayEmpty96(ppu_context* ctx)
{
    tset::sparse_empty<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], 96, 0xB0);
}
template void d3_SparseArrayEmpty96<MemDirect>(ppu_context*);
template void d3_SparseArrayEmpty96<MemOverlay>(ppu_context*);
