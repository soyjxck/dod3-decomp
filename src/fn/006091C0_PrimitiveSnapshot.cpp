// D3FN 006091C0 PrimitiveSnapshot ret=r3,f1 depth=2
// (out, primitive component): the render thread's copy of a primitive's state: itself, its words at 0x148, 0xD0,
// 0xA0..0xA8, a fade value (vtable slot 0x14, asked again when the first answer is above the constant at 0016D1F8, else
// the constant at 0016D1FC), its four floats at 0xC0, and six flag bits of its word at 0x144 moved into the top bits of
// out's word at 0x30.
// r3 is left with that word and f1 with the float at 0xCC, as the original leaves them.
#include "cpu/decomp.h"

namespace {
inline uint32_t rotl(uint32_t x, int n) { return x << n | x >> (32 - n); }
}

template <class M> void d3_PrimitiveSnapshot(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], prim = (uint32_t)ctx->gpr[4];
    const uint64_t entry = ctx->gpr[1];
    M::w32(out, prim);
    M::w32(out + 4, M::r32(prim + 0x148));
    M::w32(out + 8, M::r32(prim + 0xD0));
    const uint32_t a = M::r32(prim + 0xA0), b = M::r32(prim + 0xA4), c = M::r32(prim + 0xA8);
    const auto fade = [&]() {
        ctx->gpr[1] = entry - 0xA0;
        ctx->gpr[3] = prim;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(prim) + 0x14)));
        ctx->gpr[1] = entry;
        return ctx->fpr[1];
    };
    const double first = fade();
    float f = d3_rf<M>(0x0016D1FC);
    if (!(first <= (double)d3_rf<M>(0x0016D1F8))) f = (float)fade();
    M::w32(out + 0x10, a);
    M::w32(out + 0x14, b);
    M::w32(out + 0x18, c);
    d3_wf<M>(out + 0x1C, f);
    for (uint32_t k = 0; k < 16; k += 4) M::w32(out + 0x20 + k, M::r32(prim + 0xC0 + k));
    const uint32_t s = M::r32(prim + 0x144);
    uint32_t w = M::r32(out + 0x30) & 0x03FFFFFFu;
    w |= rotl(s, 2) & 0x80000000u;
    w |= rotl(s, 2) & 0x40000000u;
    w |= rotl(s, 3) & 0x20000000u;
    w |= rotl(s, 29) & 0x10000000u;
    w |= rotl(s, 29) & 0x08000000u;
    w |= rotl(s, 31) & 0x04000000u;
    M::w32(out + 0x30, w);
    ctx->gpr[3] = w;
    ctx->fpr[1] = (double)d3_rf<M>(prim + 0xCC);
}
template void d3_PrimitiveSnapshot<MemDirect>(ppu_context*);
template void d3_PrimitiveSnapshot<MemOverlay>(ppu_context*);
