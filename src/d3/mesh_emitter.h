// Emitters whose particles are meshes (Unreal Engine 3's FParticleMeshEmitterInstance):
//   0072BD78  UpdateBoundingBox (slot 0x48)
//   0072B710  Tick (slot 0x20): the meshes' rotation, and the base class's steps (emitter_tick.h) in between
// A particle's rotation payload, at the offset in inst + 0x154: rotation, rate, base rate (three floats each).
#pragma once
#include "d3/emitter_tick.h"

namespace w3am {
using d3em::bit;

enum : uint32_t {
    kBoxConst = 0x0072BD60,     // 1, 262144, -262144, 0.5, 2 pi, 1 / (2 pi)
    kMinusZero = 0x01A57100,
    kTickConst = 0x00238400,    // the least square of a length, 0, 0.5, 1
};

// FBox::TransformBy (00104450) for a valid box, as in 00725AB8_UpdateBoundingBox.cpp
#if D3P_X86
inline d3p_v4 vmin(d3p_v4 a, d3p_v4 b) { return _mm_or_ps(_mm_min_ps(a, b), _mm_min_ps(b, a)); }
inline d3p_v4 vmax(d3p_v4 a, d3p_v4 b) { return _mm_and_ps(_mm_max_ps(a, b), _mm_max_ps(b, a)); }
#else
inline d3p_v4 vmin(d3p_v4 a, d3p_v4 b) { D3P_EACH(a.f[i] == b.f[i] ? (signbit(a.f[i]) ? a.f[i] : b.f[i]) : a.f[i] < b.f[i] ? a.f[i] : b.f[i]); }
inline d3p_v4 vmax(d3p_v4 a, d3p_v4 b) { D3P_EACH(a.f[i] == b.f[i] ? (signbit(a.f[i]) ? b.f[i] : a.f[i]) : a.f[i] > b.f[i] ? a.f[i] : b.f[i]); }
#endif
template <class M> inline void transform_box(d3p_v4& lo, d3p_v4& hi, uint32_t matrix)
{
    const d3p_v4 base = d3p_ld4<M>(kMinusZero);
    const d3p_v4 r0 = d3p_ld4<M>(matrix), r1 = d3p_ld4<M>(matrix + 16), r2 = d3p_ld4<M>(matrix + 32), r3 = d3p_ld4<M>(matrix + 48);
    const d3p_v4 x0 = d3p_madd(d3p_splat<0>(lo), r0, base), x1 = d3p_madd(d3p_splat<0>(hi), r0, base);
    const d3p_v4 y0 = d3p_splat<1>(lo), y1 = d3p_splat<1>(hi), z0 = d3p_splat<2>(lo), z1 = d3p_splat<2>(hi);
    d3p_v4 mn = d3p_zero(), mx = mn;
    for (int k = 0; k < 4; k++) {
        const d3p_v4 xy = d3p_madd(k & 2 ? y1 : y0, r1, k & 1 ? x1 : x0);
        const d3p_v4 a = d3p_add(d3p_madd(z0, r2, xy), r3), b = d3p_add(d3p_madd(z1, r2, xy), r3);
        mn = k ? vmin(mn, vmin(a, b)) : vmin(a, b);
        mx = k ? vmax(mx, vmax(a, b)) : vmax(a, b);
    }
    lo = mn;
    hi = mx;
}

// 0072BD78
template <class M> inline void update_box(uint32_t inst, float dt1)
{
    const uint32_t comp = M::r32(inst + kInstComponent);
    if (!comp) return;
    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    if (count <= 0) return;
    const uint32_t flags = M::r32(comp + 0x224);
    bool box = false;
    if (!bit(flags, 22) && !bit(flags, 18))
        if (const uint32_t sys = M::r32(comp + 0x1D8)) box = !bit(M::r32(sys + 0x64), 28);
    d3p_v4 scale = d3p_set1(d3_rf<M>(kBoxConst)), half = d3p_zero();
    if (box) {                          // (only the box takes these)
        if (!M::r32(inst + 0x158)) scale = d3p_mul(d3p_ld3<M>(comp + 0x1BC), d3p_set1(d3_rf<M>(comp + 0x1B8)));
        if (const uint32_t owner = M::r32(comp + 0x4C))
            if (!bit(M::r32(comp + 0x12C), 6))
                scale = d3p_mul(d3p_mul(d3p_ld3<M>(owner + 0x70), d3p_set1(d3_rf<M>(owner + 0x6C))), scale);
        if (const uint32_t mesh = M::r32(M::r32(inst + 0x148) + 0x44)) {
            const d3p_v4 origin = d3p_ld3<M>(mesh + 0xC8), extent = d3p_ld3<M>(mesh + 0xD4);
            half = d3p_mul(d3p_sub(d3p_add(origin, extent), d3p_sub(origin, extent)), d3p_set1(d3_rf<M>(kBoxConst + 12)));
        }
        M::fill(inst + kInstBox, 0, 25);
    }
    d3p_v4 lo = d3p_set1(d3_rf<M>(kBoxConst + 4)), hi = d3p_set1(d3_rf<M>(kBoxConst + 8));
    const uint32_t indices = M::r32(inst + kInstIndices), stride = M::r32(inst + kInstStride), data = M::r32(inst + kInstData);
    const d3p_v4 dt = d3p_set1(dt1);
    const float two_pi = d3_rf<M>(kBoxConst + 16), by_two_pi = d3_rf<M>(kBoxConst + 20);
    for (int32_t i = 0; i < count; i++) {
        const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
        d3p_v4 pos = d3p_ld3<M>(p + kPLocation);
        d3p_st3<M>(p + kPOldLocation, pos);
        const uint32_t state = M::r32(p + kPFlags);
        float rot = d3_rf<M>(p + kPRotation);
        if (!(state & 1)) {
            if (!(state & 4)) pos = d3p_madds(d3p_ld3<M>(p + kPVelocity), dt, pos);
            if (!(state & 8)) rot = d3p_fmadds(d3_rf<M>(p + kPRotationRate), dt1, rot);
        }
        const float x = rot * by_two_pi;
        rot = (x - (truncf(x) + 0.0f)) * two_pi;
        d3p_v4 size = d3p_zero();
        if (box) size = d3p_mul(half, d3p_ld3<M>(p + kPSize));
        d3p_st3<M>(p + kPLocation, pos);
        d3_wf<M>(p + kPRotation, rot);
        if (!box) continue;
        const d3p_v4 a = d3p_neg(d3p_madds(size, scale, d3p_neg(pos))), b = d3p_madds(size, scale, pos);
        lo = d3p_sel_ge(lo, a, a, lo);
        hi = d3p_sel_ge(hi, b, hi, b);
    }
    if (!box) return;
    if (bit(M::r32(M::r32(M::r32(inst + kInstLod) + 0x44) + 0x50), 29)) transform_box<M>(lo, hi, comp + 0x90);
    d3p_st3<M>(inst + kInstBox, lo);
    d3p_st3<M>(inst + kInstBox + 12, hi);
    M::w8(inst + kInstBox + 24, 1);
}

// The first of 0072B710: a mesh's rate of turning is its base rate again, and one that looks along its way gets its rotation
// from that. r1 is 0072B710's own frame. What is called here keeps the registers it must keep in its frame, and reads bytes
// of its frame again that nobody wrote: so these hold what the original holds then (else an angle is one unit off at times).
struct Kept {
    ppu_context* c;
    uint64_t r[9];
    double f30, f31;
    Kept(ppu_context* ctx) : c(ctx), f30(ctx->fpr[30]), f31(ctx->fpr[31])
    {
        for (int i = 0; i < 9; i++) r[i] = ctx->gpr[23 + i];
    }
    ~Kept()
    {
        for (int i = 0; i < 9; i++) c->gpr[23 + i] = r[i];
        c->fpr[30] = f30;
        c->fpr[31] = f31;
    }
};
template <class M> inline void start_rotation(ppu_context* ctx, uint32_t inst, uint32_t lod, double dt, uint64_t suppress)
{
    const uint32_t f = (uint32_t)ctx->gpr[1];
    Kept kept(ctx);
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(inst + kInstCount); i++) {
        const uint32_t p = M::r32(inst + kInstData) + M::r32(inst + kInstStride) * M::r16(M::r32(inst + kInstIndices) + i * 2);
        const uint32_t turn = p + M::r32(inst + 0x154);
        uint32_t v[3];
        M::rd(turn + 0x18, v, 12);
        M::wr(turn + 0xC, v, 12);
        const uint32_t req = M::r32(lod + 0x44);
        if (M::r8(req + 0x48) != 2) continue;
        float x = d3_rf<M>(p + 0x30), y = d3_rf<M>(p + 0x34), z = d3_rf<M>(p + 0x38);
        const uint32_t orbits = M::r32(lod + kLodOrbitModules + 4);
        if (bit(M::r32(req + 0x50), 16) && (int32_t)orbits > 0) {
            const uint32_t base = M::r32(M::r32(M::r32(inst + kInstTemplate) + 0x4C));
            const uint32_t key = M::r32(M::r32(base + kLodOrbitModules) + (orbits - 1) * 4);
            if (const uint32_t off = M::r32(d3p_map_find<M>(inst, key))) {
                const uint32_t o = p + off;
                float w[3];
                for (int k = 0; k < 3; k++)
                    w[k] = (d3_rf<M>(p + 0x10 + 4 * k) + d3_rf<M>(o + 0xC + 4 * k)) - (d3_rf<M>(p + 4 * k) + d3_rf<M>(o + 0x3C + 4 * k));
                x = w[0];
                y = w[1];
                z = w[2];
            }
        }
        ctx->gpr[23] = f + 0x70;
        ctx->gpr[24] = 0;
        ctx->gpr[25] = kTickConst;
        ctx->gpr[26] = (uint64_t)i * 2;
        ctx->gpr[27] = lod;
        ctx->gpr[28] = suppress;
        ctx->gpr[29] = inst;
        ctx->gpr[30] = turn;
        ctx->gpr[31] = i;
        ctx->fpr[30] = dt;
        float sq = y * y;
        sq = d3v::fma1(x, x, sq);
        sq = d3v::fma1(z, z, sq);
        d3_wf<M>(f + 0x80, x);
        d3_wf<M>(f + 0x84, y);
        d3_wf<M>(f + 0x88, z);
        if (!(sq <= d3_rf<M>(kTickConst))) {
            if (z == d3_rf<M>(kTickConst + 4)) {            // in the plane: atan2(y, x), then sine and cosine
                ctx->fpr[1] = y;
                ctx->fpr[2] = x;
                D3_CALL(M, ctx, 00A8B0E4);
                const double angle = ctx->fpr[1];
                ctx->fpr[31] = angle;
                ctx->gpr[4] = 1;
                D3_CALL(M, ctx, 00A8BAF4);
                d3_wf<M>(f + 0x80, (float)ctx->fpr[1]);
                ctx->gpr[4] = 0;
                ctx->fpr[1] = angle;
                D3_CALL(M, ctx, 00A8BAF4);
                d3_wf<M>(f + 0x84, (float)ctx->fpr[1]);
            } else {
                const float half = d3_rf<M>(kTickConst + 8), one = d3_rf<M>(kTickConst + 12);
                double d = 1.0 / __builtin_sqrt((double)sq);       // (frsqrte: not rounded to a float)
                for (int k = 0; k < 3; k++) {
                    const float a = (float)((double)sq * d), b = (float)((double)half * d);
                    const float c = -(float)__builtin_fma((double)a, d, -(double)one);
                    d = (double)(float)__builtin_fma((double)c, (double)b, d);
                }
                const float r = (float)d;
                d3_wf<M>(f + 0x80, x * r);
                d3_wf<M>(f + 0x84, y * r);
                d3_wf<M>(f + 0x88, z * r);
            }
        }
        M::w32(f + 0x8C, 0x3F800000);
        M::w32(f + 0x90, 0);
        M::w32(f + 0x94, 0);
        ctx->gpr[3] = f + 0x70;
        ctx->gpr[4] = f + 0x8C;
        ctx->gpr[5] = f + 0x80;
        D3_CALL(M, ctx, 0008A128);                          // the turn from the x axis to it, as a quaternion
        ctx->gpr[3] = f + 0x98;
        ctx->gpr[4] = f + 0x70;
        D3_CALL(M, ctx, 00104CE8);                          // as angles
        for (int k = 0; k < 3; k++) M::w32(turn + 4 * k, M::r32(f + 0x98 + 4 * k));
    }
}

// 0072B710, with r1 as at its entry
template <class M> inline void mesh_tick(ppu_context* ctx, uint32_t inst, double dt, uint64_t suppress)
{
    using namespace d3em;
    const uint64_t entry = ctx->gpr[1], sp = entry - 0x100;
    ctx->gpr[1] = sp;
    uint32_t lod = M::r32(inst + kInstLod);
    if (M::r32(inst + 0x150) && (int32_t)M::r32(inst + kInstCount) > 0) start_rotation<M>(ctx, inst, lod, dt, suppress);
    const uint64_t first = d3_rf<M>(inst + 0xE0) > d3_rf<M>(kTickConst + 4) ? 0 : 1;
    lod = M::r32(inst + kInstLod);
    auto call = [&](uint32_t code) {
        ctx->gpr[3] = inst;
        ctx->gpr[5] = lod;
        ctx->fpr[1] = dt;
        d3_icall<M>(ctx, code);
    };
    uint32_t code = slot_code<M>(M::r32(inst), 0x24);
    double delay;
    if (code == 0x00724C48) delay = time_setup<M>(ctx, inst, dt, lod);
    else {
        call(code);
        delay = ctx->fpr[1];
    }
    code = slot_code<M>(M::r32(inst), 0x88);
    ctx->gpr[3] = inst;
    if (code == 0x007290E0) D3_CALL(M, ctx, 007290E0);
    else d3_icall<M>(ctx, code);
    code = slot_code<M>(M::r32(inst), 0x28);
    if (code == 0x00724F98) d3_wf<M>(inst + 0xDC, spawn<M>(ctx, inst, dt, lod, (uint32_t)suppress != 0, first != 0));
    else {
        ctx->gpr[6] = suppress;
        ctx->gpr[7] = first;
        call(code);
        d3_wf<M>(inst + 0xDC, (float)ctx->fpr[1]);
    }
    code = slot_code<M>(M::r32(inst), 0x64);
    ctx->gpr[5] = 1202;
    ctx->gpr[3] = inst;
    ctx->fpr[1] = dt;
    if (code == 0x00726540) D3_CALL(M, ctx, 00726540);
    else d3_icall<M>(ctx, code);
    M::w32(inst + 0x144, M::r32(M::r32(lod + 0x44) + 0x44));
    code = slot_code<M>(M::r32(inst), 0x2C);
    if (code == 0x0072505C) {
        const uint32_t type = M::r32(lod + 0x54);
        ctx->gpr[1] = sp - 0x80;
        const uint32_t m = cast_type_data<M>(ctx, type);
        if (m) module_call<M>(ctx, m, 0x1A0, inst, (int32_t)M::r32(inst + 0x14), dt);
        ctx->gpr[1] = sp;
    } else call(code);
    code = slot_code<M>(M::r32(inst), 0x30);
    if (code == 0x007250C4) {
        ctx->gpr[1] = sp - 0xB0;
        update_modules<M>(ctx, inst, dt, lod, 30, 0x128);
        ctx->gpr[1] = sp;
    } else call(code);
    code = slot_code<M>(M::r32(inst), 0x34);
    if (code == 0x007252FC) {
        const uint32_t type = M::r32(lod + 0x54);
        ctx->gpr[1] = sp - 0x90;
        const uint32_t m = cast_type_data<M>(ctx, type);
        if (m) {
            module_call<M>(ctx, m, 0x128, inst, (int32_t)M::r32(inst + 0x14), dt);
            module_call<M>(ctx, m, 0x1A4, inst, (int32_t)M::r32(inst + 0x14), dt);
        }
        ctx->gpr[1] = sp;
    } else call(code);
    if ((int32_t)M::r32(inst + kInstCount) > 0) {
        code = slot_code<M>(M::r32(inst), 0x68);
        ctx->gpr[3] = inst;
        ctx->fpr[1] = dt;
        if (code == 0x00726DE8) D3_CALL(M, ctx, 00726DE8);
        else d3_icall<M>(ctx, code);
        code = slot_code<M>(M::r32(inst), 0x48);
        if (code == 0x0072BD78) update_box<M>(inst, (float)dt);
        else {
            ctx->gpr[3] = inst;
            ctx->fpr[1] = dt;
            d3_icall<M>(ctx, code);
        }
    }
    code = slot_code<M>(M::r32(inst), 0x38);
    if (code == 0x0072539C) final_update<M>(ctx, inst, dt, lod);
    else call(code);
    const float t = (float)((double)d3_rf<M>(inst + 0xE4) + delay);
    const uint32_t turns = M::r32(inst + 0x150);
    int32_t count = (int32_t)M::r32(inst + kInstCount);
    M::w32(inst + 0x120, 1);
    d3_wf<M>(inst + 0xE4, t);
    if (turns && count > 0) {
        const d3p_v4 step = d3p_set1((float)dt);
        for (int32_t i = 0; i < count; i++) {
            const uint32_t p = M::r32(inst + kInstData) + M::r32(inst + kInstStride) * M::r16(M::r32(inst + kInstIndices) + (uint32_t)i * 2);
            if (M::r32(p + kPFlags) & 8) continue;
            const uint32_t turn = p + M::r32(inst + 0x154);
            d3p_st3<M>(turn, d3p_madds(d3p_ld3<M>(turn + 0xC), step, d3p_ld3<M>(turn)));
        }
        count = (int32_t)M::r32(inst + kInstCount);
    }
    if (!count && (uint32_t)suppress) {
        code = slot_code<M>(M::r32(inst), 0x98);
        ctx->gpr[3] = inst;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = entry;
}

}  // namespace w3am
