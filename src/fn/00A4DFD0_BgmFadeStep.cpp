// D3FN 00A4DFD0 BgmFadeStep ret=r3,f1
// USqex03GameBGMManager slot 0x148 (manager, f1 = time): nothing while the word at 019A712C is set. By state (byte
// 0xA5): 0 sets the level (0xBC) to 1.0; 1 and 2 advance the fade time (0xB8 += time * the constant at 009D6B0C,
// stopping at the length 0xB4, where flag 0x04000000 of 0x70 is cleared) and set the level to time / length (1: fade
// in) or the constant at 009D6B10 less it (2: fade out); 1, 2 and 3 set bit 2 of the flags at 01A15C44. Then flag
// 0x02000000 of 0x70 sets bit 1 there, bit 1 sets bit 2, and with bit 2 the volume at 019912B0 = the owner's (0x54)
// 0x4B4 -> 0x5C times its 0x2BB0 times the level. Steps as the lifted code computes them. r3 and f1 as the original
// leaves them (a virtual slot): with the volume set, 01990000 and the volume; else the manager and, for states 1
// and 2, the level stored, otherwise the f1 it was given.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_BgmFadeStep(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t m = (uint32_t)ctx->gpr[3];
    if (M::r32(0x019A712C)) return;
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const auto flag = [](uint32_t bit) { M::w32(0x01A15C44, M::r32(0x01A15C44) | bit); };
    const uint32_t st = M::r8(m + 0xA5);
    if (st == 0)
        M::w32(m + 0xBC, 0x3F800000u);
    else if (st == 1 || st == 2) {
        double t = madds(ctx->fpr[1], f(0x009D6B0C), f(m + 0xB8));
        const double len = f(m + 0xB4);
        d3_wf<M>(m + 0xB8, (float)t);
        if (!(t < len)) {
            d3_wf<M>(m + 0xB8, (float)len);
            M::w32(m + 0x70, M::r32(m + 0x70) & ~0x04000000u);
            t = len;
        }
        double v = divs(t, len);
        if (st == 2) v = subs(f(0x009D6B10), v);
        flag(2);
        d3_wf<M>(m + 0xBC, (float)v);
        ctx->fpr[1] = v;
    } else if (st == 3)
        flag(2);
    if (M::r32(m + 0x70) >> 25 & 1) flag(1);
    uint32_t w = M::r32(0x01A15C44);
    if (w & 1) {
        w |= 2;
        M::w32(0x01A15C44, w);
    }
    if (!(w & 2)) return;
    const uint32_t o = M::r32(m + 0x54);
    const double lv = f(m + 0xBC);
    const double vol = muls(muls(f(M::r32(o + 0x4B4) + 0x5C), f(o + 0x2BB0)), lv);
    d3_wf<M>(0x019912B0, (float)vol);
    ctx->fpr[1] = vol;
    ctx->gpr[3] = 0x01990000u;
}
template void d3_BgmFadeStep<MemDirect>(ppu_context*);
template void d3_BgmFadeStep<MemOverlay>(ppu_context*);
