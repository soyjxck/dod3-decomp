// D3FN 00996FD8 PawnRangeSquares ret=r3,f1 depth=2
// ASqex03GamePawn slot 0xD58: with class data (0x460) and its helper (0x42C), the helper's slot 0x3A8 gives a level;
// below the class data's 0x2BAC the squares of its 0x2BA4 / 0x2BA8, else of 0x2B9C / 0x2BA0, go to 0x2CAC / 0x2CB0.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PawnRangeSquares(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    // r3 is left as the original leaves it: 0 (the missing class data or helper), else the class data; f1 the second
    // square (as it came in on the early exits)
    uint32_t c = M::r32(s + 0x460);
    if (!c) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t h = M::r32(c + 0x42C);
    if (!h) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t code = M::r32(M::r32(M::r32(h) + 0x3A8));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = h;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    c = M::r32(s + 0x460);
    const uint32_t base = (int32_t)ctx->gpr[3] < (int32_t)M::r32(c + 0x2BAC) ? 0x2BA4 : 0x2B9C;
    const double a = (double)d3_rf<M>(c + base);
    d3_wf<M>(s + 0x2CAC, (float)muls(a, a));
    const double b = (double)d3_rf<M>(c + base + 4), bb = muls(b, b);
    d3_wf<M>(s + 0x2CB0, (float)bb);
    ctx->gpr[3] = c;
    ctx->fpr[1] = bb;
}
template void d3_PawnRangeSquares<MemDirect>(ppu_context*);
template void d3_PawnRangeSquares<MemOverlay>(ppu_context*);
