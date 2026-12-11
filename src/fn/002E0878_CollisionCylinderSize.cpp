// D3FN 002E0878 CollisionCylinderSize ret=none unused=f1,r3 depth=2
// (out, actor) (26 callers): out = (radius, radius, height): from the actor's collision component (0x188, 0x1DC /
// 0x1D8) when it is a UCylinderComponent (the class at 01990DE0, filled on first use by 00172058 ('Engine') and
// 00171EA8; d3/cast.h), else from the actor's slot 0x144 (actor, &radius, &height in this frame).
// D3ALSO 00172058 00171EA8
#include "d3/cast.h"

template <class M> void d3_CollisionCylinderSize(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], a = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xA0);
    const uint32_t c = M::r32(a + 0x188);
    bool cyl = false;
    if (c) {
        uint32_t cls = M::r32(0x01990DE0);
        if (!cls) {
            ctx->gpr[1] = fr;
            ctx->gpr[3] = 0x01634960;
            D3_CALL(M, ctx, 00172058);
            M::w32(0x01990DE0, (uint32_t)ctx->gpr[3]);
            D3_CALL(M, ctx, 00171EA8);
            ctx->gpr[1] = sp;
            cls = M::r32(0x01990DE0);
        }
        cyl = d3cast::to<M>(c, cls) != 0;
    }
    uint32_t r, h;
    if (cyl) {
        r = c + 0x1DC;
        h = c + 0x1D8;
    } else {
        const uint32_t code = M::r32(M::r32(M::r32(a) + 0x144));
        ctx->gpr[1] = fr;
        ctx->gpr[3] = a;
        ctx->gpr[4] = fr + 0x70;
        ctx->gpr[5] = fr + 0x74;
        ctx->gpr[6] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        r = fr + 0x70;
        h = fr + 0x74;
    }
    const float rv = d3_rf<M>(r), hv = d3_rf<M>(h);
    d3_wf<M>(out, rv);
    d3_wf<M>(out + 4, rv);
    d3_wf<M>(out + 8, hv);
}
template void d3_CollisionCylinderSize<MemDirect>(ppu_context*);
template void d3_CollisionCylinderSize<MemOverlay>(ppu_context*);
