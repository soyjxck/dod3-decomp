// D3FN 008B6860 ReleaseSlotAndReset ret=none depth=2 state=wip
// (handle) (2 callers): as 008B6C7C (the owner's slot cleared, the handle's owner, index and 0x10 cleared), then two
// GCM states with 1 on the context at 01AC3E38 (00E1E2F8, 00E1E264).
// D3ALSO 00E1E2F8 00E1E264
#include "cpu/decomp.h"

template <class M> void d3_ReleaseSlotAndReset(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (s) {
        const uint32_t d = M::r32(s + 8);
        if (d) {
            M::w32(d + (M::r32(s + 0xC) << 2) + 0xC80, 0);
            M::w32(s + 8, 0);
            M::w32(s + 0xC, 0);
            M::w32(s + 0x10, 0);
        }
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = M::r32(0x01AC3E38);
    ctx->gpr[4] = 1;
    D3_CALL(M, ctx, 00E1E2F8);
    ctx->gpr[3] = M::r32(0x01AC3E38);
    ctx->gpr[4] = 1;
    D3_CALL(M, ctx, 00E1E264);
    ctx->gpr[1] = sp;
}
template void d3_ReleaseSlotAndReset<MemDirect>(ppu_context*);
template void d3_ReleaseSlotAndReset<MemOverlay>(ppu_context*);
