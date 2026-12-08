// D3FN 008B3130 RhiSetViewport ret=none depth=2 state=wip
// RHISetViewport (x0, y0, -, x1, y1, f1 = min z, f2 = max z) (47 callers, render thread): the viewport kept (x0 at
// 01A2A5B4/C8, y0 at B8/CC, width at BC/D0, height at C0/D4, min z at 01A2A5C4, max z at 0199E758), then
// cellGcmSetViewport (00E20418: the context at 01AC3E38, the four as halfwords, min, max, scale { width * c0, height *
// c1, max - min, 0 } and offset { x0 + width * c0, y0 - height * c1, min, 0 } in the frame at 0x80 and 0x90; c0, c1 at
// 00359A34; the offset's address as the ninth argument at 0x70) and the scissor (00E1D4D0) from the kept words. Float
// steps as the lifted code's (fcfid of the zero-extended words).
// D3ALSO 00E20418 00E1D4D0
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_RhiSetViewport(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t x0 = (uint32_t)ctx->gpr[3], y0 = (uint32_t)ctx->gpr[4];
    const uint32_t w = (uint32_t)ctx->gpr[6] - x0, h = (uint32_t)ctx->gpr[7] - y0;
    M::w32(0x01A2A5B4, x0);
    M::w32(0x01A2A5C8, x0);
    M::w32(0x01A2A5B8, y0);
    M::w32(0x01A2A5BC, w);
    M::w32(0x01A2A5CC, y0);
    M::w32(0x01A2A5D0, w);
    M::w32(0x01A2A5C0, h);
    M::w32(0x01A2A5D4, h);
    d3_wf<M>(0x01A2A5C4, (float)ctx->fpr[1]);
    d3_wf<M>(0x0199E758, (float)ctx->fpr[2]);
    const uint64_t sp = ctx->gpr[1];
    const uint32_t f = (uint32_t)(sp - 0xE0);
    const double sx = muls(single((double)w), (double)d3_rf<M>(0x00359A34));
    const double sy = muls(single((double)h), (double)d3_rf<M>(0x00359A38));
    const double mx = (double)d3_rf<M>(0x0199E758), mn = (double)d3_rf<M>(0x01A2A5C4);
    d3_wf<M>(f + 0x80, (float)sx);
    d3_wf<M>(f + 0x84, (float)sy);
    d3_wf<M>(f + 0x88, (float)subs(mx, mn));
    M::w32(f + 0x8C, 0);
    d3_wf<M>(f + 0x90, (float)adds(single((double)x0), sx));
    d3_wf<M>(f + 0x94, (float)subs(single((double)y0), sy));
    d3_wf<M>(f + 0x98, d3_rf<M>(0x01A2A5C4));
    M::w32(f + 0x9C, 0);
    ctx->gpr[1] = f;
    ctx->gpr[3] = M::r32(0x01AC3E38);
    ctx->gpr[4] = x0 & 0xFFFF;
    ctx->gpr[5] = y0 & 0xFFFF;
    ctx->gpr[6] = w & 0xFFFF;
    ctx->gpr[7] = h & 0xFFFF;
    ctx->gpr[8] = 0x019A0000;   // (the float arguments' places, as the original leaves them)
    ctx->gpr[9] = 0x01A30000;
    ctx->gpr[10] = f + 0x80;
    ctx->gpr[11] = f + 0x90;
    M::w64(f + 0x70, f + 0x90);   // the ninth argument, in the parameter area
    ctx->fpr[1] = mn;
    ctx->fpr[2] = mx;
    D3_CALL(M, ctx, 00E20418);
    ctx->gpr[3] = M::r32(0x01AC3E38);
    ctx->gpr[4] = M::r32(0x01A2A5C8) & 0xFFFF;
    ctx->gpr[5] = M::r32(0x01A2A5CC) & 0xFFFF;
    ctx->gpr[6] = M::r32(0x01A2A5D0) & 0xFFFF;
    ctx->gpr[7] = M::r32(0x01A2A5D4) & 0xFFFF;
    D3_CALL(M, ctx, 00E1D4D0);
    ctx->gpr[1] = sp;
}
template void d3_RhiSetViewport<MemDirect>(ppu_context*);
template void d3_RhiSetViewport<MemOverlay>(ppu_context*);
