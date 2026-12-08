// D3FN 0135E358 StaticObjectWord ret=r3 depth=2 state=wip
// (1 caller): the word at 0x14 of the static object at 01AEA030 (vtable 016E4320), made on first use
// (d3/static_object.h).
// D3ALSO 002684C4
#include "d3/static_object.h"

template <class M> void d3_StaticObjectWord(ppu_context* ctx)
{
    static_object::make<M>(ctx, 0x01AEA030u, 0x016E4320u, 0x01AF0000u, 0x00000000u, 0x70);
    ctx->gpr[3] = M::r32(0x01AEA030u + 0x14);
}
template void d3_StaticObjectWord<MemDirect>(ppu_context*);
template void d3_StaticObjectWord<MemOverlay>(ppu_context*);
