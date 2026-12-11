// D3FN 00418390 PortalMapPoint ret=none unused=f1,r3 depth=2
// (out, world, a, b) (2 callers, UAudioComponent slot 0x168 among them): the first volume of the world's list (0x394,
// count 0x398) that holds point a, and the one that holds b (004E1F54 (volume, point, extent 0) for each; point and
// extent go by value in r4..r7 as the original packs them, the fourth words being whatever its frame holds there). When
// both are found and differ, the first portal pair linking them (b's portals at 0x1F4, count 0x1F8, whose 0x1D4 is one
// of a's): out = a - that portal of a's location (0x54) + b's portal's location; otherwise out = a. PPC NaN steps.
// D3ALSO 004E1F54
#include "d3/ppc_fp.h"

template <class M> void d3_PortalMapPoint(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], w = (uint32_t)ctx->gpr[4], a = (uint32_t)ctx->gpr[5], b = (uint32_t)ctx->gpr[6];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0xE0);
    const uint32_t ax = M::r32(a), ay = M::r32(a + 4), az = M::r32(a + 8);
    const uint32_t zero = M::r32(0x0008B6F0);
    const auto holder = [&](uint32_t pt) {
        for (int32_t i = 0; i < (int32_t)M::r32(w + 0x398); i++) {
            const uint32_t v = M::r32(M::r32(w + 0x394) + (uint32_t)i * 4u);
            const uint32_t x = M::r32(pt), y = M::r32(pt + 4), z = M::r32(pt + 8);
            M::w32(sp + 0x38, x);
            M::w32(sp + 0x3C, y);
            M::w32(sp + 0x40, z);
            M::w32(sp + 0x48, zero);
            M::w32(sp + 0x4C, zero);
            M::w32(sp + 0x50, zero);
            ctx->fpr[1] = (double)d3_rf<M>(pt);
            ctx->fpr[2] = (double)d3_rf<M>(pt + 4);
            ctx->fpr[3] = (double)d3_rf<M>(pt + 8);
            ctx->gpr[1] = sp;
            ctx->gpr[3] = v;
            ctx->gpr[4] = M::r64(sp + 0x38);
            ctx->gpr[5] = M::r64(sp + 0x40);
            ctx->gpr[6] = M::r64(sp + 0x48);
            ctx->gpr[7] = M::r64(sp + 0x50);
            D3_CALL(M, ctx, 004E1F54);
            ctx->gpr[1] = entry;
            if ((int32_t)ctx->gpr[3]) return v;
        }
        return 0u;
    };
    const uint32_t va = holder(a);
    const uint32_t vb = holder(b);
    if (va && vb && vb != va)
        for (int32_t j = 0; j < (int32_t)M::r32(vb + 0x1F8); j++) {
            const uint32_t p = M::r32(M::r32(vb + 0x1F4) + (uint32_t)j * 4u);
            for (int32_t k = 0; k < (int32_t)M::r32(va + 0x1F8); k++) {
                const uint32_t q = M::r32(M::r32(va + 0x1F4) + (uint32_t)k * 4u);
                if (M::r32(p + 0x1D4) != q) continue;
                for (uint32_t c = 0; c < 12; c += 4)
                    d3_wf<M>(out + c, fp::Ppc::add(fp::Ppc::sub(d3_rf<M>(a + c), d3_rf<M>(q + 0x54 + c)), d3_rf<M>(p + 0x54 + c)));
                return;
            }
        }
    M::w32(out, ax);
    M::w32(out + 4, ay);
    M::w32(out + 8, az);
}
template void d3_PortalMapPoint<MemDirect>(ppu_context*);
template void d3_PortalMapPoint<MemOverlay>(ppu_context*);
