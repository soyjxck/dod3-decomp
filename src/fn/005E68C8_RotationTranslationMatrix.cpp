// D3FN 005E68C8 RotationTranslationMatrix ret=none state=wip
// (out, transform) (1 caller): a 4x4 matrix from a 3x3 rotation (0..0x20, transposed into the rows) and a translation
// (0x24..0x2C) scaled by the constant at 005E68C0 (fmuls), with the last column 0, 0, 0, 1.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_RotationTranslationMatrix(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t o = (uint32_t)ctx->gpr[3], t = (uint32_t)ctx->gpr[4];
    const double c = (double)d3_rf<M>(0x005E68C0);
    const double tx = muls((double)d3_rf<M>(t + 0x24), c), ty = muls((double)d3_rf<M>(t + 0x28), c);
    const double tz = muls((double)d3_rf<M>(t + 0x2C), c);
    float m[9];
    for (uint32_t k = 0; k < 9; k++) m[k] = d3_rf<M>(t + k * 4);
    for (uint32_t r = 0; r < 3; r++) {
        d3_wf<M>(o + r * 16, m[r]);
        d3_wf<M>(o + r * 16 + 4, m[r + 3]);
        d3_wf<M>(o + r * 16 + 8, m[r + 6]);
        M::w32(o + r * 16 + 0xC, 0);
    }
    d3_wf<M>(o + 0x30, (float)tx);
    d3_wf<M>(o + 0x34, (float)ty);
    d3_wf<M>(o + 0x38, (float)tz);
    M::w32(o + 0x3C, 0x3F800000u);
}
template void d3_RotationTranslationMatrix<MemDirect>(ppu_context*);
template void d3_RotationTranslationMatrix<MemOverlay>(ppu_context*);
