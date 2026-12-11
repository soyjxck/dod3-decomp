// D3FN 00376F48 TimeFractions ret=none unused=f1
// (object) (2 callers): for the four end times (doubles at 0x288, 0x290, 0x298, 0x2A0; start 0x280) the fraction of
// the way the clock (the double at 019BD690, read again each time) has come: 0 (constant at 00089B90) before the start,
// 1 (00089B94) at or past the end, else (now - start) / (end - start) rounded to a float; into 0x2A8, 0x2B0, 0x2AC,
// 0x2B4. Double steps as the lifted fsub / fdiv compute them.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <string.h>

template <class M> void d3_TimeFractions(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const auto d = [](uint32_t at) {
        const uint64_t u = M::r64(at);
        double x;
        memcpy(&x, &u, 8);
        return x;
    };
    const auto dsub = [](double a, double b) {
        const double r = a - b;
        return r != r ? bin_nan(a, b) : r;
    };
    const auto ddiv = [](double a, double b) {
        const double r = a / b;
        return r != r ? bin_nan(a, b) : r;
    };
    const double start = d(s + 0x280);
    static const uint16_t kEnd[4][2] = { { 0x288, 0x2A8 }, { 0x290, 0x2B0 }, { 0x298, 0x2AC }, { 0x2A0, 0x2B4 } };
    for (const auto& k : kEnd) {
        const double end = d(s + k[0]), now = d(0x019BD690);
        float v;
        if (!(now > start || now == start)) v = d3_rf<M>(0x00089B90);
        else if (!(end > now)) v = d3_rf<M>(0x00089B94);
        else v = (float)single(ddiv(dsub(now, start), dsub(end, start)));
        d3_wf<M>(s + k[1], v);
    }
}
template void d3_TimeFractions<MemDirect>(ppu_context*);
template void d3_TimeFractions<MemOverlay>(ppu_context*);
