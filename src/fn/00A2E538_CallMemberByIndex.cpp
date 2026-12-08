// D3FN 00A2E538 CallMemberByIndex ret=r3 depth=2 state=wip
// (object, index): the member function pointer at 016124B4 + index * 8 ({ function, this adjust }; an odd function
// value is a virtual slot + 1) called on the adjusted object; its r3 passed back.
#include "cpu/decomp.h"

template <class M> void d3_CallMemberByIndex(ppu_context* ctx)
{
    const uint32_t i = (uint32_t)ctx->gpr[4] * 8u;
    const uint32_t obj = (uint32_t)ctx->gpr[3] + M::r32(0x016124B8 + i);
    uint32_t fn = M::r32(0x016124B4 + i);
    if (fn & 1) fn = M::r32(M::r32(obj) + fn - 1);
    const uint32_t code = M::r32(fn);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = obj;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_CallMemberByIndex<MemDirect>(ppu_context*);
template void d3_CallMemberByIndex<MemOverlay>(ppu_context*);
