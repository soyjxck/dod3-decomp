// D3FN 0135E24C InitRenderNode ret=none state=wip
// A constructor (object, owner, b, &pair, four flags) (1 caller): vtable 016CACB8, the owner at 4 and 8, b at 0xC, the
// pair at 0x10, -1 at 0x1C, the word at 01991268 / 4 at 0x50, the one at 01991264 / 48 (at most 0xFFFF) at 0x54, a run
// of words zero (0x20..0x4C, 0xA8..0xB0, 0x180, 0x190, 0x194, 0x1A0..0x1A8, 0x1B0..0x1B8), and in 0x1BC the top five
// bits set from the flags' bit 0 (the second cleared).
#include "cpu/decomp.h"

template <class M> void d3_InitRenderNode(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], a = (uint32_t)ctx->gpr[4], pair = (uint32_t)ctx->gpr[6];
    const uint32_t f7 = (uint32_t)ctx->gpr[7], f8 = (uint32_t)ctx->gpr[8], f9 = (uint32_t)ctx->gpr[9], f10 = (uint32_t)ctx->gpr[10];
    M::w32(o + 0xC, (uint32_t)ctx->gpr[5]);
    const uint32_t p0 = M::r32(pair), p1 = M::r32(pair + 4);
    M::w32(o + 0x10, p0);
    M::w32(o + 0x14, p1);
    M::w32(o + 0x1C, 0xFFFFFFFFu);
    for (uint32_t k = 0x20; k <= 0x4C; k += 4)
        if (k != 0x1C) M::w32(o + k, 0);
    const uint32_t g = M::r32(0x01991268);
    M::w32(o + 4, a);
    M::w32(o, 0x016CACB8u);
    M::w32(o + 8, a);
    M::w32(o + 0x50, g >> 2);
    const uint32_t q = (uint32_t)(((uint64_t)M::r32(0x01991264) * 0xAAAAAAABull) >> 32) >> 5;
    M::w32(o + 0x54, q < 0xFFFF ? q : 0xFFFF);
    uint32_t w = M::r32(o + 0x1BC) & 0x07FFFFFFu;
    w |= (f7 & 1) << 31 | (f8 & 1) << 29 | (f9 & 1) << 28 | (f10 & 1) << 27;
    static const uint32_t kZero[] = { 0xA8, 0xAC, 0xB0, 0x180, 0x190, 0x194, 0x1A0, 0x1A4, 0x1A8, 0x1B0, 0x1B4, 0x1B8 };
    for (const uint32_t k : kZero) M::w32(o + k, 0);
    M::w32(o + 0x1BC, w);
}
template void d3_InitRenderNode<MemDirect>(ppu_context*);
template void d3_InitRenderNode<MemOverlay>(ppu_context*);
