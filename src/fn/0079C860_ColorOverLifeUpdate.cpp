// D3FN 0079C860 ColorOverLifeUpdate ret=r3,f1 depth=3
// UParticleModuleColorOverLife::Update(this, owner, offset, DeltaTime): every live particle's colour and alpha from the
// two distributions' tables. Without both tables (a distribution object is asked then) it is left to the lifted body.
#include "d3/particle.h"

void func_0079C860_lifted(ppu_context*);

namespace {
enum : uint32_t { kColor = 0x44, kAlpha = 0x60 };

}  // namespace

template <class M> void d3_ColorOverLifeUpdate(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], inst = (uint32_t)ctx->gpr[4];
    if (!inst) return;
    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    // A virtual slot, so hand back the original's r3 and f1: r3 is this when there is no instance, else the last word
    // it loaded (the count, the particles, the indices), or the alpha distribution its table check returned; f1 is
    // the DeltaTime passed in unless a particle was coloured, then the last alpha it stored.
    if (count <= 0) { ctx->gpr[3] = (uint32_t)count; return; }
    const uint32_t data = M::r32(inst + kInstData);
    if (!data) { ctx->gpr[3] = 0; return; }
    const uint32_t indices = M::r32(inst + kInstIndices);
    if (!indices) { ctx->gpr[3] = 0; return; }
    if (!d3p_has_table<M>(self + kColor) || !d3p_has_table<M>(self + kAlpha)) {
        if constexpr (M::overlay) dod3_ovl_call(ctx, 0x0079C860u);
        else {
            func_0079C860_lifted(ctx);
            dod3_drain(ctx);
        }
        return;
    }
    const uint32_t stride = M::r32(inst + kInstStride);
    d3p_table color, alpha;
    bool loaded = false;
    float lastal = 0.0f;
    bool coloured = false;
#if D3P_X86
    __m128 start = _mm_setzero_ps(), scale = start;
    __m128i chunk = _mm_setzero_si128(), ahead = chunk, last = chunk, table = chunk;
#endif
    for (int32_t i = count - 1; i >= 0; i--) {
        const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
        if (M::r32(p + kPFlags) & 1) continue;
        if (!loaded) {
            d3p_load<M>(color, self + kColor);
            d3p_load<M>(alpha, self + kAlpha);
            loaded = true;
#if D3P_X86
            start = _mm_setr_ps(color.start, color.start, alpha.start, alpha.start);
            scale = _mm_setr_ps(color.scale, color.scale, alpha.scale, alpha.scale);
            chunk = _mm_setr_epi32((int)color.chunk, (int)color.chunk, (int)alpha.chunk, (int)alpha.chunk);
            ahead = _mm_setr_epi32(2, 2 + (int)color.chunk, 2, 2 + (int)alpha.chunk);
            last = _mm_setr_epi32((int)color.last, (int)color.last, (int)alpha.last, (int)alpha.last);
            table = _mm_setr_epi32((int)color.data, (int)color.data, (int)alpha.data, (int)alpha.data);
#endif
        }
        const float time = d3_rf<M>(p + kPRelativeTime);
#if D3P_X86
        // both tables' spots at once: colour in the low two lanes, alpha in the high two
        __m128 x = _mm_mul_ps(_mm_sub_ps(_mm_set1_ps(time), start), scale);
        x = _mm_max_ps(x, _mm_setzero_ps());
        const __m128i whole = _mm_xor_si128(_mm_cvttps_epi32(x), _mm_castps_si128(_mm_cmpge_ps(x, _mm_set1_ps(2147483648.0f))));
        const __m128i ea = _mm_add_epi32(table, _mm_slli_epi32(_mm_min_epu32(_mm_add_epi32(_mm_mullo_epi32(whole, chunk), ahead), last), 2));
        const __m128 frac = _mm_sub_ps(x, _mm_min_ps(_mm_round_ps(x, _MM_FROUND_TO_ZERO | _MM_FROUND_NO_EXC), _mm_set1_ps(9223372036854775808.0f)));
        const uint64_t c = (uint64_t)_mm_cvtsi128_si64(ea), a = (uint64_t)_mm_extract_epi64(ea, 1);
        const __m128 from = _mm_insert_ps(d3p_ld3<M>((uint32_t)c), _mm_set_ss(d3_rf<M>((uint32_t)a)), 0x30);
        const __m128 to = _mm_insert_ps(d3p_ld3<M>((uint32_t)(c >> 32)), _mm_set_ss(d3_rf<M>((uint32_t)(a >> 32))), 0x30);
        const __m128 f = _mm_shuffle_ps(frac, frac, _MM_SHUFFLE(2, 0, 0, 0));
        d3p_st4<M>(p + kPColor, d3p_fixnan(d3p_madds(f, _mm_sub_ps(to, from), from)));
#else
        const d3p_spot c = d3p_find(color, time), a = d3p_find(alpha, time);
        const d3p_v4 from = d3p_ld3<M>(c.a);
        const d3p_v4 rgb = d3p_madds(d3p_set1(c.frac), d3p_sub(d3p_ld3<M>(c.b), from), from);
        const float a0 = d3_rf<M>(a.a);
        const float al = d3p_fmadds(a.frac, d3_rf<M>(a.b) - a0, a0);
        d3p_st4<M>(p + kPColor, d3p_fixnan(d3p_set(rgb.f[0], rgb.f[1], rgb.f[2], al)));
#endif
        lastal = d3_rf<M>(p + kPColor + 12);
        coloured = true;
    }
    ctx->gpr[3] = self + kAlpha;
    if (coloured) ctx->fpr[1] = (double)lastal;
}
template void d3_ColorOverLifeUpdate<MemDirect>(ppu_context*);
template void d3_ColorOverLifeUpdate<MemOverlay>(ppu_context*);
