// D3FN 00EC1FE0 StringSetFindId80 ret=none depth=2 state=wip
// (out id, set, string) (15 callers): TSet::FindId for an FString key (d3/string_set.h), 80-byte elements with the
// next index at 0x48. *out = the element's index, or -1.
// D3ALSO 008AEDF0
#include "d3/string_set.h"

template <class M> void d3_StringSetFindId80(ppu_context* ctx)
{
    fstrset::find_id<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], 80, 0x48, 0xA0);
}
template void d3_StringSetFindId80<MemDirect>(ppu_context*);
template void d3_StringSetFindId80<MemOverlay>(ppu_context*);
