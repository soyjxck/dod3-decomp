// D3FN 009E7938 ForwardSlot12C ret=r3 depth=2 state=wip
// (slot 0x158 of vtable 0173E270) (object, byte): the byte passed on to slot 0x12C of the object at 0xDC.
#include "cpu/decomp.h"

template <class M> void d3_ForwardSlot12C(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0xDC);
    const uint32_t code = M::r32(M::r32(M::r32(o) + 0x12C));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = o;
    ctx->gpr[4] &= 0xFF;
    ctx->gpr[5] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_ForwardSlot12C<MemDirect>(ppu_context*);
template void d3_ForwardSlot12C<MemOverlay>(ppu_context*);
