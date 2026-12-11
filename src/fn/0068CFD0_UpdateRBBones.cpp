// D3FN 0068CFD0 UpdateRBBones ret=none unused=r3,f1,v2 depth=3
// USkeletalMeshComponent::UpdateRBBonesFromSpaceBases: the physics bodies that follow the animation are moved to their
// bones. A body that is simulated, and has no spring to its bone, needs nothing: the original works its matrix out all
// the same, this does not.
// f1, v2 stay unused=: the original's are the last body's matrix scratch or its callees', which this does not work out.
#include "d3/bone_atom.h"
// D3ALSO 006791E0 00B680D0 00B683C8 00C751F8
D3_LIFTED_DECL(0068CFD0);

namespace {
enum : uint32_t {
    kOwner = 0x4C,          // USkeletalMeshComponent
    kMesh = 0x1E4,
    kPhysicsAsset = 0x230,
    kPhysicsInstance = 0x234,
    kSpaceBases = 0x250,    // count at 0x254
    kDrawBones = 0x378,
    kActor = 0x60,          // URB_BodyInstance
    kSprings = 0x6C,        // bits 31 and 30: springs to the bone; 25: to the base's body
};
struct M44 { V4 r[4]; };

// the bone's index by name: 004C32C4, USkeletalMesh's table of names
template <class M> inline int32_t find_bone(uint32_t mesh, uint64_t name)
{
    const uint32_t size = name ? M::r32(mesh + 0xF4) : 0;
    if (!size) return -1;
    const uint32_t h = M::r32(mesh + 0xF0), data = M::r32(mesh + 0xBC);
    for (uint32_t e = M::r32((h ? h : mesh + 0xEC) + ((uint32_t)(name >> 32) & (size - 1)) * 4); e != 0xFFFFFFFFu;) {
        const uint32_t el = data + e * 20;
        if (M::r64(el) == name) return el ? (int32_t)M::r32(el + 8) : -1;
        e = M::r32(el + 12);
    }
    return -1;
}

// The physics body behind a NxActor: isDynamic and readBodyFlag, which are two loads unless somebody changed them.
// What each vtable holds is looked up once, and only when it is asked for.
template <class M> struct Body {
    ppu_context* ctx;
    uint32_t vt = 0, inner_vt = 0;
    int8_t dynamic_known = -1, flag_known = -1;     // -1 not looked up, 0 another function, 1 the known one
    bool inner_known = false;
    void at(uint32_t actor)
    {
        const uint32_t v = M::r32(actor);
        if (v == vt) return;
        vt = v;
        dynamic_known = flag_known = -1;
    }
    uint32_t code(uint32_t slot) { return M::r32(M::r32(vt + slot)); }
    bool quick(uint32_t actor)                      // readBodyFlag is two loads
    {
        if (flag_known < 0) flag_known = code(0x170) == 0x00B683C8;
        const uint32_t inner = flag_known ? M::r32(actor + 0x20) : 0;
        if (!inner) return false;
        const uint32_t v = M::r32(inner);
        if (v != inner_vt) {
            inner_vt = v;
            inner_known = M::r32(M::r32(v + 0x78)) == 0x00C751F8;
        }
        return inner_known;
    }
    uint32_t call(uint32_t actor, uint32_t slot, uint32_t arg)
    {
        ctx->gpr[3] = actor;
        ctx->gpr[4] = arg;
        d3_icall<M>(ctx, code(slot));
        return (uint32_t)ctx->gpr[3];
    }
    bool dynamic(uint32_t actor)
    {
        if (dynamic_known < 0) dynamic_known = code(0x78) == 0x00B680D0;
        return dynamic_known ? M::r32(actor + 0x20) != 0 : call(actor, 0x78, 0) != 0;
    }
    bool flag(uint32_t actor, uint32_t bits)
    {
        if (quick(actor)) return (M::r32(M::r32(actor + 0x20) + 0x148) & bits) != 0;
        return call(actor, 0x170, bits) != 0;
    }
};

// The bone's matrix in the world: the atom's, times the component's. The three axes are made unit vectors.
template <class M> inline M44 body_matrix(uint32_t atom, uint32_t to_world)
{
    const V4 q = v4_ld<M>(atom), t = v4_ld<M>(atom + 16);
    const V4u wm = (V4u)v4_ld<M>(0x01A57110);
    const V4 s = V4_SPLAT(t, 3), w = V4_SPLAT(q, 3);
    const V4 q2 = s * (q + q);
    const V4 sq = q * q2;                                                   // xX yY zZ
    const V4 a = V4_SHUF(q, q, 0, 1, 0, 0) * V4_SHUF(q2, q2, 1, 2, 2, 0);   // xY yZ xZ
    const V4 b = V4_SHUF(q2, q2, 2, 0, 1, 0) * w;                           // wZ wX wY
    const V4 d = v4_andc(s - (V4_SHUF(sq, sq, 1, 0, 0, 0) + V4_SHUF(sq, sq, 2, 2, 1, 0)), wm);
    const V4 p = a + b, m = a - b;
    const V4 r0 = {d[0], p[0], m[2], d[3]}, r1 = {m[0], d[1], p[1], d[3]}, r2 = {p[2], m[1], d[2], d[3]};
    const V4 r3 = v4_sel(t, v4_ld<M>(0x015FBED0), wm);
    const V4 w0 = v4_ld<M>(to_world), w1 = v4_ld<M>(to_world + 16), w2 = v4_ld<M>(to_world + 32), w3 = v4_ld<M>(to_world + 48);
    const auto row = [&](V4 r) {
        return v4_madd(V4_SPLAT(r, 3), w3, v4_madd(V4_SPLAT(r, 2), w2, v4_madd(V4_SPLAT(r, 1), w1, V4_SPLAT(r, 0) * w0)));
    };
    M44 o = {{row(r0), row(r1), row(r2), v4_fix(row(r3))}};
    // the axes by columns, and the three lengths at once: 1 / sqrt, three steps, as written there
    const V4 ab = V4_SHUF(o.r[0], o.r[1], 0, 4, 1, 5), ab2 = V4_SHUF(o.r[0], o.r[1], 2, 6, 2, 6);
    const V4 x = V4_SHUF(ab, o.r[2], 0, 1, 4, 4), y = V4_SHUF(ab, o.r[2], 2, 3, 5, 5), z = V4_SHUF(ab2, o.r[2], 0, 1, 6, 6);
    const V4 len = v4_madd(z, z, v4_madd(x, x, y * y));
    const V4 one = v4_ldsplat<M>(0x0068CF68), half = v4_ldsplat<M>(0x0068CF6C), tiny = v4_ldsplat<M>(0x0068CF64);
    V4 e = v4_rsqrt(len);
    for (int i = 0; i < 3; i++) e = v4_madd(v4_nmsub(len * e, e, one), half * e, e);
    e = v4_sel(one, e, (V4u)(len - tiny >= (V4){0, 0, 0, 0}));
    const V4 ex = v4_fix(x * e), ey = v4_fix(y * e), ez = v4_fix(z * e);
    for (int i = 0; i < 3; i++) {
        const V4 f = v4_fix(o.r[i]);
        o.r[i] = (V4){ex[i], ey[i], ez[i], f[3]};
    }
    return o;
}

// M times the inverse of the matrix at `ea` (the base's body)
template <class M> inline M44 times_inverse(const M44& m, uint32_t ea, V4 one)
{
    const V4 zero = {0, 0, 0, 0};
    const auto lo = [](V4 a, V4 b) { return V4_SHUF(a, b, 0, 4, 2, 6); };       // 68CF70
    const auto hi = [](V4 a, V4 b) { return V4_SHUF(a, b, 1, 5, 3, 7); };       // 68CF80
    const auto front = [](V4 a, V4 b) { return V4_SHUF(a, b, 0, 1, 4, 5); };    // 68CF90
    const auto back = [](V4 a, V4 b) { return V4_SHUF(a, b, 2, 3, 6, 7); };     // 68CFA0
    const auto yxwz = [](V4 a) { return V4_SHUF(a, a, 1, 0, 3, 2); };           // 68CFB0
    const auto wzyx = [](V4 a) { return V4_SHUF(a, a, 3, 2, 1, 0); };           // 68CFC0
    const auto zwxy = [](V4 a) { return V4_SHUF(a, a, 2, 3, 0, 1); };           // vsldoi 8
    const V4 i0 = v4_ld<M>(ea), i1 = v4_ld<M>(ea + 16), i2 = v4_ld<M>(ea + 32), i3 = v4_ld<M>(ea + 48);
    V4 v6, v7, v8, v9, v10, v12, v13, v14, v15, v16, v17, v18, v19, v0, v1;
    v12 = hi(i0, i1);
    v6 = lo(i0, i1);
    v7 = lo(i2, i3);
    v8 = hi(i2, i3);
    v10 = back(v6, v7);
    v9 = back(v8, v12);
    v8 = front(v8, v12);
    v0 = v4_madd(v10, v9, zero);
    v6 = front(v6, v7);
    v14 = v4_madd(v8, v10, zero);
    v15 = zwxy(v8);
    v10 = zwxy(v10);
    v15 = v4_madd(v15, v9, zero);
    v16 = yxwz(v0);
    v0 = wzyx(v0);
    v19 = v4_madd(v6, v10, zero);
    v17 = v4_nmsub(v8, v16, zero);
    v18 = yxwz(v14);
    v14 = wzyx(v14);
    v16 = v4_nmsub(v6, v16, zero);
    v13 = yxwz(v15);
    v15 = wzyx(v15);
    v7 = v4_madd(v8, v0, v17);
    v0 = v4_madd(v6, v0, v16);
    v16 = v4_madd(v6, v13, zero);
    v17 = v4_madd(v6, v18, zero);
    v7 = v4_madd(v9, v18, v7);
    v18 = v4_madd(v6, v8, zero);
    v16 = v4_nmsub(v6, v15, v16);
    v0 = zwxy(v0);
    v7 = v4_nmsub(v9, v14, v7);
    v14 = v4_nmsub(v6, v14, v17);
    v16 = zwxy(v16);
    v17 = yxwz(v18);
    v18 = wzyx(v18);
    v16 = v4_nmsub(v9, v17, v16);
    v7 = v4_madd(v10, v13, v7);
    v13 = v4_madd(v6, v9, zero);
    v14 = zwxy(v14);
    v14 = v4_madd(v10, v17, v14);
    v16 = v4_madd(v9, v18, v16);
    v7 = v4_nmsub(v10, v15, v7);
    v15 = yxwz(v13);
    v13 = wzyx(v13);
    v12 = yxwz(v19);
    v0 = v4_nmsub(v10, v15, v0);
    v1 = wzyx(v19);
    v6 = v4_madd(v6, v7, zero);
    v0 = v4_madd(v10, v13, v0);
    v10 = v4_nmsub(v10, v18, v14);
    v14 = v4_madd(v8, v15, v16);
    const V4 sum = (V4_SPLAT(v6, 0) + V4_SPLAT(v6, 1)) + (V4_SPLAT(v6, 2) + V4_SPLAT(v6, 3));
    v0 = v4_madd(v9, v12, v0);
    v10 = v4_nmsub(v8, v12, v10);
    v12 = v4_nmsub(v8, v13, v14);
    v9 = v4_nmsub(v9, v1, v0);
    v8 = v4_madd(v8, v1, v10);
    const V4 guess = v4_rcp(sum);
    V4 inv = v4_madd(v4_nmsub(sum, guess, one), guess, guess);
    inv = v4_sel(guess, inv, (V4u)(inv == inv));
    v7 = v4_madd(v7, inv, zero);
    v9 = v4_madd(v9, inv, zero);
    v12 = v4_madd(v12, inv, zero);
    v6 = v4_madd(v8, inv, zero);
    M44 o;
    for (int i = 0; i < 4; i++)
        o.r[i] = v4_fix(v4_madd(V4_SPLAT(m.r[i], 3), v6,
                                v4_madd(V4_SPLAT(m.r[i], 2), v12, v4_madd(V4_SPLAT(m.r[i], 1), v9, V4_SPLAT(m.r[i], 0) * v7))));
    return o;
}
}  // namespace

template <class M> void d3_UpdateRBBones(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], to_world = (uint32_t)ctx->gpr[4];
    const uint32_t update_all = (uint32_t)ctx->gpr[5], teleport = (uint32_t)ctx->gpr[6];
    for (int i = 0; i < 4; i++) {
        const V4u m = (V4u)v4_ld<M>(to_world + i * 16) & 0x7F800000u;
        if (v4_bits((V4u)(m == (V4u){0x7F800000u, 0x7F800000u, 0x7F800000u, 0x7F800000u}))) return;     // a NaN, or infinite
    }
    if (M::r32(self + kDrawBones)) {        // lines drawn for the bones
        D3_LIFTED(M, ctx, 0068CFD0);
        return;
    }
    if (!M::r32(self + kPhysicsAsset) || !M::r32(self + kPhysicsInstance) || !M::r32(self + kMesh)) return;
    const uint64_t sp = ctx->gpr[1];
    const uint64_t frame = sp - 0x2A0;
    const uint32_t spring_at = (uint32_t)frame + 176, pose_at = (uint32_t)frame + 312, now_at = (uint32_t)frame + 360;
    ctx->gpr[1] = frame;
    Body<M> body{ctx};
    for (uint32_t i = 0;; i++) {
        const uint32_t instances = M::r32(self + kPhysicsInstance);
        if ((int32_t)i >= (int32_t)M::r32(instances + 0x48)) break;
        const uint32_t inst = M::r32(M::r32(instances + 0x44) + i * 4);
        const uint32_t actor = M::r32(inst + kActor);
        if (!actor) continue;
        body.at(actor);
        if (!body.dynamic(actor) || body.flag(actor, 126)) continue;
        // most bodies: simulated, with no spring. Nothing below would change anything.
        if (body.quick(actor) && !update_all && !body.flag(actor, 128) && M::r32(inst + kSprings) < 0x40000000u) continue;
        const uint32_t setup = M::r32(M::r32(M::r32(self + kPhysicsAsset) + 0x3C) + i * 4);
        const uint64_t name = (uint64_t)M::r32(setup + 0x84) << 32 | M::r32(setup + 0x88);
        const int32_t bone = find_bone<M>(M::r32(self + kMesh), name);
        if (bone == -1 || bone >= (int32_t)M::r32(self + kSpaceBases + 4)) continue;
        const bool follows = body.flag(actor, 128) || update_all;
        const M44 m = body_matrix<M>(M::r32(self + kSpaceBases) + (uint32_t)bone * 32, to_world);
        if (follows) {
            const float scale = d3_rf<M>(0x005E67E0);
            float p[12];                    // the physics engine's: by columns, then the place
            for (int c = 0; c < 3; c++)
                for (int r = 0; r < 3; r++) p[c * 3 + r] = m.r[r][c];
            for (int c = 0; c < 3; c++) p[9 + c] = m.r[3][c] * scale;
            for (int k = 0; k < 12; k++) d3_wf<M>(pose_at + k * 4, p[k]);
            ctx->gpr[3] = now_at;
            ctx->gpr[4] = actor;
            d3_icall<M>(ctx, M::r32(M::r32(body.vt + 0x28)));
            float d = __builtin_fmaf(p[0] * p[4], p[8], p[1] * p[5] * p[6]);
            d = __builtin_fmaf(p[2] * p[3], p[7], d);
            d = -__builtin_fmaf(p[2] * p[4], p[6], -d);
            d = -__builtin_fmaf(p[1] * p[3], p[8], -d);
            d = -__builtin_fmaf(p[0] * p[5], p[7], -d);
            const float tiny = d3_rf<M>(0x0068CF64);
            if (d > tiny) {
                bool moved = false;
                for (int k = 0; k < 12 && !moved; k++) moved = __builtin_fabsf(p[k] - d3_rf<M>(now_at + k * 4)) > tiny;
                if (moved) {
                    const bool set = !body.flag(actor, 128) || teleport;
                    ctx->gpr[3] = actor;
                    ctx->gpr[4] = pose_at;
                    d3_icall<M>(ctx, M::r32(M::r32(body.vt + (set ? 0x18 : 0x38))));
                }
            }
        }
        if (body.flag(actor, 128)) continue;
        const uint32_t springs = M::r32(inst + kSprings);
        if (springs < 0x40000000u) continue;
        M44 to = m;
        if (springs >> 25 & 1)
            if (const uint32_t owner = M::r32(self + kOwner))
                if (const uint32_t base = M::r32(owner + 0x9C))
                    if (const uint32_t at = M::r32(base + 0x188)) to = times_inverse<M>(m, at + 0x90, v4_ldsplat<M>(0x0068CF68));
        for (int r = 0; r < 4; r++) v4_st<M>(spring_at + r * 16, to.r[r]);
        ctx->gpr[3] = inst;
        ctx->gpr[4] = spring_at;
        ctx->gpr[5] = teleport;
        D3_CALL(M, ctx, 006791E0);
    }
    ctx->gpr[1] = sp;
}
template void d3_UpdateRBBones<MemDirect>(ppu_context*);
template void d3_UpdateRBBones<MemOverlay>(ppu_context*);
