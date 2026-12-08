// D3FN 0135E628 StaticObjectWord3 ret=r3 depth=2 state=wip
// (1 caller): the word at 0x14 of the static object at 01AE2FA8 (vtable 016CFA1C), made on first use
// (d3/static_object.h).
// D3ALSO 002684C4
#include "d3/static_object.h"

template <class M> void d3_StaticObjectWord3(ppu_context* ctx)
{
    static_object::make<M>(ctx, 0x01AE2FA8u, 0x016CFA1Cu, 0x01AE0000u, 0x00000000u, 0x70);
    ctx->gpr[3] = M::r32(0x01AE2FA8u + 0x14);
}
template void d3_StaticObjectWord3<MemDirect>(ppu_context*);
template void d3_StaticObjectWord3<MemOverlay>(ppu_context*);
