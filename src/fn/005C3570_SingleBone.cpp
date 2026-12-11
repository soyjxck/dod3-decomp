// D3FN 005C3570 SingleBone ret=r3 unused=f1,v2 depth=3
// USkelControlSingleBone::CalculateNewBoneTransforms: a bone's rotation set, or its place moved, in some space. A rotation
// added to the bone's own, and a place that is set, go to the lifted body.
//   the control: +9C flags (31 a move, 30 a rotation, 29 the move is added, 28 the rotation is added), +A0 the move, +AC +AD
//   their spaces, +B0 +C4 the names of the spaces' bones, +B8 the rotation
// f1 and v2 stay unused=: on a rotation, scratch of d3_matrix_quat's original (bone_atom.h) and of the place left out here.
#include "d3/bone_atom.h"
#include "d3/skel_bones.h"
D3_LIFTED_DECL(005C3570);

namespace {
// the space's atom: the component's own (space 0), else 00541380 works it out
template <class M>
inline void space_atom(ppu_context* ctx, uint32_t component, uint64_t bone, uint32_t space, uint32_t name, uint64_t sp, uint32_t out, V4* q, V4* t)
{
    if (space == 0) {
        *q = v4_ld<M>(component + 0x5C0);
        *t = v4_ld<M>(component + 0x5D0);
        return;
    }
    ctx->gpr[1] = sp - 0x640;
    ctx->gpr[3] = sp - 0x640 + out;
    ctx->gpr[4] = component;
    ctx->gpr[5] = bone;
    ctx->gpr[6] = space;
    ctx->gpr[7] = M::r64(name);
    D3_CALL(M, ctx, 00541380);
    ctx->gpr[1] = sp;
    const uint32_t at = (uint32_t)sp - 0x640 + out;
    *q = v4_ld<M>(at);
    *t = v4_ld<M>(at + 16);
}
// x y z of a place that need not be aligned to 16
template <class M> inline V4 three_floats(uint32_t ea)
{
    uint64_t a;
    uint32_t b;
    M::rd(ea, &a, 8);
    M::rd(ea + 8, &b, 4);
    return (V4)v4_swap((V4b)(V4u){(uint32_t)a, (uint32_t)(a >> 32), b, 0});
}
inline V4 low_half_swapped(V4 a) { return V4_SHUF(a, a, 2, 3, 0, 1); }
}  // namespace

template <class M> void d3_SingleBone(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], component = (uint32_t)ctx->gpr[5], out = (uint32_t)ctx->gpr[6];
    const uint64_t bone = ctx->gpr[4], sp = ctx->gpr[1];
    const uint32_t flags = M::r32(self + 0x9C);
    const bool rotate = flags >> 30 & 1, move = flags >> 31;
    if ((rotate && (flags >> 28 & 1)) || (move && !(flags >> 29 & 1))) {
        D3_LIFTED(M, ctx, 005C3570);
        return;
    }
    const uint32_t atom = M::r32(component + 0x250) + (uint32_t)bone * 32;
    V4 q = v4_ld<M>(atom), t = v4_ld<M>(atom + 16);
    if (rotate || move) {
        const D3QuatK k = D3QuatK::get<M>();
        if (rotate) {
            V4 sq, st;
            space_atom<M>(ctx, component, bone, M::r8(self + 0xAD), self + 0xC4, sp, 208, &sq, &st);
            // the space's rotation made 1 long, with the engine's one-step square root, and turned round
            const V4 half = v4_ld<M>(0x01A1CDF0), ones = v4_ld<M>(0x015FBED0);
            V4 d = sq * sq;
            d = d + low_half_swapped(d);
            d = d + V4_SHUF(d, d, 1, 2, 3, 0);
            const V4 e = v4_rsqrt(d);
            const V4 f = v4_madd(e, half - (d * half) * (e * e), e);
            const V4 n = v4_sel(v4_ld<M>(0x01A1CDB0), f * sq, (V4u)(d >= v4_ld<M>(0x01A1CDC0)));
            // the space's place is left out: only the scale of the result is used, which is 1 * (1 / 1)
            const V4 zero = {0, 0, 0, 0};
            const V4 place = v4_sel(zero, v4_sel(st, ones, k.w), k.w);
            V4 inv, inv_t;
            if (__builtin_fabsf(place[3]) > 0.0f) {
                inv = k.conj * n;
                const V4 over = v4_rcp(V4_SPLAT(place, 3));
                inv_t = v4_sel(v4_neg(d3_quat_mul(k, d3_quat_mul(k, inv, over * v4_andc(place, k.w)), n)), over, k.w);
            } else {
                inv = v4_ld<M>(0x01A17820);
                inv_t = v4_ld<M>(0x01A17830);
            }
            D3Turn u;
            u.get<M>(M::r32(self + 0xB8), M::r32(self + 0xBC), M::r32(self + 0xC0));
            const float m[3][3] = {{u.xx, u.xy, u.xz}, {u.yx, u.yy, -u.yz}, {-u.zx, u.zy, u.zz}};
            const V4 turn = d3_matrix_quat<M>(m, d3_rf<M>(0x005C34EC), d3_rf<M>(0x005C34E4), d3_rf<M>(0x005C34F0), d3_rf<M>(0x005C34E8));
            q = v4_fix(d3_quat_mul(k, inv, turn));
            t = v4_sel(t, v4_fix(v4_sel(three_floats<M>(0x01A0C494), ones, k.w) * inv_t), k.w);
        }
        if (move) {
            V4 sq, st;
            space_atom<M>(ctx, component, bone, M::r8(self + 0xAC), self + 0xB0, sp, 240, &sq, &st);
            V4 inv, inv_w;
            if (__builtin_fabsf(st[3]) > 0.0f) {
                inv = k.conj * sq;
                inv_w = v4_rcp(V4_SPLAT(st, 3));
            } else {
                inv = v4_ld<M>(0x01A17820);
                inv_w = V4_SPLAT(v4_ld<M>(0x01A17830), 3);
            }
            V4 v = inv_w * v4_andc(three_floats<M>(self + 0xA0), k.w);
            v = d3_quat_mul(k, d3_quat_mul(k, inv, v), k.conj * inv);
            t = v4_sel(t + v4_fix(v), t, k.w);
        }
    }

    const uint32_t at = M::r32(out + 4), num = at + 1, room = M::r32(out + 8);
    M::w32(out + 4, num);
    if ((int32_t)num > (int32_t)room) {
        ctx->gpr[1] = sp - 0x640;
        ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)num;
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)room;
        ctx->gpr[5] = 32;
        D3_CALL(M, ctx, 00010390);
        const uint32_t now = (uint32_t)ctx->gpr[3], data = M::r32(out);
        M::w32(out + 8, now);
        if (data | now) {
            ctx->gpr[3] = data;
            ctx->gpr[4] = now << 5;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(out, (uint32_t)ctx->gpr[3]);
        }
        ctx->gpr[1] = sp;
    }
    const uint32_t to = M::r32(out) + at * 32;
    if (to) {
        v4_st<M>(to, q);
        v4_st<M>(to + 16, t);
    }
    ctx->gpr[3] = to ? 0x10 : at << 5;      // as the original leaves it: its second block's offset, else the slot's
}
template void d3_SingleBone<MemDirect>(ppu_context*);
template void d3_SingleBone<MemOverlay>(ppu_context*);
