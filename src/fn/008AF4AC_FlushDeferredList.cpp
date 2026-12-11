// D3FN 008AF4AC FlushDeferredList ret=none unused=r3 depth=2
// (5 callers): of the two lists at 01A54D30 (12 bytes each: data, count, max; entries { object, kind, flags }) the one
// not current (1 - the index at 0199E7C4), each entry handed on: flag 0x80000000 to 0015A244 (manager (0199E594)'s
// 0x38, object), flag 0x40000000 nowhere, else to virtual slot 1 of the manager's 0x34 (kind 0) or 0x2C (object);
// then the list emptied (count 0; a negative max also 0 with the data freed) and the index flipped.
// D3ALSO 0015A244 0001028C
#include "cpu/decomp.h"

template <class M> void d3_FlushDeferredList(ppu_context* ctx)
{
    const uint32_t l = 0x01A54D30u + (1u - M::r32(0x0199E7C4)) * 12u;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(l + 4); i++) {
        const uint32_t e = M::r32(l) + i * 12u;
        const uint32_t fl = M::r32(e + 8);
        if (fl >> 31) {
            ctx->gpr[3] = M::r32(M::r32(0x0199E594) + 0x38);
            ctx->gpr[4] = M::r32(e);
            D3_CALL(M, ctx, 0015A244);
        } else if (!(fl >> 30 & 1)) {
            const uint32_t mgr = M::r32(0x0199E594);
            const uint32_t t = M::r32(mgr + (M::r32(e + 4) ? 0x2C : 0x34));
            const uint32_t code = M::r32(M::r32(M::r32(t) + 4));
            ctx->gpr[3] = t;
            ctx->gpr[4] = M::r32(e);
            ctx->gpr[5] = code;
            d3_icall<M>(ctx, code);
        }
    }
    if ((int32_t)M::r32(l + 8) >= 0) M::w32(l + 4, 0);
    else {
        const uint32_t d = M::r32(l);
        M::w32(l + 4, 0);
        M::w32(l + 8, 0);
        if (d) {
            ctx->gpr[3] = d;
            ctx->gpr[4] = 0;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(l, (uint32_t)ctx->gpr[3]);
        }
    }
    ctx->gpr[1] = sp;
    M::w32(0x0199E7C4, 1u - M::r32(0x0199E7C4));
}
template void d3_FlushDeferredList<MemDirect>(ppu_context*);
template void d3_FlushDeferredList<MemOverlay>(ppu_context*);
