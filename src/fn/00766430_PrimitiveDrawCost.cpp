// D3FN 00766430 PrimitiveDrawCost ret=f1 depth=2 state=wip
// (proxy, object) (1 caller, render thread): the scale at 01A13148 times the constant c0 at 00766420 over the larger of
// 0x4BC and 0x4C0 (as float); without flag 0x04000000 of 0x4E0 plus the object's slot 0 answer's slot 0xDC; plus c1
// when the kind byte (0x8 -> 0x15A) needs a pass (0016AD80, done in place: 01A13130 and 01A12AC4 set, or kind 0 with
// 01A1312C, or kinds 3, 4, 5); c2 instead with 0x02000000; times c3 with 0x04000000; and with 0x08000000 and a
// positive 0x4DC, times 0x4DC (as float) times 01A1315C. c0..c3 at 00766420..2C; the steps as the lifted code's.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PrimitiveDrawCost(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], obj = (uint32_t)ctx->gpr[4];
    const auto c = [](uint32_t k) { return (double)d3_rf<M>(0x00766420u + 4u * k); };
    const uint32_t a = M::r32(s + 0x4BC), b = M::r32(s + 0x4C0);
    double v = muls((double)d3_rf<M>(0x01A13148), c(0));
    v = divs(v, single((double)(a < b ? b : a)));
    if (!(M::r32(s + 0x4E0) >> 26 & 1)) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0xA0;
        uint32_t code = M::r32(M::r32(M::r32(obj)));
        ctx->gpr[3] = obj;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        const uint32_t r = (uint32_t)ctx->gpr[3];
        code = M::r32(M::r32(M::r32(r) + 0xDC));
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        v = adds(v, ctx->fpr[1]);
    }
    const uint32_t kind = M::r8(M::r32(s + 8) + 0x15A);
    const bool pass = (M::r32(0x01A13130) && M::r32(0x01A12AC4)) || (kind == 0 && M::r32(0x01A1312C)) || kind == 3 ||
                      kind == 4 || kind == 5;
    ctx->gpr[3] = pass ? 1 : 0;
    const uint32_t fl = M::r32(s + 0x4E0);
    const int32_t n = (int32_t)M::r32(s + 0x4DC);
    if (pass) v = adds(v, c(1));
    if (fl >> 25 & 1) v = c(2);
    if (fl >> 26 & 1) v = muls(v, c(3));
    if (n > 0 && (fl >> 27 & 1)) v = muls(muls(single((double)(int64_t)n), (double)d3_rf<M>(0x01A1315C)), v);
    ctx->fpr[1] = v;
}
template void d3_PrimitiveDrawCost<MemDirect>(ppu_context*);
template void d3_PrimitiveDrawCost<MemOverlay>(ppu_context*);
