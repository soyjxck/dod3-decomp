// D3FN 00F0FE04 SparseArrayEmpty ret=none depth=2 state=wip
// TSparseArray::Empty (array, expected elements) (24 callers, UFont among them) for 12-byte elements: d3/tset.h's
// sparse_empty.
// D3ALSO 0001028C 00EA3AD8
#include "d3/tset.h"

template <class M> void d3_SparseArrayEmpty(ppu_context* ctx)
{
    tset::sparse_empty<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], 12, 0xB0);
}
template void d3_SparseArrayEmpty<MemDirect>(ppu_context*);
template void d3_SparseArrayEmpty<MemOverlay>(ppu_context*);
