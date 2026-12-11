// D3FN 00607BA8 JitterOffsets ret=none unused=f1
// (out, -, width, height, f1) (1 caller): the jitter table at 01A24240 ({-0.25, -0.25}, {0.25, 0.25}, set on first use
// with its flag 01A24238) entry for the frame's parity (bit 0 of the word at 019BD724) divided by width and height
// times the constant at 0025ACA0, to out[0] and out[1]; out[2] = min(the float at 01A13100, f1 * the one at 01A13104)
// (fsel). Steps as the lifted code computes them (d3/ppu_double.h).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_JitterOffsets(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t out = (uint32_t)ctx->gpr[3];
    if (!M::r8(0x01A24238)) {
        M::w32(0x01A24240, 0xBE800000u);
        M::w8(0x01A24238, 1);
        M::w32(0x01A24244, 0xBE800000u);
        M::w32(0x01A24248, 0x3E800000u);
        M::w32(0x01A2424C, 0x3E800000u);
    }
    const double k = (double)d3_rf<M>(0x0025ACA0);
    const uint32_t e = 0x01A24240 + ((M::r32(0x019BD724) & 1) << 3);
    const double wf = single((double)(uint32_t)ctx->gpr[5]), hf = single((double)(uint32_t)ctx->gpr[6]);
    const double jx = divs((double)d3_rf<M>(e), muls(wf, k)), jy = divs((double)d3_rf<M>(e + 4), muls(hf, k));
    const double cap = (double)d3_rf<M>(0x01A13100);
    const double v = muls((double)d3_rf<M>(0x01A13104), ctx->fpr[1]);
    d3_wf<M>(out, (float)jx);
    d3_wf<M>(out + 4, (float)jy);
    const double r = subs(cap, v) >= 0.0 ? cap : v;
    ctx->fpr[1] = r;
    d3_wf<M>(out + 8, (float)r);
}
template void d3_JitterOffsets<MemDirect>(ppu_context*);
template void d3_JitterOffsets<MemOverlay>(ppu_context*);
