// D3FN 00C76360 SetLocationRotation ret=none depth=2 state=wip
// (object, location, rotation): into the object's transform record (0x260): the location (3 floats) and the dirty bit 1,
// then the rotation (4 floats, at 0x10) and the dirty bit 2. After each, unless the object's flags at 0x14C have 0x8000,
// the update at 00BF9550 is called with (the object's word at 0x144, the object).
// D3ALSO 00BF9550
#include "cpu/decomp.h"

template <class M> void d3_SetLocationRotation(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], loc = (uint32_t)ctx->gpr[4], rot = (uint32_t)ctx->gpr[5];
    const uint64_t entry = ctx->gpr[1];
    const auto update = [&]() {
        if (M::r32(o + 0x14C) & 0x8000) return;
        ctx->gpr[1] = entry - 0x90;
        ctx->gpr[3] = M::r32(o + 0x144);
        ctx->gpr[4] = o;
        D3_CALL(M, ctx, 00BF9550);
        ctx->gpr[1] = entry;
    };
    uint32_t t = M::r32(o + 0x260);
    for (uint32_t k = 0; k < 12; k += 4) M::w32(t + k, M::r32(loc + k));
    t = M::r32(o + 0x260);
    M::w32(t + 0xC, M::r32(t + 0xC) | 1);
    update();
    t = M::r32(o + 0x260) + 16;
    for (uint32_t k = 0; k < 16; k += 4) M::w32(t + k, M::r32(rot + k));
    t = M::r32(o + 0x260);
    M::w32(t + 0xC, M::r32(t + 0xC) | 2);
    update();
}
template void d3_SetLocationRotation<MemDirect>(ppu_context*);
template void d3_SetLocationRotation<MemOverlay>(ppu_context*);
