// D3FN 000D2D1C FindFlaggedOuter ret=r3 depth=2 state=wip
// (object) (2 callers): along the object's chain (0x44, then each one's 0x3C) the first whose 0x34 -> 0xC0 has
// 0x8000, going on through the object's slot 0x130 (the next object, whose 0x44 starts a new chain) when a chain
// ends; a found one with 0x400 of its flags (0x4C) is the answer, one without 0x80 there ends with 0, any other
// goes on from its 0x3C. 0 when nothing is found.
#include "cpu/decomp.h"

template <class M> void d3_FindFlaggedOuter(ppu_context* ctx)
{
    uint32_t o = (uint32_t)ctx->gpr[3];
    uint32_t r = o ? M::r32(o + 0x44) : 0;
    const uint64_t sp = ctx->gpr[1];
    for (;;) {
        uint32_t cand = r;
        if (o) for (;;) {
            while (r && !(M::r32(M::r32(r + 0x34) + 0xC0) & 0x8000)) r = M::r32(r + 0x3C);
            if (r) {
                cand = r;
                break;
            }
            const uint32_t code = M::r32(M::r32(M::r32(o) + 0x130));
            ctx->gpr[1] = sp - 0x80;
            ctx->gpr[3] = o;
            ctx->gpr[4] = code;
            d3_icall<M>(ctx, code);
            ctx->gpr[1] = sp;
            o = (uint32_t)ctx->gpr[3];
            ctx->gpr[4] = o;
            if (!o) {
                cand = 0;
                break;
            }
            r = M::r32(o + 0x44);
        }
        if (!cand) break;
        const uint32_t f = M::r32(cand + 0x4C);
        if (!(f & 0x80)) break;
        if (f & 0x400) {
            ctx->gpr[3] = cand;
            return;
        }
        r = M::r32(cand + 0x3C);
    }
    ctx->gpr[3] = 0;
}
template void d3_FindFlaggedOuter<MemDirect>(ppu_context*);
template void d3_FindFlaggedOuter<MemOverlay>(ppu_context*);
