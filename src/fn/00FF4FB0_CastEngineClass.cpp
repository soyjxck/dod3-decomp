// D3FN 00FF4FB0 CastEngineClass ret=r3 depth=2 state=wip
// Cast<> (object) (1 caller) to the Engine class whose pointer is kept at 0199B03C: filled on first use by 004B3C88
// ('Engine', 01634960) and 004B3BDC; then d3/cast.h. 0 for no object.
// D3ALSO 004B3C88 004B3BDC
#include "d3/cast.h"

template <class M> void d3_CastEngineClass(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3];
    if (!o) {
        ctx->gpr[3] = 0;
        return;
    }
    uint32_t cls = M::r32(0x0199B03C);
    if (!cls) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = 0x01634960;
        D3_CALL(M, ctx, 004B3C88);
        M::w32(0x0199B03C, (uint32_t)ctx->gpr[3]);
        D3_CALL(M, ctx, 004B3BDC);
        ctx->gpr[1] = sp;
        cls = M::r32(0x0199B03C);
    }
    ctx->gpr[3] = d3cast::to<M>(o, cls);
}
template void d3_CastEngineClass<MemDirect>(ppu_context*);
template void d3_CastEngineClass<MemOverlay>(ppu_context*);
