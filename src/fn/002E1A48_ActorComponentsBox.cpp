// D3FN 002E1A48 ActorComponentsBox ret=r3,f1 depth=2
// AActor::GetComponentsBoundingBox (slot 0x1BC of AActor and 224 more classes) (&out box, actor, non-colliding too):
// an FBox in the frame at 0x70 (min, max, valid byte at 0x88) grows by each attached (0x50 0x80000000) primitive
// component (IsA the class at 01990DD4, registered on first use: 00166098 ('Engine'), 00165FEC) of the actor's list
// (0x3C, count 0x40) that collides (0x12C 0x10000000) or with non-colliding asked: its bounds (origin 0x5C, extent
// 0x68) as a box built at 0xA8 and copied to 0x8C (as memcpy does, 25 bytes), taken whole into an invalid box or by
// fsel min/max. Then 28 bytes of the frame box go to out (its padding bytes as the stack holds them, as there).
// As the original leaves them: r3 = the box's max y word; f1 = the last box's max x (fadds), or the max z of the last
// min/max merge after it, or f1 as it came in (or as the class calls left it) with no box built.
// D3ALSO 00166098 00165FEC
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_ActorComponentsBox(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t out = (uint32_t)ctx->gpr[3], actor = (uint32_t)ctx->gpr[4];
    const bool all = (uint32_t)ctx->gpr[5] != 0;
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0x120), acc = fr + 0x70, b2 = fr + 0x8C, tmp = fr + 0xA8;
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    for (uint32_t k = 0; k < 0x18; k += 4) M::w32(acc + k, 0);
    M::w8(acc + 0x18, 0);
    for (uint32_t i = 0; i < M::r32(actor + 0x40); i++) {
        const uint32_t c = M::r32(M::r32(actor + 0x3C) + i * 4u);
        if (!c) continue;
        uint32_t cls = M::r32(0x01990DD4);
        if (!cls) {
            ctx->gpr[1] = fr;
            ctx->gpr[3] = 0x01634960;
            D3_CALL(M, ctx, 00166098);
            M::w32(0x01990DD4, (uint32_t)ctx->gpr[3]);
            D3_CALL(M, ctx, 00165FEC);
            ctx->gpr[1] = sp;
            cls = M::r32(0x01990DD4);
        }
        if (cls) {
            uint32_t k = M::r32(c + 0x34);
            while (k && k != cls) k = M::r32(k + 0x40);
            if (!k) continue;
        }
        if (!(M::r32(c + 0x50) >> 31)) continue;
        if (!all && !(M::r32(c + 0x12C) >> 28 & 1)) continue;
        const double ox = f(c + 0x5C), ex = f(c + 0x68), oy = f(c + 0x60), ey = f(c + 0x6C);
        const double oz = f(c + 0x64), ez = f(c + 0x70);
        d3_wf<M>(tmp, (float)subs(ox, ex));
        d3_wf<M>(tmp + 4, (float)subs(oy, ey));
        d3_wf<M>(tmp + 8, (float)subs(oz, ez));
        const double mx = adds(ox, ex);
        ctx->fpr[1] = mx;
        d3_wf<M>(tmp + 0xC, (float)mx);
        d3_wf<M>(tmp + 0x10, (float)adds(oy, ey));
        d3_wf<M>(tmp + 0x14, (float)adds(oz, ez));
        const uint32_t w = M::r32(fr + 0xDC);   // the valid byte stored the original's way: a word with its top byte 1
        M::w8(fr + 0xDC, 1);
        M::w32(tmp + 0x18, (w & 0x00FFFFFFu) | 0x01000000u);
        M::move(b2, tmp, 25);
        if (!M::r8(acc + 0x18)) {
            if (M::r8(b2 + 0x18)) M::move(acc, b2, 25);
            continue;
        }
        if (!M::r8(b2 + 0x18)) continue;
        for (uint32_t k = 0; k < 12; k += 4) {
            const double a = f(acc + k), bb = f(b2 + k);
            d3_wf<M>(acc + k, (float)(subs(a, bb) >= 0.0 ? bb : a));
        }
        double r = 0;
        for (uint32_t k = 12; k < 24; k += 4) {
            const double a = f(acc + k), bb = f(b2 + k);
            r = subs(a, bb) >= 0.0 ? a : bb;
            d3_wf<M>(acc + k, (float)r);
        }
        ctx->fpr[1] = r;
    }
    M::move(out, acc, 28);
    ctx->gpr[3] = M::r32(acc + 0x10);
}
template void d3_ActorComponentsBox<MemDirect>(ppu_context*);
template void d3_ActorComponentsBox<MemOverlay>(ppu_context*);
