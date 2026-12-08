// D3FN 00262BFC IsOwningThread ret=r3 depth=2 state=wip
// (12 callers): 1 when the global at 019BD74C is 0, or the thread's id (thread-local: r13 - 0x6EF8, set up first by
// 008AEF04 when r13 - 0x6EEC is 0) is the one at 019BD748; else 0.
// D3ALSO 008AEF04
#include "cpu/decomp.h"

template <class M> void d3_IsOwningThread(ppu_context* ctx)
{
    if (!M::r32(0x019BD74C)) {
        ctx->gpr[3] = 1;
        return;
    }
    const uint32_t tls = (uint32_t)ctx->gpr[13];
    if (!M::r32(tls - 0x6EEC)) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        D3_CALL(M, ctx, 008AEF04);
        ctx->gpr[1] = sp;
    }
    ctx->gpr[3] = M::r32(tls - 0x6EF8) == M::r32(0x019BD748) ? 1 : 0;
}
template void d3_IsOwningThread<MemDirect>(ppu_context*);
template void d3_IsOwningThread<MemOverlay>(ppu_context*);
