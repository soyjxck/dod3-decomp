// D3FN 0135E6A0 StaticObjectWord2C28 ret=r3 depth=2 state=wip
// (1 caller): the word at 0x14 of the static object at 01AE2C28 (vtable 016CD2C0), made on first use
// (d3/static_object.h).
// D3ALSO 002684C4
#include "d3/static_object.h"

template <class M> void d3_StaticObjectWord2C28(ppu_context* ctx)
{
    static_object::make<M>(ctx, 0x01AE2C28u, 0x016CD2C0u, 0x01AE0000u, 0u, 0x70);
    ctx->gpr[3] = M::r32(0x01AE2C28u + 0x14);
}
template void d3_StaticObjectWord2C28<MemDirect>(ppu_context*);
template void d3_StaticObjectWord2C28<MemOverlay>(ppu_context*);
