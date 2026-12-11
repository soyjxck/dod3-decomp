// D3FN 00183530 ForwardToOwnerSlot0 ret=r3 depth=2
// (object): its owner's (0x58) virtual slot 0 called on the owner (the caller's TOC, r4 = the code, as in the
// original); its result is the result: r3 is what the slot left there, untouched after the call.
#include "cpu/decomp.h"

template <class M> void d3_ForwardToOwnerSlot0(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 0x58);
    const uint32_t code = M::r32(M::r32(M::r32(o)));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = o;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_ForwardToOwnerSlot0<MemDirect>(ppu_context*);
template void d3_ForwardToOwnerSlot0<MemOverlay>(ppu_context*);
