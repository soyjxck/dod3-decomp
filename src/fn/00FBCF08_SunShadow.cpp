// D3FN 00FBCF08 SunShadow ret=r3 unused=f1,v2 depth=4
// A light far away (the sun) describes the shadow it makes of an object with these bounds (r4) for 007684F0: the light's
// direction as a matrix, scaled to the object's size.
//
// The matrix depends on nothing but the direction, and some fifty objects a frame ask for the same one: the last one is kept.
// f1: scratch of 007684F0's lifted body (its native leaves another); not matched (Mac's liveness pass to prove unused)
#include "d3/shadow_fit.h"

namespace {
struct Kept {
    uint32_t dir[3];
    bool full;
    V4 row[4];
};
thread_local Kept s_kept;
}  // namespace

template <class M> void d3_SunShadow(ppu_context* ctx)
{
    using namespace shadow_fit;
    const uint32_t light = (uint32_t)ctx->gpr[3], bounds = (uint32_t)ctx->gpr[4], out = (uint32_t)ctx->gpr[5], k = 0x00FBCEB0;
    const uint64_t sp = ctx->gpr[1], frame = sp - 0x190;
    const uint32_t f = (uint32_t)frame;
    ctx->gpr[1] = frame;
    for (int i = 0; i < 12; i += 4) d3_wf<M>(f + 0x110 + i, -d3_rf<M>(bounds + i));

    float x = d3_rf<M>(light + 0x38), y = d3_rf<M>(light + 0x48), z = d3_rf<M>(light + 0x58);
    const float one = d3_rf<M>(k), tiny = d3_rf<M>(k + 4), half = d3_rf<M>(k + 8), two = d3_rf<M>(k + 12);
    const float m = __builtin_fmaf(z, z, __builtin_fmaf(x, x, y * y));
    if (!(m == one)) {
        float g = 1.0f / __builtin_sqrtf(m);
        for (int i = 0; i < 3; i++) {
            const float a = m * g, b = half * g;
            g = __builtin_fmaf(nmsub1(a, g, one), b, g);
        }
        const bool gone = tiny > m;
        x = gone ? 0.0f : x * g, y = gone ? 0.0f : y * g, z = gone ? 0.0f : z * g;
    }
    d3_wf<M>(f + 296, x), d3_wf<M>(f + 300, y), d3_wf<M>(f + 304, z);
    const uint32_t key[3] = { M::r32(f + 296), M::r32(f + 300), M::r32(f + 304) };
    V4 row[4];
    if (!M::overlay && s_kept.full && memcmp(key, s_kept.dir, 12) == 0) memcpy(row, s_kept.row, sizeof row);
    else {
        ctx->gpr[3] = frame + 320, ctx->gpr[4] = frame + 296;
        D3_CALL(M, ctx, 0008D928);
        for (int i = 0; i < 12; i += 4) M::w32(f + 284 + i, M::r32(f + 320 + i));
        ctx->gpr[3] = frame + 208, ctx->gpr[4] = frame + 284;
        D3_CALL(M, ctx, 00F1A910);
        for (int i = 0; i < 4; i++) row[i] = v4_ld<M>(f + 208 + i * 16);
        if (!M::overlay) {
            memcpy(s_kept.dir, key, 12);
            memcpy(s_kept.row, row, sizeof row);
            s_kept.full = true;
        }
    }

    const float radius = d3_rf<M>(bounds + 24), r = inverse(two, radius);
    const V4 s0 = v4_ld<M>(k + 16), s3 = v4_ld<M>(k + 64), s1 = {0, r, 0, 0}, s2 = {0, 0, r, 0}, minus = v4_ld<M>(0x01A57100);
    for (int i = 0; i < 4; i++)
        v4_st<M>(f + 144 + i * 16, v4_fix(v4_madd(V4_SPLAT(row[i], 3), s3, v4_madd(V4_SPLAT(row[i], 2), s2,
                                   v4_madd(V4_SPLAT(row[i], 1), s1, v4_madd(V4_SPLAT(row[i], 0), s0, minus))))));
    M::w32(f + 0x134, 0x3F800000), M::w32(f + 0x138, 0), M::w32(f + 0x13C, 0);              // the light's axis
    for (int i = 0; i < 12; i += 4) M::w32(f + 0x14C + i, 0), d3_wf<M>(f + 0x158 + i, d3_rf<M>(bounds + 12 + i));
    d3_wf<M>(f + 356, radius);
    M::w32(f + 0x80, 0), M::w32(f + 0x84, 0), M::w32(f + 0x88, 0), M::w32(f + 0x8C, 0x3F800000);
    ctx->fpr[1] = d3_rf<M>(k + 0x50), ctx->fpr[2] = d3_rf<M>(k + 0x54);
    M::w64(f + 0x70, 1);
    ctx->gpr[3] = out, ctx->gpr[4] = frame + 272, ctx->gpr[5] = frame + 144, ctx->gpr[6] = frame + 308, ctx->gpr[7] = frame + 332, ctx->gpr[8] = frame + 128;
    D3_CALL(M, ctx, 007684F0);
    ctx->gpr[1] = sp;
}
template void d3_SunShadow<MemDirect>(ppu_context*);
template void d3_SunShadow<MemOverlay>(ppu_context*);
