// D3FN 00561C68 PickStageForValue ret=none unused=f1,r3 depth=2
// (object, other, source, key) (1 caller): fills a buffer through 00607548 (buffer, other, source, key), works out a
// value = max(other's 0x40 * c1 * 0xA0, other's 0x44 * c1 * 0xB4) * source's 0x18 / max(buffer's 0xC, c0) * c2 (c0..c2
// at 00561C58), asks its own slot 0x38 for a level, then takes the highest stage (60-byte entries of the table 0x34 ->
// 0x148, count 0xFC; stage 0 never tested) whose threshold (0, plus 4 from the asked level on) is not at most the value.
// A new key (0x38): the old 0x1C and 0x18 move to 0x14 and 0x10, and the key, value and stage are kept; the same key:
// the larger value and the smaller stage are kept. Every step as the lifted code computes it.
// D3ALSO 00607548
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_PickStageForValue(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], obj = (uint32_t)ctx->gpr[4], src = (uint32_t)ctx->gpr[5];
    const uint32_t key = (uint32_t)ctx->gpr[6];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xB0);
    ctx->gpr[1] = fr;
    ctx->gpr[3] = fr + 0x70;
    D3_CALL(M, ctx, 00607548);
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double c0 = f(0x00561C58), c1 = f(0x00561C5C), c2 = f(0x00561C60);
    const double buf = f(fr + 0x7C);
    const double t8 = subs(buf, c0);
    const double a = muls(muls(f(obj + 0x40), c1), f(obj + 0xA0));
    const double b = muls(muls(f(obj + 0x44), c1), f(obj + 0xB4));
    const double den = t8 >= 0.0 ? buf : c0;
    const double big = subs(a, b) >= 0.0 ? a : b;
    const double lim = muls(divs(muls(big, f(src + 0x18)), den), c2);
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x38));
    ctx->gpr[3] = s;
    ctx->gpr[4] = code;
    ctx->fpr[1] = c2;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    const int32_t asked = (int32_t)ctx->gpr[3];
    const uint32_t t = M::r32(s + 0x34);
    int32_t stage = 0;
    const int32_t last = (int32_t)M::r32(t + 0xFC) - 1;
    if (last > 0) {
        const uint32_t tab = M::r32(t + 0x148);
        for (int32_t i = last; i > 0; i--) {
            const uint32_t e = tab + (uint32_t)i * 60u;
            double v = f(e);
            if (!(asked < i)) v = adds(v, f(e + 4));
            if (!(v < lim || v == lim)) {
                stage = i;
                break;
            }
        }
    }
    if (key != M::r32(s + 0x38)) {
        const uint32_t old = M::r32(s + 0x1C), oldi = M::r32(s + 0x18);
        M::w32(s + 0x14, old);
        M::w32(s + 0x10, oldi);
        M::w32(s + 0x38, key);
        d3_wf<M>(s + 0x1C, (float)lim);
        M::w32(s + 0x18, (uint32_t)stage);
        return;
    }
    const double old = f(s + 0x1C);
    const int32_t oldi = (int32_t)M::r32(s + 0x18);
    d3_wf<M>(s + 0x1C, (float)(subs(old, lim) >= 0.0 ? old : lim));
    M::w32(s + 0x18, (uint32_t)(oldi > stage ? stage : oldi));
}
template void d3_PickStageForValue<MemDirect>(ppu_context*);
template void d3_PickStageForValue<MemOverlay>(ppu_context*);
