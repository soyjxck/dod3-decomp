// D3FN 00656CE8 CanUseSpecial ret=r3 depth=2 state=wip
// (object) (3 callers): 1 when it has a record (0x50) with 0x40 set, 005E54E8 (object, 0) finds something, that
// thing (asked again) has flag 0x800000 of 0x330, and the word at 019BD6EC is 0; else 0.
// D3ALSO 005E54E8
#include "cpu/decomp.h"

template <class M> void d3_CanUseSpecial(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t r = M::r32(s + 0x50);
    ctx->gpr[3] = 0;
    if (!r || !M::r32(r + 0x40)) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = s;
    ctx->gpr[4] = 0;
    D3_CALL(M, ctx, 005E54E8);
    bool ok = (int32_t)ctx->gpr[3] != 0;
    if (ok) {
        ctx->gpr[3] = s;
        ctx->gpr[4] = 0;
        D3_CALL(M, ctx, 005E54E8);
        ok = (M::r32((uint32_t)ctx->gpr[3] + 0x330) >> 23 & 1) && M::r32(0x019BD6EC) == 0;
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = ok ? 1 : 0;
}
template void d3_CanUseSpecial<MemDirect>(ppu_context*);
template void d3_CanUseSpecial<MemOverlay>(ppu_context*);
