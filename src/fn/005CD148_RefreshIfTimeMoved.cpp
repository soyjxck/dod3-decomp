// D3FN 005CD148 RefreshIfTimeMoved ret=none depth=2 state=wip
// (1 caller): with the game object at 0199B880, when its time (00645260) has moved past the one kept at 01A1CC80 by
// more than the constant at 005CD144: 005CBCB8, then the time kept anew. The difference as the lifted fsubs computes
// it.
// D3ALSO 00645260 005CBCB8
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_RefreshIfTimeMoved(ppu_context* ctx)
{
    const uint32_t g = M::r32(0x0199B880);
    if (!g) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = g;
    D3_CALL(M, ctx, 00645260);
    const double d = ppud::subs(ctx->fpr[1], (double)d3_rf<M>(0x01A1CC80));
    if (d < (double)d3_rf<M>(0x005CD144) || d == (double)d3_rf<M>(0x005CD144)) {
        ctx->gpr[1] = sp;
        return;
    }
    ctx->gpr[3] = 0x01A20000;
    D3_CALL(M, ctx, 005CBCB8);
    ctx->gpr[3] = M::r32(0x0199B880);
    D3_CALL(M, ctx, 00645260);
    ctx->gpr[1] = sp;
    d3_wf<M>(0x01A1CC80, (float)ctx->fpr[1]);
}
template void d3_RefreshIfTimeMoved<MemDirect>(ppu_context*);
template void d3_RefreshIfTimeMoved<MemOverlay>(ppu_context*);
