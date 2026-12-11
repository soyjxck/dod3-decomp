// D3FN 003708EC ForEachChildSlot138 ret=none unused=r3 depth=2
// (object, arg) (1 caller): each of its children (0x100, count 0x104, both read each time) that is set gets its
// virtual 0x138 called with (child, arg).
#include "cpu/decomp.h"

template <class M> void d3_ForEachChildSlot138(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], arg = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    for (int32_t i = 0; i < (int32_t)M::r32(s + 0x104); i++) {
        const uint32_t o = M::r32(M::r32(s + 0x100) + (uint32_t)i * 4u);
        if (!o) continue;
        const uint32_t code = M::r32(M::r32(M::r32(o) + 0x138));
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = o;
        ctx->gpr[4] = arg;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
    }
}
template void d3_ForEachChildSlot138<MemDirect>(ppu_context*);
template void d3_ForEachChildSlot138<MemOverlay>(ppu_context*);
