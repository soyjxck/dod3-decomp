// D3FN 0135E718 StaticObjectWord8 ret=r3 depth=2 state=wip
// (1 caller): the word at 0x14 of the static object at 01AE2E48 (vtable 016CF1D4; one of 005F6128's), made on first
// use (d3/static_object.h).
// D3ALSO 002684C4
#include "d3/static_object.h"

template <class M> void d3_StaticObjectWord8(ppu_context* ctx)
{
    static_object::make<M>(ctx, 0x01AE2E48u, 0x016CF1D4u, 0x01AE0000u, 0u, 0x70);
    ctx->gpr[3] = M::r32(0x01AE2E48u + 0x14);
}
template void d3_StaticObjectWord8<MemDirect>(ppu_context*);
template void d3_StaticObjectWord8<MemOverlay>(ppu_context*);
