// D3FN 00262B7C OnOwnerThread ret=r3 depth=2 state=wip
// (54 callers): 1 without the object at 01991238; else whether this thread's id (the 64-bit thread-local word at r13
// - 0x6EFC; 008AEF04 called first while the word at r13 - 0x6EEC is 0) equals, in its low word, what the object's
// slot 0x1C answers.
// D3ALSO 008AEF04
#include "cpu/decomp.h"

template <class M> void d3_OnOwnerThread(ppu_context* ctx)
{
    uint32_t g = M::r32(0x01991238);
    if (!g) {
        ctx->gpr[3] = 1;
        return;
    }
    const uint32_t tls = (uint32_t)ctx->gpr[13];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    const uint32_t t = M::r32(tls - 0x6EEC);
    if (!t) {
        ctx->gpr[3] = g;
        ctx->gpr[4] = t;
        D3_CALL(M, ctx, 008AEF04);
        g = M::r32(0x01991238);
    }
    const uint64_t me = M::r64(tls - 0x6EFC);
    const uint32_t code = M::r32(M::r32(M::r32(g) + 0x1C));
    ctx->gpr[3] = g;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (uint32_t)me == (uint32_t)ctx->gpr[3] ? 1 : 0;
}
template void d3_OnOwnerThread<MemDirect>(ppu_context*);
template void d3_OnOwnerThread<MemOverlay>(ppu_context*);
