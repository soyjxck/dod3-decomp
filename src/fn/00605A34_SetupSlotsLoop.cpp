// D3FN 00605A34 SetupSlotsLoop ret=none depth=2 state=wip
// (object) (14 callers): for each slot i below 0xD4 (12-byte entries from 0x14), 008B593C (i, the entry's 0x14 -> 0x14,
// its 0x18, 0, its 0x1C, the object's 0x1BC and 0x1C0).
// D3ALSO 008B593C
#include "cpu/decomp.h"

template <class M> void d3_SetupSlotsLoop(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    for (uint32_t i = 0; i < M::r32(s + 0xD4); i++) {
        const uint32_t e = s + i * 12u;
        ctx->gpr[3] = i;
        ctx->gpr[4] = M::r32(M::r32(e + 0x14) + 0x14);
        ctx->gpr[5] = M::r32(e + 0x18);
        ctx->gpr[6] = 0;
        ctx->gpr[7] = M::r32(e + 0x1C);
        ctx->gpr[8] = M::r32(s + 0x1BC);
        ctx->gpr[9] = M::r32(s + 0x1C0);
        D3_CALL(M, ctx, 008B593C);
    }
    ctx->gpr[1] = sp;
}
template void d3_SetupSlotsLoop<MemDirect>(ppu_context*);
template void d3_SetupSlotsLoop<MemOverlay>(ppu_context*);
