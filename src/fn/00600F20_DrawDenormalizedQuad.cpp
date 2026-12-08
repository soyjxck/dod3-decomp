// D3FN 00600F20 DrawDenormalizedQuad ret=none depth=2 state=wip
// DrawDenormalizedQuad (f1..f8 = X, Y, SizeX, SizeY, U, V, SizeU, SizeV, f9 = Z; target width/height and texture
// width/height as the 9th..12th arguments, words at the caller's entry + 0x74/7C/84/8C): four 32-byte vertices in the
// frame at 0x70 ({ x, y, z, 1 } then { u, v }), each moved to clip space: x = (x - GPixelCenterOffset (01991254)) * c1
// / width + c2, y = c0 - (y - offset) * c1 / height, u, v over the texture size (c0..c2 at 00600F10..18); then
// 008B4860 (0, 0, 4, 2, the declaration 0199BE58, 2, the vertices, 32). Float steps as the lifted code's.
// D3ALSO 008B4860
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_DrawDenormalizedQuad(ppu_context* ctx)
{
    using namespace ppud;
    const uint64_t entry = ctx->gpr[1];
    const uint32_t e = (uint32_t)entry, fr = (uint32_t)(entry - 0x110), v = fr + 0x70;
    const auto c = [](uint32_t k) { return (double)d3_rf<M>(0x00600F10u + 4u * k); };
    const double* f = ctx->fpr;
    const double x0 = f[1], y0 = f[2], x1 = adds(f[3], f[1]), y1 = adds(f[4], f[2]);
    const double u0 = f[5], v0 = f[6], u1 = adds(f[7], f[5]), v1 = adds(f[8], f[6]), z = f[9];
    const double px[4] = {x0, x1, x0, x1}, py[4] = {y0, y0, y1, y1}, pu[4] = {u0, u1, u0, u1}, pv[4] = {v0, v0, v1, v1};
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t at = v + i * 32u;
        d3_wf<M>(at, (float)px[i]);
        d3_wf<M>(at + 4, (float)py[i]);
        d3_wf<M>(at + 8, (float)z);
        M::w32(at + 0xC, 0x3F800000u);
        d3_wf<M>(at + 0x10, (float)pu[i]);
        d3_wf<M>(at + 0x14, (float)pv[i]);
    }
    const double one = c(0);
    const double iw = divs(one, single((double)M::r32(e + 0x74))), ih = divs(one, single((double)M::r32(e + 0x7C)));
    const double itw = divs(one, single((double)M::r32(e + 0x84))), ith = divs(one, single((double)M::r32(e + 0x8C)));
    const double c1 = c(1), c2 = c(2);
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t at = v + i * 32u;
        const double h = (double)d3_rf<M>(0x01991254);
        const double x = muls(subs((double)d3_rf<M>(at), h), c1), y = muls(subs((double)d3_rf<M>(at + 4), h), c1);
        d3_wf<M>(at + 0x10, (float)muls((double)d3_rf<M>(at + 0x10), itw));
        d3_wf<M>(at + 0x14, (float)muls((double)d3_rf<M>(at + 0x14), ith));
        d3_wf<M>(at, (float)madds(x, iw, c2));
        d3_wf<M>(at + 4, (float)fused(y, ih, one, true, true));
    }
    ctx->gpr[1] = fr;
    ctx->gpr[3] = 0;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = 4;
    ctx->gpr[6] = 2;
    ctx->gpr[7] = 0x0199BE58;
    ctx->gpr[8] = 2;
    ctx->gpr[9] = v;
    ctx->gpr[10] = 32;
    D3_CALL(M, ctx, 008B4860);
    ctx->gpr[1] = entry;
}
template void d3_DrawDenormalizedQuad<MemDirect>(ppu_context*);
template void d3_DrawDenormalizedQuad<MemOverlay>(ppu_context*);
