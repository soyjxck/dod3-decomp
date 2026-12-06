// D3FN 004C3530 SkinningAtoms ret=none unused=r3,v2 depth=2
// The atoms a skeletal mesh is skinned with: for each bone a LOD needs (and a second list of bones, if there is one) the
// bone's atom in the space of the component times the mesh's inverse reference atom. With a parent component whose bones
// it uses, the parent's bone by the bone map. A bone that is not there gives the identity.
#include "d3/v4.h"

namespace {

// The constants of the quaternion code; -0 is what the products are added to.
struct K {
    V4 nz, conj, sx, sy, sz;
    V4u w;
};
inline V4 quat_mul(const K& k, V4 a, V4 b)
{
    V4 r = v4_madd(V4_SPLAT(a, 3), b, k.nz);
    r = v4_madd(v4_madd(V4_SPLAT(a, 0), V4_SHUF(b, b, 3, 2, 1, 0), k.nz), k.sx, r);
    r = v4_madd(v4_madd(V4_SPLAT(a, 1), V4_SHUF(b, b, 2, 3, 0, 1), k.nz), k.sy, r);
    return v4_madd(v4_madd(V4_SPLAT(a, 2), V4_SHUF(b, b, 1, 0, 3, 2), k.nz), k.sz, r);
}

#if defined(__AVX2__) && defined(__FMA__) && !defined(V4_PLAIN)
// The same for two bones at once.
inline __m256 fma2(__m256 a, __m256 c, __m256 b) { return _mm256_fmadd_ps(a, c, b); }
inline __m256 both(V4 x) { return _mm256_castsi256_ps(_mm256_broadcastsi128_si256((__m128i)x)); }
struct K2 {
    __m256 nz, conj, sx, sy, sz, w;
};
inline __m256 quat_mul2(const K2& k, __m256 a, __m256 b)
{
    __m256 r = fma2(_mm256_shuffle_ps(a, a, 0xFF), b, k.nz);
    r = fma2(fma2(_mm256_shuffle_ps(a, a, 0x00), _mm256_shuffle_ps(b, b, 0x1B), k.nz), k.sx, r);
    r = fma2(fma2(_mm256_shuffle_ps(a, a, 0x55), _mm256_shuffle_ps(b, b, 0x4E), k.nz), k.sy, r);
    return fma2(fma2(_mm256_shuffle_ps(a, a, 0xAA), _mm256_shuffle_ps(b, b, 0xB1), k.nz), k.sz, r);
}
inline __m256 fix2(__m256 a) { return _mm256_blendv_ps(a, _mm256_castsi256_ps(_mm256_set1_epi32(0x7FC00000)), _mm256_cmp_ps(a, a, _CMP_UNORD_Q)); }
const uint8_t kTurn[32] = { 3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12, 3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12 };
#define D3_W12_PAIRS 1
// rotation in the low half, translation in the high one
template <class M> inline __m256 load_atom(uint32_t ea)
{
    __m256i v;
    if (__builtin_expect((ea & 15) == 0, 1)) {
        M::rd(ea, &v, 32);
        return _mm256_castsi256_ps(_mm256_shuffle_epi8(v, _mm256_loadu_si256((const __m256i*)kTurn)));
    }
    return _mm256_set_m128((__m128)v4_ld<M>(ea + 16), (__m128)v4_ld<M>(ea));
}
template <class M> inline void store_atom(uint32_t ea, __m256 v)
{
    const __m256i b = _mm256_shuffle_epi8(_mm256_castps_si256(v), _mm256_loadu_si256((const __m256i*)kTurn));
    M::wr(ea & ~15u, &b, 32);
}
#endif

}  // namespace

template <class M> void d3_SkinningAtoms(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t out = (uint32_t)ctx->gpr[3], comp = (uint32_t)ctx->gpr[4], second = (uint32_t)ctx->gpr[6];
    const uint32_t mesh = M::r32(comp + 0x1E4), parent = M::r32(comp + 0x29C);
    const uint32_t lod = M::r32(M::r32(mesh + 0xF8) + ((uint32_t)ctx->gpr[5] << 2));
    if (M::r32(out + 4) != M::r32(mesh + 0x10C)) {                    // the array gets one place for each bone
        const uint32_t n = M::r32(mesh + 0x10C);
        ctx->gpr[1] = sp - 0x100;
        M::w32(out + 4, 0);
        if (M::r32(out + 8) != n) {
            M::w32(out + 8, n);
            if (M::r32(out) | n) {
                ctx->gpr[3] = M::r32(out);
                ctx->gpr[4] = n << 5;
                ctx->gpr[5] = 8;
                D3_CALL(M, ctx, 0001028C);
                M::w32(out, (uint32_t)ctx->gpr[3]);
            }
        }
        const uint32_t count = M::r32(out + 4) + M::r32(mesh + 0x10C), room = M::r32(out + 8);
        M::w32(out + 4, count);
        if ((int32_t)count > (int32_t)room) {
            ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)count;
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
        }
        ctx->gpr[1] = sp;
    }
    const bool mapped = parent && M::r32(comp + 0x2A4) == M::r32(mesh + 0xB0);
    const uint32_t owner = mapped ? parent : comp;
    K k;
    bool have = false;
    uint32_t atoms = 0, map = 0, base = 0, to = 0;
    int32_t nbones = 0, natoms = 0;
    const auto one = [&](int32_t p, uint32_t b, uint32_t d) {
        const V4 pq = v4_ld<M>(atoms + ((uint32_t)p << 5)), pt = v4_ld<M>(atoms + ((uint32_t)p << 5) + 16);
        const V4 lq = v4_ld<M>(base + (b << 5)), lt = v4_ld<M>(base + (b << 5) + 16);
        const V4 s = v4_madd(v4_andc(V4_SPLAT(pt, 3), k.w), lt, k.nz);
        const V4 t = quat_mul(k, quat_mul(k, pq, s), v4_madd(k.conj, pq, k.nz)) + pt;
        v4_st<M>(d, v4_fix(quat_mul(k, pq, lq)));
        v4_st<M>(d + 16, v4_fix(v4_sel(t, v4_madd(lt, pt, k.nz), k.w)));
    };
#ifdef D3_W12_PAIRS
    K2 k2;
    bool waiting = false;             // a bone that waits for a second one
    uint32_t wp = 0, wb = 0;
    const auto pair = [&](uint32_t p0, uint32_t b0, uint32_t p1, uint32_t b1) {
        const __m256 x0 = load_atom<M>(atoms + (p0 << 5)), x1 = load_atom<M>(atoms + (p1 << 5));
        const __m256 y0 = load_atom<M>(base + (b0 << 5)), y1 = load_atom<M>(base + (b1 << 5));
        const __m256 pq = _mm256_permute2f128_ps(x0, x1, 0x20), pt = _mm256_permute2f128_ps(x0, x1, 0x31);
        const __m256 lq = _mm256_permute2f128_ps(y0, y1, 0x20), lt = _mm256_permute2f128_ps(y0, y1, 0x31);
        const __m256 s = fma2(_mm256_andnot_ps(k2.w, _mm256_shuffle_ps(pt, pt, 0xFF)), lt, k2.nz);
        const __m256 t = _mm256_add_ps(quat_mul2(k2, quat_mul2(k2, pq, s), fma2(k2.conj, pq, k2.nz)), pt);
        const __m256 q = fix2(quat_mul2(k2, pq, lq));
        const __m256 u = fma2(lt, pt, k2.nz);
        const __m256 v = fix2(_mm256_or_ps(_mm256_andnot_ps(k2.w, t), _mm256_and_ps(k2.w, u)));
        const uint32_t d = M::r32(out);
        store_atom<M>(d + (b0 << 5), _mm256_permute2f128_ps(q, v, 0x20));
        store_atom<M>(d + (b1 << 5), _mm256_permute2f128_ps(q, v, 0x31));
    };
#endif
    const uint32_t lists[2] = { lod + 24, second };
    for (int l = 0; l < 2 && lists[l]; l++) {
        const int32_t n = (int32_t)M::r32(lists[l] + 4);
        if (n <= 0) continue;
        const uint32_t index = M::r32(lists[l]);
        for (int32_t i = 0; i < n; i++) {
            const uint32_t b = M::r16(index + (uint32_t)i * 2);
            if (i == 0) {                                             // what does not change in the loop, read when it is first needed
                nbones = (int32_t)M::r32(mesh + 0x10C);
                if (mapped) map = M::r32(comp + 0x2A0);
            }
            int32_t p = (int32_t)b;
            if (mapped) p = (int32_t)M::r32(map + b * 4);
            if ((int32_t)b >= nbones) continue;
            to = M::r32(out);
            const uint32_t d = to + (b << 5);
            if (p >= 0) natoms = (int32_t)M::r32(owner + 0x254);
            if (p < 0 || p >= natoms) {
                v4_st<M>(d, v4_ld<M>(0x01A17820));
                v4_st<M>(d + 16, v4_ld<M>(0x01A17830));
                continue;
            }
            if (!have) {
                have = true;
                atoms = M::r32(owner + 0x250);
                base = M::r32(mesh + 0x108);
                k.nz = v4_ld<M>(0x01A57100);
                k.w = (V4u)v4_ld<M>(0x01A57110);
                k.conj = v4_ld<M>(0x01A1CE00);
                k.sx = v4_ld<M>(0x01A1CE10);
                k.sy = v4_ld<M>(0x01A1CE20);
                k.sz = v4_ld<M>(0x01A1CE30);
#ifdef D3_W12_PAIRS
                k2 = { both(k.nz), both(k.conj), both(k.sx), both(k.sy), both(k.sz), both((V4)k.w) };
#endif
            }
#ifdef D3_W12_PAIRS
            if (!waiting) {
                waiting = true;
                wp = (uint32_t)p, wb = b;
                continue;
            }
            waiting = false;
            pair(wp, wb, (uint32_t)p, b);
            continue;
#endif
            one(p, b, d);
        }
    }
#ifdef D3_W12_PAIRS
    if (waiting) one((int32_t)wp, wb, M::r32(out) + (wb << 5));
#endif
}
template void d3_SkinningAtoms<MemDirect>(ppu_context*);
template void d3_SkinningAtoms<MemOverlay>(ppu_context*);
