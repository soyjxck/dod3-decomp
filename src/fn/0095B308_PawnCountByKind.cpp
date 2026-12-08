// D3FN 0095B308 PawnCountByKind ret=r3 depth=2 state=wip
// ASqex03GamePawn slot 0x8D4 (pawn, kind): the word for the kind's low byte, sign-extended: 0 0x7EC, 1 0x7F4, 2 0x7FC,
// 3 0x800, 4 0x804, 6 0x80C; 5 0x808 unless the class data's (0x460) slot 0x3E0 answers non-zero (then 0); else 0.
#include "cpu/decomp.h"

template <class M> void d3_PawnCountByKind(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], k = (uint32_t)ctx->gpr[4] & 0xFF;
    static const uint16_t kAt[7] = { 0x7EC, 0x7F4, 0x7FC, 0x800, 0x804, 0x808, 0x80C };
    if (k > 6) {
        ctx->gpr[3] = 0;
        return;
    }
    if (k == 5) {
        const uint32_t c = M::r32(p + 0x460);
        const uint32_t code = M::r32(M::r32(M::r32(c) + 0x3E0));
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = c;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        if ((int32_t)ctx->gpr[3]) {
            ctx->gpr[3] = 0;
            return;
        }
    }
    ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)M::r32(p + kAt[k]);
}
template void d3_PawnCountByKind<MemDirect>(ppu_context*);
template void d3_PawnCountByKind<MemOverlay>(ppu_context*);
