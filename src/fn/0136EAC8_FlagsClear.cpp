// D3FN 0136EAC8 FlagsClear ret=r3 state=wip
// (slot 0xC of vtable 016D1780) (this): 1 when the 64-bit flags at this - 0x34 share no bit with the mask at
// 0108B340, else 0.
#include "cpu/decomp.h"

template <class M> void d3_FlagsClear(ppu_context* ctx)
{
    ctx->gpr[3] = (M::r64((uint32_t)ctx->gpr[3] - 0x34) & M::r64(0x0108B340)) == 0 ? 1 : 0;
}
template void d3_FlagsClear<MemDirect>(ppu_context*);
template void d3_FlagsClear<MemOverlay>(ppu_context*);
