// D3FN 0135D838 BasisMatrix ret=none unused=f1
// (out, &x, &y, &z, &origin) (2 callers): a 4x4 matrix with the axes as columns (row i = x[i], y[i], z[i], 0, read row
// by row as the original's loop reads them) and the last row (origin . x, origin . y, origin . z, 1.0), the dot
// products in the original's fused order from the values read before the loop.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_BasisMatrix(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t out = (uint32_t)ctx->gpr[3], x = (uint32_t)ctx->gpr[4], y = (uint32_t)ctx->gpr[5];
    const uint32_t z = (uint32_t)ctx->gpr[6], o = (uint32_t)ctx->gpr[7];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double ox = f(o), oy = f(o + 4), oz = f(o + 8);
    const double x0 = f(x), x1 = f(x + 4), x2 = f(x + 8), y0 = f(y), y1 = f(y + 4), y2 = f(y + 8);
    const double z0 = f(z), z1 = f(z + 4), z2 = f(z + 8);
    for (uint32_t i = 0; i < 3; i++) {
        d3_wf<M>(out + i * 16, d3_rf<M>(x + i * 4));
        d3_wf<M>(out + i * 16 + 4, d3_rf<M>(y + i * 4));
        M::w32(out + i * 16 + 0xC, 0);
        d3_wf<M>(out + i * 16 + 8, d3_rf<M>(z + i * 4));
    }
    M::w32(out + 0x3C, 0x3F800000u);
    const double dx = madds(oz, x2, madds(ox, x0, muls(oy, x1)));
    const double dy = madds(oz, y2, madds(ox, y0, muls(oy, y1)));
    const double dz = madds(oz, z2, madds(ox, z0, muls(oy, z1)));
    d3_wf<M>(out + 0x30, (float)dx);
    d3_wf<M>(out + 0x34, (float)dy);
    d3_wf<M>(out + 0x38, (float)dz);
}
template void d3_BasisMatrix<MemDirect>(ppu_context*);
template void d3_BasisMatrix<MemOverlay>(ppu_context*);
