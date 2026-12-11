// D3FN 002AA180 RefreshLightEntries ret=none unused=f1,r3 depth=2
// (owner) (1 caller): for each allocated 48-byte entry of its sparse array at 0x9C (d3/tset.h's set-bit walk, the
// array's words read again as the original reads them): 002AA0D4 (owner, entry + 4) first when the entry's flags (0x24)
// have 0x80000000 without 0x40000000 and its object (0) has no 0x80000000 in 0x50; then the entry takes the object's
// 0x5C, 0x60, 0x64 and 0x74 at 0x10..0x1C, and the object's top flag bit replaces its own.
// D3ALSO 002AA0D4
#include "d3/tset.h"

template <class M> void d3_RefreshLightEntries(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    tset::for_each_allocated<M>(s + 0x9C, [&](int32_t i) {
        const uint32_t e = M::r32(s + 0x9C) + (uint32_t)i * 48u;
        const uint32_t o = M::r32(e), ow = M::r32(o + 0x50);
        uint32_t w = M::r32(e + 0x24);
        if (!(w >> 30 & 1) && (w >> 31) && !(ow >> 31)) {
            ctx->gpr[1] = sp - 0xD0;
            ctx->gpr[3] = s;
            ctx->gpr[4] = e + 4;
            D3_CALL(M, ctx, 002AA0D4);
            ctx->gpr[1] = sp;
            w = M::r32(e + 0x24);
        }
        d3_wf<M>(e + 0x10, d3_rf<M>(o + 0x5C));
        d3_wf<M>(e + 0x14, d3_rf<M>(o + 0x60));
        d3_wf<M>(e + 0x18, d3_rf<M>(o + 0x64));
        d3_wf<M>(e + 0x1C, d3_rf<M>(o + 0x74));
        M::w32(e + 0x24, (w & 0x7FFFFFFFu) | (ow & 0x80000000u));
    });
}
template void d3_RefreshLightEntries<MemDirect>(ppu_context*);
template void d3_RefreshLightEntries<MemOverlay>(ppu_context*);
