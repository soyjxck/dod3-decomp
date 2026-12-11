// D3FN 0095B400 PawnKindAmount ret=r3,f1 depth=2
// ASqex03GamePawn slot 0x8D8 (pawn, kind) (21 classes): an amount by kind, rounded (fctiwz of it plus the constant at
// 0095B3F8): kind 0 the value at 0xD4 of the owner's (0x460 -> 0x438) entry (0x148 -> 0x218, 256 bytes by its 0x40)
// for form 189 (byte 0x453), else 0091BBC8's 0 times 00931EA4's 0 times 0x2A80; kinds 1..5 likewise with their
// fields (1: 0x14 x 0x10 x 0x2CB8 -> 0x74; 2: 0x1C x 0x18 x 0x2A84; 3: 0x24 x 0x20; 4: 0x2C x 0x28; 5: 0x30 x 0x2C
// unless 0x460's slot 0x3E0 says so, then the default); 6 the constant at 0095B3F4; else the default at 0095B3F0.
// Integers made floats with fcfid; products fmuls, in the original's order.
// D3ALSO 0091BBC8 00931EA4
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnKindAmount(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t p = (uint32_t)ctx->gpr[3], k = (uint32_t)ctx->gpr[4] & 0xFF;
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    const auto ival = [](uint32_t w) { return single((double)(int32_t)w); };
    const auto pair = [&](uint32_t ia, uint32_t fb) {
        ctx->gpr[3] = p;
        D3_CALL(M, ctx, 0091BBC8);
        const double a = ival(M::r32((uint32_t)ctx->gpr[3] + ia));
        ctx->gpr[3] = p;
        D3_CALL(M, ctx, 00931EA4);
        return muls(a, f((uint32_t)ctx->gpr[3] + fb));
    };
    double v = f(0x0095B3F0);
    switch (k) {
    case 0:
        if (M::r8(p + 0x453) == 189) {
            const uint32_t x = M::r32(M::r32(p + 0x460) + 0x438);
            v = ival(M::r32(M::r32(M::r32(x + 0x148) + 0x218) + (M::r32(x + 0x40) << 8) + 0xD4));
        } else v = muls(pair(0, 0), f(p + 0x2A80));
        break;
    case 1: v = pair(0x14, 0x10); v = muls(v, f(M::r32(p + 0x2CB8) + 0x74)); break;
    case 2: v = muls(pair(0x1C, 0x18), f(p + 0x2A84)); break;
    case 3: v = pair(0x24, 0x20); break;
    case 4: v = pair(0x2C, 0x28); break;
    case 5: {
        const uint32_t o = M::r32(p + 0x460), code = M::r32(M::r32(M::r32(o) + 0x3E0));
        ctx->gpr[3] = o;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        if (!(uint32_t)ctx->gpr[3]) v = pair(0x30, 0x2C);
        break;
    }
    case 6: v = f(0x0095B3F4); break;
    default: break;
    }
    ctx->gpr[1] = sp;
    const int64_t n = f2i32(adds(v, f(0x0095B3F8)));
    ctx->gpr[3] = (uint64_t)n;
    memcpy(&ctx->fpr[1], &n, 8);   // f1: fctiwz's word as the lifted code holds it (sign-extended, raw bits)
}
template void d3_PawnKindAmount<MemDirect>(ppu_context*);
template void d3_PawnKindAmount<MemOverlay>(ppu_context*);
