// D3FN 009D6B18 HudScale ret=f1 state=wip
// USqex03GameHUDBase (hud, value): value * the HUD's scale (0x40) * the constant at 009D6B0C, and with a canvas (0x4C)
// also * (the constant at 009D6B10 / the canvas's size at 0x214); in the original's order of single steps.
#include "cpu/decomp.h"

template <class M> void d3_HudScale(ppu_context* ctx)
{
    const uint32_t hud = (uint32_t)ctx->gpr[3];
    const uint32_t canvas = M::r32(hud + 0x4C);
    const float k = d3_rf<M>(0x009D6B0C);
    float r;
    if (canvas) {
        const float f = d3_rf<M>(0x009D6B10) / d3_rf<M>(canvas + 0x214);
        r = (float)(ctx->fpr[1] * (double)d3_rf<M>(hud + 0x40));
        r = r * k;
        r = r * f;
    } else {
        r = (float)(ctx->fpr[1] * (double)d3_rf<M>(hud + 0x40));
        r = r * k;
    }
    ctx->fpr[1] = (double)r;
}
template void d3_HudScale<MemDirect>(ppu_context*);
template void d3_HudScale<MemOverlay>(ppu_context*);
