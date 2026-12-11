// D3FN 009D5B88 StickDirections ret=f1
// (slot 0x160 of vtable 0173AC28) (input): with a player (0x340) whose bit 0x40000 of 0x480 is set, the four raw axes
// (0x14C, 0x144, 0x148, 0x154) that differ from the constant at 009D5B68 are scaled by the double at 009D5B70 into
// 0x290..0x29C, clamped to [-1, 1] by the constants at 009D5B78 / 009D5B7C (stored as -1.0 / 1.0). Then always: each
// axis is held between its limits (0x2C0/0x2D0, 0x2C4/0x2D4, 0x2B8/0x2C8, 0x2BC/0x2CC) by fsel steps, |x| + |y| and
// the right pair's sum go to 0x2D8 / 0x2DC (1.0 when above the 1 constant), and eight direction bytes (0x270..0x277)
// are set from the thresholds at 009D5B80 / 009D5B84. Compares and steps as the original's (NaNs included).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <math.h>
#include <string.h>

template <class M> void d3_StickDirections(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const auto sel = [](double t, double a, double b) { return t >= 0.0 ? a : b; };
    const uint32_t p = M::r32(s + 0x340);
    if (p && (M::r32(p + 0x480) >> 18 & 1)) {
        const double zero = f(0x009D5B68), lo = f(0x009D5B78), hi = f(0x009D5B7C);
        const uint64_t db = M::r64(0x009D5B70);
        double scale;
        memcpy(&scale, &db, 8);
        static const uint32_t kAxis[4][2] = { { 0x14C, 0x290 }, { 0x144, 0x294 }, { 0x148, 0x298 }, { 0x154, 0x29C } };
        for (const auto& a : kAxis) {
            const double v = f(s + a[0]);
            if (v == zero) continue;
            double r = muls(v, scale);
            d3_wf<M>(s + a[1], (float)r);
            if (!(r > lo || r == lo)) {
                r = lo;
                M::w32(s + a[1], 0xBF800000u);
            }
            if (!(r < hi || r == hi)) M::w32(s + a[1], 0x3F800000u);
        }
    }
    const double x0 = f(s + 0x290), y0 = f(s + 0x294), x1 = f(s + 0x298), y1 = f(s + 0x29C);
    const double ax = sel(x0 - f(s + 0x2C0), f(s + 0x2C0), x0);
    const double ay = sel(y0 - f(s + 0x2C4), f(s + 0x2C4), y0);
    const double bx = sel(x1 - f(s + 0x2B8), f(s + 0x2B8), x1);
    const double by = sel(y1 - f(s + 0x2BC), f(s + 0x2BC), y1);
    const double lx = sel(x0 - f(s + 0x2D0), ax, f(s + 0x2D0));
    const double ly = sel(y0 - f(s + 0x2D4), ay, f(s + 0x2D4));
    const double rx = sel(x1 - f(s + 0x2C8), bx, f(s + 0x2C8));
    const double ry = sel(y1 - f(s + 0x2CC), by, f(s + 0x2CC));
    d3_wf<M>(s + 0x290, (float)lx);
    d3_wf<M>(s + 0x294, (float)ly);
    d3_wf<M>(s + 0x298, (float)rx);
    const double right = adds(rx, ry), left = adds(fabs(lx), fabs(ly));
    d3_wf<M>(s + 0x29C, (float)ry);
    d3_wf<M>(s + 0x2DC, (float)right);
    d3_wf<M>(s + 0x2D8, (float)left);
    const double one = f(0x009D5B7C);
    if (!(left < one || left == one)) M::w32(s + 0x2D8, 0x3F800000u);
    if (right > one) M::w32(s + 0x2DC, 0x3F800000u);
    const double t1 = f(0x009D5B80), t2 = f(0x009D5B84);
    M::w8(s + 0x270, ly < t1 ? 0 : 1);
    M::w8(s + 0x271, ly > t2 ? 0 : 1);
    M::w8(s + 0x272, lx > t2 ? 0 : 1);
    M::w8(s + 0x273, lx < t1 ? 0 : 1);
    M::w8(s + 0x274, ry < t1 ? 0 : 1);
    M::w8(s + 0x275, ry > t2 ? 0 : 1);
    M::w8(s + 0x276, rx > t2 ? 0 : 1);
    M::w8(s + 0x277, rx < t1 ? 0 : 1);
    ctx->fpr[1] = ry;   // f1 = the right y held between its limits, as the original leaves it
}
template void d3_StickDirections<MemDirect>(ppu_context*);
template void d3_StickDirections<MemOverlay>(ppu_context*);
