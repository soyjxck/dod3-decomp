// D3FN 01105738 CopyViewInfo ret=r3 depth=2 state=wip
// (slot 0x18 of vtable 01679804) (object, out): with a target (0x110): out gets its six words from 0xA4, then the
// last one replaced by bit 0x400000 of 0x330 of what 005E54E8 (0199B880's word, 0) finds. Returns the target.
#include "cpu/decomp.h"
#include "d3/world_info.h"

template <class M> void d3_CopyViewInfo(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[4];
    if (!M::r32(s + 0x110)) {
        ctx->gpr[3] = 0;
        return;
    }
    for (uint32_t k = 0; k < 0x18; k += 4) M::w32(out + k, M::r32(s + 0xA4 + k));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = M::r32(0x0199B880);
    ctx->gpr[4] = 0;
    ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
    ctx->gpr[1] = sp;
    M::w32(out + 0x14, M::r32((uint32_t)ctx->gpr[3] + 0x330) >> 22 & 1);
    ctx->gpr[3] = M::r32(s + 0x110);
}
template void d3_CopyViewInfo<MemDirect>(ppu_context*);
template void d3_CopyViewInfo<MemOverlay>(ppu_context*);
