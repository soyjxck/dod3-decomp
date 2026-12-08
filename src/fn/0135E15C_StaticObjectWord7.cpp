// D3FN 0135E15C StaticObjectWord7 ret=r3 depth=2 state=wip
// (1 caller): the word at 0x14 of the static object at 01AD885C (vtable 0165CC0C), made on first use
// (d3/static_object.h).
// D3ALSO 002684C4
#include "d3/static_object.h"

template <class M> void d3_StaticObjectWord7(ppu_context* ctx)
{
    static_object::make<M>(ctx, 0x01AD885Cu, 0x0165CC0Cu, 0x01AE0000u, 0u, 0x70);
    ctx->gpr[3] = M::r32(0x01AD885Cu + 0x14);
}
template void d3_StaticObjectWord7<MemDirect>(ppu_context*);
template void d3_StaticObjectWord7<MemOverlay>(ppu_context*);
