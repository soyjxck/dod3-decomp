// D3FN 00EC4B74 StringSetFindId ret=none depth=2 state=wip
// (out id, set, string) (3 callers): TSet::FindId for an FString key (d3/string_set.h), 92-byte elements with the
// next index at 0x54. *out = the element's index, or -1.
// D3ALSO 008AEDF0
#include "d3/string_set.h"

template <class M> void d3_StringSetFindId(ppu_context* ctx)
{
    fstrset::find_id<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], 92, 0x54, 0xA0);
}
template void d3_StringSetFindId<MemDirect>(ppu_context*);
template void d3_StringSetFindId<MemOverlay>(ppu_context*);
