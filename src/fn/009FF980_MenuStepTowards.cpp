// D3FN 009FF980 MenuStepTowards ret=r3 state=wip
// USqex03Menu slot 0x140 (menu, f1 = step, f2 = target, f3 = alternate, use alternate): 0x58 + step, held by fsel at
// the target (stepping up: past the target it becomes the target, or the alternate when asked; stepping down, at or
// below 0: below the target, or the alternate when asked, it becomes the target), stored back; 1 when the target is
// reached (not below it going up, not above it going down), else 0. Steps as the lifted code computes them.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_MenuStepTowards(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const double step = ctx->fpr[1], target = ctx->fpr[2];
    const double lim = (uint32_t)ctx->gpr[5] ? ctx->fpr[3] : target;
    const double v = ppud::adds((double)d3_rf<M>(s + 0x58), step);
    const double c = (double)d3_rf<M>(0x0008B6F0);
    double r;
    uint32_t done;
    if (step < c || step == c) {
        r = v - lim >= 0.0 ? v : target;
        done = r > target ? 0 : 1;
    } else {
        r = target - v >= 0.0 ? v : lim;
        done = r < target ? 0 : 1;
    }
    d3_wf<M>(s + 0x58, (float)r);
    ctx->fpr[1] = r;
    ctx->gpr[3] = done;
}
template void d3_MenuStepTowards<MemDirect>(ppu_context*);
template void d3_MenuStepTowards<MemOverlay>(ppu_context*);
