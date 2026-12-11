// D3FN 00725AB8 UpdateBoundingBox ret=f1 unused=r3 depth=2
// FParticleEmitterInstance::UpdateBoundingBox(DeltaTime): moves every active particle by its velocity and rotation rate,
// and finds the box around them all. FBox::TransformBy (00104450) is written into it for emitters in local space.
// f1 is left as the original leaves it: DeltaTime, which neither it nor 00E9740C and 00104450 change.
// r3 stays unused=: with particles but no box the original's is the last particle's truncated turn (loop scratch).
#include "d3/particle.h"

namespace {
enum : uint32_t {
    kConst = 0x00725AA0,        // 262144, -262144, 0, 2 pi, 1 / (2 pi)
    kMinusZero = 0x01A57100,
};

inline float max3abs(d3p_v4 v)
{
    v = d3p_abs(v);
    float a = d3p_x(v);
    const float b = d3p_y(v), c = d3p_z(v);
    a = a >= b ? a : b;
    return a >= c ? a : c;
}

// vminfp, vmaxfp without the NaN rule: of -0 and +0 the smaller is -0, the larger +0
#if D3P_X86
inline d3p_v4 vmin(d3p_v4 a, d3p_v4 b) { return _mm_or_ps(_mm_min_ps(a, b), _mm_min_ps(b, a)); }
inline d3p_v4 vmax(d3p_v4 a, d3p_v4 b) { return _mm_and_ps(_mm_max_ps(a, b), _mm_max_ps(b, a)); }
#else
inline d3p_v4 vmin(d3p_v4 a, d3p_v4 b) { D3P_EACH(a.f[i] == b.f[i] ? (signbit(a.f[i]) ? a.f[i] : b.f[i]) : a.f[i] < b.f[i] ? a.f[i] : b.f[i]); }
inline d3p_v4 vmax(d3p_v4 a, d3p_v4 b) { D3P_EACH(a.f[i] == b.f[i] ? (signbit(a.f[i]) ? b.f[i] : a.f[i]) : a.f[i] > b.f[i] ? a.f[i] : b.f[i]); }
#endif

// 00104450 for a valid box
template <class M> inline void transform(d3p_v4& lo, d3p_v4& hi, uint32_t matrix)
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
}  // namespace

template <class M> void d3_UpdateBoundingBox(ppu_context* ctx)
{
    const uint32_t inst = (uint32_t)ctx->gpr[3];
    const float dt1 = (float)ctx->fpr[1];
    const uint32_t comp = M::r32(inst + kInstComponent);
    if (!comp) return;
    bool box = false;
    const uint32_t flags = M::r32(comp + 0x224);
    if (!(flags >> 22 & 1) && !(flags >> 18 & 1))
        if (const uint32_t sys = M::r32(comp + 0x1D8)) box = !(M::r32(sys + 0x64) >> 28 & 1);
    const uint32_t lod = M::r32(inst + kInstLod);
    d3p_v4 scale = d3p_zero();
    if (box) {
        scale = d3p_mul(d3p_ld3<M>(comp + 0x1BC), d3p_set1(d3_rf<M>(comp + 0x1B8)));
        if (const uint32_t owner = M::r32(comp + 0x4C))
            if (!(M::r32(comp + 0x12C) >> 6 & 1))
                scale = d3p_mul(d3p_mul(d3p_ld3<M>(owner + 0x70), d3p_set1(d3_rf<M>(owner + 0x6C))), scale);
    }
    // the last orbit module's payload gives the extent, when there is one
    const uint32_t lod0 = M::r32(M::r32(M::r32(inst + kInstTemplate) + 0x4C));
    const int32_t orbits = (int32_t)M::r32(lod + kLodOrbitModules + 4);
    uint32_t orbit = 0xFFFFFFFFu;
    if (orbits > 0)
        if (const uint32_t key = M::r32(M::r32(lod0 + kLodOrbitModules) + (uint32_t)(orbits - 1) * 4))
            if (const uint32_t at = d3p_map_find<M>(inst, key)) orbit = M::r32(at);

    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    d3p_v4 lo = d3p_set1(d3_rf<M>(kConst)), hi = d3p_set1(d3_rf<M>(kConst + 4));
    if (count > 0) {
        const uint32_t indices = M::r32(inst + kInstIndices), stride = M::r32(inst + kInstStride), data = M::r32(inst + kInstData);
        const d3p_v4 dt = d3p_set1(dt1);
        const float two_pi = d3_rf<M>(kConst + 12), by_two_pi = d3_rf<M>(kConst + 16);
        for (int32_t i = 0; i < count; i++) {
            const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
            d3p_v4 pos = d3p_ld3<M>(p + kPLocation);
            const uint32_t state = M::r32(p + kPFlags);
            d3p_st3<M>(p + kPOldLocation, pos);
            float rot = d3_rf<M>(p + kPRotation);
            if (!(state & 1)) {
                if (!(state & 4)) pos = d3p_madds(d3p_ld3<M>(p + kPVelocity), dt, pos);
                if (!(state & 8)) rot = d3p_fmadds(d3_rf<M>(p + kPRotationRate), dt1, rot);
            }
            const float x = rot * by_two_pi;
            rot = (x - (truncf(x) + 0.0f)) * two_pi;
            d3p_v4 ext = d3p_zero();
            if (box)
                ext = d3p_set1(max3abs(orbit == 0xFFFFFFFFu ? d3p_mul(d3p_ld3<M>(p + kPSize), scale) : d3p_ld3<M>(p + orbit + kOOffset)));
            d3p_st3<M>(p + kPLocation, pos);
            d3_wf<M>(p + kPRotation, rot);
            if (!box) continue;
            const d3p_v4 a = d3p_sub(pos, ext), b = d3p_add(ext, pos);
            lo = d3p_sel_ge(lo, a, a, lo);
            hi = d3p_sel_ge(hi, b, hi, b);
        }
    }
    if (!box) return;
    if (M::r32(M::r32(lod + 0x44) + 0x50) >> 29 & 1) transform<M>(lo, hi, comp + 0x90);
    d3p_st3<M>(inst + kInstBox, lo);
    d3p_st3<M>(inst + kInstBox + 12, hi);
    M::w8(inst + kInstBox + 24, 1);
}
template void d3_UpdateBoundingBox<MemDirect>(ppu_context*);
template void d3_UpdateBoundingBox<MemOverlay>(ppu_context*);
