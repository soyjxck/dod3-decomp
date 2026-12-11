// D3FN 00A54B98 RenderStepAttached ret=r3,f1 depth=2
// ASqex03GameRender slot 0x3CC: for each 32-byte entry (0x1D4, count 0x1D8) with a pawn (4): unless bit 0x40000000
// of 0x1C8 -> 0x47C is set, a moving entry (flag 0x80000000 of 0x18) steps the pawn's 0x160 and 0x14C towards its
// targets (0x14, 0x10) by 1/0x1C of the gap, sets flag 0x40000 of 0x10C and stops once the 0x160 gap is under the
// double at 00A54B90; a still one goes on only with that flag. Then the pawn's 0x58 -> 0x1B8 gets its slot 0x24 with
// the pawn. Entries and pawns read again where the original reads them; steps as the lifted code computes them.
// r3 is left with the count read last (0x1D8) and f1 with the last x gap / new 0x14C / what the call left, as the
// original leaves them (a virtual slot: its callers are not all known).
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <math.h>
#include <string.h>

template <class M> void d3_RenderStepAttached(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const uint64_t kb = M::r64(0x00A54B90);
    double k;
    memcpy(&k, &kb, 8);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    for (int32_t i = 0;; i++) {
        const uint32_t n = M::r32(s + 0x1D8);
        if (i >= (int32_t)n) {
            ctx->gpr[3] = n;
            break;
        }
        const auto ent = [&] { return M::r32(s + 0x1D4) + (uint32_t)i * 32u; };
        const uint32_t e = ent(), p = M::r32(e + 4);
        if (!p) continue;
        if (!(M::r32(M::r32(s + 0x1C8) + 0x47C) >> 30 & 1)) {
            const double y0 = f(p + 0x160);
            const double dy = subs(f(e + 0x14), y0), dx = subs(f(e + 0x10), f(p + 0x14C));
            ctx->fpr[1] = dx;
            if (M::r32(e + 0x18) >> 31) {
                const double step = divs(dy, f(e + 0x1C));
                const double ady = fabs(dy);
                const bool far_ = ady > k || ady == k;
                d3_wf<M>(p + 0x160, (float)adds(y0, step));
                const uint32_t e2 = ent();
                const double sx = divs(dx, f(e2 + 0x1C));
                const uint32_t p2 = M::r32(e2 + 4);
                ctx->fpr[1] = adds(f(p2 + 0x14C), sx);
                d3_wf<M>(p2 + 0x14C, (float)ctx->fpr[1]);
                const uint32_t p3 = M::r32(ent() + 4);
                M::w32(p3 + 0x10C, M::r32(p3 + 0x10C) | 0x40000u);
                if (!far_) {
                    const uint32_t e4 = ent();
                    M::w32(e4 + 0x18, M::r32(e4 + 0x18) & 0x7FFFFFFFu);
                }
            } else if (!(M::r32(p + 0x10C) >> 18 & 1))
                continue;
        }
        const uint32_t o = M::r32(p + 0x58);
        if (!o) continue;
        const uint32_t t = M::r32(o + 0x1B8);
        const uint32_t code = M::r32(M::r32(M::r32(t) + 0x24));
        ctx->gpr[3] = t;
        ctx->gpr[4] = M::r32(ent() + 4);
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}
template void d3_RenderStepAttached<MemDirect>(ppu_context*);
template void d3_RenderStepAttached<MemOverlay>(ppu_context*);
