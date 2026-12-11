// D3FN 00726540 ResetParticleParameters ret=r3 unused=f1 depth=3
// FParticleEmitterInstance::ResetParticleParameters(DeltaTime): every active particle gets its base velocity, size,
// rotation rate and colour back, its time moves on, and each orbit payload starts again from its base.
// The array of the payloads' places is still grown and freed as the game does.
// r3 is left as the original leaves it: the free's (00010230) when there is an array, else the particle count (+0xD4).
// f1 stays unused=: the original's is the last float its loop copied (orbit rate, dynamic parameter or time).
#include "d3/particle.h"

void func_00726540_lifted(ppu_context*);

namespace {
enum : uint32_t { kMaxModules = 16 };

template <class M> inline void copy12(uint32_t to, uint32_t from)
{
    uint64_t a;
    uint32_t b;
    M::rd(from, &a, 8);
    M::rd(from + 8, &b, 4);
    M::wr(to, &a, 8);
    M::wr(to + 8, &b, 4);
}
#if D3P_X86
template <class M> inline void copy12_from(uint32_t to, __m128i v)
{
    const uint64_t a = (uint64_t)_mm_cvtsi128_si64(v);
    const uint32_t b = (uint32_t)_mm_extract_epi32(v, 2);
    M::wr(to, &a, 8);
    M::wr(to + 8, &b, 4);
}
#endif
}  // namespace

template <class M> void d3_ResetParticleParameters(ppu_context* ctx)
{
    const uint32_t inst = (uint32_t)ctx->gpr[3];
    const float dt = (float)ctx->fpr[1];
    const uint32_t lod0 = M::r32(M::r32(M::r32(inst + kInstTemplate) + 0x4C));
    const int32_t n = (int32_t)M::r32(M::r32(inst + kInstLod) + kLodOrbitModules + 4);
    if (n > (int32_t)kMaxModules) {
        if constexpr (M::overlay) dod3_ovl_call(ctx, 0x00726540u);
        else {
            func_00726540_lifted(ctx);
            dod3_drain(ctx);
        }
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xE0;
    uint32_t off[kMaxModules], array = 0;
    int32_t num = 0, most = 0;
    for (int32_t i = 0; i < n; i++) {
        const uint32_t key = M::r32(M::r32(lod0 + kLodOrbitModules) + (uint32_t)i * 4);
        if (!key) continue;
        const uint32_t at = d3p_map_find<M>(inst, key);
        if (!at) continue;
        const uint32_t v = M::r32(at);
        off[num++] = v;
        if (num > most) {
            most = most ? num + 3 * num / 8 + 16 : d3p_first_slack(num);
            ctx->gpr[3] = array;
            ctx->gpr[4] = (uint32_t)most * 4;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            array = (uint32_t)ctx->gpr[3];
        }
        if (const uint32_t to = array + (uint32_t)(num - 1) * 4) M::w32(to, v);
    }

    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    if (count > 0) {
        const uint32_t indices = M::r32(inst + kInstIndices), stride = M::r32(inst + kInstStride), data = M::r32(inst + kInstData);
        const int32_t sub = (int32_t)M::r32(inst + kInstDynParamOff);
        for (int32_t i = 0; i < count; i++) {
            const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
            const float time = d3p_fmadds(d3_rf<M>(p + kPOneOverMaxLife), dt, d3_rf<M>(p + kPRelativeTime));
#if D3P_X86
            // whole rows of 16 bytes; a row's fourth word that does not change is written back as it is
            __m128i bv, v, bs, sz, bc;
            M::rd(p + kPBaseVelocity, &bv, 16);
            M::rd(p + kPVelocity, &v, 16);
            M::rd(p + kPBaseSize, &bs, 16);
            M::rd(p + kPSize, &sz, 16);
            M::rd(p + kPBaseColor, &bc, 16);
            v = _mm_blend_epi32(bv, v, 8);
            const __m256i sizes = _mm256_set_m128i(_mm_blend_epi32(bs, sz, 8), _mm_blend_epi32(bs, v, 8));
            M::wr(p + kPVelocity, &v, 16);
            M::wr(p + kPBaseSize, &sizes, 32);
            M::wr(p + kPColor, &bc, 16);
#else
            copy12<M>(p + kPVelocity, p + kPBaseVelocity);
            copy12<M>(p + kPSize, p + kPBaseSize);
            uint32_t rate;
            uint64_t c0, c1;
            M::rd(p + kPBaseRotationRate, &rate, 4);
            M::wr(p + kPRotationRate, &rate, 4);
            M::rd(p + kPBaseColor, &c0, 8);
            M::rd(p + kPBaseColor + 8, &c1, 8);
            M::wr(p + kPColor, &c0, 8);
            M::wr(p + kPColor + 8, &c1, 8);
#endif
            d3_wf<M>(p + kPRelativeTime, time);
            if (sub > 0) {
                uint32_t v;
                M::rd(p + (uint32_t)sub, &v, 4);
                M::wr(p + (uint32_t)sub + 4, &v, 4);
            }
            for (int32_t k = 0; k < num; k++) {
                const uint32_t q = p + off[k];
#if D3P_X86
                // words 0..5 (base offset, offset) and 9..11 (base rate) to 3..5, 12..14 and 15..17
                __m128i a, b;
                uint64_t yz;
                M::rd(q, &a, 16);
                M::rd(q + 16, &yz, 8);
                M::rd(q + kOBaseRotationRate - 4, &b, 16);
                b = _mm_blend_epi32(_mm_srli_si128(b, 4), _mm_shuffle_epi32(a, 0x00 | 3 << 6), 8);
                copy12_from<M>(q + kOOffset, a);
                M::wr(q + kORotationRate, &b, 16);
                M::wr(q + kOPreviousOffset + 4, &yz, 8);
#else
                copy12<M>(q + kOPreviousOffset, q + kOOffset);
                copy12<M>(q + kOOffset, q + kOBaseOffset);
                copy12<M>(q + kORotationRate, q + kOBaseRotationRate);
#endif
            }
        }
    }
    if (array) {
        ctx->gpr[3] = array;
        D3_CALL(M, ctx, 00010230);
    }
    if (!array) ctx->gpr[3] = M::r32(inst + kInstCount);
    ctx->gpr[1] = sp;
}
template void d3_ResetParticleParameters<MemDirect>(ppu_context*);
template void d3_ResetParticleParameters<MemOverlay>(ppu_context*);
