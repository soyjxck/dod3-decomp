// D3FN 00102BB0 QuantizeColor ret=none state=wip
// FLinearColor to FColor without gamma (out, &linear) (2 callers): each channel times the constant at 00102BAC,
// truncated (fctiwz) and held to [0, 255], packed as a << 24 | r << 16 | g << 8 | b. Steps as the lifted code.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_QuantizeColor(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t l = (uint32_t)ctx->gpr[4];
    const double k = (double)d3_rf<M>(0x00102BAC);
    uint32_t ch[4];
    for (uint32_t i = 0; i < 4; i++) {
        const int32_t v = f2i32(muls((double)d3_rf<M>(l + i * 4), k));
        ch[i] = v < 0 ? 0 : v >= 255 ? 255 : (uint32_t)v;
    }
    M::w32((uint32_t)ctx->gpr[3], ch[3] << 24 | ch[0] << 16 | ch[1] << 8 | ch[2]);
}
template void d3_QuantizeColor<MemDirect>(ppu_context*);
template void d3_QuantizeColor<MemOverlay>(ppu_context*);
