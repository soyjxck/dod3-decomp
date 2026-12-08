// D3FN 0135E448 StaticObjectWord2 ret=r3 depth=2 state=wip
// (1 caller): the word at 0x14 of the static object at 01AEA070 (vtable 016E4380), made on first use
// (d3/static_object.h).
// D3ALSO 002684C4
#include "d3/static_object.h"

template <class M> void d3_StaticObjectWord2(ppu_context* ctx)
{
    static_object::make<M>(ctx, 0x01AEA070u, 0x016E4380u, 0x01AF0000u, 0x00000000u, 0x70);
    ctx->gpr[3] = M::r32(0x01AEA070u + 0x14);
}
template void d3_StaticObjectWord2<MemDirect>(ppu_context*);
template void d3_StaticObjectWord2<MemOverlay>(ppu_context*);
