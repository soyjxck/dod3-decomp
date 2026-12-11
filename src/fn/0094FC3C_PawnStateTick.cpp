// D3FN 0094FC3C PawnStateTick ret=r3 depth=2
// ASqex03GamePawn slot 0x778 (pawn, a) (21 classes): with a form (0x5EC): flag 0x08000000 of 0xFF0 cleared; unless
// slot 0xB48 (a) or 0094F918 (pawn, a) takes over: without 0x10DC the form kind's handler (table 016118D4,
// { function, this adjust }, an odd function a virtual slot + 1; kind = byte 0x1033 when above 0, else the form's
// 0x122 below 37, else 0) with (a, 0); 0094F7A0 when slot 0xCB4 says so, else 0x1004/0x1008 cleared and 0094F198;
// without 0x10DC 0094ED80 (pawn, a). Then slots 0x530 and 0x534.
// D3ALSO 0094F918 0094F7A0 0094F198 0094ED80
#include "cpu/decomp.h"

template <class M> void d3_PawnStateTick(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint64_t a = ctx->gpr[4];
    // r3 = 0 (the missing form) without a form, else what slot 0x534 leaves (as the original)
    if (!M::r32(p + 0x5EC)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    const auto vcall = [&](uint32_t slot) {
        const uint32_t code = M::r32(M::r32(M::r32(p) + slot));
        ctx->gpr[3] = p;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        return (uint32_t)ctx->gpr[3];
    };
    M::w32(p + 0xFF0, M::r32(p + 0xFF0) & ~0x08000000u);
    do {
        uint32_t code = M::r32(M::r32(M::r32(p) + 0xB48));
        ctx->gpr[3] = p;
        ctx->gpr[4] = a;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
        if ((uint32_t)ctx->gpr[3]) break;
        ctx->gpr[3] = p;
        ctx->gpr[4] = a;
        D3_CALL(M, ctx, 0094F918);
        if ((uint32_t)ctx->gpr[3]) break;
        if (!M::r8(p + 0x10DC)) {
            const uint32_t form = M::r32(p + 0x5EC);
            uint32_t k = 0;
            if (form) {
                const uint32_t b = M::r8(form + 0x122);
                k = b < 37 ? b : 0;
            }
            const uint32_t over = M::r8(p + 0x1033);
            if ((int32_t)over > 0) k = over;
            uint32_t fn = M::r32(0x016118D4 + k * 8u);
            const uint32_t self = p + M::r32(0x016118D8 + k * 8u);
            if (fn & 1) fn = M::r32(M::r32(self) + fn - 1);
            ctx->gpr[3] = self;
            ctx->gpr[4] = a;
            ctx->gpr[5] = 0;
            ctx->gpr[6] = M::r32(fn);
            d3_icall<M>(ctx, M::r32(fn));
        }
        if (vcall(0xCB4)) {
            ctx->gpr[3] = p;
            D3_CALL(M, ctx, 0094F7A0);
        } else {
            M::w32(p + 0x1004, 0);
            M::w32(p + 0x1008, 0);
            ctx->gpr[3] = p;
            ctx->gpr[4] = 0;
            D3_CALL(M, ctx, 0094F198);
        }
        if (!M::r8(p + 0x10DC)) {
            ctx->gpr[3] = p;
            ctx->gpr[4] = a;
            D3_CALL(M, ctx, 0094ED80);
        }
    } while (0);
    vcall(0x530);
    vcall(0x534);
    ctx->gpr[1] = sp;
}
template void d3_PawnStateTick<MemDirect>(ppu_context*);
template void d3_PawnStateTick<MemOverlay>(ppu_context*);
