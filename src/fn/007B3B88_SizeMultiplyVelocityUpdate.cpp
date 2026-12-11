// D3FN 007B3B88 SizeMultiplyVelocityUpdate ret=r3 unused=f1 depth=3
// UParticleModuleSizeMultiplyVelocity::Update(this, owner, offset, DeltaTime): every live particle's size times its
// speed times a vector of its age. 00109080, 00105C90 and 00105160 (the vector out of a table, or picked at random
// between two) are written into it. A distribution object, or a table with locked axes, is left to the lifted body.
// With no axis on, the vectors are for nothing: only the random numbers are drawn.
#include "d3/particle.h"

void func_007B3B88_lifted(ppu_context*);

namespace {
enum : uint32_t {
    kTable = 0x44,
    kAxes = 0x60,               // bits 31, 30, 29: x, y, z
    kCapMax = 0x64,
    kCapMin = 0x70,
    kSeed = 0x019BD6A0,         // the global random numbers' state (appSRand)
    kMul = 0x0BB38435u,
    kAdd = 0x3619636Bu,
};

inline uint32_t step(uint32_t s) { return s * kMul + kAdd; }
inline float fraction(uint32_t s)
{
    s = 0x3F800000u | (s & 0x7FFFFFu);
    float f;
    memcpy(&f, &s, 4);
    return f - 1.0f;
}
}  // namespace

template <class M> void d3_SizeMultiplyVelocityUpdate(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], inst = (uint32_t)ctx->gpr[4];
    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    if (count <= 0) return;
    const uint32_t data = M::r32(inst + kInstData), stride = M::r32(inst + kInstStride), indices = M::r32(inst + kInstIndices);
    const uint32_t dist = self + kTable;
    d3p_table t;
    bool loaded = false, random = false;
    uint32_t axes = 0;
    d3p_v4 cap_max = d3p_zero(), cap_min = cap_max;
    // A virtual slot, so hand back the original's r3 (this when there are no particles): from the last particle looked
    // at, 1 (its frozen bit) or the z axis bit it tested last. f1: with no axis on, the original still leaves the
    // speed it works out, which this never computes; not reachable natively (Mac's liveness pass to prove unused).
    uint32_t r3out = 0;
    for (int32_t i = count - 1; i >= 0; i--) {
        const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
        if (M::r32(p + kPFlags) & 1) { r3out = 1; continue; }
        if (!loaded) {
            const uint32_t op = M::r8(dist + kRawOp);
            bool ours = M::r32(dist + kRawDistribution) == 0 && (op == 1 || op == 2);
            random = op == 2;
            if (ours && random) {
                const uint32_t locks = M::r8(dist + kRawType);
                ours = !(locks & 0x80) && ((locks & 7) == 0 || (locks & 7) > 4);
            }
            if (!ours) {
                if constexpr (M::overlay) dod3_ovl_call(ctx, 0x007B3B88u);
                else {
                    func_007B3B88_lifted(ctx);
                    dod3_drain(ctx);
                }
                return;
            }
            loaded = true;
            axes = M::r32(self + kAxes) >> 29;
            if (axes) {
                d3p_load<M>(t, dist);
                cap_max = d3p_set(axes & 4 ? d3_rf<M>(self + kCapMax) : 0.0f, axes & 2 ? d3_rf<M>(self + kCapMax + 4) : 0.0f,
                                  axes & 1 ? d3_rf<M>(self + kCapMax + 8) : 0.0f, 0.0f);
                cap_min = d3p_set(axes & 4 ? d3_rf<M>(self + kCapMin) : 0.0f, axes & 2 ? d3_rf<M>(self + kCapMin + 4) : 0.0f,
                                  axes & 1 ? d3_rf<M>(self + kCapMin + 8) : 0.0f, 0.0f);
            }
        }
        r3out = axes & 1;
        uint32_t s1 = 0, s2 = 0, s3 = 0;
        if (random) {
            s1 = step(M::r32(kSeed));
            s2 = step(s1);
            s3 = step(s2);
            M::w32(kSeed, s3);
        }
        if (!axes) continue;
        const d3p_spot s = d3p_find(t, d3_rf<M>(p + kPRelativeTime));
        const d3p_v4 f = d3p_set1(s.frac);
        d3p_v4 v = d3p_ld3<M>(s.a);
        v = d3p_madds(f, d3p_sub(d3p_ld3<M>(s.b), v), v);
        if (random) {
            d3p_v4 w = d3p_ld3<M>(s.a + 12);
            w = d3p_madds(f, d3p_sub(d3p_ld3<M>(s.b + 12), w), w);
            v = d3p_madds(d3p_sub(w, v), d3p_set(fraction(s1), fraction(s2), fraction(s3), 0.0f), v);
        }
        const float vx = d3_rf<M>(p + kPVelocity), vy = d3_rf<M>(p + kPVelocity + 4), vz = d3_rf<M>(p + kPVelocity + 8);
        const float speed = sqrtf(d3p_fmadds(vz, vz, d3p_fmadds(vx, vx, vy * vy)));
        d3p_v4 size = d3p_mul(d3p_mul(v, d3p_set1(speed)), d3p_ld3<M>(p + kPSize));
        size = d3p_raise(size, cap_min);
        size = d3p_lower(size, cap_max);
        if (axes & 4) d3_wf<M>(p + kPSize, d3p_x(size));
        if (axes & 2) d3_wf<M>(p + kPSize + 4, d3p_y(size));
        if (axes & 1) d3_wf<M>(p + kPSize + 8, d3p_z(size));
    }
    ctx->gpr[3] = r3out;
}
template void d3_SizeMultiplyVelocityUpdate<MemDirect>(ppu_context*);
template void d3_SizeMultiplyVelocityUpdate<MemOverlay>(ppu_context*);
