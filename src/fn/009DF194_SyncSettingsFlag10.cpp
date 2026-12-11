// D3FN 009DF194 SyncSettingsFlag10 ret=r3 depth=2
// (slot 0x3E8 of vtable 0173BFC0) (object): with its 0x730 -> 0x410 set and a settings object (005E54E8 of 0199B880's
// word, 0; asked twice as the original asks), bit 0x10 of the settings' 0x330 = not bit 0x400000 of that 0x410's 0x5C8.
#include "cpu/decomp.h"
#include "d3/world_info.h"

template <class M> void d3_SyncSettingsFlag10(ppu_context* ctx)
{
    const uint32_t p = M::r32((uint32_t)ctx->gpr[3] + 0x730);
    const uint32_t q = p ? M::r32(p + 0x410) : 0;
    ctx->gpr[3] = 0;   // r3 = 0 on the early exits (no 0x730, 0x410 or world), else what the last 005E54E8 gives
    if (!q) return;
    const uint32_t v = M::r32(q + 0x5C8) >> 22 & 1 ? 0 : 1;
    if (!M::r32(0x0199B880)) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = M::r32(0x0199B880);
    ctx->gpr[4] = 0;
    ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
    if ((uint32_t)ctx->gpr[3]) {
        ctx->gpr[3] = M::r32(0x0199B880);
        ctx->gpr[4] = 0;
        ctx->gpr[3] = world_info<M>((uint32_t)ctx->gpr[3]);   // 005E54E8 (world, 0) inlined
        const uint32_t o = (uint32_t)ctx->gpr[3];
        M::w32(o + 0x330, (M::r32(o + 0x330) & ~0x10u) | v << 4);
    }
    ctx->gpr[1] = sp;
}
template void d3_SyncSettingsFlag10<MemDirect>(ppu_context*);
template void d3_SyncSettingsFlag10<MemOverlay>(ppu_context*);
