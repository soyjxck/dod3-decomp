// D3FN 005494C0 UpdateAttachments ret=r3 depth=3
// USkeletalMeshComponent::UpdateChildTransforms: every attached component gets the matrix (its place on the bone) * (the
// bone) * (the component's). MatchRefBone (004C32C4) is written in.
#include "d3/v4.h"
#include "d3/skel_bones.h"
#include <string.h>

namespace {
// What the original has in the saved vector registers while it calls others. The functions below save them on the stack,
// and some of those bytes end up in a render command: the scene's UpdatePrimitiveTransform (006B5810) copies 16 bytes of
// its frame of which only the first 4 (a pointer) were set. Nobody reads the other 12. They are kept as they were, so that
// a comparison of memory does not stumble over them. (v24 is not the function's.)
struct SavedVectors {
    ppu_context* ctx;
    uint8_t keep[12][16];
    bool set = false;

    void put(int r, V4u v)
    {
        const V4b b = v4_swap((V4b)v);
        memcpy(&ctx->vr[r], &b, 16);
    }
    void fixed()                            // the same for every attachment
    {
        if (set) return;
        set = true;
        memcpy(keep, &ctx->vr[20], sizeof keep);
        put(20, (V4u){0, 0, 0, 0});
        put(26, (V4u){0x00010203, 0x04050607, 0x00010203, 0x00010203});
        put(27, (V4u){0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF});
        put(28, (V4u){0x08090A0B, 0x08090A0B, 0x04050607, 0x00010203});
        put(29, (V4u){0x80000000, 0x80000000, 0x80000000, 0x80000000});
        put(30, (V4u){0x08090A0B, 0x00010203, 0x04050607, 0x00010203});
        put(31, (V4u){0x80000000, 0x80000000, 0x80000000, 0x80000000});
    }
    template <class M> void lvlx(int r, uint32_t ea)
    {
        uint8_t b[16] = {};
        M::rd(ea, b, 16 - (ea & 15));
        memcpy(&ctx->vr[r], b, 16);
    }
    void back()
    {
        if (set) memcpy(&ctx->vr[20], keep, sizeof keep);
    }
};
}  // namespace

template <class M> void d3_UpdateAttachments(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    const V4 zero = {0, 0, 0, 0};
    SavedVectors saved;
    saved.ctx = ctx;
    for (uint32_t i = 0; i < M::r32(self + 0x328); i++) {       // both the count and the list are read again: the calls may change them
        const uint32_t e = M::r32(self + 0x324) + i * 48;
        const uint32_t name = M::r32(e + 4), number = M::r32(e + 8);
        if (!name && !number) continue;
        const uint32_t mesh = M::r32(self + 0x1E4);
        if (!mesh) continue;
        const int32_t bone = d3_match_bone<M>(mesh, (uint64_t)name << 32 | number);
        if (bone == -1 || !M::r32(e) || bone >= (int32_t)M::r32(self + 0x254)) continue;

        float sx = d3_rf<M>(e + 0x24), sy = d3_rf<M>(e + 0x28), sz = d3_rf<M>(e + 0x2C);
        const bool no_scale = sx == 0 && sy == 0 && sz == 0;
        if (no_scale) sx = sy = sz = d3_rf<M>(0x005445D0);
        D3Turn t;
        t.get<M>(M::r32(e + 0x18), M::r32(e + 0x1C), M::r32(e + 0x20));
        V4 b[4];
        const uint32_t atom = M::r32(self + 0x250) + (uint32_t)bone * 32;
        const V4 bone_q = v4_ld<M>(atom), bone_t = v4_ld<M>(atom + 16);
        d3_atom_matrix(bone_q, bone_t, v4_ld<M>(0x015FBED0), (V4u)v4_ld<M>(0x01A57110), b);
        const V4 a0 = v4_madd(zero, b[3], v4_madd(v4_splat(sx * t.xz), b[2], v4_madd(v4_splat(t.xy * sx), b[1], v4_splat(t.xx * sx) * b[0])));
        const V4 a1 = v4_madd(zero, b[3], v4_madd(v4_splat(-(t.yz * sy)), b[2], v4_madd(v4_splat(t.yy * sy), b[1], v4_splat(t.yx * sy) * b[0])));
        const V4 a2 = v4_madd(zero, b[3], v4_madd(v4_splat(t.zz * sz), b[2], v4_madd(v4_splat(t.zy * sz), b[1], v4_splat(-(t.zx * sz)) * b[0])));
        const V4 a3 = v4_madd(v4_ldsplat<M>(0x005445D0), b[3],
                              v4_madd(v4_ldsplat<M>(e + 0x14), b[2], v4_madd(v4_ldsplat<M>(e + 0x10), b[1], v4_ldsplat<M>(e + 0xC) * b[0])));
        const V4 m0 = v4_ld<M>(self + 0x90), m1 = v4_ld<M>(self + 0xA0), m2 = v4_ld<M>(self + 0xB0), m3 = v4_ld<M>(self + 0xC0);
        const auto row = [&](V4 a) {
            return v4_fix(v4_madd(V4_SPLAT(a, 3), m3, v4_madd(V4_SPLAT(a, 2), m2, v4_madd(V4_SPLAT(a, 1), m1, V4_SPLAT(a, 0) * m0))));
        };
        saved.fixed();
        saved.put(25, (V4u)v4_fix(bone_q * (V4_SPLAT(bone_t, 3) * (bone_q + bone_q))));
        if (no_scale)
            for (int r = 21; r < 24; r++) saved.put(r, (V4u)v4_splat(sx));
        else {
            saved.lvlx<M>(23, e + 0x24);
            saved.lvlx<M>(22, e + 0x28);
            saved.lvlx<M>(21, e + 0x2C);
        }
        const uint32_t frame = (uint32_t)sp - 0x1B0;
        ctx->gpr[1] = sp - 0x1B0;
        v4_st<M>(frame + 0x80, row(a0));
        v4_st<M>(frame + 0x90, row(a1));
        v4_st<M>(frame + 0xA0, row(a2));
        v4_st<M>(frame + 0xB0, row(a3));

        const uint32_t comp = M::r32(e);
        if (comp && M::r32(self + 0x3A8) >> 1 & 1) {        // a skeletal mesh component follows in what it casts
            uint32_t cls = M::r32(0x01990DD4);
            if (!cls) {
                ctx->gpr[3] = 0x01634960;
                D3_CALL(M, ctx, 00166098);
                M::w32(0x01990DD4, (uint32_t)ctx->gpr[3]);
                D3_CALL(M, ctx, 00165FEC);
                cls = M::r32(0x01990DD4);
            }
            bool is = !cls;
            for (uint32_t c = is ? 0 : M::r32(comp + 0x34); c; c = M::r32(c + 0x40))
                if (c == cls) {
                    is = true;
                    break;
                }
            if (is) {
                ctx->gpr[3] = comp;
                ctx->gpr[4] = M::r32(self + 0x128) >> 27 & 1;
                d3_icall<M>(ctx, M::r32(M::r32(M::r32(comp) + 0x244)));
                ctx->gpr[3] = comp;
                ctx->gpr[4] = M::r32(self + 0x128) >> 26 & 1;
                d3_icall<M>(ctx, M::r32(M::r32(M::r32(comp) + 0x248)));
            }
        }
        ctx->gpr[3] = M::r32(e);
        ctx->gpr[4] = M::r32(self + 0x48);
        ctx->gpr[5] = M::r32(self + 0x4C);
        ctx->gpr[6] = frame + 0x80;
        ctx->gpr[7] = 0;
        D3_CALL(M, ctx, 002CE03C);
        ctx->gpr[1] = sp;
    }
    saved.back();
    ctx->gpr[3] = M::r32(self + 0x328);     // the original leaves the count its loop ended on
}
template void d3_UpdateAttachments<MemDirect>(ppu_context*);
template void d3_UpdateAttachments<MemOverlay>(ppu_context*);
