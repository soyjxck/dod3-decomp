// D3FN 001B88B8 ChannelPointTest ret=r3 depth=2 state=wip
// (a, component, point) (1 caller): 0 unless the component's top bit of 0x10C is set and its channels (0x114, with
// 0x10000000 cleared, and 0x08000000 moved up to 0x10000000 when set) share a bit below the top with a's mask (0x2C);
// then the component's virtual 0x160 is asked with { the point, a's four words at 0x10 } built in the frame at 0x70,
// and gives 1 or 0.
#include "cpu/decomp.h"

template <class M> void d3_ChannelPointTest(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], b = (uint32_t)ctx->gpr[4], pt = (uint32_t)ctx->gpr[5];
    ctx->gpr[3] = 0;
    if (!(M::r32(b + 0x10C) >> 31)) return;
    uint32_t ch = M::r32(b + 0x114) & ~0x10000000u;
    if (ch >> 27 & 1) ch = (ch & ~0x08000000u) | 0x10000000u;
    if (!(ch & M::r32(a + 0x2C) & 0x7FFFFFFFu)) return;
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0x90);
    for (uint32_t k = 0; k < 12; k += 4) M::w32(sp + 0x70 + k, M::r32(pt + k));
    for (uint32_t k = 0; k < 16; k += 4) M::w32(sp + 0x7C + k, M::r32(a + 0x10 + k));
    const uint32_t code = M::r32(M::r32(M::r32(b) + 0x160));
    ctx->gpr[1] = sp;
    ctx->gpr[3] = b;
    ctx->gpr[4] = (uint64_t)sp + 0x70;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = entry;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] ? 1 : 0;
}
template void d3_ChannelPointTest<MemDirect>(ppu_context*);
template void d3_ChannelPointTest<MemOverlay>(ppu_context*);
